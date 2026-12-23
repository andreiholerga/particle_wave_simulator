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
 * @brief Maps normalized wave intensity in [0, 1] to a vivid heat-tinted Color.
 * @param norm_intensity Normalized intensity in [0.0f, 1.0f] (clamped; non-finite yields 0).
 * @param base_tint Wavelength color tint.
 * @param alpha Output alpha channel [0, 255].
 * @return Interpolated Raylib Color from deep blue -> base_tint -> bright highlight.
 */
Color renderer_3d_intensity_color(float norm_intensity, Color base_tint, unsigned char alpha);

/**
 * @brief Maps normalized detector screen intensity in [0, 1] to a wide-dynamic-range
 *        phosphor glow color so dim side fringes and blazing central maxima stay visually distinct.
 * @param norm_intensity Normalized screen intensity in [0.0f, 1.0f] (clamped; non-finite yields 0).
 * @param base_tint Wavelength color tint.
 * @return Opaque Raylib Color ranging from dark charcoal -> dim tint -> vivid tint -> white-hot peak.
 */
Color renderer_3d_screen_band_color(float norm_intensity, Color base_tint);

/**
 * @brief Computes world-space X position of the detector screen from simulation screen_distance_m.
 * @param sim Pointer to QuantumSim (returns safe default if NULL or invalid).
 * @return World X position of the detector screen along the optical rail.
 */
float renderer_3d_screen_x(const QuantumSim *sim);

/**
 * @brief Maps a physical detector screen y-coordinate in meters to 3D world Z.
 * @param sim Pointer to QuantumSim.
 * @param screen_y_m Physical transverse coordinate in meters.
 * @return Clamped world Z position in [-RENDERER_SCREEN_HALF_Z, RENDERER_SCREEN_HALF_Z].
 */
float renderer_3d_map_screen_y(const QuantumSim *sim, float screen_y_m);

/**
 * @brief Returns the 3D world aperture width of each slit opening along Z.
 * @param sim Pointer to QuantumSim.
 * @return Slit opening width in world units (0.0f if sim is NULL or invalid).
 */
float renderer_3d_slit_width_world(const QuantumSim *sim);

/**
 * @brief Returns the 3D world half-separation between double-slit apertures along Z.
 * @param sim Pointer to QuantumSim.
 * @return Half-separation in world units (0.0f for single-slit or invalid sim).
 */
float renderer_3d_slit_half_sep_world(const QuantumSim *sim);

/**
 * @brief Evaluates coherent double-slit and incoherent which-way comparison profiles
 *        for the quantum eraser HUD overlay.
 * @param sim Pointer to a valid QuantumSim.
 * @param out_coherent Destination buffer of length QUANTUM_SIM_PROFILE_BINS for coherent I(y).
 * @param out_incoherent Destination buffer of length QUANTUM_SIM_PROFILE_BINS for collapsed I(y).
 * @param len Length of both output arrays (must equal QUANTUM_SIM_PROFILE_BINS).
 * @return true if profiles were computed cleanly, false on invalid inputs or length mismatch.
 */
bool renderer_3d_quantum_eraser_reference(const QuantumSim *sim,
                                          float *out_coherent,
                                          float *out_incoherent,
                                          size_t len);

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
 * @brief Renders the live |psi(x, y, t)|^2 field as a 3D heightfield mesh or 2D top-down heatmap.
 * @param sim Pointer to a valid QuantumSim.
 * @param flat_heatmap When true, renders a flat 2D top-down heatmap instead of 3D elevation.
 */
void renderer_3d_draw_wave_field(const QuantumSim *sim, bool flat_heatmap);

/**
 * @brief Renders active flying particles traveling from gun through slits to screen.
 * @param sim Pointer to a valid QuantumSim.
 */
void renderer_3d_draw_particles(const QuantumSim *sim);

/**
 * @brief Renders glowing phosphor impact markers on the front face of the detector screen.
 * @param sim Pointer to a valid QuantumSim.
 */
void renderer_3d_draw_hit_markers(const QuantumSim *sim);

/**
 * @brief Renders the complete 3D laboratory scene within BeginMode3D/EndMode3D.
 * @param sim Pointer to a valid QuantumSim.
 * @param cam Pointer to an initialized LabCameraController.
 */
void renderer_3d_draw_scene(const QuantumSim *sim, const LabCameraController *cam);

/**
 * @brief Renders 2D HUD overlays (view mode indicator and live charts) in screen space.
 * @param sim Pointer to a valid QuantumSim.
 * @param cam Pointer to an initialized LabCameraController.
 * @param screen_w Current window width in pixels.
 * @param screen_h Current window height in pixels.
 */
void renderer_3d_draw_overlay(const QuantumSim *sim,
                              const LabCameraController *cam,
                              int screen_w,
                              int screen_h);

#endif /* DOUBLE_SLIT_UI_RENDERER_3D_H */
