/**
 * @file test_pde_solver.c
 * @brief Unity unit test suite for Layer 1 2D Schrodinger PDE solver.
 */

#include "unity.h"
#include "math/pde_solver.h"
#include <math.h>
#include <stdint.h>

void setUp(void) {}
void tearDown(void) {}

static void test_config_and_lifecycle_validation(void) {
    PdeConfig def = pde_config_default();
    TEST_ASSERT_TRUE(pde_config_is_valid(&def));
    TEST_ASSERT_FALSE(pde_config_is_valid(NULL));

    PdeConfig bad = def;
    bad.width = 2;
    TEST_ASSERT_FALSE(pde_config_is_valid(&bad));

    bad = def;
    bad.height = 2;
    TEST_ASSERT_FALSE(pde_config_is_valid(&bad));

    bad = def;
    bad.dx = 0.0f;
    TEST_ASSERT_FALSE(pde_config_is_valid(&bad));

    bad = def;
    bad.dt = -0.01f;
    TEST_ASSERT_FALSE(pde_config_is_valid(&bad));

    bad = def;
    bad.diffusion = NAN;
    TEST_ASSERT_FALSE(pde_config_is_valid(&bad));

    bad = def;
    bad.sponge_strength = NAN;
    TEST_ASSERT_FALSE(pde_config_is_valid(&bad));

    bad = def;
    bad.sponge_strength = -0.1f;
    TEST_ASSERT_FALSE(pde_config_is_valid(&bad));

    bad = def;
    bad.sponge_strength = 1.1f;
    TEST_ASSERT_FALSE(pde_config_is_valid(&bad));

    bad = def;
    bad.sponge_width = 33;
    TEST_ASSERT_FALSE(pde_config_is_valid(&bad));

    bad = def;
    bad.width = 100;
    bad.height = 10;
    bad.sponge_width = 6;
    TEST_ASSERT_FALSE(pde_config_is_valid(&bad));

    /* Overflow and OOM creation checks */
    PdeConfig overflow_mul = def;
    overflow_mul.width = SIZE_MAX;
    overflow_mul.height = 3;
    overflow_mul.sponge_width = 0;
    PdeSolver s_ov1 = pde_solver_create(&overflow_mul);
    TEST_ASSERT_FALSE(pde_solver_is_valid(&s_ov1));

    PdeConfig overflow_bytes = def;
    overflow_bytes.width = (SIZE_MAX / 56) + 1;
    overflow_bytes.height = 3;
    overflow_bytes.sponge_width = 0;
    PdeSolver s_ov2 = pde_solver_create(&overflow_bytes);
    TEST_ASSERT_FALSE(pde_solver_is_valid(&s_ov2));

    PdeConfig oom_cfg = def;
    oom_cfg.width = (size_t)1 << 48;
    oom_cfg.height = 3;
    oom_cfg.sponge_width = 0;
    PdeSolver s_oom = pde_solver_create(&oom_cfg);
    TEST_ASSERT_FALSE(pde_solver_is_valid(&s_oom));

    PdeSolver s_bad = pde_solver_create(NULL);
    TEST_ASSERT_FALSE(pde_solver_is_valid(&s_bad));

    /* Remaining branches of pde_solver_is_valid */
    Complex dummy_c = {0.0f, 0.0f};
    float dummy_f = 0.0f;
    TEST_ASSERT_FALSE(pde_solver_is_valid(NULL));
    PdeSolver partial = {0};
    partial.width = 2;
    partial.height = 3;
    TEST_ASSERT_FALSE(pde_solver_is_valid(&partial));
    partial.width = 3;
    partial.height = 2;
    TEST_ASSERT_FALSE(pde_solver_is_valid(&partial));
    partial.height = 3;
    TEST_ASSERT_FALSE(pde_solver_is_valid(&partial));
    partial.psi.data = &dummy_c;
    TEST_ASSERT_FALSE(pde_solver_is_valid(&partial));
    partial.potential = &dummy_f;
    TEST_ASSERT_FALSE(pde_solver_is_valid(&partial));

    pde_solver_destroy(NULL);
}

