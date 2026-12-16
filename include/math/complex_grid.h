/**
 * @file complex_grid.h
 * @brief Dynamic 2D complex-valued grid container and operations (Layer 1 math library).
 */

#ifndef DOUBLE_SLIT_MATH_COMPLEX_GRID_H
#define DOUBLE_SLIT_MATH_COMPLEX_GRID_H

#include "math/complex.h"
#include <stdbool.h>
#include <stddef.h>

/**
 * @brief Row-major 2D grid of single-precision Complex numbers.
 */
typedef struct {
    size_t width;  /**< Number of columns (x dimension). */
    size_t height; /**< Number of rows (y dimension). */
    Complex *data; /**< Contiguous row-major buffer of size width * height. */
} ComplexGrid;

/**
 * @brief Allocates and zero-initializes a 2D complex grid.
 * @param width Number of columns (must be > 0).
 * @param height Number of rows (must be > 0).
 * @return Initialized ComplexGrid, or {0, 0, NULL} if dimensions are invalid or allocation fails.
 */
ComplexGrid complex_grid_create(size_t width, size_t height);

/**
 * @brief Frees a grid's internal buffer and resets its fields to zero/NULL.
 * @param grid Pointer to the grid to destroy (safe if NULL).
 */
void complex_grid_destroy(ComplexGrid *grid);

/**
 * @brief Checks whether a grid has non-zero dimensions and a non-NULL buffer.
 * @param grid Pointer to the grid to validate.
 * @return true if the grid is valid, false otherwise.
 */
bool complex_grid_is_valid(const ComplexGrid *grid);

/**
 * @brief Checks whether (x, y) coordinates fall within the grid bounds.
 * @param grid Pointer to the grid.
 * @param x Column index.
 * @param y Row index.
 * @return true if grid is valid and x < width and y < height, false otherwise.
 */
bool complex_grid_in_bounds(const ComplexGrid *grid, size_t x, size_t y);

/**
 * @brief Reads the complex value at grid cell (x, y).
 * @param grid Pointer to the grid.
 * @param x Column index.
 * @param y Row index.
 * @return Cell value, or {0.0f, 0.0f} if grid is invalid or coordinates are out of bounds.
 */
Complex complex_grid_get(const ComplexGrid *grid, size_t x, size_t y);

/**
 * @brief Writes a complex value to grid cell (x, y).
 * @param grid Pointer to the grid.
 * @param x Column index.
 * @param y Row index.
 * @param value Complex value to store.
 * @return true if stored successfully, false if grid is invalid or out of bounds.
 */
bool complex_grid_set(ComplexGrid *grid, size_t x, size_t y, Complex value);

/**
 * @brief Fills every cell in the grid with a uniform complex value.
 * @param grid Pointer to the grid (safe no-op if invalid).
 * @param value Value to assign to all cells.
 */
void complex_grid_fill(ComplexGrid *grid, Complex value);

/**
 * @brief Zeroes all cells in the grid ({0.0f, 0.0f}).
 * @param grid Pointer to the grid (safe no-op if invalid).
 */
void complex_grid_clear(ComplexGrid *grid);

/**
 * @brief Copies cell contents from src into an already-allocated dst of matching dimensions.
 * @param dst Destination grid.
 * @param src Source grid.
 * @return true if copied successfully, false if either grid is invalid or dimensions differ.
 */
bool complex_grid_copy(ComplexGrid *dst, const ComplexGrid *src);

/**
 * @brief Allocates a new grid and copies all cell data from src.
 * @param src Source grid to clone.
 * @return Cloned ComplexGrid, or {0, 0, NULL} if src is invalid or allocation fails.
 */
ComplexGrid complex_grid_clone(const ComplexGrid *src);

/**
 * @brief Computes the total squared norm sum(|z|^2) across all grid cells.
 * @param grid Pointer to the grid.
 * @return Sum of squared magnitudes, or 0.0f if the grid is invalid.
 */
float complex_grid_total_norm_sq(const ComplexGrid *grid);

/**
 * @brief Computes the maximum squared magnitude max(|z|^2) across all grid cells.
 * @param grid Pointer to the grid.
 * @return Maximum squared magnitude, or 0.0f if the grid is invalid.
 */
float complex_grid_max_abs_sq(const ComplexGrid *grid);

/**
 * @brief Multiplies every cell in the grid by a finite real scalar.
 * @param grid Pointer to the grid.
 * @param factor Real scalar multiplier (must be finite).
 * @return true if scaled successfully, false if grid is invalid or factor is non-finite.
 */
bool complex_grid_scale(ComplexGrid *grid, float factor);

#endif /* DOUBLE_SLIT_MATH_COMPLEX_GRID_H */
