SET enable_seqscan = off;

-- L2

CREATE TABLE t (val intvec(3));
INSERT INTO t (val) VALUES ('[0,0,0]'), ('[1,2,3]'), ('[1,1,1]'), (NULL);
CREATE INDEX ON t USING ivfflat (val intvec_l2_ops) WITH (lists = 1);

INSERT INTO t (val) VALUES ('[1,2,4]');

SELECT * FROM t ORDER BY val <-> '[3,3,3]';
SELECT COUNT(*) FROM (SELECT * FROM t ORDER BY val <-> (SELECT NULL::intvec)) t2;
SELECT COUNT(*) FROM t;

TRUNCATE t;
SELECT * FROM t ORDER BY val <-> '[3,3,3]';

DROP TABLE t;

-- inner product

CREATE TABLE t (val intvec(3));
INSERT INTO t (val) VALUES ('[0,0,0]'), ('[1,2,3]'), ('[1,1,1]'), (NULL);
CREATE INDEX ON t USING ivfflat (val intvec_ip_ops) WITH (lists = 1);

INSERT INTO t (val) VALUES ('[1,2,4]');

SELECT * FROM t ORDER BY val <#> '[3,3,3]';
SELECT COUNT(*) FROM (SELECT * FROM t ORDER BY val <#> (SELECT NULL::intvec)) t2;

DROP TABLE t;

-- cosine

CREATE TABLE t (val intvec(3));
INSERT INTO t (val) VALUES ('[0,0,0]'), ('[1,2,3]'), ('[1,1,1]'), (NULL);
CREATE INDEX ON t USING ivfflat (val intvec_cosine_ops) WITH (lists = 1);

INSERT INTO t (val) VALUES ('[1,2,4]');

SELECT * FROM t ORDER BY val <=> '[3,3,3]';
SELECT COUNT(*) FROM (SELECT * FROM t ORDER BY val <=> '[0,0,0]') t2;
SELECT COUNT(*) FROM (SELECT * FROM t ORDER BY val <=> (SELECT NULL::intvec)) t2;

DROP TABLE t;

-- dimensions

CREATE TABLE t (val intvec(8000));
CREATE INDEX ON t USING ivfflat (val intvec_l2_ops);
DROP TABLE t;

CREATE TABLE t (val intvec(8001));
CREATE INDEX ON t USING ivfflat (val intvec_l2_ops);
DROP TABLE t;

-- memory

SET maintenance_work_mem = '1MB';
CREATE TABLE t (val intvec(8000));
CREATE INDEX ON t USING ivfflat (val intvec_l2_ops);
DROP TABLE t;
RESET maintenance_work_mem;

SET maintenance_work_mem = '7MB';
CREATE TABLE t (val intvec(8000));
INSERT INTO t (val) VALUES (array_fill(0, ARRAY[8000]));
CREATE INDEX ON t USING ivfflat (val intvec_l2_ops);
DROP TABLE t;
RESET maintenance_work_mem;

-- cosine at high dimensions (block floating point normalization)

CREATE TABLE t (val intvec(1536));
INSERT INTO t (val)
	SELECT (SELECT array_agg((i + j) % 255 - 128 ORDER BY j) FROM generate_series(0, 1535) j)::intvec
	FROM generate_series(1, 20) i;
CREATE INDEX ON t USING ivfflat (val intvec_cosine_ops) WITH (lists = 1);
SELECT COUNT(*) FROM (SELECT * FROM t ORDER BY val <=> (SELECT val FROM t LIMIT 1)) t2;
DROP TABLE t;