static void test_potential_reset_and_wavepacket_validation(void) {
    PdeConfig cfg = pde_config_default();
    cfg.width = 16;
    cfg.height = 16;
    cfg.sponge_width = 2;
    PdeSolver solver = pde_solver_create(&cfg);
    TEST_ASSERT_TRUE(pde_solver_is_valid(&solver));

    TEST_ASSERT_TRUE(pde_solver_set_potential(&solver, 4, 5, 12.5f));
    TEST_ASSERT_FLOAT_WITHIN(1e-5f, 12.5f, pde_solver_get_potential(&solver, 4, 5));

    TEST_ASSERT_FALSE(pde_solver_set_potential(NULL, 0, 0, 1.0f));
    TEST_ASSERT_FALSE(pde_solver_set_potential(&solver, 16, 0, 1.0f));
    TEST_ASSERT_FALSE(pde_solver_set_potential(&solver, 0, 16, 1.0f));
    TEST_ASSERT_FALSE(pde_solver_set_potential(&solver, 0, 0, -1.0f));
    TEST_ASSERT_FALSE(pde_solver_set_potential(&solver, 0, 0, NAN));

    TEST_ASSERT_FLOAT_WITHIN(1e-6f, 0.0f, pde_solver_get_potential(NULL, 0, 0));
    TEST_ASSERT_FLOAT_WITHIN(1e-6f, 0.0f, pde_solver_get_potential(&solver, 16, 0));
    TEST_ASSERT_FLOAT_WITHIN(1e-6f, 0.0f, pde_solver_get_potential(&solver, 0, 16));

    pde_solver_clear_potential(&solver);
    TEST_ASSERT_FLOAT_WITHIN(1e-6f, 0.0f, pde_solver_get_potential(&solver, 4, 5));
    pde_solver_clear_potential(NULL);

    TEST_ASSERT_FALSE(pde_solver_seed_wavepacket(NULL, vec2_create(8, 8), vec2_create(1, 0), 2.0f, 1.0f));
    TEST_ASSERT_FALSE(pde_solver_seed_wavepacket(&solver, vec2_create(NAN, 8), vec2_create(1, 0), 2.0f, 1.0f));
    TEST_ASSERT_FALSE(pde_solver_seed_wavepacket(&solver, vec2_create(8, 8), vec2_create(1, INFINITY), 2.0f, 1.0f));
    TEST_ASSERT_FALSE(pde_solver_seed_wavepacket(&solver, vec2_create(8, 8), vec2_create(1, 0), 0.0f, 1.0f));
    TEST_ASSERT_FALSE(pde_solver_seed_wavepacket(&solver, vec2_create(8, 8), vec2_create(1, 0), 2.0f, NAN));

    TEST_ASSERT_TRUE(pde_solver_seed_wavepacket(&solver, vec2_create(8.0f, 8.0f), vec2_create(1.0f, 0.0f), 2.5f, 1.0f));
    TEST_ASSERT_TRUE(pde_solver_total_probability(&solver) > 1.0f);

    TEST_ASSERT_TRUE(pde_solver_step(&solver));
    TEST_ASSERT_EQUAL_UINT64(1, (uint64_t)solver.step_count);
    TEST_ASSERT_FLOAT_WITHIN(1e-6f, cfg.dt, solver.sim_time);

    pde_solver_reset(&solver);
    TEST_ASSERT_FLOAT_WITHIN(1e-6f, 0.0f, pde_solver_total_probability(&solver));
    TEST_ASSERT_FLOAT_WITHIN(1e-6f, 0.0f, solver.sim_time);
    TEST_ASSERT_EQUAL_UINT64(0, (uint64_t)solver.step_count);
    pde_solver_reset(NULL);

    TEST_ASSERT_FALSE(pde_solver_step(NULL));
    TEST_ASSERT_FALSE(pde_solver_step_n(NULL, 5));
    TEST_ASSERT_FLOAT_WITHIN(1e-6f, 0.0f, pde_solver_total_probability(NULL));

    float col[16] = {0};
    TEST_ASSERT_FALSE(pde_solver_intensity_column(NULL, 0, col, 16));
    TEST_ASSERT_FALSE(pde_solver_intensity_column(&solver, 16, col, 16));
    TEST_ASSERT_FALSE(pde_solver_intensity_column(&solver, 0, NULL, 16));
    TEST_ASSERT_FALSE(pde_solver_intensity_column(&solver, 0, col, 15));

    pde_solver_destroy(&solver);
}

