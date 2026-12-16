/**
 * @file test_vec3.c
 * @brief Unity unit test suite for Layer 1 vec2 and vec3 linear algebra.
 */

#include "unity.h"
#include "math/vec3.h"
#include <math.h>

void setUp(void) {}
void tearDown(void) {}

static void test_vec2_basic_arithmetic(void) {
    Vec2 a = vec2_create(3.0f, -4.0f);
    Vec2 b = vec2_create(1.0f, 2.0f);

    Vec2 sum = vec2_add(a, b);
    TEST_ASSERT_FLOAT_WITHIN(1e-5f, 4.0f, sum.x);
    TEST_ASSERT_FLOAT_WITHIN(1e-5f, -2.0f, sum.y);

    Vec2 diff = vec2_sub(a, b);
    TEST_ASSERT_FLOAT_WITHIN(1e-5f, 2.0f, diff.x);
    TEST_ASSERT_FLOAT_WITHIN(1e-5f, -6.0f, diff.y);

    Vec2 scaled = vec2_scale(b, 2.5f);
    TEST_ASSERT_FLOAT_WITHIN(1e-5f, 2.5f, scaled.x);
    TEST_ASSERT_FLOAT_WITHIN(1e-5f, 5.0f, scaled.y);

    TEST_ASSERT_FLOAT_WITHIN(1e-5f, -5.0f, vec2_dot(a, b));
}

static void test_vec2_length_distance_and_lerp(void) {
    Vec2 a = vec2_create(0.0f, 0.0f);
    Vec2 b = vec2_create(3.0f, 4.0f);

    TEST_ASSERT_FLOAT_WITHIN(1e-5f, 25.0f, vec2_length_sq(b));
    TEST_ASSERT_FLOAT_WITHIN(1e-5f, 5.0f, vec2_length(b));
    TEST_ASSERT_FLOAT_WITHIN(1e-5f, 5.0f, vec2_distance(a, b));

    Vec2 mid = vec2_lerp(a, b, 0.5f);
    TEST_ASSERT_FLOAT_WITHIN(1e-5f, 1.5f, mid.x);
    TEST_ASSERT_FLOAT_WITHIN(1e-5f, 2.0f, mid.y);
}

static void test_vec2_normalize_and_finite(void) {
    Vec2 unit = vec2_normalize(vec2_create(3.0f, 4.0f));
    TEST_ASSERT_FLOAT_WITHIN(1e-5f, 0.6f, unit.x);
    TEST_ASSERT_FLOAT_WITHIN(1e-5f, 0.8f, unit.y);
    TEST_ASSERT_FLOAT_WITHIN(1e-5f, 1.0f, vec2_length(unit));

    Vec2 zero_norm = vec2_normalize(vec2_create(0.0f, 0.0f));
    TEST_ASSERT_FLOAT_WITHIN(1e-5f, 0.0f, zero_norm.x);
    TEST_ASSERT_FLOAT_WITHIN(1e-5f, 0.0f, zero_norm.y);

    Vec2 nan_norm = vec2_normalize(vec2_create(NAN, 1.0f));
    TEST_ASSERT_FLOAT_WITHIN(1e-5f, 0.0f, nan_norm.x);
    TEST_ASSERT_FLOAT_WITHIN(1e-5f, 0.0f, nan_norm.y);

    TEST_ASSERT_TRUE(vec2_is_finite(vec2_create(1.0f, -2.0f)));
    TEST_ASSERT_FALSE(vec2_is_finite(vec2_create(NAN, 0.0f)));
    TEST_ASSERT_FALSE(vec2_is_finite(vec2_create(0.0f, INFINITY)));
}

static void test_vec3_basic_arithmetic(void) {
    Vec3 a = vec3_create(1.0f, 2.0f, 3.0f);
    Vec3 b = vec3_create(4.0f, -5.0f, 6.0f);

    Vec3 sum = vec3_add(a, b);
    TEST_ASSERT_FLOAT_WITHIN(1e-5f, 5.0f, sum.x);
    TEST_ASSERT_FLOAT_WITHIN(1e-5f, -3.0f, sum.y);
    TEST_ASSERT_FLOAT_WITHIN(1e-5f, 9.0f, sum.z);

    Vec3 diff = vec3_sub(a, b);
    TEST_ASSERT_FLOAT_WITHIN(1e-5f, -3.0f, diff.x);
    TEST_ASSERT_FLOAT_WITHIN(1e-5f, 7.0f, diff.y);
    TEST_ASSERT_FLOAT_WITHIN(1e-5f, -3.0f, diff.z);

    Vec3 scaled = vec3_scale(a, 2.0f);
    TEST_ASSERT_FLOAT_WITHIN(1e-5f, 2.0f, scaled.x);
    TEST_ASSERT_FLOAT_WITHIN(1e-5f, 4.0f, scaled.y);
    TEST_ASSERT_FLOAT_WITHIN(1e-5f, 6.0f, scaled.z);

    TEST_ASSERT_FLOAT_WITHIN(1e-5f, 12.0f, vec3_dot(a, b));
}

