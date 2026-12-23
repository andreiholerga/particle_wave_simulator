/**
 * @file gui_controls.c
 * @brief Implementation of Layer 3 interactive raygui control panel.
 */

#include "ui/gui_controls.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

#if defined(__GNUC__) || defined(__clang__)
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wunused-parameter"
#pragma GCC diagnostic ignored "-Wunused-but-set-variable"
#pragma GCC diagnostic ignored "-Wsign-compare"
#pragma GCC diagnostic ignored "-Wmissing-field-initializers"
#endif

#define RAYGUI_IMPLEMENTATION
#include "raygui.h"

#if defined(__GNUC__) || defined(__clang__)
#pragma GCC diagnostic pop
#endif

static void apply_dark_lab_theme(GuiControlsState *state) {
    if (state->theme_initialized) {
        return;
    }
    GuiSetStyle(DEFAULT, BACKGROUND_COLOR, 0x121822ff);
    GuiSetStyle(DEFAULT, BASE_COLOR_NORMAL, 0x1d2738ff);
    GuiSetStyle(DEFAULT, BASE_COLOR_FOCUSED, 0x2a3b56ff);
    GuiSetStyle(DEFAULT, BASE_COLOR_PRESSED, 0x34527aff);
    GuiSetStyle(DEFAULT, BORDER_COLOR_NORMAL, 0x456084ff);
    GuiSetStyle(DEFAULT, BORDER_COLOR_FOCUSED, 0x62a8e5ff);
    GuiSetStyle(DEFAULT, BORDER_COLOR_PRESSED, 0x7fd2ffff);
    GuiSetStyle(DEFAULT, TEXT_COLOR_NORMAL, 0xd9e8faff);
    GuiSetStyle(DEFAULT, TEXT_COLOR_FOCUSED, 0xffffffff);
    GuiSetStyle(DEFAULT, TEXT_COLOR_PRESSED, 0xffffffff);
    GuiSetStyle(SLIDER, BASE_COLOR_PRESSED, 0x4fb8f0ff);
    GuiSetStyle(DEFAULT, TEXT_SIZE, 12);
    state->theme_initialized = true;
}

GuiControlsState gui_controls_create(const QuantumSim *sim) {
    GuiControlsState state;
    memset(&state, 0, sizeof(state));
    state.active_preset = -1;
    if (quantum_sim_is_valid(sim)) {
        state.draft_params = sim->params;
        state.last_status = sim->last_validation;
    } else {
        state.draft_params = validation_default_params();
        state.last_status = validation_check_params(&state.draft_params);
    }
    return state;
}

void gui_controls_sync_from_sim(GuiControlsState *state, const QuantumSim *sim) {
    if (state == NULL || !quantum_sim_is_valid(sim)) {
        return;
    }
    state->draft_params = sim->params;
    state->last_status = sim->last_validation;
}

bool gui_controls_apply_draft(GuiControlsState *state, QuantumSim *sim) {
    if (state == NULL || !quantum_sim_is_valid(sim)) {
        return false;
    }
    state->last_status = quantum_sim_set_params(sim, &state->draft_params);
    return state->last_status.valid;
}

const char *gui_controls_preset_name(int preset_index) {
    static const char *const k_names[GUI_PRESET_COUNT] = {
        "Young 2-Slit",
        "1-Slit Diff",
        "Which-Way",
        "Short UV"
    };
    if (preset_index < 0 || preset_index >= GUI_PRESET_COUNT) {
        return "Custom";
    }
    return k_names[preset_index];
}

