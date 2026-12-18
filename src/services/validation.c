/**
 * @file validation.c
 * @brief Implementation of Layer 2 simulation input validation and sanitization.
 */

#include "services/validation.h"
#include <stdio.h>

static ValidationResult make_result(bool valid, ValidationCode code, const char *msg) {
    ValidationResult res;
    res.valid = valid;
    res.code = code;
    snprintf(res.message, sizeof(res.message), "%s", msg);
    return res;
}

static ValidationResult check_bounded_float(float val,
                                            float min_val,
                                            float max_val,
                                            ValidationCode range_code,
                                            const char *name) {
    if (!validation_is_finite(val)) {
        char buf[128];
        snprintf(buf, sizeof(buf), "%s must be a finite number.", name);
        return make_result(false, VAL_ERR_NON_FINITE, buf);
    }
    if (val < min_val || val > max_val) {
        char buf[128];
        snprintf(buf, sizeof(buf), "%s must be between %.2f and %.2f.", name, min_val, max_val);
        return make_result(false, range_code, buf);
    }
    return make_result(true, VAL_OK, "OK");
}

static float clamp_finite(float val, float fallback, float min_val, float max_val) {
    if (!validation_is_finite(val)) {
        return fallback;
    }
    if (val < min_val) {
        return min_val;
    }
    if (val > max_val) {
        return max_val;
    }
    return val;
}

static bool is_valid_slit_mode(WaveSlitMode mode) {
    return mode == WAVE_MODE_SINGLE_SLIT ||
           mode == WAVE_MODE_DOUBLE_SLIT ||
           mode == WAVE_MODE_WHICH_WAY;
}

static bool is_valid_display_mode(SimDisplayMode mode) {
    return mode == SIM_MODE_WAVE ||
           mode == SIM_MODE_PARTICLE ||
           mode == SIM_MODE_HYBRID;
}

bool validation_is_finite(float value) {
    return (value - value) == 0.0f;
}

SimParams validation_default_params(void) {
    SimParams defaults;
    defaults.wavelength_nm = 550.0f;
    defaults.slit_width_um = 20.0f;
    defaults.slit_separation_um = 100.0f;
    defaults.screen_distance_m = 1.5f;
    defaults.emission_rate = 120.0f;
    defaults.slit_mode = WAVE_MODE_DOUBLE_SLIT;
    defaults.display_mode = SIM_MODE_HYBRID;
    return defaults;
}

ValidationResult validation_check_wavelength(float wavelength_nm) {
    return check_bounded_float(wavelength_nm,
                               SIM_MIN_WAVELENGTH_NM,
                               SIM_MAX_WAVELENGTH_NM,
                               VAL_ERR_WAVELENGTH_RANGE,
                               "Wavelength (nm)");
}

ValidationResult validation_check_slit_geometry(float slit_width_um,
                                                float slit_separation_um,
                                                WaveSlitMode slit_mode) {
    if (!is_valid_slit_mode(slit_mode)) {
        return make_result(false, VAL_ERR_SLIT_MODE_INVALID, "Invalid slit mode selected.");
    }
    ValidationResult width_res = check_bounded_float(slit_width_um,
                                                     SIM_MIN_SLIT_WIDTH_UM,
                                                     SIM_MAX_SLIT_WIDTH_UM,
                                                     VAL_ERR_SLIT_WIDTH_RANGE,
                                                     "Slit width (um)");
    if (!width_res.valid) {
        return width_res;
    }
    ValidationResult sep_res = check_bounded_float(slit_separation_um,
                                                   SIM_MIN_SLIT_SEPARATION_UM,
                                                   SIM_MAX_SLIT_SEPARATION_UM,
                                                   VAL_ERR_SLIT_SEPARATION_RANGE,
                                                   "Slit separation (um)");
    if (!sep_res.valid) {
        return sep_res;
    }
    if (slit_mode != WAVE_MODE_SINGLE_SLIT && slit_separation_um <= slit_width_um) {
        return make_result(false,
                           VAL_ERR_SLITS_OVERLAP,
                           "Slit separation must exceed slit width so slits do not overlap.");
    }
    return make_result(true, VAL_OK, "OK");
}

ValidationResult validation_check_screen_distance(float screen_distance_m) {
    return check_bounded_float(screen_distance_m,
                               SIM_MIN_SCREEN_DISTANCE_M,
                               SIM_MAX_SCREEN_DISTANCE_M,
                               VAL_ERR_SCREEN_DISTANCE_RANGE,
                               "Screen distance (m)");
}

ValidationResult validation_check_emission_rate(float emission_rate) {
    return check_bounded_float(emission_rate,
                               SIM_MIN_EMISSION_RATE,
                               SIM_MAX_EMISSION_RATE,
                               VAL_ERR_EMISSION_RATE_RANGE,
                               "Emission rate (/s)");
}

ValidationResult validation_check_params(const SimParams *params) {
    if (params == NULL) {
        return make_result(false, VAL_ERR_NULL_INPUT, "Simulation parameters pointer is NULL.");
    }
    ValidationResult res = validation_check_wavelength(params->wavelength_nm);
    if (!res.valid) {
        return res;
    }
    res = validation_check_slit_geometry(
        params->slit_width_um, params->slit_separation_um, params->slit_mode);
    if (!res.valid) {
        return res;
    }
    res = validation_check_screen_distance(params->screen_distance_m);
    if (!res.valid) {
        return res;
    }
    res = validation_check_emission_rate(params->emission_rate);
    if (!res.valid) {
        return res;
    }
    if (!is_valid_display_mode(params->display_mode)) {
        return make_result(false, VAL_ERR_DISPLAY_MODE_INVALID, "Invalid display mode selected.");
    }
    return make_result(true, VAL_OK, "Parameters valid.");
}

SimParams validation_clamp_params(const SimParams *params) {
    SimParams defaults = validation_default_params();
    if (params == NULL) {
        return defaults;
    }

    SimParams out;
    out.wavelength_nm = clamp_finite(
        params->wavelength_nm, defaults.wavelength_nm, SIM_MIN_WAVELENGTH_NM, SIM_MAX_WAVELENGTH_NM);
    out.slit_width_um = clamp_finite(
        params->slit_width_um, defaults.slit_width_um, SIM_MIN_SLIT_WIDTH_UM, SIM_MAX_SLIT_WIDTH_UM);
    out.slit_separation_um = clamp_finite(params->slit_separation_um,
                                          defaults.slit_separation_um,
                                          SIM_MIN_SLIT_SEPARATION_UM,
                                          SIM_MAX_SLIT_SEPARATION_UM);
    out.screen_distance_m = clamp_finite(params->screen_distance_m,
                                         defaults.screen_distance_m,
                                         SIM_MIN_SCREEN_DISTANCE_M,
                                         SIM_MAX_SCREEN_DISTANCE_M);
    out.emission_rate = clamp_finite(
        params->emission_rate, defaults.emission_rate, SIM_MIN_EMISSION_RATE, SIM_MAX_EMISSION_RATE);

    out.slit_mode = is_valid_slit_mode(params->slit_mode)
        ? params->slit_mode
        : defaults.slit_mode;
    out.display_mode = is_valid_display_mode(params->display_mode)
        ? params->display_mode
        : defaults.display_mode;

    if (out.slit_mode != WAVE_MODE_SINGLE_SLIT && out.slit_separation_um <= out.slit_width_um) {
        out.slit_separation_um = out.slit_width_um + 1.0f;
    }
    return out;
}
