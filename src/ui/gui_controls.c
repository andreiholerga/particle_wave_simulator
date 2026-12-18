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

Rectangle gui_controls_panel_bounds(int screen_h, bool collapsed) {
    int max_h = (screen_h > 140) ? (screen_h - 100) : 140;
    if (collapsed) {
        return (Rectangle){16.0f, 82.0f, (float)GUI_PANEL_WIDTH, 30.0f};
    }
    float panel_h = (max_h < 500) ? (float)max_h : 500.0f;
    return (Rectangle){16.0f, 82.0f, (float)GUI_PANEL_WIDTH, panel_h};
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
    GuiLabel((Rectangle){x, y, w - 70.0f, 16.0f}, title);
    GuiLabel((Rectangle){x + w - 72.0f, y, 72.0f, 16.0f}, val_text);

    float prev = *value;
    GuiSliderBar((Rectangle){x, y + 18.0f, w, 16.0f}, NULL, NULL, value, min_v, max_v);
    return fabsf(*value - prev) > 1e-4f;
}

void gui_controls_draw(GuiControlsState *state,
                       QuantumSim *sim,
                       LabCameraController *cam,
                       int screen_w,
                       int screen_h) {
    (void)cam;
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

    cursor_y += 30.0f;
    bool changed = false;

    changed |= draw_labeled_slider(inner_x,
                                   cursor_y,
                                   inner_w,
                                   "Wavelength",
                                   "%.0f nm",
                                   &state->draft_params.wavelength_nm,
                                   SIM_MIN_WAVELENGTH_NM,
                                   SIM_MAX_WAVELENGTH_NM);
    cursor_y += 42.0f;

    changed |= draw_labeled_slider(inner_x,
                                   cursor_y,
                                   inner_w,
                                   "Slit Width (a)",
                                   "%.1f um",
                                   &state->draft_params.slit_width_um,
                                   SIM_MIN_SLIT_WIDTH_UM,
                                   SIM_MAX_SLIT_WIDTH_UM);
    cursor_y += 42.0f;

    changed |= draw_labeled_slider(inner_x,
                                   cursor_y,
                                   inner_w,
                                   "Slit Separation (d)",
                                   "%.0f um",
                                   &state->draft_params.slit_separation_um,
                                   SIM_MIN_SLIT_SEPARATION_UM,
                                   SIM_MAX_SLIT_SEPARATION_UM);
    cursor_y += 42.0f;

    changed |= draw_labeled_slider(inner_x,
                                   cursor_y,
                                   inner_w,
                                   "Screen Distance (L)",
                                   "%.2f m",
                                   &state->draft_params.screen_distance_m,
                                   SIM_MIN_SCREEN_DISTANCE_M,
                                   SIM_MAX_SCREEN_DISTANCE_M);
    cursor_y += 42.0f;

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
}
