# Rugir

**Physics-driven combustion engine sound synthesis, written in Blood.**

Rugir ("to roar" in Portuguese) is an experimental headless engine simulator. It synthesizes sound from engine geometry, combustion, gas flow and mechanical vibration using physics and conventional DSP only. The CLI accepts detailed JSON engine and driving scenarios and exports audio stems alongside numerical telemetry.

> Research prototype: not a calibrated engine-design or dyno tool. Physical fidelity and perceptual realism are work in progress. The high-resolution models currently run offline, not in real time.

## Quick start

Install [Blood v0.0.23](https://github.com/anomalyco/blood/releases/tag/v0.0.23) and a compatible native compiler (Clang was used for the Linux development build). From the repository root:

```sh
blood check
blood test
blood lint
blood build --release --opt 3 -o rugir

mkdir -p results
./rugir validate examples/v2/v12.json examples/v2/third.json
./rugir render-f32 examples/v2/v12.json examples/v2/6500.json results/steady.wav
./rugir render-f32 examples/v2/v12.json examples/v2/neutral.json results/neutral.wav
./rugir render-f32 examples/v2/v12.json examples/v2/third.json results/third.wav
./rugir render-f32 examples/v2/i4.json examples/v2/baseline-rev.json results/i4-v2.wav
./rugir render-f32 examples/v2/v8.json examples/v2/baseline-rev.json results/v8-v2.wav
```

**Version 2 is the coupled, naturally aspirated baseline.** The 0.24 s steady run is the quickest V12 check. The 2.6 s neutral and 8 s third-gear examples integrate shaft speed from cylinder work. Expect minutes of CPU time for a pull. Use the same scenario files with `i4.json`, `v6.json`, `v8.json` or `v12.json` in `examples/v2`. Choose road and pedal settings suitable for the engine.

Use the [v2 engine](schemas/engine-v2.schema.json) and [v2 scenario](schemas/scenario-v2.schema.json) contracts together. The [coupled model notes](docs/coupled.md) cover migration, control timing, raw metrics and limits. Only the shared intake volume is active. The improved runner transport has an isolated benchmark. The divided-plenum termination failed its reflection check. The high structural tone remains unresolved.

## Legacy v1 replay

The original fixtures and golden checks are preserved. Run these after building above.

```sh
./rugir validate examples/engines/inline-four-baseline.json examples/scenarios/baseline-rev.json
./rugir render-f32 examples/engines/inline-four-baseline.json examples/scenarios/baseline-rev.json results/i4.wav
./rugir render-f32 examples/engines/v8-full.json examples/scenarios/baseline-rev.json results/v8.wav
```

These runs use identical 5.2 s controls with a blip, ramp, fuel-cut lift and reapplication. The inline four assumes an 87 mm bore, 84 mm stroke and 1-3-4-2 firing order. The cross-plane V8 has two exhaust banks. The 1,800–6,120 RPM timeline is prescribed. The geometry and controls are illustrative.

Keep seed 2026, RK2, 50 mm cells, 350 ms warmup and 2× oversampling at 48 kHz to reproduce the baseline. The fixed gain of 0.003 leaves headroom. For a listening copy, the reference used 30 ms cosine edge fades and constant gain to −26 LUFS per stereo clip. Keep the raw render for measurements.

The complete model is computationally expensive. For a quicker smoke test, use the linear waveguide with the supplied baseline configuration:

```sh
./rugir render-f32 examples/engines/v8-crossplane.json examples/scenarios/steady-2000.json results/quick.wav
```

The project was developed and tested on Linux. A Windows or macOS build has not yet been verified. If your Blood installation requires an explicit compiler, set `BLOOD_CC` to its executable.

## CLI

| Command | Purpose |
| --- | --- |
| `rugir validate ENGINE.json SCENARIO.json` | Validate inputs without simulating. |
| `rugir render ENGINE.json SCENARIO.json OUT.wav` | Render PCM16; refuse output that would clip. |
| `rugir render-f32 ENGINE.json SCENARIO.json OUT.wav` | Render IEEE float32 at fixed gain, preserving values beyond unity. |
| `rugir intake-bench OUT.csv` | Check isolated first-order and MUSCL-Hancock runner transport. |
| `rugir wave-bench OUT.csv` | Run the known-wave numerical accuracy benchmark. |

Each render writes a stereo mix, stereo exhaust stem, mono intake and mechanical stems, 100 Hz telemetry CSV, and JSON metrics. Output names are derived from the WAV path (for example `v8.wav.exhaust.wav`). Each file is atomically written; a collection of output files is not a single atomic transaction. Float output is not automatically normalized; reduce monitoring gain before playback.

## Legacy v1 configuration

The JSON contracts are documented in [engine schema](schemas/engine.schema.json) and [scenario schema](schemas/scenario.schema.json). Every declared property is required and the native parser rejects missing, unknown or duplicate keys. Runtime checks also validate cross-references, mode shapes, geometry and stability limits.

Engine configurations include:

- Bore, stroke, rod length, compression ratio, firing phase (720° cycle) and exhaust bank topology.
- Valve timing, lift, count and effective flow, intake plenum and two selectable combustion models.
- Primary/tailpipe geometry, taper, collector volume, resonators, wall thermal/friction properties, termination and radiation.
- Approximate turbo shaft dynamics, wastegate and compressor/turbine behavior; crank inertia and friction.
- Configurable structural mode frequencies, damping, participation per cylinder, valve seating mass/clearance and microphone distance.

Scenarios define a timeline of RPM, throttle, fuel cut and opposing load; sample rate, solver selection, mesh resolution, oversampling, deterministic seed and mix levels. Prescribed RPM is useful for labeled data generation; dynamic RPM integrates crankshaft energy. The example configurations are constructed engineering approximations, not manufacturer-certified data.

### Simulation modes

| Mode | Description |
| --- | --- |
| `waveguide` | Fast linear traveling-wave approximation. |
| `gasdynamics` | Baseline HLLC finite-volume solver with MC slope reconstruction and forward Euler time stepping. |
| `gasdynamics-rk2` | Conservative, stage-coupled second-order time integration. |
| `gasdynamics-weno` | WENO-Z reconstruction with SSPRK3 transport, variable-area ducts and checked mass/energy balances. |

Advanced modes include a causal approximate open-pipe radiation load, Darcy-Weisbach friction and convective heat transfer, volume-flow monopole radiation, flow-dependent Strouhal turbulence and pressure-driven structural modes. The full coupled engine is not uniformly third-order because external cylinder/valve sources are held over outer steps. Fine-resolution modes are intentionally expensive and checked for positivity and CFL stability.

### Legacy exhaust sound path

RK2 and WENO use a parallel acoustic path. Signed exhaust valve flow drives each primary, with seeded fluctuations that follow estimated valve Mach number and effective opening. Waves scatter at shared junctions and reflect from the valves and pipe ends. The radiated volume-flow derivative rolls off near the outlet aperture limit. An 800 Hz complementary crossover combines low frequencies from the gas solver with high frequencies from this duct path. The fluctuating source affects sound only. Gas mass, energy and crank motion still use the original valve discharge.

The acoustic path assumes constant nominal duct temperature and diameter per tube. The gas solver retains its taper and wall models. Broadband energy depends on grid resolution and turbulence assumptions. The test in `scripts/verify.py` checks a known spectrum for regressions, without assigning it a realism score.

## Testing

```sh
blood check
blood test
blood lint
blood build --release --opt 3 -o rugir
python -m pip install -r scripts/requirements.txt
python scripts/verify.py
python scripts/check_contact.py
python scripts/verify_coupled.py --full
```

Python is used for integration checks and reproducible analysis only. The simulator itself is native Blood. The [research notes](docs/research.md) document numerical results, reference comparisons and known gaps.

## Project status

- **Implemented:** deterministic headless rendering, checked JSON, alternative combustion and fluid solvers, fuel cut, dynamic crank, approximate forced induction, stems/telemetry, geometry-dependent gas and acoustic models.
- **Next:** calibrated real-engine validation, improved primary-pressure-to-audio radiation and multi-rate/low-dissipation acoustic propagation, measured valve and plenum boundaries, engine-specific modal measurements and performance optimization.
- **Not claimed:** full 3D CFD, real-time high-fidelity execution, accurate engineering predictions, or validated equivalence to a specific vehicle.

## Acknowledgments

Special thanks to **Ange Yaghi (AngeTheGreat)**, whose [original Engine Simulator](https://github.com/ange-yaghi/engine-sim) and [technical devlogs](https://www.youtube.com/@AngeTheGreat) inspired Rugir and provided a valuable reference for comparison. Rugir is an independent Blood implementation, not an official port or successor. No upstream C++ source, executable, recorded impulse responses, or other audio assets are bundled.

## License

Rugir is open source under the [MIT License](LICENSE), matching the license of the original Engine Simulator. The original copyright and license notice is preserved in [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).