bool gui_controls_apply_preset(GuiControlsState *state, QuantumSim *sim, int preset_index) {
    if (state == NULL || !quantum_sim_is_valid(sim) ||
        preset_index < 0 || preset_index >= GUI_PRESET_COUNT) {
        return false;
    }

    SimParams p = validation_default_params();
    if (preset_index == 0) {
        p.wavelength_nm = 550.0f;
        p.slit_width_um = 20.0f;
        p.slit_separation_um = 100.0f;
        p.screen_distance_m = 1.5f;
        p.emission_rate = 160.0f;
        p.slit_mode = WAVE_MODE_DOUBLE_SLIT;
        p.display_mode = SIM_MODE_WAVE;
    } else if (preset_index == 1) {
        p.wavelength_nm = 520.0f;
        p.slit_width_um = 35.0f;
        p.slit_separation_um = 100.0f;
        p.screen_distance_m = 1.8f;
        p.emission_rate = 140.0f;
        p.slit_mode = WAVE_MODE_SINGLE_SLIT;
        p.display_mode = SIM_MODE_WAVE;
    } else if (preset_index == 2) {
        p.wavelength_nm = 550.0f;
        p.slit_width_um = 20.0f;
        p.slit_separation_um = 100.0f;
        p.screen_distance_m = 1.5f;
        p.emission_rate = 180.0f;
        p.slit_mode = WAVE_MODE_WHICH_WAY;
        p.display_mode = SIM_MODE_PARTICLE;
    } else {
        p.wavelength_nm = 380.0f;
        p.slit_width_um = 15.0f;
        p.slit_separation_um = 180.0f;
        p.screen_distance_m = 2.2f;
        p.emission_rate = 240.0f;
        p.slit_mode = WAVE_MODE_DOUBLE_SLIT;
        p.display_mode = SIM_MODE_WAVE;
    }

    state->draft_params = p;
    state->active_preset = preset_index;
    return gui_controls_apply_draft(state, sim);
}

bool gui_controls_sanitize_draft(GuiControlsState *state, QuantumSim *sim) {
    if (state == NULL || !quantum_sim_is_valid(sim)) {
        return false;
    }
    state->draft_params = validation_clamp_params(&state->draft_params);
    state->active_preset = -1;
    return gui_controls_apply_draft(state, sim);
}

Rectangle gui_controls_panel_bounds(int screen_h, bool collapsed) {
    int max_h = (screen_h > 140) ? (screen_h - 100) : 140;
    if (collapsed) {
        return (Rectangle){16.0f, 82.0f, (float)GUI_PANEL_WIDTH, 30.0f};
    }
    float panel_h = (max_h < 596) ? (float)max_h : 596.0f;
    return (Rectangle){16.0f, 82.0f, (float)GUI_PANEL_WIDTH, panel_h};
}

GuiTelemetry gui_controls_collect_telemetry(const GuiControlsState *state,
                                            const QuantumSim *sim) {
    GuiTelemetry tel;
    tel.total_hits = 0U;
    tel.active_particles = 0U;
    tel.wave_screen_exposure = 0.0f;
    tel.display_mode = SIM_MODE_WAVE;
    tel.fringe_spacing_mm = 0.0f;
    tel.fringe_contrast = 0.0f;
    tel.elapsed_time = 0.0f;
    tel.paused = false;
    tel.validation_valid = (state != NULL) ? state->last_status.valid : false;
    tel.validation_code = (state != NULL) ? state->last_status.code : VAL_ERR_NULL_INPUT;

    if (!quantum_sim_is_valid(sim)) {
        return tel;
    }

    tel.total_hits = quantum_sim_total_hits(sim);
    tel.active_particles = quantum_sim_active_particle_count(sim);
    tel.wave_screen_exposure = sim->wave_screen_exposure;
    tel.display_mode = sim->params.display_mode;
    tel.fringe_spacing_mm = quantum_sim_fringe_spacing_m(sim) * 1000.0f;
    tel.fringe_contrast = quantum_sim_fringe_contrast(sim);
    tel.elapsed_time = sim->elapsed_time;
    tel.paused = sim->paused;
    if (state == NULL) {
        tel.validation_valid = sim->last_validation.valid;
        tel.validation_code = sim->last_validation.code;
    }
    return tel;
}

