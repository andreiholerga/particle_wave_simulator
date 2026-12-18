/**
 * @file detector_screen.c
 * @brief Implementation of Layer 2 detector screen histogram and hit accumulator.
 */

#include "services/detector_screen.h"
#include "services/validation.h"
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

DetectorScreen detector_screen_create(size_t bin_count,
                                      float y_min,
                                      float y_max,
                                      size_t max_hits) {
    DetectorScreen screen;
    memset(&screen, 0, sizeof(screen));

    if (bin_count == 0 || max_hits == 0) {
        return screen;
    }
    if (!validation_is_finite(y_min) || !validation_is_finite(y_max) || y_min >= y_max) {
        return screen;
    }
    if (bin_count > SIZE_MAX / sizeof(size_t) || max_hits > SIZE_MAX / sizeof(DetectorHit)) {
        return screen;
    }
    size_t bin_bytes = bin_count * sizeof(size_t);
    size_t hit_bytes = max_hits * sizeof(DetectorHit);
    if (bin_bytes > SIZE_MAX - hit_bytes) {
        return screen;
    }

    void *arena = calloc(1, bin_bytes + hit_bytes);
    if (arena == NULL) {
        return screen;
    }

    screen.bin_count = bin_count;
    screen.y_min = y_min;
    screen.y_max = y_max;
    screen.bins = (size_t *)arena;
    screen.max_hits = max_hits;
    screen.hits = (DetectorHit *)((char *)arena + bin_bytes);
    return screen;
}

void detector_screen_destroy(DetectorScreen *screen) {
    if (screen == NULL) {
        return;
    }
    free(screen->bins);
    memset(screen, 0, sizeof(*screen));
}

bool detector_screen_is_valid(const DetectorScreen *screen) {
    return screen != NULL &&
           screen->bin_count > 0 &&
           screen->max_hits > 0 &&
           screen->bins != NULL &&
           screen->hits != NULL &&
           validation_is_finite(screen->y_min) &&
           validation_is_finite(screen->y_max) &&
           screen->y_min < screen->y_max;
}

void detector_screen_reset(DetectorScreen *screen) {
    if (!detector_screen_is_valid(screen)) {
        return;
    }
    memset(screen->bins, 0, screen->bin_count * sizeof(size_t));
    memset(screen->hits, 0, screen->max_hits * sizeof(DetectorHit));
    screen->total_hits = 0;
    screen->max_bin_count = 0;
    screen->hit_head = 0;
    screen->hit_count = 0;
}

bool detector_screen_record_hit(DetectorScreen *screen, float y, float z) {
    if (!detector_screen_is_valid(screen) ||
        !validation_is_finite(y) ||
        !validation_is_finite(z)) {
        return false;
    }
    if (y < screen->y_min || y > screen->y_max) {
        return false;
    }

    float norm = (y - screen->y_min) / (screen->y_max - screen->y_min);
    size_t bin = (size_t)(norm * (float)screen->bin_count);
    if (bin >= screen->bin_count) {
        bin = screen->bin_count - 1;
    }

    screen->bins[bin] += 1;
    if (screen->bins[bin] > screen->max_bin_count) {
        screen->max_bin_count = screen->bins[bin];
    }
    screen->total_hits += 1;

    screen->hits[screen->hit_head] = (DetectorHit){y, z, 0.0f};
    screen->hit_head = (screen->hit_head + 1) % screen->max_hits;
    if (screen->hit_count < screen->max_hits) {
        screen->hit_count += 1;
    }
    return true;
}

void detector_screen_tick_hits(DetectorScreen *screen, float dt) {
    if (!detector_screen_is_valid(screen) || !validation_is_finite(dt) || dt <= 0.0f) {
        return;
    }
    for (size_t i = 0; i < screen->hit_count; ++i) {
        screen->hits[i].age_sec += dt;
    }
}

bool detector_screen_normalized_histogram(const DetectorScreen *screen,
                                          float *out_norm,
                                          size_t out_len) {
    if (!detector_screen_is_valid(screen) ||
        out_norm == NULL ||
        out_len != screen->bin_count) {
        return false;
    }
    if (screen->max_bin_count == 0) {
        memset(out_norm, 0, out_len * sizeof(float));
        return true;
    }
    float inv_max = 1.0f / (float)screen->max_bin_count;
    for (size_t i = 0; i < screen->bin_count; ++i) {
        out_norm[i] = (float)screen->bins[i] * inv_max;
    }
    return true;
}

float detector_screen_fringe_contrast(const DetectorScreen *screen) {
    if (!detector_screen_is_valid(screen) || screen->total_hits == 0) {
        return 0.0f;
    }
    size_t start = (screen->bin_count >= 3) ? (screen->bin_count / 3) : 0;
    size_t end = (screen->bin_count >= 3) ? (2 * screen->bin_count / 3) : screen->bin_count;

    size_t min_c = screen->bins[start];
    size_t max_c = screen->bins[start];
    for (size_t i = start + 1; i < end; ++i) {
        size_t c = screen->bins[i];
        if (c < min_c) {
            min_c = c;
        }
        if (c > max_c) {
            max_c = c;
        }
    }
    if (max_c == 0) {
        return 0.0f;
    }
    return (float)(max_c - min_c) / (float)(max_c + min_c);
}

size_t detector_screen_recent_hits(const DetectorScreen *screen,
                                   DetectorHit *out_hits,
                                   size_t max_out) {
    if (!detector_screen_is_valid(screen) || out_hits == NULL || max_out == 0) {
        return 0;
    }
    size_t available = screen->hit_count;
    size_t to_copy = (available < max_out) ? available : max_out;
    size_t oldest_idx = (screen->hit_count < screen->max_hits)
        ? 0
        : screen->hit_head;
    size_t skip = available - to_copy;
    size_t start_idx = (oldest_idx + skip) % screen->max_hits;

    for (size_t i = 0; i < to_copy; ++i) {
        out_hits[i] = screen->hits[(start_idx + i) % screen->max_hits];
    }
    return to_copy;
}
