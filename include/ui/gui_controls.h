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
#include <stddef.h>

/** @brief Fixed width of the expanded left-hand GUI control panel in pixels. */
#define GUI_PANEL_WIDTH 300
/** @brief Number of built-in physics experiment presets. */
#define GUI_PRESET_COUNT 4

/**
 * @brief Discrete simulation and panel commands triggered by buttons or keyboard shortcuts.
 */
typedef enum {
    GUI_ACTION_NONE = 0,     /**< No-op command. */
    GUI_ACTION_TOGGLE_PAUSE, /**< Toggle paused/running state ([Space]). */
    GUI_ACTION_STEP_ONCE,    /**< Pause if needed and advance one discrete frame ([S]). */
    GUI_ACTION_RESET,        /**< Reset wave field, active particles, and screen hits ([R]). */
    GUI_ACTION_TOGGLE_PANEL, /**< Collapse or expand the control panel ([H]). */
    GUI_ACTION_PRESET_1,     /**< Apply preset 0: Young 2-Slit ([1]). */
    GUI_ACTION_PRESET_2,     /**< Apply preset 1: 1-Slit Diff ([2]). */
    GUI_ACTION_PRESET_3,     /**< Apply preset 2: Which-Way ([3]). */
    GUI_ACTION_PRESET_4      /**< Apply preset 3: Short UV ([4]). */
} GuiControlAction;

/**
 * @brief Live telemetry snapshot collected from QuantumSim and GuiControlsState.
 */
typedef struct {
    size_t total_hits;               /**< Total particle hits accumulated on detector screen. */
    size_t active_particles;         /**< Number of particles currently in flight. */
    float wave_screen_exposure;      /**< Detector screen wave illumination factor in [0.0f, 1.0f]. */
    SimDisplayMode display_mode;     /**< Active mutually exclusive mode (Wave or Particle). */
    float fringe_spacing_mm;         /**< Theoretical fringe spacing (lambda * L / d) in mm. */
    float fringe_contrast;           /**< Michelson fringe contrast ratio in [0.0f, 1.0f]. */
    float elapsed_time;              /**< Accumulated simulation time in seconds. */
    bool paused;                     /**< True when simulation is paused. */
    bool validation_valid;           /**< True if active draft/sim validation succeeded. */
    ValidationCode validation_code;  /**< Latest validation status code. */
} GuiTelemetry;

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
 * @brief Returns the human-readable label for a built-in experiment preset index.
 * @param preset_index Index in [0, GUI_PRESET_COUNT - 1].
 * @return Static string name, or "Custom" if out of range.
 */
const char *gui_controls_preset_name(int preset_index);

/**
 * @brief Applies one of the built-in validated physics experiment presets to state and sim.
 * @param state Pointer to GuiControlsState.
 * @param sim Pointer to QuantumSim.
 * @param preset_index Preset index in [0, GUI_PRESET_COUNT - 1].
 * @return true if preset was valid and applied, false on invalid pointer or index.
 */
bool gui_controls_apply_preset(GuiControlsState *state, QuantumSim *sim, int preset_index);

/**
 * @brief Clamps an invalid draft into safe bounds via Layer 2 validation and applies it.
 * @param state Pointer to GuiControlsState.
 * @param sim Pointer to QuantumSim.
 * @return true if sanitized and applied, false if pointers are invalid.
 */
bool gui_controls_sanitize_draft(GuiControlsState *state, QuantumSim *sim);

/**
 * @brief Computes the bounding rectangle of the left-hand GUI control panel.
 * @param screen_h Current window height in pixels.
 * @param collapsed Whether the panel is collapsed.
 * @return Raylib Rectangle for the panel.
 */
Rectangle gui_controls_panel_bounds(int screen_h, bool collapsed);

/**
 * @brief Collects live simulation telemetry and validation status for display.
 * @param state Pointer to GuiControlsState (may be NULL; falls back to sim->last_validation).
 * @param sim Pointer to QuantumSim (zeroes telemetry safely if NULL or invalid).
 * @return Populated GuiTelemetry snapshot.
 */
GuiTelemetry gui_controls_collect_telemetry(const GuiControlsState *state,
                                            const QuantumSim *sim);

/**
 * @brief Executes a transport, panel, or preset control action safely.
 * @param state Pointer to GuiControlsState (required for panel and preset actions).
 * @param sim Pointer to QuantumSim (required for simulation and preset actions).
 * @param action Command to execute.
 * @param step_dt Time step in seconds used by GUI_ACTION_STEP_ONCE (must be finite > 0).
 * @return true if the action succeeded, false on invalid inputs or GUI_ACTION_NONE.
 */
bool gui_controls_execute_action(GuiControlsState *state,
                                 QuantumSim *sim,
                                 GuiControlAction action,
                                 float step_dt);

/**
 * @brief Polls Raylib keyboard shortcuts ([Space], [S], [R], [H], [1]-[4]) and dispatches actions.
 * @param state Pointer to GuiControlsState.
 * @param sim Pointer to QuantumSim.
 * @param step_dt Frame delta time in seconds used when triggering single-step.
 */
void gui_controls_handle_shortcuts(GuiControlsState *state,
                                   QuantumSim *sim,
                                   float step_dt);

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
