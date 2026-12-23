/**
 * @file screenshot.c
 * @brief Implementation of automated UI state presets and PNG capture helpers (Layer 3 UI).
 */

#include "ui/screenshot.h"
#include "raylib.h"
#include "ui/renderer_3d.h"
#include <stdio.h>
#include <string.h>

const char *ui_screenshot_state_name(UiCaptureStateId state_id) {
    static const char *const k_names[UI_CAPTURE_STATE_COUNT] = {
        "01_3d_wave",
        "02_particle_accumulation",
        "03_which_way_collapse",
        "04_heatmap_2d",
        "05_validation_banner"
    };
    if ((int)state_id < 0 || state_id >= UI_CAPTURE_STATE_COUNT) {
        return "unknown";
    }
    return k_names[state_id];
}

bool ui_screenshot_format_path(const char *dir_path,
                               UiCaptureStateId state_id,
                               char *out_path,
                               size_t out_size) {
    if (dir_path == NULL || out_path == NULL || out_size == 0U || dir_path[0] == '\0') {
        return false;
    }
    if ((int)state_id < 0 || state_id >= UI_CAPTURE_STATE_COUNT) {
        return false;
    }

    size_t dir_len = strlen(dir_path);
    while (dir_len > 1U && dir_path[dir_len - 1U] == '/') {
        --dir_len;
    }

    const char *slug = ui_screenshot_state_name(state_id);
    const char *sep = (dir_len == 1U && dir_path[0] == '/') ? "" : "/";
    int written = snprintf(out_path, out_size, "%.*s%s%s.png", (int)dir_len, dir_path, sep, slug);
    if (written < 0 || (size_t)written >= out_size) {
        out_path[0] = '\0';
        return false;
    }
    return true;
}

static bool advance_sim_ticks(QuantumSim *sim, int ticks, float dt) {
    for (int i = 0; i < ticks; ++i) {
        if (!quantum_sim_step(sim, dt)) {
            return false;
        }
    }
    return true;
}

bool ui_screenshot_prepare_state(UiCaptureStateId state_id,
                                 QuantumSim *sim,
                                 LabCameraController *cam,
                                 GuiControlsState *gui) {
    if (!quantum_sim_is_valid(sim) || cam == NULL || gui == NULL) {
        return false;
    }
    if ((int)state_id < 0 || state_id >= UI_CAPTURE_STATE_COUNT) {
        return false;
    }

    camera_controller_reset(cam);
    quantum_sim_set_paused(sim, false);
    gui->panel_collapsed = false;

    switch (state_id) {
        case UI_CAPTURE_3D_WAVE:
            gui_controls_apply_preset(gui, sim, 0);
            return advance_sim_ticks(sim, 110, 0.02f);

        case UI_CAPTURE_PARTICLE_HITS: {
            gui_controls_apply_preset(gui, sim, 0);
            gui->draft_params.emission_rate = 1200.0f;
            gui->draft_params.display_mode = SIM_MODE_PARTICLE;
            gui->active_preset = -1;
            gui_controls_apply_draft(gui, sim);
            return advance_sim_ticks(sim, 240, 0.02f);
        }

        case UI_CAPTURE_WHICH_WAY:
            gui_controls_apply_preset(gui, sim, 2);
            gui->draft_params.emission_rate = 1200.0f;
            gui_controls_apply_draft(gui, sim);
            return advance_sim_ticks(sim, 240, 0.02f);

        case UI_CAPTURE_HEATMAP_2D:
            gui_controls_apply_preset(gui, sim, 3);
            camera_controller_set_top_down(cam, true);
            return advance_sim_ticks(sim, 110, 0.02f);

        case UI_CAPTURE_VALIDATION_BANNER:
            gui_controls_apply_preset(gui, sim, 0);
            advance_sim_ticks(sim, 95, 0.02f);
            gui->draft_params.slit_width_um = 120.0f;
            gui->draft_params.slit_separation_um = 80.0f;
            gui->active_preset = -1;
            gui_controls_apply_draft(gui, sim);
            return true;

        case UI_CAPTURE_STATE_COUNT:
        default:
            return false;
    }
}

bool ui_screenshot_parse_capture_arg(int argc,
                                     const char *const *argv,
                                     const char **out_dir) {
    if (out_dir == NULL) {
        return false;
    }
    *out_dir = NULL;
    if (argc <= 1 || argv == NULL) {
        return false;
    }

    for (int i = 1; i + 1 < argc; ++i) {
        if (argv[i] != NULL &&
            argv[i + 1] != NULL &&
            strcmp(argv[i], "--capture-states") == 0 &&
            argv[i + 1][0] != '\0') {
            *out_dir = argv[i + 1];
            return true;
        }
    }
    return false;
}

