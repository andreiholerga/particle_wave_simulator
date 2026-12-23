/**
 * @file camera_controller.c
 * @brief Implementation of Layer 3 Raylib 3D camera controller.
 */

#include "ui/camera_controller.h"
#include "services/validation.h"
#include <math.h>
#include <stddef.h>

/** @brief Default horizontal camera orbit azimuth in radians (front-3/4 view facing detector screen). */
#define CAM_DEFAULT_YAW -0.38f
/** @brief Default vertical camera elevation angle in radians. */
#define CAM_DEFAULT_PITCH 0.56f
/** @brief Default radial camera distance from bench focal point. */
#define CAM_DEFAULT_DISTANCE 10.5f

static float clamp_f(float val, float min_v, float max_v) {
    if (val < min_v) {
        return min_v;
    }
    if (val > max_v) {
        return max_v;
    }
    return val;
}

static void sync_raylib_camera(LabCameraController *ctrl) {
    if (ctrl->top_down_mode) {
        ctrl->camera.target = ctrl->target;
        ctrl->camera.position = (Vector3){
            ctrl->target.x,
            ctrl->target.y + ctrl->distance,
            ctrl->target.z + 0.02f
        };
        ctrl->camera.up = (Vector3){0.0f, 1.0f, 0.0f};
        ctrl->camera.fovy = 45.0f;
        ctrl->camera.projection = CAMERA_PERSPECTIVE;
        return;
    }

    float cos_p = cosf(ctrl->pitch_rad);
    float sin_p = sinf(ctrl->pitch_rad);
    float cos_y = cosf(ctrl->yaw_rad);
    float sin_y = sinf(ctrl->yaw_rad);

    ctrl->camera.target = ctrl->target;
    ctrl->camera.position = (Vector3){
        ctrl->target.x + ctrl->distance * cos_p * sin_y,
        ctrl->target.y + ctrl->distance * sin_p,
        ctrl->target.z + ctrl->distance * cos_p * cos_y
    };
    ctrl->camera.up = (Vector3){0.0f, 1.0f, 0.0f};
    ctrl->camera.fovy = 45.0f;
    ctrl->camera.projection = CAMERA_PERSPECTIVE;
}

LabCameraController camera_controller_create(void) {
    LabCameraController ctrl;
    ctrl.target = (Vector3){0.2f, 1.1f, 0.0f};
    ctrl.yaw_rad = CAM_DEFAULT_YAW;
    ctrl.pitch_rad = CAM_DEFAULT_PITCH;
    ctrl.distance = CAM_DEFAULT_DISTANCE;
    ctrl.top_down_mode = false;
    ctrl.resetting = false;
    ctrl.reset_elapsed = 0.0f;
    ctrl.reset_start_target = ctrl.target;
    ctrl.reset_start_yaw = ctrl.yaw_rad;
    ctrl.reset_start_pitch = ctrl.pitch_rad;
    ctrl.reset_start_distance = ctrl.distance;
    sync_raylib_camera(&ctrl);
    return ctrl;
}

void camera_controller_reset(LabCameraController *ctrl) {
    if (ctrl == NULL) {
        return;
    }
    *ctrl = camera_controller_create();
}

void camera_controller_begin_smooth_reset(LabCameraController *ctrl) {
    if (ctrl == NULL) {
        return;
    }
    if (ctrl->top_down_mode) {
        /* Start overhead angle smoothly from near-vertical pitch so 3D glide stays continuous */
        ctrl->pitch_rad = 1.42f;
        ctrl->top_down_mode = false;
    }
    ctrl->resetting = true;
    ctrl->reset_elapsed = 0.0f;
    ctrl->reset_start_target = ctrl->target;
    ctrl->reset_start_yaw = ctrl->yaw_rad;
    ctrl->reset_start_pitch = ctrl->pitch_rad;
    ctrl->reset_start_distance = ctrl->distance;
    sync_raylib_camera(ctrl);
}

