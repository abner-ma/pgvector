#include "postgres.h"

#include <math.h>

#include "catalog/pg_type.h"
#include "fmgr.h"
#include "intutils.h"
#include "intvec.h"
#include "lib/stringinfo.h"
#include "libpq/pqformat.h"
#include "port.h"
#include "utils/array.h"
#include "utils/builtins.h"		/* for pg_ltoa() */
#include "utils/float.h"
#include "utils/fmgrprotos.h"
#include "utils/lsyscache.h"
#include "vector.h"

#if PG_VERSION_NUM >= 160000
#include "varatt.h"
#endif

#if PG_VERSION_NUM >= 170000
#include "parser/scansup.h"
#endif

#if PG_VERSION_NUM >= 190000
#define palloc_array_checked(type, count) ((type *) palloc_array(type, count))
#else
#define palloc_array_checked(type, count) ((type *) palloc(mul_size(sizeof(type), count)))
#endif

#define STATE_DIMS(x) (ARR_DIMS(x)[0] - 1)
#define CreateStateDatums(dim) palloc_array_checked(Datum, (dim) + 1)

/*
 * Ensure same dimensions
 */
static inline void
CheckDims(IntVector * a, IntVector * b)
{
	if (a->dim != b->dim)
		ereport(ERROR,
				(errcode(ERRCODE_DATA_EXCEPTION),
				 errmsg("different intvec dimensions %d and %d", a->dim, b->dim)));
}

/*
 * Ensure expected dimensions
 */
static inline void
CheckExpectedDim(int32 typmod, int dim)
{
	if (typmod != -1 && typmod != dim)
		ereport(ERROR,
				(errcode(ERRCODE_DATA_EXCEPTION),
				 errmsg("expected %d dimensions, not %d", typmod, dim)));
}

/*
 * Ensure valid dimensions
 */
static inline void
CheckDim(int dim)
{
	if (dim < 1)
		ereport(ERROR,
				(errcode(ERRCODE_DATA_EXCEPTION),
				 errmsg("intvec must have at least 1 dimension")));

	if (dim > INTVEC_MAX_DIM)
		ereport(ERROR,
				(errcode(ERRCODE_PROGRAM_LIMIT_EXCEEDED),
				 errmsg("intvec cannot have more than %d dimensions", INTVEC_MAX_DIM)));
}

/*
 * Check value is in range for int8 and convert to int8
 */
static inline int8
CheckElementValue(long val)
{
	if (val < -128 || val > 127)
		ereport(ERROR,
				(errcode(ERRCODE_NUMERIC_VALUE_OUT_OF_RANGE),
				 errmsg("\"%ld\" is out of range for type intvec", val)));
	return (int8) val;
}

/*
 * Convert a float8 to an int8 element, erroring on out of range.
 *
 * Mirrors PG's built-in float8 -> int8 conversion (Float8ToInt8): round to
 * nearest and error on NaN/infinity or values outside the intvec element
 * range [-128, 127].
 */
static inline int8
Float8ToInt8(double val)
{
	double		rounded;

	if (unlikely(isnan(val) || isinf(val)))
		ereport(ERROR,
				(errcode(ERRCODE_NUMERIC_VALUE_OUT_OF_RANGE),
				 errmsg("cannot convert NaN or infinity to type intvec")));

	rounded = rint(val);

	if (rounded < -128 || rounded > 127)
		ereport(ERROR,
				(errcode(ERRCODE_NUMERIC_VALUE_OUT_OF_RANGE),
				 errmsg("\"%g\" is out of range for type intvec", val)));

	return (int8) rounded;
}

/*
 * Allocate and initialize a new int vector
 */
IntVector  *
InitIntVector(int dim)
{
	IntVector  *result;
	Size		size;

	size = INTVEC_SIZE(dim);
	result = (IntVector *) palloc0(size);
	SET_VARSIZE(result, size);
	result->dim = dim;

	return result;
}

#if PG_VERSION_NUM >= 170000
#define intvec_isspace(ch) scanner_isspace(ch)
#else
static inline bool
intvec_isspace(char ch)
{
	if (ch == ' ' ||
		ch == '\t' ||
		ch == '\n' ||
		ch == '\r' ||
		ch == '\v' ||
		ch == '\f')
		return true;
	return false;
}
#endif

/*
 * Ensure valid element.  int8 is always within range [-128, 127] by
 * definition, so this is a no-op kept for symmetry with the other types.
 */
static inline void
CheckElement(int8 value)
{
	(void) value;
}

/*
 * Check if an int8 element is zero
 */
static inline bool
IntvecIsZero(int8 value)
{
	return value == 0;
}

/*
 * Check state array
 */
static float8 *
CheckStateArray(ArrayType * statearray, const char *caller)
{
	if (ARR_NDIM(statearray) != 1 ||
		ARR_DIMS(statearray)[0] < 1 ||
		ARR_HASNULL(statearray) ||
		ARR_ELEMTYPE(statearray) != FLOAT8OID)
		elog(ERROR, "%s: expected state array", caller);
	return (float8 *) ARR_DATA_PTR(statearray);
}

/*
 * Convert textual representation to internal representation
 */
