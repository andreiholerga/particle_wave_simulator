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
    return (Complex){a.real + b.real, a.imag + b.imag};
}   

Complex subtract_complex(Complex a, Complex b) {
    return (Complex){a.real - b.real, a.imag - b.imag};
}   

Complex multiply_complex(Complex a, Complex b) {
    return (Complex){a.real * b.real - a.imag * b.imag, a.real * b.imag + a.imag * b.real};
}   

void test_complex(){
    // addition test
    assert(((add_complex((Complex){1,1},(Complex){1,-1})).real==2 && (add_complex((Complex){1,1},(Complex){1,-1})).imag==0));

    // subtraction test
    assert(((subtract_complex((Complex){1,1},(Complex){1,-1})).real==0 && (subtract_complex((Complex){1,1},(Complex){1,-1})).imag==2));

    // multiplication test
    assert(((multiply_complex((Complex){2,5},(Complex){4,-3})).real==23 && (multiply_complex((Complex){2,5},(Complex){4,-3})).imag==14));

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