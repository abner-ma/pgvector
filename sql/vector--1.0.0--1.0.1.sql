-- complain if script is sourced in psql, rather than via CREATE EXTENSION
\echo Use "ALTER EXTENSION vector UPDATE TO '1.0.1'" to load this file. \quit

-- intvec type

CREATE TYPE intvec;

CREATE FUNCTION intvec_in(cstring, oid, integer) RETURNS intvec
	AS 'MODULE_PATHNAME' LANGUAGE C IMMUTABLE STRICT PARALLEL SAFE;

COMMENT ON FUNCTION intvec_in(cstring, oid, integer) IS 'I/O';

CREATE FUNCTION intvec_out(intvec) RETURNS cstring
	AS 'MODULE_PATHNAME' LANGUAGE C IMMUTABLE STRICT PARALLEL SAFE;

COMMENT ON FUNCTION intvec_out(intvec) IS 'I/O';

CREATE FUNCTION intvec_typmod_in(cstring[]) RETURNS integer
	AS 'MODULE_PATHNAME' LANGUAGE C IMMUTABLE STRICT PARALLEL SAFE;

COMMENT ON FUNCTION intvec_typmod_in(cstring[]) IS 'I/O typmod';

CREATE FUNCTION intvec_recv(internal, oid, integer) RETURNS intvec
	AS 'MODULE_PATHNAME' LANGUAGE C IMMUTABLE STRICT PARALLEL SAFE;

COMMENT ON FUNCTION intvec_recv(internal, oid, integer) IS 'I/O';

CREATE FUNCTION intvec_send(intvec) RETURNS bytea
	AS 'MODULE_PATHNAME' LANGUAGE C IMMUTABLE STRICT PARALLEL SAFE;

COMMENT ON FUNCTION intvec_send(intvec) IS 'I/O';

CREATE TYPE intvec (
	INPUT     = intvec_in,
	OUTPUT    = intvec_out,
	TYPMOD_IN = intvec_typmod_in,
	RECEIVE   = intvec_recv,
	SEND      = intvec_send,
	STORAGE   = external
);

COMMENT ON TYPE intvec IS 'int8 vector';

-- intvec functions

CREATE FUNCTION l2_distance(intvec, intvec) RETURNS float8
	AS 'MODULE_PATHNAME', 'intvec_l2_distance' LANGUAGE C IMMUTABLE STRICT PARALLEL SAFE;

COMMENT ON FUNCTION l2_distance(intvec, intvec) IS 'Euclidean distance';

CREATE FUNCTION inner_product(intvec, intvec) RETURNS float8
	AS 'MODULE_PATHNAME', 'intvec_inner_product' LANGUAGE C IMMUTABLE STRICT PARALLEL SAFE;

COMMENT ON FUNCTION inner_product(intvec, intvec) IS 'inner product';

CREATE FUNCTION cosine_distance(intvec, intvec) RETURNS float8
	AS 'MODULE_PATHNAME', 'intvec_cosine_distance' LANGUAGE C IMMUTABLE STRICT PARALLEL SAFE;

COMMENT ON FUNCTION cosine_distance(intvec, intvec) IS 'cosine distance';

CREATE FUNCTION l1_distance(intvec, intvec) RETURNS float8
	AS 'MODULE_PATHNAME', 'intvec_l1_distance' LANGUAGE C IMMUTABLE STRICT PARALLEL SAFE;

COMMENT ON FUNCTION l1_distance(intvec, intvec) IS 'taxicab distance';

CREATE FUNCTION vector_dims(intvec) RETURNS integer
	AS 'MODULE_PATHNAME', 'intvec_vector_dims' LANGUAGE C IMMUTABLE STRICT PARALLEL SAFE;

COMMENT ON FUNCTION vector_dims(intvec) IS 'number of dimensions';

CREATE FUNCTION l2_norm(intvec) RETURNS float8
	AS 'MODULE_PATHNAME', 'intvec_l2_norm' LANGUAGE C IMMUTABLE STRICT PARALLEL SAFE;

COMMENT ON FUNCTION l2_norm(intvec) IS 'Euclidean norm';

CREATE FUNCTION l2_normalize(intvec) RETURNS intvec
	AS 'MODULE_PATHNAME', 'intvec_l2_normalize' LANGUAGE C IMMUTABLE STRICT PARALLEL SAFE;

COMMENT ON FUNCTION l2_normalize(intvec) IS 'normalize with Euclidean norm';

CREATE FUNCTION subvector(intvec, int, int) RETURNS intvec
	AS 'MODULE_PATHNAME', 'intvec_subvector' LANGUAGE C IMMUTABLE STRICT PARALLEL SAFE;

