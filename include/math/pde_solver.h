/**
 * @file pde_solver.h
 * @brief 2D finite-difference Time-Dependent Schrodinger Equation (TDSE) stepper
 *        with absorbing boundary damping (Layer 1 math library).
 */

#ifndef DOUBLE_SLIT_MATH_PDE_SOLVER_H
#define DOUBLE_SLIT_MATH_PDE_SOLVER_H

#include "math/complex_grid.h"
#include "math/vec3.h"
#include <stdbool.h>
#include <stddef.h>

/**
 * @brief Configuration parameters for constructing a 2D PDE solver instance.
 */
typedef struct {
    size_t width;          /**< Grid width in cells (must be >= 3). */
    size_t height;         /**< Grid height in cells (must be >= 3). */
    float dx;              /**< Spatial cell size (> 0). */
    float dt;              /**< Integration time step (> 0). */
    float diffusion;       /**< Kinetic dispersion coefficient hbar/(2m) (> 0). */
    size_t sponge_width;   /**< Absorbing boundary margin in cells (<= min(width, height)/2). */
    float sponge_strength; /**< Per-step quadratic damping strength at boundary in [0.0f, 1.0f]. */
} PdeConfig;

/**
 * @brief Stateful 2D RK4 finite-difference Schrodinger PDE solver.
 */
typedef struct {
    size_t width;          /**< Grid width in cells. */
    size_t height;         /**< Grid height in cells. */
    float dx;              /**< Spatial cell size. */
    float dt;              /**< Integration time step. */
    float diffusion;       /**< Kinetic dispersion coefficient. */
    size_t sponge_width;   /**< Absorbing boundary margin in cells. */
    float sponge_strength; /**< Boundary damping strength in [0.0f, 1.0f]. */
    float sim_time;        /**< Accumulated simulation time. */
    size_t step_count;     /**< Total completed time steps. */
    ComplexGrid psi;       /**< Primary complex wavefunction grid (owns arena allocation). */
    ComplexGrid k1;        /**< RK4 stage 1 buffer. */
    ComplexGrid k2;        /**< RK4 stage 2 buffer. */
    ComplexGrid k3;        /**< RK4 stage 3 buffer. */
    ComplexGrid k4;        /**< RK4 stage 4 buffer. */
    ComplexGrid scratch;   /**< RK4 intermediate state buffer. */
    float *potential;      /**< Real potential energy barrier field V(x, y). */
    float *damping;        /**< Precomputed absorbing boundary multiplier mask in [0, 1]. */
} PdeSolver;

/**
 * @brief Descriptor for a vertical single-slit or double-slit potential barrier.
 */
typedef struct {
    size_t barrier_x;        /**< Leftmost column index of the barrier wall (< width). */
    size_t thickness;        /**< Wall thickness in cells (>= 1). */
    size_t slit_count;       /**< Number of apertures (1 or 2). */
    size_t slit_width;       /**< Vertical aperture height per slit in cells (>= 1). */
    size_t slit_separation;  /**< Center-to-center slit spacing in cells (for slit_count == 2). */
    float barrier_potential; /**< Positive finite potential energy V0 on wall cells. */
} PdeSlitBarrier;

/**
 * @brief Returns a safe, stable default configuration for the 2D PDE solver.
 * @return Default PdeConfig.
 */
PdeConfig pde_config_default(void);

/**
 * @brief Validates a PdeConfig struct for grid bounds, positive steps, and damping range.
 * @param config Pointer to configuration to validate.
 * @return true if valid, false otherwise.
 */
bool pde_config_is_valid(const PdeConfig *config);

/**
 * @brief Allocates and initializes a 2D Schrodinger PDE solver from a validated config.
 * @param config Pointer to solver configuration.
 * @return Initialized PdeSolver, or zeroed invalid PdeSolver if config is invalid or OOM.
 */
PdeSolver pde_solver_create(const PdeConfig *config);

/**
 * @brief Releases all memory owned by a PdeSolver and zeroes its fields.
 * @param solver Pointer to solver to destroy (safe if NULL).
 */
void pde_solver_destroy(PdeSolver *solver);

/**
 * @brief Checks whether a PdeSolver is properly initialized and ready for stepping.
 * @param solver Pointer to solver to check.
 * @return true if valid, false otherwise.
 */
bool pde_solver_is_valid(const PdeSolver *solver);

/**
 * @brief Clears the wavefunction to zero and resets sim_time and step_count.
 * @param solver Pointer to solver (preserves potential and boundary damping; safe if invalid).
 */
void pde_solver_reset(PdeSolver *solver);

