#include "raylib.h"
#include <math.h>
#include <stdlib.h>
#include <stdio.h>
#include <assert.h>


int main(void)
{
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