FUNCTION_PREFIX PG_FUNCTION_INFO_V1(intvec_in);
Datum
intvec_in(PG_FUNCTION_ARGS)
{
	char	   *lit = PG_GETARG_CSTRING(0);
	int32		typmod = PG_GETARG_INT32(2);
	int8		x[INTVEC_MAX_DIM];
	int			dim = 0;
	char	   *pt = lit;
	IntVector  *result;

	while (intvec_isspace(*pt))
		pt++;

	if (*pt != '[')
		ereport(ERROR,
				(errcode(ERRCODE_INVALID_TEXT_REPRESENTATION),
				 errmsg("invalid input syntax for type intvec: \"%s\"", lit),
				 errdetail("Vector contents must start with \"[\".")));

	pt++;

	while (intvec_isspace(*pt))
		pt++;

	if (*pt == ']')
		ereport(ERROR,
				(errcode(ERRCODE_DATA_EXCEPTION),
				 errmsg("intvec must have at least 1 dimension")));

	for (;;)
	{
		long		val;
		char	   *stringEnd;

		if (dim == INTVEC_MAX_DIM)
			ereport(ERROR,
					(errcode(ERRCODE_PROGRAM_LIMIT_EXCEEDED),
					 errmsg("intvec cannot have more than %d dimensions", INTVEC_MAX_DIM)));

		while (intvec_isspace(*pt))
			pt++;

		/* Check for empty string */
		if (*pt == '\0')
			ereport(ERROR,
					(errcode(ERRCODE_INVALID_TEXT_REPRESENTATION),
					 errmsg("invalid input syntax for type intvec: \"%s\"", lit)));

		errno = 0;

		/* Postgres sets LC_NUMERIC to C on startup */
		val = strtol(pt, &stringEnd, 10);

		if (stringEnd == pt)
			ereport(ERROR,
					(errcode(ERRCODE_INVALID_TEXT_REPRESENTATION),
					 errmsg("invalid input syntax for type intvec: \"%s\"", lit)));

		/* Check for range error like int8in */
		if (errno == ERANGE)
			ereport(ERROR,
					(errcode(ERRCODE_NUMERIC_VALUE_OUT_OF_RANGE),
					 errmsg("\"%s\" is out of range for type intvec", pnstrdup(pt, stringEnd - pt))));

		x[dim] = CheckElementValue(val);
		dim++;

		pt = stringEnd;

		while (intvec_isspace(*pt))
			pt++;

		if (*pt == ',')
			pt++;
		else if (*pt == ']')
		{
			pt++;
			break;
		}
		else
			ereport(ERROR,
					(errcode(ERRCODE_INVALID_TEXT_REPRESENTATION),
					 errmsg("invalid input syntax for type intvec: \"%s\"", lit)));
	}

	/* Only whitespace is allowed after the closing brace */
	while (intvec_isspace(*pt))
		pt++;

	if (*pt != '\0')
		ereport(ERROR,
				(errcode(ERRCODE_INVALID_TEXT_REPRESENTATION),
				 errmsg("invalid input syntax for type intvec: \"%s\"", lit),
				 errdetail("Junk after closing right brace.")));

	CheckDim(dim);
	CheckExpectedDim(typmod, dim);

	result = InitIntVector(dim);
	for (int i = 0; i < dim; i++)
		result->x[i] = x[i];

	PG_RETURN_POINTER(result);
}

/*
 * Convert internal representation to textual representation
 */
FUNCTION_PREFIX PG_FUNCTION_INFO_V1(intvec_out);
Datum
intvec_out(PG_FUNCTION_ARGS)
{
	IntVector  *vector = PG_GETARG_INTVEC_P(0);
	int			dim = vector->dim;
	char	   *buf;
	char	   *ptr;

	/*
	 * Need:
	 *
	 * dim * 4 bytes for integer (up to "-128", 3 digits plus sign)
	 *
	 * max(dim - 1, 0) bytes for separator
	 *
	 * 3 bytes for [, ], and \0
	 */
	buf = (char *) palloc(add_size(mul_size(5, dim), 3));
	ptr = buf;

	*ptr++ = '[';

	for (int i = 0; i < dim; i++)
	{
		if (i > 0)
			*ptr++ = ',';

		pg_ltoa((long) vector->x[i], ptr);
		ptr += strlen(ptr);
	}

	*ptr++ = ']';
	*ptr = '\0';

	PG_FREE_IF_COPY(vector, 0);
	PG_RETURN_CSTRING(buf);
}

/*
 * Convert type modifier
 */
FUNCTION_PREFIX PG_FUNCTION_INFO_V1(intvec_typmod_in);
Datum
intvec_typmod_in(PG_FUNCTION_ARGS)
{
	ArrayType  *ta = PG_GETARG_ARRAYTYPE_P(0);
	int32	   *tl;
	int			n;

	tl = ArrayGetIntegerTypmods(ta, &n);

	if (n != 1)
		ereport(ERROR,
				(errcode(ERRCODE_INVALID_PARAMETER_VALUE),
				 errmsg("invalid type modifier")));

	if (*tl < 1)
		ereport(ERROR,
				(errcode(ERRCODE_INVALID_PARAMETER_VALUE),
				 errmsg("dimensions for type intvec must be at least 1")));

	if (*tl > INTVEC_MAX_DIM)
		ereport(ERROR,
				(errcode(ERRCODE_INVALID_PARAMETER_VALUE),
				 errmsg("dimensions for type intvec cannot exceed %d", INTVEC_MAX_DIM)));

	PG_RETURN_INT32(*tl);
}

/*
 * Convert external binary representation to internal representation
 */
