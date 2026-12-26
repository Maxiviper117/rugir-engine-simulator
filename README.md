# Rugir

**Physics-driven combustion engine sound synthesis, written in Blood.**

Rugir ("to roar" in Portuguese) is an experimental headless engine simulator. It produces controllable, procedural engine audio from engine geometry, combustion, gas flow and mechanical vibration, rather than playing recorded engine samples. The CLI accepts detailed JSON engine and driving scenarios and exports audio stems alongside numerical telemetry.

> Research prototype: not a calibrated engine-design or dyno tool. Physical fidelity and perceptual realism are work in progress. The high-resolution models currently run offline, not in real time.

## Quick start

Install [Blood v0.0.23](https://github.com/anomalyco/blood/releases/tag/v0.0.23) and a compatible native compiler (Clang was used for the Linux development build). From the repository root:

```sh
blood check
blood test
blood lint
blood build --release --opt 3 -o rugir

mkdir -p results
./rugir validate examples/engines/v8-full.json examples/scenarios/rev-v8.json
./rugir render-f32 examples/engines/v8-full.json examples/scenarios/rev-v8.json results/v8.wav
```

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
| `rugir wave-bench OUT.csv` | Run the known-wave numerical accuracy benchmark. |

Each render writes a stereo mix, stereo exhaust stem, mono intake and mechanical stems, 100 Hz telemetry CSV, and JSON metrics. Output names are derived from the WAV path (for example `v8.wav.exhaust.wav`). Each file is atomically written; a collection of output files is not a single atomic transaction. Float output is not automatically normalized; reduce monitoring gain before playback.

## Configuration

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

### Valve blowdown experiment

For an A/B run, set `jet_model` to `"strouhal-blowdown"` in both banks of a copy of `examples/engines/v8-full.json`. The original `"strouhal"` model remains available. Try both engines with `examples/scenarios/loaded-v8.json` for dynamic acceleration or `examples/scenarios/rev-v8.json` for prescribed RPM. Use `render-f32` and the same monitoring attenuation for both files. These examples can exceed unity. See [calibration and limitations](docs/research.md#valve-blowdown-experiment).

## Testing

```sh
blood check
blood test
blood lint
blood build --release --opt 3 -o rugir
python -m pip install -r scripts/requirements.txt
python scripts/verify.py
```

Python is used for integration checks and reproducible analysis only. The simulator itself is native Blood. The [research notes](docs/research.md) document numerical results, reference comparisons and known gaps.

## Project status

- **Implemented:** deterministic headless rendering, checked JSON, alternative combustion and fluid solvers, fuel cut, dynamic crank, approximate forced induction, stems/telemetry, geometry-dependent gas and acoustic models.
- **Next:** calibrated real-engine validation, improved primary-pressure-to-audio radiation and multi-rate/low-dissipation acoustic propagation, temperature-dependent thermodynamic properties, engine-specific modal measurements and performance optimization.
- **Not claimed:** full 3D CFD, real-time high-fidelity execution, accurate engineering predictions, or validated equivalence to a specific vehicle.

## Acknowledgments

Special thanks to **Ange Yaghi (AngeTheGreat)**, whose [original Engine Simulator](https://github.com/ange-yaghi/engine-sim) and [technical devlogs](https://www.youtube.com/@AngeTheGreat) inspired Rugir and provided a valuable reference for comparison. Rugir is an independent Blood implementation, not an official port or successor. No upstream C++ source, executable, recorded impulse responses, or other audio assets are bundled.

## License

Rugir is open source under the [MIT License](LICENSE), matching the license of the original Engine Simulator. The original copyright and license notice is preserved in [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).
