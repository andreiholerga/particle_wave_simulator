/**
 * @file test_gui_controls.c
 * @brief Unity unit test suite for Layer 3 GUI controls state synchronization and validation.
 */

#include "unity.h"
#include "ui/gui_controls.h"
#include <math.h>

void setUp(void) {}
void tearDown(void) {}

static void test_create_sync_and_panel_bounds(void) {
    GuiControlsState fallback = gui_controls_create(NULL);
    TEST_ASSERT_TRUE(fallback.last_status.valid);
    TEST_ASSERT_EQUAL_INT(-1, fallback.active_preset);

    QuantumSim sim = quantum_sim_create(77ULL);
    TEST_ASSERT_TRUE(quantum_sim_is_valid(&sim));

    GuiControlsState state = gui_controls_create(&sim);
    TEST_ASSERT_TRUE(state.last_status.valid);
    TEST_ASSERT_FLOAT_WITHIN(1e-4f, sim.params.wavelength_nm, state.draft_params.wavelength_nm);

    state.draft_params.wavelength_nm = 650.0f;
    gui_controls_sync_from_sim(&state, &sim);
    TEST_ASSERT_FLOAT_WITHIN(1e-4f, sim.params.wavelength_nm, state.draft_params.wavelength_nm);

    Rectangle open_rect = gui_controls_panel_bounds(760, false);
    Rectangle closed_rect = gui_controls_panel_bounds(760, true);
    TEST_ASSERT_TRUE(open_rect.height > closed_rect.height);
    TEST_ASSERT_FLOAT_WITHIN(1e-5f, (float)GUI_PANEL_WIDTH, open_rect.width);

    /* NULL safety */
    gui_controls_sync_from_sim(NULL, &sim);
    gui_controls_sync_from_sim(&state, NULL);
    TEST_ASSERT_FALSE(gui_controls_apply_draft(NULL, &sim));
    TEST_ASSERT_FALSE(gui_controls_apply_draft(&state, NULL));
    gui_controls_draw(NULL, &sim, NULL, 1280, 760);
    gui_controls_draw(&state, NULL, NULL, 1280, 760);

    quantum_sim_destroy(&sim);
}

static void test_apply_draft_valid_and_invalid(void) {
    QuantumSim sim = quantum_sim_create(88ULL);
    GuiControlsState state = gui_controls_create(&sim);

    state.draft_params.wavelength_nm = 480.0f;
    TEST_ASSERT_TRUE(gui_controls_apply_draft(&state, &sim));
    TEST_ASSERT_TRUE(state.last_status.valid);
    TEST_ASSERT_FLOAT_WITHIN(1e-4f, 480.0f, sim.params.wavelength_nm);

    /* Invalid overlapping slits should be rejected cleanly without corrupting sim */
    state.draft_params.slit_width_um = 120.0f;
    state.draft_params.slit_separation_um = 80.0f;
    TEST_ASSERT_FALSE(gui_controls_apply_draft(&state, &sim));
    TEST_ASSERT_FALSE(state.last_status.valid);
    TEST_ASSERT_EQUAL_INT(VAL_ERR_SLITS_OVERLAP, state.last_status.code);
    TEST_ASSERT_FLOAT_WITHIN(1e-4f, 20.0f, sim.params.slit_width_um);

    /* NaN draft value also rejected safely */
    state.draft_params = sim.params;
    state.draft_params.emission_rate = NAN;
    TEST_ASSERT_FALSE(gui_controls_apply_draft(&state, &sim));
    TEST_ASSERT_EQUAL_INT(VAL_ERR_NON_FINITE, state.last_status.code);

    /* Sanitize recovers cleanly */
    TEST_ASSERT_TRUE(gui_controls_sanitize_draft(&state, &sim));
    TEST_ASSERT_TRUE(state.last_status.valid);
    TEST_ASSERT_FALSE(gui_controls_sanitize_draft(NULL, &sim));
    TEST_ASSERT_FALSE(gui_controls_sanitize_draft(&state, NULL));

    quantum_sim_destroy(&sim);
}

static void test_presets_and_labels(void) {
    TEST_ASSERT_EQUAL_STRING("Custom", gui_controls_preset_name(-1));
    TEST_ASSERT_EQUAL_STRING("Custom", gui_controls_preset_name(GUI_PRESET_COUNT));
    TEST_ASSERT_EQUAL_STRING("Young 2-Slit", gui_controls_preset_name(0));

    QuantumSim sim = quantum_sim_create(123ULL);
    GuiControlsState state = gui_controls_create(&sim);

    for (int i = 0; i < GUI_PRESET_COUNT; ++i) {
        TEST_ASSERT_TRUE(gui_controls_apply_preset(&state, &sim, i));
        TEST_ASSERT_TRUE(state.last_status.valid);
        TEST_ASSERT_EQUAL_INT(i, state.active_preset);
    }
    TEST_ASSERT_EQUAL_INT(WAVE_MODE_DOUBLE_SLIT, sim.params.slit_mode);

    TEST_ASSERT_FALSE(gui_controls_apply_preset(NULL, &sim, 0));
    TEST_ASSERT_FALSE(gui_controls_apply_preset(&state, NULL, 0));
    TEST_ASSERT_FALSE(gui_controls_apply_preset(&state, &sim, -1));
    TEST_ASSERT_FALSE(gui_controls_apply_preset(&state, &sim, GUI_PRESET_COUNT));

    quantum_sim_destroy(&sim);
}

int main(void) {
    UNITY_BEGIN();
    RUN_TEST(test_create_sync_and_panel_bounds);
    RUN_TEST(test_apply_draft_valid_and_invalid);
    RUN_TEST(test_presets_and_labels);
    return UNITY_END();
}