bool camera_controller_step_animation(LabCameraController *ctrl, float dt) {
    if (ctrl == NULL || !ctrl->resetting || !validation_is_finite(dt) || dt <= 0.0f) {
        return false;
    }

    ctrl->reset_elapsed += dt;
    float u = ctrl->reset_elapsed / CAM_RESET_DURATION_SEC;
    if (u >= 1.0f) {
        camera_controller_reset(ctrl);
        return true;
    }

    float inv = 1.0f - u;
    float ease = 1.0f - inv * inv * inv;
    LabCameraController goal = camera_controller_create();
    ctrl->target.x = ctrl->reset_start_target.x + (goal.target.x - ctrl->reset_start_target.x) * ease;
    ctrl->target.y = ctrl->reset_start_target.y + (goal.target.y - ctrl->reset_start_target.y) * ease;
    ctrl->target.z = ctrl->reset_start_target.z + (goal.target.z - ctrl->reset_start_target.z) * ease;
    ctrl->yaw_rad = ctrl->reset_start_yaw + (goal.yaw_rad - ctrl->reset_start_yaw) * ease;
    ctrl->pitch_rad = ctrl->reset_start_pitch + (goal.pitch_rad - ctrl->reset_start_pitch) * ease;
    ctrl->distance = ctrl->reset_start_distance + (goal.distance - ctrl->reset_start_distance) * ease;
    sync_raylib_camera(ctrl);
    return true;
}

void camera_controller_set_top_down(LabCameraController *ctrl, bool top_down) {
    if (ctrl == NULL) {
        return;
    }
    ctrl->resetting = false;
    ctrl->top_down_mode = top_down;
    sync_raylib_camera(ctrl);
}

void camera_controller_orbit(LabCameraController *ctrl,
                             float delta_yaw,
                             float delta_pitch,
                             float delta_zoom) {
    if (ctrl == NULL) {
        return;
    }
    if ((validation_is_finite(delta_yaw) && delta_yaw != 0.0f) ||
        (validation_is_finite(delta_pitch) && delta_pitch != 0.0f) ||
        (validation_is_finite(delta_zoom) && delta_zoom != 0.0f)) {
        ctrl->resetting = false;
    }
    if (!ctrl->top_down_mode) {
        if (validation_is_finite(delta_yaw)) {
            ctrl->yaw_rad += delta_yaw;
        }
        if (validation_is_finite(delta_pitch)) {
            ctrl->pitch_rad = clamp_f(
                ctrl->pitch_rad + delta_pitch, CAM_MIN_PITCH_RAD, CAM_MAX_PITCH_RAD);
        }
    }
    if (validation_is_finite(delta_zoom)) {
        ctrl->distance = clamp_f(ctrl->distance + delta_zoom, CAM_MIN_DISTANCE, CAM_MAX_DISTANCE);
    }
    sync_raylib_camera(ctrl);
}

void camera_controller_pan(LabCameraController *ctrl, float delta_x, float delta_z) {
    if (ctrl == NULL) {
        return;
    }
    if ((validation_is_finite(delta_x) && delta_x != 0.0f) ||
        (validation_is_finite(delta_z) && delta_z != 0.0f)) {
        ctrl->resetting = false;
    }
    if (validation_is_finite(delta_x)) {
        ctrl->target.x = clamp_f(ctrl->target.x + delta_x, -6.0f, 8.0f);
    }
    if (validation_is_finite(delta_z)) {
        ctrl->target.z = clamp_f(ctrl->target.z + delta_z, -4.0f, 4.0f);
    }
    sync_raylib_camera(ctrl);
}

void camera_controller_update_input(LabCameraController *ctrl, float dt) {
    if (ctrl == NULL || !validation_is_finite(dt) || dt <= 0.0f) {
        return;
    }

    if (IsMouseButtonDown(MOUSE_BUTTON_RIGHT)) {
        Vector2 delta = GetMouseDelta();
        camera_controller_orbit(ctrl, -delta.x * 0.008f, delta.y * 0.008f, 0.0f);
    }

    float wheel = GetMouseWheelMove();
    if (wheel != 0.0f) {
        camera_controller_orbit(ctrl, 0.0f, 0.0f, -wheel * 0.85f);
    }

    float orbit_speed = 1.6f * dt;
    if (IsKeyDown(KEY_LEFT)) {
        camera_controller_orbit(ctrl, -orbit_speed, 0.0f, 0.0f);
    }
    if (IsKeyDown(KEY_RIGHT)) {
        camera_controller_orbit(ctrl, orbit_speed, 0.0f, 0.0f);
    }
    if (IsKeyDown(KEY_UP)) {
        camera_controller_orbit(ctrl, 0.0f, orbit_speed, 0.0f);
    }
    if (IsKeyDown(KEY_DOWN)) {
        camera_controller_orbit(ctrl, 0.0f, -orbit_speed, 0.0f);
    }

    if (IsKeyPressed(KEY_C)) {
        camera_controller_begin_smooth_reset(ctrl);
    }
    if (IsKeyPressed(KEY_V)) {
        camera_controller_set_top_down(ctrl, !ctrl->top_down_mode);
    }

    camera_controller_step_animation(ctrl, dt);
}
