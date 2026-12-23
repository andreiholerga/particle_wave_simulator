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

static void test_transport_actions_and_telemetry(void) {
    GuiTelemetry invalid_tel = gui_controls_collect_telemetry(NULL, NULL);
    TEST_ASSERT_EQUAL_UINT(0U, invalid_tel.total_hits);
    TEST_ASSERT_FALSE(invalid_tel.validation_valid);

    QuantumSim sim = quantum_sim_create(555ULL);
    GuiControlsState state = gui_controls_create(&sim);

    /* Initial telemetry check: fringe spacing = lambda * L / d */
    float expected_dy_mm = (sim.params.wavelength_nm * 1e-9f) *
        sim.params.screen_distance_m / (sim.params.slit_separation_um * 1e-6f) * 1000.0f;
    GuiTelemetry tel0 = gui_controls_collect_telemetry(&state, &sim);
    TEST_ASSERT_TRUE(tel0.validation_valid);
    TEST_ASSERT_FALSE(tel0.paused);
    TEST_ASSERT_FLOAT_WITHIN(1e-3f, expected_dy_mm, tel0.fringe_spacing_mm);

    /* Pause toggle action */
    TEST_ASSERT_TRUE(gui_controls_execute_action(&state, &sim, GUI_ACTION_TOGGLE_PAUSE, 1.0f / 60.0f));
    TEST_ASSERT_TRUE(sim.paused);

    /* Continuous step while paused should keep elapsed_time constant; step_once advances it */
    TEST_ASSERT_TRUE(quantum_sim_step(&sim, 1.0f / 60.0f));
    TEST_ASSERT_FLOAT_WITHIN(1e-6f, 0.0f, sim.elapsed_time);
    TEST_ASSERT_TRUE(gui_controls_execute_action(&state, &sim, GUI_ACTION_STEP_ONCE, 0.02f));
    TEST_ASSERT_FLOAT_WITHIN(1e-5f, 0.02f, sim.elapsed_time);

    /* Step multiple ticks in Particle mode so active particles & hits appear in telemetry */
    state.draft_params.display_mode = SIM_MODE_PARTICLE;
    TEST_ASSERT_TRUE(gui_controls_apply_draft(&state, &sim));
    TEST_ASSERT_TRUE(gui_controls_execute_action(&state, &sim, GUI_ACTION_TOGGLE_PAUSE, 1.0f / 60.0f));
    for (int i = 0; i < 60; ++i) {
        TEST_ASSERT_TRUE(gui_controls_execute_action(&state, &sim, GUI_ACTION_STEP_ONCE, 0.05f));
    }
    GuiTelemetry tel1 = gui_controls_collect_telemetry(NULL, &sim);
    TEST_ASSERT_TRUE(tel1.paused);
    TEST_ASSERT_EQUAL_INT(SIM_MODE_PARTICLE, tel1.display_mode);
    TEST_ASSERT_TRUE(tel1.total_hits > 0U || tel1.active_particles > 0U);
    TEST_ASSERT_TRUE(tel1.elapsed_time > 2.5f);

    /* Reset action clears accumulated hits, particles, and elapsed time */
    TEST_ASSERT_TRUE(gui_controls_execute_action(&state, &sim, GUI_ACTION_RESET, 0.016f));
    GuiTelemetry tel_reset = gui_controls_collect_telemetry(&state, &sim);
    TEST_ASSERT_EQUAL_UINT(0U, tel_reset.total_hits);
    TEST_ASSERT_EQUAL_UINT(0U, tel_reset.active_particles);
    TEST_ASSERT_FLOAT_WITHIN(1e-6f, 0.0f, tel_reset.elapsed_time);

    /* Panel toggle and preset shortcut actions */
    TEST_ASSERT_TRUE(gui_controls_execute_action(&state, &sim, GUI_ACTION_TOGGLE_PANEL, 0.016f));
    TEST_ASSERT_TRUE(state.panel_collapsed);
    TEST_ASSERT_TRUE(gui_controls_execute_action(&state, &sim, GUI_ACTION_PRESET_3, 0.016f));
    TEST_ASSERT_EQUAL_INT(2, state.active_preset);
    TEST_ASSERT_EQUAL_INT(WAVE_MODE_WHICH_WAY, sim.params.slit_mode);

    /* Reject bad actions and invalid inputs safely */
    TEST_ASSERT_FALSE(gui_controls_execute_action(&state, &sim, GUI_ACTION_NONE, 0.016f));
    TEST_ASSERT_FALSE(gui_controls_execute_action(&state, &sim, GUI_ACTION_STEP_ONCE, -0.1f));
    TEST_ASSERT_FALSE(gui_controls_execute_action(&state, &sim, GUI_ACTION_STEP_ONCE, NAN));
    TEST_ASSERT_FALSE(gui_controls_execute_action(&state, NULL, GUI_ACTION_TOGGLE_PAUSE, 0.016f));
    TEST_ASSERT_FALSE(gui_controls_execute_action(&state, NULL, GUI_ACTION_RESET, 0.016f));
    TEST_ASSERT_FALSE(gui_controls_execute_action(NULL, &sim, GUI_ACTION_TOGGLE_PANEL, 0.016f));

    quantum_sim_destroy(&sim);
}

