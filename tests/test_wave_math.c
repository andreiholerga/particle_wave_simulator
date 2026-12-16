/**
 * @file test_wave_math.c
 * @brief Unity unit test suite for Layer 1 wave helpers and Fraunhofer intensity models.
 */

#include "unity.h"
#include "math/wave_math.h"
#include <math.h>

#define TEST_PI 3.14159265358979323846f

void setUp(void) {}
void tearDown(void) {}

static void test_wave_sinc(void) {
    TEST_ASSERT_FLOAT_WITHIN(1e-6f, 1.0f, wave_sinc(0.0f));
    TEST_ASSERT_FLOAT_WITHIN(1e-6f, 1.0f - (5e-5f * 5e-5f) / 6.0f, wave_sinc(5e-5f));
    TEST_ASSERT_FLOAT_WITHIN(1e-5f, 0.0f, wave_sinc(TEST_PI));
    TEST_ASSERT_FLOAT_WITHIN(1e-5f, 2.0f / TEST_PI, wave_sinc(0.5f * TEST_PI));
    TEST_ASSERT_FLOAT_WITHIN(1e-6f, 0.0f, wave_sinc(NAN));
    TEST_ASSERT_FLOAT_WITHIN(1e-6f, 0.0f, wave_sinc(INFINITY));
}

static void test_fraunhofer_single_slit(void) {
    float lambda = 0.5e-6f;
    float a = 2.0e-5f;
    float L = 1.0f;

    /* Central maximum at y = 0 */
    TEST_ASSERT_FLOAT_WITHIN(1e-6f, 1.0f, wave_fraunhofer_single_slit(0.0f, lambda, a, L));

    /* First diffraction minimum at sin(theta) = lambda / a => y = L * tan(asin(lambda / a)) */
    float sin_th = lambda / a;
    float y_min1 = L * (sin_th / sqrtf(1.0f - sin_th * sin_th));
    TEST_ASSERT_FLOAT_WITHIN(1e-5f, 0.0f, wave_fraunhofer_single_slit(y_min1, lambda, a, L));

    /* Symmetry */
    TEST_ASSERT_FLOAT_WITHIN(
        1e-6f,
        wave_fraunhofer_single_slit(0.01f, lambda, a, L),
        wave_fraunhofer_single_slit(-0.01f, lambda, a, L));

    /* Invalid inputs return 0.0f safely */
    TEST_ASSERT_FLOAT_WITHIN(1e-6f, 0.0f, wave_fraunhofer_single_slit(NAN, lambda, a, L));
    TEST_ASSERT_FLOAT_WITHIN(1e-6f, 0.0f, wave_fraunhofer_single_slit(0.0f, 0.0f, a, L));
    TEST_ASSERT_FLOAT_WITHIN(1e-6f, 0.0f, wave_fraunhofer_single_slit(0.0f, lambda, -a, L));
    TEST_ASSERT_FLOAT_WITHIN(1e-6f, 0.0f, wave_fraunhofer_single_slit(0.0f, lambda, a, 0.0f));
}

