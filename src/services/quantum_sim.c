/**
 * @file quantum_sim.c
 * @brief Implementation of Layer 2 quantum_sim orchestrator.
 */

#include "services/quantum_sim.h"
#include <math.h>
#include <string.h>

/** @brief Mathematical constant pi in single precision for slit phase calculations. */
#define SIM_PI 3.14159265358979323846f
/** @brief Normalized laboratory particle flight speed from gun to detector screen. */
#define SIM_PARTICLE_FLIGHT_SPEED 2.5f
/** @brief Number of RK4 PDE substeps per simulated second for smooth real-time propagation. */
#define SIM_PDE_SUBSTEPS_PER_SEC 360.0f
/** @brief Upper bound on RK4 PDE substeps per step_once call. */
#define SIM_MAX_PDE_SUBSTEPS 12U

static void params_to_si(const SimParams *p,
                         float *out_lambda_m,
                         float *out_width_m,
                         float *out_sep_m) {
    *out_lambda_m = p->wavelength_nm * 1e-9f;
    *out_width_m = p->slit_width_um * 1e-6f;
    *out_sep_m = p->slit_separation_um * 1e-6f;
}

static void seed_incident_wave(QuantumSim *sim) {
    float t_lambda = (sim->params.wavelength_nm - SIM_MIN_WAVELENGTH_NM) /
                     (SIM_MAX_WAVELENGTH_NM - SIM_MIN_WAVELENGTH_NM);
    float wavelength_cells = 3.2f + t_lambda * 4.8f;
    float kx = (2.0f * SIM_PI) / wavelength_cells;

    float center_x = (float)sim->pde.width * 0.24f * sim->pde.dx;
    float center_y = ((float)(sim->pde.height - 1) * 0.5f) * sim->pde.dx;
    float sigma = (float)sim->pde.height * 0.20f * sim->pde.dx;

    pde_solver_seed_wavepacket(&sim->pde,
                               vec2_create(center_x, center_y),
                               vec2_create(kx, 0.0f),
                               sigma,
                               1.0f);
    sim->initial_wave_norm = pde_solver_total_probability(&sim->pde);
}

static void configure_pde_barrier(QuantumSim *sim) {
    size_t h = sim->pde.height;
    size_t usable_h = h - 2 * sim->pde.sponge_width;

    float t_w = (sim->params.slit_width_um - SIM_MIN_SLIT_WIDTH_UM) /
                (SIM_MAX_SLIT_WIDTH_UM - SIM_MIN_SLIT_WIDTH_UM);
    size_t slit_w_cells = 3 + (size_t)(t_w * (float)(usable_h / 5));
    if (slit_w_cells >= usable_h / 3) {
        slit_w_cells = usable_h / 3;
    }

    size_t barrier_x = (sim->pde.width * 45) / 100;
    if (sim->params.slit_mode == WAVE_MODE_SINGLE_SLIT) {
        pde_solver_build_single_slit(&sim->pde, barrier_x, 1, slit_w_cells, 25.0f);
        return;
    }

    float t_sep = (sim->params.slit_separation_um - SIM_MIN_SLIT_SEPARATION_UM) /
                  (SIM_MAX_SLIT_SEPARATION_UM - SIM_MIN_SLIT_SEPARATION_UM);
    size_t min_sep = slit_w_cells + 2;
    size_t max_sep = usable_h - slit_w_cells - 2;
    size_t slit_sep_cells = min_sep + (size_t)(t_sep * (float)(max_sep - min_sep));
    pde_solver_build_double_slit(&sim->pde, barrier_x, 1, slit_w_cells, slit_sep_cells, 25.0f);
}

static void update_wave_screen_exposure(QuantumSim *sim, float dt) {
    size_t det_x = sim->pde.width - sim->pde.sponge_width - 2U;
    float edge_max = 0.0f;
    for (size_t y = 0; y < sim->pde.height; ++y) {
        float prob = abs_sq_complex(complex_grid_get(&sim->pde.psi, det_x, y));
        if (prob > edge_max) {
            edge_max = prob;
        }
    }
    if (edge_max > 1e-4f) {
        sim->wave_screen_exposure += dt * 1.8f;
        if (sim->wave_screen_exposure > 1.0f) {
            sim->wave_screen_exposure = 1.0f;
        }
    }
}

