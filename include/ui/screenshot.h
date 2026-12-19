/**
 * @file screenshot.h
 * @brief Automated UI state presets and screenshot capture helpers (Layer 3 UI).
 */

#ifndef DOUBLE_SLIT_UI_SCREENSHOT_H
#define DOUBLE_SLIT_UI_SCREENSHOT_H

#include "services/quantum_sim.h"
#include "ui/camera_controller.h"
#include "ui/gui_controls.h"
#include <stdbool.h>
#include <stddef.h>

/**
 * @brief Canonical visual states used for automated screenshot capture and documentation.
 */
typedef enum {
    UI_CAPTURE_3D_WAVE = 0,         /**< 3D wave heightfield and double-slit diffraction. */
    UI_CAPTURE_PARTICLE_HITS = 1,   /**< Particle accumulation building interference fringes. */
    UI_CAPTURE_WHICH_WAY = 2,       /**< Which-way observer mode showing fringe collapse. */
    UI_CAPTURE_HEATMAP_2D = 3,      /**< Overhead 2D heatmap projection mode. */
    UI_CAPTURE_VALIDATION_BANNER = 4, /**< Inline invalid-parameter validation error banner. */
    UI_CAPTURE_STATE_COUNT = 5      /**< Total number of showcase UI capture states. */
} UiCaptureStateId;

/**
 * @brief Returns the filename slug for a canonical capture state.
 * @param state_id Showcase state identifier.
 * @return Static slug string, or "unknown" if out of range.
 */
const char *ui_screenshot_state_name(UiCaptureStateId state_id);

/**
 * @brief Builds a validated output PNG file path for a given directory and capture state.
 * @param dir_path Non-empty target directory path.
 * @param state_id Valid UiCaptureStateId in [0, UI_CAPTURE_STATE_COUNT - 1].
 * @param out_path Destination character buffer.
 * @param out_size Capacity of out_path in bytes.
 * @return true if formatted without truncation, false on invalid arguments or insufficient buffer.
 */
bool ui_screenshot_format_path(const char *dir_path,
                               UiCaptureStateId state_id,
                               char *out_path,
                               size_t out_size);

/**
 * @brief Configures simulation, camera, and GUI draft into a canonical visual state.
 * @param state_id Showcase state identifier.
 * @param sim Pointer to an initialized QuantumSim.
 * @param cam Pointer to LabCameraController.
 * @param gui Pointer to GuiControlsState.
 * @return true if state was prepared safely, false on invalid pointers or state_id.
 */
bool ui_screenshot_prepare_state(UiCaptureStateId state_id,
                                 QuantumSim *sim,
                                 LabCameraController *cam,
                                 GuiControlsState *gui);

/**
 * @brief Parses CLI arguments looking for "--capture-states <dir>".
 * @param argc Argument count from main().
 * @param argv Argument vector from main().
 * @param out_dir Receives pointer to the directory argument on match.
 * @return true if "--capture-states <non-empty-dir>" was found, false otherwise.
 */
bool ui_screenshot_parse_capture_arg(int argc,
                                     const char *const *argv,
                                     const char **out_dir);

/**
 * @brief Renders a pure CPU offscreen PNG preview of the detector intensity, analytical curve,
 *        and particle accumulation without requiring an OpenGL window.
 * @param sim Pointer to an initialized QuantumSim.
 * @param gui Optional pointer to GuiControlsState (for validation banner highlight).
 * @param out_path Destination PNG file path.
 * @param width Image width in pixels (must be >= 320).
 * @param height Image height in pixels (must be >= 240).
 * @return true if the PNG was generated and exported cleanly, false on invalid inputs.
 */
bool ui_screenshot_export_headless_png(const QuantumSim *sim,
                                       const GuiControlsState *gui,
                                       const char *out_path,
                                       int width,
                                       int height);

/**
 * @brief Renders and saves PNG screenshots for all canonical UI states to out_dir.
 * @param out_dir Destination directory path (must already exist).
 * @param width Render width in pixels (must be >= 320).
 * @param height Render height in pixels (must be >= 240).
 * @return Number of screenshots written (0..UI_CAPTURE_STATE_COUNT), or -1 on invalid input.
 */
int ui_screenshot_run_batch(const char *out_dir, int width, int height);

#endif /* DOUBLE_SLIT_UI_SCREENSHOT_H */
