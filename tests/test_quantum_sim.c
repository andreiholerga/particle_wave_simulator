/**
 * @file test_quantum_sim.c
 * @brief Unity unit and integration test suite for Layer 2 quantum_sim orchestrator.
 */

#include "unity.h"
#include "services/quantum_sim.h"
#include <math.h>
#include <stdint.h>

void setUp(void) {}
void tearDown(void) {}

static void test_create_destroy_and_config_validation(void) {
    QuantumSim sim = quantum_sim_create(42ULL);
    TEST_ASSERT_TRUE(quantum_sim_is_valid(&sim));
    TEST_ASSERT_TRUE(sim.last_validation.valid);
    TEST_ASSERT_TRUE(quantum_sim_fringe_spacing_m(&sim) > 0.0f);
    TEST_ASSERT_EQUAL_UINT64(0, (uint64_t)quantum_sim_total_hits(&sim));
    TEST_ASSERT_EQUAL_UINT64(0, (uint64_t)quantum_sim_active_particle_count(&sim));

    quantum_sim_destroy(&sim);
    TEST_ASSERT_FALSE(quantum_sim_is_valid(&sim));
    quantum_sim_destroy(&sim);
    quantum_sim_destroy(NULL);

    /* Bad config sizes and OOM */
    QuantumSimConfig bad = quantum_sim_default_config(1ULL);
    bad.pde_width = 8;
    QuantumSim s1 = quantum_sim_create_with_config(&bad, NULL);
    TEST_ASSERT_FALSE(quantum_sim_is_valid(&s1));

    bad = quantum_sim_default_config(1ULL);
    bad.pde_height = 8;
    QuantumSim s2 = quantum_sim_create_with_config(&bad, NULL);
    TEST_ASSERT_FALSE(quantum_sim_is_valid(&s2));

    bad = quantum_sim_default_config(1ULL);
    bad.max_recent_hits = 0;
    QuantumSim s3 = quantum_sim_create_with_config(&bad, NULL);
    TEST_ASSERT_FALSE(quantum_sim_is_valid(&s3));

    bad = quantum_sim_default_config(1ULL);
    bad.screen_half_width_m = NAN;
    QuantumSim s4 = quantum_sim_create_with_config(&bad, NULL);
    TEST_ASSERT_FALSE(quantum_sim_is_valid(&s4));

    bad = quantum_sim_default_config(1ULL);
    bad.screen_half_width_m = 0.0f;
    QuantumSim s5 = quantum_sim_create_with_config(&bad, NULL);
    TEST_ASSERT_FALSE(quantum_sim_is_valid(&s5));

    bad = quantum_sim_default_config(1ULL);
    bad.pde_width = (size_t)1 << 48;
    QuantumSim s_oom_pde = quantum_sim_create_with_config(&bad, NULL);
    TEST_ASSERT_FALSE(quantum_sim_is_valid(&s_oom_pde));

    bad = quantum_sim_default_config(1ULL);
    bad.max_recent_hits = (size_t)1 << 50;
    QuantumSim s_oom_scr = quantum_sim_create_with_config(&bad, NULL);
    TEST_ASSERT_FALSE(quantum_sim_is_valid(&s_oom_scr));

    /* NULL config uses defaults; 16x16 with max slit width exercises slit cell clamping */
    QuantumSim def_null_cfg = quantum_sim_create_with_config(NULL, NULL);
    TEST_ASSERT_TRUE(quantum_sim_is_valid(&def_null_cfg));
    quantum_sim_destroy(&def_null_cfg);

    QuantumSimConfig small_cfg = quantum_sim_default_config(7ULL);
    small_cfg.pde_width = 20;
    small_cfg.pde_height = 16;
    SimParams wide_slit = validation_default_params();
    wide_slit.slit_width_um = SIM_MAX_SLIT_WIDTH_UM;
    wide_slit.slit_separation_um = 400.0f;
    wide_slit.display_mode = SIM_MODE_WAVE;
    QuantumSim small_sim = quantum_sim_create_with_config(&small_cfg, &wide_slit);
    TEST_ASSERT_TRUE(quantum_sim_is_valid(&small_sim));
    /* Step enough times on small grid for sponge absorption to trigger automatic wave re-seeding */
    for (int i = 0; i < 600; ++i) {
        TEST_ASSERT_TRUE(quantum_sim_step(&small_sim, 0.02f));
    }
    TEST_ASSERT_TRUE(quantum_sim_is_valid(&small_sim));
    quantum_sim_destroy(&small_sim);

    /* NULL and broken struct checks */
    QuantumSim invalid = {0};
    TEST_ASSERT_FALSE(quantum_sim_is_valid(NULL));
    TEST_ASSERT_FALSE(quantum_sim_is_valid(&invalid));
    invalid.valid = true;
    TEST_ASSERT_FALSE(quantum_sim_is_valid(&invalid));

    QuantumSim broken = quantum_sim_create(5ULL);
    SamplerCdf saved_cdf = broken.cdf;
    broken.cdf.cdf = NULL;
    TEST_ASSERT_FALSE(quantum_sim_is_valid(&broken));
    broken.cdf = saved_cdf;
    DetectorScreen saved_scr = broken.screen;
    broken.screen.bins = NULL;
    TEST_ASSERT_FALSE(quantum_sim_is_valid(&broken));
    broken.screen = saved_scr;
    quantum_sim_destroy(&broken);

    TEST_ASSERT_FALSE(quantum_sim_set_params(NULL, NULL).valid);
    quantum_sim_reset(NULL);
    quantum_sim_set_paused(NULL, true);
    TEST_ASSERT_FALSE(quantum_sim_step(NULL, 0.016f));
    TEST_ASSERT_FALSE(quantum_sim_step_once(NULL, 0.016f));
    float buf[QUANTUM_SIM_PROFILE_BINS];
    TEST_ASSERT_FALSE(quantum_sim_get_analytical_profile(NULL, buf, QUANTUM_SIM_PROFILE_BINS));
    TEST_ASSERT_FALSE(quantum_sim_get_histogram(NULL, buf, QUANTUM_SIM_PROFILE_BINS));
    TEST_ASSERT_FLOAT_WITHIN(1e-6f, 0.0f, quantum_sim_fringe_spacing_m(NULL));
    TEST_ASSERT_FLOAT_WITHIN(1e-6f, 0.0f, quantum_sim_fringe_contrast(NULL));
    TEST_ASSERT_EQUAL_UINT64(0, (uint64_t)quantum_sim_total_hits(NULL));
    TEST_ASSERT_EQUAL_UINT64(0, (uint64_t)quantum_sim_active_particle_count(NULL));
}