bool gui_controls_execute_action(GuiControlsState *state,
                                 QuantumSim *sim,
                                 GuiControlAction action,
                                 float step_dt) {
    switch (action) {
        case GUI_ACTION_TOGGLE_PAUSE:
            if (!quantum_sim_is_valid(sim)) {
                return false;
            }
            quantum_sim_set_paused(sim, !sim->paused);
            return true;
        case GUI_ACTION_STEP_ONCE:
            if (!quantum_sim_is_valid(sim) ||
                !validation_is_finite(step_dt) ||
                step_dt <= 0.0f) {
                return false;
            }
            quantum_sim_set_paused(sim, true);
            return quantum_sim_step_once(sim, step_dt);
        case GUI_ACTION_RESET:
            if (!quantum_sim_is_valid(sim)) {
                return false;
            }
            quantum_sim_reset(sim);
            return true;
        case GUI_ACTION_TOGGLE_PANEL:
            if (state == NULL) {
                return false;
            }
            state->panel_collapsed = !state->panel_collapsed;
            return true;
        case GUI_ACTION_PRESET_1:
        case GUI_ACTION_PRESET_2:
        case GUI_ACTION_PRESET_3:
        case GUI_ACTION_PRESET_4:
            return gui_controls_apply_preset(
                state, sim, (int)(action - GUI_ACTION_PRESET_1));
        case GUI_ACTION_NONE:
        default:
            return false;
    }
}

void gui_controls_handle_shortcuts(GuiControlsState *state,
                                   QuantumSim *sim,
                                   float step_dt) {
    if (state == NULL && !quantum_sim_is_valid(sim)) {
        return;
    }
    if (IsKeyPressed(KEY_SPACE)) {
        gui_controls_execute_action(state, sim, GUI_ACTION_TOGGLE_PAUSE, step_dt);
    }
    if (IsKeyPressed(KEY_S)) {
        gui_controls_execute_action(state, sim, GUI_ACTION_STEP_ONCE, step_dt);
    }
    if (IsKeyPressed(KEY_R)) {
        gui_controls_execute_action(state, sim, GUI_ACTION_RESET, step_dt);
    }
    if (IsKeyPressed(KEY_H)) {
        gui_controls_execute_action(state, sim, GUI_ACTION_TOGGLE_PANEL, step_dt);
    }
    if (IsKeyPressed(KEY_ONE)) {
        gui_controls_execute_action(state, sim, GUI_ACTION_PRESET_1, step_dt);
    }
    if (IsKeyPressed(KEY_TWO)) {
        gui_controls_execute_action(state, sim, GUI_ACTION_PRESET_2, step_dt);
    }
    if (IsKeyPressed(KEY_THREE)) {
        gui_controls_execute_action(state, sim, GUI_ACTION_PRESET_3, step_dt);
    }
    if (IsKeyPressed(KEY_FOUR)) {
        gui_controls_execute_action(state, sim, GUI_ACTION_PRESET_4, step_dt);
    }
}

static bool draw_labeled_slider(float x,
                                float y,
                                float w,
                                const char *title,
                                const char *fmt,
                                float *value,
                                float min_v,
                                float max_v) {
    char val_text[48];
    snprintf(val_text, sizeof(val_text), fmt, *value);
    GuiLabel((Rectangle){x, y, w - 70.0f, 15.0f}, title);
    GuiLabel((Rectangle){x + w - 72.0f, y, 72.0f, 15.0f}, val_text);

    float prev = *value;
    GuiSliderBar((Rectangle){x, y + 16.0f, w, 15.0f}, NULL, NULL, value, min_v, max_v);
    return fabsf(*value - prev) > 1e-4f;
}

static int draw_mode_row(float x,
                         float y,
                         float w,
                         const char *title,
                         const char *const *labels,
                         int count,
                         int active_idx) {
    GuiLabel((Rectangle){x, y, w, 15.0f}, title);
    float gap = 4.0f;
    float btn_w = (w - gap * (float)(count - 1)) / (float)count;
    int clicked = -1;

    for (int i = 0; i < count; ++i) {
        Rectangle r = {x + (float)i * (btn_w + gap), y + 16.0f, btn_w, 20.0f};
        bool is_active = (i == active_idx);
        if (is_active) {
            GuiSetStyle(BUTTON, BASE_COLOR_NORMAL, 0x2f6ba8ff);
            GuiSetStyle(BUTTON, BORDER_COLOR_NORMAL, 0x7fd2ffff);
        }
        if (GuiButton(r, labels[i])) {
            clicked = i;
        }
        if (is_active) {
            GuiSetStyle(BUTTON, BASE_COLOR_NORMAL, 0x1d2738ff);
            GuiSetStyle(BUTTON, BORDER_COLOR_NORMAL, 0x456084ff);
        }
    }
    return clicked;
}

