/**
 * @file wave_math.h
 * @brief 1D/2D wave helpers and Fraunhofer analytical diffraction intensity (Layer 1 math library).
 */

#ifndef DOUBLE_SLIT_MATH_WAVE_MATH_H
#define DOUBLE_SLIT_MATH_WAVE_MATH_H

#include "math/complex.h"
#include "math/vec3.h"
#include <stdbool.h>
#include <stddef.h>

/**
 * @brief Analytical diffraction pattern mode selector.
 */
typedef enum {
    WAVE_MODE_SINGLE_SLIT = 0, /**< Single-slit Fraunhofer diffraction envelope. */
    WAVE_MODE_DOUBLE_SLIT = 1, /**< Coherent double-slit Fraunhofer interference pattern. */
    WAVE_MODE_WHICH_WAY   = 2  /**< Incoherent sum of two slits (which-way observer collapse). */
} WaveSlitMode;

/**
 * @brief Evaluates the unnormalized sinc function sin(x) / x with removable singularity at 0.
 * @param x Input angle in radians.
 * @return sin(x)/x (1.0f at x = 0), or 0.0f if x is non-finite.
 */
float wave_sinc(float x);

/**
 * @brief Computes normalized Fraunhofer single-slit diffraction intensity at screen coordinate y.
 * @param y Transverse position on the detector screen.
 * @param wavelength Wavelength lambda (> 0).
 * @param slit_width Slit opening width a (> 0).
 * @param screen_distance Distance from slit plane to screen L (> 0).
 * @return Normalized intensity in [0, 1], or 0.0f if any input is invalid.
 */
float wave_fraunhofer_single_slit(float y,
                                  float wavelength,
                                  float slit_width,
                                  float screen_distance);

/**
 * @brief Computes normalized Fraunhofer double-slit interference intensity at screen coordinate y.
 * @param y Transverse position on the detector screen.
 * @param wavelength Wavelength lambda (> 0).
 * @param slit_width Individual slit width a (> 0).
 * @param slit_separation Center-to-center slit separation d (> 0).
 * @param screen_distance Distance from slit plane to screen L (> 0).
 * @return Normalized intensity in [0, 1], or 0.0f if any input is invalid.
 */
float wave_fraunhofer_double_slit(float y,
                                  float wavelength,
                                  float slit_width,
                                  float slit_separation,
                                  float screen_distance);

/**
 * @brief Computes incoherent which-way collapsed intensity (sum of two displaced single slits).
 * @param y Transverse position on the detector screen.
 * @param wavelength Wavelength lambda (> 0).
 * @param slit_width Individual slit width a (> 0).
 * @param slit_separation Center-to-center slit separation d (> 0).
 * @param screen_distance Distance from slit plane to screen L (> 0).
 * @return Normalized intensity in [0, 1], or 0.0f if any input is invalid.
 */
float wave_fraunhofer_which_way(float y,
                                float wavelength,
                                float slit_width,
                                float slit_separation,
                                float screen_distance);

/**
 * @brief Computes small-angle double-slit fringe spacing delta_y = (lambda * L) / d.
 * @param wavelength Wavelength lambda (> 0).
 * @param slit_separation Slit separation d (> 0).
 * @param screen_distance Screen distance L (> 0).
 * @return Fringe spacing delta_y, or 0.0f if any input is invalid.
 */
float wave_fringe_spacing(float wavelength, float slit_separation, float screen_distance);

/**
 * @brief Evaluates a 1D complex harmonic plane wave A * exp(i * (k*x - omega*t)).
 * @param x Spatial coordinate.
 * @param t Time coordinate.
 * @param wavenumber Spatial angular frequency k = 2*pi / lambda.
 * @param omega Angular frequency.
 * @param amplitude Wave amplitude.
 * @return Complex wave value, or {0.0f, 0.0f} if any argument is non-finite.
 */
Complex wave_plane_1d(float x, float t, float wavenumber, float omega, float amplitude);

/**
 * @brief Evaluates a 2D circular wave from a point source with bounded 1/sqrt(1 + r) decay.
 * @param pos Evaluation position.
 * @param source Point source position.
 * @param t Time coordinate.
 * @param wavenumber Spatial angular frequency k.
 * @param omega Angular frequency.
 * @param amplitude Source amplitude.
 * @return Complex wave value, or {0.0f, 0.0f} if any argument is non-finite.
 */
Complex wave_circular_2d(Vec2 pos,
                         Vec2 source,
                         float t,
                         float wavenumber,
                         float omega,
                         float amplitude);

/**
 * @brief Samples an analytical diffraction intensity profile uniformly over [y_min, y_max].
 * @param out_intensities Output array of length count.
 * @param count Number of samples (> 0).
 * @param y_min Minimum screen coordinate (finite, y_min < y_max).
 * @param y_max Maximum screen coordinate (finite, y_min < y_max).
 * @param wavelength Wavelength lambda (> 0).
 * @param slit_width Slit width a (> 0).
 * @param slit_separation Slit separation d (> 0, required for double-slit and which-way modes).
 * @param screen_distance Screen distance L (> 0).
 * @param mode Diffraction mode selector (WaveSlitMode).
 * @return true if sampling succeeded, false if any input is invalid.
 */
bool wave_sample_fraunhofer_profile(float *out_intensities,
                                    size_t count,
                                    float y_min,
                                    float y_max,
                                    float wavelength,
                                    float slit_width,
                                    float slit_separation,
                                    float screen_distance,
                                    WaveSlitMode mode);

#endif /* DOUBLE_SLIT_MATH_WAVE_MATH_H */
