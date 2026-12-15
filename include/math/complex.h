/**
 * @file complex.h
 * @brief Complex number representation and arithmetic operations (Layer 1 math library).
 */

#ifndef DOUBLE_SLIT_MATH_COMPLEX_H
#define DOUBLE_SLIT_MATH_COMPLEX_H

/**
 * @brief Single-precision complex number z = real + i * imag.
 */
typedef struct {
    float real; /**< Real component of the complex number. */
    float imag; /**< Imaginary component of the complex number. */
} Complex;

/**
 * @brief Adds two complex numbers.
 * @param a First operand.
 * @param b Second operand.
 * @return Sum a + b.
 */
Complex add_complex(Complex a, Complex b);

/**
 * @brief Subtracts one complex number from another.
 * @param a Minuend.
 * @param b Subtrahend.
 * @return Difference a - b.
 */
Complex subtract_complex(Complex a, Complex b);

/**
 * @brief Multiplies two complex numbers.
 * @param a First operand.
 * @param b Second operand.
 * @return Product a * b.
 */
Complex multiply_complex(Complex a, Complex b);

/**
 * @brief Divides one complex number by another.
 * @param a Dividend.
 * @param b Divisor.
 * @return Quotient a / b, or {INFINITY, INFINITY} if |b|^2 == 0.
 */
Complex divide_complex(Complex a, Complex b);

/**
 * @brief Computes the magnitude (modulus) of a complex number.
 * @param a Input complex number.
 * @return Euclidean norm |a| = sqrt(real^2 + imag^2).
 */
float abs_complex(Complex a);

/**
 * @brief Computes the squared magnitude of a complex number.
 * @param a Input complex number.
 * @return Squared norm |a|^2 = real^2 + imag^2.
 */
float abs_sq_complex(Complex a);

/**
 * @brief Computes the principal argument (phase angle) of a complex number.
 * @param a Input complex number.
 * @return Phase angle in radians in the range [-pi, pi].
 */
float arg_complex(Complex a);

/**
 * @brief Computes the principal natural logarithm of a complex number.
 * @param a Input complex number.
 * @return Natural logarithm ln(a), or {-INFINITY, 0.0f} if a == 0 + 0i.
 */
Complex log_complex(Complex a);

/**
 * @brief Raises a complex base to a complex exponent.
 * @param a Base complex number.
 * @param p Exponent complex number.
 * @return Principal value of a^p; for a == 0 + 0i returns {0, 0} if p.real > 0, else {NAN, NAN}.
 */
Complex pow_complex(Complex a, Complex p);

/**
 * @brief Computes the complex conjugate of a complex number.
 * @param a Input complex number.
 * @return Conjugate {a.real, -a.imag}.
 */
Complex conj_complex(Complex a);

#endif /* DOUBLE_SLIT_MATH_COMPLEX_H */