COMMENT ON FUNCTION subvector(intvec, int, int) IS 'subvector';

-- intvec private functions

CREATE FUNCTION intvec_add(intvec, intvec) RETURNS intvec
	AS 'MODULE_PATHNAME' LANGUAGE C IMMUTABLE STRICT PARALLEL SAFE;

COMMENT ON FUNCTION intvec_add(intvec, intvec) IS 'implementation of + operator';

CREATE FUNCTION intvec_sub(intvec, intvec) RETURNS intvec
	AS 'MODULE_PATHNAME' LANGUAGE C IMMUTABLE STRICT PARALLEL SAFE;

COMMENT ON FUNCTION intvec_sub(intvec, intvec) IS 'implementation of - operator';

CREATE FUNCTION intvec_mul(intvec, intvec) RETURNS intvec
	AS 'MODULE_PATHNAME' LANGUAGE C IMMUTABLE STRICT PARALLEL SAFE;

COMMENT ON FUNCTION intvec_mul(intvec, intvec) IS 'implementation of * operator';

CREATE FUNCTION intvec_concat(intvec, intvec) RETURNS intvec
	AS 'MODULE_PATHNAME' LANGUAGE C IMMUTABLE STRICT PARALLEL SAFE;

COMMENT ON FUNCTION intvec_concat(intvec, intvec) IS 'implementation of || operator';

CREATE FUNCTION intvec_lt(intvec, intvec) RETURNS bool
	AS 'MODULE_PATHNAME' LANGUAGE C IMMUTABLE STRICT PARALLEL SAFE;

COMMENT ON FUNCTION intvec_lt(intvec, intvec) IS 'implementation of < operator';

CREATE FUNCTION intvec_le(intvec, intvec) RETURNS bool
	AS 'MODULE_PATHNAME' LANGUAGE C IMMUTABLE STRICT PARALLEL SAFE;

COMMENT ON FUNCTION intvec_le(intvec, intvec) IS 'implementation of <= operator';

CREATE FUNCTION intvec_eq(intvec, intvec) RETURNS bool
	AS 'MODULE_PATHNAME' LANGUAGE C IMMUTABLE STRICT PARALLEL SAFE;

COMMENT ON FUNCTION intvec_eq(intvec, intvec) IS 'implementation of = operator';

CREATE FUNCTION intvec_ne(intvec, intvec) RETURNS bool
	AS 'MODULE_PATHNAME' LANGUAGE C IMMUTABLE STRICT PARALLEL SAFE;

COMMENT ON FUNCTION intvec_ne(intvec, intvec) IS 'implementation of <> operator';

CREATE FUNCTION intvec_ge(intvec, intvec) RETURNS bool
	AS 'MODULE_PATHNAME' LANGUAGE C IMMUTABLE STRICT PARALLEL SAFE;

COMMENT ON FUNCTION intvec_ge(intvec, intvec) IS 'implementation of >= operator';

CREATE FUNCTION intvec_gt(intvec, intvec) RETURNS bool
	AS 'MODULE_PATHNAME' LANGUAGE C IMMUTABLE STRICT PARALLEL SAFE;

COMMENT ON FUNCTION intvec_gt(intvec, intvec) IS 'implementation of > operator';

CREATE FUNCTION intvec_cmp(intvec, intvec) RETURNS int4
	AS 'MODULE_PATHNAME' LANGUAGE C IMMUTABLE STRICT PARALLEL SAFE;

COMMENT ON FUNCTION intvec_cmp(intvec, intvec) IS 'less-equal-greater';

CREATE FUNCTION intvec_l2_squared_distance(intvec, intvec) RETURNS float8
	AS 'MODULE_PATHNAME' LANGUAGE C IMMUTABLE STRICT PARALLEL SAFE;

COMMENT ON FUNCTION intvec_l2_squared_distance(intvec, intvec) IS 'squared Euclidean distance';

CREATE FUNCTION intvec_negative_inner_product(intvec, intvec) RETURNS float8
	AS 'MODULE_PATHNAME' LANGUAGE C IMMUTABLE STRICT PARALLEL SAFE;

COMMENT ON FUNCTION intvec_negative_inner_product(intvec, intvec) IS 'negative inner product';

CREATE FUNCTION intvec_spherical_distance(intvec, intvec) RETURNS float8
	AS 'MODULE_PATHNAME' LANGUAGE C IMMUTABLE STRICT PARALLEL SAFE;

COMMENT ON FUNCTION intvec_spherical_distance(intvec, intvec) IS 'spherical distance';

