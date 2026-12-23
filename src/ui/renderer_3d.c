/**
 * @file renderer_3d.c
 * @brief Implementation of Layer 3 Raylib 3D optical bench geometry and scene rendering.
 */

#include "ui/renderer_3d.h"
#include "rlgl.h"
#include "services/validation.h"
#include <math.h>
#include <stddef.h>
#include <stdio.h>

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

Color renderer_3d_intensity_color(float norm_intensity, Color base_tint, unsigned char alpha) {
    if (!validation_is_finite(norm_intensity) || norm_intensity <= 0.0f) {
        return (Color){14, 24, 48, alpha};
    }
    float clamped = (norm_intensity > 1.0f) ? 1.0f : norm_intensity;
    float boosted = sqrtf(clamped);

    if (boosted < 0.55f) {
        float t = boosted / 0.55f;
        unsigned char r = (unsigned char)(14.0f + t * ((float)base_tint.r - 14.0f));
        unsigned char g = (unsigned char)(24.0f + t * ((float)base_tint.g - 24.0f));
        unsigned char b = (unsigned char)(48.0f + t * ((float)base_tint.b - 48.0f));
        return (Color){r, g, b, alpha};
    }

    float t = (boosted - 0.55f) / 0.45f;
    unsigned char r = (unsigned char)((float)base_tint.r + t * (255.0f - (float)base_tint.r));
    unsigned char g = (unsigned char)((float)base_tint.g + t * (255.0f - (float)base_tint.g));
    unsigned char b = (unsigned char)((float)base_tint.b + t * (255.0f - (float)base_tint.b));
    return (Color){r, g, b, alpha};
}

Color renderer_3d_screen_band_color(float norm_intensity, Color base_tint) {
    if (!validation_is_finite(norm_intensity) || norm_intensity <= 0.0f) {
        return (Color){8, 11, 16, 255};
    }
    float x = (norm_intensity > 1.0f) ? 1.0f : norm_intensity;

    /* Wide dynamic range: low fringes stay dim, mid fringes vivid color, central peak white-hot */
    if (x <= 0.72f) {
        float t = powf(x / 0.72f, 1.65f);
        unsigned char r = (unsigned char)(8.0f + t * ((float)base_tint.r - 8.0f));
        unsigned char g = (unsigned char)(11.0f + t * ((float)base_tint.g - 11.0f));
        unsigned char b = (unsigned char)(16.0f + t * ((float)base_tint.b - 16.0f));
        return (Color){r, g, b, 255};
    }

    float h = (x - 0.72f) / 0.28f;
    float hot = h * 0.88f;
    unsigned char r = (unsigned char)((float)base_tint.r + hot * (255.0f - (float)base_tint.r));
    unsigned char g = (unsigned char)((float)base_tint.g + hot * (255.0f - (float)base_tint.g));
    unsigned char b = (unsigned char)((float)base_tint.b + hot * (255.0f - (float)base_tint.b));
    return (Color){r, g, b, 255};
}

float renderer_3d_screen_x(const QuantumSim *sim) {
    if (!quantum_sim_is_valid(sim)) {
        return 3.15f;
    }
    return 1.5f + sim->params.screen_distance_m * 1.1f;
}

float renderer_3d_map_screen_y(const QuantumSim *sim, float screen_y_m) {
    if (!quantum_sim_is_valid(sim) || !validation_is_finite(screen_y_m)) {
        return 0.0f;
    }
    float half_w = sim->config.screen_half_width_m;
    float norm = screen_y_m / half_w;
    if (norm < -1.0f) {
        norm = -1.0f;
    } else if (norm > 1.0f) {
        norm = 1.0f;
    }
    return norm * RENDERER_SCREEN_HALF_Z;
}

static float compute_slit_width_world(const QuantumSim *sim) {
    float t_w = (sim->params.slit_width_um - SIM_MIN_SLIT_WIDTH_UM) /
                (SIM_MAX_SLIT_WIDTH_UM - SIM_MIN_SLIT_WIDTH_UM);
    return 0.12f + t_w * 0.36f;
}

float renderer_3d_slit_width_world(const QuantumSim *sim) {
    if (!quantum_sim_is_valid(sim)) {
        return 0.0f;
    }
    return compute_slit_width_world(sim);
}

