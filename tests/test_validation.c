/**
 * @file test_validation.c
 * @brief Unity unit test suite for Layer 2 input validation service.
 */

#include "unity.h"
#include "services/validation.h"
#include <math.h>

void setUp(void) {}
void tearDown(void) {}

static void test_default_params_valid_and_finite_helper(void) {
    SimParams p = validation_default_params();
    ValidationResult res = validation_check_params(&p);
    TEST_ASSERT_TRUE(res.valid);
    TEST_ASSERT_EQUAL_INT(VAL_OK, res.code);

    TEST_ASSERT_TRUE(validation_is_finite(0.0f));
    TEST_ASSERT_FALSE(validation_is_finite(NAN));
    TEST_ASSERT_FALSE(validation_is_finite(INFINITY));
    TEST_ASSERT_FALSE(validation_is_finite(-INFINITY));
}

static void test_individual_field_validators(void) {
    /* Wavelength */
    TEST_ASSERT_TRUE(validation_check_wavelength(550.0f).valid);
    TEST_ASSERT_EQUAL_INT(VAL_ERR_NON_FINITE, validation_check_wavelength(NAN).code);
    TEST_ASSERT_EQUAL_INT(VAL_ERR_WAVELENGTH_RANGE, validation_check_wavelength(100.0f).code);
    TEST_ASSERT_EQUAL_INT(VAL_ERR_WAVELENGTH_RANGE, validation_check_wavelength(1500.0f).code);

    /* Slit geometry */
    TEST_ASSERT_TRUE(validation_check_slit_geometry(20.0f, 100.0f, WAVE_MODE_DOUBLE_SLIT).valid);
    TEST_ASSERT_TRUE(validation_check_slit_geometry(50.0f, 20.0f, WAVE_MODE_SINGLE_SLIT).valid);
    TEST_ASSERT_EQUAL_INT(VAL_ERR_SLIT_MODE_INVALID,
                          validation_check_slit_geometry(20.0f, 100.0f, (WaveSlitMode)99).code);
    TEST_ASSERT_EQUAL_INT(VAL_ERR_NON_FINITE,
                          validation_check_slit_geometry(INFINITY, 100.0f, WAVE_MODE_DOUBLE_SLIT).code);
    TEST_ASSERT_EQUAL_INT(VAL_ERR_SLIT_WIDTH_RANGE,
                          validation_check_slit_geometry(1.0f, 100.0f, WAVE_MODE_DOUBLE_SLIT).code);
    TEST_ASSERT_EQUAL_INT(VAL_ERR_SLIT_WIDTH_RANGE,
                          validation_check_slit_geometry(250.0f, 300.0f, WAVE_MODE_DOUBLE_SLIT).code);
    TEST_ASSERT_EQUAL_INT(VAL_ERR_NON_FINITE,
                          validation_check_slit_geometry(20.0f, NAN, WAVE_MODE_DOUBLE_SLIT).code);
    TEST_ASSERT_EQUAL_INT(VAL_ERR_SLIT_SEPARATION_RANGE,
                          validation_check_slit_geometry(2.0f, 5.0f, WAVE_MODE_DOUBLE_SLIT).code);
    TEST_ASSERT_EQUAL_INT(VAL_ERR_SLIT_SEPARATION_RANGE,
                          validation_check_slit_geometry(20.0f, 1200.0f, WAVE_MODE_DOUBLE_SLIT).code);
    TEST_ASSERT_EQUAL_INT(VAL_ERR_SLITS_OVERLAP,
                          validation_check_slit_geometry(50.0f, 50.0f, WAVE_MODE_DOUBLE_SLIT).code);
    TEST_ASSERT_EQUAL_INT(VAL_ERR_SLITS_OVERLAP,
                          validation_check_slit_geometry(60.0f, 40.0f, WAVE_MODE_WHICH_WAY).code);

    /* Screen distance */
    TEST_ASSERT_TRUE(validation_check_screen_distance(1.0f).valid);
    TEST_ASSERT_EQUAL_INT(VAL_ERR_NON_FINITE, validation_check_screen_distance(-INFINITY).code);
    TEST_ASSERT_EQUAL_INT(VAL_ERR_SCREEN_DISTANCE_RANGE, validation_check_screen_distance(0.1f).code);
    TEST_ASSERT_EQUAL_INT(VAL_ERR_SCREEN_DISTANCE_RANGE, validation_check_screen_distance(6.0f).code);

    /* Emission rate */
    TEST_ASSERT_TRUE(validation_check_emission_rate(500.0f).valid);
    TEST_ASSERT_EQUAL_INT(VAL_ERR_NON_FINITE, validation_check_emission_rate(NAN).code);
    TEST_ASSERT_EQUAL_INT(VAL_ERR_EMISSION_RATE_RANGE, validation_check_emission_rate(0.5f).code);
    TEST_ASSERT_EQUAL_INT(VAL_ERR_EMISSION_RATE_RANGE, validation_check_emission_rate(2500.0f).code);
}