static void test_fraunhofer_double_slit(void) {
    float lambda = 0.5e-6f;
    float a = 1.0e-5f;
    float d = 1.0e-4f;
    float L = 1.0f;

    /* Central bright fringe */
    TEST_ASSERT_FLOAT_WITHIN(1e-6f, 1.0f, wave_fraunhofer_double_slit(0.0f, lambda, a, d, L));

    /* First destructive interference minimum: sin(theta) = lambda / (2d) */
    float sin_dark = lambda / (2.0f * d);
    float y_dark = L * (sin_dark / sqrtf(1.0f - sin_dark * sin_dark));
    TEST_ASSERT_FLOAT_WITHIN(1e-5f, 0.0f, wave_fraunhofer_double_slit(y_dark, lambda, a, d, L));

    /* First bright secondary fringe: sin(theta) = lambda / d */
    float sin_bright = lambda / d;
    float y_bright = L * (sin_bright / sqrtf(1.0f - sin_bright * sin_bright));
    float single_at_bright = wave_fraunhofer_single_slit(y_bright, lambda, a, L);
    TEST_ASSERT_FLOAT_WITHIN(1e-5f, single_at_bright, wave_fraunhofer_double_slit(y_bright, lambda, a, d, L));

    /* Invalid inputs */
    TEST_ASSERT_FLOAT_WITHIN(1e-6f, 0.0f, wave_fraunhofer_double_slit(INFINITY, lambda, a, d, L));
    TEST_ASSERT_FLOAT_WITHIN(1e-6f, 0.0f, wave_fraunhofer_double_slit(0.0f, -1.0f, a, d, L));
    TEST_ASSERT_FLOAT_WITHIN(1e-6f, 0.0f, wave_fraunhofer_double_slit(0.0f, lambda, 0.0f, d, L));
    TEST_ASSERT_FLOAT_WITHIN(1e-6f, 0.0f, wave_fraunhofer_double_slit(0.0f, lambda, a, 0.0f, L));
    TEST_ASSERT_FLOAT_WITHIN(1e-6f, 0.0f, wave_fraunhofer_double_slit(0.0f, lambda, a, d, -1.0f));
}

static void test_fraunhofer_which_way_and_fringe_spacing(void) {
    float lambda = 0.5e-6f;
    float a = 1.0e-5f;
    float d = 1.0e-4f;
    float L = 1.0f;

    /* Which-way has no zero at the coherent destructive minimum */
    float sin_dark = lambda / (2.0f * d);
    float y_dark = L * (sin_dark / sqrtf(1.0f - sin_dark * sin_dark));
    float which_way_dark = wave_fraunhofer_which_way(y_dark, lambda, a, d, L);
    TEST_ASSERT_TRUE(which_way_dark > 0.9f);

    /* Invalid inputs for which-way */
    TEST_ASSERT_FLOAT_WITHIN(1e-6f, 0.0f, wave_fraunhofer_which_way(NAN, lambda, a, d, L));
    TEST_ASSERT_FLOAT_WITHIN(1e-6f, 0.0f, wave_fraunhofer_which_way(0.0f, 0.0f, a, d, L));
    TEST_ASSERT_FLOAT_WITHIN(1e-6f, 0.0f, wave_fraunhofer_which_way(0.0f, lambda, 0.0f, d, L));
    TEST_ASSERT_FLOAT_WITHIN(1e-6f, 0.0f, wave_fraunhofer_which_way(0.0f, lambda, a, 0.0f, L));
    TEST_ASSERT_FLOAT_WITHIN(1e-6f, 0.0f, wave_fraunhofer_which_way(0.0f, lambda, a, d, 0.0f));

    /* Fringe spacing delta_y = lambda * L / d */
    TEST_ASSERT_FLOAT_WITHIN(1e-7f, 5.0e-3f, wave_fringe_spacing(lambda, d, L));
    TEST_ASSERT_FLOAT_WITHIN(1e-6f, 0.0f, wave_fringe_spacing(0.0f, d, L));
    TEST_ASSERT_FLOAT_WITHIN(1e-6f, 0.0f, wave_fringe_spacing(lambda, -d, L));
    TEST_ASSERT_FLOAT_WITHIN(1e-6f, 0.0f, wave_fringe_spacing(lambda, d, NAN));
}

