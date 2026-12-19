/**
 * @file wave_math.c
 * @brief Implementation of 1D/2D wave helpers and Fraunhofer analytical intensity models.
 */

#include "math/wave_math.h"
#include <math.h>

/** @brief Mathematical constant pi in single precision for wave optics formulas. */
#define WAVE_PI 3.14159265358979323846f

static bool is_finite_f(float x) {
    return (x - x) == 0.0f;
}

static bool is_positive_finite(float x) {
    return is_finite_f(x) && x > 0.0f;
}

static float sin_theta_at(float y, float screen_distance) {
    float r = hypotf(y, screen_distance);
    return y / r;
}

float wave_sinc(float x) {
    if (!is_finite_f(x)) {
        return 0.0f;
    }
    float ax = fabsf(x);
    if (ax < 1e-4f) {
        return 1.0f - (x * x) / 6.0f;
    }
    return sinf(x) / x;
}

float wave_fraunhofer_single_slit(float y,
                                  float wavelength,
                                  float slit_width,
                                  float screen_distance) {
    if (!is_finite_f(y) ||
        !is_positive_finite(wavelength) ||
        !is_positive_finite(slit_width) ||
        !is_positive_finite(screen_distance)) {
        return 0.0f;
    }
    float sin_theta = sin_theta_at(y, screen_distance);
    float beta = (WAVE_PI * slit_width * sin_theta) / wavelength;
    float s = wave_sinc(beta);
    return s * s;
}

float wave_fraunhofer_double_slit(float y,
                                  float wavelength,
                                  float slit_width,
                                  float slit_separation,
                                  float screen_distance) {
    if (!is_finite_f(y) ||
        !is_positive_finite(wavelength) ||
        !is_positive_finite(slit_width) ||
        !is_positive_finite(slit_separation) ||
        !is_positive_finite(screen_distance)) {
        return 0.0f;
    }
    float sin_theta = sin_theta_at(y, screen_distance);
    float beta = (WAVE_PI * slit_width * sin_theta) / wavelength;
    float delta = (WAVE_PI * slit_separation * sin_theta) / wavelength;
    float env = wave_sinc(beta);
    float interf = cosf(delta);
    return env * env * interf * interf;
}

float wave_fraunhofer_which_way(float y,
                                float wavelength,
                                float slit_width,
                                float slit_separation,
                                float screen_distance) {
    if (!is_finite_f(y) ||
        !is_positive_finite(wavelength) ||
        !is_positive_finite(slit_width) ||
        !is_positive_finite(slit_separation) ||
        !is_positive_finite(screen_distance)) {
        return 0.0f;
    }
    float half_d = 0.5f * slit_separation;
    float i_upper = wave_fraunhofer_single_slit(y - half_d, wavelength, slit_width, screen_distance);
    float i_lower = wave_fraunhofer_single_slit(y + half_d, wavelength, slit_width, screen_distance);
    return 0.5f * (i_upper + i_lower);
}

float wave_fringe_spacing(float wavelength, float slit_separation, float screen_distance) {
    if (!is_positive_finite(wavelength) ||
        !is_positive_finite(slit_separation) ||
        !is_positive_finite(screen_distance)) {
        return 0.0f;
    }
    return (wavelength * screen_distance) / slit_separation;
}

Complex wave_plane_1d(float x, float t, float wavenumber, float omega, float amplitude) {
    if (!is_finite_f(x) ||
        !is_finite_f(t) ||
        !is_finite_f(wavenumber) ||
        !is_finite_f(omega) ||
        !is_finite_f(amplitude)) {
        return (Complex){0.0f, 0.0f};
    }
    float phase = wavenumber * x - omega * t;
    return (Complex){
        amplitude * cosf(phase),
        amplitude * sinf(phase)
    };
}

Complex wave_circular_2d(Vec2 pos,
                         Vec2 source,
                         float t,
                         float wavenumber,
                         float omega,
                         float amplitude) {
    if (!vec2_is_finite(pos) ||
        !vec2_is_finite(source) ||
        !is_finite_f(t) ||
        !is_finite_f(wavenumber) ||
        !is_finite_f(omega) ||
        !is_finite_f(amplitude)) {
        return (Complex){0.0f, 0.0f};
    }
    float r = vec2_distance(pos, source);
    float atten = amplitude / sqrtf(1.0f + r);
    return wave_plane_1d(r, t, wavenumber, omega, atten);
}

bool wave_sample_fraunhofer_profile(float *out_intensities,
                                    size_t count,
                                    float y_min,
                                    float y_max,
                                    float wavelength,
                                    float slit_width,
                                    float slit_separation,
                                    float screen_distance,
                                    WaveSlitMode mode) {
    if (out_intensities == NULL || count == 0) {
        return false;
    }
    if (!is_finite_f(y_min) || !is_finite_f(y_max) || y_min >= y_max) {
        return false;
    }
    if (!is_positive_finite(wavelength) ||
        !is_positive_finite(slit_width) ||
        !is_positive_finite(screen_distance)) {
        return false;
    }
    if (mode != WAVE_MODE_SINGLE_SLIT && !is_positive_finite(slit_separation)) {
        return false;
    }
    if (mode != WAVE_MODE_SINGLE_SLIT &&
        mode != WAVE_MODE_DOUBLE_SLIT &&
        mode != WAVE_MODE_WHICH_WAY) {
        return false;
    }

    for (size_t i = 0; i < count; ++i) {
        float y = (count == 1)
            ? 0.5f * (y_min + y_max)
            : y_min + ((y_max - y_min) * (float)i) / (float)(count - 1);
        if (mode == WAVE_MODE_SINGLE_SLIT) {
            out_intensities[i] = wave_fraunhofer_single_slit(
                y, wavelength, slit_width, screen_distance);
        } else if (mode == WAVE_MODE_DOUBLE_SLIT) {
            out_intensities[i] = wave_fraunhofer_double_slit(
                y, wavelength, slit_width, slit_separation, screen_distance);
        } else {
            out_intensities[i] = wave_fraunhofer_which_way(
                y, wavelength, slit_width, slit_separation, screen_distance);
        }
    }
    return true;
}
