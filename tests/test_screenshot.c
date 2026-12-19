/**
 * @file test_screenshot.c
 * @brief Unity unit test suite for Layer 3 automated screenshot capture helpers.
 */

#include "unity.h"
#include "ui/screenshot.h"
#include <stdio.h>
#include <string.h>

void setUp(void) {}
void tearDown(void) {}

static void test_state_names_and_path_formatting(void) {
    TEST_ASSERT_EQUAL_STRING("01_3d_wave", ui_screenshot_state_name(UI_CAPTURE_3D_WAVE));
    TEST_ASSERT_EQUAL_STRING("05_validation_banner",
                             ui_screenshot_state_name(UI_CAPTURE_VALIDATION_BANNER));
    TEST_ASSERT_EQUAL_STRING("unknown", ui_screenshot_state_name((UiCaptureStateId)-1));
    TEST_ASSERT_EQUAL_STRING("unknown", ui_screenshot_state_name(UI_CAPTURE_STATE_COUNT));

    char buf[256];
    TEST_ASSERT_TRUE(ui_screenshot_format_path("docs/screenshots", UI_CAPTURE_3D_WAVE, buf, sizeof(buf)));
    TEST_ASSERT_EQUAL_STRING("docs/screenshots/01_3d_wave.png", buf);

    TEST_ASSERT_TRUE(ui_screenshot_format_path("docs/screenshots///",
                                               UI_CAPTURE_HEATMAP_2D,
                                               buf,
                                               sizeof(buf)));
    TEST_ASSERT_EQUAL_STRING("docs/screenshots/04_heatmap_2d.png", buf);

    TEST_ASSERT_TRUE(ui_screenshot_format_path("/", UI_CAPTURE_WHICH_WAY, buf, sizeof(buf)));
    TEST_ASSERT_EQUAL_STRING("/03_which_way_collapse.png", buf);

    /* Reject bad buffers / paths / ids */
    TEST_ASSERT_FALSE(ui_screenshot_format_path(NULL, UI_CAPTURE_3D_WAVE, buf, sizeof(buf)));
    TEST_ASSERT_FALSE(ui_screenshot_format_path("", UI_CAPTURE_3D_WAVE, buf, sizeof(buf)));
    TEST_ASSERT_FALSE(ui_screenshot_format_path("out", UI_CAPTURE_3D_WAVE, NULL, sizeof(buf)));
    TEST_ASSERT_FALSE(ui_screenshot_format_path("out", UI_CAPTURE_3D_WAVE, buf, 0U));
    TEST_ASSERT_FALSE(ui_screenshot_format_path("out", UI_CAPTURE_3D_WAVE, buf, 8U));
    TEST_ASSERT_FALSE(ui_screenshot_format_path("out", UI_CAPTURE_STATE_COUNT, buf, sizeof(buf)));
}

static void test_cli_arg_parsing_and_batch_validation(void) {
    const char *dir = NULL;
    const char *argv_ok[] = {"sim", "--capture-states", "/tmp/shots"};
    TEST_ASSERT_TRUE(ui_screenshot_parse_capture_arg(3, argv_ok, &dir));
    TEST_ASSERT_NOT_NULL(dir);
    TEST_ASSERT_EQUAL_STRING("/tmp/shots", dir);

    const char *argv_missing_val[] = {"sim", "--capture-states"};
    TEST_ASSERT_FALSE(ui_screenshot_parse_capture_arg(2, argv_missing_val, &dir));
    TEST_ASSERT_NULL(dir);

    const char *argv_empty_val[] = {"sim", "--capture-states", ""};
    TEST_ASSERT_FALSE(ui_screenshot_parse_capture_arg(3, argv_empty_val, &dir));

    TEST_ASSERT_FALSE(ui_screenshot_parse_capture_arg(0, NULL, &dir));
    TEST_ASSERT_FALSE(ui_screenshot_parse_capture_arg(3, argv_ok, NULL));

    /* Batch runner rejects invalid inputs before opening any window */
    TEST_ASSERT_EQUAL_INT(-1, ui_screenshot_run_batch(NULL, 1280, 760));
    TEST_ASSERT_EQUAL_INT(-1, ui_screenshot_run_batch("", 1280, 760));
    TEST_ASSERT_EQUAL_INT(-1, ui_screenshot_run_batch("/tmp", 200, 760));
    TEST_ASSERT_EQUAL_INT(-1, ui_screenshot_run_batch("/tmp", 1280, 120));
}

