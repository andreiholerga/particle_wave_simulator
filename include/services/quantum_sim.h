/**
 * @file quantum_sim.h
 * @brief Layer 2 simulation orchestrator unifying wave PDE, particle Monte Carlo,
 *        input validation, and detector screen accumulation.
 */

#ifndef DOUBLE_SLIT_SERVICES_QUANTUM_SIM_H
#define DOUBLE_SLIT_SERVICES_QUANTUM_SIM_H

#include "math/pde_solver.h"
#include "math/sampler.h"
#include "math/vec3.h"
#include "services/detector_screen.h"
#include "services/validation.h"
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

/** @brief Number of spatial bins in the analytical intensity and detector histogram profiles. */
#define QUANTUM_SIM_PROFILE_BINS 128

/** @brief Maximum simultaneously flying particle instances in transit from gun to screen. */
#define QUANTUM_SIM_MAX_ACTIVE_PARTICLES 256

/** @brief Default recent hit ring-buffer capacity on the detector screen. */
#define QUANTUM_SIM_DEFAULT_MAX_HITS 1024

/**
 * @brief Resource sizing and seed configuration for QuantumSim initialization.
 */
typedef struct {
    size_t pde_width;          /**< Width of the 2D Schrodinger PDE grid (>= 16). */
    size_t pde_height;         /**< Height of the 2D Schrodinger PDE grid (>= 16). */
    size_t max_recent_hits;    /**< Ring buffer capacity for recent phosphor hits (> 0). */
    float screen_half_width_m; /**< Half-width of the detector screen in meters (> 0). */
    uint64_t seed;             /**< Deterministic PRNG seed for particle sampling. */
} QuantumSimConfig;

/**
 * @brief Single particle in flight between the electron gun and the detector screen.
 */
typedef struct {
    bool active;     /**< True if this slot is currently in flight. */
    Vec3 position;   /**< Normalized lab position: x in [0, 1] (gun->screen), y in m, z in m. */
    float slit_y_m;  /**< Transverse coordinate of the slit traversed in meters. */
    float target_y;  /**< Sampled landing y-coordinate on the detector screen in meters. */
    float target_z;  /**< Sampled landing z-coordinate on the detector screen in meters. */
    float progress;  /**< Normalized flight progress in [0.0f, 1.0f]. */
} SimParticle;

/**
 * @brief Complete Layer 2 simulation state combining wave PDE and particle accumulation.
 */
typedef struct {
    SimParams params;                 /**< Active validated simulation parameters. */
    ValidationResult last_validation; /**< Outcome of the most recent parameter update attempt. */
    QuantumSimConfig config;          /**< Grid and screen sizing configuration. */
    PdeSolver pde;                    /**< 2D finite-difference Schrodinger wave solver. */
    DetectorScreen screen;            /**< Detector histogram and recent hit accumulator. */
    SamplerRng rng;                   /**< Deterministic PRNG for Monte Carlo emission. */
    SamplerCdf cdf;                   /**< Inverse-CDF sampler built from analytical intensity. */
    float analytical_profile[QUANTUM_SIM_PROFILE_BINS]; /**< Normalized analytical I(y). */
    SimParticle particles[QUANTUM_SIM_MAX_ACTIVE_PARTICLES]; /**< Active in-flight particles. */
    float emission_accumulator;       /**< Fractional particle accumulator for rate timing. */
    float initial_wave_norm;          /**< Reference total probability for wave re-seeding. */
    float wave_screen_exposure;       /**< Detector screen wave illumination factor in [0, 1]. */
    float elapsed_time;               /**< Total simulated wall time in seconds. */
    bool paused;                      /**< When true, continuous step() becomes a no-op. */
    bool valid;                       /**< True if all owned subsystems initialized cleanly. */
} QuantumSim;

/**
 * @brief Returns default QuantumSimConfig values suitable for real-time 60 FPS simulation.
 * @param seed Deterministic PRNG seed.
 * @return Default QuantumSimConfig.
 */
QuantumSimConfig quantum_sim_default_config(uint64_t seed);

/**
 * @brief Creates a QuantumSim instance using default sizing and default SimParams.
 * @param seed Deterministic PRNG seed.
 * @return Initialized QuantumSim (check quantum_sim_is_valid()).
 */
QuantumSim quantum_sim_create(uint64_t seed);

/**
 * @brief Creates a QuantumSim instance with custom sizing and initial parameters.
 * @param config Pointer to resource configuration (NULL uses defaults).
 * @param initial_params Pointer to initial parameters (clamped safely if NULL or out of bounds).
 * @return Initialized QuantumSim, or invalid zeroed QuantumSim on bad config or OOM.
 */
QuantumSim quantum_sim_create_with_config(const QuantumSimConfig *config,
                                          const SimParams *initial_params);

/**
 * @brief Releases all dynamic memory owned by a QuantumSim and zeroes its fields.
 * @param sim Pointer to QuantumSim to destroy (safe if NULL).
 */
