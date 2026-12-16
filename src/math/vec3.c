/**
 * @file vec3.c
 * @brief Implementation of 2D and 3D vector linear algebra operations.
 */

#include "math/vec3.h"
#include <math.h>

Vec2 vec2_create(float x, float y) {
    return (Vec2){x, y};
}

Vec2 vec2_add(Vec2 a, Vec2 b) {
    return (Vec2){a.x + b.x, a.y + b.y};
}

Vec2 vec2_sub(Vec2 a, Vec2 b) {
    return (Vec2){a.x - b.x, a.y - b.y};
}

Vec2 vec2_scale(Vec2 v, float s) {
    return (Vec2){v.x * s, v.y * s};
}

float vec2_dot(Vec2 a, Vec2 b) {
    return a.x * b.x + a.y * b.y;
}

float vec2_length_sq(Vec2 v) {
    return v.x * v.x + v.y * v.y;
}

float vec2_length(Vec2 v) {
    return sqrtf(vec2_length_sq(v));
}

float vec2_distance(Vec2 a, Vec2 b) {
    return vec2_length(vec2_sub(a, b));
}

Vec2 vec2_normalize(Vec2 v) {
    if (!vec2_is_finite(v)) {
        return (Vec2){0.0f, 0.0f};
    }
    float len = vec2_length(v);
    if (len == 0.0f) {
        return (Vec2){0.0f, 0.0f};
    }
    return (Vec2){v.x / len, v.y / len};
}

Vec2 vec2_lerp(Vec2 a, Vec2 b, float t) {
    return (Vec2){
        a.x + (b.x - a.x) * t,
        a.y + (b.y - a.y) * t
    };
}

static bool is_finite_f(float x) {
    /* IEEE-754: x - x is 0.0f iff x is finite; Inf - Inf and NaN - NaN yield NaN. */
    return (x - x) == 0.0f;
}

bool vec2_is_finite(Vec2 v) {
    return is_finite_f(v.x) && is_finite_f(v.y);
}

Vec3 vec3_create(float x, float y, float z) {
    return (Vec3){x, y, z};
}

Vec3 vec3_add(Vec3 a, Vec3 b) {
    return (Vec3){a.x + b.x, a.y + b.y, a.z + b.z};
}

Vec3 vec3_sub(Vec3 a, Vec3 b) {
    return (Vec3){a.x - b.x, a.y - b.y, a.z - b.z};
}

Vec3 vec3_scale(Vec3 v, float s) {
    return (Vec3){v.x * s, v.y * s, v.z * s};
}

float vec3_dot(Vec3 a, Vec3 b) {
    return a.x * b.x + a.y * b.y + a.z * b.z;
}

Vec3 vec3_cross(Vec3 a, Vec3 b) {
    return (Vec3){
        a.y * b.z - a.z * b.y,
        a.z * b.x - a.x * b.z,
        a.x * b.y - a.y * b.x
    };
}

float vec3_length_sq(Vec3 v) {
    return v.x * v.x + v.y * v.y + v.z * v.z;
}

float vec3_length(Vec3 v) {
    return sqrtf(vec3_length_sq(v));
}

float vec3_distance(Vec3 a, Vec3 b) {
    return vec3_length(vec3_sub(a, b));
}

Vec3 vec3_normalize(Vec3 v) {
    if (!vec3_is_finite(v)) {
        return (Vec3){0.0f, 0.0f, 0.0f};
    }
    float len = vec3_length(v);
    if (len == 0.0f) {
        return (Vec3){0.0f, 0.0f, 0.0f};
    }
    return (Vec3){v.x / len, v.y / len, v.z / len};
}

Vec3 vec3_lerp(Vec3 a, Vec3 b, float t) {
    return (Vec3){
        a.x + (b.x - a.x) * t,
        a.y + (b.y - a.y) * t,
        a.z + (b.z - a.z) * t
    };
}

Vec3 vec3_reflect(Vec3 v, Vec3 normal) {
    Vec3 n = vec3_normalize(normal);
    if (vec3_length_sq(n) == 0.0f) {
        return v;
    }
    float d = 2.0f * vec3_dot(v, n);
    return vec3_sub(v, vec3_scale(n, d));
}

bool vec3_is_finite(Vec3 v) {
    return is_finite_f(v.x) && is_finite_f(v.y) && is_finite_f(v.z);
}
