#include "postgres.h"

#include <math.h>

#include "intutils.h"
#include "intvec.h"

#ifdef INTVEC_DISPATCH
#include <immintrin.h>

#if defined(USE__GET_CPUID)
#include <cpuid.h>
#else
#include <intrin.h>
#endif

#ifdef _MSC_VER
#define TARGET_AVX2
#define TARGET_XSAVE
#else
#define TARGET_AVX2 __attribute__((target("avx2")))
#define TARGET_XSAVE __attribute__((target("xsave")))
#endif
#endif

float		(*IntvecL2SquaredDistance) (int dim, int8 * ax, int8 * bx);
float		(*IntvecInnerProduct) (int dim, int8 * ax, int8 * bx);
double		(*IntvecCosineSimilarity) (int dim, int8 * ax, int8 * bx);
float		(*IntvecL1Distance) (int dim, int8 * ax, int8 * bx);

static float
IntvecL2SquaredDistanceDefault(int dim, int8 * ax, int8 * bx)
{
	float		distance = 0.0;

	/* Auto-vectorized */
	for (int i = 0; i < dim; i++)
	{
		float		diff = (float) ax[i] - (float) bx[i];

		distance += diff * diff;
	}

	return distance;
}

#ifdef INTVEC_DISPATCH
TARGET_AVX2 static float
IntvecL2SquaredDistanceAvx2(int dim, int8 * ax, int8 * bx)
{
	float		distance;
	int			i;
	float		s[8];
	int			count = (dim / 16) * 16;
	__m256		dist = _mm256_setzero_ps();

	for (i = 0; i < count; i += 16)
	{
		__m128i		axi = _mm_loadu_si128((__m128i *) (ax + i));
		__m128i		bxi = _mm_loadu_si128((__m128i *) (bx + i));
		__m256		axs = _mm256_cvtepi32_ps(_mm256_cvtepi8_epi32(axi));
		__m256		bxs = _mm256_cvtepi32_ps(_mm256_cvtepi8_epi32(bxi));
		__m256		diff = _mm256_sub_ps(axs, bxs);

		dist = _mm256_add_ps(dist, _mm256_mul_ps(diff, diff));

		axi = _mm_srli_si128(axi, 8);
		bxi = _mm_srli_si128(bxi, 8);
		axs = _mm256_cvtepi32_ps(_mm256_cvtepi8_epi32(axi));
		bxs = _mm256_cvtepi32_ps(_mm256_cvtepi8_epi32(bxi));
		diff = _mm256_sub_ps(axs, bxs);

		dist = _mm256_add_ps(dist, _mm256_mul_ps(diff, diff));
	}

	_mm256_storeu_ps(s, dist);

	distance = s[0] + s[1] + s[2] + s[3] + s[4] + s[5] + s[6] + s[7];

	for (; i < dim; i++)
	{
		float		diff = (float) ax[i] - (float) bx[i];

		distance += diff * diff;
	}

	return distance;
}
#endif

static float
IntvecInnerProductDefault(int dim, int8 * ax, int8 * bx)
{
	float		distance = 0.0;

	/* Auto-vectorized */
	for (int i = 0; i < dim; i++)
		distance += (float) ax[i] * (float) bx[i];

	return distance;
}

#ifdef INTVEC_DISPATCH
TARGET_AVX2 static float
IntvecInnerProductAvx2(int dim, int8 * ax, int8 * bx)
{
	float		distance;
	int			i;
	float		s[8];
	int			count = (dim / 16) * 16;
	__m256		dist = _mm256_setzero_ps();

	for (i = 0; i < count; i += 16)
	{
		__m128i		axi = _mm_loadu_si128((__m128i *) (ax + i));
		__m128i		bxi = _mm_loadu_si128((__m128i *) (bx + i));
		__m256		axs = _mm256_cvtepi32_ps(_mm256_cvtepi8_epi32(axi));
		__m256		bxs = _mm256_cvtepi32_ps(_mm256_cvtepi8_epi32(bxi));

		dist = _mm256_add_ps(dist, _mm256_mul_ps(axs, bxs));

		axi = _mm_srli_si128(axi, 8);
		bxi = _mm_srli_si128(bxi, 8);
		axs = _mm256_cvtepi32_ps(_mm256_cvtepi8_epi32(axi));
		bxs = _mm256_cvtepi32_ps(_mm256_cvtepi8_epi32(bxi));

		dist = _mm256_add_ps(dist, _mm256_mul_ps(axs, bxs));
	}

	_mm256_storeu_ps(s, dist);

	distance = s[0] + s[1] + s[2] + s[3] + s[4] + s[5] + s[6] + s[7];

	for (; i < dim; i++)
		distance += (float) ax[i] * (float) bx[i];

	return distance;
}
#endif