FUNCTION_PREFIX PG_FUNCTION_INFO_V1(intvec_recv);
Datum
intvec_recv(PG_FUNCTION_ARGS)
{
	StringInfo	buf = (StringInfo) PG_GETARG_POINTER(0);
	int32		typmod = PG_GETARG_INT32(2);
	IntVector  *result;
	int16		dim;
	int16		unused;

	dim = pq_getmsgint(buf, sizeof(int16));
	unused = pq_getmsgint(buf, sizeof(int16));

	CheckDim(dim);
	CheckExpectedDim(typmod, dim);

	if (unused != 0)
		ereport(ERROR,
				(errcode(ERRCODE_DATA_EXCEPTION),
				 errmsg("expected unused to be 0, not %d", unused)));

	result = InitIntVector(dim);
	for (int i = 0; i < dim; i++)
	{
		result->x[i] = (int8) pq_getmsgbyte(buf);
		CheckElement(result->x[i]);
	}

	PG_RETURN_POINTER(result);
}

/*
 * Convert internal representation to the external binary representation
 */
FUNCTION_PREFIX PG_FUNCTION_INFO_V1(intvec_send);
Datum
intvec_send(PG_FUNCTION_ARGS)
{
	IntVector  *vec = PG_GETARG_INTVEC_P(0);
	StringInfoData buf;

	pq_begintypsend(&buf);
	pq_sendint16(&buf, vec->dim);
	pq_sendint16(&buf, vec->unused);
	for (int i = 0; i < vec->dim; i++)
		pq_sendbyte(&buf, (char) vec->x[i]);

	PG_RETURN_BYTEA_P(pq_endtypsend(&buf));
}

/*
 * Convert int vector to int vector
 * This is needed to check the type modifier
 */
FUNCTION_PREFIX PG_FUNCTION_INFO_V1(intvec);
Datum
intvec(PG_FUNCTION_ARGS)
{
	IntVector  *vec = PG_GETARG_INTVEC_P(0);
	int32		typmod = PG_GETARG_INT32(1);

	CheckExpectedDim(typmod, vec->dim);

	PG_RETURN_POINTER(vec);
}

/*
 * Convert array to int vector
 */
FUNCTION_PREFIX PG_FUNCTION_INFO_V1(array_to_intvec);
Datum
array_to_intvec(PG_FUNCTION_ARGS)
{
	ArrayType  *array = PG_GETARG_ARRAYTYPE_P(0);
	int32		typmod = PG_GETARG_INT32(1);
	IntVector  *result;
	int16		typlen;
	bool		typbyval;
	char		typalign;
	Datum	   *elemsp;
	int			nelemsp;

	if (ARR_NDIM(array) > 1)
		ereport(ERROR,
				(errcode(ERRCODE_DATA_EXCEPTION),
				 errmsg("array must be 1-D")));

	if (ARR_HASNULL(array) && array_contains_nulls(array))
		ereport(ERROR,
				(errcode(ERRCODE_NULL_VALUE_NOT_ALLOWED),
				 errmsg("array must not contain nulls")));

	get_typlenbyvalalign(ARR_ELEMTYPE(array), &typlen, &typbyval, &typalign);
	deconstruct_array(array, ARR_ELEMTYPE(array), typlen, typbyval, typalign, &elemsp, NULL, &nelemsp);

	CheckDim(nelemsp);
	CheckExpectedDim(typmod, nelemsp);

	result = InitIntVector(nelemsp);

	if (ARR_ELEMTYPE(array) == INT4OID)
	{
		for (int i = 0; i < nelemsp; i++)
			result->x[i] = CheckElementValue(DatumGetInt32(elemsp[i]));
	}
	else if (ARR_ELEMTYPE(array) == FLOAT8OID)
	{
		for (int i = 0; i < nelemsp; i++)
			result->x[i] = Float8ToInt8(DatumGetFloat8(elemsp[i]));
	}
	else if (ARR_ELEMTYPE(array) == FLOAT4OID)
	{
		for (int i = 0; i < nelemsp; i++)
			result->x[i] = Float8ToInt8((double) DatumGetFloat4(elemsp[i]));
	}
	else if (ARR_ELEMTYPE(array) == NUMERICOID)
	{
		for (int i = 0; i < nelemsp; i++)
			result->x[i] = Float8ToInt8((double) DatumGetFloat4(DirectFunctionCall1(numeric_float4, elemsp[i])));
	}
	else
	{
		ereport(ERROR,
				(errcode(ERRCODE_DATA_EXCEPTION),
				 errmsg("unsupported array type")));
	}

	/*
	 * Free allocation from deconstruct_array. Do not free individual elements
	 * when pass-by-reference since they point to original array.
	 */
	pfree(elemsp);

	PG_RETURN_POINTER(result);
}

/*
 * Convert int vector to float4[]
 */
FUNCTION_PREFIX PG_FUNCTION_INFO_V1(intvec_to_float4);
Datum
intvec_to_float4(PG_FUNCTION_ARGS)
{
	IntVector  *vec = PG_GETARG_INTVEC_P(0);
	Datum	   *datums;
	ArrayType  *result;

	datums = palloc_array_checked(Datum, vec->dim);

	for (int i = 0; i < vec->dim; i++)
		datums[i] = Float4GetDatum((float4) vec->x[i]);

	/* Use TYPALIGN_INT for float4 */
	result = construct_array(datums, vec->dim, FLOAT4OID, sizeof(float4), true, TYPALIGN_INT);

	pfree(datums);

	PG_RETURN_POINTER(result);
}

/*
 * Convert int vector to int4[]
 */