static void test_wave_plane_1d_and_circular_2d(void) {
    Complex p0 = wave_plane_1d(0.0f, 0.0f, 2.0f, 3.0f, 2.5f);
    TEST_ASSERT_FLOAT_WITHIN(1e-5f, 2.5f, p0.real);
    TEST_ASSERT_FLOAT_WITHIN(1e-5f, 0.0f, p0.imag);

    Complex p_quarter = wave_plane_1d(0.25f * TEST_PI, 0.0f, 2.0f, 1.0f, 1.0f);
    TEST_ASSERT_FLOAT_WITHIN(1e-5f, 0.0f, p_quarter.real);
    TEST_ASSERT_FLOAT_WITHIN(1e-5f, 1.0f, p_quarter.imag);

    /* Non-finite checks */
    Complex bad1 = wave_plane_1d(NAN, 0.0f, 1.0f, 1.0f, 1.0f);
    Complex bad2 = wave_plane_1d(0.0f, INFINITY, 1.0f, 1.0f, 1.0f);
    Complex bad3 = wave_plane_1d(0.0f, 0.0f, NAN, 1.0f, 1.0f);
    Complex bad4 = wave_plane_1d(0.0f, 0.0f, 1.0f, NAN, 1.0f);
    Complex bad5 = wave_plane_1d(0.0f, 0.0f, 1.0f, 1.0f, INFINITY);
    TEST_ASSERT_FLOAT_WITHIN(1e-6f, 0.0f, abs_sq_complex(bad1));
    TEST_ASSERT_FLOAT_WITHIN(1e-6f, 0.0f, abs_sq_complex(bad2));
    TEST_ASSERT_FLOAT_WITHIN(1e-6f, 0.0f, abs_sq_complex(bad3));
    TEST_ASSERT_FLOAT_WITHIN(1e-6f, 0.0f, abs_sq_complex(bad4));
    TEST_ASSERT_FLOAT_WITHIN(1e-6f, 0.0f, abs_sq_complex(bad5));

    /* 2D circular wave */
    Vec2 src = vec2_create(0.0f, 0.0f);
    Vec2 at_src = vec2_create(0.0f, 0.0f);
    Complex c0 = wave_circular_2d(at_src, src, 0.0f, 1.0f, 1.0f, 4.0f);
    TEST_ASSERT_FLOAT_WITHIN(1e-5f, 4.0f, c0.real);
    TEST_ASSERT_FLOAT_WITHIN(1e-5f, 0.0f, c0.imag);

    Vec2 pos = vec2_create(3.0f, 0.0f);
    Complex c3 = wave_circular_2d(pos, src, 0.0f, TEST_PI / 3.0f, 0.0f, 2.0f);
    /* r = 3, atten = 2 / sqrt(4) = 1, phase = pi */
    TEST_ASSERT_FLOAT_WITHIN(1e-5f, -1.0f, c3.real);
    TEST_ASSERT_FLOAT_WITHIN(1e-5f, 0.0f, c3.imag);

    /* Non-finite checks on 2D circular wave */
    TEST_ASSERT_FLOAT_WITHIN(1e-6f, 0.0f, abs_sq_complex(wave_circular_2d(vec2_create(NAN, 0.0f), src, 0.0f, 1.0f, 1.0f, 1.0f)));
    TEST_ASSERT_FLOAT_WITHIN(1e-6f, 0.0f, abs_sq_complex(wave_circular_2d(pos, vec2_create(0.0f, INFINITY), 0.0f, 1.0f, 1.0f, 1.0f)));
    TEST_ASSERT_FLOAT_WITHIN(1e-6f, 0.0f, abs_sq_complex(wave_circular_2d(pos, src, NAN, 1.0f, 1.0f, 1.0f)));
    TEST_ASSERT_FLOAT_WITHIN(1e-6f, 0.0f, abs_sq_complex(wave_circular_2d(pos, src, 0.0f, NAN, 1.0f, 1.0f)));
    TEST_ASSERT_FLOAT_WITHIN(1e-6f, 0.0f, abs_sq_complex(wave_circular_2d(pos, src, 0.0f, 1.0f, NAN, 1.0f)));
    TEST_ASSERT_FLOAT_WITHIN(1e-6f, 0.0f, abs_sq_complex(wave_circular_2d(pos, src, 0.0f, 1.0f, 1.0f, NAN)));
}

