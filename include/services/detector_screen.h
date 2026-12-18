/**
 * @file detector_screen.h
 * @brief Detector screen histogram and particle hit accumulator service (Layer 2 services).
 */

#ifndef DOUBLE_SLIT_SERVICES_DETECTOR_SCREEN_H
#define DOUBLE_SLIT_SERVICES_DETECTOR_SCREEN_H

#include <stdbool.h>
#include <stddef.h>

/**
 * @brief Single recorded particle impact on the detector screen.
 */
typedef struct {
    float y;       /**< Transverse coordinate along interference axis in [y_min, y_max]. */
    float z;       /**< Vertical scatter coordinate across screen height. */
    float age_sec; /**< Elapsed time in seconds since impact for phosphor fade effects. */
} DetectorHit;

/**
 * @brief Accumulates discrete particle impacts into a 1D spatial histogram and hit ring buffer.
 */
typedef struct {
    size_t bin_count;     /**< Number of histogram bins (> 0). */
    float y_min;          /**< Lower transverse bound of detector screen. */
    float y_max;          /**< Upper transverse bound of detector screen (y_min < y_max). */
    size_t *bins;         /**< Per-bin hit counts of length bin_count (owns arena memory). */
    size_t total_hits;    /**< Total hits recorded since creation or last reset. */
    size_t max_bin_count; /**< Maximum count in any single bin for fast normalization. */
    size_t max_hits;      /**< Ring buffer capacity for recent hit markers (> 0). */
    size_t hit_head;      /**< Next write index in ring buffer. */
    size_t hit_count;     /**< Number of active entries currently in ring buffer (<= max_hits). */
    DetectorHit *hits;    /**< Ring buffer of recent DetectorHit markers. */
} DetectorScreen;

/**
 * @brief Allocates and initializes a detector screen accumulator and hit ring buffer.
 * @param bin_count Number of histogram bins (> 0).
 * @param y_min Finite lower transverse bound.
 * @param y_max Finite upper transverse bound (must satisfy y_min < y_max).
 * @param max_hits Capacity of the recent-hit ring buffer (> 0).
 * @return Initialized DetectorScreen, or zeroed invalid DetectorScreen on bad input or OOM.
 */
DetectorScreen detector_screen_create(size_t bin_count,
                                      float y_min,
                                      float y_max,
                                      size_t max_hits);

/**
 * @brief Releases resources owned by a DetectorScreen and zeroes its fields.
 * @param screen Pointer to DetectorScreen to destroy (safe if NULL).
 */
void detector_screen_destroy(DetectorScreen *screen);

/**
 * @brief Validates that a DetectorScreen has valid bounds, counts, and backing buffers.
 * @param screen Pointer to DetectorScreen.
 * @return true if valid, false otherwise.
 */
bool detector_screen_is_valid(const DetectorScreen *screen);

/**
 * @brief Clears all histogram counts and recent hit markers while preserving configuration.
 * @param screen Pointer to DetectorScreen (safe no-op if invalid).
 */
void detector_screen_reset(DetectorScreen *screen);

/**
 * @brief Records a particle impact at screen coordinates (y, z).
 * @param screen Pointer to a valid DetectorScreen.
 * @param y Transverse coordinate in [y_min, y_max].
 * @param z Finite vertical coordinate.
 * @return true if recorded, false if screen is invalid, coordinates are non-finite, or y is out of bounds.
 */
bool detector_screen_record_hit(DetectorScreen *screen, float y, float z);

/**
 * @brief Advances the age_sec timer of all stored recent hit markers by dt seconds.
 * @param screen Pointer to DetectorScreen (safe no-op if invalid or dt <= 0 / non-finite).
 * @param dt Elapsed positive finite time step in seconds.
 */
void detector_screen_tick_hits(DetectorScreen *screen, float dt);

/**
 * @brief Computes peak-normalized histogram intensities in [0.0f, 1.0f].
 * @param screen Pointer to a valid DetectorScreen.
 * @param out_norm Destination float array of length bin_count.
 * @param out_len Length of out_norm (must equal screen->bin_count).
 * @return true if populated successfully, false on invalid pointer or length mismatch.
 */
bool detector_screen_normalized_histogram(const DetectorScreen *screen,
                                          float *out_norm,
                                          size_t out_len);

/**
 * @brief Computes Michelson fringe contrast (I_max - I_min) / (I_max + I_min) in the central third.
 * @param screen Pointer to a DetectorScreen.
 * @return Contrast ratio in [0.0f, 1.0f], or 0.0f if invalid or no hits fall inside the window.
 */
float detector_screen_fringe_contrast(const DetectorScreen *screen);

/**
 * @brief Copies stored recent hit markers in chronological order (oldest to newest).
 * @param screen Pointer to a valid DetectorScreen.
 * @param out_hits Destination array of DetectorHit.
 * @param max_out Capacity of out_hits.
 * @return Number of hits copied into out_hits (0 on invalid inputs).
 */
size_t detector_screen_recent_hits(const DetectorScreen *screen,
                                   DetectorHit *out_hits,
                                   size_t max_out);

#endif /* DOUBLE_SLIT_SERVICES_DETECTOR_SCREEN_H */
