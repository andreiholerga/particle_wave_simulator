/**
 * @file validation.h
 * @brief Input parameter bounds checking and sanitization service (Layer 2 services).
 */

#ifndef DOUBLE_SLIT_SERVICES_VALIDATION_H
#define DOUBLE_SLIT_SERVICES_VALIDATION_H

#include "math/wave_math.h"
#include <stdbool.h>

/** @brief Minimum allowed wavelength in nanometers. */
#define SIM_MIN_WAVELENGTH_NM 200.0f
/** @brief Maximum allowed wavelength in nanometers. */
#define SIM_MAX_WAVELENGTH_NM 1200.0f

/** @brief Minimum allowed individual slit width in micrometers. */
#define SIM_MIN_SLIT_WIDTH_UM 2.0f
/** @brief Maximum allowed individual slit width in micrometers. */
#define SIM_MAX_SLIT_WIDTH_UM 200.0f

/** @brief Minimum allowed center-to-center slit separation in micrometers. */
#define SIM_MIN_SLIT_SEPARATION_UM 10.0f
/** @brief Maximum allowed center-to-center slit separation in micrometers. */
#define SIM_MAX_SLIT_SEPARATION_UM 1000.0f

/** @brief Minimum allowed slit-to-screen distance in meters. */
#define SIM_MIN_SCREEN_DISTANCE_M 0.2f
/** @brief Maximum allowed slit-to-screen distance in meters. */
#define SIM_MAX_SCREEN_DISTANCE_M 5.0f

/** @brief Minimum allowed particle emission rate in particles per second. */
#define SIM_MIN_EMISSION_RATE 1.0f
/** @brief Maximum allowed particle emission rate in particles per second. */
#define SIM_MAX_EMISSION_RATE 2000.0f

/**
 * @brief Simulation physics mode (mutually exclusive: wave OR particle).
 */
typedef enum {
    SIM_MODE_WAVE = 0,    /**< Continuous 2D wave PDE evolution and wave screen intensity only. */
    SIM_MODE_PARTICLE = 1 /**< Discrete particle emission and phosphor accumulation only. */
} SimDisplayMode;

/**
 * @brief Complete user-configurable simulation parameter set.
 */
typedef struct {
    float wavelength_nm;         /**< Light/electron de Broglie wavelength in nm. */
    float slit_width_um;         /**< Individual slit width in micrometers. */
    float slit_separation_um;    /**< Center-to-center slit separation in micrometers. */
    float screen_distance_m;     /**< Distance from slit barrier to detector screen in meters. */
    float emission_rate;         /**< Particle emission rate in particles/sec. */
    WaveSlitMode slit_mode;      /**< Single-slit, double-slit, or which-way observer mode. */
    SimDisplayMode display_mode; /**< Mutually exclusive wave or particle simulation mode. */
} SimParams;

/**
 * @brief Machine-readable validation error codes.
 */
typedef enum {
    VAL_OK = 0,                     /**< All checked parameters are valid. */
    VAL_ERR_NULL_INPUT,             /**< Null parameter pointer supplied. */
    VAL_ERR_NON_FINITE,             /**< NaN or Inf detected in a numeric parameter. */
    VAL_ERR_WAVELENGTH_RANGE,       /**< Wavelength outside [200, 1200] nm. */
    VAL_ERR_SLIT_WIDTH_RANGE,       /**< Slit width outside [2, 200] um. */
    VAL_ERR_SLIT_SEPARATION_RANGE,  /**< Slit separation outside [10, 1000] um. */
    VAL_ERR_SLITS_OVERLAP,          /**< Double-slit separation <= slit width. */
    VAL_ERR_SCREEN_DISTANCE_RANGE,  /**< Screen distance outside [0.2, 5.0] m. */
    VAL_ERR_EMISSION_RATE_RANGE,    /**< Emission rate outside [1, 2000] /s. */
    VAL_ERR_SLIT_MODE_INVALID,      /**< Unrecognized WaveSlitMode enum value. */
    VAL_ERR_DISPLAY_MODE_INVALID    /**< Unrecognized SimDisplayMode enum value. */
} ValidationCode;

/**
 * @brief Validation outcome containing status flag, error code, and UI-ready message.
 */
typedef struct {
    bool valid;            /**< true if valid, false if any check failed. */
    ValidationCode code;   /**< Specific validation code. */
    char message[128];     /**< Human-readable explanation suitable for GUI banners. */
} ValidationResult;

/**
 * @brief Checks whether a float scalar is finite (neither NaN nor +/-Inf).
 * @param value Scalar to test.
 * @return true if finite, false otherwise.
 */
bool validation_is_finite(float value);

/**
 * @brief Returns a physically well-behaved default SimParams configuration.
 * @return Default SimParams struct.
 */
SimParams validation_default_params(void);

/**
 * @brief Validates wavelength in nanometers against [SIM_MIN_WAVELENGTH_NM, SIM_MAX_WAVELENGTH_NM].
 * @param wavelength_nm Wavelength in nm.
 * @return ValidationResult describing success or the exact failure reason.
 */
ValidationResult validation_check_wavelength(float wavelength_nm);

/**
 * @brief Validates slit width, slit separation, slit mode, and non-overlapping slit constraint.
 * @param slit_width_um Slit opening width in micrometers.
 * @param slit_separation_um Center-to-center slit separation in micrometers.
 * @param slit_mode Slit mode enum (single-slit, double-slit, or which-way).
 * @return ValidationResult describing success or the exact failure reason.
 */
ValidationResult validation_check_slit_geometry(float slit_width_um,
                                                float slit_separation_um,
                                                WaveSlitMode slit_mode);

/**
 * @brief Validates barrier-to-screen distance in meters.
 * @param screen_distance_m Distance in meters.
 * @return ValidationResult describing success or the exact failure reason.
 */
ValidationResult validation_check_screen_distance(float screen_distance_m);

/**
 * @brief Validates particle emission rate in particles per second.
 * @param emission_rate Emission rate in particles/sec.
 * @return ValidationResult describing success or the exact failure reason.
 */
ValidationResult validation_check_emission_rate(float emission_rate);

/**
 * @brief Validates an entire SimParams structure without crashing on NULL or malformed values.
 * @param params Pointer to simulation parameters.
 * @return ValidationResult for the first failing field, or VAL_OK if all fields are valid.
 */
ValidationResult validation_check_params(const SimParams *params);

/**
 * @brief Sanitizes and clamps arbitrary/corrupted SimParams into guaranteed safe bounds.
 * @param params Pointer to input parameters (if NULL, returns validation_default_params()).
 * @return Validated SimParams guaranteed to pass validation_check_params().
 */
SimParams validation_clamp_params(const SimParams *params);

#endif /* DOUBLE_SLIT_SERVICES_VALIDATION_H */
