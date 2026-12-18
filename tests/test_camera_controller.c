/**
 * @file test_camera_controller.c
 * @brief Unity unit test suite for Layer 3 camera controller orbit and clamping math.
 */

#include "unity.h"
#include "ui/camera_controller.h"
#include <math.h>

void setUp(void) {}
void tearDown(void) {}

static void test_create_reset_and_top_down(void) {
    LabCameraController cam = camera_controller_create();
    TEST_ASSERT_FALSE(cam.top_down_mode);
    TEST_ASSERT_TRUE(cam.distance >= CAM_MIN_DISTANCE && cam.distance <= CAM_MAX_DISTANCE);
    TEST_ASSERT_TRUE(cam.pitch_rad >= CAM_MIN_PITCH_RAD && cam.pitch_rad <= CAM_MAX_PITCH_RAD);

    camera_controller_set_top_down(&cam, true);
    TEST_ASSERT_TRUE(cam.top_down_mode);
    TEST_ASSERT_FLOAT_WITHIN(1e-5f, cam.target.y + cam.distance, cam.camera.position.y);

    camera_controller_reset(&cam);
    TEST_ASSERT_FALSE(cam.top_down_mode);

    /* NULL safety */
    camera_controller_reset(NULL);
    camera_controller_set_top_down(NULL, true);
    camera_controller_orbit(NULL, 1.0f, 1.0f, 1.0f);
    camera_controller_pan(NULL, 1.0f, 1.0f);
    camera_controller_update_input(NULL, 0.016f);
    camera_controller_update_input(&cam, 0.0f);
    camera_controller_update_input(&cam, NAN);
}

static void test_orbit_pan_and_clamping(void) {
    LabCameraController cam = camera_controller_create();

    camera_controller_orbit(&cam, 0.5f, 5.0f, -100.0f);
    TEST_ASSERT_FLOAT_WITHIN(1e-5f, CAM_MAX_PITCH_RAD, cam.pitch_rad);
    TEST_ASSERT_FLOAT_WITHIN(1e-5f, CAM_MIN_DISTANCE, cam.distance);

    camera_controller_orbit(&cam, 0.0f, -10.0f, 100.0f);
    TEST_ASSERT_FLOAT_WITHIN(1e-5f, CAM_MIN_PITCH_RAD, cam.pitch_rad);
    TEST_ASSERT_FLOAT_WITHIN(1e-5f, CAM_MAX_DISTANCE, cam.distance);

    /* Non-finite deltas are safely ignored */
    float prev_yaw = cam.yaw_rad;
    float prev_pitch = cam.pitch_rad;
    float prev_dist = cam.distance;
    camera_controller_orbit(&cam, NAN, INFINITY, -INFINITY);
    TEST_ASSERT_FLOAT_WITHIN(1e-5f, prev_yaw, cam.yaw_rad);
    TEST_ASSERT_FLOAT_WITHIN(1e-5f, prev_pitch, cam.pitch_rad);
    TEST_ASSERT_FLOAT_WITHIN(1e-5f, prev_dist, cam.distance);

    /* Top-down mode ignores yaw/pitch changes while allowing zoom */
    camera_controller_set_top_down(&cam, true);
    camera_controller_orbit(&cam, 1.0f, -0.5f, -5.0f);
    TEST_ASSERT_FLOAT_WITHIN(1e-5f, prev_yaw, cam.yaw_rad);
    TEST_ASSERT_FLOAT_WITHIN(1e-5f, prev_pitch, cam.pitch_rad);
    TEST_ASSERT_FLOAT_WITHIN(1e-5f, CAM_MAX_DISTANCE - 5.0f, cam.distance);

    /* Pan clamping */
    camera_controller_pan(&cam, 100.0f, -100.0f);
    TEST_ASSERT_FLOAT_WITHIN(1e-5f, 8.0f, cam.target.x);
    TEST_ASSERT_FLOAT_WITHIN(1e-5f, -4.0f, cam.target.z);

    camera_controller_pan(&cam, -100.0f, 100.0f);
    TEST_ASSERT_FLOAT_WITHIN(1e-5f, -6.0f, cam.target.x);
    TEST_ASSERT_FLOAT_WITHIN(1e-5f, 4.0f, cam.target.z);

    camera_controller_pan(&cam, NAN, INFINITY);
    TEST_ASSERT_FLOAT_WITHIN(1e-5f, -6.0f, cam.target.x);
    TEST_ASSERT_FLOAT_WITHIN(1e-5f, 4.0f, cam.target.z);
}

int main(void) {
    UNITY_BEGIN();
    RUN_TEST(test_create_reset_and_top_down);
    RUN_TEST(test_orbit_pan_and_clamping);
    return UNITY_END();
}
