/**
 * @file test_complex.c
 * @brief Unity unit test suite for the Layer 1 complex number library.
 */

#include "unity.h"
#include "math/complex.h"
#include <math.h>

void setUp(void) {}
void tearDown(void) {}

static void test_add_complex(void) {
    Complex res = add_complex((Complex){1.0f, 1.0f}, (Complex){1.0f, -1.0f});
    TEST_ASSERT_FLOAT_WITHIN(1e-5f, 2.0f, res.real);
    TEST_ASSERT_FLOAT_WITHIN(1e-5f, 0.0f, res.imag);
}

static void test_subtract_complex(void) {
    Complex res = subtract_complex((Complex){1.0f, 1.0f}, (Complex){1.0f, -1.0f});
    TEST_ASSERT_FLOAT_WITHIN(1e-5f, 0.0f, res.real);
    TEST_ASSERT_FLOAT_WITHIN(1e-5f, 2.0f, res.imag);
}

static void test_multiply_complex(void) {
    Complex res = multiply_complex((Complex){2.0f, 5.0f}, (Complex){4.0f, -3.0f});
    TEST_ASSERT_FLOAT_WITHIN(1e-5f, 23.0f, res.real);
    TEST_ASSERT_FLOAT_WITHIN(1e-5f, 14.0f, res.imag);
}

static void test_divide_complex_general(void) {
    Complex res = divide_complex((Complex){2.0f, 5.0f}, (Complex){4.0f, -1.0f});
    TEST_ASSERT_FLOAT_WITHIN(1e-4f, 3.0f / 17.0f, res.real);
    TEST_ASSERT_FLOAT_WITHIN(1e-4f, 22.0f / 17.0f, res.imag);
}

static void test_divide_complex_purely_real_and_imag(void) {
    Complex real_div = divide_complex((Complex){6.0f, 4.0f}, (Complex){2.0f, 0.0f});
    TEST_ASSERT_FLOAT_WITHIN(1e-4f, 3.0f, real_div.real);
    TEST_ASSERT_FLOAT_WITHIN(1e-4f, 2.0f, real_div.imag);

    Complex imag_div = divide_complex((Complex){4.0f, 6.0f}, (Complex){0.0f, 2.0f});
    TEST_ASSERT_FLOAT_WITHIN(1e-4f, 3.0f, imag_div.real);
    TEST_ASSERT_FLOAT_WITHIN(1e-4f, -2.0f, imag_div.imag);
}

static void test_divide_complex_by_zero(void) {
    Complex res = divide_complex((Complex){2.0f, 5.0f}, (Complex){0.0f, 0.0f});
    TEST_ASSERT_TRUE(isinf(res.real));
    TEST_ASSERT_TRUE(isinf(res.imag));
}

static void test_abs_complex(void) {
    TEST_ASSERT_FLOAT_WITHIN(1e-4f, 5.0f, abs_complex((Complex){3.0f, 4.0f}));
    TEST_ASSERT_FLOAT_WITHIN(1e-2f, 5.39f, abs_complex((Complex){2.0f, 5.0f}));
    TEST_ASSERT_FLOAT_WITHIN(1e-5f, 0.0f, abs_complex((Complex){0.0f, 0.0f}));
}

static void test_abs_sq_complex(void) {
    TEST_ASSERT_FLOAT_WITHIN(1e-5f, 29.0f, abs_sq_complex((Complex){2.0f, 5.0f}));
    TEST_ASSERT_FLOAT_WITHIN(1e-5f, 0.0f, abs_sq_complex((Complex){0.0f, 0.0f}));
}

static void test_arg_complex(void) {
    TEST_ASSERT_FLOAT_WITHIN(1e-2f, 1.19f, arg_complex((Complex){2.0f, 5.0f}));
    TEST_ASSERT_FLOAT_WITHIN(1e-5f, 0.0f, arg_complex((Complex){1.0f, 0.0f}));
    TEST_ASSERT_FLOAT_WITHIN(1e-4f, -1.5707963f, arg_complex((Complex){0.0f, -1.0f}));
}

static void test_log_complex_normal(void) {
    Complex res = log_complex((Complex){2.0f, 5.0f});
    TEST_ASSERT_FLOAT_WITHIN(1e-2f, 1.68f, res.real);
    TEST_ASSERT_FLOAT_WITHIN(1e-2f, 1.19f, res.imag);
}

static void test_log_complex_zero(void) {
    Complex res = log_complex((Complex){0.0f, 0.0f});
    TEST_ASSERT_TRUE(isinf(res.real));
    TEST_ASSERT_TRUE(res.real < 0.0f);
    TEST_ASSERT_FLOAT_WITHIN(1e-5f, 0.0f, res.imag);
}

static void test_pow_complex_normal(void) {
    Complex res = pow_complex((Complex){2.0f, 5.0f}, (Complex){2.0f, 5.0f});
    TEST_ASSERT_FLOAT_WITHIN(1e-3f, -0.0147f, res.real);
    TEST_ASSERT_FLOAT_WITHIN(1e-3f, -0.074f, res.imag);

    Complex i_sq = pow_complex((Complex){0.0f, 1.0f}, (Complex){2.0f, 0.0f});
    TEST_ASSERT_FLOAT_WITHIN(1e-4f, -1.0f, i_sq.real);
    TEST_ASSERT_FLOAT_WITHIN(1e-4f, 0.0f, i_sq.imag);
}

static void test_pow_complex_zero_base_positive_exponent(void) {
    Complex res = pow_complex((Complex){0.0f, 0.0f}, (Complex){2.0f, 0.0f});
    TEST_ASSERT_FLOAT_WITHIN(1e-5f, 0.0f, res.real);
    TEST_ASSERT_FLOAT_WITHIN(1e-5f, 0.0f, res.imag);
}

static void test_pow_complex_zero_base_nonpositive_exponent(void) {
    Complex zero_pow = pow_complex((Complex){0.0f, 0.0f}, (Complex){0.0f, 0.0f});
    TEST_ASSERT_TRUE(isnan(zero_pow.real));
    TEST_ASSERT_TRUE(isnan(zero_pow.imag));

    Complex neg_pow = pow_complex((Complex){0.0f, 0.0f}, (Complex){-1.0f, 0.0f});
    TEST_ASSERT_TRUE(isnan(neg_pow.real));
    TEST_ASSERT_TRUE(isnan(neg_pow.imag));
}

static void test_conj_complex(void) {
    Complex res = conj_complex((Complex){2.0f, 5.0f});
    TEST_ASSERT_FLOAT_WITHIN(1e-5f, 2.0f, res.real);
    TEST_ASSERT_FLOAT_WITHIN(1e-5f, -5.0f, res.imag);
}

int main(void) {
    UNITY_BEGIN();
    RUN_TEST(test_add_complex);
    RUN_TEST(test_subtract_complex);
    RUN_TEST(test_multiply_complex);
    RUN_TEST(test_divide_complex_general);
    RUN_TEST(test_divide_complex_purely_real_and_imag);
    RUN_TEST(test_divide_complex_by_zero);
    RUN_TEST(test_abs_complex);
    RUN_TEST(test_abs_sq_complex);
    RUN_TEST(test_arg_complex);
    RUN_TEST(test_log_complex_normal);
    RUN_TEST(test_log_complex_zero);
    RUN_TEST(test_pow_complex_normal);
    RUN_TEST(test_pow_complex_zero_base_positive_exponent);
    RUN_TEST(test_pow_complex_zero_base_nonpositive_exponent);
    RUN_TEST(test_conj_complex);
    return UNITY_END();
}