static void test_free_space_probability_conservation(void) {
    /* Without boundary damping, RK4 must closely conserve total probability */
    PdeConfig cfg = pde_config_default();
    cfg.width = 40;
    cfg.height = 40;
    cfg.dx = 1.0f;
    cfg.dt = 0.04f;
    cfg.diffusion = 0.5f;
    cfg.sponge_width = 0;
    cfg.sponge_strength = 0.0f;

    PdeSolver solver = pde_solver_create(&cfg);
    TEST_ASSERT_TRUE(pde_solver_is_valid(&solver));

    TEST_ASSERT_TRUE(pde_solver_seed_wavepacket(
        &solver, vec2_create(16.0f, 20.0f), vec2_create(0.8f, 0.0f), 3.0f, 1.0f));
    complex_grid_scale(&solver.psi, 1.0f / sqrtf(pde_solver_total_probability(&solver)));

    float p0 = pde_solver_total_probability(&solver);
    TEST_ASSERT_FLOAT_WITHIN(1e-5f, 1.0f, p0);

    TEST_ASSERT_TRUE(pde_solver_step_n(&solver, 40));
    float p_after = pde_solver_total_probability(&solver);
    TEST_ASSERT_FLOAT_WITHIN(1e-3f, p0, p_after);

    /* Wavepacket should propagate rightward (+x) */
    float col_left[40];
    float col_right[40];
    TEST_ASSERT_TRUE(pde_solver_intensity_column(&solver, 14, col_left, 40));
    TEST_ASSERT_TRUE(pde_solver_intensity_column(&solver, 19, col_right, 40));
    float sum_left = 0.0f;
    float sum_right = 0.0f;
    for (size_t y = 0; y < 40; ++y) {
        sum_left += col_left[y];
        sum_right += col_right[y];
    }
    TEST_ASSERT_TRUE(sum_right > sum_left);

    pde_solver_destroy(&solver);
}

static void test_absorbing_boundary_damping(void) {
    /* Packet launched straight into the right sponge layer must lose norm via absorption */
    PdeConfig cfg = pde_config_default();
    cfg.width = 32;
    cfg.height = 32;
    cfg.dx = 1.0f;
    cfg.dt = 0.05f;
    cfg.diffusion = 0.5f;
    cfg.sponge_width = 6;
    cfg.sponge_strength = 0.25f;

    PdeSolver solver = pde_solver_create(&cfg);
    TEST_ASSERT_TRUE(pde_solver_is_valid(&solver));

    TEST_ASSERT_TRUE(pde_solver_seed_wavepacket(
        &solver, vec2_create(23.0f, 16.0f), vec2_create(1.5f, 0.0f), 2.5f, 1.0f));
    float p0 = pde_solver_total_probability(&solver);

    TEST_ASSERT_TRUE(pde_solver_step_n(&solver, 120));
    float p_after = pde_solver_total_probability(&solver);
    TEST_ASSERT_TRUE(p_after < 0.5f * p0);

    pde_solver_destroy(&solver);
}

static void test_slit_barrier_validation(void) {
    PdeConfig cfg = pde_config_default();
    cfg.width = 24;
    cfg.height = 20;
    cfg.sponge_width = 2;
    PdeSolver solver = pde_solver_create(&cfg);
    TEST_ASSERT_TRUE(pde_solver_is_valid(&solver));

    PdeSlitBarrier valid = {10, 2, 2, 3, 9, 25.0f};
    TEST_ASSERT_FALSE(pde_solver_build_slit_barrier(NULL, &valid));
    TEST_ASSERT_FALSE(pde_solver_build_slit_barrier(&solver, NULL));

    PdeSlitBarrier bad = valid;
    bad.thickness = 0;
    TEST_ASSERT_FALSE(pde_solver_build_slit_barrier(&solver, &bad));

    bad = valid;
    bad.barrier_x = 24;
    TEST_ASSERT_FALSE(pde_solver_build_slit_barrier(&solver, &bad));

    bad = valid;
    bad.barrier_x = 22;
    bad.thickness = 3;
    TEST_ASSERT_FALSE(pde_solver_build_slit_barrier(&solver, &bad));

    bad = valid;
    bad.slit_count = 3;
    TEST_ASSERT_FALSE(pde_solver_build_slit_barrier(&solver, &bad));

    bad = valid;
    bad.slit_width = 0;
    TEST_ASSERT_FALSE(pde_solver_build_slit_barrier(&solver, &bad));

    bad = valid;
    bad.slit_width = 20;
    TEST_ASSERT_FALSE(pde_solver_build_slit_barrier(&solver, &bad));

    bad = valid;
    bad.barrier_potential = 0.0f;
    TEST_ASSERT_FALSE(pde_solver_build_slit_barrier(&solver, &bad));

    bad = valid;
    bad.barrier_potential = NAN;
    TEST_ASSERT_FALSE(pde_solver_build_slit_barrier(&solver, &bad));

    bad = valid;
    bad.slit_separation = 3; /* <= slit_width: no central divider */
    TEST_ASSERT_FALSE(pde_solver_build_slit_barrier(&solver, &bad));

    bad = valid;
    bad.slit_separation = 18; /* 18 + 3 = 21 > height(20) */
    TEST_ASSERT_FALSE(pde_solver_build_slit_barrier(&solver, &bad));

    pde_solver_destroy(&solver);
}

