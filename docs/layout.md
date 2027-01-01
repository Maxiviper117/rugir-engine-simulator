# Source map

Start at [src/main.blood](../src/main.blood) for CLI commands or [dashboard/src/main.blood](../dashboard/src/main.blood) for the Blood UI. Both use the live engine in [src/coupled/live.blood](../src/coupled/live.blood).

## Simulation

The root [package manifest](../package.blood) points Blood at `src/`. The CLI and [v1 renderer](../src/v1/) share the `rugir` namespace. The [coupled model](../src/coupled/) uses `rugir.coupled` throughout its subfolders. Its top level contains configuration, command dispatch, preset selection and the real-time loop.

| Folder under `src/coupled/` | Responsibilities |
| --- | --- |
| [engine](../src/coupled/engine/) | Cylinder cycle, valves, combustion controls, crankshaft, thermal and mechanical models |
| [drivetrain](../src/coupled/drivetrain/) | Gears, automatic shifts, axle and vehicle dynamics |
| [intake](../src/coupled/intake/) | Airbox, throttle, plenum and intake sound |
| [exhaust](../src/coupled/exhaust/) | Primaries, collectors, duct modes, outlets and jets |
| [flow](../src/coupled/flow/) | Bulk gas flow, turbulence and wave transport |
| [audio](../src/coupled/audio/) | Source placement, propagation, flybys, cabin, mixer, band monitor and master output |
| [analysis](../src/coupled/analysis/) | Dynamometer, cycle statistics, spectra and source probes |
| [offline](../src/coupled/offline/) | Coupled file renderer, gas dynamics and isolated runner bench |
| [tests](../src/coupled/tests/) | Live system integration tests. Unit tests also live beside their implementations. |

## Build and run

- [native/](../native/) contains the Windows playback host, recording and telemetry bridge. [dashboard/src/](../dashboard/src/) contains the optional Blood UI and spectrogram.
- [scripts/build_dashboard.py](../scripts/build_dashboard.py) stages a temporary copy of the simulator, adds the spectrogram and substitutes the dashboard entry point. Edit the original source files.
- [examples/v2/](../examples/v2/) holds coupled configurations. [examples/live/](../examples/live/) holds controlled pass settings. The v1 fixtures remain in [engines](../examples/engines/) and [scenarios](../examples/scenarios/).
- [schemas/](../schemas/) contains JSON contracts. [scripts/](../scripts/) contains build and verification tools. The [research archive](research/README.md) records measurements and open questions.

Run [Make targets](../README.md#make-shortcuts) from the repository root. Executables stay there so their relative preset lookup continues to work. Generated audio and traces belong in ignored `results/` or outside the checkout.