static void test_every_gui_input_validation_path(void) {
    QuantumSim sim = quantum_sim_create(999ULL);
    GuiControlsState state = gui_controls_create(&sim);
    SimParams good = sim.params;

    /* Small / zero screen height clamps panel bounds without collapsing to invalid rect */
    Rectangle tiny_open = gui_controls_panel_bounds(80, false);
    TEST_ASSERT_FLOAT_WITHIN(1e-5f, 140.0f, tiny_open.height);
    gui_controls_draw(&state, &sim, NULL, 0, 760);
    gui_controls_draw(&state, &sim, NULL, 1280, -10);

    /* Validate every slider/enum GUI field rejects invalid edits cleanly */
    state.draft_params = good;
    state.draft_params.wavelength_nm = 50.0f;
    TEST_ASSERT_FALSE(gui_controls_apply_draft(&state, &sim));
    TEST_ASSERT_EQUAL_INT(VAL_ERR_WAVELENGTH_RANGE, state.last_status.code);

    state.draft_params = good;
    state.draft_params.slit_width_um = -INFINITY;
    TEST_ASSERT_FALSE(gui_controls_apply_draft(&state, &sim));
    TEST_ASSERT_EQUAL_INT(VAL_ERR_NON_FINITE, state.last_status.code);

    state.draft_params = good;
    state.draft_params.slit_separation_um = 5000.0f;
    TEST_ASSERT_FALSE(gui_controls_apply_draft(&state, &sim));
    TEST_ASSERT_EQUAL_INT(VAL_ERR_SLIT_SEPARATION_RANGE, state.last_status.code);

    state.draft_params = good;
    state.draft_params.screen_distance_m = 0.05f;
    TEST_ASSERT_FALSE(gui_controls_apply_draft(&state, &sim));
    TEST_ASSERT_EQUAL_INT(VAL_ERR_SCREEN_DISTANCE_RANGE, state.last_status.code);

    state.draft_params = good;
    state.draft_params.emission_rate = 10000.0f;
    TEST_ASSERT_FALSE(gui_controls_apply_draft(&state, &sim));
    TEST_ASSERT_EQUAL_INT(VAL_ERR_EMISSION_RATE_RANGE, state.last_status.code);

    state.draft_params = good;
    state.draft_params.slit_mode = (WaveSlitMode)77;
    TEST_ASSERT_FALSE(gui_controls_apply_draft(&state, &sim));
    TEST_ASSERT_EQUAL_INT(VAL_ERR_SLIT_MODE_INVALID, state.last_status.code);

    state.draft_params = good;
    state.draft_params.display_mode = (SimDisplayMode)-2;
    TEST_ASSERT_FALSE(gui_controls_apply_draft(&state, &sim));
    TEST_ASSERT_EQUAL_INT(VAL_ERR_DISPLAY_MODE_INVALID, state.last_status.code);

    /* Active simulation remains completely uncorrupted */
    TEST_ASSERT_FLOAT_WITHIN(1e-5f, good.wavelength_nm, sim.params.wavelength_nm);
    TEST_ASSERT_EQUAL_INT(good.slit_mode, sim.params.slit_mode);
    TEST_ASSERT_TRUE(gui_controls_sanitize_draft(&state, &sim));
    TEST_ASSERT_TRUE(state.last_status.valid);

    quantum_sim_destroy(&sim);
}

int main(void) {
    UNITY_BEGIN();
    RUN_TEST(test_create_sync_and_panel_bounds);
    RUN_TEST(test_apply_draft_valid_and_invalid);
    RUN_TEST(test_presets_and_labels);
    RUN_TEST(test_transport_actions_and_telemetry);
    RUN_TEST(test_every_gui_input_validation_path);
    return UNITY_END();
}
