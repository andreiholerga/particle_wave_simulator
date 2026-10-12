#include "raylib.h"
#include <math.h>
#include <stdlib.h>
#include <stdio.h>
#include <assert.h>

typedef struct {
    float real;
    float imag;
} Complex;

Complex add_complex(Complex a, Complex b) {
    return (Complex){
        a.real + b.real, // real part
        a.imag + b.imag  // imaginary part
    }; 
}   

Complex subtract_complex(Complex a, Complex b) {
    return (Complex){
        a.real - b.real, // real part
        a.imag - b.imag  // imaginary part
    }; 
}   

Complex multiply_complex(Complex a, Complex b) {
    return (Complex) {
        a.real * b.real - a.imag * b.imag, // real part
        a.real * b.imag + a.imag * b.real  // imaginary part
    }; 
}   

Complex divide_complex(Complex a, Complex b) {
    if(b.real==0 || b.imag==0) return (Complex){INFINITY,INFINITY};
    return (Complex){
        (a.real * b.real + a.imag * b.imag) / (b.real * b.real + b.imag * b.imag), // real part
        (a.imag * b.real - a.real * b.imag) / (b.real * b.real + b.imag * b.imag) // imaginary part
    };
}

float abs_complex(Complex a){
    return (sqrt(a.real * a.real + a.imag * a.imag));
}

float abs_sq_complex(Complex a) {
    return a.real * a.real + a.imag * a.imag;
}

float arg_complex(Complex a){
    return (atan2(a.imag, a.real)); // argument in radians
}

Complex log_complex(Complex a){
    // log in base e
    return (Complex){
        log(abs_complex(a)), // real part
        arg_complex(a)       // imaginary part
    }; 
}

Complex pow_complex(Complex a, Complex p){
    // a^p
    Complex exp_val = multiply_complex(log_complex(a),p);
    Complex result = multiply_complex((Complex){pow(M_E, exp_val.real),0}, (Complex){cos(exp_val.imag), sin(exp_val.imag)});
    return result;
}

Complex conj_complex(Complex a) {
    return (Complex){ 
        a.real, // real part
        -a.imag // imaginary part
    };
}



void test_complex(){
    // addition test
    assert(((add_complex((Complex){1,1},(Complex){1,-1})).real==2 && (add_complex((Complex){1,1},(Complex){1,-1})).imag==0));

    // subtraction test
    assert(((subtract_complex((Complex){1,1},(Complex){1,-1})).real==0 && (subtract_complex((Complex){1,1},(Complex){1,-1})).imag==2));

    // multiplication test
    assert(((multiply_complex((Complex){2,5},(Complex){4,-3})).real==23 && (multiply_complex((Complex){2,5},(Complex){4,-3})).imag==14));

    // division test
    assert(fabs((divide_complex((Complex){2,5},(Complex){4,-1})).real-(3.0/17))<0.0001 && fabs((divide_complex((Complex){2,5},(Complex){4,-1})).imag-(22.0/17))<0.0001);

    // complex abs test
    assert(fabs((abs_complex((Complex){2,5})-(5.39)))<0.01);

    // complex arg text
    assert(fabs((arg_complex((Complex){2,5})-(1.19)))<0.01);

    // complex log text
    assert(fabs((log_complex((Complex){2,5}).imag-(1.19)))<0.01 && fabs(log_complex((Complex){2,5}).real-(1.68))<0.01);

    // complex pow test
    assert(fabs((pow_complex((Complex){2,5},(Complex){2,5}).real-(-0.0147)))<0.001 && fabs((pow_complex((Complex){2,5},(Complex){2,5}).imag-(-0.074)))<0.001);

    // complex conjugate test
    assert(conj_complex((Complex){2,5}).real==2 && conj_complex((Complex){2,5}).imag==-5);

    // complex abs square
    assert(fabs((abs_sq_complex((Complex){2,5})-(29)))<0.01);
}

int main(void)
{
    test_complex();
    const int screenWidth = 800;
    const int screenHeight = 600;

    InitWindow(screenWidth, screenHeight, "Double-Slit Experiment");
    SetTargetFPS(60);

    // Main Simulation Loop
    while (!WindowShouldClose())
    {

        EndDrawing();
    }

    CloseWindow();
    return 0;
}