static void test_sample_fraunhofer_profile(void) {
    float buf[5] = {0};
    float lambda = 0.5e-6f;
    float a = 1.0e-5f;
    float d = 1.0e-4f;
    float L = 1.0f;

    TEST_ASSERT_TRUE(wave_sample_fraunhofer_profile(buf, 5, -0.02f, 0.02f, lambda, a, d, L, WAVE_MODE_SINGLE_SLIT));
    TEST_ASSERT_FLOAT_WITHIN(1e-6f, 1.0f, buf[2]);

    TEST_ASSERT_TRUE(wave_sample_fraunhofer_profile(buf, 5, -0.02f, 0.02f, lambda, a, d, L, WAVE_MODE_DOUBLE_SLIT));
    TEST_ASSERT_FLOAT_WITHIN(1e-6f, 1.0f, buf[2]);

    TEST_ASSERT_TRUE(wave_sample_fraunhofer_profile(buf, 5, -0.02f, 0.02f, lambda, a, d, L, WAVE_MODE_WHICH_WAY));
    TEST_ASSERT_TRUE(buf[2] > 0.99f);

    float single_pt = 0.0f;
    TEST_ASSERT_TRUE(wave_sample_fraunhofer_profile(&single_pt, 1, -0.01f, 0.01f, lambda, a, 0.0f, L, WAVE_MODE_SINGLE_SLIT));
    TEST_ASSERT_FLOAT_WITHIN(1e-6f, 1.0f, single_pt);

    /* Validation failures */
    TEST_ASSERT_FALSE(wave_sample_fraunhofer_profile(NULL, 5, -0.02f, 0.02f, lambda, a, d, L, WAVE_MODE_DOUBLE_SLIT));
    TEST_ASSERT_FALSE(wave_sample_fraunhofer_profile(buf, 0, -0.02f, 0.02f, lambda, a, d, L, WAVE_MODE_DOUBLE_SLIT));
    TEST_ASSERT_FALSE(wave_sample_fraunhofer_profile(buf, 5, NAN, 0.02f, lambda, a, d, L, WAVE_MODE_DOUBLE_SLIT));
    TEST_ASSERT_FALSE(wave_sample_fraunhofer_profile(buf, 5, -0.02f, NAN, lambda, a, d, L, WAVE_MODE_DOUBLE_SLIT));
    TEST_ASSERT_FALSE(wave_sample_fraunhofer_profile(buf, 5, 0.02f, -0.02f, lambda, a, d, L, WAVE_MODE_DOUBLE_SLIT));
    TEST_ASSERT_FALSE(wave_sample_fraunhofer_profile(buf, 5, -0.02f, 0.02f, 0.0f, a, d, L, WAVE_MODE_DOUBLE_SLIT));
    TEST_ASSERT_FALSE(wave_sample_fraunhofer_profile(buf, 5, -0.02f, 0.02f, lambda, 0.0f, d, L, WAVE_MODE_DOUBLE_SLIT));
    TEST_ASSERT_FALSE(wave_sample_fraunhofer_profile(buf, 5, -0.02f, 0.02f, lambda, a, d, 0.0f, WAVE_MODE_DOUBLE_SLIT));
    TEST_ASSERT_FALSE(wave_sample_fraunhofer_profile(buf, 5, -0.02f, 0.02f, lambda, a, 0.0f, L, WAVE_MODE_DOUBLE_SLIT));
    TEST_ASSERT_FALSE(wave_sample_fraunhofer_profile(buf, 5, -0.02f, 0.02f, lambda, a, d, L, (WaveSlitMode)99));
}

int main(void) {
    UNITY_BEGIN();
    RUN_TEST(test_wave_sinc);
    RUN_TEST(test_fraunhofer_single_slit);
    RUN_TEST(test_fraunhofer_double_slit);
    RUN_TEST(test_fraunhofer_which_way_and_fringe_spacing);
    RUN_TEST(test_wave_plane_1d_and_circular_2d);
    RUN_TEST(test_sample_fraunhofer_profile);
    return UNITY_END();
}