static double
IntvecCosineSimilarityDefault(int dim, int8 * ax, int8 * bx)
{
	float		similarity = 0.0;
	float		norma = 0.0;
	float		normb = 0.0;

	/* Auto-vectorized */
	for (int i = 0; i < dim; i++)
	{
		float		axi = (float) ax[i];
		float		bxi = (float) bx[i];

		similarity += axi * bxi;
		norma += axi * axi;
		normb += bxi * bxi;
	}

	/* Use sqrt(a * b) over sqrt(a) * sqrt(b) */
	return (double) similarity / sqrt((double) norma * (double) normb);
}

#ifdef INTVEC_DISPATCH
TARGET_AVX2 static double
IntvecCosineSimilarityAvx2(int dim, int8 * ax, int8 * bx)
{
	float		similarity;
	float		norma;
	float		normb;
	int			i;
	float		s[8];
	int			count = (dim / 16) * 16;
	__m256		sim = _mm256_setzero_ps();
	__m256		na = _mm256_setzero_ps();
	__m256		nb = _mm256_setzero_ps();

	for (i = 0; i < count; i += 16)
	{
		__m128i		axi = _mm_loadu_si128((__m128i *) (ax + i));
		__m128i		bxi = _mm_loadu_si128((__m128i *) (bx + i));
		__m256		axs = _mm256_cvtepi32_ps(_mm256_cvtepi8_epi32(axi));
		__m256		bxs = _mm256_cvtepi32_ps(_mm256_cvtepi8_epi32(bxi));

		sim = _mm256_add_ps(sim, _mm256_mul_ps(axs, bxs));
		na = _mm256_add_ps(na, _mm256_mul_ps(axs, axs));
		nb = _mm256_add_ps(nb, _mm256_mul_ps(bxs, bxs));

		axi = _mm_srli_si128(axi, 8);
		bxi = _mm_srli_si128(bxi, 8);
		axs = _mm256_cvtepi32_ps(_mm256_cvtepi8_epi32(axi));
		bxs = _mm256_cvtepi32_ps(_mm256_cvtepi8_epi32(bxi));

		sim = _mm256_add_ps(sim, _mm256_mul_ps(axs, bxs));
		na = _mm256_add_ps(na, _mm256_mul_ps(axs, axs));
		nb = _mm256_add_ps(nb, _mm256_mul_ps(bxs, bxs));
	}

	_mm256_storeu_ps(s, sim);
	similarity = s[0] + s[1] + s[2] + s[3] + s[4] + s[5] + s[6] + s[7];

	_mm256_storeu_ps(s, na);
	norma = s[0] + s[1] + s[2] + s[3] + s[4] + s[5] + s[6] + s[7];

	_mm256_storeu_ps(s, nb);
	normb = s[0] + s[1] + s[2] + s[3] + s[4] + s[5] + s[6] + s[7];

	/* Auto-vectorized */
	for (; i < dim; i++)
	{
		float		axi = (float) ax[i];
		float		bxi = (float) bx[i];

		similarity += axi * bxi;
		norma += axi * axi;
		normb += bxi * bxi;
	}

	/* Use sqrt(a * b) over sqrt(a) * sqrt(b) */
	return (double) similarity / sqrt((double) norma * (double) normb);
}
#endif

static float
IntvecL1DistanceDefault(int dim, int8 * ax, int8 * bx)
{
	float		distance = 0.0;

	/* Auto-vectorized */
	for (int i = 0; i < dim; i++)
		distance += fabsf((float) ax[i] - (float) bx[i]);

	return distance;
}