FUNCTION_PREFIX PG_FUNCTION_INFO_V1(intvec_to_int4);
Datum
intvec_to_int4(PG_FUNCTION_ARGS)
{
	IntVector  *vec = PG_GETARG_INTVEC_P(0);
	Datum	   *datums;
	ArrayType  *result;

	datums = palloc_array_checked(Datum, vec->dim);

	for (int i = 0; i < vec->dim; i++)
		datums[i] = Int32GetDatum((int32) vec->x[i]);

	/* Use TYPALIGN_INT for int4 */
	result = construct_array(datums, vec->dim, INT4OID, sizeof(int32), true, TYPALIGN_INT);

	pfree(datums);

	PG_RETURN_POINTER(result);
}

/*
 * Convert vector to int vector
 */
FUNCTION_PREFIX PG_FUNCTION_INFO_V1(vector_to_intvec);
Datum
vector_to_intvec(PG_FUNCTION_ARGS)
{
	Vector	   *vec = PG_GETARG_VECTOR_P(0);
	int32		typmod = PG_GETARG_INT32(1);
	IntVector  *result;

	CheckDim(vec->dim);
	CheckExpectedDim(typmod, vec->dim);

	result = InitIntVector(vec->dim);

	for (int i = 0; i < vec->dim; i++)
		result->x[i] = Float8ToInt8((double) vec->x[i]);

	PG_RETURN_POINTER(result);
}

/*
 * Convert int vector to vector
 */
FUNCTION_PREFIX PG_FUNCTION_INFO_V1(intvec_to_vector);
Datum
intvec_to_vector(PG_FUNCTION_ARGS)
{
	IntVector  *vec = PG_GETARG_INTVEC_P(0);
	int32		typmod = PG_GETARG_INT32(1);
	Vector	   *result;

	CheckDim(vec->dim);
	CheckExpectedDim(typmod, vec->dim);

	result = InitVector(vec->dim);

	for (int i = 0; i < vec->dim; i++)
		result->x[i] = (float4) vec->x[i];

	PG_RETURN_POINTER(result);
}

/*
 * Exact integer sums used by block floating point distances.
 *
 * saa = sum ax[i]^2, sbb = sum bx[i]^2, sab = sum ax[i]*bx[i]
 */
static void
IntvecSums(int dim, int8 *ax, int8 *bx, int64 *saa, int64 *sbb, int64 *sab)
{
	int64		aa = 0;
	int64		bb = 0;
	int64		ab = 0;

	for (int i = 0; i < dim; i++)
	{
		int64		a = ax[i];
		int64		b = bx[i];

		aa += a * a;
		bb += b * b;
		ab += a * b;
	}

	*saa = aa;
	*sbb = bb;
	*sab = ab;
}

/*
 * Exact dot product for callers that do not need the squared norms.
 */
static int64
IntvecDot(int dim, int8 *ax, int8 *bx)
{
	int64		ab = 0;

	for (int i = 0; i < dim; i++)
		ab += (int64) ax[i] * (int64) bx[i];

	return ab;
}

static double
IntvecL1Scaled(int dim, int8 *ax, int8 *bx, double sa, double sb)
{
	double		sum = 0.0;

	for (int i = 0; i < dim; i++)
		sum += fabs((double) ax[i] / sa - (double) bx[i] / sb);

	return sum;
}

/*
 * Block-encode float values for index use.
 *
 * Each component becomes round(x[i] * S), where S = 127 / max|x[i]| fills
 * the int8 range, and S is stored in the unused field. All-zero input is
 * encoded as zeros with no scale.
 */
void
IntvecBlockEncode(IntVector *vec, int dim, const double *x)
{
	double		maxabs = 0.0;
	double		scale;

	vec->dim = dim;

	for (int i = 0; i < dim; i++)
	{
		double		val = fabs(x[i]);

		if (val > maxabs)
			maxabs = val;
	}

	/* Zero vector: leave as zeros with no scale */
	if (maxabs == 0)
	{
		vec->unused = 0;
		for (int i = 0; i < dim; i++)
			vec->x[i] = 0;
		return;
	}

	scale = 127.0 / maxabs;
	if (scale > 65504.0)
		scale = 65504.0;
	else if (scale < 1.0)
		scale = 1.0;

	IntvecSetScale(vec, scale);

	for (int i = 0; i < dim; i++)
	{
		double		val = rint(x[i] * scale);

		vec->x[i] = val > 127 ? 127 : (val < -128 ? -128 : (int8) val);
	}
}

/*
 * Normalize a vector and block-encode it for index use.
 *
 * Each component becomes round(x[i] / norm * S), where S = 127 / max|x[i]/norm|
 * fills the int8 range, and S is stored in the unused field. Unlike the SQL
 * l2_normalize(), this preserves direction in high dimensions instead of
 * rounding every small component to zero.
 */
FUNCTION_PREFIX Datum
intvec_l2_normalize_block(PG_FUNCTION_ARGS)
{
	IntVector  *a = PG_GETARG_INTVEC_P(0);
	int8	   *ax = a->x;
	double		norm = 0.0;
	double	   *values;
	IntVector  *result;

	result = InitIntVector(a->dim);

	for (int i = 0; i < a->dim; i++)
		norm += (double) ax[i] * (double) ax[i];

	norm = sqrt(norm);

	/* Zero vector: leave as zeros with no scale */
	if (norm == 0)
		PG_RETURN_POINTER(result);

	values = palloc_array_checked(double, a->dim);

	for (int i = 0; i < a->dim; i++)
		values[i] = (double) ax[i] / norm;

	IntvecBlockEncode(result, a->dim, values);
	pfree(values);

	PG_RETURN_POINTER(result);
}

