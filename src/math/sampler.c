/**
 * @file sampler.c
 * @brief Implementation of deterministic SplitMix64 PRNG and inverse-CDF Monte Carlo sampler.
 */

#include "math/sampler.h"
#include <stdlib.h>

static bool is_finite_f(float x) {
    return (x - x) == 0.0f;
}

void sampler_rng_seed(SamplerRng *rng, uint64_t seed) {
    if (rng == NULL) {
        return;
    }
    rng->state = seed;
}

uint64_t sampler_rng_next_u64(SamplerRng *rng) {
    if (rng == NULL) {
        return 0ULL;
    }
    rng->state += 0x9e3779b97f4a7c15ULL;
    uint64_t z = rng->state;
    z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ULL;
    z = (z ^ (z >> 27)) * 0x94d049bb133111ebULL;
    return z ^ (z >> 31);
}

float sampler_rng_next_f32(SamplerRng *rng) {
    if (rng == NULL) {
        return 0.0f;
    }
    /* Top 24 bits give exact IEEE-754 float uniform values in [0, 1). */
    uint32_t top24 = (uint32_t)(sampler_rng_next_u64(rng) >> 40);
    return (float)top24 * (1.0f / 16777216.0f);
}

float sampler_rng_range(SamplerRng *rng, float min_val, float max_val) {
    if (rng == NULL || !is_finite_f(min_val) || !is_finite_f(max_val) || min_val > max_val) {
        return 0.0f;
    }
    float u = sampler_rng_next_f32(rng);
    return min_val + u * (max_val - min_val);
}

SamplerCdf sampler_cdf_create(const float *weights, size_t count, float y_min, float y_max) {
    SamplerCdf out = {0, 0.0f, 0.0f, NULL};
    if (weights == NULL || count == 0 || count > SIZE_MAX / sizeof(float)) {
        return out;
    }
    if (!is_finite_f(y_min) || !is_finite_f(y_max) || y_min >= y_max) {
        return out;
    }

    float *buf = (float *)malloc(count * sizeof(float));
    if (buf == NULL) {
        return out;
    }

    double total = 0.0;
    for (size_t i = 0; i < count; ++i) {
        if (!is_finite_f(weights[i]) || weights[i] < 0.0f) {
            free(buf);
            return out;
        }
        total += (double)weights[i];
        buf[i] = (float)total;
    }
    if (total <= 0.0) {
        free(buf);
        return out;
    }

    for (size_t i = 0; i < count; ++i) {
        buf[i] = (float)((double)buf[i] / total);
    }
    buf[count - 1] = 1.0f;

    out.count = count;
    out.y_min = y_min;
    out.y_max = y_max;
    out.cdf = buf;
    return out;
}

void sampler_cdf_destroy(SamplerCdf *cdf) {
    if (cdf == NULL) {
        return;
    }
    free(cdf->cdf);
    cdf->cdf = NULL;
    cdf->count = 0;
    cdf->y_min = 0.0f;
    cdf->y_max = 0.0f;
}

bool sampler_cdf_is_valid(const SamplerCdf *cdf) {
    return cdf != NULL &&
           cdf->cdf != NULL &&
           cdf->count > 0 &&
           is_finite_f(cdf->y_min) &&
           is_finite_f(cdf->y_max) &&
           cdf->y_min < cdf->y_max;
}

static float clamp_unit(float u) {
    if (u <= 0.0f) {
        return 0.0f;
    }
    if (u >= 1.0f) {
        return 1.0f;
    }
    return u;
}

bool sampler_cdf_invert_index(const SamplerCdf *cdf, float u, size_t *out_index) {
    if (!sampler_cdf_is_valid(cdf) || out_index == NULL || !is_finite_f(u)) {
        return false;
    }
    float q = clamp_unit(u);
    size_t lo = 0;
    size_t hi = cdf->count - 1;

    if (q >= 1.0f) {
        while (lo < hi) {
            size_t mid = lo + (hi - lo) / 2;
            if (cdf->cdf[mid] < 1.0f) {
                lo = mid + 1;
            } else {
                hi = mid;
            }
        }
        *out_index = lo;
        return true;
    }

    while (lo < hi) {
        size_t mid = lo + (hi - lo) / 2;
        if (cdf->cdf[mid] <= q) {
            lo = mid + 1;
        } else {
            hi = mid;
        }
    }
    *out_index = lo;
    return true;
}

bool sampler_cdf_invert_position(const SamplerCdf *cdf, float u, float *out_y) {
    size_t idx = 0;
    if (out_y == NULL || !sampler_cdf_invert_index(cdf, u, &idx)) {
        return false;
    }
    float q = clamp_unit(u);
    float prev = (idx == 0) ? 0.0f : cdf->cdf[idx - 1];
    float span = cdf->cdf[idx] - prev;
    if (span <= 0.0f) {
        return false;
    }
    float local_t = (q - prev) / span;
    float bin_width = (cdf->y_max - cdf->y_min) / (float)cdf->count;
    float bin_start = cdf->y_min + (float)idx * bin_width;
    *out_y = bin_start + local_t * bin_width;
    return true;
}

bool sampler_cdf_sample_index(const SamplerCdf *cdf, SamplerRng *rng, size_t *out_index) {
    if (rng == NULL) {
        return false;
    }
    return sampler_cdf_invert_index(cdf, sampler_rng_next_f32(rng), out_index);
}

bool sampler_cdf_sample_position(const SamplerCdf *cdf, SamplerRng *rng, float *out_y) {
    if (rng == NULL) {
        return false;
    }
    return sampler_cdf_invert_position(cdf, sampler_rng_next_f32(rng), out_y);
}
