/**
 * @file test_renderer_3d.c
 * @brief Unity unit test suite for Layer 3 renderer_3d pure geometry and spectrum helpers.
 */

#include "unity.h"
#include "ui/renderer_3d.h"
#include <math.h>

void setUp(void) {}
void tearDown(void) {}

static void test_renderer_screen_x_mapping(void) {
    TEST_ASSERT_FLOAT_WITHIN(1e-5f, 3.15f, renderer_3d_screen_x(NULL));

    QuantumSim sim = quantum_sim_create(123ULL);
    TEST_ASSERT_TRUE(quantum_sim_is_valid(&sim));

    float sx_default = renderer_3d_screen_x(&sim);
    SimParams far_p = sim.params;
    far_p.screen_distance_m = 4.0f;
    TEST_ASSERT_TRUE(quantum_sim_set_params(&sim, &far_p).valid);
    float sx_far = renderer_3d_screen_x(&sim);
    TEST_ASSERT_TRUE(sx_far > sx_default);

    quantum_sim_destroy(&sim);
}

static void test_wavelength_color_spectrum(void) {
    Color uv = renderer_3d_wavelength_color(250.0f);
    TEST_ASSERT_EQUAL_UINT8(255, uv.b);
    TEST_ASSERT_EQUAL_UINT8(255, uv.r);

    Color blue = renderer_3d_wavelength_color(465.0f);
    TEST_ASSERT_EQUAL_UINT8(255, blue.b);
    TEST_ASSERT_TRUE(blue.g > 0);

    Color cyan = renderer_3d_wavelength_color(500.0f);
    TEST_ASSERT_EQUAL_UINT8(255, cyan.g);

    Color green_yellow = renderer_3d_wavelength_color(545.0f);
    TEST_ASSERT_EQUAL_UINT8(255, green_yellow.g);
    TEST_ASSERT_TRUE(green_yellow.r > 0);

    Color orange = renderer_3d_wavelength_color(610.0f);
    TEST_ASSERT_EQUAL_UINT8(255, orange.r);
    TEST_ASSERT_TRUE(orange.g > 0);

    Color red = renderer_3d_wavelength_color(900.0f);
    TEST_ASSERT_EQUAL_UINT8(255, red.r);
    TEST_ASSERT_EQUAL_UINT8(0, red.g);
    TEST_ASSERT_EQUAL_UINT8(0, red.b);

    Color fallback = renderer_3d_wavelength_color(NAN);
    TEST_ASSERT_EQUAL_UINT8(255, fallback.a);
}

static void test_intensity_color_map(void) {
    Color tint = {0, 255, 128, 255};
    Color low = renderer_3d_intensity_color(0.0f, tint, 200);
    TEST_ASSERT_EQUAL_UINT8(14, low.r);
    TEST_ASSERT_EQUAL_UINT8(200, low.a);

    Color nan_col = renderer_3d_intensity_color(NAN, tint, 180);
    TEST_ASSERT_EQUAL_UINT8(14, nan_col.r);
    TEST_ASSERT_EQUAL_UINT8(180, nan_col.a);

    Color mid = renderer_3d_intensity_color(0.25f, tint, 210);
    TEST_ASSERT_TRUE(mid.g > low.g);

    Color peak = renderer_3d_intensity_color(2.0f, tint, 255);
    TEST_ASSERT_EQUAL_UINT8(255, peak.r);
    TEST_ASSERT_EQUAL_UINT8(255, peak.g);
    TEST_ASSERT_EQUAL_UINT8(255, peak.b);

    /* Screen band color preserves clear brightness steps from dark -> dim -> medium -> peak */
    Color s_zero = renderer_3d_screen_band_color(0.0f, tint);
    Color s_nan = renderer_3d_screen_band_color(NAN, tint);
    Color s_dim = renderer_3d_screen_band_color(0.20f, tint);
    Color s_mid = renderer_3d_screen_band_color(0.55f, tint);
    Color s_peak = renderer_3d_screen_band_color(1.0f, tint);
    TEST_ASSERT_EQUAL_UINT8(s_zero.g, s_nan.g);
    TEST_ASSERT_TRUE(s_dim.g > s_zero.g);
    TEST_ASSERT_TRUE(s_mid.g > s_dim.g + 60U);
    TEST_ASSERT_TRUE(s_peak.r > s_mid.r + 120U);
}

