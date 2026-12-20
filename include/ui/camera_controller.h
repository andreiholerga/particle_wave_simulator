/**
 * @file camera_controller.h
 * @brief Interactive 3D orbit/pan and 2D top-down camera controller (Layer 3 UI).
 */

#ifndef DOUBLE_SLIT_UI_CAMERA_CONTROLLER_H
#define DOUBLE_SLIT_UI_CAMERA_CONTROLLER_H

#include "raylib.h"
#include <stdbool.h>

/** @brief Minimum camera elevation angle above the bench plane in radians. */
#define CAM_MIN_PITCH_RAD 0.08f
/** @brief Maximum camera elevation angle (near vertical top-down) in radians. */
#define CAM_MAX_PITCH_RAD 1.50f
/** @brief Minimum orbit distance from focal target in world units. */
#define CAM_MIN_DISTANCE 3.5f
/** @brief Maximum orbit distance from focal target in world units. */
#define CAM_MAX_DISTANCE 22.0f
/** @brief Smooth camera reset interpolation duration in seconds. */
#define CAM_RESET_DURATION_SEC 0.35f

/**
 * @brief Orbit and top-down camera state wrapping a Raylib Camera3D.
 */
typedef struct {
    Camera3D camera;           /**< Raylib Camera3D used for BeginMode3D(). */
    Vector3 target;            /**< World-space orbit focal point. */
    float yaw_rad;             /**< Horizontal orbit azimuth in radians. */
    float pitch_rad;           /**< Vertical orbit elevation in radians. */
    float distance;            /**< Radial distance from target. */
    bool top_down_mode;        /**< True when locked into overhead 2D heatmap alignment. */
    bool resetting;            /**< True while smoothly easing back to default view. */
    float reset_elapsed;       /**< Elapsed interpolation time in seconds during smooth reset. */
    Vector3 reset_start_target;/**< Initial focal point when smooth reset started. */
    float reset_start_yaw;     /**< Initial azimuth when smooth reset started. */
    float reset_start_pitch;   /**< Initial pitch when smooth reset started. */
    float reset_start_distance;/**< Initial radial distance when smooth reset started. */
} LabCameraController;

/**
 * @brief Creates a camera controller initialized to the default 3/4 optical bench view.
 * @return Initialized LabCameraController.
 */
LabCameraController camera_controller_create(void);

/**
 * @brief Resets camera orientation, zoom, target, and view mode to default 3D perspective.
 * @param ctrl Pointer to controller (safe no-op if NULL).
 */
void camera_controller_reset(LabCameraController *ctrl);

/**
 * @brief Starts a smooth cubic ease-out transition back to the default 3D camera pose.
 * @param ctrl Pointer to controller (safe no-op if NULL).
 */
void camera_controller_begin_smooth_reset(LabCameraController *ctrl);

/**
 * @brief Advances any active camera transition (such as smooth reset) by dt seconds.
 * @param ctrl Pointer to controller.
 * @param dt Frame delta time in seconds (must be positive and finite).
 * @return true if an animation frame was applied, false if idle or invalid inputs.
 */
bool camera_controller_step_animation(LabCameraController *ctrl, float dt);

/**
 * @brief Toggles between 3D perspective orbit mode and 2D overhead top-down mode.
 * @param ctrl Pointer to controller (safe no-op if NULL).
 * @param top_down True for 2D top-down view, false for 3D perspective view.
 */
void camera_controller_set_top_down(LabCameraController *ctrl, bool top_down);

/**
 * @brief Applies finite orbit and zoom deltas, clamping pitch and distance safely.
 * @param ctrl Pointer to controller (safe no-op if NULL).
 * @param delta_yaw Azimuth change in radians (ignored if non-finite or in top-down mode).
 * @param delta_pitch Elevation change in radians (ignored if non-finite or in top-down mode).
 * @param delta_zoom Radial distance delta (negative zooms in, positive zooms out).
 */
void camera_controller_orbit(LabCameraController *ctrl,
                             float delta_yaw,
                             float delta_pitch,
                             float delta_zoom);

/**
 * @brief Pans the camera target across the horizontal XZ bench plane within safe bounds.
 * @param ctrl Pointer to controller (safe no-op if NULL).
 * @param delta_x World X pan offset.
 * @param delta_z World Z pan offset.
 */
void camera_controller_pan(LabCameraController *ctrl, float delta_x, float delta_z);

/**
 * @brief Polls Raylib mouse and keyboard inputs to update the camera each frame.
 * @param ctrl Pointer to controller (safe no-op if NULL).
 * @param dt Frame delta time in seconds (must be positive and finite).
 */
void camera_controller_update_input(LabCameraController *ctrl, float dt);

#endif /* DOUBLE_SLIT_UI_CAMERA_CONTROLLER_H */