static void test_parameter_updates_and_pause_stepping(void) {
    QuantumSim sim = quantum_sim_create(99ULL);
    TEST_ASSERT_TRUE(quantum_sim_is_valid(&sim));

    /* Invalid parameter update preserves current valid state and records error */
    SimParams bad_p = sim.params;
    bad_p.wavelength_nm = 50.0f;
    ValidationResult r_bad = quantum_sim_set_params(&sim, &bad_p);
    TEST_ASSERT_FALSE(r_bad.valid);
    TEST_ASSERT_FALSE(sim.last_validation.valid);
    TEST_ASSERT_FLOAT_WITHIN(1e-4f, 550.0f, sim.params.wavelength_nm);

    /* Display-only change preserves accumulated state */
    for (int i = 0; i < 30; ++i) {
        TEST_ASSERT_TRUE(quantum_sim_step(&sim, 0.02f));
    }
    size_t hits_before = quantum_sim_total_hits(&sim);
    TEST_ASSERT_TRUE(hits_before > 0);

    SimParams wave_only = sim.params;
    wave_only.display_mode = SIM_MODE_WAVE;
    TEST_ASSERT_TRUE(quantum_sim_set_params(&sim, &wave_only).valid);
    TEST_ASSERT_EQUAL_UINT64((uint64_t)hits_before, (uint64_t)quantum_sim_total_hits(&sim));
    TEST_ASSERT_TRUE(quantum_sim_step(&sim, 0.02f));
    TEST_ASSERT_EQUAL_UINT64((uint64_t)hits_before, (uint64_t)quantum_sim_total_hits(&sim));

    /* Pause / single-step / resume */
    quantum_sim_set_paused(&sim, true);
    float t_paused = sim.elapsed_time;
    TEST_ASSERT_TRUE(quantum_sim_step(&sim, 0.05f));
    TEST_ASSERT_FLOAT_WITHIN(1e-6f, t_paused, sim.elapsed_time);

    TEST_ASSERT_TRUE(quantum_sim_step_once(&sim, 0.05f));
    TEST_ASSERT_FLOAT_WITHIN(1e-5f, t_paused + 0.05f, sim.elapsed_time);

    /* Invalid dt checks */
    TEST_ASSERT_FALSE(quantum_sim_step(&sim, 0.0f));
    TEST_ASSERT_FALSE(quantum_sim_step(&sim, NAN));
    TEST_ASSERT_FALSE(quantum_sim_step_once(&sim, -0.1f));
    TEST_ASSERT_FALSE(quantum_sim_step_once(&sim, INFINITY));

    /* Query bounds checks */
    float profile[QUANTUM_SIM_PROFILE_BINS];
    TEST_ASSERT_TRUE(quantum_sim_get_analytical_profile(&sim, profile, QUANTUM_SIM_PROFILE_BINS));
    TEST_ASSERT_FALSE(quantum_sim_get_analytical_profile(&sim, NULL, QUANTUM_SIM_PROFILE_BINS));
    TEST_ASSERT_FALSE(quantum_sim_get_analytical_profile(&sim, profile, 10));

    float hist[QUANTUM_SIM_PROFILE_BINS];
    TEST_ASSERT_TRUE(quantum_sim_get_histogram(&sim, hist, QUANTUM_SIM_PROFILE_BINS));

    /* Changing physics resets hits and updates analytical profile */
    SimParams single = sim.params;
    single.slit_mode = WAVE_MODE_SINGLE_SLIT;
    single.display_mode = SIM_MODE_PARTICLE;
    single.slit_width_um = 200.0f;
    single.wavelength_nm = 1200.0f;
    TEST_ASSERT_TRUE(quantum_sim_set_params(&sim, &single).valid);
    TEST_ASSERT_EQUAL_UINT64(0, (uint64_t)quantum_sim_total_hits(&sim));
    quantum_sim_set_paused(&sim, false);
    TEST_ASSERT_TRUE(quantum_sim_step(&sim, 0.05f));
    TEST_ASSERT_TRUE(quantum_sim_active_particle_count(&sim) > 0);

    /* Test individual physics field change triggers */
    SimParams p2 = single;
    p2.slit_mode = WAVE_MODE_DOUBLE_SLIT;
    p2.slit_separation_um = 500.0f;
    TEST_ASSERT_TRUE(quantum_sim_set_params(&sim, &p2).valid);

    SimParams p3 = p2;
    p3.wavelength_nm = 500.0f;
    TEST_ASSERT_TRUE(quantum_sim_set_params(&sim, &p3).valid);

    SimParams p4 = p3;
    p4.slit_width_um = 20.0f;
    TEST_ASSERT_TRUE(quantum_sim_set_params(&sim, &p4).valid);

    SimParams p5 = p4;
    p5.screen_distance_m = 2.0f;
    TEST_ASSERT_TRUE(quantum_sim_set_params(&sim, &p5).valid);

    quantum_sim_destroy(&sim);
}

