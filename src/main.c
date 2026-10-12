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

void test_complex_addition(){
    assert(((add_complex((Complex){1,1},(Complex){1,-1})).real==2 && (add_complex((Complex){1,1},(Complex){1,-1})).imag==0));
}

int main(void)
{
    test_complex_addition();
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