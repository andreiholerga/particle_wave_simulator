/**
 * @file main.c
 * @brief Application entry point wiring Layer 2 QuantumSim to Layer 3 Raylib UI.
 */

#include "raylib.h"
#include "services/quantum_sim.h"
#include "ui/camera_controller.h"
#include "ui/gui_controls.h"
#include "ui/renderer_3d.h"
#include "ui/screenshot.h"

/**
 * @brief Application entry point supporting interactive simulation and CLI "--capture-states".
 * @param argc Command-line argument count.
 * @param argv Command-line argument vector.
 * @return Exit code (0 on clean shutdown or successful batch screenshot capture).
 */
int main(int argc, char **argv) {
    const int screenWidth = 1280;
    const int screenHeight = 760;

    const char *capture_dir = NULL;
    if (ui_screenshot_parse_capture_arg(argc, (const char *const *)argv, &capture_dir)) {
        int saved = ui_screenshot_run_batch(capture_dir, screenWidth, screenHeight);
        return (saved == (int)UI_CAPTURE_STATE_COUNT) ? 0 : 1;
    }

    SetConfigFlags(FLAG_MSAA_4X_HINT | FLAG_WINDOW_RESIZABLE);
    InitWindow(screenWidth, screenHeight, "Double-Slit Wave-Particle Simulator");
    SetTargetFPS(60);

    QuantumSim sim = quantum_sim_create(20261221ULL);
    LabCameraController cam = camera_controller_create();
    GuiControlsState gui = gui_controls_create(&sim);

    while (!WindowShouldClose()) {
        float dt = GetFrameTime();
        if (dt <= 0.0f || dt > 0.05f) {
            dt = 1.0f / 60.0f;
        }

        camera_controller_update_input(&cam, dt);
        gui_controls_handle_shortcuts(&gui, &sim, dt);
        quantum_sim_step(&sim, dt);

        BeginDrawing();
        ClearBackground((Color){14, 18, 26, 255});
        renderer_3d_draw_scene(&sim, &cam);
        renderer_3d_draw_overlay(&sim, &cam, GetScreenWidth(), GetScreenHeight());
        gui_controls_draw(&gui, &sim, &cam, GetScreenWidth(), GetScreenHeight());
        DrawFPS(16, 16);
        EndDrawing();
    }

    quantum_sim_destroy(&sim);
    CloseWindow();
    return 0;
}
