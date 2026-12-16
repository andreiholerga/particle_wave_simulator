/**
 * @file test_sampler.c
 * @brief Unity unit test suite for Layer 1 PRNG and inverse-CDF Monte Carlo sampler.
 */

#include "unity.h"
#include "math/sampler.h"
#include "math/wave_math.h"
#include <math.h>
#include <stdint.h>

void setUp(void) {}
void tearDown(void) {}

static void test_rng_determinism_and_bounds(void) {
    SamplerRng a;
    SamplerRng b;
    sampler_rng_seed(&a, 12345ULL);
    sampler_rng_seed(&b, 12345ULL);

    for (int i = 0; i < 64; ++i) {
        TEST_ASSERT_EQUAL_UINT64(sampler_rng_next_u64(&a), sampler_rng_next_u64(&b));
    }

    sampler_rng_seed(&a, 0ULL);
    for (int i = 0; i < 128; ++i) {
        float u = sampler_rng_next_f32(&a);
        TEST_ASSERT_TRUE(u >= 0.0f && u < 1.0f);

        float r = sampler_rng_range(&a, -2.5f, 3.5f);
        TEST_ASSERT_TRUE(r >= -2.5f && r < 3.5f);
    }

    TEST_ASSERT_FLOAT_WITHIN(1e-6f, 4.0f, sampler_rng_range(&a, 4.0f, 4.0f));

    /* NULL and invalid input safety */
    sampler_rng_seed(NULL, 42ULL);
    TEST_ASSERT_EQUAL_UINT64(0ULL, sampler_rng_next_u64(NULL));
    TEST_ASSERT_FLOAT_WITHIN(1e-6f, 0.0f, sampler_rng_next_f32(NULL));
    TEST_ASSERT_FLOAT_WITHIN(1e-6f, 0.0f, sampler_rng_range(NULL, 0.0f, 1.0f));
    TEST_ASSERT_FLOAT_WITHIN(1e-6f, 0.0f, sampler_rng_range(&a, NAN, 1.0f));
    TEST_ASSERT_FLOAT_WITHIN(1e-6f, 0.0f, sampler_rng_range(&a, 0.0f, INFINITY));
    TEST_ASSERT_FLOAT_WITHIN(1e-6f, 0.0f, sampler_rng_range(&a, 5.0f, 1.0f));
}