static void test_double_slit_vs_which_way_collapse_and_reseeding(void) {
    QuantumSim sim = quantum_sim_create(20261220ULL);
    TEST_ASSERT_TRUE(quantum_sim_is_valid(&sim));

    /* 1. Double-slit mode: high emission to exercise active particles + slot overflow + wave reseed */
    SimParams dbl = validation_default_params();
    dbl.emission_rate = 1500.0f;
    dbl.display_mode = SIM_MODE_HYBRID;
    dbl.slit_mode = WAVE_MODE_DOUBLE_SLIT;
    TEST_ASSERT_TRUE(quantum_sim_set_params(&sim, &dbl).valid);

    /* Step enough ticks to emit > 2000 particles and let wave reach boundary & re-seed */
    for (int i = 0; i < 400; ++i) {
        TEST_ASSERT_TRUE(quantum_sim_step(&sim, 0.02f));
    }
    TEST_ASSERT_TRUE(quantum_sim_active_particle_count(&sim) > 0);
    TEST_ASSERT_TRUE(quantum_sim_total_hits(&sim) > 1500);
    float contrast_double = quantum_sim_fringe_contrast(&sim);
    TEST_ASSERT_TRUE(contrast_double > 0.65f);

    /* 2. Which-way observer mode: interference fringes collapse */
    SimParams obs = dbl;
    obs.slit_mode = WAVE_MODE_WHICH_WAY;
    TEST_ASSERT_TRUE(quantum_sim_set_params(&sim, &obs).valid);

    for (int i = 0; i < 400; ++i) {
        TEST_ASSERT_TRUE(quantum_sim_step(&sim, 0.02f));
    }
    float contrast_which_way = quantum_sim_fringe_contrast(&sim);
    TEST_ASSERT_TRUE(contrast_which_way < 0.35f);
    TEST_ASSERT_TRUE(contrast_double > contrast_which_way + 0.45f);

    /* 3. Particle-only mode with extreme burst (triggers particle slot fast-forward) */
    SimParams burst = dbl;
    burst.display_mode = SIM_MODE_PARTICLE;
    burst.emission_rate = 2000.0f;
    TEST_ASSERT_TRUE(quantum_sim_set_params(&sim, &burst).valid);
    TEST_ASSERT_TRUE(quantum_sim_step(&sim, 0.25f));
    TEST_ASSERT_TRUE(quantum_sim_total_hits(&sim) >= 200);

    quantum_sim_destroy(&sim);
}

int main(void) {
    UNITY_BEGIN();
    RUN_TEST(test_create_destroy_and_config_validation);
    RUN_TEST(test_parameter_updates_and_pause_stepping);
    RUN_TEST(test_double_slit_vs_which_way_collapse_and_reseeding);
    return UNITY_END();
}
