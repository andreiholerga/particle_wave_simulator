/**
 * @file pde_solver.c
 * @brief Implementation of 2D RK4 finite-difference Schrodinger PDE solver.
 */

#include "math/pde_solver.h"
#include <math.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

static bool is_finite_f(float x) {
    return (x - x) == 0.0f;
}

static bool is_positive_finite(float x) {
    return is_finite_f(x) && x > 0.0f;
}

PdeConfig pde_config_default(void) {
    PdeConfig cfg;
    cfg.width = 64;
    cfg.height = 64;
    cfg.dx = 1.0f;
    cfg.dt = 0.05f;
    cfg.diffusion = 0.5f;
    cfg.sponge_width = 6;
    cfg.sponge_strength = 0.12f;
    return cfg;
}

bool pde_config_is_valid(const PdeConfig *config) {
    if (config == NULL) {
        return false;
    }
    if (config->width < 3 || config->height < 3) {
        return false;
    }
    if (!is_positive_finite(config->dx) ||
        !is_positive_finite(config->dt) ||
        !is_positive_finite(config->diffusion)) {
        return false;
    }
    if (!is_finite_f(config->sponge_strength) ||
        config->sponge_strength < 0.0f ||
        config->sponge_strength > 1.0f) {
        return false;
    }
    if (config->sponge_width > config->width / 2 ||
        config->sponge_width > config->height / 2) {
        return false;
    }
    return true;
}

static void init_damping_mask(PdeSolver *solver) {
    size_t w = solver->width;
    size_t h = solver->height;
    size_t margin = solver->sponge_width;
    float strength = solver->sponge_strength;

    for (size_t y = 0; y < h; ++y) {
        size_t dy = (y < h - 1 - y) ? y : (h - 1 - y);
        for (size_t x = 0; x < w; ++x) {
            size_t dx_edge = (x < w - 1 - x) ? x : (w - 1 - x);
            size_t edge = (dx_edge < dy) ? dx_edge : dy;
            float d = 1.0f;
            if (margin > 0 && edge < margin) {
                float t = (float)(margin - edge) / (float)margin;
                d = 1.0f - strength * (t * t);
            }
            solver->damping[y * w + x] = d;
        }
    }
}

PdeSolver pde_solver_create(const PdeConfig *config) {
    PdeSolver solver;
    memset(&solver, 0, sizeof(solver));
    if (!pde_config_is_valid(config)) {
        return solver;
    }

    size_t w = config->width;
    size_t h = config->height;
    if (w > SIZE_MAX / h) {
        return solver;
    }
    size_t count = w * h;
    size_t bytes_per_cell = 6 * sizeof(Complex) + 2 * sizeof(float);
    if (count > SIZE_MAX / bytes_per_cell) {
        return solver;
    }

    void *arena = calloc(count, bytes_per_cell);
    if (arena == NULL) {
        return solver;
    }

    Complex *cbuf = (Complex *)arena;
    solver.width = w;
    solver.height = h;
    solver.dx = config->dx;
    solver.dt = config->dt;
    solver.diffusion = config->diffusion;
    solver.sponge_width = config->sponge_width;
    solver.sponge_strength = config->sponge_strength;
    solver.sim_time = 0.0f;
    solver.step_count = 0;

    solver.psi = (ComplexGrid){w, h, cbuf};
    solver.k1 = (ComplexGrid){w, h, cbuf + count};
    solver.k2 = (ComplexGrid){w, h, cbuf + 2 * count};
    solver.k3 = (ComplexGrid){w, h, cbuf + 3 * count};
    solver.k4 = (ComplexGrid){w, h, cbuf + 4 * count};
    solver.scratch = (ComplexGrid){w, h, cbuf + 5 * count};
    solver.potential = (float *)(cbuf + 6 * count);
    solver.damping = solver.potential + count;

    init_damping_mask(&solver);
    return solver;
}

void pde_solver_destroy(PdeSolver *solver) {
    if (solver == NULL) {
        return;
    }
    free(solver->psi.data);
    memset(solver, 0, sizeof(*solver));
}

bool pde_solver_is_valid(const PdeSolver *solver) {
    return solver != NULL &&
           solver->width >= 3 &&
           solver->height >= 3 &&
           solver->psi.data != NULL &&
           solver->potential != NULL &&
           solver->damping != NULL;
}

void pde_solver_reset(PdeSolver *solver) {
    if (!pde_solver_is_valid(solver)) {
        return;
    }
    complex_grid_clear(&solver->psi);
    solver->sim_time = 0.0f;
    solver->step_count = 0;
}