static void test_cdf_create_destroy_and_validation(void) {
    float weights[4] = {1.0f, 2.0f, 1.0f, 0.0f};
    SamplerCdf cdf = sampler_cdf_create(weights, 4, -2.0f, 2.0f);
    TEST_ASSERT_TRUE(sampler_cdf_is_valid(&cdf));
    TEST_ASSERT_FLOAT_WITHIN(1e-6f, 0.25f, cdf.cdf[0]);
    TEST_ASSERT_FLOAT_WITHIN(1e-6f, 0.75f, cdf.cdf[1]);
    TEST_ASSERT_FLOAT_WITHIN(1e-6f, 1.0f, cdf.cdf[2]);
    TEST_ASSERT_FLOAT_WITHIN(1e-6f, 1.0f, cdf.cdf[3]);

    sampler_cdf_destroy(&cdf);
    TEST_ASSERT_FALSE(sampler_cdf_is_valid(&cdf));
    sampler_cdf_destroy(&cdf);
    sampler_cdf_destroy(NULL);

    /* Invalid creation arguments */
    TEST_ASSERT_FALSE(sampler_cdf_is_valid(&(SamplerCdf){0}));
    SamplerCdf c_null = sampler_cdf_create(NULL, 4, -1.0f, 1.0f);
    TEST_ASSERT_FALSE(sampler_cdf_is_valid(&c_null));
    SamplerCdf c_zero = sampler_cdf_create(weights, 0, -1.0f, 1.0f);
    TEST_ASSERT_FALSE(sampler_cdf_is_valid(&c_zero));
    SamplerCdf c_overflow = sampler_cdf_create(weights, (SIZE_MAX / sizeof(float)) + 1, -1.0f, 1.0f);
    TEST_ASSERT_FALSE(sampler_cdf_is_valid(&c_overflow));
    SamplerCdf c_oom = sampler_cdf_create(weights, (size_t)1 << 50, -1.0f, 1.0f);
    TEST_ASSERT_FALSE(sampler_cdf_is_valid(&c_oom));

    SamplerCdf c_bad_ymin = sampler_cdf_create(weights, 4, NAN, 1.0f);
    TEST_ASSERT_FALSE(sampler_cdf_is_valid(&c_bad_ymin));
    SamplerCdf c_bad_ymax = sampler_cdf_create(weights, 4, -1.0f, INFINITY);
    TEST_ASSERT_FALSE(sampler_cdf_is_valid(&c_bad_ymax));
    SamplerCdf c_bad_order = sampler_cdf_create(weights, 4, 1.0f, 1.0f);
    TEST_ASSERT_FALSE(sampler_cdf_is_valid(&c_bad_order));

    float neg_weights[2] = {1.0f, -0.5f};
    SamplerCdf c_neg = sampler_cdf_create(neg_weights, 2, -1.0f, 1.0f);
    TEST_ASSERT_FALSE(sampler_cdf_is_valid(&c_neg));

    float nan_weights[2] = {1.0f, NAN};
    SamplerCdf c_nan = sampler_cdf_create(nan_weights, 2, -1.0f, 1.0f);
    TEST_ASSERT_FALSE(sampler_cdf_is_valid(&c_nan));

    float zero_weights[3] = {0.0f, 0.0f, 0.0f};
    SamplerCdf c_tot0 = sampler_cdf_create(zero_weights, 3, -1.0f, 1.0f);
    TEST_ASSERT_FALSE(sampler_cdf_is_valid(&c_tot0));

    /* Remaining branches of sampler_cdf_is_valid */
    float dummy_cdf = 1.0f;
    TEST_ASSERT_FALSE(sampler_cdf_is_valid(NULL));
    TEST_ASSERT_FALSE(sampler_cdf_is_valid(&(SamplerCdf){0, -1.0f, 1.0f, &dummy_cdf}));
    TEST_ASSERT_FALSE(sampler_cdf_is_valid(&(SamplerCdf){1, NAN, 1.0f, &dummy_cdf}));
    TEST_ASSERT_FALSE(sampler_cdf_is_valid(&(SamplerCdf){1, -1.0f, NAN, &dummy_cdf}));
    TEST_ASSERT_FALSE(sampler_cdf_is_valid(&(SamplerCdf){1, 2.0f, 1.0f, &dummy_cdf}));
}

