# Double-Slit Wave-Particle Simulator

An interactive 3D C99 desktop laboratory illustrating **quantum wave-particle duality**, **Fraunhofer single/double-slit diffraction**, and **which-way observer collapse**, built with a strict 3-tier layered architecture, custom from-scratch math & PDE frameworks, full input validation, `100.00%` line / `99.87%` branch coverage, Doxygen API documentation, and Raylib/raygui 3D visualization.

![3D Wave Heightfield & Screen Interference Fringes](docs/screenshots/01_3d_wave.png)

---

## Features & Physics Model

- **2D Time-Dependent Schrodinger PDE Tank**: Split-operator / finite-difference complex wave solver (`pde_solver`) with perfectly-matched/sponge absorbing boundaries, adjustable slit barrier geometry, and live wave heightfield (`|psi(x, y, t)|^2`) or overhead 2D heatmap projection.
- **Wave-Particle Monte Carlo Duality**: Inverse-CDF Born-rule sampler (`sampler`) launching individual quanta from the emitter gun through the slits onto a phosphor detector screen (`detector_screen`) while matching the Fraunhofer analytical curve $I(y)$.
- **Which-Way Observer Collapse & Quantum Eraser Overlay**: Enabling which-way sensors decoheres slit phase symmetry, collapsing interference fringes down to $I_1 + I_2$ while displaying a dashed coherent/incoherent comparison reference inside the live `DETECTOR INTENSITY` chart.
- **Interactive Controls & Live Telemetry**: Pause/Play/Step/Reset transport bar, wavelength (`200–1200 nm`), slit width $a$ (`2–200 um`), slit separation $d$ (`10–1000 um`), screen distance $L$ (`0.20–5.00 m`), emission rate (`1–2000 /s`), presets, live fringe spacing $\Delta y = \lambda L / d$, Michelson visibility $V$, and inline validation banners with one-click parameter clamping.

![Which-Way Observer Collapse](docs/screenshots/03_which_way_collapse.png)

---

## 3-Tier C99 Architecture

```text
Layer 3 — Presentation & Input (ui_lib + sim)
  ├── include/ui/camera_controller.h   src/ui/camera_controller.c   (3D orbit, 2D top-down, smooth reset)
  ├── include/ui/renderer_3d.h         src/ui/renderer_3d.c         (optical bench, calipers, HUD, eraser ref)
  ├── include/ui/gui_controls.h        src/ui/gui_controls.c        (raygui panel, telemetry, shortcuts)
  ├── include/ui/screenshot.h          src/ui/screenshot.c          (batch 1280x760 showcase PNG capture)
  └── src/main.c                                                    (application entrypoint & --capture-states)
         │ depends on
         ▼
Layer 2 — Simulation Services & Validation (services_lib)
  ├── include/services/validation.h      src/services/validation.c      (bounds checking & sanitization)
  ├── include/services/detector_screen.h src/services/detector_screen.c (bins, hit ring buffer, Michelson V)
  └── include/services/quantum_sim.h     src/services/quantum_sim.c     (PDE + particle lifecycle orchestrator)
         │ depends on
         ▼
Layer 1 — Custom Math Frameworks from Scratch (math_lib)
  ├── include/math/complex.h           src/math/complex.c           (complex arithmetic & polar ops)
  ├── include/math/vec3.h              src/math/vec3.c              (2D/3D vector math)
  ├── include/math/complex_grid.h      src/math/complex_grid.c      (2D dynamic Complex field grid)
  ├── include/math/wave_math.h         src/math/wave_math.c         (sinc, Fraunhofer 1/2-slit/which-way)
  ├── include/math/sampler.h           src/math/sampler.c           (xorshift64* PRNG + inverse-CDF)
  └── include/math/pde_solver.h        src/math/pde_solver.c        (2D wave propagator & sponge boundaries)
```

---

## Prerequisites

- C99 compiler (`clang` or `gcc`) with strict warning checks (`-Wall -Wextra -Wpedantic`)
- `cmake` (>= 3.14) and `ctest`
- Internet access on first configure (CMake `FetchContent` pulls `raylib 5.0`, `raygui 4.0`, and `Unity v2.6.0`), or local cached paths passed via `-DFETCHCONTENT_SOURCE_DIR_*`
- Optional for documentation & coverage reports:
  - `doxygen` (`Doxyfile`)
  - LLVM coverage tools (`llvm-profdata`, `llvm-cov`, e.g. `xcrun llvm-profdata` / `xcrun llvm-cov` on macOS)

---

## Build & Run

```bash
# Clean-room configure & build
cmake -S . -B build
cmake --build build

# Launch the interactive 3D simulator
./build/sim
```

