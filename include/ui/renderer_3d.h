/**
 * @file renderer_3d.h
 * @brief 3D optical bench and apparatus renderer using Raylib (Layer 3 UI).
 */

#ifndef DOUBLE_SLIT_UI_RENDERER_3D_H
#define DOUBLE_SLIT_UI_RENDERER_3D_H

#include "services/quantum_sim.h"
#include "ui/camera_controller.h"

/** @brief World-space X coordinate of the electron gun emission nozzle. */
#define RENDERER_GUN_X -4.0f
/** @brief World-space X coordinate of the slit barrier plane. */
#define RENDERER_BARRIER_X 0.0f
/** @brief World-space Y height of the optical beam centerline above the bench top. */
#define RENDERER_BEAM_Y 1.35f
/** @brief World-space half-width of the optical bench along Z. */
#define RENDERER_BENCH_HALF_Z 2.6f
/** @brief World-space half-width of the detector screen along Z. */
#define RENDERER_SCREEN_HALF_Z 2.1f

/**
 * @brief Converts a wavelength in nanometers to a representative visible/glow Color.
 * @param wavelength_nm Wavelength in nm (clamped safely; non-finite yields cyan).
 * @return Raylib Color representing the optical/de Broglie wavelength.
 */
Color renderer_3d_wavelength_color(float wavelength_nm);

/**
 * @brief Computes world-space X position of the detector screen from simulation screen_distance_m.
 * @param sim Pointer to QuantumSim (returns safe default if NULL or invalid).
 * @return World X position of the detector screen along the optical rail.
 */
float renderer_3d_screen_x(const QuantumSim *sim);

/**
 * @brief Draws the optical breadboard bench, twin rails, and coordinate grid lines.
 * @param sim Pointer to a valid QuantumSim.
 */
void renderer_3d_draw_bench(const QuantumSim *sim);

/**
 * @brief Draws the 3D electron/photon gun assembly and wavelength-tinted emitter nozzle.
 * @param sim Pointer to a valid QuantumSim.
 */
void renderer_3d_draw_electron_gun(const QuantumSim *sim);

/**
 * @brief Draws the adjustable single/double-slit barrier and optional which-way observer coils.
 * @param sim Pointer to a valid QuantumSim.
 */
void renderer_3d_draw_slit_barrier(const QuantumSim *sim);

/**
 * @brief Draws the movable phosphor detector screen mounted on the optical rail.
 * @param sim Pointer to a valid QuantumSim.
 */
void renderer_3d_draw_detector_screen(const QuantumSim *sim);

/**
 * @brief Renders the complete 3D laboratory scene within BeginMode3D/EndMode3D.
 * @param sim Pointer to a valid QuantumSim.
 * @param cam Pointer to an initialized LabCameraController.
 */
void renderer_3d_draw_scene(const QuantumSim *sim, const LabCameraController *cam);

#endif /* DOUBLE_SLIT_UI_RENDERER_3D_H */