static void test_cdf_invert_with_zero_weight_bins(void) {
    /* Zero-weight bins at start, middle, and end must never be selected */
    float weights[5] = {0.0f, 1.0f, 0.0f, 3.0f, 0.0f};
    SamplerCdf cdf = sampler_cdf_create(weights, 5, 0.0f, 5.0f);
    TEST_ASSERT_TRUE(sampler_cdf_is_valid(&cdf));

    size_t idx = 99;
    TEST_ASSERT_TRUE(sampler_cdf_invert_index(&cdf, -0.25f, &idx));
    TEST_ASSERT_EQUAL_UINT64(1, (uint64_t)idx);

    TEST_ASSERT_TRUE(sampler_cdf_invert_index(&cdf, 0.25f, &idx));
    TEST_ASSERT_EQUAL_UINT64(3, (uint64_t)idx);

    TEST_ASSERT_TRUE(sampler_cdf_invert_index(&cdf, 1.25f, &idx));
    TEST_ASSERT_EQUAL_UINT64(3, (uint64_t)idx);

    float y = 0.0f;
    /* u = 0.125 is halfway through bin 1 (cdf 0..0.25), domain [1.0, 2.0] => 1.5 */
    TEST_ASSERT_TRUE(sampler_cdf_invert_position(&cdf, 0.125f, &y));
    TEST_ASSERT_FLOAT_WITHIN(1e-5f, 1.5f, y);

    /* Invalid inversion checks */
    TEST_ASSERT_FALSE(sampler_cdf_invert_index(NULL, 0.5f, &idx));
    TEST_ASSERT_FALSE(sampler_cdf_invert_index(&cdf, 0.5f, NULL));
    TEST_ASSERT_FALSE(sampler_cdf_invert_index(&cdf, NAN, &idx));
    TEST_ASSERT_FALSE(sampler_cdf_invert_position(&cdf, 0.5f, NULL));
    TEST_ASSERT_FALSE(sampler_cdf_invert_position(&cdf, NAN, &y));

    /* Crafted degenerate CDF with zero span */
    float bad_buf[2] = {0.5f, 0.5f};
    SamplerCdf bad_cdf = {2, 0.0f, 2.0f, bad_buf};
    TEST_ASSERT_FALSE(sampler_cdf_invert_position(&bad_cdf, 1.0f, &y));

    sampler_cdf_destroy(&cdf);
}

static void test_monte_carlo_double_slit_distribution(void) {
    /* Sample 4000 particles from Fraunhofer double-slit intensity and verify interference */
    enum { BINS = 128, SAMPLES = 4000 };
    float profile[BINS];
    float lambda = 0.5e-6f;
    float a = 1.0e-5f;
    float d = 1.0e-4f;
    float L = 1.0f;
    float y_min = -0.015f;
    float y_max = 0.015f;

    TEST_ASSERT_TRUE(wave_sample_fraunhofer_profile(
        profile, BINS, y_min, y_max, lambda, a, d, L, WAVE_MODE_DOUBLE_SLIT));

    SamplerCdf cdf = sampler_cdf_create(profile, BINS, y_min, y_max);
    TEST_ASSERT_TRUE(sampler_cdf_is_valid(&cdf));

    SamplerRng rng;
    sampler_rng_seed(&rng, 20261217ULL);

    size_t central_hits = 0;
    size_t dark_hits = 0;
    float fringe = wave_fringe_spacing(lambda, d, L); /* 0.005 m; dark minimum at +/-0.0025 m */

    for (int i = 0; i < SAMPLES; ++i) {
        size_t bin_idx = 0;
        float pos_y = 0.0f;
        TEST_ASSERT_TRUE(sampler_cdf_sample_index(&cdf, &rng, &bin_idx));
        TEST_ASSERT_TRUE(bin_idx < BINS);

        TEST_ASSERT_TRUE(sampler_cdf_sample_position(&cdf, &rng, &pos_y));
        TEST_ASSERT_TRUE(pos_y >= y_min && pos_y <= y_max);

        if (fabsf(pos_y) < 0.2f * fringe) {
            ++central_hits;
        }
        if (fabsf(fabsf(pos_y) - 0.5f * fringe) < 0.1f * fringe) {
            ++dark_hits;
        }
    }

    /* Central bright fringe must strongly dominate destructive dark fringe */
    TEST_ASSERT_TRUE(central_hits > dark_hits * 5);

    size_t idx_out = 0;
    float y_out = 0.0f;
    TEST_ASSERT_FALSE(sampler_cdf_sample_index(&cdf, NULL, &idx_out));
    TEST_ASSERT_FALSE(sampler_cdf_sample_position(&cdf, NULL, &y_out));

    sampler_cdf_destroy(&cdf);
}

int main(void) {
    UNITY_BEGIN();
    RUN_TEST(test_rng_determinism_and_bounds);
    RUN_TEST(test_cdf_create_destroy_and_validation);
    RUN_TEST(test_cdf_invert_with_zero_weight_bins);
    RUN_TEST(test_monte_carlo_double_slit_distribution);
    return UNITY_END();
}
