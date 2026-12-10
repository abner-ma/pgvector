#ifndef INTVEC_H
#define INTVEC_H

#include <stdint.h>
#include <string.h>

#include "fmgr.h"
#include "halfutils.h"
#include "utils/palloc.h"

#if PG_VERSION_NUM < 190000
#include "storage/shmem.h"		/* for add_size()/mul_size() in some versions */
#endif

/* We use two types of dispatching: intrinsics and target_clones */
/* TODO Move to better place */
#ifndef DISABLE_DISPATCH
/* Only enable for more recent compilers to keep build process simple */
#if defined(__x86_64__) && defined(__GNUC__) && __GNUC__ >= 9
#define USE_DISPATCH
#elif defined(__x86_64__) && defined(__clang_major__) && __clang_major__ >= 7
#define USE_DISPATCH
#elif defined(_M_AMD64) && defined(_MSC_VER) && _MSC_VER >= 1920
#define USE_DISPATCH
#endif
#endif

/* target_clones requires glibc */
#if defined(USE_DISPATCH) && defined(__gnu_linux__) && defined(__has_attribute)
/* Use separate line for portability */
#if __has_attribute(target_clones)
#define USE_TARGET_CLONES
#endif
#endif

/* Apple clang check needed for universal binaries on Mac */
#if defined(USE_DISPATCH) && (defined(HAVE__GET_CPUID) || defined(__apple_build_version__))
#define USE__GET_CPUID
#endif

/*
 * Only x86 has AVX2 kernels. halfvec.h defines USE_DISPATCH on aarch64
 * too, so check the architecture explicitly to avoid compiling x86
 * intrinsics there.
 */
#if defined(USE_DISPATCH) && (defined(__x86_64__) || defined(_M_AMD64))
#define INTVEC_DISPATCH
#endif

#define INTVEC_MAX_DIM 16000

#define INTVEC_SIZE(_dim)		add_size(offsetof(IntVector, x), mul_size(sizeof(int8), _dim))
#define DatumGetIntVector(x)	((IntVector *) PG_DETOAST_DATUM(x))
#define PG_GETARG_INTVEC_P(x)	DatumGetIntVector(PG_GETARG_DATUM(x))
#define PG_RETURN_INTVEC_P(x)	PG_RETURN_POINTER(x)

typedef struct IntVector
{
	int32		vl_len_;		/* varlena header (do not touch directly!) */
	int16		dim;			/* number of dimensions */
	int16		unused;			/* reserved for future use, always zero */
	int8		x[FLEXIBLE_ARRAY_MEMBER];	/* int8 elements, 1 byte each */
}			IntVector;

IntVector  *InitIntVector(int dim);

/*
 * Block-encode float values for index use.
 *
 * Each component becomes round(x[i] * S), where S = 127 / max|x[i]| fills
 * the int8 range, and S is stored in the unused field. All-zero input is
 * encoded as zeros with no scale.
 */
void		IntvecBlockEncode(IntVector *vec, int dim, const double *x);

/*
 * Block floating point helpers for index-internal vectors.
 *
 * The `unused` field stores the IEEE binary16 bit pattern of a scale
 * multiplier S when a vector was normalized for an index: each component
 * is round(value * S), so the reconstructed value is component / S.
 * A value of 0 means no scale (S = 1.0), which is the case for all
 * user-facing intvec values and for raw (non-normalized) index entries.
 */
static inline double
IntvecGetScale(const IntVector *v)
{
	uint16		bits;
	half		h;

	if (v->unused == 0)
		return 1.0;

	bits = (uint16) v->unused;
	memcpy(&h, &bits, sizeof(h));

	return (double) HalfToFloat4(h);
}

static inline void
IntvecSetScale(IntVector *v, double scale)
{
	half		h;
	uint16		bits;

	h = Float4ToHalfUnchecked((float) scale);
	memcpy(&bits, &h, sizeof(bits));

	/* 0 is reserved to mean "no scale" */
	v->unused = (int16) (bits == 0 ? 0x0001 : bits);
}

/*
 * Normalize a vector and encode it as block floating point for index use.
 * Not exposed in SQL; referenced from the HNSW/IVFFlat support functions.
 */
extern PGDLLEXPORT Datum intvec_l2_normalize_block(PG_FUNCTION_ARGS);

#endif
