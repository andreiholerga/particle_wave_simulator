# Double-Slit Wave-Particle Simulator — User Manual

Welcome to the **Double-Slit Wave-Particle Simulator**, an interactive 3D C99 desktop laboratory exploring quantum wave-particle duality, Fraunhofer diffraction, and which-way measurement collapse.

---

## 1. Launching the Application

From the `double_slit` repository root:

```bash
cmake -S . -B build
cmake --build build
./build/sim
```

The simulator opens a resizable 1280x760 OpenGL laboratory bench featuring:
- **Top-left View Badge**: Current 3D or 2D camera projection mode.
- **Left Experiment Control Panel (`EXPERIMENT CONTROLS`)**: Transport controls, parameter sliders, experiment mode switches, presets, live telemetry, and validation banner.
- **Center 3D Optical Bench**: Electron/photon emitter gun, adjustable single/double-slit barrier with caliper indicators (`a`, `d`), optical distance ruler (`L`), live $|\psi(x, y, t)|^2$ wave tank, flying particles, and phosphor detector screen.
- **Bottom-right Detector Intensity HUD (`DETECTOR INTENSITY`)**: Live particle hit histogram, analytical $I(y)$ Fraunhofer curve, and Quantum Eraser / Which-Way baseline comparison overlay.

---

## 2. Step-by-Step Guide to All UI States & Controls

### Step 1: Exploring the 3D Wave & Coherent Double-Slit Interference (`Young 2-Slit`)

![3D Wave Heightfield & Screen Interference Fringes](screenshots/01_3d_wave.png)

1. Press **`[1]`** (or click **`Young 2-Slit`** under **Presets [1-4]**) to load the coherent double-slit **Wave** configuration ($\lambda = 550\,\text{nm}$, slit width $a = 20.0\,\mu\text{m}$, slit separation $d = 100\,\mu\text{m}$, screen distance $L = 1.50\,\text{m}$).
2. Observe the 3D wave heightfield diffracting through both slits (`Slits a=20 d=100um`) and projecting luminous interference bands directly onto the detector screen.
3. Read the live telemetry card inside the control panel:
   - **State & Clock**: `State: RUNNING | t=...s`
   - **Particle Counter**: Total accumulated hits and active particles in flight.
   - **Theoretical Fringe Spacing**: $\Delta y = \lambda L / d$ in millimeters (e.g., `8.25 mm`).
   - **Michelson Fringe Visibility**: $V = (I_{\max} - I_{\min}) / (I_{\max} + I_{\min}) \in [0.00, 1.00]$.

---

### Step 2: Particle-by-Particle Statistical Accumulation (`Particle` View)

![Particle Accumulation Interference Fringes](screenshots/02_particle_accumulation.png)

1. Click **`Particle`** in the **Physics Mode** row (mutually exclusive with **Wave** mode) to run discrete particle quanta landing on the phosphor screen.
2. Drag the **Emission Rate** slider rightwards (e.g., to `1200 /s`) to watch interference fringes emerge from individual hits.
3. Compare the green bars in the **DETECTOR INTENSITY** chart against the gold analytical $I(y)$ curve and the dashed **Which-Way Baseline** envelope. Constructive interference peaks exceed the classical incoherent sum, while destructive nodes drop to zero ($V \approx 1.00$).

---

### Step 3: Which-Way Observer Collapse & Quantum Eraser Overlay (`Which-Way` Preset)

![Which-Way Observer Collapse and Quantum Eraser Reference](screenshots/03_which_way_collapse.png)

1. Press **`[3]`** or click **`Observer`** in **Slit Mode** (or **`Which-Way`** under **Presets [1-4]**).
2. Glowing orange which-way sensor rings appear beside each slit aperture to detect which slit each particle traverses.
3. Measuring the path destroys phase coherence between the two slits:
   - Particles redistribute smoothly under the single-slit diffraction envelope ($I_1 + I_2$).
   - **Michelson Visibility $V$ drops sharply** (for example, down to $V \approx 0.30$).
   - The detector HUD overlays a cyan dashed **`Eraser Coherent Ref`** curve showing the coherent fringes that vanish upon observation and would reappear if path information were erased.

---

### Step 4: Overhead 2D Intensity Heatmap & Tighter UV Fringes (`Short UV` + `[V]`)

![Overhead 2D Heatmap Projection in UV Mode](screenshots/04_heatmap_2d.png)

1. Press **`[4]`** (or click **`Short UV`**) to switch to short-wavelength ultraviolet light ($\lambda = 380\,\text{nm}$, $d = 180\,\mu\text{m}$, $L = 2.20\,\text{m}$), reducing fringe spacing to $\Delta y = 4.64\,\text{mm}$.
2. Press **`[V]`** (or click **`2D Heatmap`** under **Projection**) to lock the camera vertically overhead, transforming the 3D heightfield into a flat 2D probability heatmap aligned directly with the detector impact bands.
3. Press **`[V]`** again to switch back to 3D perspective, or press **`[C]`** for a smooth cubic ease-out camera reset.

---

### Step 5: Input Validation & Safe Parameter Recovery

![Invalid Parameter Validation Banner with Clamp Recovery](screenshots/05_validation_banner.png)

1. All parameters are strictly validated before reaching the Layer 2 simulation engine (`quantum_sim_set_params`):
   - Wavelength: `200 – 1200 nm`
   - Slit Width ($a$): `2.0 – 200.0 um`
   - Slit Separation ($d$): `10 – 1000 um` (in `2-Slit` and `Observer` modes, $d > a$ is enforced so slits cannot overlap)
   - Screen Distance ($L$): `0.20 – 5.00 m`
   - Emission Rate: `1 – 2000 /s`
2. If you drag **Slit Width ($a$)** $\ge$ **Slit Separation ($d$)** (e.g. $a = 120.0\,\mu\text{m}$, $d = 80\,\mu\text{m}$), the simulator refuses the invalid geometry without crashing or corrupting the live run and highlights a red **`INVALID PARAMETER:`** banner explaining the constraint.
3. Click **`Clamp`** inside the error banner to automatically sanitize the draft to the nearest safe physical bounds via `validation_clamp_params()`.

---

## 3. Complete Controls & Keyboard Shortcuts Reference

| Control / Shortcut | Action |
| :--- | :--- |
| **`Space`** / **Pause \| Play** | Pause or resume live wave & particle simulation |
| **`S`** / **Step [S]** | Pause if running and advance exactly one discrete simulation frame |
| **`R`** / **Reset [R]** | Clear wave grid, active flying particles, detector histogram, and clock |
| **`1` – `4`** | Load experiment presets: `Young 2-Slit`, `1-Slit Diff`, `Which-Way`, `Short UV` |
| **`H`** / **Hide \| Open** | Collapse or expand the left-hand `EXPERIMENT CONTROLS` panel |
| **`V`** | Toggle between **3D Wave Mesh** perspective and **2D Heatmap** overhead view |
| **`C`** | Smoothly ease camera back to default 3/4 bench perspective |
| **Right-Mouse Drag** / **Arrow Keys** | Orbit azimuth and elevation around the optical bench |
| **Mouse Wheel** | Zoom toward or away from the optical bench |

---

## 4. Automated Batch Screenshot Regeneration

You can regenerate all five documentation screenshots automatically from the CLI:

```bash
./build/sim --capture-states docs/screenshots
```