static void test_check_params_failures(void) {
    TEST_ASSERT_EQUAL_INT(VAL_ERR_NULL_INPUT, validation_check_params(NULL).code);

    SimParams p = validation_default_params();
    p.wavelength_nm = 50.0f;
    TEST_ASSERT_EQUAL_INT(VAL_ERR_WAVELENGTH_RANGE, validation_check_params(&p).code);

    p = validation_default_params();
    p.slit_width_um = 20.0f;
    p.slit_separation_um = 20.0f;
    TEST_ASSERT_EQUAL_INT(VAL_ERR_SLITS_OVERLAP, validation_check_params(&p).code);

    p = validation_default_params();
    p.screen_distance_m = 0.0f;
    TEST_ASSERT_EQUAL_INT(VAL_ERR_SCREEN_DISTANCE_RANGE, validation_check_params(&p).code);

    p = validation_default_params();
    p.emission_rate = 0.0f;
    TEST_ASSERT_EQUAL_INT(VAL_ERR_EMISSION_RATE_RANGE, validation_check_params(&p).code);

    p = validation_default_params();
    p.display_mode = (SimDisplayMode)2;
    TEST_ASSERT_EQUAL_INT(VAL_ERR_DISPLAY_MODE_INVALID, validation_check_params(&p).code);

    p = validation_default_params();
    p.display_mode = (SimDisplayMode)42;
    TEST_ASSERT_EQUAL_INT(VAL_ERR_DISPLAY_MODE_INVALID, validation_check_params(&p).code);
}

static void test_clamp_params_sanitization(void) {
    SimParams from_null = validation_clamp_params(NULL);
    TEST_ASSERT_TRUE(validation_check_params(&from_null).valid);

    /* Non-finite and out-of-range fields */
    SimParams corrupted = {
        NAN,
        -10.0f,
        5000.0f,
        INFINITY,
        0.0f,
        (WaveSlitMode)77,
        (SimDisplayMode)-1
    };
    SimParams clamped = validation_clamp_params(&corrupted);
    TEST_ASSERT_TRUE(validation_check_params(&clamped).valid);
    TEST_ASSERT_FLOAT_WITHIN(1e-5f, 550.0f, clamped.wavelength_nm);
    TEST_ASSERT_FLOAT_WITHIN(1e-5f, SIM_MIN_SLIT_WIDTH_UM, clamped.slit_width_um);
    TEST_ASSERT_FLOAT_WITHIN(1e-5f, SIM_MAX_SLIT_SEPARATION_UM, clamped.slit_separation_um);
    TEST_ASSERT_FLOAT_WITHIN(1e-5f, 1.5f, clamped.screen_distance_m);
    TEST_ASSERT_FLOAT_WITHIN(1e-5f, SIM_MIN_EMISSION_RATE, clamped.emission_rate);
    TEST_ASSERT_EQUAL_INT(WAVE_MODE_DOUBLE_SLIT, clamped.slit_mode);
    TEST_ASSERT_EQUAL_INT(SIM_MODE_WAVE, clamped.display_mode);

    /* Overlapping double-slit widths clamped so separation > width */
    SimParams overlap_hi = {2000.0f, 100.0f, 50.0f, 10.0f, 5000.0f, WAVE_MODE_WHICH_WAY, SIM_MODE_WAVE};
    SimParams fixed_hi = validation_clamp_params(&overlap_hi);
    TEST_ASSERT_TRUE(validation_check_params(&fixed_hi).valid);
    TEST_ASSERT_TRUE(fixed_hi.slit_separation_um > fixed_hi.slit_width_um);

    SimParams overlap_lo = {400.0f, 4.0f, 3.0f, 1.0f, 10.0f, WAVE_MODE_DOUBLE_SLIT, SIM_MODE_PARTICLE};
    SimParams fixed_lo = validation_clamp_params(&overlap_lo);
    TEST_ASSERT_TRUE(validation_check_params(&fixed_lo).valid);
    TEST_ASSERT_FLOAT_WITHIN(1e-5f, SIM_MIN_SLIT_SEPARATION_UM, fixed_lo.slit_separation_um);

    /* Single-slit mode allows slit_width > slit_separation without adjusting separation */
    SimParams single_ok = {550.0f, 80.0f, 20.0f, 1.0f, 100.0f, WAVE_MODE_SINGLE_SLIT, SIM_MODE_WAVE};
    SimParams single_clamped = validation_clamp_params(&single_ok);
    TEST_ASSERT_TRUE(validation_check_params(&single_clamped).valid);
    TEST_ASSERT_FLOAT_WITHIN(1e-5f, 20.0f, single_clamped.slit_separation_um);
}

