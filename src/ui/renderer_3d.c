/**
 * @file renderer_3d.c
 * @brief Implementation of Layer 3 Raylib 3D optical bench geometry and scene rendering.
 */

#include "ui/renderer_3d.h"
#include "services/validation.h"
#include <math.h>
#include <stddef.h>

static unsigned char to_u8(float c) {
    if (c <= 0.0f) {
        return 0;
    }
    if (c >= 1.0f) {
        return 255;
    }
    return (unsigned char)(c * 255.0f + 0.5f);
}

Color renderer_3d_wavelength_color(float wavelength_nm) {
    if (!validation_is_finite(wavelength_nm)) {
        return (Color){80, 220, 255, 255};
    }

    /* Map [200, 1200] nm smoothly across UV -> visible spectrum -> IR */
    float wl = wavelength_nm;
    if (wl < 380.0f) {
        wl = 380.0f;
    } else if (wl > 750.0f) {
        wl = 750.0f;
    }

    float r = 0.0f;
    float g = 0.0f;
    float b = 0.0f;
    if (wl < 440.0f) {
        r = -(wl - 440.0f) / (440.0f - 380.0f);
        b = 1.0f;
    } else if (wl < 490.0f) {
        g = (wl - 440.0f) / (490.0f - 440.0f);
        b = 1.0f;
    } else if (wl < 510.0f) {
        g = 1.0f;
        b = -(wl - 510.0f) / (510.0f - 490.0f);
    } else if (wl < 580.0f) {
        r = (wl - 510.0f) / (580.0f - 510.0f);
        g = 1.0f;
    } else if (wl < 645.0f) {
        r = 1.0f;
        g = -(wl - 645.0f) / (645.0f - 580.0f);
    } else {
        r = 1.0f;
    }

    return (Color){to_u8(r), to_u8(g), to_u8(b), 255};
}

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

void renderer_3d_draw_electron_gun(const QuantumSim *sim) {
    if (!quantum_sim_is_valid(sim)) {
        return;
    }

    float gun_center_x = RENDERER_GUN_X - 0.58f;
    Color beam_col = renderer_3d_wavelength_color(sim->params.wavelength_nm);
    Color body_col = (Color){82, 92, 108, 255};
    Color brass_col = (Color){185, 145, 72, 255};

    /* Optical rail saddle & vertical support post */
    DrawCube((Vector3){gun_center_x, 0.16f, 0.0f}, 0.75f, 0.18f, 0.92f, (Color){52, 60, 72, 255});
    DrawCylinder((Vector3){gun_center_x, 0.25f, 0.0f}, 0.11f, 0.14f, RENDERER_BEAM_Y - 0.25f, 16, body_col);

    /* Main cathode barrel + emitter nozzle pointing along +X */
    DrawCylinderEx((Vector3){RENDERER_GUN_X - 1.25f, RENDERER_BEAM_Y, 0.0f},
                   (Vector3){RENDERER_GUN_X - 0.25f, RENDERER_BEAM_Y, 0.0f},
                   0.28f,
                   0.26f,
                   20,
                   body_col);
    DrawCylinderEx((Vector3){RENDERER_GUN_X - 0.25f, RENDERER_BEAM_Y, 0.0f},
                   (Vector3){RENDERER_GUN_X, RENDERER_BEAM_Y, 0.0f},
                   0.22f,
                   0.12f,
                   20,
                   brass_col);

    /* Cooling collar rings */
    for (int i = 0; i < 3; ++i) {
        float ring_x = RENDERER_GUN_X - 1.05f + (float)i * 0.24f;
        DrawCylinderEx((Vector3){ring_x, RENDERER_BEAM_Y, 0.0f},
                       (Vector3){ring_x + 0.07f, RENDERER_BEAM_Y, 0.0f},
                       0.32f,
                       0.32f,
                       20,
                       (Color){120, 132, 150, 255});
    }

    /* Glowing emission aperture & faint collimated beam guide toward barrier */
    DrawSphere((Vector3){RENDERER_GUN_X, RENDERER_BEAM_Y, 0.0f}, 0.09f, beam_col);
    Color cone_col = (Color){beam_col.r, beam_col.g, beam_col.b, 42};
    DrawCylinderEx((Vector3){RENDERER_GUN_X, RENDERER_BEAM_Y, 0.0f},
                   (Vector3){RENDERER_BARRIER_X - 0.08f, RENDERER_BEAM_Y, 0.0f},
                   0.05f,
                   0.38f,
                   16,
                   cone_col);
}

static void draw_barrier_panel(float z_start, float z_end, float wall_h, Color col) {
    float span = z_end - z_start;
    if (span <= 0.01f) {
        return;
    }
    float z_mid = 0.5f * (z_start + z_end);
    float wall_y = 0.25f + 0.5f * wall_h;
    DrawCube((Vector3){RENDERER_BARRIER_X, wall_y, z_mid}, 0.14f, wall_h, span, col);
    DrawCubeWires((Vector3){RENDERER_BARRIER_X, wall_y, z_mid},
                  0.14f,
                  wall_h,
                  span,
                  (Color){120, 134, 154, 255});
}