bool pde_solver_set_potential(PdeSolver *solver, size_t x, size_t y, float value) {
    if (!pde_solver_is_valid(solver) || x >= solver->width || y >= solver->height) {
        return false;
    }
    if (!is_finite_f(value) || value < 0.0f) {
        return false;
    }
    solver->potential[y * solver->width + x] = value;
    return true;
}

float pde_solver_get_potential(const PdeSolver *solver, size_t x, size_t y) {
    if (!pde_solver_is_valid(solver) || x >= solver->width || y >= solver->height) {
        return 0.0f;
    }
    return solver->potential[y * solver->width + x];
}

void pde_solver_clear_potential(PdeSolver *solver) {
    if (!pde_solver_is_valid(solver)) {
        return;
    }
    memset(solver->potential, 0, solver->width * solver->height * sizeof(float));
}

bool pde_solver_seed_wavepacket(PdeSolver *solver,
                                Vec2 center,
                                Vec2 wavevector,
                                float sigma,
                                float amplitude) {
    if (!pde_solver_is_valid(solver) ||
        !vec2_is_finite(center) ||
        !vec2_is_finite(wavevector) ||
        !is_positive_finite(sigma) ||
        !is_finite_f(amplitude)) {
        return false;
    }

    float inv_two_sigma_sq = 1.0f / (2.0f * sigma * sigma);
    for (size_t y = 0; y < solver->height; ++y) {
        float py = (float)y * solver->dx;
        float dy = py - center.y;
        for (size_t x = 0; x < solver->width; ++x) {
            float px = (float)x * solver->dx;
            float dx_val = px - center.x;
            float r_sq = dx_val * dx_val + dy * dy;
            float env = amplitude * expf(-r_sq * inv_two_sigma_sq);
            float phase = wavevector.x * px + wavevector.y * py;
            solver->psi.data[y * solver->width + x] = (Complex){
                env * cosf(phase),
                env * sinf(phase)
            };
        }
    }
    return true;
}

static void compute_rhs(const PdeSolver *solver, const ComplexGrid *state, ComplexGrid *out_rhs) {
    size_t w = solver->width;
    size_t h = solver->height;
    float inv_dx_sq = solver->diffusion / (solver->dx * solver->dx);
    const Complex *in = state->data;
    Complex *dst = out_rhs->data;

    /* d(psi)/dt = -i * (-diffusion * laplacian(psi) + V * psi)
     * For h_psi = H * psi = (hr + i * hi), -i * h_psi = hi - i * hr.
     */
    for (size_t y = 0; y < h; ++y) {
        for (size_t x = 0; x < w; ++x) {
            size_t idx = y * w + x;
            Complex c = in[idx];
            Complex left = (x > 0) ? in[idx - 1] : (Complex){0.0f, 0.0f};
            Complex right = (x + 1 < w) ? in[idx + 1] : (Complex){0.0f, 0.0f};
            Complex down = (y > 0) ? in[idx - w] : (Complex){0.0f, 0.0f};
            Complex up = (y + 1 < h) ? in[idx + w] : (Complex){0.0f, 0.0f};

            float lap_r = left.real + right.real + down.real + up.real - 4.0f * c.real;
            float lap_i = left.imag + right.imag + down.imag + up.imag - 4.0f * c.imag;
            float pot = solver->potential[idx];

            float h_real = -inv_dx_sq * lap_r + pot * c.real;
            float h_imag = -inv_dx_sq * lap_i + pot * c.imag;

            dst[idx].real = h_imag;
            dst[idx].imag = -h_real;
        }
    }
}

static void combine_state(const ComplexGrid *base,
                          const ComplexGrid *slope,
                          float scale,
                          ComplexGrid *out) {
    size_t count = base->width * base->height;
    for (size_t i = 0; i < count; ++i) {
        out->data[i].real = base->data[i].real + scale * slope->data[i].real;
        out->data[i].imag = base->data[i].imag + scale * slope->data[i].imag;
    }
}

bool pde_solver_step(PdeSolver *solver) {
    if (!pde_solver_is_valid(solver)) {
        return false;
    }

    float dt = solver->dt;
    float half_dt = 0.5f * dt;
    float sixth_dt = dt / 6.0f;

    compute_rhs(solver, &solver->psi, &solver->k1);
    combine_state(&solver->psi, &solver->k1, half_dt, &solver->scratch);

    compute_rhs(solver, &solver->scratch, &solver->k2);
    combine_state(&solver->psi, &solver->k2, half_dt, &solver->scratch);

    compute_rhs(solver, &solver->scratch, &solver->k3);
    combine_state(&solver->psi, &solver->k3, dt, &solver->scratch);

    compute_rhs(solver, &solver->scratch, &solver->k4);

    size_t count = solver->width * solver->height;
    for (size_t i = 0; i < count; ++i) {
        float dr = solver->k1.data[i].real +
                     2.0f * solver->k2.data[i].real +
                     2.0f * solver->k3.data[i].real +
                     solver->k4.data[i].real;
        float di = solver->k1.data[i].imag +
                     2.0f * solver->k2.data[i].imag +
                     2.0f * solver->k3.data[i].imag +
                     solver->k4.data[i].imag;
        float damp = solver->damping[i];
        solver->psi.data[i].real = (solver->psi.data[i].real + sixth_dt * dr) * damp;
        solver->psi.data[i].imag = (solver->psi.data[i].imag + sixth_dt * di) * damp;
    }

    solver->sim_time += dt;
    solver->step_count += 1;
    return true;
}

