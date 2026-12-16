/**
 * @file sampler.h
 * @brief Seedable SplitMix64 PRNG and inverse-CDF Monte Carlo sampler (Layer 1 math library).
 */

#ifndef DOUBLE_SLIT_MATH_SAMPLER_H
#define DOUBLE_SLIT_MATH_SAMPLER_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/**
 * @brief Deterministic 64-bit pseudo-random number generator state.
 */
typedef struct {
    uint64_t state; /**< Internal 64-bit PRNG state. */
} SamplerRng;

/**
 * @brief Normalized piecewise-constant cumulative distribution function over [y_min, y_max].
 */
typedef struct {
    size_t count; /**< Number of histogram/density bins. */
    float y_min;  /**< Lower spatial bound of the sampled domain. */
    float y_max;  /**< Upper spatial bound of the sampled domain. */
    float *cdf;   /**< Monotonic non-decreasing cumulative probabilities ending at 1.0f. */
} SamplerCdf;

/**
 * @brief Initializes or resets a PRNG with a deterministic 64-bit seed.
 * @param rng Pointer to PRNG state (safe no-op if NULL).
 * @param seed Arbitrary 64-bit seed value (including 0).
 */
void sampler_rng_seed(SamplerRng *rng, uint64_t seed);

/**
 * @brief Advances the PRNG and returns the next 64-bit unsigned integer.
 * @param rng Pointer to PRNG state.
 * @return Pseudo-random 64-bit integer, or 0 if rng is NULL.
 */
uint64_t sampler_rng_next_u64(SamplerRng *rng);

/**
 * @brief Advances the PRNG and returns a uniform float in [0.0f, 1.0f).
 * @param rng Pointer to PRNG state.
 * @return Uniform sample in [0.0f, 1.0f), or 0.0f if rng is NULL.
 */
float sampler_rng_next_f32(SamplerRng *rng);

/**
 * @brief Samples a uniform float in [min_val, max_val).
 * @param rng Pointer to PRNG state.
 * @param min_val Finite lower bound.
 * @param max_val Finite upper bound (must satisfy min_val <= max_val).
 * @return Uniform sample in [min_val, max_val), or 0.0f if inputs are invalid.
 */
float sampler_rng_range(SamplerRng *rng, float min_val, float max_val);

/**
 * @brief Builds a normalized inverse-CDF sampler from non-negative finite bin weights.
 * @param weights Array of non-negative finite weights of length count (total sum must be > 0).
 * @param count Number of bins (must be > 0).
 * @param y_min Finite domain minimum (must satisfy y_min < y_max).
 * @param y_max Finite domain maximum (must satisfy y_min < y_max).
 * @return Initialized SamplerCdf, or {0, 0.0f, 0.0f, NULL} if invalid or allocation fails.
 */
SamplerCdf sampler_cdf_create(const float *weights, size_t count, float y_min, float y_max);

/**
 * @brief Frees a SamplerCdf buffer and resets its fields to zero/NULL.
 * @param cdf Pointer to SamplerCdf to destroy (safe if NULL).
 */
void sampler_cdf_destroy(SamplerCdf *cdf);

/**
 * @brief Checks whether a SamplerCdf holds valid domain bounds and buffer.
 * @param cdf Pointer to SamplerCdf to validate.
 * @return true if valid, false otherwise.
 */
bool sampler_cdf_is_valid(const SamplerCdf *cdf);

/**
 * @brief Inverts the CDF at quantile u in [0, 1] to obtain the matching bin index.
 * @param cdf Pointer to a valid SamplerCdf.
 * @param u Finite quantile in [0.0f, 1.0f] (clamped if outside [0, 1]).
 * @param out_index Output pointer receiving the selected bin index.
 * @return true if inversion succeeded, false if cdf/out_index is invalid or u is non-finite.
 */
bool sampler_cdf_invert_index(const SamplerCdf *cdf, float u, size_t *out_index);

/**
 * @brief Inverts the CDF at quantile u in [0, 1] to obtain a continuous position in [y_min, y_max].
 * @param cdf Pointer to a valid SamplerCdf.
 * @param u Finite quantile in [0.0f, 1.0f] (clamped if outside [0, 1]).
 * @param out_y Output pointer receiving the interpolated spatial coordinate.
 * @return true if inversion succeeded, false if inputs are invalid or CDF bin span is degenerate.
 */
bool sampler_cdf_invert_position(const SamplerCdf *cdf, float u, float *out_y);

/**
 * @brief Draws a random bin index distributed according to the CDF weights.
 * @param cdf Pointer to a valid SamplerCdf.
 * @param rng Pointer to an initialized SamplerRng.
 * @param out_index Output pointer receiving the sampled bin index.
 * @return true if sampling succeeded, false if any pointer is invalid.
 */
bool sampler_cdf_sample_index(const SamplerCdf *cdf, SamplerRng *rng, size_t *out_index);

/**
 * @brief Draws a random continuous coordinate distributed according to the CDF density.
 * @param cdf Pointer to a valid SamplerCdf.
 * @param rng Pointer to an initialized SamplerRng.
 * @param out_y Output pointer receiving the sampled spatial coordinate.
 * @return true if sampling succeeded, false if any pointer is invalid.
 */
bool sampler_cdf_sample_position(const SamplerCdf *cdf, SamplerRng *rng, float *out_y);

#endif /* DOUBLE_SLIT_MATH_SAMPLER_H */