CREATE FUNCTION intvec_accum(double precision[], intvec) RETURNS double precision[]
	AS 'MODULE_PATHNAME' LANGUAGE C IMMUTABLE STRICT PARALLEL SAFE;

COMMENT ON FUNCTION intvec_accum(double precision[], intvec) IS 'aggregate transition function';

CREATE FUNCTION intvec_avg(double precision[]) RETURNS intvec
	AS 'MODULE_PATHNAME' LANGUAGE C IMMUTABLE STRICT PARALLEL SAFE;

COMMENT ON FUNCTION intvec_avg(double precision[]) IS 'aggregate final function';

CREATE FUNCTION intvec_combine(double precision[], double precision[]) RETURNS double precision[]
	AS 'MODULE_PATHNAME' LANGUAGE C IMMUTABLE STRICT PARALLEL SAFE;

COMMENT ON FUNCTION intvec_combine(double precision[], double precision[]) IS 'aggregate combine function';

-- intvec aggregates

CREATE AGGREGATE avg(intvec) (
	SFUNC = intvec_accum,
	STYPE = double precision[],
	FINALFUNC = intvec_avg,
	COMBINEFUNC = intvec_combine,
	INITCOND = '{0}',
	PARALLEL = SAFE
);

COMMENT ON AGGREGATE avg(intvec) IS 'the average (arithmetic mean) as intvec of all intvec values';

CREATE AGGREGATE sum(intvec) (
	SFUNC = intvec_add,
	STYPE = intvec,
	COMBINEFUNC = intvec_add,
	PARALLEL = SAFE
);

COMMENT ON AGGREGATE sum(intvec) IS 'sum as intvec across all intvec input values';

-- intvec cast functions

CREATE FUNCTION intvec(intvec, integer, boolean) RETURNS intvec
	AS 'MODULE_PATHNAME' LANGUAGE C IMMUTABLE STRICT PARALLEL SAFE;

COMMENT ON FUNCTION intvec(intvec, integer, boolean) IS 'adjust intvec to typmod';

CREATE FUNCTION intvec_to_vector(intvec, integer, boolean) RETURNS vector
	AS 'MODULE_PATHNAME' LANGUAGE C IMMUTABLE STRICT PARALLEL SAFE;

COMMENT ON FUNCTION intvec_to_vector(intvec, integer, boolean) IS 'convert intvec to vector';

CREATE FUNCTION vector_to_intvec(vector, integer, boolean) RETURNS intvec
	AS 'MODULE_PATHNAME' LANGUAGE C IMMUTABLE STRICT PARALLEL SAFE;

COMMENT ON FUNCTION vector_to_intvec(vector, integer, boolean) IS 'convert vector to intvec';

CREATE FUNCTION array_to_intvec(integer[], integer, boolean) RETURNS intvec
	AS 'MODULE_PATHNAME' LANGUAGE C IMMUTABLE STRICT PARALLEL SAFE;

COMMENT ON FUNCTION array_to_intvec(integer[], integer, boolean) IS 'convert int4 array to intvec';

CREATE FUNCTION array_to_intvec(real[], integer, boolean) RETURNS intvec
	AS 'MODULE_PATHNAME' LANGUAGE C IMMUTABLE STRICT PARALLEL SAFE;

COMMENT ON FUNCTION array_to_intvec(real[], integer, boolean) IS 'convert float4 array to intvec';

CREATE FUNCTION array_to_intvec(double precision[], integer, boolean) RETURNS intvec
	AS 'MODULE_PATHNAME' LANGUAGE C IMMUTABLE STRICT PARALLEL SAFE;

COMMENT ON FUNCTION array_to_intvec(double precision[], integer, boolean) IS 'convert float8 array to intvec';

CREATE FUNCTION array_to_intvec(numeric[], integer, boolean) RETURNS intvec
	AS 'MODULE_PATHNAME' LANGUAGE C IMMUTABLE STRICT PARALLEL SAFE;

COMMENT ON FUNCTION array_to_intvec(numeric[], integer, boolean) IS 'convert numeric array to intvec';

CREATE FUNCTION intvec_to_float4(intvec, integer, boolean) RETURNS real[]
	AS 'MODULE_PATHNAME' LANGUAGE C IMMUTABLE STRICT PARALLEL SAFE;

COMMENT ON FUNCTION intvec_to_float4(intvec, integer, boolean) IS 'convert intvec to float4 array';

CREATE FUNCTION intvec_to_int4(intvec, integer, boolean) RETURNS integer[]
	AS 'MODULE_PATHNAME' LANGUAGE C IMMUTABLE STRICT PARALLEL SAFE;

