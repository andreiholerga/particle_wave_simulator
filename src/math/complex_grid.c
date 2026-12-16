/**
 * @file complex_grid.c
 * @brief Implementation of dynamic 2D complex-valued grid operations.
 */

#include "math/complex_grid.h"
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

static bool is_finite_scalar(float x) {
    return (x - x) == 0.0f;
}

ComplexGrid complex_grid_create(size_t width, size_t height) {
    ComplexGrid grid = {0, 0, NULL};
    if (width == 0 || height == 0) {
        return grid;
    }
    if (width > SIZE_MAX / height) {
        return grid;
    }
    size_t count = width * height;
    if (count > SIZE_MAX / sizeof(Complex)) {
        return grid;
    }
    Complex *buffer = (Complex *)calloc(count, sizeof(Complex));
    if (buffer == NULL) {
        return grid;
    }
    grid.width = width;
    grid.height = height;
    grid.data = buffer;
    return grid;
}

void complex_grid_destroy(ComplexGrid *grid) {
    if (grid == NULL) {
        return;
    }
    free(grid->data);
    grid->data = NULL;
    grid->width = 0;
    grid->height = 0;
}

bool complex_grid_is_valid(const ComplexGrid *grid) {
    return grid != NULL && grid->data != NULL && grid->width > 0 && grid->height > 0;
}

bool complex_grid_in_bounds(const ComplexGrid *grid, size_t x, size_t y) {
    return complex_grid_is_valid(grid) && x < grid->width && y < grid->height;
}

Complex complex_grid_get(const ComplexGrid *grid, size_t x, size_t y) {
    if (!complex_grid_in_bounds(grid, x, y)) {
        return (Complex){0.0f, 0.0f};
    }
    return grid->data[y * grid->width + x];
}

bool complex_grid_set(ComplexGrid *grid, size_t x, size_t y, Complex value) {
    if (!complex_grid_in_bounds(grid, x, y)) {
        return false;
    }
    grid->data[y * grid->width + x] = value;
    return true;
}

void complex_grid_fill(ComplexGrid *grid, Complex value) {
    if (!complex_grid_is_valid(grid)) {
        return;
    }
    size_t count = grid->width * grid->height;
    for (size_t i = 0; i < count; ++i) {
        grid->data[i] = value;
    }
}

void complex_grid_clear(ComplexGrid *grid) {
    if (!complex_grid_is_valid(grid)) {
        return;
    }
    memset(grid->data, 0, grid->width * grid->height * sizeof(Complex));
}

bool complex_grid_copy(ComplexGrid *dst, const ComplexGrid *src) {
    if (!complex_grid_is_valid(dst) || !complex_grid_is_valid(src)) {
        return false;
    }
    if (dst->width != src->width || dst->height != src->height) {
        return false;
    }
    memcpy(dst->data, src->data, src->width * src->height * sizeof(Complex));
    return true;
}

ComplexGrid complex_grid_clone(const ComplexGrid *src) {
    if (!complex_grid_is_valid(src)) {
        return (ComplexGrid){0, 0, NULL};
    }
    ComplexGrid copy = complex_grid_create(src->width, src->height);
    if (copy.data != NULL) {
        memcpy(copy.data, src->data, src->width * src->height * sizeof(Complex));
    }
    return copy;
}

float complex_grid_total_norm_sq(const ComplexGrid *grid) {
    if (!complex_grid_is_valid(grid)) {
        return 0.0f;
    }
    double sum = 0.0;
    size_t count = grid->width * grid->height;
    for (size_t i = 0; i < count; ++i) {
        sum += (double)abs_sq_complex(grid->data[i]);
    }
    return (float)sum;
}

float complex_grid_max_abs_sq(const ComplexGrid *grid) {
    if (!complex_grid_is_valid(grid)) {
        return 0.0f;
    }
    float max_val = 0.0f;
    size_t count = grid->width * grid->height;
    for (size_t i = 0; i < count; ++i) {
        float mag_sq = abs_sq_complex(grid->data[i]);
        if (mag_sq > max_val) {
            max_val = mag_sq;
        }
    }
    return max_val;
}

bool complex_grid_scale(ComplexGrid *grid, float factor) {
    if (!complex_grid_is_valid(grid) || !is_finite_scalar(factor)) {
        return false;
    }
    size_t count = grid->width * grid->height;
    for (size_t i = 0; i < count; ++i) {
        grid->data[i].real *= factor;
        grid->data[i].imag *= factor;
    }
    return true;
}
