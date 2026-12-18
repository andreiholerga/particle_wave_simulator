/**
 * @file renderer_3d.c
 * @brief Implementation of Layer 3 Raylib 3D optical bench geometry and scene rendering.
 */

#include "ui/renderer_3d.h"
#include <stddef.h>

float renderer_3d_screen_x(const QuantumSim *sim) {
    if (!quantum_sim_is_valid(sim)) {
        return 3.15f;
    }
    return 1.5f + sim->params.screen_distance_m * 1.1f;
}

void renderer_3d_draw_bench(const QuantumSim *sim) {
    float screen_x = renderer_3d_screen_x(sim);
    float min_x = RENDERER_GUN_X - 1.2f;
    float max_x = screen_x + 1.2f;
    float bench_len = max_x - min_x;
    float bench_center_x = 0.5f * (min_x + max_x);
    float bench_width_z = 2.0f * RENDERER_BENCH_HALF_Z;

    /* Main anodized aluminum breadboard slab (top surface at Y = 0.0f) */
    DrawCube((Vector3){bench_center_x, -0.18f, 0.0f},
             bench_len,
             0.36f,
             bench_width_z,
             (Color){32, 37, 46, 255});
    DrawCubeWires((Vector3){bench_center_x, -0.18f, 0.0f},
                  bench_len,
                  0.36f,
                  bench_width_z,
                  (Color){64, 76, 94, 255});

    /* Subtle breadboard coordinate grid lines along top surface (Y = 0.005f) */
    Color grid_col = (Color){48, 56, 70, 255};
    for (float gx = min_x + 0.5f; gx <= max_x - 0.25f; gx += 0.5f) {
        DrawLine3D((Vector3){gx, 0.005f, -RENDERER_BENCH_HALF_Z},
                   (Vector3){gx, 0.005f, RENDERER_BENCH_HALF_Z},
                   grid_col);
    }
    for (float gz = -2.0f; gz <= 2.01f; gz += 0.5f) {
        DrawLine3D((Vector3){min_x, 0.005f, gz},
                   (Vector3){max_x, 0.005f, gz},
                   grid_col);
    }

    /* Twin steel optical guide rails running along X */
    float rail_len = (screen_x + 0.4f) - (RENDERER_GUN_X - 0.4f);
    float rail_mid_x = 0.5f * ((RENDERER_GUN_X - 0.4f) + (screen_x + 0.4f));
    DrawCube((Vector3){rail_mid_x, 0.08f, -0.35f}, rail_len, 0.07f, 0.07f, (Color){145, 155, 170, 255});
    DrawCube((Vector3){rail_mid_x, 0.08f, 0.35f}, rail_len, 0.07f, 0.07f, (Color){145, 155, 170, 255});

    /* Bench corner leveling feet */
    Color foot_col = (Color){20, 23, 28, 255};
    float foot_x0 = min_x + 0.45f;
    float foot_x1 = max_x - 0.45f;
    float foot_z0 = -RENDERER_BENCH_HALF_Z + 0.35f;
    float foot_z1 = RENDERER_BENCH_HALF_Z - 0.35f;
    DrawCylinder((Vector3){foot_x0, -0.52f, foot_z0}, 0.18f, 0.22f, 0.16f, 12, foot_col);
    DrawCylinder((Vector3){foot_x1, -0.52f, foot_z0}, 0.18f, 0.22f, 0.16f, 12, foot_col);
    DrawCylinder((Vector3){foot_x0, -0.52f, foot_z1}, 0.18f, 0.22f, 0.16f, 12, foot_col);
    DrawCylinder((Vector3){foot_x1, -0.52f, foot_z1}, 0.18f, 0.22f, 0.16f, 12, foot_col);
}

void renderer_3d_draw_scene(const QuantumSim *sim, const LabCameraController *cam) {
    if (!quantum_sim_is_valid(sim) || cam == NULL) {
        return;
    }

    BeginMode3D(cam->camera);
    renderer_3d_draw_bench(sim);
    EndMode3D();
}
