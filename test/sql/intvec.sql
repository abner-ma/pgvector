SELECT '[1,2,3]'::intvec;
SELECT '[-1,-2,-3]'::intvec;
SELECT '[0,127,-128]'::intvec;
SELECT ' [ 1,  2 ,    3  ] '::intvec;
SELECT '[128]'::intvec;
SELECT '[-129]'::intvec;
SELECT '[hello,1]'::intvec;
SELECT '[1.5,2]'::intvec;
SELECT '[1e2,2]'::intvec;
SELECT '[1,2,3'::intvec;
SELECT '[1,2,3]9'::intvec;
SELECT '1,2,3'::intvec;
SELECT ''::intvec;
SELECT '['::intvec;
SELECT '[ '::intvec;
SELECT '[,'::intvec;
SELECT '[]'::intvec;
SELECT '[ ]'::intvec;
SELECT '[,]'::intvec;
SELECT '[1,]'::intvec;
SELECT '[1a]'::intvec;
SELECT '[1,,3]'::intvec;
SELECT '[1, ,3]'::intvec;

SELECT '[1,2,3]'::intvec(3);
SELECT '[1,2,3]'::intvec(2);
SELECT '[1,2,3]'::intvec(3, 2);
SELECT '[1,2,3]'::intvec('a');
SELECT '[1,2,3]'::intvec(0);
SELECT '[1,2,3]'::intvec(16001);

SELECT unnest('{"[1,2,3]", "[4,5,6]"}'::intvec[]);
SELECT '{"[1,2,3]"}'::intvec(2)[];

SELECT '[1,2,3]'::intvec + '[4,5,6]';
SELECT '[127]'::intvec + '[1]';
SELECT '[1,2]'::intvec + '[3]';

SELECT '[1,2,3]'::intvec - '[4,5,6]';
SELECT '[-128]'::intvec - '[1]';
SELECT '[1,2]'::intvec - '[3]';

SELECT '[1,2,3]'::intvec * '[4,5,6]';
SELECT '[1,2]'::intvec * '[3]';

SELECT '[1,2,3]'::intvec || '[4,5]';
SELECT array_fill(0, ARRAY[16000])::intvec || '[1]';

SELECT '[1,2,3]'::intvec < '[1,2,3]';
SELECT '[1,2,3]'::intvec < '[1,2]';
SELECT '[1,2,3]'::intvec <= '[1,2,3]';
SELECT '[1,2,3]'::intvec <= '[1,2]';
SELECT '[1,2,3]'::intvec = '[1,2,3]';
SELECT '[1,2,3]'::intvec = '[1,2]';
SELECT '[1,2,3]'::intvec != '[1,2,3]';
SELECT '[1,2,3]'::intvec != '[1,2]';
SELECT '[1,2,3]'::intvec >= '[1,2,3]';
SELECT '[1,2,3]'::intvec >= '[1,2]';
SELECT '[1,2,3]'::intvec > '[1,2,3]';
SELECT '[1,2,3]'::intvec > '[1,2]';

SELECT intvec_cmp('[1,2,3]', '[1,2,3]');
SELECT intvec_cmp('[1,2,3]', '[0,0,0]');
SELECT intvec_cmp('[0,0,0]', '[1,2,3]');
SELECT intvec_cmp('[1,2]', '[1,2,3]');
SELECT intvec_cmp('[1,2,3]', '[1,2]');
SELECT intvec_cmp('[1,2]', '[2,3,4]');
SELECT intvec_cmp('[2,3]', '[1,2,3]');

SELECT vector_dims('[1,2,3]'::intvec);

SELECT round(l2_norm('[1,1]'::intvec)::numeric, 5);
SELECT l2_norm('[3,4]'::intvec);
SELECT l2_norm('[0,1]'::intvec);
SELECT l2_norm('[0,0]'::intvec);
SELECT l2_norm('[2]'::intvec);

SELECT l2_distance('[0,0]'::intvec, '[3,4]');
SELECT l2_distance('[0,0]'::intvec, '[0,1]');
SELECT l2_distance('[1,2]'::intvec, '[3]');
SELECT l2_distance('[1,1,1,1,1,1,1,1,1]'::intvec, '[1,1,1,1,1,1,1,4,5]');
SELECT '[0,0]'::intvec <-> '[3,4]';
SELECT '[1,2,3]'::intvec <-> '[1,2,3]';

SELECT inner_product('[1,2]'::intvec, '[3,4]');
SELECT inner_product('[1,2]'::intvec, '[3]');
SELECT inner_product('[127]'::intvec, '[127]');
SELECT inner_product('[1,1,1,1,1,1,1,1,1]'::intvec, '[1,2,3,4,5,6,7,8,9]');
SELECT '[1,2]'::intvec <#> '[3,4]';