static void draw_transport_row(GuiControlsState *state,
                               QuantumSim *sim,
                               float x,
                               float y,
                               float w) {
    float gap = 4.0f;
    float btn_w = (w - 2.0f * gap) / 3.0f;
    const char *pause_label = sim->paused ? "Play [Spc]" : "Pause [Spc]";

    if (sim->paused) {
        GuiSetStyle(BUTTON, BASE_COLOR_NORMAL, 0x2e6e4eff);
        GuiSetStyle(BUTTON, BORDER_COLOR_NORMAL, 0x7ce6a8ff);
    }
    if (GuiButton((Rectangle){x, y, btn_w, 22.0f}, pause_label)) {
        gui_controls_execute_action(state, sim, GUI_ACTION_TOGGLE_PAUSE, 1.0f / 60.0f);
    }
    if (sim->paused) {
        GuiSetStyle(BUTTON, BASE_COLOR_NORMAL, 0x1d2738ff);
        GuiSetStyle(BUTTON, BORDER_COLOR_NORMAL, 0x456084ff);
    }

    if (GuiButton((Rectangle){x + btn_w + gap, y, btn_w, 22.0f}, "Step [S]")) {
        gui_controls_execute_action(state, sim, GUI_ACTION_STEP_ONCE, 1.0f / 60.0f);
    }
    if (GuiButton((Rectangle){x + 2.0f * (btn_w + gap), y, btn_w, 22.0f}, "Reset [R]")) {
        gui_controls_execute_action(state, sim, GUI_ACTION_RESET, 1.0f / 60.0f);
    }
}

static void draw_telemetry_box(const GuiControlsState *state,
                               const QuantumSim *sim,
                               float x,
                               float y,
                               float w) {
    GuiTelemetry tel = gui_controls_collect_telemetry(state, sim);

    DrawRectangle((int)x, (int)y, (int)w, 76, (Color){12, 18, 28, 235});
    DrawRectangleLines((int)x, (int)y, (int)w, 76, (Color){52, 92, 134, 220});

    char line1[64];
    char line2[64];
    char line3[64];
    snprintf(line1,
             sizeof(line1),
             "State: %s  |  t=%.1fs",
             tel.paused ? "PAUSED" : "RUNNING",
             tel.elapsed_time);
    if (tel.display_mode == SIM_MODE_WAVE) {
        int exp_pct = (int)(tel.wave_screen_exposure * 100.0f + 0.5f);
        snprintf(line2,
                 sizeof(line2),
                 "Mode: WAVE  |  Screen: %d%%",
                 exp_pct);
        snprintf(line3,
                 sizeof(line3),
                 "dy=lL/d: %.2f mm  |  Wave Only",
                 tel.fringe_spacing_mm);
    } else {
        snprintf(line2,
                 sizeof(line2),
                 "Particles: %zu hits (%zu active)",
                 tel.total_hits,
                 tel.active_particles);
        snprintf(line3,
                 sizeof(line3),
                 "dy=lL/d: %.2f mm  |  V: %.2f",
                 tel.fringe_spacing_mm,
                 tel.fringe_contrast);
    }

    Color state_col = tel.paused
        ? (Color){255, 212, 118, 255}
        : (Color){150, 238, 195, 255};
    DrawText(line1, (int)x + 8, (int)y + 6, 11, state_col);
    DrawText(line2, (int)x + 8, (int)y + 23, 11, (Color){210, 230, 248, 255});
    DrawText(line3, (int)x + 8, (int)y + 40, 11, (Color){168, 218, 255, 255});
    DrawText("Keys: [Spc] [S] [R] [1-4] [H] [V] [C]",
             (int)x + 8,
             (int)y + 57,
             10,
             (Color){132, 160, 190, 255});
}