static void test_prepare_all_canonical_ui_states(void) {
    QuantumSim sim = quantum_sim_create(404ULL);
    LabCameraController cam = camera_controller_create();
    GuiControlsState gui = gui_controls_create(&sim);

    /* Null & bad enum rejections */
    TEST_ASSERT_FALSE(ui_screenshot_prepare_state(UI_CAPTURE_3D_WAVE, NULL, &cam, &gui));
    TEST_ASSERT_FALSE(ui_screenshot_prepare_state(UI_CAPTURE_3D_WAVE, &sim, NULL, &gui));
    TEST_ASSERT_FALSE(ui_screenshot_prepare_state(UI_CAPTURE_3D_WAVE, &sim, &cam, NULL));
    TEST_ASSERT_FALSE(ui_screenshot_prepare_state(UI_CAPTURE_STATE_COUNT, &sim, &cam, &gui));

    /* State 0: 3D wave */
    TEST_ASSERT_TRUE(ui_screenshot_prepare_state(UI_CAPTURE_3D_WAVE, &sim, &cam, &gui));
    TEST_ASSERT_FALSE(cam.top_down_mode);
    TEST_ASSERT_EQUAL_INT(WAVE_MODE_DOUBLE_SLIT, sim.params.slit_mode);
    TEST_ASSERT_TRUE(sim.elapsed_time > 1.0f);

    /* State 1: Particle accumulation */
    TEST_ASSERT_TRUE(ui_screenshot_prepare_state(UI_CAPTURE_PARTICLE_HITS, &sim, &cam, &gui));
    TEST_ASSERT_EQUAL_INT(SIM_MODE_PARTICLE, sim.params.display_mode);
    TEST_ASSERT_TRUE(quantum_sim_total_hits(&sim) > 500U);

    /* State 2: Which-way collapse */
    TEST_ASSERT_TRUE(ui_screenshot_prepare_state(UI_CAPTURE_WHICH_WAY, &sim, &cam, &gui));
    TEST_ASSERT_EQUAL_INT(WAVE_MODE_WHICH_WAY, sim.params.slit_mode);
    TEST_ASSERT_TRUE(quantum_sim_total_hits(&sim) > 500U);

    /* State 3: 2D heatmap */
    TEST_ASSERT_TRUE(ui_screenshot_prepare_state(UI_CAPTURE_HEATMAP_2D, &sim, &cam, &gui));
    TEST_ASSERT_TRUE(cam.top_down_mode);

    /* State 4: Validation banner active without crashing sim */
    TEST_ASSERT_TRUE(ui_screenshot_prepare_state(UI_CAPTURE_VALIDATION_BANNER, &sim, &cam, &gui));
    TEST_ASSERT_FALSE(gui.last_status.valid);
    TEST_ASSERT_EQUAL_INT(VAL_ERR_SLITS_OVERLAP, gui.last_status.code);
    TEST_ASSERT_TRUE(quantum_sim_is_valid(&sim));

    quantum_sim_destroy(&sim);
}

static void test_headless_cpu_png_export_no_window(void) {
    QuantumSim sim = quantum_sim_create(707ULL);
    LabCameraController cam = camera_controller_create();
    GuiControlsState gui = gui_controls_create(&sim);

    const char *tmp_png = "/tmp/double_slit_headless_test.png";
    remove(tmp_png);

    TEST_ASSERT_TRUE(ui_screenshot_prepare_state(UI_CAPTURE_PARTICLE_HITS, &sim, &cam, &gui));
    TEST_ASSERT_TRUE(ui_screenshot_export_headless_png(&sim, &gui, tmp_png, 640, 360));

    FILE *fp = fopen(tmp_png, "rb");
    TEST_ASSERT_NOT_NULL(fp);
    unsigned char sig[4] = {0};
    TEST_ASSERT_EQUAL_UINT64(4U, (uint64_t)fread(sig, 1U, 4U, fp));
    fclose(fp);
    /* Standard PNG magic header: 89 50 4E 47 */
    TEST_ASSERT_EQUAL_UINT8(0x89U, sig[0]);
    TEST_ASSERT_EQUAL_UINT8(0x50U, sig[1]);
    TEST_ASSERT_EQUAL_UINT8(0x4EU, sig[2]);
    TEST_ASSERT_EQUAL_UINT8(0x47U, sig[3]);
    remove(tmp_png);

    /* Reject invalid inputs cleanly */
    TEST_ASSERT_FALSE(ui_screenshot_export_headless_png(NULL, &gui, tmp_png, 640, 360));
    TEST_ASSERT_FALSE(ui_screenshot_export_headless_png(&sim, &gui, NULL, 640, 360));
    TEST_ASSERT_FALSE(ui_screenshot_export_headless_png(&sim, &gui, "", 640, 360));
    TEST_ASSERT_FALSE(ui_screenshot_export_headless_png(&sim, &gui, tmp_png, 100, 360));
    TEST_ASSERT_FALSE(ui_screenshot_export_headless_png(&sim, &gui, tmp_png, 640, 100));

    quantum_sim_destroy(&sim);
}

int main(void) {
    UNITY_BEGIN();
    RUN_TEST(test_state_names_and_path_formatting);
    RUN_TEST(test_cli_arg_parsing_and_batch_validation);
    RUN_TEST(test_prepare_all_canonical_ui_states);
    RUN_TEST(test_headless_cpu_png_export_no_window);
    return UNITY_END();
}