void renderer_3d_draw_slit_barrier(const QuantumSim *sim) {
    if (!quantum_sim_is_valid(sim)) {
        return;
    }

    float max_z = RENDERER_BENCH_HALF_Z - 0.25f;
    float wall_h = 2.05f;
    Color wall_col = (Color){68, 78, 94, 255};

    /* Rail saddle mount */
    DrawCube((Vector3){RENDERER_BARRIER_X, 0.16f, 0.0f}, 0.48f, 0.18f, 2.0f * max_z, (Color){44, 50, 62, 255});

    float t_w = (sim->params.slit_width_um - SIM_MIN_SLIT_WIDTH_UM) /
                (SIM_MAX_SLIT_WIDTH_UM - SIM_MIN_SLIT_WIDTH_UM);
    float slit_w = 0.12f + t_w * 0.36f;

    if (sim->params.slit_mode == WAVE_MODE_SINGLE_SLIT) {
        float half_w = 0.5f * slit_w;
        draw_barrier_panel(-max_z, -half_w, wall_h, wall_col);
        draw_barrier_panel(half_w, max_z, wall_h, wall_col);
        return;
    }

    float t_sep = (sim->params.slit_separation_um - SIM_MIN_SLIT_SEPARATION_UM) /
                  (SIM_MAX_SLIT_SEPARATION_UM - SIM_MIN_SLIT_SEPARATION_UM);
    float min_sep = slit_w + 0.16f;
    float max_sep = 2.1f;
    float slit_sep = min_sep + t_sep * (max_sep - min_sep);

    float c1 = -0.5f * slit_sep;
    float c2 = 0.5f * slit_sep;
    float half_w = 0.5f * slit_w;

    draw_barrier_panel(-max_z, c1 - half_w, wall_h, wall_col);
    draw_barrier_panel(c1 + half_w, c2 - half_w, wall_h, wall_col);
    draw_barrier_panel(c2 + half_w, max_z, wall_h, wall_col);

    if (sim->params.slit_mode == WAVE_MODE_WHICH_WAY) {
        /* Draw active quantum which-way sensor rings flanking both slits */
        Color sensor_col = (Color){255, 196, 64, 230};
        Color ring_col = (Color){255, 128, 32, 255};
        DrawCylinderEx((Vector3){RENDERER_BARRIER_X + 0.12f, RENDERER_BEAM_Y - 0.35f, c1},
                       (Vector3){RENDERER_BARRIER_X + 0.12f, RENDERER_BEAM_Y + 0.35f, c1},
                       0.06f,
                       0.06f,
                       12,
                       ring_col);
        DrawCylinderEx((Vector3){RENDERER_BARRIER_X + 0.12f, RENDERER_BEAM_Y - 0.35f, c2},
                       (Vector3){RENDERER_BARRIER_X + 0.12f, RENDERER_BEAM_Y + 0.35f, c2},
                       0.06f,
                       0.06f,
                       12,
                       ring_col);
        DrawSphere((Vector3){RENDERER_BARRIER_X + 0.14f, RENDERER_BEAM_Y + 0.38f, c1}, 0.08f, sensor_col);
        DrawSphere((Vector3){RENDERER_BARRIER_X + 0.14f, RENDERER_BEAM_Y + 0.38f, c2}, 0.08f, sensor_col);
    }
}

void renderer_3d_draw_detector_screen(const QuantumSim *sim) {
    if (!quantum_sim_is_valid(sim)) {
        return;
    }

    float sx = renderer_3d_screen_x(sim);
    float screen_w = 2.0f * RENDERER_SCREEN_HALF_Z;
    float screen_h = 2.05f;
    float screen_y = 0.25f + 0.5f * screen_h;

    /* Optical rail carriage base */
    DrawCube((Vector3){sx, 0.16f, 0.0f}, 0.45f, 0.18f, 1.3f, (Color){44, 50, 62, 255});

    /* Phosphor-coated detector slab and metallic frame */
    DrawCube((Vector3){sx, screen_y, 0.0f}, 0.10f, screen_h, screen_w, (Color){18, 28, 34, 255});
    DrawCubeWires((Vector3){sx, screen_y, 0.0f}, 0.11f, screen_h, screen_w, (Color){72, 210, 185, 255});

    /* Graduation tick lines across transverse Z axis on the front face */
    Color tick_col = (Color){42, 95, 90, 255};
    for (float z = -1.8f; z <= 1.81f; z += 0.45f) {
        DrawLine3D((Vector3){sx - 0.055f, 0.32f, z},
                   (Vector3){sx - 0.055f, screen_y + 0.45f * screen_h, z},
                   tick_col);
    }
}

void renderer_3d_draw_scene(const QuantumSim *sim, const LabCameraController *cam) {
    if (!quantum_sim_is_valid(sim) || cam == NULL) {
        return;
    }

    BeginMode3D(cam->camera);
    renderer_3d_draw_bench(sim);
    renderer_3d_draw_electron_gun(sim);
    renderer_3d_draw_slit_barrier(sim);
    renderer_3d_draw_detector_screen(sim);
    EndMode3D();
}