SELECT cosine_distance('[1,2]'::intvec, '[2,4]');
SELECT cosine_distance('[1,2]'::intvec, '[0,0]');
SELECT cosine_distance('[1,1]'::intvec, '[1,1]');
SELECT cosine_distance('[1,0]'::intvec, '[0,2]');
SELECT cosine_distance('[1,1]'::intvec, '[-1,-1]');
SELECT cosine_distance('[1,2]'::intvec, '[3]');
SELECT cosine_distance('[1,2,3,4,5,6,7,8,9]'::intvec, '[1,2,3,4,5,6,7,8,9]');
SELECT cosine_distance('[1,2,3,4,5,6,7,8,9]'::intvec, '[-1,-2,-3,-4,-5,-6,-7,-8,-9]');
SELECT '[1,2]'::intvec <=> '[2,4]';

SELECT l1_distance('[0,0]'::intvec, '[3,4]');
SELECT l1_distance('[0,0]'::intvec, '[0,1]');
SELECT l1_distance('[1,2]'::intvec, '[3]');
SELECT l1_distance('[1,2,3,4,5,6,7,8,9]'::intvec, '[1,2,3,4,5,6,7,8,9]');
SELECT l1_distance('[1,2,3,4,5,6,7,8,9]'::intvec, '[0,3,2,5,4,7,6,9,8]');
SELECT '[0,0]'::intvec <+> '[3,4]';

SELECT l2_normalize('[3,4]'::intvec);
SELECT l2_normalize('[3,0]'::intvec);
SELECT l2_normalize('[0,0]'::intvec);

SELECT subvector('[1,2,3,4,5]'::intvec, 1, 3);
SELECT subvector('[1,2,3,4,5]'::intvec, 3, 2);
SELECT subvector('[1,2,3,4,5]'::intvec, -1, 3);
SELECT subvector('[1,2,3,4,5]'::intvec, 3, 9);
SELECT subvector('[1,2,3,4,5]'::intvec, 1, 0);
SELECT subvector('[1,2,3,4,5]'::intvec, 3, -1);
SELECT subvector('[1,2,3,4,5]'::intvec, -1, 2);

SELECT avg(v) FROM unnest(ARRAY['[1,2,3]'::intvec, '[3,5,7]']) v;
SELECT avg(v) FROM unnest(ARRAY['[1,2,3]'::intvec, '[3,5,7]', NULL]) v;
SELECT avg(v) FROM unnest(ARRAY[]::intvec[]) v;
SELECT avg(v) FROM unnest(ARRAY['[1,2]'::intvec, '[3]']) v;
SELECT avg(v) FROM unnest(ARRAY['[127]'::intvec, '[127]']) v;

SELECT intvec_avg('{2,2,4,6}');
SELECT intvec_avg('{0}');
SELECT intvec_avg('{1}');
SELECT intvec_avg('{{2,2,4,6}}');
SELECT intvec_avg('{NULL,2,4,6}');
SELECT intvec_avg('{}');
SELECT intvec_avg(array_agg(n)) FROM generate_series(1, 16002) n;

SELECT intvec_accum('{0}', '[1,2,3]');
SELECT intvec_accum('{0,0,0,0}', '[1,2,3]');
SELECT intvec_accum('{{0}}', '[1,2,3]');
SELECT intvec_accum('{NULL}', '[1,2,3]');
SELECT intvec_accum('{}', '[1,2,3]');
SELECT intvec_accum('{0,0}', '[1,2,3]');

SELECT sum(v) FROM unnest(ARRAY['[1,2,3]'::intvec, '[3,5,7]']) v;
SELECT sum(v) FROM unnest(ARRAY['[1,2,3]'::intvec, '[3,5,7]', NULL]) v;
SELECT sum(v) FROM unnest(ARRAY[]::intvec[]) v;
SELECT sum(v) FROM unnest(ARRAY['[1,2]'::intvec, '[3]']) v;

-- casts
SELECT '[1,2,3]'::intvec::vector;
SELECT '[1,2,3]'::vector::intvec;
SELECT '[1.2,2.8]'::vector::intvec;
SELECT array[1,2,3]::intvec;
SELECT array[1.5,2.5]::intvec;
SELECT array[1.5,2.5]::float8[]::intvec;
SELECT array[1.5,2.5]::numeric[]::intvec;
SELECT '[1,2,3]'::intvec::int4[];
SELECT '[1,2,3]'::intvec::real[];

-- intvec -> integer[] cast
SELECT '[1,-2,3,-4]'::intvec::int4[];
SELECT '[-128,127,0]'::intvec::int4[];
SELECT NULL::intvec::int4[];
SELECT array_lower('[1,2,3]'::intvec::int4[], 1);
SELECT array_length('[1,2,3]'::intvec::int4[], 1);

-- assignment context
CREATE TABLE test_intvec_to_int4 (a integer[]);
INSERT INTO test_intvec_to_int4 SELECT '[1,2,3]'::intvec;
SELECT * FROM test_intvec_to_int4;
CREATE FUNCTION test_int4_len(integer[]) RETURNS integer AS 'SELECT array_length($1, 1)' LANGUAGE sql;
SELECT test_int4_len('[1,2,3]'::intvec::integer[]);
DROP FUNCTION test_int4_len(integer[]);
DROP TABLE test_intvec_to_int4;