static void test_exact_boundaries_and_max_slit_overlap_clamping(void) {
    /* Exact legal minimums */
    SimParams min_p = {
        SIM_MIN_WAVELENGTH_NM,
        SIM_MIN_SLIT_WIDTH_UM,
        SIM_MIN_SLIT_SEPARATION_UM,
        SIM_MIN_SCREEN_DISTANCE_M,
        SIM_MIN_EMISSION_RATE,
        WAVE_MODE_DOUBLE_SLIT,
        SIM_MODE_WAVE
    };
    ValidationResult res_min = validation_check_params(&min_p);
    TEST_ASSERT_TRUE(res_min.valid);
    TEST_ASSERT_EQUAL_STRING("Parameters valid.", res_min.message);

    /* Exact legal maximums */
    SimParams max_p = {
        SIM_MAX_WAVELENGTH_NM,
        SIM_MAX_SLIT_WIDTH_UM,
        SIM_MAX_SLIT_SEPARATION_UM,
        SIM_MAX_SCREEN_DISTANCE_M,
        SIM_MAX_EMISSION_RATE,
        WAVE_MODE_DOUBLE_SLIT,
        SIM_MODE_PARTICLE
    };
    TEST_ASSERT_TRUE(validation_check_params(&max_p).valid);

    /* Clamping when slit_width == SIM_MAX_SLIT_WIDTH_UM and separation overlaps */
    SimParams max_overlap = max_p;
    max_overlap.slit_separation_um = SIM_MAX_SLIT_WIDTH_UM;
    TEST_ASSERT_EQUAL_INT(VAL_ERR_SLITS_OVERLAP, validation_check_params(&max_overlap).code);
    SimParams clamped = validation_clamp_params(&max_overlap);
    TEST_ASSERT_TRUE(validation_check_params(&clamped).valid);
    TEST_ASSERT_FLOAT_WITHIN(1e-4f, SIM_MAX_SLIT_WIDTH_UM + 1.0f, clamped.slit_separation_um);

    /* Negative infinity across every numeric field is safely rejected and sanitized */
    SimParams neg_inf = {
        -INFINITY, -INFINITY, -INFINITY, -INFINITY, -INFINITY,
        (WaveSlitMode)-5, (SimDisplayMode)999
    };
    TEST_ASSERT_EQUAL_INT(VAL_ERR_NON_FINITE, validation_check_params(&neg_inf).code);
    SimParams fixed = validation_clamp_params(&neg_inf);
    TEST_ASSERT_TRUE(validation_check_params(&fixed).valid);
}

int main(void) {
    UNITY_BEGIN();
    RUN_TEST(test_default_params_valid_and_finite_helper);
    RUN_TEST(test_individual_field_validators);
    RUN_TEST(test_check_params_failures);
    RUN_TEST(test_clamp_params_sanitization);
    RUN_TEST(test_exact_boundaries_and_max_slit_overlap_clamping);
    return UNITY_END();
}