/**
 * @brief Sets the real non-negative potential value V(x, y) at cell (x, y).
 * @param solver Pointer to a valid PdeSolver.
 * @param x Column index.
 * @param y Row index.
 * @param value Non-negative finite potential value.
 * @return true if updated, false if solver/coordinates/value are invalid.
 */
bool pde_solver_set_potential(PdeSolver *solver, size_t x, size_t y, float value);

/**
 * @brief Reads the potential value V(x, y) at cell (x, y).
 * @param solver Pointer to a PdeSolver.
 * @param x Column index.
 * @param y Row index.
 * @return Potential value, or 0.0f if solver is invalid or coordinates are out of bounds.
 */
float pde_solver_get_potential(const PdeSolver *solver, size_t x, size_t y);

/**
 * @brief Resets the entire potential field V(x, y) to zero.
 * @param solver Pointer to solver (safe no-op if invalid).
 */
void pde_solver_clear_potential(PdeSolver *solver);

/**
 * @brief Initializes psi with a 2D Gaussian wavepacket carrying momentum wavevector k.
 * @param solver Pointer to a valid PdeSolver.
 * @param center Packet center in physical coordinates (x * dx, y * dx).
 * @param wavevector Initial wavevector (kx, ky).
 * @param sigma Gaussian spatial width (> 0).
 * @param amplitude Peak amplitude (finite).
 * @return true if seeded successfully, false if any input is invalid.
 */
bool pde_solver_seed_wavepacket(PdeSolver *solver,
                                Vec2 center,
                                Vec2 wavevector,
                                float sigma,
                                float amplitude);

/**
 * @brief Advances the 2D TDSE state by one RK4 time step and applies boundary damping.
 * @param solver Pointer to a valid PdeSolver.
 * @return true if stepped, false if solver is invalid.
 */
bool pde_solver_step(PdeSolver *solver);

/**
 * @brief Advances the 2D TDSE state by multiple RK4 time steps.
 * @param solver Pointer to a valid PdeSolver.
 * @param steps Number of time steps to execute.
 * @return true if all steps succeeded, false if solver is invalid.
 */
bool pde_solver_step_n(PdeSolver *solver, size_t steps);

/**
 * @brief Computes total unnormalized wavefunction probability sum(|psi|^2).
 * @param solver Pointer to solver.
 * @return Total squared norm, or 0.0f if solver is invalid.
 */
float pde_solver_total_probability(const PdeSolver *solver);

/**
 * @brief Extracts the squared modulus |psi(x, y)|^2 along vertical column x.
 * @param solver Pointer to a valid PdeSolver.
 * @param x Column index (< solver->width).
 * @param out_intensities Destination buffer of length >= solver->height.
 * @param out_len Length of out_intensities (must equal solver->height).
 * @return true if extracted successfully, false if any argument is invalid.
 */
bool pde_solver_intensity_column(const PdeSolver *solver,
                                 size_t x,
                                 float *out_intensities,
                                 size_t out_len);

/**
 * @brief Clears potential and builds a validated single-slit or double-slit barrier.
 * @param solver Pointer to a valid PdeSolver.
 * @param barrier Pointer to barrier geometry descriptor.
 * @return true if built successfully, false if solver or barrier parameters are invalid.
 */
bool pde_solver_build_slit_barrier(PdeSolver *solver, const PdeSlitBarrier *barrier);

/**
 * @brief Convenience wrapper that clears potential and builds a centered single-slit barrier.
 * @param solver Pointer to a valid PdeSolver.
 * @param barrier_x Leftmost column of the wall (< width).
 * @param thickness Wall thickness in cells (>= 1).
 * @param slit_width Aperture height in cells (>= 1, < height).
 * @param barrier_potential Positive finite wall potential V0.
 * @return true if built successfully, false on invalid inputs.
 */
bool pde_solver_build_single_slit(PdeSolver *solver,
                                  size_t barrier_x,
                                  size_t thickness,
                                  size_t slit_width,
                                  float barrier_potential);

/**
 * @brief Convenience wrapper that clears potential and builds a centered double-slit barrier.
 * @param solver Pointer to a valid PdeSolver.
 * @param barrier_x Leftmost column of the wall (< width).
 * @param thickness Wall thickness in cells (>= 1).
 * @param slit_width Aperture height per slit in cells (>= 1).
 * @param slit_separation Center-to-center spacing (> slit_width, fits inside height).
 * @param barrier_potential Positive finite wall potential V0.
 * @return true if built successfully, false on invalid inputs.
 */
bool pde_solver_build_double_slit(PdeSolver *solver,
                                  size_t barrier_x,
                                  size_t thickness,
                                  size_t slit_width,
                                  size_t slit_separation,
                                  float barrier_potential);

#endif /* DOUBLE_SLIT_MATH_PDE_SOLVER_H */
