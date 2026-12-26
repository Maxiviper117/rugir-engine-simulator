# Research and validation

Rugir is an original experimental Blood implementation. The original MIT-licensed [AngeTheGreat Engine Simulator](https://github.com/ange-yaghi/engine-sim) was used independently as a headless comparison oracle, not copied into this repository. Original reference source revision: `85f7c3b959a908ed5232ede4f1a4ac7eafe6b630`. Reference flow coefficients and engine specs are approximate; its pressure and acoustic metrics are not measured physical truth.

## Controlled numerical tests

A small-amplitude periodic traveling pressure wave (128 cells, 10 Pa amplitude, four periods) exercises the same HLLC flux and reconstruction methods as the numerical transport. At CFL 0.15:

| Cells per wavelength | MC + Euler amplitude retained | MC + RK2 | WENO-Z + SSPRK3 |
| ---: | ---: | ---: | ---: |
| 32 | 123.58% | 96.06% | 99.99% |
| 16 | 119.28% | 74.50% | 99.59% |
| 8 | 52.93% | 12.58% | 88.39% |
| 4 | 0.019% | 0.0018% | 1.60% |

At 16 cells/wavelength, WENO phase error was about 0.04 degrees compared with about 6.87 degrees for the baseline. High-resolution WENO is still dissipative when badly under-resolved. Mass and energy in the periodic tests remain conserved to floating-point precision. The pressure-ratio-ten shock test verifies positive states and conservation.

A matched 2.0 L I4 at 4,000 RPM, 0.4s capture after 0.4s warmup, using WENO and a radiation boundary:

| Cell size | Physics clock | Render time (one Linux cloud CPU run) | 1–8 kHz spectral energy | Indicated torque |
| --- | ---: | ---: | ---: | ---: |
| 50 mm | 96 kHz | 4.1 s | 0.198% | 108.530 Nm |
| 20 mm | 192 kHz | 18.6 s | 0.285% | 108.543 Nm |
| 10 mm | 384 kHz | 112.3 s | 0.526% | 108.557 Nm |
| 5 mm | 768 kHz | 497.7 s | 0.767% | 108.562 Nm |

All cases had 53 firing events, zero limited steps, mass residual below 10⁻¹⁷ kg and very small per-tube energy residuals. This highlights increasing resolution's cost, not an established perceptual improvement; high-frequency audio remains a challenge.

The 4.5-second V8 rev case (850–6500 RPM, 489 combustion events) compared baseline, physical wall/termination, volume-flow/turbulence, and structural mode variants. The final mechanical source changed the sound while leaving aero-only exhaust and intake stems and engine telemetry byte-identical. Native validation passed 21 tests. The complete render was much slower than real time; primitive-state caching reduced one matched short benchmark from 15.789 to 14.233 seconds with bit-identical audio and telemetry.

## Model boundaries

- Ideal gas with constant heat capacities and gas constant; no full chemical kinetics or composition-varying EOS.
- Single-zone cylinder, quasi-1D pipes and lumped collector. The cylinder/valve coupling is split from the RK transport.
- Approximate laminar/turbulent flame envelope, valve flow coefficients, radiation impedance, wall convection and structural modal transfer. These are not measured, jointly calibrated parameters.
- The turbo model is a mean-flow shaft energy approximation, not a measured compressor map. No full drivetrain or starter.
- High-frequency source balance should be checked against actual engine recordings under known RPM, throttle/load and microphone placement. Numerical conservation is necessary but not sufficient.

## Sources and further reading

- [Original Engine Simulator](https://github.com/ange-yaghi/engine-sim) — reference architecture and combustion/synthesis concepts, MIT license.
- [AngeTheGreat: Improving My Engine Sound Simulator With Real Data](https://youtu.be/sUdnJTC2w9I) — published chapter descriptions cover high-resolution solvers, valves, friction, turbulence and boundaries.
- [AngeTheGreat: Adding Mechanical Sound Simulation to My Audio Engine](https://youtu.be/qj5F_s3veiU) — published chapters cover mechanical sources, outlet modeling, filtering and distance.
- Chiatti & Chiavola, [Prediction of Small Engine Noise Radiation by the Multi-Code Approach](https://doi.org/10.4271/2001-01-1838).
- Knutsson & Bodén, [IC-Engine Intake Acoustic Source Data from Non-Linear Simulations](https://doi.org/10.4271/2007-01-2209).
- Ciric & Milivojčević, [Sounds of Vehicle Internal Combustion Engines](https://doi.org/10.5281/zenodo.18777405) — CC BY 4.0 research dataset; download not completed and no recordings included. Garage microphone recordings are not a matched dyno experiment.

## Valve blowdown experiment

The [original MIT simulator's synthesis input](https://github.com/ange-yaghi/engine-sim/blob/85f7c3b959a908ed5232ede4f1a4ac7eafe6b630/src/piston_engine_simulator.cpp) includes runner pressure and directional dynamic pressure per cylinder. That suggested checking sources upstream of the tailpipe. The following independent approximation uses the valve momentum flux. No upstream audio or code is included.

With RK2 or WENO, `strouhal-blowdown` keeps outlet Strouhal radiation and adds a compact force dipole at each primary. For positive exhaust flow the pressure ratio and upstream temperature give isentropic speed U up to the sonic throat. The effective force in newtons is

    F = mass_flow * U * (0.25 + 0.01 * z)
    p = jet_noise_gain * dF/dt / (4 pi c_air microphone_distance_m)

Here z is seeded independently per cylinder and passed through two poles with characteristic frequency 0.2 U / exhaust valve diameter (100–12000 Hz). The scale follows the sum of squared impulse-response taps for a fixed pole and uniform innovations. The derivative is taken at the physics clock before the existing decimator. A closing valve can produce a final transient. Reverse flow supplies no force. The dipole does not feed back into the solver.

The 0.25 coherent and 0.03 RMS turbulent fractions are listening estimates including projection and transmission. Bank gain controls both outlet and valve coupling. The bank mic distance and pan stand in for primary placement. Wall impedance, propagation delays, valve curtain jet geometry, directivity and shielding are unresolved. The model cannot predict absolute SPL. No measured or upstream matched audio is used for calibration.

### Controlled checks

Use `inline-four-full.json` with `resolution-coarse.json`, setting intake and mechanical gain to 0.25 and 0.1 respectively. At 4000 RPM and throttle 0.45 the baseline exhaust RMS was −3.30 dBFS. With both pressure mix and jet gain zero the volume-flow path alone measured −9.13 dBFS. Subtracting separate pressure-off and jet-off runs from the baseline isolated −9.38 dBFS of pressure and −52.17 dBFS of outlet turbulence. These signals are correlated. Levels cannot be added in dB.

Changing only the jet model and subtracting the baseline mix isolates −26.46 dBFS of valve sound. Repeating the pair at full throttle gives −25.59 dBFS. Repeating at 0.45 with fuel cut throughout gives −52.72 dBFS. This is a fired versus motored comparison including gas-state changes. It does not isolate instantaneous heat release. Measurements use stereo sample RMS on raw float files, with no peak adjustment.