static void test_vec3_cross_product(void) {
    Vec3 x_axis = vec3_create(1.0f, 0.0f, 0.0f);
    Vec3 y_axis = vec3_create(0.0f, 1.0f, 0.0f);
    Vec3 z_axis = vec3_cross(x_axis, y_axis);

    TEST_ASSERT_FLOAT_WITHIN(1e-5f, 0.0f, z_axis.x);
    TEST_ASSERT_FLOAT_WITHIN(1e-5f, 0.0f, z_axis.y);
    TEST_ASSERT_FLOAT_WITHIN(1e-5f, 1.0f, z_axis.z);

    Vec3 a = vec3_create(2.0f, 3.0f, 4.0f);
    Vec3 b = vec3_create(5.0f, 6.0f, 7.0f);
    Vec3 c = vec3_cross(a, b);
    TEST_ASSERT_FLOAT_WITHIN(1e-5f, -3.0f, c.x);
    TEST_ASSERT_FLOAT_WITHIN(1e-5f, 6.0f, c.y);
    TEST_ASSERT_FLOAT_WITHIN(1e-5f, -3.0f, c.z);
    TEST_ASSERT_FLOAT_WITHIN(1e-5f, 0.0f, vec3_dot(c, a));
    TEST_ASSERT_FLOAT_WITHIN(1e-5f, 0.0f, vec3_dot(c, b));
}

static void test_vec3_length_distance_lerp(void) {
    Vec3 a = vec3_create(1.0f, 2.0f, 2.0f);
    Vec3 b = vec3_create(3.0f, 6.0f, 6.0f);

    TEST_ASSERT_FLOAT_WITHIN(1e-5f, 9.0f, vec3_length_sq(a));
    TEST_ASSERT_FLOAT_WITHIN(1e-5f, 3.0f, vec3_length(a));
    TEST_ASSERT_FLOAT_WITHIN(1e-5f, 6.0f, vec3_distance(a, b));

    Vec3 mid = vec3_lerp(a, b, 0.25f);
    TEST_ASSERT_FLOAT_WITHIN(1e-5f, 1.5f, mid.x);
    TEST_ASSERT_FLOAT_WITHIN(1e-5f, 3.0f, mid.y);
    TEST_ASSERT_FLOAT_WITHIN(1e-5f, 3.0f, mid.z);
}

static void test_vec3_normalize_reflect_and_finite(void) {
    Vec3 unit = vec3_normalize(vec3_create(1.0f, 2.0f, 2.0f));
    TEST_ASSERT_FLOAT_WITHIN(1e-5f, 1.0f / 3.0f, unit.x);
    TEST_ASSERT_FLOAT_WITHIN(1e-5f, 2.0f / 3.0f, unit.y);
    TEST_ASSERT_FLOAT_WITHIN(1e-5f, 2.0f / 3.0f, unit.z);

    Vec3 zero_norm = vec3_normalize(vec3_create(0.0f, 0.0f, 0.0f));
    TEST_ASSERT_FLOAT_WITHIN(1e-5f, 0.0f, zero_norm.x);
    TEST_ASSERT_FLOAT_WITHIN(1e-5f, 0.0f, zero_norm.y);
    TEST_ASSERT_FLOAT_WITHIN(1e-5f, 0.0f, zero_norm.z);

    Vec3 inf_norm = vec3_normalize(vec3_create(0.0f, INFINITY, 0.0f));
    TEST_ASSERT_FLOAT_WITHIN(1e-5f, 0.0f, inf_norm.x);
    TEST_ASSERT_FLOAT_WITHIN(1e-5f, 0.0f, inf_norm.y);
    TEST_ASSERT_FLOAT_WITHIN(1e-5f, 0.0f, inf_norm.z);

    Vec3 incident = vec3_create(1.0f, -1.0f, 0.0f);
    Vec3 reflected = vec3_reflect(incident, vec3_create(0.0f, 2.0f, 0.0f));
    TEST_ASSERT_FLOAT_WITHIN(1e-5f, 1.0f, reflected.x);
    TEST_ASSERT_FLOAT_WITHIN(1e-5f, 1.0f, reflected.y);
    TEST_ASSERT_FLOAT_WITHIN(1e-5f, 0.0f, reflected.z);

    Vec3 unchanged = vec3_reflect(incident, vec3_create(0.0f, 0.0f, 0.0f));
    TEST_ASSERT_FLOAT_WITHIN(1e-5f, 1.0f, unchanged.x);
    TEST_ASSERT_FLOAT_WITHIN(1e-5f, -1.0f, unchanged.y);
    TEST_ASSERT_FLOAT_WITHIN(1e-5f, 0.0f, unchanged.z);

    TEST_ASSERT_TRUE(vec3_is_finite(vec3_create(1.0f, 2.0f, 3.0f)));
    TEST_ASSERT_FALSE(vec3_is_finite(vec3_create(NAN, 0.0f, 0.0f)));
    TEST_ASSERT_FALSE(vec3_is_finite(vec3_create(0.0f, -INFINITY, 0.0f)));
    TEST_ASSERT_FALSE(vec3_is_finite(vec3_create(0.0f, 0.0f, NAN)));
}

int main(void) {
    UNITY_BEGIN();
    RUN_TEST(test_vec2_basic_arithmetic);
    RUN_TEST(test_vec2_length_distance_and_lerp);
    RUN_TEST(test_vec2_normalize_and_finite);
    RUN_TEST(test_vec3_basic_arithmetic);
    RUN_TEST(test_vec3_cross_product);
    RUN_TEST(test_vec3_length_distance_lerp);
    RUN_TEST(test_vec3_normalize_reflect_and_finite);
    return UNITY_END();
}