COMMENT ON FUNCTION intvec_to_int4(intvec, integer, boolean) IS 'convert intvec to int4 array';

-- intvec casts

CREATE CAST (intvec AS intvec)
	WITH FUNCTION intvec(intvec, integer, boolean) AS IMPLICIT;

CREATE CAST (intvec AS vector)
	WITH FUNCTION intvec_to_vector(intvec, integer, boolean) AS ASSIGNMENT;

CREATE CAST (vector AS intvec)
	WITH FUNCTION vector_to_intvec(vector, integer, boolean) AS IMPLICIT;

CREATE CAST (intvec AS real[])
	WITH FUNCTION intvec_to_float4(intvec, integer, boolean) AS ASSIGNMENT;

CREATE CAST (intvec AS integer[])
	WITH FUNCTION intvec_to_int4(intvec, integer, boolean) AS ASSIGNMENT;

CREATE CAST (integer[] AS intvec)
	WITH FUNCTION array_to_intvec(integer[], integer, boolean) AS ASSIGNMENT;

CREATE CAST (real[] AS intvec)
	WITH FUNCTION array_to_intvec(real[], integer, boolean) AS ASSIGNMENT;

CREATE CAST (double precision[] AS intvec)
	WITH FUNCTION array_to_intvec(double precision[], integer, boolean) AS ASSIGNMENT;

CREATE CAST (numeric[] AS intvec)
	WITH FUNCTION array_to_intvec(numeric[], integer, boolean) AS ASSIGNMENT;

-- intvec operators

CREATE OPERATOR <-> (
	LEFTARG = intvec, RIGHTARG = intvec, PROCEDURE = l2_distance,
	COMMUTATOR = '<->'
);

CREATE OPERATOR <#> (
	LEFTARG = intvec, RIGHTARG = intvec, PROCEDURE = intvec_negative_inner_product,
	COMMUTATOR = '<#>'
);

CREATE OPERATOR <=> (
	LEFTARG = intvec, RIGHTARG = intvec, PROCEDURE = cosine_distance,
	COMMUTATOR = '<=>'
);

CREATE OPERATOR <+> (
	LEFTARG = intvec, RIGHTARG = intvec, PROCEDURE = l1_distance,
	COMMUTATOR = '<+>'
);

CREATE OPERATOR + (
	LEFTARG = intvec, RIGHTARG = intvec, PROCEDURE = intvec_add,
	COMMUTATOR = +
);

COMMENT ON OPERATOR + (intvec, intvec) IS 'add';

CREATE OPERATOR - (
	LEFTARG = intvec, RIGHTARG = intvec, PROCEDURE = intvec_sub
);

COMMENT ON OPERATOR - (intvec, intvec) IS 'subtract';

CREATE OPERATOR * (
	LEFTARG = intvec, RIGHTARG = intvec, PROCEDURE = intvec_mul,
	COMMUTATOR = *
);

COMMENT ON OPERATOR * (intvec, intvec) IS 'multiply';

CREATE OPERATOR || (
	LEFTARG = intvec, RIGHTARG = intvec, PROCEDURE = intvec_concat
);

COMMENT ON OPERATOR || (intvec, intvec) IS 'concatenate';

CREATE OPERATOR < (
	LEFTARG = intvec, RIGHTARG = intvec, PROCEDURE = intvec_lt,
	COMMUTATOR = > , NEGATOR = >= ,
	RESTRICT = scalarltsel, JOIN = scalarltjoinsel
);

COMMENT ON OPERATOR < (intvec, intvec) IS 'less than';

CREATE OPERATOR <= (
	LEFTARG = intvec, RIGHTARG = intvec, PROCEDURE = intvec_le,
	COMMUTATOR = >= , NEGATOR = > ,
	RESTRICT = scalarlesel, JOIN = scalarlejoinsel
);

COMMENT ON OPERATOR <= (intvec, intvec) IS 'less than or equal';

CREATE OPERATOR = (
	LEFTARG = intvec, RIGHTARG = intvec, PROCEDURE = intvec_eq,
	COMMUTATOR = = , NEGATOR = <> ,
	RESTRICT = eqsel, JOIN = eqjoinsel
);

COMMENT ON OPERATOR = (intvec, intvec) IS 'equal';

CREATE OPERATOR <> (
	LEFTARG = intvec, RIGHTARG = intvec, PROCEDURE = intvec_ne,
	COMMUTATOR = <> , NEGATOR = = ,
	RESTRICT = eqsel, JOIN = eqjoinsel
);