bool pde_solver_step_n(PdeSolver *solver, size_t steps) {
    if (!pde_solver_is_valid(solver)) {
        return false;
    }
    for (size_t i = 0; i < steps; ++i) {
        pde_solver_step(solver);
    }
    return true;
}

float pde_solver_total_probability(const PdeSolver *solver) {
    if (!pde_solver_is_valid(solver)) {
        return 0.0f;
    }
    return complex_grid_total_norm_sq(&solver->psi);
}

bool pde_solver_intensity_column(const PdeSolver *solver,
                                 size_t x,
                                 float *out_intensities,
                                 size_t out_len) {
    if (!pde_solver_is_valid(solver) ||
        x >= solver->width ||
        out_intensities == NULL ||
        out_len != solver->height) {
        return false;
    }
    for (size_t y = 0; y < solver->height; ++y) {
        out_intensities[y] = abs_sq_complex(complex_grid_get(&solver->psi, x, y));
    }
    return true;
}

static bool is_cell_in_aperture(size_t y,
                                size_t s1_start,
                                size_t s1_end,
                                size_t s2_start,
                                size_t s2_end) {
    bool in_first = (y >= s1_start && y < s1_end);
    bool in_second = (y >= s2_start && y < s2_end);
    return in_first || in_second;
}

bool pde_solver_build_slit_barrier(PdeSolver *solver, const PdeSlitBarrier *barrier) {
    if (!pde_solver_is_valid(solver) || barrier == NULL) {
        return false;
    }
    if (barrier->thickness == 0 ||
        barrier->barrier_x >= solver->width ||
        barrier->thickness > solver->width - barrier->barrier_x) {
        return false;
    }
    if (barrier->slit_count != 1 && barrier->slit_count != 2) {
        return false;
    }
    if (barrier->slit_width == 0 || barrier->slit_width >= solver->height) {
        return false;
    }
    if (!is_positive_finite(barrier->barrier_potential)) {
        return false;
    }

    size_t s1_start = 0;
    size_t s1_end = 0;
    size_t s2_start = 0;
    size_t s2_end = 0;

    if (barrier->slit_count == 1) {
        s1_start = (solver->height - barrier->slit_width) / 2;
        s1_end = s1_start + barrier->slit_width;
    } else {
        if (barrier->slit_separation <= barrier->slit_width ||
            barrier->slit_separation > solver->height - barrier->slit_width) {
            return false;
        }
        size_t total_span = barrier->slit_separation + barrier->slit_width;
        s1_start = (solver->height - total_span) / 2;
        s1_end = s1_start + barrier->slit_width;
        s2_start = s1_start + barrier->slit_separation;
        s2_end = s2_start + barrier->slit_width;
    }

    pde_solver_clear_potential(solver);
    size_t x_end = barrier->barrier_x + barrier->thickness;
    for (size_t y = 0; y < solver->height; ++y) {
        if (is_cell_in_aperture(y, s1_start, s1_end, s2_start, s2_end)) {
            continue;
        }
        for (size_t x = barrier->barrier_x; x < x_end; ++x) {
            solver->potential[y * solver->width + x] = barrier->barrier_potential;
        }
    }
    return true;
}

bool pde_solver_build_single_slit(PdeSolver *solver,
                                  size_t barrier_x,
                                  size_t thickness,
                                  size_t slit_width,
                                  float barrier_potential) {
    PdeSlitBarrier barrier = {
        barrier_x, thickness, 1, slit_width, 0, barrier_potential
    };
    return pde_solver_build_slit_barrier(solver, &barrier);
}

bool pde_solver_build_double_slit(PdeSolver *solver,
                                  size_t barrier_x,
                                  size_t thickness,
                                  size_t slit_width,
                                  size_t slit_separation,
                                  float barrier_potential) {
    PdeSlitBarrier barrier = {
        barrier_x, thickness, 2, slit_width, slit_separation, barrier_potential
    };
    return pde_solver_build_slit_barrier(solver, &barrier);
}
