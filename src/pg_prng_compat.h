#ifndef PG_PRNG_COMPAT_H
#define PG_PRNG_COMPAT_H

/*
 * Backport of the PG15+ common/pg_prng.h API for PostgreSQL 14.
 *
 * pgvector 1.0.0 relies on pg_prng_seed(), pg_prng_double(),
 * pg_prng_uint32() and the global pg_global_prng_state. None of these
 * exist before PostgreSQL 15. For PG14 we emulate the small subset that
 * pgvector uses on top of pg_erand48()/pg_srand48() from port.h.
 *
 * Note: pg_erand48() returns a value in [0.0, 1.0), which matches the
 * contract of pg_prng_double(). pg_prng_uint32() is built from it.
 */

#include "postgres.h"

#if PG_VERSION_NUM < 150000

typedef struct pg_prng_state
{
	unsigned short xseed[3];
} pg_prng_state;

extern pg_prng_state pg_global_prng_state;

static inline void
pg_prng_seed(pg_prng_state *state, uint64 seed)
{
	/* Mix the 64-bit seed down to a 48-bit seed for the erand48 family */
	uint32		lo = (uint32) seed;
	uint32		hi = (uint32) (seed >> 32);

	state->xseed[0] = (unsigned short) (lo & 0xFFFF);
	state->xseed[1] = (unsigned short) ((lo >> 16) & 0xFFFF) ^ (unsigned short) (hi & 0xFFFF);
	state->xseed[2] = (unsigned short) ((hi >> 16) & 0xFFFF);
}

static inline double
pg_prng_double(pg_prng_state *state)
{
	return pg_erand48(state->xseed);
}

static inline uint32
pg_prng_uint32(pg_prng_state *state)
{
	/* Scale [0,1) double up to a full 32-bit range */
	return (uint32) (pg_erand48(state->xseed) * (double) 4294967296.0);
}

#endif							/* PG_VERSION_NUM < 150000 */

#endif							/* PG_PRNG_COMPAT_H */
