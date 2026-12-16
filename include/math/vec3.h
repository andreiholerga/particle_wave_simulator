/**
 * @file vec3.h
 * @brief 2D and 3D vector linear algebra operations (Layer 1 math library).
 */

#ifndef DOUBLE_SLIT_MATH_VEC3_H
#define DOUBLE_SLIT_MATH_VEC3_H

#include <stdbool.h>

/**
 * @brief Two-dimensional single-precision vector.
 */
typedef struct {
    float x; /**< X coordinate. */
    float y; /**< Y coordinate. */
} Vec2;

/**
 * @brief Three-dimensional single-precision vector.
 */
typedef struct {
    float x; /**< X coordinate. */
    float y; /**< Y coordinate. */
    float z; /**< Z coordinate. */
} Vec3;

/**
 * @brief Constructs a 2D vector from scalar components.
 * @param x X component.
 * @param y Y component.
 * @return Constructed Vec2 {x, y}.
 */
Vec2 vec2_create(float x, float y);

/**
 * @brief Adds two 2D vectors.
 * @param a First vector.
 * @param b Second vector.
 * @return Component-wise sum a + b.
 */
Vec2 vec2_add(Vec2 a, Vec2 b);

/**
 * @brief Subtracts one 2D vector from another.
 * @param a Minuend vector.
 * @param b Subtrahend vector.
 * @return Component-wise difference a - b.
 */
Vec2 vec2_sub(Vec2 a, Vec2 b);

/**
 * @brief Scales a 2D vector by a scalar factor.
 * @param v Input vector.
 * @param s Scalar multiplier.
 * @return Scaled vector v * s.
 */
Vec2 vec2_scale(Vec2 v, float s);

/**
 * @brief Computes the dot product of two 2D vectors.
 * @param a First vector.
 * @param b Second vector.
 * @return Scalar dot product a.x*b.x + a.y*b.y.
 */
float vec2_dot(Vec2 a, Vec2 b);

/**
 * @brief Computes the squared Euclidean length of a 2D vector.
 * @param v Input vector.
 * @return Squared length |v|^2.
 */
float vec2_length_sq(Vec2 v);

/**
 * @brief Computes the Euclidean length of a 2D vector.
 * @param v Input vector.
 * @return Length |v|.
 */
float vec2_length(Vec2 v);

/**
 * @brief Computes the Euclidean distance between two 2D points.
 * @param a First point.
 * @param b Second point.
 * @return Distance |a - b|.
 */
float vec2_distance(Vec2 a, Vec2 b);

/**
 * @brief Returns the unit-length direction of a 2D vector.
 * @param v Input vector.
 * @return Normalized vector, or {0.0f, 0.0f} if |v| == 0 or v is non-finite.
 */
Vec2 vec2_normalize(Vec2 v);

/**
 * @brief Linearly interpolates between two 2D vectors.
 * @param a Start vector (t = 0).
 * @param b End vector (t = 1).
 * @param t Interpolation factor.
 * @return Interpolated vector a + (b - a) * t.
 */
Vec2 vec2_lerp(Vec2 a, Vec2 b, float t);

/**
 * @brief Checks whether all components of a 2D vector are finite.
 * @param v Input vector.
 * @return true if both x and y are finite, false otherwise.
 */
bool vec2_is_finite(Vec2 v);

/**
 * @brief Constructs a 3D vector from scalar components.
 * @param x X component.
 * @param y Y component.
 * @param z Z component.
 * @return Constructed Vec3 {x, y, z}.
 */
Vec3 vec3_create(float x, float y, float z);

/**
 * @brief Adds two 3D vectors.
 * @param a First vector.
 * @param b Second vector.
 * @return Component-wise sum a + b.
 */
Vec3 vec3_add(Vec3 a, Vec3 b);

/**
 * @brief Subtracts one 3D vector from another.
 * @param a Minuend vector.
 * @param b Subtrahend vector.
 * @return Component-wise difference a - b.
 */
Vec3 vec3_sub(Vec3 a, Vec3 b);

/**
 * @brief Scales a 3D vector by a scalar factor.
 * @param v Input vector.
 * @param s Scalar multiplier.
 * @return Scaled vector v * s.
 */
Vec3 vec3_scale(Vec3 v, float s);

/**
 * @brief Computes the dot product of two 3D vectors.
 * @param a First vector.
 * @param b Second vector.
 * @return Scalar dot product a.x*b.x + a.y*b.y + a.z*b.z.
 */
float vec3_dot(Vec3 a, Vec3 b);

/**
 * @brief Computes the cross product of two 3D vectors.
 * @param a First vector.
 * @param b Second vector.
 * @return Cross product a x b.
 */
Vec3 vec3_cross(Vec3 a, Vec3 b);

/**
 * @brief Computes the squared Euclidean length of a 3D vector.
 * @param v Input vector.
 * @return Squared length |v|^2.
 */
float vec3_length_sq(Vec3 v);

/**
 * @brief Computes the Euclidean length of a 3D vector.
 * @param v Input vector.
 * @return Length |v|.
 */
float vec3_length(Vec3 v);

/**
 * @brief Computes the Euclidean distance between two 3D points.
 * @param a First point.
 * @param b Second point.
 * @return Distance |a - b|.
 */
float vec3_distance(Vec3 a, Vec3 b);

/**
 * @brief Returns the unit-length direction of a 3D vector.
 * @param v Input vector.
 * @return Normalized vector, or {0.0f, 0.0f, 0.0f} if |v| == 0 or v is non-finite.
 */
Vec3 vec3_normalize(Vec3 v);

/**
 * @brief Linearly interpolates between two 3D vectors.
 * @param a Start vector (t = 0).
 * @param b End vector (t = 1).
 * @param t Interpolation factor.
 * @return Interpolated vector a + (b - a) * t.
 */
Vec3 vec3_lerp(Vec3 a, Vec3 b, float t);

/**
 * @brief Reflects a 3D vector across a surface normal.
 * @param v Incident vector.
 * @param normal Surface normal (normalized internally; if zero or non-finite, returns v).
 * @return Reflected vector v - 2 * dot(v, n) * n.
 */
Vec3 vec3_reflect(Vec3 v, Vec3 normal);

/**
 * @brief Checks whether all components of a 3D vector are finite.
 * @param v Input vector.
 * @return true if x, y, and z are all finite, false otherwise.
 */
bool vec3_is_finite(Vec3 v);

#endif /* DOUBLE_SLIT_MATH_VEC3_H */