/*
 * Get the L2 distance between int vectors
 */
FUNCTION_PREFIX PG_FUNCTION_INFO_V1(intvec_l2_distance);
Datum
intvec_l2_distance(PG_FUNCTION_ARGS)
{
	IntVector  *a = PG_GETARG_INTVEC_P(0);
	IntVector  *b = PG_GETARG_INTVEC_P(1);
	double		sa;
	double		sb;
	double		distance;

	CheckDims(a, b);

	sa = IntvecGetScale(a);
	sb = IntvecGetScale(b);

	if (sa == 1.0 && sb == 1.0)
		distance = sqrt((double) IntvecL2SquaredDistance(a->dim, a->x, b->x));
	else
	{
		int64		saa;
		int64		sbb;
		int64		sab;
		double		d2;

		IntvecSums(a->dim, a->x, b->x, &saa, &sbb, &sab);
		d2 = (double) saa / (sa * sa) + (double) sbb / (sb * sb) -
			2.0 * (double) sab / (sa * sb);
		distance = d2 > 0 ? sqrt(d2) : 0;
	}

	PG_RETURN_FLOAT8(distance);
}

/*
 * Get the L2 squared distance between int vectors
 */
FUNCTION_PREFIX PG_FUNCTION_INFO_V1(intvec_l2_squared_distance);
Datum
intvec_l2_squared_distance(PG_FUNCTION_ARGS)
{
	IntVector  *a = PG_GETARG_INTVEC_P(0);
	IntVector  *b = PG_GETARG_INTVEC_P(1);
	double		sa;
	double		sb;
	double		distance;

	CheckDims(a, b);

	sa = IntvecGetScale(a);
	sb = IntvecGetScale(b);

	if (sa == 1.0 && sb == 1.0)
		distance = (double) IntvecL2SquaredDistance(a->dim, a->x, b->x);
	else
	{
		int64		saa;
		int64		sbb;
		int64		sab;

		IntvecSums(a->dim, a->x, b->x, &saa, &sbb, &sab);
		distance = (double) saa / (sa * sa) + (double) sbb / (sb * sb) -
			2.0 * (double) sab / (sa * sb);
		if (distance < 0)
			distance = 0;
	}

	PG_RETURN_FLOAT8(distance);
}

/*
 * Get the inner product of two int vectors
 */
FUNCTION_PREFIX PG_FUNCTION_INFO_V1(intvec_inner_product);
Datum
intvec_inner_product(PG_FUNCTION_ARGS)
{
	IntVector  *a = PG_GETARG_INTVEC_P(0);
	IntVector  *b = PG_GETARG_INTVEC_P(1);
	double		sa;
	double		sb;
	double		result;

	CheckDims(a, b);

	sa = IntvecGetScale(a);
	sb = IntvecGetScale(b);

	if (sa == 1.0 && sb == 1.0)
		result = (double) IntvecInnerProduct(a->dim, a->x, b->x);
	else
		result = (double) IntvecDot(a->dim, a->x, b->x) / (sa * sb);

	PG_RETURN_FLOAT8(result);
}

/*
 * Get the negative inner product of two int vectors
 */
FUNCTION_PREFIX PG_FUNCTION_INFO_V1(intvec_negative_inner_product);
Datum
intvec_negative_inner_product(PG_FUNCTION_ARGS)
{
	IntVector  *a = PG_GETARG_INTVEC_P(0);
	IntVector  *b = PG_GETARG_INTVEC_P(1);
	double		sa;
	double		sb;
	double		result;

	CheckDims(a, b);

	sa = IntvecGetScale(a);
	sb = IntvecGetScale(b);

	if (sa == 1.0 && sb == 1.0)
		result = (double) -IntvecInnerProduct(a->dim, a->x, b->x);
	else
		result = -(double) IntvecDot(a->dim, a->x, b->x) / (sa * sb);

	PG_RETURN_FLOAT8(result);
}

/*
 * Get the cosine distance between two int vectors
 */
FUNCTION_PREFIX PG_FUNCTION_INFO_V1(intvec_cosine_distance);
Datum
intvec_cosine_distance(PG_FUNCTION_ARGS)
{
	IntVector  *a = PG_GETARG_INTVEC_P(0);
	IntVector  *b = PG_GETARG_INTVEC_P(1);
	double		similarity;

	CheckDims(a, b);

	similarity = IntvecCosineSimilarity(a->dim, a->x, b->x);

#ifdef _MSC_VER
	/* /fp:fast may not propagate NaN */
	if (isnan(similarity))
		PG_RETURN_FLOAT8(NAN);
#endif

	/* Keep in range */
	if (similarity > 1)
		similarity = 1;
	else if (similarity < -1)
		similarity = -1;

	PG_RETURN_FLOAT8(1 - similarity);
}

/*
 * Get the distance for spherical k-means
 * Currently uses angular distance since needs to satisfy triangle inequality
 * Assumes inputs are unit vectors (skips norm)
 */
