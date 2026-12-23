/**
 * @file test_quantum_integration.c
 * @brief Layer 2 integration tests for preset configurations, observer collapse contrast,
 *        and extreme boundary inputs.
 */

#include "unity.h"
#include "services/quantum_sim.h"
#include "services/validation.h"
#include <math.h>
#include <stdint.h>

void setUp(void) {}
void tearDown(void) {}

static SimParams make_preset_params(int preset_index) {
    SimParams p = validation_default_params();
    if (preset_index == 0) {
        p.wavelength_nm = 550.0f;
        p.slit_width_um = 20.0f;
        p.slit_separation_um = 100.0f;
        p.screen_distance_m = 1.5f;
        p.emission_rate = 160.0f;
        p.slit_mode = WAVE_MODE_DOUBLE_SLIT;
        p.display_mode = SIM_MODE_PARTICLE;
    } else if (preset_index == 1) {
        p.wavelength_nm = 520.0f;
        p.slit_width_um = 35.0f;
        p.slit_separation_um = 100.0f;
        p.screen_distance_m = 1.8f;
        p.emission_rate = 140.0f;
        p.slit_mode = WAVE_MODE_SINGLE_SLIT;
        p.display_mode = SIM_MODE_PARTICLE;
    } else if (preset_index == 2) {
        p.wavelength_nm = 550.0f;
        p.slit_width_um = 20.0f;
        p.slit_separation_um = 100.0f;
        p.screen_distance_m = 1.5f;
        p.emission_rate = 180.0f;
        p.slit_mode = WAVE_MODE_WHICH_WAY;
        p.display_mode = SIM_MODE_PARTICLE;
    } else {
        p.wavelength_nm = 380.0f;
        p.slit_width_um = 15.0f;
        p.slit_separation_um = 180.0f;
        p.screen_distance_m = 2.2f;
        p.emission_rate = 240.0f;
        p.slit_mode = WAVE_MODE_DOUBLE_SLIT;
        p.display_mode = SIM_MODE_PARTICLE;
    }
    return p;
}

static void assert_profile_symmetric_and_bounded(const float *buf, size_t len) {
    for (size_t i = 0; i < len; ++i) {
        TEST_ASSERT_TRUE(validation_is_finite(buf[i]));
        TEST_ASSERT_TRUE(buf[i] >= 0.0f);
        TEST_ASSERT_TRUE(buf[i] <= 1.0001f);
        float mirror = buf[len - 1U - i];
        TEST_ASSERT_FLOAT_WITHIN(0.05f, mirror, buf[i]);
    }
}

static float pearson_correlation(const float *a, const float *b, size_t len) {
    double sum_a = 0.0;
    double sum_b = 0.0;
    for (size_t i = 0; i < len; ++i) {
        sum_a += (double)a[i];
        sum_b += (double)b[i];
    }
    double mean_a = sum_a / (double)len;
    double mean_b = sum_b / (double)len;
    double num = 0.0;
    double da = 0.0;
    double db = 0.0;
    for (size_t i = 0; i < len; ++i) {
        double xa = (double)a[i] - mean_a;
        double xb = (double)b[i] - mean_b;
        num += xa * xb;
        da += xa * xa;
        db += xb * xb;
    }
    if (da <= 1e-12 || db <= 1e-12) {
        return 0.0f;
    }
    return (float)(num / sqrt(da * db));
}

static void test_preset_configs_end_to_end(void) {
    float analytical[QUANTUM_SIM_PROFILE_BINS];
    float hist[QUANTUM_SIM_PROFILE_BINS];

    /* Preset fringe spacings: preset 0 (550nm*1.5m/100um = 8.25mm), preset 3 (380nm*2.2m/180um) */
    const float expected_spacing_m[4] = {
        8.25e-3f,
        9.36e-3f,
        8.25e-3f,
        (380e-9f * 2.2f) / 180e-6f
    };

    for (int preset = 0; preset < 4; ++preset) {
        SimParams p = make_preset_params(preset);
        TEST_ASSERT_TRUE(validation_check_params(&p).valid);

        /* Boost emission during test to gather statistical histogram rapidly */
        p.emission_rate = 1200.0f;

        QuantumSimConfig cfg = quantum_sim_default_config(20261224ULL + (uint64_t)preset);
        QuantumSim sim_a = quantum_sim_create_with_config(&cfg, &p);
        QuantumSim sim_b = quantum_sim_create_with_config(&cfg, &p);
        TEST_ASSERT_TRUE(quantum_sim_is_valid(&sim_a));
        TEST_ASSERT_TRUE(quantum_sim_is_valid(&sim_b));

        TEST_ASSERT_FLOAT_WITHIN(1e-6f, expected_spacing_m[preset], quantum_sim_fringe_spacing_m(&sim_a));

        TEST_ASSERT_TRUE(quantum_sim_get_analytical_profile(&sim_a, analytical, QUANTUM_SIM_PROFILE_BINS));
        assert_profile_symmetric_and_bounded(analytical, QUANTUM_SIM_PROFILE_BINS);

        for (int tick = 0; tick < 250; ++tick) {
            TEST_ASSERT_TRUE(quantum_sim_step(&sim_a, 0.02f));
            TEST_ASSERT_TRUE(quantum_sim_step(&sim_b, 0.02f));
        }

        /* Deterministic PRNG + PDE repeatability across identically seeded runs */
        TEST_ASSERT_EQUAL_UINT64((uint64_t)quantum_sim_total_hits(&sim_a),
                                (uint64_t)quantum_sim_total_hits(&sim_b));
        TEST_ASSERT_FLOAT_WITHIN(1e-6f,
                                 quantum_sim_fringe_contrast(&sim_a),
                                 quantum_sim_fringe_contrast(&sim_b));
        TEST_ASSERT_TRUE(quantum_sim_total_hits(&sim_a) > 1000U);

        /* Accumulated Monte Carlo histogram matches Fraunhofer analytical intensity */
        TEST_ASSERT_TRUE(quantum_sim_get_histogram(&sim_a, hist, QUANTUM_SIM_PROFILE_BINS));
        float corr = pearson_correlation(analytical, hist, QUANTUM_SIM_PROFILE_BINS);
        TEST_ASSERT_TRUE(corr > 0.90f);

        /* PDE energy remains positive and finite */
        float norm = pde_solver_total_probability(&sim_a.pde);
        TEST_ASSERT_TRUE(validation_is_finite(norm) && norm > 0.0f);

        quantum_sim_destroy(&sim_a);
        quantum_sim_destroy(&sim_b);
    }
}