static void rebuild_analytical_and_cdf(QuantumSim *sim) {
    float lambda_m = 0.0f;
    float width_m = 0.0f;
    float sep_m = 0.0f;
    params_to_si(&sim->params, &lambda_m, &width_m, &sep_m);

    float half_w = sim->config.screen_half_width_m;
    wave_sample_fraunhofer_profile(sim->analytical_profile,
                                   QUANTUM_SIM_PROFILE_BINS,
                                   -half_w,
                                   half_w,
                                   lambda_m,
                                   width_m,
                                   sep_m,
                                   sim->params.screen_distance_m,
                                   sim->params.slit_mode);

    SamplerCdf next_cdf = sampler_cdf_create(
        sim->analytical_profile, QUANTUM_SIM_PROFILE_BINS, -half_w, half_w);
    if (sampler_cdf_is_valid(&next_cdf)) {
        sampler_cdf_destroy(&sim->cdf);
        sim->cdf = next_cdf;
    }
}

static void apply_which_way_decoherence(QuantumSim *sim) {
    if (sim->params.slit_mode != WAVE_MODE_WHICH_WAY) {
        return;
    }
    /* Collapse phase coherence at the slit exit column by applying random local phase shifts */
    size_t exit_x = (sim->pde.width * 45) / 100 + 2;
    size_t mid_y = sim->pde.height / 2;
    float kick = sampler_rng_range(&sim->rng, 0.0f, 2.0f * SIM_PI);
    float c = cosf(kick);
    float s = sinf(kick);
    for (size_t y = 0; y < mid_y; ++y) {
        Complex val = complex_grid_get(&sim->pde.psi, exit_x, y);
        Complex rotated = {val.real * c - val.imag * s, val.real * s + val.imag * c};
        complex_grid_set(&sim->pde.psi, exit_x, y, rotated);
    }
}

static void spawn_particle(QuantumSim *sim) {
    float target_y = 0.0f;
    sampler_cdf_sample_position(&sim->cdf, &sim->rng, &target_y);
    float target_z = sampler_rng_range(&sim->rng, -0.004f, 0.004f);

    size_t slot = QUANTUM_SIM_MAX_ACTIVE_PARTICLES;
    for (size_t i = 0; i < QUANTUM_SIM_MAX_ACTIVE_PARTICLES; ++i) {
        if (!sim->particles[i].active) {
            slot = i;
            break;
        }
    }
    if (slot == QUANTUM_SIM_MAX_ACTIVE_PARTICLES) {
        detector_screen_record_hit(&sim->screen, target_y, target_z);
        return;
    }

    float slit_y_m = 0.0f;
    if (sim->params.slit_mode != WAVE_MODE_SINGLE_SLIT) {
        float half_d_m = 0.5f * sim->params.slit_separation_um * 1e-6f;
        slit_y_m = (sampler_rng_next_f32(&sim->rng) < 0.5f) ? half_d_m : -half_d_m;
    }

    sim->particles[slot] = (SimParticle){
        true,
        vec3_create(0.0f, 0.0f, 0.0f),
        slit_y_m,
        target_y,
        target_z,
        0.0f
    };
}

static void advance_particles(QuantumSim *sim, float dt) {
    for (size_t i = 0; i < QUANTUM_SIM_MAX_ACTIVE_PARTICLES; ++i) {
        SimParticle *p = &sim->particles[i];
        if (!p->active) {
            continue;
        }
        p->progress += SIM_PARTICLE_FLIGHT_SPEED * dt;
        if (p->progress >= 1.0f) {
            detector_screen_record_hit(&sim->screen, p->target_y, p->target_z);
            p->active = false;
            continue;
        }
        if (p->progress <= 0.5f) {
            float u = p->progress * 2.0f;
            p->position = vec3_lerp(
                vec3_create(0.0f, 0.0f, 0.0f),
                vec3_create(0.5f, p->slit_y_m, 0.5f * p->target_z),
                u);
        } else {
            float u = (p->progress - 0.5f) * 2.0f;
            p->position = vec3_lerp(
                vec3_create(0.5f, p->slit_y_m, 0.5f * p->target_z),
                vec3_create(1.0f, p->target_y, p->target_z),
                u);
        }
    }
}

