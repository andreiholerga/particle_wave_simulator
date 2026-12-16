/**
 * @file test_complex_grid.c
 * @brief Unity unit test suite for Layer 1 dynamic ComplexGrid operations.
 */

#include "unity.h"
#include "math/complex_grid.h"
#include <math.h>
#include <stdint.h>

void setUp(void) {}
void tearDown(void) {}

static void test_create_destroy_and_validation(void) {
    ComplexGrid g = complex_grid_create(4, 3);
    TEST_ASSERT_TRUE(complex_grid_is_valid(&g));
    TEST_ASSERT_EQUAL_UINT64(4, (uint64_t)g.width);
    TEST_ASSERT_EQUAL_UINT64(3, (uint64_t)g.height);
    TEST_ASSERT_NOT_NULL(g.data);

    for (size_t y = 0; y < g.height; ++y) {
        for (size_t x = 0; x < g.width; ++x) {
            Complex v = complex_grid_get(&g, x, y);
            TEST_ASSERT_FLOAT_WITHIN(1e-6f, 0.0f, v.real);
            TEST_ASSERT_FLOAT_WITHIN(1e-6f, 0.0f, v.imag);
        }
    }

    complex_grid_destroy(&g);
    TEST_ASSERT_FALSE(complex_grid_is_valid(&g));
    TEST_ASSERT_NULL(g.data);
    TEST_ASSERT_EQUAL_UINT64(0, (uint64_t)g.width);
    TEST_ASSERT_EQUAL_UINT64(0, (uint64_t)g.height);

    /* Safe double destroy and NULL destroy */
    complex_grid_destroy(&g);
    complex_grid_destroy(NULL);
}

static void test_create_invalid_and_overflow(void) {
    ComplexGrid zero_w = complex_grid_create(0, 5);
    TEST_ASSERT_FALSE(complex_grid_is_valid(&zero_w));

    ComplexGrid zero_h = complex_grid_create(5, 0);
    TEST_ASSERT_FALSE(complex_grid_is_valid(&zero_h));

    ComplexGrid mul_overflow = complex_grid_create(SIZE_MAX, 2);
    TEST_ASSERT_FALSE(complex_grid_is_valid(&mul_overflow));

    ComplexGrid byte_overflow = complex_grid_create((SIZE_MAX / sizeof(Complex)) + 1, 1);
    TEST_ASSERT_FALSE(complex_grid_is_valid(&byte_overflow));

    /* Excessively large allocation fails cleanly without crashing */
    ComplexGrid oom_grid = complex_grid_create((size_t)1 << 50, 1);
    TEST_ASSERT_FALSE(complex_grid_is_valid(&oom_grid));

    /* Exercise remaining branches of complex_grid_is_valid */
    TEST_ASSERT_FALSE(complex_grid_is_valid(NULL));
    Complex dummy = {0.0f, 0.0f};
    ComplexGrid zero_width_with_data = {0, 2, &dummy};
    TEST_ASSERT_FALSE(complex_grid_is_valid(&zero_width_with_data));
    ComplexGrid zero_height_with_data = {2, 0, &dummy};
    TEST_ASSERT_FALSE(complex_grid_is_valid(&zero_height_with_data));
}

static void test_get_set_and_bounds(void) {
    ComplexGrid g = complex_grid_create(3, 2);

    TEST_ASSERT_TRUE(complex_grid_in_bounds(&g, 2, 1));
    TEST_ASSERT_FALSE(complex_grid_in_bounds(&g, 3, 1));
    TEST_ASSERT_FALSE(complex_grid_in_bounds(&g, 2, 2));
    TEST_ASSERT_FALSE(complex_grid_in_bounds(NULL, 0, 0));

    TEST_ASSERT_TRUE(complex_grid_set(&g, 2, 1, (Complex){3.5f, -1.25f}));
    Complex val = complex_grid_get(&g, 2, 1);
    TEST_ASSERT_FLOAT_WITHIN(1e-5f, 3.5f, val.real);
    TEST_ASSERT_FLOAT_WITHIN(1e-5f, -1.25f, val.imag);

    TEST_ASSERT_FALSE(complex_grid_set(&g, 3, 0, (Complex){1.0f, 1.0f}));
    TEST_ASSERT_FALSE(complex_grid_set(NULL, 0, 0, (Complex){1.0f, 1.0f}));

    Complex oob = complex_grid_get(&g, 0, 2);
    TEST_ASSERT_FLOAT_WITHIN(1e-6f, 0.0f, oob.real);
    TEST_ASSERT_FLOAT_WITHIN(1e-6f, 0.0f, oob.imag);

    complex_grid_destroy(&g);
}

