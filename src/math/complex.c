/**
 * @file complex.c
 * @brief Implementation of single-precision complex number operations.
 */

#include "math/complex.h"
#include <math.h>

Complex add_complex(Complex a, Complex b) {
    return (Complex){
        a.real + b.real,
        a.imag + b.imag
    };
}

Complex subtract_complex(Complex a, Complex b) {
    return (Complex){
        a.real - b.real,
        a.imag - b.imag
    };
}

Complex multiply_complex(Complex a, Complex b) {
    return (Complex){
        a.real * b.real - a.imag * b.imag,
        a.real * b.imag + a.imag * b.real
    };
}

Complex divide_complex(Complex a, Complex b) {
    float denom = b.real * b.real + b.imag * b.imag;
    if (denom == 0.0f) {
        return (Complex){INFINITY, INFINITY};
    }
    return (Complex){
        (a.real * b.real + a.imag * b.imag) / denom,
        (a.imag * b.real - a.real * b.imag) / denom
    };
}

float abs_complex(Complex a) {
    return sqrtf(a.real * a.real + a.imag * a.imag);
}

float abs_sq_complex(Complex a) {
    return a.real * a.real + a.imag * a.imag;
}

float arg_complex(Complex a) {
    return atan2f(a.imag, a.real);
}

Complex log_complex(Complex a) {
    float radius = abs_complex(a);
    if (radius == 0.0f) {
        return (Complex){-INFINITY, 0.0f};
    }
    return (Complex){
        logf(radius),
        arg_complex(a)
    };
}

Complex pow_complex(Complex a, Complex p) {
    if (a.real == 0.0f && a.imag == 0.0f) {
        if (p.real > 0.0f) {
            return (Complex){0.0f, 0.0f};
        }
        return (Complex){NAN, NAN};
    }
    Complex exp_val = multiply_complex(log_complex(a), p);
    float mag = expf(exp_val.real);
    return (Complex){
        mag * cosf(exp_val.imag),
        mag * sinf(exp_val.imag)
    };
}

Complex conj_complex(Complex a) {
    return (Complex){
        a.real,
        -a.imag
    };
}