static void test_single_and_double_slit_barriers(void) {
    PdeConfig cfg = pde_config_default();
    cfg.width = 48;
    cfg.height = 32;
    cfg.sponge_width = 4;
    cfg.sponge_strength = 0.15f;
    PdeSolver solver = pde_solver_create(&cfg);
    TEST_ASSERT_TRUE(pde_solver_is_valid(&solver));

    /* Single slit of width 4 centered on height 32 => open rows [14, 18) */
    TEST_ASSERT_TRUE(pde_solver_build_single_slit(&solver, 20, 2, 4, 20.0f));
    TEST_ASSERT_FLOAT_WITHIN(1e-5f, 20.0f, pde_solver_get_potential(&solver, 20, 13));
    TEST_ASSERT_FLOAT_WITHIN(1e-5f, 0.0f, pde_solver_get_potential(&solver, 20, 14));
    TEST_ASSERT_FLOAT_WITHIN(1e-5f, 0.0f, pde_solver_get_potential(&solver, 21, 17));
    TEST_ASSERT_FLOAT_WITHIN(1e-5f, 20.0f, pde_solver_get_potential(&solver, 21, 18));
    TEST_ASSERT_FLOAT_WITHIN(1e-5f, 0.0f, pde_solver_get_potential(&solver, 19, 0));

    /* Double slit: width 4, separation 12 => span 16, open rows [8, 12) and [20, 24) */
    TEST_ASSERT_TRUE(pde_solver_build_double_slit(&solver, 20, 2, 4, 12, 20.0f));
    TEST_ASSERT_FLOAT_WITHIN(1e-5f, 20.0f, pde_solver_get_potential(&solver, 20, 7));
    TEST_ASSERT_FLOAT_WITHIN(1e-5f, 0.0f, pde_solver_get_potential(&solver, 20, 8));
    TEST_ASSERT_FLOAT_WITHIN(1e-5f, 0.0f, pde_solver_get_potential(&solver, 21, 11));
    TEST_ASSERT_FLOAT_WITHIN(1e-5f, 20.0f, pde_solver_get_potential(&solver, 20, 12));
    TEST_ASSERT_FLOAT_WITHIN(1e-5f, 20.0f, pde_solver_get_potential(&solver, 20, 16));
    TEST_ASSERT_FLOAT_WITHIN(1e-5f, 0.0f, pde_solver_get_potential(&solver, 20, 20));
    TEST_ASSERT_FLOAT_WITHIN(1e-5f, 0.0f, pde_solver_get_potential(&solver, 21, 23));
    TEST_ASSERT_FLOAT_WITHIN(1e-5f, 20.0f, pde_solver_get_potential(&solver, 21, 24));

    /* Launch a wide wavepacket centered on the symmetry axis y = 15.5 toward the double slit */
    TEST_ASSERT_TRUE(pde_solver_seed_wavepacket(
        &solver, vec2_create(12.0f, 15.5f), vec2_create(1.6f, 0.0f), 6.0f, 1.0f));
    TEST_ASSERT_TRUE(pde_solver_step_n(&solver, 120));

    float transmitted[32] = {0};
    TEST_ASSERT_TRUE(pde_solver_intensity_column(&solver, 26, transmitted, 32));
    float total_transmitted = 0.0f;
    for (size_t y = 0; y < 32; ++y) {
        total_transmitted += transmitted[y];
        TEST_ASSERT_FLOAT_WITHIN(1e-4f, transmitted[y], transmitted[31 - y]);
    }
    TEST_ASSERT_TRUE(total_transmitted > 0.05f);

    pde_solver_destroy(&solver);
}

int main(void) {
    UNITY_BEGIN();
    RUN_TEST(test_config_and_lifecycle_validation);
    RUN_TEST(test_potential_reset_and_wavepacket_validation);
    RUN_TEST(test_free_space_probability_conservation);
    RUN_TEST(test_absorbing_boundary_damping);
    RUN_TEST(test_slit_barrier_validation);
    RUN_TEST(test_single_and_double_slit_barriers);
    return UNITY_END();
}