static void test_observer_collapse_vs_interference_contrast_ratio(void) {
    SimParams base = make_preset_params(0);
    base.slit_separation_um = 120.0f;
    base.emission_rate = 1600.0f;
    base.display_mode = SIM_MODE_PARTICLE;

    QuantumSim sim = quantum_sim_create(98765ULL);
    TEST_ASSERT_TRUE(quantum_sim_is_valid(&sim));
    TEST_ASSERT_TRUE(quantum_sim_set_params(&sim, &base).valid);

    for (int i = 0; i < 350; ++i) {
        TEST_ASSERT_TRUE(quantum_sim_step(&sim, 0.02f));
    }
    size_t coherent_hits = quantum_sim_total_hits(&sim);
    float contrast_coherent = quantum_sim_fringe_contrast(&sim);
    TEST_ASSERT_TRUE(coherent_hits > 2000U);
    TEST_ASSERT_TRUE(contrast_coherent > 0.70f);

    /* Switching to which-way observer collapses interference while resetting accumulated hits */
    SimParams observed = base;
    observed.slit_mode = WAVE_MODE_WHICH_WAY;
    TEST_ASSERT_TRUE(quantum_sim_set_params(&sim, &observed).valid);
    TEST_ASSERT_EQUAL_UINT64(0U, (uint64_t)quantum_sim_total_hits(&sim));

    for (int i = 0; i < 350; ++i) {
        TEST_ASSERT_TRUE(quantum_sim_step(&sim, 0.02f));
    }
    float contrast_observed = quantum_sim_fringe_contrast(&sim);
    float safe_denom = (contrast_observed > 0.01f) ? contrast_observed : 0.01f;
    float contrast_ratio = contrast_coherent / safe_denom;

    TEST_ASSERT_TRUE(contrast_observed < 0.30f);
    TEST_ASSERT_TRUE(contrast_coherent - contrast_observed > 0.50f);
    TEST_ASSERT_TRUE(contrast_ratio > 2.5f);

    /* Single-slit envelope shows smooth central lobe and zero fringe visibility collapse */
    SimParams single = observed;
    single.slit_mode = WAVE_MODE_SINGLE_SLIT;
    TEST_ASSERT_TRUE(quantum_sim_set_params(&sim, &single).valid);
    for (int i = 0; i < 200; ++i) {
        TEST_ASSERT_TRUE(quantum_sim_step(&sim, 0.02f));
    }
    TEST_ASSERT_TRUE(quantum_sim_total_hits(&sim) > 1000U);
    TEST_ASSERT_TRUE(validation_is_finite(quantum_sim_fringe_contrast(&sim)));

    quantum_sim_destroy(&sim);
}