FUNCTION_PREFIX PG_FUNCTION_INFO_V1(intvec_spherical_distance);
Datum
intvec_spherical_distance(PG_FUNCTION_ARGS)
{
	IntVector  *a = PG_GETARG_INTVEC_P(0);
	IntVector  *b = PG_GETARG_INTVEC_P(1);
	double		sa;
	double		sb;
	double		distance;

	CheckDims(a, b);

	sa = IntvecGetScale(a);
	sb = IntvecGetScale(b);

	if (sa == 1.0 && sb == 1.0)
		distance = (double) IntvecInnerProduct(a->dim, a->x, b->x);
	else
		distance = (double) IntvecDot(a->dim, a->x, b->x) / (sa * sb);

	/* Prevent NaN with acos with loss of precision */
	if (distance > 1)
		distance = 1;
	else if (distance < -1)
		distance = -1;

	PG_RETURN_FLOAT8(acos(distance) / M_PI);
}

/*
 * Get the L1 distance between two int vectors
 */
FUNCTION_PREFIX PG_FUNCTION_INFO_V1(intvec_l1_distance);
Datum
intvec_l1_distance(PG_FUNCTION_ARGS)
{
	IntVector  *a = PG_GETARG_INTVEC_P(0);
	IntVector  *b = PG_GETARG_INTVEC_P(1);
	double		sa;
	double		sb;
	double		distance;

	CheckDims(a, b);

	sa = IntvecGetScale(a);
	sb = IntvecGetScale(b);

	if (sa == 1.0 && sb == 1.0)
		distance = (double) IntvecL1Distance(a->dim, a->x, b->x);
	else
		distance = IntvecL1Scaled(a->dim, a->x, b->x, sa, sb);

	PG_RETURN_FLOAT8(distance);
}

/*
 * Get the dimensions of an int vector
 */
FUNCTION_PREFIX PG_FUNCTION_INFO_V1(intvec_vector_dims);
Datum
intvec_vector_dims(PG_FUNCTION_ARGS)
{
	IntVector  *a = PG_GETARG_INTVEC_P(0);

	PG_RETURN_INT32(a->dim);
}

/*
 * Get the L2 norm of an int vector
 */
FUNCTION_PREFIX PG_FUNCTION_INFO_V1(intvec_l2_norm);
Datum
intvec_l2_norm(PG_FUNCTION_ARGS)
{
	IntVector  *a = PG_GETARG_INTVEC_P(0);
	int8	   *ax = a->x;
	double		scale;
	int64		sum = 0;

	scale = IntvecGetScale(a);

	/* Auto-vectorized */
	for (int i = 0; i < a->dim; i++)
		sum += (int64) ax[i] * (int64) ax[i];

	PG_RETURN_FLOAT8(sqrt((double) sum) / scale);
}

/*
 * Normalize an int vector with the L2 norm
 */
FUNCTION_PREFIX PG_FUNCTION_INFO_V1(intvec_l2_normalize);
Datum
intvec_l2_normalize(PG_FUNCTION_ARGS)
{
	IntVector  *a = PG_GETARG_INTVEC_P(0);
	int8	   *ax = a->x;
	double		norm = 0;
	IntVector  *result;
	int8	   *rx;

	result = InitIntVector(a->dim);
	rx = result->x;

	/* Auto-vectorized */
	for (int i = 0; i < a->dim; i++)
		norm += (double) ax[i] * (double) ax[i];

	norm = sqrt(norm);

	/* Return zero vector for zero norm */
	if (norm > 0)
	{
		for (int i = 0; i < a->dim; i++)
			rx[i] = Float8ToInt8((double) ax[i] / norm);
	}

	PG_RETURN_POINTER(result);
}

/*
 * Add int vectors
 */
FUNCTION_PREFIX PG_FUNCTION_INFO_V1(intvec_add);
Datum
intvec_add(PG_FUNCTION_ARGS)
{
	IntVector  *a = PG_GETARG_INTVEC_P(0);
	IntVector  *b = PG_GETARG_INTVEC_P(1);
	int8	   *ax = a->x;
	int8	   *bx = b->x;
	IntVector  *result;
	int8	   *rx;

	CheckDims(a, b);

	result = InitIntVector(a->dim);
	rx = result->x;

	/* Auto-vectorized */
	for (int i = 0, imax = a->dim; i < imax; i++)
		rx[i] = CheckElementValue((int) ax[i] + (int) bx[i]);

	PG_RETURN_POINTER(result);
}

/*
 * Subtract int vectors
 */
FUNCTION_PREFIX PG_FUNCTION_INFO_V1(intvec_sub);
Datum
intvec_sub(PG_FUNCTION_ARGS)
{
	IntVector  *a = PG_GETARG_INTVEC_P(0);
	IntVector  *b = PG_GETARG_INTVEC_P(1);
	int8	   *ax = a->x;
	int8	   *bx = b->x;
	IntVector  *result;
	int8	   *rx;

	CheckDims(a, b);

	result = InitIntVector(a->dim);
	rx = result->x;

	/* Auto-vectorized */
	for (int i = 0, imax = a->dim; i < imax; i++)
		rx[i] = CheckElementValue((int) ax[i] - (int) bx[i]);

	PG_RETURN_POINTER(result);
}

/*
 * Multiply int vectors
 */
FUNCTION_PREFIX PG_FUNCTION_INFO_V1(intvec_mul);
Datum
intvec_mul(PG_FUNCTION_ARGS)
{
	IntVector  *a = PG_GETARG_INTVEC_P(0);
	IntVector  *b = PG_GETARG_INTVEC_P(1);
	int8	   *ax = a->x;
	int8	   *bx = b->x;
	IntVector  *result;
	int8	   *rx;

	CheckDims(a, b);

	result = InitIntVector(a->dim);
	rx = result->x;

	/* Auto-vectorized */
	for (int i = 0, imax = a->dim; i < imax; i++)
		rx[i] = CheckElementValue((int) ax[i] * (int) bx[i]);

	PG_RETURN_POINTER(result);
}