QuantumSimConfig quantum_sim_default_config(uint64_t seed) {
    QuantumSimConfig cfg;
    cfg.pde_width = 64;
    cfg.pde_height = 48;
    cfg.max_recent_hits = QUANTUM_SIM_DEFAULT_MAX_HITS;
    cfg.screen_half_width_m = 0.025f;
    cfg.seed = seed;
    return cfg;
}

QuantumSim quantum_sim_create(uint64_t seed) {
    QuantumSimConfig cfg = quantum_sim_default_config(seed);
    return quantum_sim_create_with_config(&cfg, NULL);
}

QuantumSim quantum_sim_create_with_config(const QuantumSimConfig *config,
                                          const SimParams *initial_params) {
    QuantumSim sim;
    memset(&sim, 0, sizeof(sim));

    QuantumSimConfig cfg = (config != NULL) ? *config : quantum_sim_default_config(0ULL);
    if (cfg.pde_width < 16 || cfg.pde_height < 16 || cfg.max_recent_hits == 0 ||
        !validation_is_finite(cfg.screen_half_width_m) || cfg.screen_half_width_m <= 0.0f) {
        return sim;
    }

    sim.config = cfg;
    sim.params = validation_clamp_params(initial_params);
    sim.last_validation = validation_check_params(&sim.params);
    sampler_rng_seed(&sim.rng, cfg.seed);

    PdeConfig pde_cfg = pde_config_default();
    pde_cfg.width = cfg.pde_width;
    pde_cfg.height = cfg.pde_height;
    pde_cfg.sponge_width = 4;
    sim.pde = pde_solver_create(&pde_cfg);
    if (!pde_solver_is_valid(&sim.pde)) {
        quantum_sim_destroy(&sim);
        return sim;
    }

    sim.screen = detector_screen_create(QUANTUM_SIM_PROFILE_BINS,
                                        -cfg.screen_half_width_m,
                                        cfg.screen_half_width_m,
                                        cfg.max_recent_hits);
    if (!detector_screen_is_valid(&sim.screen)) {
        quantum_sim_destroy(&sim);
        return sim;
    }

    rebuild_analytical_and_cdf(&sim);
    configure_pde_barrier(&sim);
    seed_incident_wave(&sim);
    sim.valid = sampler_cdf_is_valid(&sim.cdf);
    return sim;
}

void quantum_sim_destroy(QuantumSim *sim) {
    if (sim == NULL) {
        return;
    }
    pde_solver_destroy(&sim->pde);
    detector_screen_destroy(&sim->screen);
    sampler_cdf_destroy(&sim->cdf);
    memset(sim, 0, sizeof(*sim));
}

bool quantum_sim_is_valid(const QuantumSim *sim) {
    return sim != NULL &&
           sim->valid &&
           pde_solver_is_valid(&sim->pde) &&
           detector_screen_is_valid(&sim->screen) &&
           sampler_cdf_is_valid(&sim->cdf);
}

ValidationResult quantum_sim_set_params(QuantumSim *sim, const SimParams *new_params) {
    if (!quantum_sim_is_valid(sim)) {
        return validation_check_params(NULL);
    }
    ValidationResult res = validation_check_params(new_params);
    sim->last_validation = res;
    if (!res.valid) {
        return res;
    }

    bool physics_changed =
        sim->params.wavelength_nm != new_params->wavelength_nm ||
        sim->params.slit_width_um != new_params->slit_width_um ||
        sim->params.slit_separation_um != new_params->slit_separation_um ||
        sim->params.screen_distance_m != new_params->screen_distance_m ||
        sim->params.slit_mode != new_params->slit_mode ||
        sim->params.display_mode != new_params->display_mode;

    sim->params = *new_params;
    if (physics_changed) {
        rebuild_analytical_and_cdf(sim);
        quantum_sim_reset(sim);
    }
    return res;
}

void quantum_sim_reset(QuantumSim *sim) {
    if (!quantum_sim_is_valid(sim)) {
        return;
    }
    detector_screen_reset(&sim->screen);
    memset(sim->particles, 0, sizeof(sim->particles));
    sim->emission_accumulator = 0.0f;
    sim->wave_screen_exposure = 0.0f;
    sim->elapsed_time = 0.0f;
    pde_solver_reset(&sim->pde);
    configure_pde_barrier(sim);
    seed_incident_wave(sim);
}