#ifdef INTVEC_DISPATCH
TARGET_AVX2 static float
IntvecL1DistanceAvx2(int dim, int8 * ax, int8 * bx)
{
	float		distance;
	int			i;
	float		s[8];
	int			count = (dim / 16) * 16;
	__m256		dist = _mm256_setzero_ps();
	__m256		sign = _mm256_set1_ps(-0.0);

	for (i = 0; i < count; i += 16)
	{
		__m128i		axi = _mm_loadu_si128((__m128i *) (ax + i));
		__m128i		bxi = _mm_loadu_si128((__m128i *) (bx + i));
		__m256		axs = _mm256_cvtepi32_ps(_mm256_cvtepi8_epi32(axi));
		__m256		bxs = _mm256_cvtepi32_ps(_mm256_cvtepi8_epi32(bxi));

		dist = _mm256_add_ps(dist, _mm256_andnot_ps(sign, _mm256_sub_ps(axs, bxs)));

		axi = _mm_srli_si128(axi, 8);
		bxi = _mm_srli_si128(bxi, 8);
		axs = _mm256_cvtepi32_ps(_mm256_cvtepi8_epi32(axi));
		bxs = _mm256_cvtepi32_ps(_mm256_cvtepi8_epi32(bxi));

		dist = _mm256_add_ps(dist, _mm256_andnot_ps(sign, _mm256_sub_ps(axs, bxs)));
	}

	_mm256_storeu_ps(s, dist);

	distance = s[0] + s[1] + s[2] + s[3] + s[4] + s[5] + s[6] + s[7];

	for (; i < dim; i++)
		distance += fabsf((float) ax[i] - (float) bx[i]);

	return distance;
}
#endif

#ifdef INTVEC_DISPATCH
#define CPU_FEATURE_OSXSAVE (1 << 27)
#define CPU_FEATURE_AVX     (1 << 28)

#ifdef _MSC_VER
#define TARGET_XSAVE
#else
#define TARGET_XSAVE __attribute__((target("xsave")))
#endif

TARGET_XSAVE static bool
SupportsCpuFeature(unsigned int feature)
{
	unsigned int exx[4] = {0, 0, 0, 0};

#if defined(USE__GET_CPUID)
	__get_cpuid(1, &exx[0], &exx[1], &exx[2], &exx[3]);
#else
	__cpuid(exx, 1);
#endif

	/* Check OS supports XSAVE */
	if ((exx[2] & CPU_FEATURE_OSXSAVE) != CPU_FEATURE_OSXSAVE)
		return false;

	/* Check XMM and YMM registers are enabled */
	if ((_xgetbv(0) & 6) != 6)
		return false;

	/* Now check features */
	return (exx[2] & feature) == feature;
}

TARGET_XSAVE static bool
SupportsAvx2(void)
{
	unsigned int exx[4] = {0, 0, 0, 0};

	/* AVX2 requires AVX */
	if (!SupportsCpuFeature(CPU_FEATURE_AVX))
		return false;

#if defined(USE__GET_CPUID)
	__get_cpuid_count(7, 0, &exx[0], &exx[1], &exx[2], &exx[3]);
#else
	__cpuidex(exx, 7, 0);
#endif

	return (exx[1] & (1 << 5)) == (1 << 5);
}
#endif

void
IntvecInit(void)
{
	/*
	 * Could skip pointer when single function, but no difference in
	 * performance
	 */
	IntvecL2SquaredDistance = IntvecL2SquaredDistanceDefault;
	IntvecInnerProduct = IntvecInnerProductDefault;
	IntvecCosineSimilarity = IntvecCosineSimilarityDefault;
	IntvecL1Distance = IntvecL1DistanceDefault;

#ifdef INTVEC_DISPATCH
	if (SupportsAvx2())
	{
		IntvecL2SquaredDistance = IntvecL2SquaredDistanceAvx2;
		IntvecInnerProduct = IntvecInnerProductAvx2;
		IntvecCosineSimilarity = IntvecCosineSimilarityAvx2;
		IntvecL1Distance = IntvecL1DistanceAvx2;
	}
#endif
}