/*
 * Concatenate int vectors
 */
FUNCTION_PREFIX PG_FUNCTION_INFO_V1(intvec_concat);
Datum
intvec_concat(PG_FUNCTION_ARGS)
{
	IntVector  *a = PG_GETARG_INTVEC_P(0);
	IntVector  *b = PG_GETARG_INTVEC_P(1);
	IntVector  *result;
	int			dim = a->dim + b->dim;

	CheckDim(dim);
	result = InitIntVector(dim);

	for (int i = 0; i < a->dim; i++)
		result->x[i] = a->x[i];

	for (int i = 0; i < b->dim; i++)
		result->x[i + a->dim] = b->x[i];

	PG_RETURN_POINTER(result);
}

/*
 * Get a subvector
 */
FUNCTION_PREFIX PG_FUNCTION_INFO_V1(intvec_subvector);
Datum
intvec_subvector(PG_FUNCTION_ARGS)
{
	IntVector  *a = PG_GETARG_INTVEC_P(0);
	int32		start = PG_GETARG_INT32(1);
	int32		count = PG_GETARG_INT32(2);
	int32		end;
	int8	   *ax = a->x;
	IntVector  *result;
	int32		dim;

	if (count < 1)
		ereport(ERROR,
				(errcode(ERRCODE_DATA_EXCEPTION),
				 errmsg("intvec must have at least 1 dimension")));

	/*
	 * Check if (start + count > a->dim), avoiding integer overflow. a->dim
	 * and count are both positive, so a->dim - count won't overflow.
	 */
	if (start > a->dim - count)
		end = a->dim + 1;
	else
		end = start + count;

	/* Indexing starts at 1, like substring */
	if (start < 1)
		start = 1;
	else if (start > a->dim)
		ereport(ERROR,
				(errcode(ERRCODE_DATA_EXCEPTION),
				 errmsg("intvec must have at least 1 dimension")));

	dim = end - start;
	CheckDim(dim);
	result = InitIntVector(dim);

	for (int i = 0; i < dim; i++)
		result->x[i] = ax[start - 1 + i];

	PG_RETURN_POINTER(result);
}

/*
 * Internal helper to compare int vectors
 */
static int
intvec_cmp_internal(IntVector * a, IntVector * b)
{
	int			dim = Min(a->dim, b->dim);

	/* Check values before dimensions to be consistent with Postgres arrays */
	for (int i = 0; i < dim; i++)
	{
		if (a->x[i] < b->x[i])
			return -1;

		if (a->x[i] > b->x[i])
			return 1;
	}

	if (a->dim < b->dim)
		return -1;

	if (a->dim > b->dim)
		return 1;

	return 0;
}

/*
 * Less than
 */
FUNCTION_PREFIX PG_FUNCTION_INFO_V1(intvec_lt);
Datum
intvec_lt(PG_FUNCTION_ARGS)
{
	IntVector  *a = PG_GETARG_INTVEC_P(0);
	IntVector  *b = PG_GETARG_INTVEC_P(1);

	PG_RETURN_BOOL(intvec_cmp_internal(a, b) < 0);
}

/*
 * Less than or equal
 */
FUNCTION_PREFIX PG_FUNCTION_INFO_V1(intvec_le);
Datum
intvec_le(PG_FUNCTION_ARGS)
{
	IntVector  *a = PG_GETARG_INTVEC_P(0);
	IntVector  *b = PG_GETARG_INTVEC_P(1);

	PG_RETURN_BOOL(intvec_cmp_internal(a, b) <= 0);
}

/*
 * Equal
 */
FUNCTION_PREFIX PG_FUNCTION_INFO_V1(intvec_eq);
Datum
intvec_eq(PG_FUNCTION_ARGS)
{
	IntVector  *a = PG_GETARG_INTVEC_P(0);
	IntVector  *b = PG_GETARG_INTVEC_P(1);

	PG_RETURN_BOOL(intvec_cmp_internal(a, b) == 0);
}

/*
 * Not equal
 */
FUNCTION_PREFIX PG_FUNCTION_INFO_V1(intvec_ne);
Datum
intvec_ne(PG_FUNCTION_ARGS)
{
	IntVector  *a = PG_GETARG_INTVEC_P(0);
	IntVector  *b = PG_GETARG_INTVEC_P(1);

	PG_RETURN_BOOL(intvec_cmp_internal(a, b) != 0);
}

/*
 * Greater than or equal
 */
FUNCTION_PREFIX PG_FUNCTION_INFO_V1(intvec_ge);
Datum
intvec_ge(PG_FUNCTION_ARGS)
{
	IntVector  *a = PG_GETARG_INTVEC_P(0);
	IntVector  *b = PG_GETARG_INTVEC_P(1);

	PG_RETURN_BOOL(intvec_cmp_internal(a, b) >= 0);
}

/*
 * Greater than
 */
FUNCTION_PREFIX PG_FUNCTION_INFO_V1(intvec_gt);
Datum
intvec_gt(PG_FUNCTION_ARGS)
{
	IntVector  *a = PG_GETARG_INTVEC_P(0);
	IntVector  *b = PG_GETARG_INTVEC_P(1);

	PG_RETURN_BOOL(intvec_cmp_internal(a, b) > 0);
}

/*
 * Compare int vectors
 */