COMMENT ON OPERATOR <> (intvec, intvec) IS 'not equal';

CREATE OPERATOR >= (
	LEFTARG = intvec, RIGHTARG = intvec, PROCEDURE = intvec_ge,
	COMMUTATOR = <= , NEGATOR = < ,
	RESTRICT = scalargesel, JOIN = scalargejoinsel
);

COMMENT ON OPERATOR >= (intvec, intvec) IS 'greater than or equal';

CREATE OPERATOR > (
	LEFTARG = intvec, RIGHTARG = intvec, PROCEDURE = intvec_gt,
	COMMUTATOR = < , NEGATOR = <= ,
	RESTRICT = scalargtsel, JOIN = scalargtjoinsel
);

COMMENT ON OPERATOR > (intvec, intvec) IS 'greater than';

CREATE FUNCTION ivfflat_intvec_support(internal) RETURNS internal
	AS 'MODULE_PATHNAME' LANGUAGE C;

COMMENT ON FUNCTION ivfflat_intvec_support(internal) IS 'ivfflat intvec support';

CREATE FUNCTION hnsw_intvec_support(internal) RETURNS internal
	AS 'MODULE_PATHNAME' LANGUAGE C;

COMMENT ON FUNCTION hnsw_intvec_support(internal) IS 'hnsw intvec support';

-- intvec opclasses

CREATE OPERATOR CLASS intvec_ops
	DEFAULT FOR TYPE intvec USING btree AS
	OPERATOR 1 < ,
	OPERATOR 2 <= ,
	OPERATOR 3 = ,
	OPERATOR 4 >= ,
	OPERATOR 5 > ,
	FUNCTION 1 intvec_cmp(intvec, intvec);

CREATE OPERATOR CLASS intvec_l2_ops
	FOR TYPE intvec USING ivfflat AS
	OPERATOR 1 <-> (intvec, intvec) FOR ORDER BY float_ops,
	FUNCTION 1 intvec_l2_squared_distance(intvec, intvec),
	FUNCTION 3 l2_distance(intvec, intvec),
	FUNCTION 5 ivfflat_intvec_support(internal);

CREATE OPERATOR CLASS intvec_ip_ops
	FOR TYPE intvec USING ivfflat AS
	OPERATOR 1 <#> (intvec, intvec) FOR ORDER BY float_ops,
	FUNCTION 1 intvec_negative_inner_product(intvec, intvec),
	FUNCTION 3 intvec_spherical_distance(intvec, intvec),
	FUNCTION 4 l2_norm(intvec),
	FUNCTION 5 ivfflat_intvec_support(internal);

CREATE OPERATOR CLASS intvec_cosine_ops
	FOR TYPE intvec USING ivfflat AS
	OPERATOR 1 <=> (intvec, intvec) FOR ORDER BY float_ops,
	FUNCTION 1 intvec_negative_inner_product(intvec, intvec),
	FUNCTION 2 l2_norm(intvec),
	FUNCTION 3 intvec_spherical_distance(intvec, intvec),
	FUNCTION 4 l2_norm(intvec),
	FUNCTION 5 ivfflat_intvec_support(internal);

CREATE OPERATOR CLASS intvec_l2_ops
	FOR TYPE intvec USING hnsw AS
	OPERATOR 1 <-> (intvec, intvec) FOR ORDER BY float_ops,
	FUNCTION 1 intvec_l2_squared_distance(intvec, intvec),
	FUNCTION 3 hnsw_intvec_support(internal);

CREATE OPERATOR CLASS intvec_ip_ops
	FOR TYPE intvec USING hnsw AS
	OPERATOR 1 <#> (intvec, intvec) FOR ORDER BY float_ops,
	FUNCTION 1 intvec_negative_inner_product(intvec, intvec),
	FUNCTION 3 hnsw_intvec_support(internal);

CREATE OPERATOR CLASS intvec_cosine_ops
	FOR TYPE intvec USING hnsw AS
	OPERATOR 1 <=> (intvec, intvec) FOR ORDER BY float_ops,
	FUNCTION 1 intvec_negative_inner_product(intvec, intvec),
	FUNCTION 2 l2_norm(intvec),
	FUNCTION 3 hnsw_intvec_support(internal);

CREATE OPERATOR CLASS intvec_l1_ops
	FOR TYPE intvec USING hnsw AS
	OPERATOR 1 <+> (intvec, intvec) FOR ORDER BY float_ops,
	FUNCTION 1 l1_distance(intvec, intvec),
	FUNCTION 3 hnsw_intvec_support(internal);