static void draw_validation_banner(GuiControlsState *state,
                                   QuantumSim *sim,
                                   float x,
                                   float y,
                                   float w) {
    if (state->last_status.valid) {
        DrawRectangle((int)x, (int)y, (int)w, 30, (Color){18, 48, 36, 220});
        DrawRectangleLines((int)x, (int)y, (int)w, 30, (Color){62, 190, 128, 220});
        DrawText("STATUS: Valid configuration", (int)x + 8, (int)y + 8, 12, (Color){155, 245, 195, 255});
        return;
    }

    DrawRectangle((int)x, (int)y, (int)w, 54, (Color){78, 20, 28, 235});
    DrawRectangleLines((int)x, (int)y, (int)w, 54, (Color){240, 88, 96, 255});
    DrawText("INVALID PARAMETER:", (int)x + 8, (int)y + 6, 11, (Color){255, 170, 175, 255});

    const char *msg = state->last_status.message;
    size_t msg_len = strlen(msg);
    if (msg_len <= 40U) {
        DrawText(msg, (int)x + 8, (int)y + 24, 10, (Color){255, 230, 230, 255});
    } else {
        size_t split = 40U;
        while (split > 16U && msg[split] != ' ') {
            --split;
        }
        char line1[64];
        size_t copy_len = (split < sizeof(line1) - 1U) ? split : (sizeof(line1) - 1U);
        memcpy(line1, msg, copy_len);
        line1[copy_len] = '\0';
        const char *line2 = (msg[split] == ' ') ? (msg + split + 1U) : (msg + split);
        DrawText(line1, (int)x + 8, (int)y + 22, 10, (Color){255, 230, 230, 255});
        DrawText(line2, (int)x + 8, (int)y + 36, 10, (Color){255, 230, 230, 255});
    }

    if (GuiButton((Rectangle){x + w - 54.0f, y + 4.0f, 48.0f, 18.0f}, "Clamp")) {
        gui_controls_sanitize_draft(state, sim);
    }
}