bool ui_screenshot_export_headless_png(const QuantumSim *sim,
                                       const GuiControlsState *gui,
                                       const char *out_path,
                                       int width,
                                       int height) {
    if (!quantum_sim_is_valid(sim) ||
        out_path == NULL ||
        out_path[0] == '\0' ||
        width < 320 ||
        height < 240) {
        return false;
    }

    float hist[QUANTUM_SIM_PROFILE_BINS];
    float analytical[QUANTUM_SIM_PROFILE_BINS];
    if (!quantum_sim_get_histogram(sim, hist, QUANTUM_SIM_PROFILE_BINS) ||
        !quantum_sim_get_analytical_profile(sim, analytical, QUANTUM_SIM_PROFILE_BINS)) {
        return false;
    }

    Image canvas = GenImageColor(width, height, (Color){14, 18, 26, 255});
    if (canvas.data == NULL) {
        return false;
    }

    int pad = 24;
    int plot_x = pad;
    int plot_y = pad + 24;
    int plot_w = width - 2 * pad;
    int plot_h = height - 2 * pad - 36;
    ImageDrawRectangle(&canvas, plot_x, plot_y, plot_w, plot_h, (Color){10, 14, 22, 255});
    ImageDrawRectangleLines(&canvas,
                            (Rectangle){(float)plot_x, (float)plot_y, (float)plot_w, (float)plot_h},
                            1,
                            (Color){64, 108, 158, 255});

    Color bar_col = renderer_3d_wavelength_color(sim->params.wavelength_nm);
    float bin_w = (float)plot_w / (float)QUANTUM_SIM_PROFILE_BINS;
    for (size_t i = 0; i < QUANTUM_SIM_PROFILE_BINS; ++i) {
        int bh = (int)(hist[i] * (float)(plot_h - 8));
        if (bh > 0) {
            int bx = plot_x + (int)((float)i * bin_w);
            int bw = (int)(bin_w + 1.0f);
            ImageDrawRectangle(&canvas, bx, plot_y + plot_h - bh - 2, bw, bh, bar_col);
        }
    }

    Color curve_col = (Color){255, 210, 90, 255};
    for (size_t i = 0; i + 1 < QUANTUM_SIM_PROFILE_BINS; ++i) {
        int x0 = plot_x + (int)(((float)i + 0.5f) * bin_w);
        int y0 = plot_y + plot_h - 4 - (int)(analytical[i] * (float)(plot_h - 10));
        int x1 = plot_x + (int)(((float)(i + 1U) + 0.5f) * bin_w);
        int y1 = plot_y + plot_h - 4 - (int)(analytical[i + 1U] * (float)(plot_h - 10));
        ImageDrawLine(&canvas, x0, y0, x1, y1, curve_col);
    }

    bool valid = (gui != NULL) ? gui->last_status.valid : sim->last_validation.valid;
    Color status_col = valid ? (Color){62, 190, 128, 255} : (Color){240, 88, 96, 255};
    ImageDrawRectangle(&canvas, pad, 12, width - 2 * pad, 8, status_col);

    bool ok = ExportImage(canvas, out_path);
    UnloadImage(canvas);
    return ok;
}

int ui_screenshot_run_batch(const char *out_dir, int width, int height) {
    if (out_dir == NULL || out_dir[0] == '\0' || width < 320 || height < 240) {
        return -1;
    }

    SetConfigFlags(FLAG_WINDOW_HIDDEN);
    InitWindow(width, height, "Double-Slit Batch Capture");
    if (!IsWindowReady()) {
        return -1;
    }

    QuantumSim sim = quantum_sim_create(20261225ULL);
    LabCameraController cam = camera_controller_create();
    GuiControlsState gui = gui_controls_create(&sim);
    RenderTexture2D rt = LoadRenderTexture(width, height);

    /* Warm up Cocoa/OpenGL swap chain so hidden window textures render cleanly on frame 0 */
    BeginDrawing();
    ClearBackground((Color){14, 18, 26, 255});
    EndDrawing();

    int saved = 0;
    if (quantum_sim_is_valid(&sim) && rt.id > 0U) {
        for (int i = 0; i < (int)UI_CAPTURE_STATE_COUNT; ++i) {
            char path[512];
            UiCaptureStateId id = (UiCaptureStateId)i;
            if (!ui_screenshot_format_path(out_dir, id, path, sizeof(path))) {
                continue;
            }
            if (!ui_screenshot_prepare_state(id, &sim, &cam, &gui)) {
                continue;
            }

            BeginTextureMode(rt);
            ClearBackground((Color){14, 18, 26, 255});
            renderer_3d_draw_scene(&sim, &cam);
            renderer_3d_draw_overlay(&sim, &cam, width, height);
            gui_controls_draw(&gui, &sim, &cam, width, height);
            EndTextureMode();

            Image img = LoadImageFromTexture(rt.texture);
            ImageFlipVertical(&img);
            if (img.data != NULL && ExportImage(img, path)) {
                ++saved;
            }
            UnloadImage(img);
        }
    }

    if (rt.id > 0U) {
        UnloadRenderTexture(rt);
    }
    quantum_sim_destroy(&sim);
    CloseWindow();
    return saved;
}