### Keyboard Shortcuts & Manual

| Key / Control | Action |
| :--- | :--- |
| `Space` | Pause / Resume simulation |
| `S` | Single-step one discrete frame |
| `R` | Reset wave field, active particles, and screen hits |
| `1` – `4` | Load presets (`Young 2-Slit`, `1-Slit Diff`, `Which-Way`, `Short UV`) |
| `V` | Toggle `3D Wave Mesh` vs `2D Heatmap` overhead camera |
| `C` | Smooth cubic ease-out camera reset |
| `H` | Collapse / Expand the control panel |
| Right-Drag / Arrows / Wheel | Orbit and zoom around the optical bench |

See [docs/USER_MANUAL.md](docs/USER_MANUAL.md) for a step-by-step visual walkthrough covering all UI states, and regenerate the showcase PNGs with:

```bash
./build/sim --capture-states docs/screenshots
```

---

## Unit & Integration Tests (CTest + Unity)

All 14 test executables (75 Unity test cases across `math_lib`, `services_lib`, and `ui_lib`) run headlessly via CTest:

```bash
ctest --test-dir build --output-on-failure -V
```

---

## Code Coverage (`>=99%` on `math_lib` & `services_lib`)

Verified offline with AppleClang + `llvm-cov`: **`100.00%` lines (1544/1544)**, **`100.00%` functions (143/143)**, **`100.00%` regions (1267/1267)**, and **`99.87%` branches (743/744)**.

```bash
# Configure an instrumented build (for offline runs, pass -DFETCHCONTENT_SOURCE_DIR_* from build/_deps/)
cmake -S . -B /tmp/double_slit_cov -DENABLE_COVERAGE=ON \
  -DFETCHCONTENT_SOURCE_DIR_RAYLIB="$PWD/build/_deps/raylib-src" \
  -DFETCHCONTENT_SOURCE_DIR_UNITY="$PWD/build/_deps/unity-src" \
  -DFETCHCONTENT_SOURCE_DIR_RAYGUI="$PWD/build/_deps/raygui-src"
cmake --build /tmp/double_slit_cov

# Run instrumented tests and merge profile data
cmake -E env LLVM_PROFILE_FILE=/tmp/double_slit_cov/cov-%p.profraw \
  ctest --test-dir /tmp/double_slit_cov --output-on-failure
xcrun llvm-profdata merge -sparse /tmp/double_slit_cov/cov-*.profraw -o /tmp/double_slit_cov/cov.profdata

# Print coverage summary report
xcrun llvm-cov report \
  /tmp/double_slit_cov/test_complex \
  -object=/tmp/double_slit_cov/test_vec3 \
  -object=/tmp/double_slit_cov/test_complex_grid \
  -object=/tmp/double_slit_cov/test_wave_math \
  -object=/tmp/double_slit_cov/test_sampler \
  -object=/tmp/double_slit_cov/test_pde_solver \
  -object=/tmp/double_slit_cov/test_validation \
  -object=/tmp/double_slit_cov/test_detector_screen \
  -object=/tmp/double_slit_cov/test_quantum_sim \
  -object=/tmp/double_slit_cov/test_quantum_integration \
  -instr-profile=/tmp/double_slit_cov/cov.profdata \
  "$PWD/src/math" "$PWD/src/services"

# Regenerate HTML coverage report into docs/coverage/
xcrun llvm-cov show --format=html --output-dir=docs/coverage --show-branches=count \
  /tmp/double_slit_cov/test_complex \
  -object=/tmp/double_slit_cov/test_vec3 \
  -object=/tmp/double_slit_cov/test_complex_grid \
  -object=/tmp/double_slit_cov/test_wave_math \
  -object=/tmp/double_slit_cov/test_sampler \
  -object=/tmp/double_slit_cov/test_pde_solver \
  -object=/tmp/double_slit_cov/test_validation \
  -object=/tmp/double_slit_cov/test_detector_screen \
  -object=/tmp/double_slit_cov/test_quantum_sim \
  -object=/tmp/double_slit_cov/test_quantum_integration \
  -instr-profile=/tmp/double_slit_cov/cov.profdata \
  "$PWD/src/math" "$PWD/src/services"

cmake -E rm -rf /tmp/double_slit_cov
```

Checked-in report: [docs/coverage/index.html](docs/coverage/index.html)

---

## API Documentation (Doxygen)

Every public header (`include/math/`, `include/services/`, `include/ui/`) and implementation macro is documented with Doxygen annotations (`WARN_AS_ERROR = FAIL_ON_WARNINGS`, 0 warnings):

```bash
doxygen Doxyfile
```

Checked-in API documentation: [docs/api/index.html](docs/api/index.html)