void gui_controls_draw(GuiControlsState *state,
                       QuantumSim *sim,
                       LabCameraController *cam,
                       int screen_w,
                       int screen_h) {
    if (state == NULL || !quantum_sim_is_valid(sim) || screen_w <= 0 || screen_h <= 0) {
        return;
    }

    apply_dark_lab_theme(state);

    Rectangle panel = gui_controls_panel_bounds(screen_h, state->panel_collapsed);
    DrawRectangleRec(panel, (Color){16, 22, 32, 225});
    DrawRectangleLinesEx(panel, 1.0f, (Color){66, 114, 164, 230});

    float inner_x = panel.x + 12.0f;
    float inner_w = panel.width - 24.0f;
    float cursor_y = panel.y + 6.0f;

    GuiLabel((Rectangle){inner_x, cursor_y, inner_w - 64.0f, 20.0f}, "EXPERIMENT CONTROLS");
    if (GuiButton((Rectangle){panel.x + panel.width - 68.0f, cursor_y, 56.0f, 20.0f},
                  state->panel_collapsed ? "Open" : "Hide")) {
        state->panel_collapsed = !state->panel_collapsed;
        return;
    }
    if (state->panel_collapsed) {
        return;
    }

    cursor_y += 28.0f;
    draw_transport_row(state, sim, inner_x, cursor_y, inner_w);

    cursor_y += 28.0f;
    bool changed = false;

    changed |= draw_labeled_slider(inner_x,
                                   cursor_y,
                                   inner_w,
                                   "Wavelength",
                                   "%.0f nm",
                                   &state->draft_params.wavelength_nm,
                                   SIM_MIN_WAVELENGTH_NM,
                                   SIM_MAX_WAVELENGTH_NM);
    cursor_y += 37.0f;

    changed |= draw_labeled_slider(inner_x,
                                   cursor_y,
                                   inner_w,
                                   "Slit Width (a)",
                                   "%.1f um",
                                   &state->draft_params.slit_width_um,
                                   SIM_MIN_SLIT_WIDTH_UM,
                                   SIM_MAX_SLIT_WIDTH_UM);
    cursor_y += 37.0f;

    changed |= draw_labeled_slider(inner_x,
                                   cursor_y,
                                   inner_w,
                                   "Slit Separation (d)",
                                   "%.0f um",
                                   &state->draft_params.slit_separation_um,
                                   SIM_MIN_SLIT_SEPARATION_UM,
                                   SIM_MAX_SLIT_SEPARATION_UM);
    cursor_y += 37.0f;

    changed |= draw_labeled_slider(inner_x,
                                   cursor_y,
                                   inner_w,
                                   "Screen Distance (L)",
                                   "%.2f m",
                                   &state->draft_params.screen_distance_m,
                                   SIM_MIN_SCREEN_DISTANCE_M,
                                   SIM_MAX_SCREEN_DISTANCE_M);
    cursor_y += 37.0f;

    changed |= draw_labeled_slider(inner_x,
                                   cursor_y,
                                   inner_w,
                                   "Emission Rate",
                                   "%.0f /s",
                                   &state->draft_params.emission_rate,
                                   SIM_MIN_EMISSION_RATE,
                                   SIM_MAX_EMISSION_RATE);

    if (changed) {
        state->active_preset = -1;
        gui_controls_apply_draft(state, sim);
    }

    cursor_y += 39.0f;
    static const char *const k_slit_labels[3] = {"1-Slit", "2-Slit", "Observer"};
    int slit_pick = draw_mode_row(
        inner_x, cursor_y, inner_w, "Slit Mode", k_slit_labels, 3, (int)state->draft_params.slit_mode);
    if (slit_pick >= 0 && slit_pick != (int)state->draft_params.slit_mode) {
        state->draft_params.slit_mode = (WaveSlitMode)slit_pick;
        state->active_preset = -1;
        gui_controls_apply_draft(state, sim);
    }

    cursor_y += 41.0f;
    static const char *const k_disp_labels[2] = {"Wave", "Particle"};
    int disp_pick = draw_mode_row(
        inner_x, cursor_y, inner_w, "Physics Mode", k_disp_labels, 2, (int)state->draft_params.display_mode);
    if (disp_pick >= 0 && disp_pick != (int)state->draft_params.display_mode) {
        state->draft_params.display_mode = (SimDisplayMode)disp_pick;
        state->active_preset = -1;
        gui_controls_apply_draft(state, sim);
    }

    cursor_y += 41.0f;
    if (cam != NULL) {
        static const char *const k_cam_labels[2] = {"3D Wave Mesh", "2D Heatmap"};
        int cam_pick = draw_mode_row(
            inner_x, cursor_y, inner_w, "Projection", k_cam_labels, 2, cam->top_down_mode ? 1 : 0);
        if (cam_pick >= 0) {
            camera_controller_set_top_down(cam, cam_pick == 1);
        }
    }

    cursor_y += 41.0f;
    GuiLabel((Rectangle){inner_x, cursor_y, inner_w, 15.0f}, "Presets [1-4]");
    float half_w = 0.5f * (inner_w - 4.0f);
    for (int i = 0; i < GUI_PRESET_COUNT; ++i) {
        float bx = inner_x + (float)(i % 2) * (half_w + 4.0f);
        float by = cursor_y + 16.0f + (float)(i / 2) * 23.0f;
        bool active_p = (state->active_preset == i);
        if (active_p) {
            GuiSetStyle(BUTTON, BASE_COLOR_NORMAL, 0x2f6ba8ff);
        }
        if (GuiButton((Rectangle){bx, by, half_w, 19.0f}, gui_controls_preset_name(i))) {
            gui_controls_apply_preset(state, sim, i);
        }
        if (active_p) {
            GuiSetStyle(BUTTON, BASE_COLOR_NORMAL, 0x1d2738ff);
        }
    }

    cursor_y += 65.0f;
    draw_telemetry_box(state, sim, inner_x, cursor_y, inner_w);

    cursor_y += 80.0f;
    draw_validation_banner(state, sim, inner_x, cursor_y, inner_w);
}