static void test_fill_and_clear(void) {
    ComplexGrid g = complex_grid_create(2, 2);
    Complex fill_val = {2.0f, -3.0f};
    complex_grid_fill(&g, fill_val);

    for (size_t y = 0; y < g.height; ++y) {
        for (size_t x = 0; x < g.width; ++x) {
            Complex v = complex_grid_get(&g, x, y);
            TEST_ASSERT_FLOAT_WITHIN(1e-5f, 2.0f, v.real);
            TEST_ASSERT_FLOAT_WITHIN(1e-5f, -3.0f, v.imag);
        }
    }

    complex_grid_clear(&g);
    for (size_t y = 0; y < g.height; ++y) {
        for (size_t x = 0; x < g.width; ++x) {
            Complex v = complex_grid_get(&g, x, y);
            TEST_ASSERT_FLOAT_WITHIN(1e-6f, 0.0f, v.real);
            TEST_ASSERT_FLOAT_WITHIN(1e-6f, 0.0f, v.imag);
        }
    }

    /* Safe no-ops on invalid grids */
    complex_grid_fill(NULL, fill_val);
    complex_grid_clear(NULL);
    complex_grid_destroy(&g);
}

static void test_copy_and_clone(void) {
    ComplexGrid src = complex_grid_create(2, 3);
    complex_grid_set(&src, 1, 2, (Complex){4.0f, 5.0f});

    ComplexGrid dst = complex_grid_create(2, 3);
    TEST_ASSERT_TRUE(complex_grid_copy(&dst, &src));
    Complex copied = complex_grid_get(&dst, 1, 2);
    TEST_ASSERT_FLOAT_WITHIN(1e-5f, 4.0f, copied.real);
    TEST_ASSERT_FLOAT_WITHIN(1e-5f, 5.0f, copied.imag);

    ComplexGrid cloned = complex_grid_clone(&src);
    TEST_ASSERT_TRUE(complex_grid_is_valid(&cloned));
    Complex cloned_val = complex_grid_get(&cloned, 1, 2);
    TEST_ASSERT_FLOAT_WITHIN(1e-5f, 4.0f, cloned_val.real);
    TEST_ASSERT_FLOAT_WITHIN(1e-5f, 5.0f, cloned_val.imag);

    /* Dimension mismatch and invalid grids */
    ComplexGrid diff_w = complex_grid_create(3, 3);
    ComplexGrid diff_h = complex_grid_create(2, 4);
    TEST_ASSERT_FALSE(complex_grid_copy(&diff_w, &src));
    TEST_ASSERT_FALSE(complex_grid_copy(&diff_h, &src));
    TEST_ASSERT_FALSE(complex_grid_copy(NULL, &src));
    TEST_ASSERT_FALSE(complex_grid_copy(&dst, NULL));

    ComplexGrid invalid_clone = complex_grid_clone(NULL);
    TEST_ASSERT_FALSE(complex_grid_is_valid(&invalid_clone));

    Complex dummy = {0.0f, 0.0f};
    ComplexGrid oom_src = {(size_t)1 << 50, 1, &dummy};
    ComplexGrid oom_clone = complex_grid_clone(&oom_src);
    TEST_ASSERT_FALSE(complex_grid_is_valid(&oom_clone));

    complex_grid_destroy(&src);
    complex_grid_destroy(&dst);
    complex_grid_destroy(&cloned);
    complex_grid_destroy(&diff_w);
    complex_grid_destroy(&diff_h);
}

static void test_norms_and_scale(void) {
    ComplexGrid g = complex_grid_create(2, 2);
    complex_grid_set(&g, 0, 0, (Complex){3.0f, 4.0f});   /* |z|^2 = 25 */
    complex_grid_set(&g, 1, 1, (Complex){1.0f, -2.0f});  /* |z|^2 = 5  */

    TEST_ASSERT_FLOAT_WITHIN(1e-4f, 30.0f, complex_grid_total_norm_sq(&g));
    TEST_ASSERT_FLOAT_WITHIN(1e-4f, 25.0f, complex_grid_max_abs_sq(&g));

    TEST_ASSERT_TRUE(complex_grid_scale(&g, 0.5f));
    Complex scaled = complex_grid_get(&g, 0, 0);
    TEST_ASSERT_FLOAT_WITHIN(1e-5f, 1.5f, scaled.real);
    TEST_ASSERT_FLOAT_WITHIN(1e-5f, 2.0f, scaled.imag);
    TEST_ASSERT_FLOAT_WITHIN(1e-4f, 7.5f, complex_grid_total_norm_sq(&g));

    TEST_ASSERT_FALSE(complex_grid_scale(&g, NAN));
    TEST_ASSERT_FALSE(complex_grid_scale(&g, INFINITY));
    TEST_ASSERT_FALSE(complex_grid_scale(NULL, 2.0f));
    TEST_ASSERT_FLOAT_WITHIN(1e-6f, 0.0f, complex_grid_total_norm_sq(NULL));
    TEST_ASSERT_FLOAT_WITHIN(1e-6f, 0.0f, complex_grid_max_abs_sq(NULL));

    complex_grid_destroy(&g);
}

int main(void) {
    UNITY_BEGIN();
    RUN_TEST(test_create_destroy_and_validation);
    RUN_TEST(test_create_invalid_and_overflow);
    RUN_TEST(test_get_set_and_bounds);
    RUN_TEST(test_fill_and_clear);
    RUN_TEST(test_copy_and_clone);
    RUN_TEST(test_norms_and_scale);
    return UNITY_END();
}
