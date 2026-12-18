/**
 * @file gui_controls.h
 * @brief Interactive raygui control panel and parameter state bridge (Layer 3 UI).
 */

#ifndef DOUBLE_SLIT_UI_GUI_CONTROLS_H
#define DOUBLE_SLIT_UI_GUI_CONTROLS_H

#include "raylib.h"
#include "services/quantum_sim.h"
#include "ui/camera_controller.h"
#include <stdbool.h>

/** @brief Fixed width of the expanded left-hand GUI control panel in pixels. */
#define GUI_PANEL_WIDTH 300

/**
 * @brief UI state backing the interactive simulation control panel.
 */
typedef struct {
    SimParams draft_params;       /**< Live GUI slider/toggle draft before validation. */
    ValidationResult last_status; /**< Latest validation result for inline error feedback. */
    bool panel_collapsed;         /**< True when control panel is collapsed to header bar. */
    int active_preset;            /**< Active experiment preset index, or -1 for custom. */
    bool theme_initialized;       /**< Tracks one-time dark laboratory raygui styling. */
} GuiControlsState;

/**
 * @brief Initializes GUI control state synchronized to an existing QuantumSim.
 * @param sim Pointer to QuantumSim (falls back to default params if NULL or invalid).
 * @return Initialized GuiControlsState.
 */
GuiControlsState gui_controls_create(const QuantumSim *sim);

/**
 * @brief Copies the active simulation parameters into the GUI draft and clears errors.
 * @param state Pointer to GuiControlsState (safe no-op if NULL).
 * @param sim Pointer to a valid QuantumSim (safe no-op if NULL or invalid).
 */
void gui_controls_sync_from_sim(GuiControlsState *state, const QuantumSim *sim);

/**
 * @brief Validates and applies state->draft_params to the simulation service.
 * @param state Pointer to GuiControlsState.
 * @param sim Pointer to QuantumSim.
 * @return true if accepted by validation, false if rejected or inputs are invalid.
 */
bool gui_controls_apply_draft(GuiControlsState *state, QuantumSim *sim);

/**
 * @brief Computes the bounding rectangle of the left-hand GUI control panel.
 * @param screen_h Current window height in pixels.
 * @param collapsed Whether the panel is collapsed.
 * @return Raylib Rectangle for the panel.
 */
Rectangle gui_controls_panel_bounds(int screen_h, bool collapsed);

/**
 * @brief Draws the interactive raygui parameter panel and applies user edits to sim.
 * @param state Pointer to GuiControlsState.
 * @param sim Pointer to QuantumSim.
 * @param cam Pointer to LabCameraController.
 * @param screen_w Current window width in pixels.
 * @param screen_h Current window height in pixels.
 */
void gui_controls_draw(GuiControlsState *state,
                       QuantumSim *sim,
                       LabCameraController *cam,
                       int screen_w,
                       int screen_h);

#endif /* DOUBLE_SLIT_UI_GUI_CONTROLS_H */