void quantum_sim_destroy(QuantumSim *sim);

/**
 * @brief Checks whether a QuantumSim instance is valid and ready to step.
 * @param sim Pointer to QuantumSim.
 * @return true if valid, false otherwise.
 */
bool quantum_sim_is_valid(const QuantumSim *sim);

/**
 * @brief Validates and applies new simulation parameters without crashing on invalid inputs.
 * @details If validation fails, active params remain unchanged and sim->last_validation records
 *          the error details for UI display. If geometry/mode changes, detector hits and wave
 *          barriers are reset consistently.
 * @param sim Pointer to a valid QuantumSim.
 * @param new_params Pointer to candidate SimParams.
 * @return ValidationResult indicating acceptance or rejection reason.
 */
ValidationResult quantum_sim_set_params(QuantumSim *sim, const SimParams *new_params);

/**
 * @brief Resets wave field, flying particles, detector hits, and elapsed time.
 * @param sim Pointer to QuantumSim (safe no-op if invalid).
 */
void quantum_sim_reset(QuantumSim *sim);

/**
 * @brief Sets the paused state of the simulation.
 * @param sim Pointer to QuantumSim (safe no-op if invalid).
 * @param paused True to pause, false to resume.
 */
void quantum_sim_set_paused(QuantumSim *sim, bool paused);

/**
 * @brief Advances the simulation by dt seconds if not paused.
 * @param sim Pointer to a valid QuantumSim.
 * @param dt Positive finite time step in seconds.
 * @return true if valid and processed (including when paused), false on invalid sim or bad dt.
 */
bool quantum_sim_step(QuantumSim *sim, float dt);

/**
 * @brief Advances the simulation by one tick dt even when paused (single-step mode).
 * @param sim Pointer to a valid QuantumSim.
 * @param dt Positive finite time step in seconds.
 * @return true if stepped, false on invalid sim or bad dt.
 */
bool quantum_sim_step_once(QuantumSim *sim, float dt);

/**
 * @brief Copies the normalized analytical Fraunhofer intensity curve over the detector screen.
 * @param sim Pointer to a valid QuantumSim.
 * @param out_profile Destination buffer of length QUANTUM_SIM_PROFILE_BINS.
 * @param out_len Length of out_profile (must equal QUANTUM_SIM_PROFILE_BINS).
 * @return true if copied successfully, false on invalid pointer or length mismatch.
 */
bool quantum_sim_get_analytical_profile(const QuantumSim *sim,
                                        float *out_profile,
                                        size_t out_len);

/**
 * @brief Copies the live wave intensity pattern projected onto the detector screen in Wave mode.
 * @param sim Pointer to a valid QuantumSim.
 * @param out_profile Destination buffer of length QUANTUM_SIM_PROFILE_BINS.
 * @param out_len Length of out_profile (must equal QUANTUM_SIM_PROFILE_BINS).
 * @return true if copied successfully, false on invalid pointer or length mismatch.
 */
bool quantum_sim_get_wave_screen_profile(const QuantumSim *sim,
                                         float *out_profile,
                                         size_t out_len);

/**
 * @brief Copies the peak-normalized accumulated particle hit histogram from the detector screen.
 * @param sim Pointer to a valid QuantumSim.
 * @param out_hist Destination buffer of length QUANTUM_SIM_PROFILE_BINS.
 * @param out_len Length of out_hist (must equal QUANTUM_SIM_PROFILE_BINS).
 * @return true if copied successfully, false on invalid pointer or length mismatch.
 */
bool quantum_sim_get_histogram(const QuantumSim *sim, float *out_hist, size_t out_len);

/**
 * @brief Computes theoretical small-angle fringe spacing delta_y = lambda * L / d in meters.
 * @param sim Pointer to QuantumSim.
 * @return Fringe spacing in meters, or 0.0f if sim is invalid.
 */
float quantum_sim_fringe_spacing_m(const QuantumSim *sim);

/**
 * @brief Returns the Michelson fringe contrast of the accumulated detector hits.
 * @param sim Pointer to QuantumSim.
 * @return Contrast ratio in [0.0f, 1.0f], or 0.0f if sim is invalid.
 */
float quantum_sim_fringe_contrast(const QuantumSim *sim);

/**
 * @brief Returns total particle impacts accumulated on the detector screen.
 * @param sim Pointer to QuantumSim.
 * @return Total hit count, or 0 if sim is invalid.
 */
size_t quantum_sim_total_hits(const QuantumSim *sim);

/**
 * @brief Counts currently active particles in flight between gun and screen.
 * @param sim Pointer to QuantumSim.
 * @return Active in-flight particle count, or 0 if sim is invalid.
 */
size_t quantum_sim_active_particle_count(const QuantumSim *sim);

#endif /* DOUBLE_SLIT_SERVICES_QUANTUM_SIM_H */