static void test_screen_y_and_slit_mapping(void) {
    TEST_ASSERT_FLOAT_WITHIN(1e-6f, 0.0f, renderer_3d_map_screen_y(NULL, 0.01f));
    TEST_ASSERT_FLOAT_WITHIN(1e-6f, 0.0f, renderer_3d_slit_half_sep_world(NULL));

    QuantumSim sim = quantum_sim_create(55ULL);
    TEST_ASSERT_TRUE(quantum_sim_is_valid(&sim));

    TEST_ASSERT_FLOAT_WITHIN(1e-5f, 0.0f, renderer_3d_map_screen_y(&sim, NAN));
    TEST_ASSERT_FLOAT_WITHIN(1e-5f, -RENDERER_SCREEN_HALF_Z, renderer_3d_map_screen_y(&sim, -1.0f));
    TEST_ASSERT_FLOAT_WITHIN(1e-5f, RENDERER_SCREEN_HALF_Z, renderer_3d_map_screen_y(&sim, 1.0f));
    TEST_ASSERT_FLOAT_WITHIN(1e-5f, 0.0f, renderer_3d_map_screen_y(&sim, 0.0f));

    float dbl_sep = renderer_3d_slit_half_sep_world(&sim);
    TEST_ASSERT_TRUE(dbl_sep > 0.1f);

    SimParams single = sim.params;
    single.slit_mode = WAVE_MODE_SINGLE_SLIT;
    TEST_ASSERT_TRUE(quantum_sim_set_params(&sim, &single).valid);
    TEST_ASSERT_FLOAT_WITHIN(1e-6f, 0.0f, renderer_3d_slit_half_sep_world(&sim));

    quantum_sim_destroy(&sim);
}

static void test_slit_width_and_quantum_eraser_overlay(void) {
    TEST_ASSERT_FLOAT_WITHIN(1e-6f, 0.0f, renderer_3d_slit_width_world(NULL));
    float coh[QUANTUM_SIM_PROFILE_BINS];
    float inc[QUANTUM_SIM_PROFILE_BINS];
    TEST_ASSERT_FALSE(renderer_3d_quantum_eraser_reference(NULL, coh, inc, QUANTUM_SIM_PROFILE_BINS));

    QuantumSim sim = quantum_sim_create(321ULL);
    TEST_ASSERT_TRUE(quantum_sim_is_valid(&sim));

    float narrow_w = renderer_3d_slit_width_world(&sim);
    SimParams wide = sim.params;
    wide.slit_width_um = 120.0f;
    wide.slit_separation_um = 300.0f;
    wide.slit_mode = WAVE_MODE_WHICH_WAY;
    TEST_ASSERT_TRUE(quantum_sim_set_params(&sim, &wide).valid);
    float wide_w = renderer_3d_slit_width_world(&sim);
    TEST_ASSERT_TRUE(wide_w > narrow_w);

    /* Use thin slits for crisp central double-slit fringes vs broad incoherent envelope */
    wide.slit_width_um = 20.0f;
    wide.slit_separation_um = 150.0f;
    TEST_ASSERT_TRUE(quantum_sim_set_params(&sim, &wide).valid);

    /* Quantum eraser comparison produces coherent interference fringes and collapsed envelope */
    TEST_ASSERT_FALSE(renderer_3d_quantum_eraser_reference(&sim, NULL, inc, QUANTUM_SIM_PROFILE_BINS));
    TEST_ASSERT_FALSE(renderer_3d_quantum_eraser_reference(&sim, coh, NULL, QUANTUM_SIM_PROFILE_BINS));
    TEST_ASSERT_FALSE(renderer_3d_quantum_eraser_reference(&sim, coh, inc, 16U));
    TEST_ASSERT_TRUE(renderer_3d_quantum_eraser_reference(&sim, coh, inc, QUANTUM_SIM_PROFILE_BINS));

    float min_coh_near_center = 1.0f;
    float min_inc_near_center = 1.0f;
    size_t mid = QUANTUM_SIM_PROFILE_BINS / 2U;
    for (size_t i = mid - 16U; i <= mid + 16U; ++i) {
        if (coh[i] < min_coh_near_center) {
            min_coh_near_center = coh[i];
        }
        if (inc[i] < min_inc_near_center) {
            min_inc_near_center = inc[i];
        }
    }
    /* Coherent interference plunges cleanly at dark fringes while incoherent sum stays broad */
    TEST_ASSERT_TRUE(min_coh_near_center < 0.15f);
    TEST_ASSERT_TRUE(min_inc_near_center > min_coh_near_center + 0.30f);

    quantum_sim_destroy(&sim);
}

int main(void) {
    UNITY_BEGIN();
    RUN_TEST(test_renderer_screen_x_mapping);
    RUN_TEST(test_wavelength_color_spectrum);
    RUN_TEST(test_intensity_color_map);
    RUN_TEST(test_screen_y_and_slit_mapping);
    RUN_TEST(test_slit_width_and_quantum_eraser_overlay);
    return UNITY_END();
}