void quantum_sim_set_paused(QuantumSim *sim, bool paused) {
    if (!quantum_sim_is_valid(sim)) {
        return;
    }
    sim->paused = paused;
}

bool quantum_sim_step_once(QuantumSim *sim, float dt) {
    if (!quantum_sim_is_valid(sim) || !validation_is_finite(dt) || dt <= 0.0f) {
        return false;
    }

    sim->elapsed_time += dt;

    if (sim->params.display_mode == SIM_MODE_WAVE) {
        size_t substeps = (size_t)(dt * SIM_PDE_SUBSTEPS_PER_SEC + 0.5f);
        if (substeps < 1U) {
            substeps = 1U;
        } else if (substeps > SIM_MAX_PDE_SUBSTEPS) {
            substeps = SIM_MAX_PDE_SUBSTEPS;
        }
        for (size_t s = 0; s < substeps; ++s) {
            pde_solver_step(&sim->pde);
            apply_which_way_decoherence(sim);
            if (pde_solver_total_probability(&sim->pde) < 0.12f * sim->initial_wave_norm) {
                seed_incident_wave(sim);
            }
        }
        update_wave_screen_exposure(sim, dt);
    } else {
        detector_screen_tick_hits(&sim->screen, dt);
        advance_particles(sim, dt);
        sim->emission_accumulator += sim->params.emission_rate * dt;
        while (sim->emission_accumulator >= 1.0f) {
            spawn_particle(sim);
            sim->emission_accumulator -= 1.0f;
        }
    }

    return true;
}

bool quantum_sim_step(QuantumSim *sim, float dt) {
    if (!quantum_sim_is_valid(sim) || !validation_is_finite(dt) || dt <= 0.0f) {
        return false;
    }
    if (sim->paused) {
        return true;
    }
    return quantum_sim_step_once(sim, dt);
}

bool quantum_sim_get_analytical_profile(const QuantumSim *sim,
                                        float *out_profile,
                                        size_t out_len) {
    if (!quantum_sim_is_valid(sim) ||
        out_profile == NULL ||
        out_len != QUANTUM_SIM_PROFILE_BINS) {
        return false;
    }
    memcpy(out_profile, sim->analytical_profile, sizeof(sim->analytical_profile));
    return true;
}

bool quantum_sim_get_wave_screen_profile(const QuantumSim *sim,
                                         float *out_profile,
                                         size_t out_len) {
    if (!quantum_sim_is_valid(sim) ||
        out_profile == NULL ||
        out_len != QUANTUM_SIM_PROFILE_BINS) {
        return false;
    }
    for (size_t i = 0; i < QUANTUM_SIM_PROFILE_BINS; ++i) {
        out_profile[i] = sim->analytical_profile[i] * sim->wave_screen_exposure;
    }
    return true;
}

bool quantum_sim_get_histogram(const QuantumSim *sim, float *out_hist, size_t out_len) {
    if (!quantum_sim_is_valid(sim)) {
        return false;
    }
    return detector_screen_normalized_histogram(&sim->screen, out_hist, out_len);
}

float quantum_sim_fringe_spacing_m(const QuantumSim *sim) {
    if (!quantum_sim_is_valid(sim)) {
        return 0.0f;
    }
    float lambda_m = sim->params.wavelength_nm * 1e-9f;
    float sep_m = sim->params.slit_separation_um * 1e-6f;
    return wave_fringe_spacing(lambda_m, sep_m, sim->params.screen_distance_m);
}

float quantum_sim_fringe_contrast(const QuantumSim *sim) {
    if (!quantum_sim_is_valid(sim)) {
        return 0.0f;
    }
    return detector_screen_fringe_contrast(&sim->screen);
}

size_t quantum_sim_total_hits(const QuantumSim *sim) {
    if (!quantum_sim_is_valid(sim)) {
        return 0;
    }
    return sim->screen.total_hits;
}

size_t quantum_sim_active_particle_count(const QuantumSim *sim) {
    if (!quantum_sim_is_valid(sim)) {
        return 0;
    }
    size_t count = 0;
    for (size_t i = 0; i < QUANTUM_SIM_MAX_ACTIVE_PARTICLES; ++i) {
        if (sim->particles[i].active) {
            ++count;
        }
    }
    return count;
}