static void test_extreme_boundary_inputs_and_recovery(void) {
    /* 1. Minimum physical bounds */
    SimParams min_p;
    min_p.wavelength_nm = SIM_MIN_WAVELENGTH_NM;
    min_p.slit_width_um = SIM_MIN_SLIT_WIDTH_UM;
    min_p.slit_separation_um = SIM_MIN_SLIT_SEPARATION_UM;
    min_p.screen_distance_m = SIM_MIN_SCREEN_DISTANCE_M;
    min_p.emission_rate = SIM_MIN_EMISSION_RATE;
    min_p.slit_mode = WAVE_MODE_DOUBLE_SLIT;
    min_p.display_mode = SIM_MODE_WAVE;
    TEST_ASSERT_TRUE(validation_check_params(&min_p).valid);

    QuantumSimConfig cfg = quantum_sim_default_config(1111ULL);
    QuantumSim sim = quantum_sim_create_with_config(&cfg, &min_p);
    TEST_ASSERT_TRUE(quantum_sim_is_valid(&sim));
    for (int i = 0; i < 120; ++i) {
        TEST_ASSERT_TRUE(quantum_sim_step(&sim, 0.02f));
    }
    TEST_ASSERT_TRUE(validation_is_finite(pde_solver_total_probability(&sim.pde)));
    TEST_ASSERT_TRUE(quantum_sim_fringe_spacing_m(&sim) > 0.0f);

    /* 2. Maximum physical bounds */
    SimParams max_p;
    max_p.wavelength_nm = SIM_MAX_WAVELENGTH_NM;
    max_p.slit_width_um = SIM_MAX_SLIT_WIDTH_UM;
    max_p.slit_separation_um = SIM_MAX_SLIT_SEPARATION_UM;
    max_p.screen_distance_m = SIM_MAX_SCREEN_DISTANCE_M;
    max_p.emission_rate = SIM_MAX_EMISSION_RATE;
    max_p.slit_mode = WAVE_MODE_DOUBLE_SLIT;
    max_p.display_mode = SIM_MODE_PARTICLE;
    TEST_ASSERT_TRUE(quantum_sim_set_params(&sim, &max_p).valid);
    for (int i = 0; i < 150; ++i) {
        TEST_ASSERT_TRUE(quantum_sim_step(&sim, 0.03f));
    }
    TEST_ASSERT_TRUE(quantum_sim_active_particle_count(&sim) <= QUANTUM_SIM_MAX_ACTIVE_PARTICLES);
    TEST_ASSERT_TRUE(quantum_sim_total_hits(&sim) > 500U);
    TEST_ASSERT_FLOAT_WITHIN(1e-5f, 6.0e-3f, quantum_sim_fringe_spacing_m(&sim));

    /* 3. Tightest non-overlapping slits vs overlapping rejection */
    SimParams tight_valid = max_p;
    tight_valid.slit_width_um = SIM_MAX_SLIT_WIDTH_UM;
    tight_valid.slit_separation_um = SIM_MAX_SLIT_WIDTH_UM + 1.0f;
    TEST_ASSERT_TRUE(quantum_sim_set_params(&sim, &tight_valid).valid);

    SimParams overlap = tight_valid;
    overlap.slit_separation_um = SIM_MAX_SLIT_WIDTH_UM;
    ValidationResult res_overlap = quantum_sim_set_params(&sim, &overlap);
    TEST_ASSERT_FALSE(res_overlap.valid);
    TEST_ASSERT_EQUAL_INT(VAL_ERR_SLITS_OVERLAP, res_overlap.code);
    /* Active separation remains untouched */
    TEST_ASSERT_FLOAT_WITHIN(1e-4f, SIM_MAX_SLIT_WIDTH_UM + 1.0f, sim.params.slit_separation_um);

    /* Single slit permits min separation even with max slit width */
    overlap.slit_mode = WAVE_MODE_SINGLE_SLIT;
    overlap.slit_separation_um = SIM_MIN_SLIT_SEPARATION_UM;
    TEST_ASSERT_TRUE(quantum_sim_set_params(&sim, &overlap).valid);

    /* 4. Poisoned non-finite / out-of-range inputs never crash and preserve state */
    SimParams poison;
    poison.wavelength_nm = -INFINITY;
    poison.slit_width_um = 1e30f;
    poison.slit_separation_um = NAN;
    poison.screen_distance_m = -50.0f;
    poison.emission_rate = INFINITY;
    poison.slit_mode = (WaveSlitMode)99;
    poison.display_mode = (SimDisplayMode)-3;

    ValidationResult res_poison = quantum_sim_set_params(&sim, &poison);
    TEST_ASSERT_FALSE(res_poison.valid);
    TEST_ASSERT_FLOAT_WITHIN(1e-4f, SIM_MAX_SLIT_WIDTH_UM, sim.params.slit_width_um);

    /* Constructor sanitizes extreme/poisoned initial parameters safely */
    QuantumSim sanitized_sim = quantum_sim_create_with_config(&cfg, &poison);
    TEST_ASSERT_TRUE(quantum_sim_is_valid(&sanitized_sim));
    TEST_ASSERT_TRUE(validation_check_params(&sanitized_sim.params).valid);
    TEST_ASSERT_TRUE(quantum_sim_step(&sanitized_sim, 1e-4f));
    TEST_ASSERT_FALSE(quantum_sim_step(&sanitized_sim, 0.0f));
    TEST_ASSERT_FALSE(quantum_sim_step(&sanitized_sim, -1.0f));
    TEST_ASSERT_FALSE(quantum_sim_step(&sanitized_sim, NAN));
    TEST_ASSERT_FALSE(quantum_sim_step(&sanitized_sim, INFINITY));

    quantum_sim_destroy(&sanitized_sim);
    quantum_sim_destroy(&sim);
}

int main(void) {
    UNITY_BEGIN();
    RUN_TEST(test_preset_configs_end_to_end);
    RUN_TEST(test_observer_collapse_vs_interference_contrast_ratio);
    RUN_TEST(test_extreme_boundary_inputs_and_recovery);
    return UNITY_END();
}