float renderer_3d_slit_half_sep_world(const QuantumSim *sim) {
    if (!quantum_sim_is_valid(sim) || sim->params.slit_mode == WAVE_MODE_SINGLE_SLIT) {
        return 0.0f;
    }
    float slit_w = compute_slit_width_world(sim);
    float t_sep = (sim->params.slit_separation_um - SIM_MIN_SLIT_SEPARATION_UM) /
                  (SIM_MAX_SLIT_SEPARATION_UM - SIM_MIN_SLIT_SEPARATION_UM);
    float min_sep = slit_w + 0.16f;
    float max_sep = 2.1f;
    float slit_sep = min_sep + t_sep * (max_sep - min_sep);
    return 0.5f * slit_sep;
}

bool renderer_3d_quantum_eraser_reference(const QuantumSim *sim,
                                          float *out_coherent,
                                          float *out_incoherent,
                                          size_t len) {
    if (!quantum_sim_is_valid(sim) ||
        out_coherent == NULL ||
        out_incoherent == NULL ||
        len != QUANTUM_SIM_PROFILE_BINS) {
        return false;
    }

    float lambda_m = sim->params.wavelength_nm * 1e-9f;
    float width_m = sim->params.slit_width_um * 1e-6f;
    float sep_m = sim->params.slit_separation_um * 1e-6f;
    float half_w = sim->config.screen_half_width_m;

    bool ok_coh = wave_sample_fraunhofer_profile(out_coherent,
                                                 len,
                                                 -half_w,
                                                 half_w,
                                                 lambda_m,
                                                 width_m,
                                                 sep_m,
                                                 sim->params.screen_distance_m,
                                                 WAVE_MODE_DOUBLE_SLIT);
    bool ok_inc = wave_sample_fraunhofer_profile(out_incoherent,
                                                 len,
                                                 -half_w,
                                                 half_w,
                                                 lambda_m,
                                                 width_m,
                                                 sep_m,
                                                 sim->params.screen_distance_m,
                                                 WAVE_MODE_WHICH_WAY);
    return ok_coh && ok_inc;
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

    /* Front optical distance ruler L between barrier and detector screen */
    float axis_z = RENDERER_BENCH_HALF_Z - 0.12f;
    Color axis_col = (Color){112, 198, 255, 220};
    DrawLine3D((Vector3){RENDERER_BARRIER_X, 0.03f, axis_z},
               (Vector3){screen_x, 0.03f, axis_z},
               axis_col);
    DrawLine3D((Vector3){RENDERER_BARRIER_X, 0.03f, axis_z - 0.12f},
               (Vector3){RENDERER_BARRIER_X, 0.03f, axis_z + 0.12f},
               axis_col);
    DrawLine3D((Vector3){screen_x, 0.03f, axis_z - 0.12f},
               (Vector3){screen_x, 0.03f, axis_z + 0.12f},
               axis_col);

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

    /* Glowing emission aperture (subtle collimated beam guide shown in Particle mode only) */
    DrawSphere((Vector3){RENDERER_GUN_X, RENDERER_BEAM_Y, 0.0f}, 0.09f, beam_col);
    if (sim->params.display_mode == SIM_MODE_PARTICLE) {
        Color cone_col = (Color){beam_col.r, beam_col.g, beam_col.b, 38};
        DrawCylinderEx((Vector3){RENDERER_GUN_X, RENDERER_BEAM_Y, 0.0f},
                       (Vector3){RENDERER_BARRIER_X - 0.08f, RENDERER_BEAM_Y, 0.0f},
                       0.05f,
                       0.38f,
                       16,
                       cone_col);
    }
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

static void draw_slit_caliper_indicator(float z_center, float slit_w, float half_sep, bool double_slit) {
    float top_y = 2.38f;
    Color width_col = (Color){88, 228, 255, 240};
    float half_w = 0.5f * slit_w;

    /* Slit width (a) caliper across active slit aperture */
    DrawLine3D((Vector3){RENDERER_BARRIER_X, top_y, z_center - half_w},
               (Vector3){RENDERER_BARRIER_X, top_y, z_center + half_w},
               width_col);
    DrawLine3D((Vector3){RENDERER_BARRIER_X, top_y - 0.07f, z_center - half_w},
               (Vector3){RENDERER_BARRIER_X, top_y + 0.07f, z_center - half_w},
               width_col);
    DrawLine3D((Vector3){RENDERER_BARRIER_X, top_y - 0.07f, z_center + half_w},
               (Vector3){RENDERER_BARRIER_X, top_y + 0.07f, z_center + half_w},
               width_col);

    if (double_slit) {
        /* Slit separation (d) caliper spanning center-to-center across both slits */
        float sep_y = top_y + 0.14f;
        Color sep_col = (Color){255, 210, 96, 230};
        DrawLine3D((Vector3){RENDERER_BARRIER_X, sep_y, -half_sep},
                   (Vector3){RENDERER_BARRIER_X, sep_y, half_sep},
                   sep_col);
        DrawLine3D((Vector3){RENDERER_BARRIER_X, top_y + 0.02f, -half_sep},
                   (Vector3){RENDERER_BARRIER_X, sep_y + 0.05f, -half_sep},
                   sep_col);
        DrawLine3D((Vector3){RENDERER_BARRIER_X, top_y + 0.02f, half_sep},
                   (Vector3){RENDERER_BARRIER_X, sep_y + 0.05f, half_sep},
                   sep_col);
    }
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

    float slit_w = compute_slit_width_world(sim);

    if (sim->params.slit_mode == WAVE_MODE_SINGLE_SLIT) {
        float half_w = 0.5f * slit_w;
        draw_barrier_panel(-max_z, -half_w, wall_h, wall_col);
        draw_barrier_panel(half_w, max_z, wall_h, wall_col);
        draw_slit_caliper_indicator(0.0f, slit_w, 0.0f, false);
        return;
    }

    float half_sep = renderer_3d_slit_half_sep_world(sim);
    float c1 = -half_sep;
    float c2 = half_sep;
    float half_w = 0.5f * slit_w;

    draw_barrier_panel(-max_z, c1 - half_w, wall_h, wall_col);
    draw_barrier_panel(c1 + half_w, c2 - half_w, wall_h, wall_col);
    draw_barrier_panel(c2 + half_w, max_z, wall_h, wall_col);
    draw_slit_caliper_indicator(c2, slit_w, half_sep, true);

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

static void draw_screen_fringe_face(float face_x, const float *profile, Color tint) {
    float z_min = -RENDERER_SCREEN_HALF_Z + 0.04f;
    float z_span = (2.0f * RENDERER_SCREEN_HALF_Z) - 0.08f;
    float ys[4] = {0.30f, 0.56f, 1.98f, 2.24f};
    float y_atten[4] = {0.14f, 1.0f, 1.0f, 0.14f};

    rlBegin(RL_TRIANGLES);
    for (size_t i = 0; i < QUANTUM_SIM_PROFILE_BINS; ++i) {
        float z0 = z_min + ((float)i / (float)QUANTUM_SIM_PROFILE_BINS) * z_span;
        float z1 = z_min + ((float)(i + 1U) / (float)QUANTUM_SIM_PROFILE_BINS) * z_span;
        float val = profile[i];

        for (int seg = 0; seg < 3; ++seg) {
            rlCheckRenderBatchLimit(6);
            Color c_lo = renderer_3d_screen_band_color(val * y_atten[seg], tint);
            Color c_hi = renderer_3d_screen_band_color(val * y_atten[seg + 1], tint);
            float ya = ys[seg];
            float yb = ys[seg + 1];

            rlColor4ub(c_lo.r, c_lo.g, c_lo.b, 255);
            rlVertex3f(face_x, ya, z0);
            rlColor4ub(c_lo.r, c_lo.g, c_lo.b, 255);
            rlVertex3f(face_x, ya, z1);
            rlColor4ub(c_hi.r, c_hi.g, c_hi.b, 255);
            rlVertex3f(face_x, yb, z1);

            rlColor4ub(c_lo.r, c_lo.g, c_lo.b, 255);
            rlVertex3f(face_x, ya, z0);
            rlColor4ub(c_hi.r, c_hi.g, c_hi.b, 255);
            rlVertex3f(face_x, yb, z1);
            rlColor4ub(c_hi.r, c_hi.g, c_hi.b, 255);
            rlVertex3f(face_x, yb, z0);
        }
    }
    rlEnd();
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
    DrawCube((Vector3){sx, screen_y, 0.0f}, 0.10f, screen_h, screen_w, (Color){12, 16, 22, 255});
    DrawCubeWires((Vector3){sx, screen_y, 0.0f}, 0.11f, screen_h, screen_w, (Color){72, 210, 185, 255});

    /* Render live brightness-graded fringes on both frosted-glass faces of the detector screen */
    float profile[QUANTUM_SIM_PROFILE_BINS];
    bool has_profile = (sim->params.display_mode == SIM_MODE_WAVE)
        ? quantum_sim_get_wave_screen_profile(sim, profile, QUANTUM_SIM_PROFILE_BINS)
        : quantum_sim_get_histogram(sim, profile, QUANTUM_SIM_PROFILE_BINS);

    if (has_profile) {
        Color tint = renderer_3d_wavelength_color(sim->params.wavelength_nm);
        rlDrawRenderBatchActive();
        rlDisableBackfaceCulling();
        draw_screen_fringe_face(sx - 0.056f, profile, tint);
        draw_screen_fringe_face(sx + 0.056f, profile, tint);
        rlDrawRenderBatchActive();
        rlEnableBackfaceCulling();
    }

    /* Subtle graduation tick lines across transverse Z axis on the front face */
    Color tick_col = (Color){64, 130, 125, 110};
    for (float z = -1.8f; z <= 1.81f; z += 0.45f) {
        DrawLine3D((Vector3){sx - 0.060f, 0.30f, z},
                   (Vector3){sx - 0.060f, 0.44f, z},
                   tick_col);
        DrawLine3D((Vector3){sx - 0.060f, 2.10f, z},
                   (Vector3){sx - 0.060f, 2.24f, z},
                   tick_col);
    }
}

static float grid_x_to_world(size_t gx, size_t width, size_t barrier_col, float screen_x) {
    if (gx <= barrier_col) {
        float t = (float)gx / (float)barrier_col;
        return RENDERER_GUN_X + t * (RENDERER_BARRIER_X - RENDERER_GUN_X);
    }
    float t = (float)(gx - barrier_col) / (float)(width - 1 - barrier_col);
    return RENDERER_BARRIER_X + t * (screen_x - RENDERER_BARRIER_X);
}

static float grid_y_to_world_z(size_t gy, size_t height) {
    float t = (float)gy / (float)(height - 1);
    return -RENDERER_SCREEN_HALF_Z + t * (2.0f * RENDERER_SCREEN_HALF_Z);
}

static float sample_normalized_wave(const QuantumSim *sim,
                                    size_t gx,
                                    size_t gy,
                                    size_t barrier_col,
                                    float inv_left,
                                    float inv_right) {
    float sq = abs_sq_complex(complex_grid_get(&sim->pde.psi, gx, gy));
    float scale = (gx <= barrier_col) ? inv_left : inv_right;
    float norm = sq * scale;
    if (norm > 1.0f) {
        norm = 1.0f;
    }
    return norm;
}

void renderer_3d_draw_wave_field(const QuantumSim *sim, bool flat_heatmap) {
    if (!quantum_sim_is_valid(sim) || sim->params.display_mode != SIM_MODE_WAVE) {
        return;
    }

    size_t w = sim->pde.width;
    size_t h = sim->pde.height;
    if (w < 3 || h < 3) {
        return;
    }

    size_t barrier_col = (w * 45) / 100;
    float max_left = 0.0f;
    float max_right = 0.0f;
    for (size_t gy = 0; gy < h; ++gy) {
        for (size_t gx = 0; gx < w; ++gx) {
            float sq = abs_sq_complex(complex_grid_get(&sim->pde.psi, gx, gy));
            if (gx <= barrier_col) {
                if (sq > max_left) {
                    max_left = sq;
                }
            } else {
                if (sq > max_right) {
                    max_right = sq;
                }
            }
        }
    }

    float inv_left = (max_left > 1e-8f) ? (1.0f / max_left) : 0.0f;
    float right_ref = max_right;
    if (right_ref < max_left * 0.008f) {
        right_ref = max_left * 0.008f;
    }
    float inv_right = (right_ref > 1e-8f) ? (1.0f / right_ref) : 0.0f;

    float screen_x = renderer_3d_screen_x(sim);
    float base_y = 0.16f;
    float amp_scale = flat_heatmap ? 0.0f : 1.05f;
    Color tint = renderer_3d_wavelength_color(sim->params.wavelength_nm);

    /* Flush prior batches before disabling backface culling so triangles never vanish at any angle */
    rlDrawRenderBatchActive();
    rlDisableBackfaceCulling();
    rlBegin(RL_TRIANGLES);
    for (size_t gy = 0; gy + 1 < h; ++gy) {
        float z0 = grid_y_to_world_z(gy, h);
        float z1 = grid_y_to_world_z(gy + 1, h);
        for (size_t gx = 0; gx + 1 < w; ++gx) {
            rlCheckRenderBatchLimit(6);
            float x0 = grid_x_to_world(gx, w, barrier_col, screen_x);
            float x1 = grid_x_to_world(gx + 1, w, barrier_col, screen_x);

            float v00 = sample_normalized_wave(sim, gx, gy, barrier_col, inv_left, inv_right);
            float v10 = sample_normalized_wave(sim, gx + 1, gy, barrier_col, inv_left, inv_right);
            float v01 = sample_normalized_wave(sim, gx, gy + 1, barrier_col, inv_left, inv_right);
            float v11 = sample_normalized_wave(sim, gx + 1, gy + 1, barrier_col, inv_left, inv_right);

            float y00 = base_y + amp_scale * sqrtf(v00);
            float y10 = base_y + amp_scale * sqrtf(v10);
            float y01 = base_y + amp_scale * sqrtf(v01);
            float y11 = base_y + amp_scale * sqrtf(v11);

            Color c00 = renderer_3d_intensity_color(v00, tint, 255);
            Color c10 = renderer_3d_intensity_color(v10, tint, 255);
            Color c01 = renderer_3d_intensity_color(v01, tint, 255);
            Color c11 = renderer_3d_intensity_color(v11, tint, 255);

            /* Triangle 1: (0,0) -> (1,0) -> (1,1) */
            rlColor4ub(c00.r, c00.g, c00.b, 255);
            rlVertex3f(x0, y00, z0);
            rlColor4ub(c10.r, c10.g, c10.b, 255);
            rlVertex3f(x1, y10, z0);
            rlColor4ub(c11.r, c11.g, c11.b, 255);
            rlVertex3f(x1, y11, z1);

            /* Triangle 2: (0,0) -> (1,1) -> (0,1) */
            rlColor4ub(c00.r, c00.g, c00.b, 255);
            rlVertex3f(x0, y00, z0);
            rlColor4ub(c11.r, c11.g, c11.b, 255);
            rlVertex3f(x1, y11, z1);
            rlColor4ub(c01.r, c01.g, c01.b, 255);
            rlVertex3f(x0, y01, z1);
        }
    }
    rlEnd();
    rlDrawRenderBatchActive();
    rlEnableBackfaceCulling();

    /* Subtle crest contour lines in 3D view so wave geometry stays readable from every orbit angle */
    if (!flat_heatmap) {
        Color ridge_col = (Color){205, 235, 255, 70};
        rlBegin(RL_LINES);
        for (size_t gy = 0; gy < h; gy += 3) {
            float z = grid_y_to_world_z(gy, h);
            for (size_t gx = 0; gx + 1 < w; ++gx) {
                rlCheckRenderBatchLimit(2);
                float v0 = sample_normalized_wave(sim, gx, gy, barrier_col, inv_left, inv_right);
                float v1 = sample_normalized_wave(sim, gx + 1, gy, barrier_col, inv_left, inv_right);
                float x0 = grid_x_to_world(gx, w, barrier_col, screen_x);
                float x1 = grid_x_to_world(gx + 1, w, barrier_col, screen_x);
                rlColor4ub(ridge_col.r, ridge_col.g, ridge_col.b, ridge_col.a);
                rlVertex3f(x0, base_y + amp_scale * sqrtf(v0) + 0.008f, z);
                rlVertex3f(x1, base_y + amp_scale * sqrtf(v1) + 0.008f, z);
            }
        }
        rlEnd();
        rlDrawRenderBatchActive();
    }
}

void renderer_3d_draw_particles(const QuantumSim *sim) {
    if (!quantum_sim_is_valid(sim) || sim->params.display_mode != SIM_MODE_PARTICLE) {
        return;
    }

    float sx = renderer_3d_screen_x(sim);
    float half_sep = renderer_3d_slit_half_sep_world(sim);
    Color core_col = renderer_3d_wavelength_color(sim->params.wavelength_nm);
    Color halo_col = (Color){core_col.r, core_col.g, core_col.b, 95};

    for (size_t i = 0; i < QUANTUM_SIM_MAX_ACTIVE_PARTICLES; ++i) {
        const SimParticle *p = &sim->particles[i];
        if (!p->active) {
            continue;
        }

        float slit_z = 0.0f;
        if (p->slit_y_m > 0.0f) {
            slit_z = half_sep;
        } else if (p->slit_y_m < 0.0f) {
            slit_z = -half_sep;
        }

        float target_z = renderer_3d_map_screen_y(sim, p->target_y);
        float target_y = RENDERER_BEAM_Y + (p->target_z / 0.004f) * 0.72f;
        float mid_y = 0.5f * (RENDERER_BEAM_Y + target_y);

        Vector3 world_pos;
        if (p->progress <= 0.5f) {
            float u = p->progress * 2.0f;
            world_pos = (Vector3){
                RENDERER_GUN_X + u * (RENDERER_BARRIER_X - RENDERER_GUN_X),
                RENDERER_BEAM_Y + u * (mid_y - RENDERER_BEAM_Y),
                u * slit_z
            };
        } else {
            float u = (p->progress - 0.5f) * 2.0f;
            world_pos = (Vector3){
                RENDERER_BARRIER_X + u * ((sx - 0.06f) - RENDERER_BARRIER_X),
                mid_y + u * (target_y - mid_y),
                slit_z + u * (target_z - slit_z)
            };
        }

        DrawSphere(world_pos, 0.042f, (Color){245, 252, 255, 255});
        DrawSphere(world_pos, 0.075f, halo_col);
    }
}

void renderer_3d_draw_hit_markers(const QuantumSim *sim) {
    if (!quantum_sim_is_valid(sim) || sim->params.display_mode != SIM_MODE_PARTICLE) {
        return;
    }

    DetectorHit hits[QUANTUM_SIM_DEFAULT_MAX_HITS];
    size_t count = detector_screen_recent_hits(&sim->screen, hits, QUANTUM_SIM_DEFAULT_MAX_HITS);
    if (count == 0) {
        return;
    }

    float hist[QUANTUM_SIM_PROFILE_BINS];
    if (!quantum_sim_get_histogram(sim, hist, QUANTUM_SIM_PROFILE_BINS)) {
        return;
    }

    float sx = renderer_3d_screen_x(sim) - 0.064f;
    float half_w = sim->config.screen_half_width_m;
    Color base_col = renderer_3d_wavelength_color(sim->params.wavelength_nm);

    for (size_t i = 0; i < count; ++i) {
        float hit_z = renderer_3d_map_screen_y(sim, hits[i].y);
        float hit_y = RENDERER_BEAM_Y + (hits[i].z / 0.004f) * 0.72f;
        float u_bin = (hits[i].y + half_w) / (2.0f * half_w);
        if (u_bin < 0.0f) {
            u_bin = 0.0f;
        } else if (u_bin > 0.9999f) {
            u_bin = 0.9999f;
        }
        size_t bin = (size_t)(u_bin * (float)QUANTUM_SIM_PROFILE_BINS);
        float density = hist[bin];

        float fade = 1.0f / (1.0f + hits[i].age_sec * 0.55f);
        float radius = 0.010f + 0.007f * density + ((hits[i].age_sec < 0.12f) ? 0.006f : 0.0f);
        Color c = (hits[i].age_sec < 0.12f)
            ? (Color){245, 255, 255, 235}
            : renderer_3d_screen_band_color(0.18f + 0.82f * density, base_col);
        c.a = (unsigned char)(60.0f + fade * (65.0f + 130.0f * density));
        DrawSphere((Vector3){sx, hit_y, hit_z}, radius, c);
    }
}

void renderer_3d_draw_scene(const QuantumSim *sim, const LabCameraController *cam) {
    if (!quantum_sim_is_valid(sim) || cam == NULL) {
        return;
    }

    BeginMode3D(cam->camera);
    renderer_3d_draw_bench(sim);
    renderer_3d_draw_wave_field(sim, cam->top_down_mode);
    renderer_3d_draw_electron_gun(sim);
    renderer_3d_draw_slit_barrier(sim);
    renderer_3d_draw_detector_screen(sim);
    renderer_3d_draw_particles(sim);
    renderer_3d_draw_hit_markers(sim);
    EndMode3D();
}

static void draw_intensity_histogram_hud(const QuantumSim *sim, int screen_w, int screen_h) {
    const int box_w = 360;
    const int box_h = 164;
    if (screen_w < box_w + 32 || screen_h < box_h + 32) {
        return;
    }

    int box_x = screen_w - box_w - 16;
    int box_y = screen_h - box_h - 16;
    DrawRectangle(box_x, box_y, box_w, box_h, (Color){16, 22, 32, 222});
    DrawRectangleLines(box_x, box_y, box_w, box_h, (Color){70, 120, 170, 230});

    char header[96];
    bool is_wave = (sim->params.display_mode == SIM_MODE_WAVE);
    if (is_wave) {
        int exp_pct = (int)(sim->wave_screen_exposure * 100.0f + 0.5f);
        snprintf(header,
                 sizeof(header),
                 "WAVE SCREEN INTENSITY  Signal:%d%%",
                 exp_pct);
    } else {
        snprintf(header,
                 sizeof(header),
                 "PARTICLE INTENSITY  Hits:%zu  V:%.2f",
                 quantum_sim_total_hits(sim),
                 quantum_sim_fringe_contrast(sim));
    }
    DrawText(header, box_x + 10, box_y + 8, 13, (Color){218, 236, 255, 255});

    int plot_x = box_x + 14;
    int plot_y = box_y + 30;
    int plot_w = box_w - 28;
    int plot_h = box_h - 58;
    DrawRectangle(plot_x, plot_y, plot_w, plot_h, (Color){10, 14, 22, 240});
    DrawRectangleLines(plot_x, plot_y, plot_w, plot_h, (Color){44, 62, 86, 255});

    float bars[QUANTUM_SIM_PROFILE_BINS];
    float analytical[QUANTUM_SIM_PROFILE_BINS];
    bool ok_bars = is_wave
        ? quantum_sim_get_wave_screen_profile(sim, bars, QUANTUM_SIM_PROFILE_BINS)
        : quantum_sim_get_histogram(sim, bars, QUANTUM_SIM_PROFILE_BINS);
    if (!ok_bars ||
        !quantum_sim_get_analytical_profile(sim, analytical, QUANTUM_SIM_PROFILE_BINS)) {
        return;
    }

    Color bar_col = renderer_3d_wavelength_color(sim->params.wavelength_nm);
    bar_col.a = 175;
    float bin_w = (float)plot_w / (float)QUANTUM_SIM_PROFILE_BINS;

    for (size_t i = 0; i < QUANTUM_SIM_PROFILE_BINS; ++i) {
        float h_norm = bars[i];
        if (h_norm > 0.0f) {
            int bh = (int)(h_norm * (float)(plot_h - 4));
            int bx = plot_x + (int)((float)i * bin_w);
            int bw = (int)ceilf(bin_w);
            Color c = renderer_3d_screen_band_color(h_norm, bar_col);
            c.a = 195;
            DrawRectangle(bx, plot_y + plot_h - bh - 1, bw, bh, c);
        }
    }

    /* Quantum eraser comparison overlay (dashed reference curve) */
    float coherent_ref[QUANTUM_SIM_PROFILE_BINS];
    float incoherent_ref[QUANTUM_SIM_PROFILE_BINS];
    bool has_ref = renderer_3d_quantum_eraser_reference(
        sim, coherent_ref, incoherent_ref, QUANTUM_SIM_PROFILE_BINS);
    if (has_ref && sim->params.slit_mode != WAVE_MODE_SINGLE_SLIT) {
        const float *ref_curve = (sim->params.slit_mode == WAVE_MODE_WHICH_WAY)
            ? coherent_ref
            : incoherent_ref;
        Color ref_col = (sim->params.slit_mode == WAVE_MODE_WHICH_WAY)
            ? (Color){92, 235, 255, 230}
            : (Color){140, 175, 225, 195};
        for (size_t i = 0; i + 1 < QUANTUM_SIM_PROFILE_BINS; i += 2) {
            Vector2 p0 = {
                (float)plot_x + ((float)i + 0.5f) * bin_w,
                (float)(plot_y + plot_h - 2) - ref_curve[i] * (float)(plot_h - 6)
            };
            Vector2 p1 = {
                (float)plot_x + ((float)(i + 1) + 0.5f) * bin_w,
                (float)(plot_y + plot_h - 2) - ref_curve[i + 1] * (float)(plot_h - 6)
            };
            DrawLineEx(p0, p1, 1.8f, ref_col);
        }
    }

    Color curve_col = (Color){255, 210, 90, 245};
    for (size_t i = 0; i + 1 < QUANTUM_SIM_PROFILE_BINS; ++i) {
        Vector2 p0 = {
            (float)plot_x + ((float)i + 0.5f) * bin_w,
            (float)(plot_y + plot_h - 2) - analytical[i] * (float)(plot_h - 6)
        };
        Vector2 p1 = {
            (float)plot_x + ((float)(i + 1) + 0.5f) * bin_w,
            (float)(plot_y + plot_h - 2) - analytical[i + 1] * (float)(plot_h - 6)
        };
        DrawLineEx(p0, p1, 2.0f, curve_col);
    }

    /* Compact legend */
    DrawRectangle(plot_x, box_y + box_h - 20, 10, 10, bar_col);
    DrawText(is_wave ? "Wave" : "Hits",
             plot_x + 14,
             box_y + box_h - 21,
             11,
             (Color){188, 212, 232, 255});
    DrawLineEx((Vector2){(float)(plot_x + 56), (float)(box_y + box_h - 15)},
               (Vector2){(float)(plot_x + 72), (float)(box_y + box_h - 15)},
               2.0f,
               curve_col);
    DrawText("I(y)", plot_x + 76, box_y + box_h - 21, 11, (Color){255, 224, 140, 255});
    if (sim->params.slit_mode != WAVE_MODE_SINGLE_SLIT) {
        Color leg_col = (sim->params.slit_mode == WAVE_MODE_WHICH_WAY)
            ? (Color){92, 235, 255, 240}
            : (Color){140, 175, 225, 220};
        const char *leg_text = (sim->params.slit_mode == WAVE_MODE_WHICH_WAY)
            ? "Eraser Coherent Ref"
            : "Which-Way Baseline";
        DrawLineEx((Vector2){(float)(plot_x + 118), (float)(box_y + box_h - 15)},
                   (Vector2){(float)(plot_x + 134), (float)(box_y + box_h - 15)},
                   2.0f,
                   leg_col);
        DrawText(leg_text, plot_x + 139, box_y + box_h - 21, 11, leg_col);
    }
}

static void draw_world_axis_label(const LabCameraController *cam,
                                  Vector3 world_pos,
                                  const char *label,
                                  Color accent,
                                  int screen_w,
                                  int screen_h) {
    Vector2 pt = GetWorldToScreen(world_pos, cam->camera);
    int tw = MeasureText(label, 11);
    int px = (int)pt.x - tw / 2;
    int py = (int)pt.y - 10;

    /* Skip labels that would collide with the left control panel or bottom-right HUD */
    if (px < 330 || px + tw > screen_w - 14 || py < 12 || py > screen_h - 24) {
        return;
    }
    if (px + tw > screen_w - 384 && py > screen_h - 190) {
        return;
    }

    DrawRectangle(px - 5, py - 2, tw + 10, 16, (Color){12, 18, 28, 200});
    DrawRectangleLines(px - 5, py - 2, tw + 10, 16, accent);
    DrawText(label, px, py, 11, accent);
}

void renderer_3d_draw_overlay(const QuantumSim *sim,
                              const LabCameraController *cam,
                              int screen_w,
                              int screen_h) {
    if (!quantum_sim_is_valid(sim) || cam == NULL || screen_w <= 0 || screen_h <= 0) {
        return;
    }

    const char *view_label = cam->top_down_mode
        ? "VIEW: 2D HEATMAP [V]"
        : "VIEW: 3D WAVE HEIGHTFIELD [V]";
    DrawRectangle(16, 44, 248, 28, (Color){18, 24, 34, 200});
    DrawRectangleLines(16, 44, 248, 28, (Color){72, 130, 180, 220});
    DrawText(view_label, 24, 51, 14, (Color){210, 232, 255, 255});

    float sx = renderer_3d_screen_x(sim);
    char slit_lbl[48];
    char dist_lbl[48];
    if (sim->params.slit_mode == WAVE_MODE_SINGLE_SLIT) {
        snprintf(slit_lbl, sizeof(slit_lbl), "Slit a=%.0fum", sim->params.slit_width_um);
    } else {
        snprintf(slit_lbl,
                 sizeof(slit_lbl),
                 "Slits a=%.0f d=%.0fum",
                 sim->params.slit_width_um,
                 sim->params.slit_separation_um);
    }
    snprintf(dist_lbl, sizeof(dist_lbl), "L = %.2fm", sim->params.screen_distance_m);

    draw_world_axis_label(cam,
                          (Vector3){RENDERER_GUN_X - 0.3f, RENDERER_BEAM_Y + 0.58f, 0.0f},
                          "Beam Source (+x)",
                          (Color){175, 215, 250, 240},
                          screen_w,
                          screen_h);
    draw_world_axis_label(cam,
                          (Vector3){RENDERER_BARRIER_X, 2.68f, 0.0f},
                          slit_lbl,
                          (Color){96, 228, 255, 245},
                          screen_w,
                          screen_h);
    draw_world_axis_label(cam,
                          (Vector3){0.5f * sx, 0.16f, RENDERER_BENCH_HALF_Z - 0.05f},
                          dist_lbl,
                          (Color){132, 205, 255, 235},
                          screen_w,
                          screen_h);
    draw_world_axis_label(cam,
                          (Vector3){sx, 2.48f, -RENDERER_SCREEN_HALF_Z + 0.15f},
                          "-y",
                          (Color){220, 228, 242, 235},
                          screen_w,
                          screen_h);
    draw_world_axis_label(cam,
                          (Vector3){sx, 2.48f, RENDERER_SCREEN_HALF_Z - 0.15f},
                          "+y Detector",
                          (Color){220, 228, 242, 235},
                          screen_w,
                          screen_h);

    draw_intensity_histogram_hud(sim, screen_w, screen_h);
}