FUNCTION_PREFIX PG_FUNCTION_INFO_V1(intvec_cmp);
Datum
intvec_cmp(PG_FUNCTION_ARGS)
{
	IntVector  *a = PG_GETARG_INTVEC_P(0);
	IntVector  *b = PG_GETARG_INTVEC_P(1);

	PG_RETURN_INT32(intvec_cmp_internal(a, b));
}

/*
 * Accumulate int vectors
 */
FUNCTION_PREFIX PG_FUNCTION_INFO_V1(intvec_accum);
Datum
intvec_accum(PG_FUNCTION_ARGS)
{
	ArrayType  *statearray = PG_GETARG_ARRAYTYPE_P(0);
	IntVector  *newval = PG_GETARG_INTVEC_P(1);
	float8	   *statevalues;
	int			dim;
	bool		newarr;
	float8		n;
	Datum	   *statedatums;
	int8	   *x = newval->x;
	ArrayType  *result;

	/* Check array before using */
	statevalues = CheckStateArray(statearray, "intvec_accum");
	dim = STATE_DIMS(statearray);
	newarr = dim == 0;

	if (newarr)
		dim = newval->dim;
	else
		CheckExpectedDim(dim, newval->dim);

	n = statevalues[0] + 1.0;

	statedatums = CreateStateDatums(dim);
	statedatums[0] = Float8GetDatum(n);

	if (newarr)
	{
		for (int i = 0; i < dim; i++)
			statedatums[i + 1] = Float8GetDatum((double) x[i]);
	}
	else
	{
		for (int i = 0; i < dim; i++)
		{
			double		v = statevalues[i + 1] + (double) x[i];

			/* Check for overflow */
			if (isinf(v))
				float_overflow_error();

			statedatums[i + 1] = Float8GetDatum(v);
		}
	}

	/* Use float8 array like float4_accum */
	result = construct_array(statedatums, dim + 1,
							 FLOAT8OID,
							 sizeof(float8), FLOAT8PASSBYVAL, TYPALIGN_DOUBLE);

	pfree(statedatums);

	PG_RETURN_ARRAYTYPE_P(result);
}

/*
 * Average int vectors
 */
FUNCTION_PREFIX PG_FUNCTION_INFO_V1(intvec_avg);
Datum
intvec_avg(PG_FUNCTION_ARGS)
{
	ArrayType  *statearray = PG_GETARG_ARRAYTYPE_P(0);
	float8	   *statevalues;
	float8		n;
	int			dim;
	IntVector  *result;

	/* Check array before using */
	statevalues = CheckStateArray(statearray, "intvec_avg");
	n = statevalues[0];

	/* SQL defines AVG of no values to be NULL */
	if (n == 0.0)
		PG_RETURN_NULL();

	/* Create int vector */
	dim = STATE_DIMS(statearray);
	CheckDim(dim);
	result = InitIntVector(dim);
	for (int i = 0; i < dim; i++)
		result->x[i] = Float8ToInt8(statevalues[i + 1] / n);

	PG_RETURN_POINTER(result);
}

/*
 * Combine int vector states
 */
FUNCTION_PREFIX PG_FUNCTION_INFO_V1(intvec_combine);
Datum
intvec_combine(PG_FUNCTION_ARGS)
{
	ArrayType  *statearray1 = PG_GETARG_ARRAYTYPE_P(0);
	ArrayType  *statearray2 = PG_GETARG_ARRAYTYPE_P(1);
	float8	   *statevalues1;
	float8	   *statevalues2;
	float8		n1;
	float8		n2;
	int			dim;
	int			dim1;
	int			dim2;
	Datum	   *statedatums;
	ArrayType  *result;

	/* Check arrays before using */
	statevalues1 = CheckStateArray(statearray1, "intvec_combine");
	statevalues2 = CheckStateArray(statearray2, "intvec_combine");

	n1 = statevalues1[0];
	n2 = statevalues2[0];

	dim1 = STATE_DIMS(statearray1);
	dim2 = STATE_DIMS(statearray2);

	if (dim1 == 0 && dim2 == 0)
	{
		dim = 0;
		statedatums = CreateStateDatums(dim);
	}
	else if (dim1 == 0)
	{
		dim = dim2;
		CheckDim(dim);
		statedatums = CreateStateDatums(dim);
		for (int i = 0; i < dim; i++)
			statedatums[i + 1] = Float8GetDatum(statevalues2[i + 1]);
	}
	else if (dim2 == 0)
	{
		dim = dim1;
		CheckDim(dim);
		statedatums = CreateStateDatums(dim);
		for (int i = 0; i < dim; i++)
			statedatums[i + 1] = Float8GetDatum(statevalues1[i + 1]);
	}
	else
	{
		dim = dim1;
		CheckDim(dim);
		CheckExpectedDim(dim, dim2);

		statedatums = CreateStateDatums(dim);
		for (int i = 0; i < dim; i++)
		{
			float8		v = statevalues1[i + 1] + statevalues2[i + 1];

			/* Check for overflow */
			if (isinf(v))
				float_overflow_error();

			statedatums[i + 1] = Float8GetDatum(v);
		}
	}

	statedatums[0] = Float8GetDatum(n1 + n2);

	result = construct_array(statedatums, dim + 1,
							 FLOAT8OID,
							 sizeof(float8), FLOAT8PASSBYVAL, TYPALIGN_DOUBLE);

	pfree(statedatums);

	PG_RETURN_ARRAYTYPE_P(result);
}
