# Coupled baseline v2

The [coupled renderer](../src/coupled/offline/render.blood) runs inside the native Blood CLI. All examples use the same cylinder loop, one mixed intake volume and one collector per exhaust bank. Event phases, cylinder identifiers, bank membership, modal participation, geometry and operating controls come from JSON. There is no engine-name dispatch. Shared WAV writing and anti-alias decimation live in the [v1 renderer](../src/v1/render.blood).

## Compatibility and migration

Keep existing engine and scenario files paired at version 1 to reproduce the legacy path, including turbo, flame and WENO options. The root CLI recognizes the exact v1 engine keys. The alternative contract is independently strict, including nested keys, duplicate checks and both version numbers. Unknown engine shapes cannot select a permissive fallback. Runtime checks supplement JSON Schema with phase, bank, geometry, timeline and controller constraints. Invalid typed JSON can return 1, contract errors return 2, unstable runs return 3, PCM overload returns 4.

For migration start with a complete example in `examples/v2`. Merely incrementing the version is insufficient.

* Keep cylinder IDs unique. Specify firing TDC in 0–720 crank degrees and use zero-based bank indices. Each mode needs one weight per cylinder in array order. Set fuel trim to 1. This chemistry supports only the fixed rich endpoint below. Omit turbo and combustion efficiency. Use Wiebe combustion with the burn contained between intake closure and exhaust opening.
* Use RK2, physical walls, radiation termination, Strouhal jet and an empty resonators array. Remove v1 open_reflection, radiation_pressure_mix and radiation_source. Specify the distance to the chamber, its length and its inner diameter in metres. The outlet diameter equals the pipe diameter. Equal chamber and pipe IDs give a straight tail. Wider sections use a grid-rounded area step and require resolved segments. The four profiles use straight tails. Expansion sections have less validation than these profiles.
* Select modal mechanics with finite contact or the fractional instantaneous control. Restitution is fixed at 0.1 for these quadrature weights. The effective moving mass, lash, stiffness, modes and microphone distance remain explicit.
* Supply actuator, fuel-cut and road parameters in both prescribed and dynamic scenarios. Set overall_ratio to zero for a disconnected engine. A positive overall ratio includes the final drive and requires dynamic mode. Only the initial RPM matters in dynamic mode. A warm-up runs at that speed with initial controls and carries the gas and filter states forward. No warm-up samples enter the WAV.
* Use `render-f32` for comparisons. Fixed gain applies equally to all frames. The mono intake and mechanical stems add to both stereo exhaust channels. JSON reports cumulative injected mass and chemical heat during the output window. CSV samples pedal, actual plate, manifold pressure, shaft speed, fuel requests, vehicle speed and cumulative fuel and heat at approximately 100 Hz. Torque is interval work divided by interval crank radians. An event can occur between telemetry rows. The pipe diagnostics include warm-up and report local residuals, not a closed whole-vehicle energy proof.

## Physics and assumptions

**Cylinder and mixture.** A slider crank drives volume. Work is the energy drop of a reversible frozen-composition volume step. Heat, wall exchange and signed boundary enthalpy fluxes follow. Product mass and fresh air remain distinct through reversion. NASA7 air and product heat capacities are reduced from Cantera 3.2 GRI 3.0, integrated continuously at 1000 K and inverted with a bracketed Newton step. The inversion guard spans 100–4200 K. Coefficients at extremes are extrapolations. Reference tests cover 300–3500 K. Acoustic speed uses local frozen Cp/Cv. Valve discharge uses isentropic entropy and enthalpy differences, including a sonic throat. Exhaust face velocity is bracketed on the incoming characteristic with a 1e-6 kg/s rejection limit. Near-zero flows and highly nonuniform states remain sensitive.

At spark, only fresh charge is eligible. Each normalized Wiebe increment converts air mass dm and adds dm/13.4 of fuel. The seeded perturbation changes duration. For C8H18 with dry O2 + 3.76 N2, one mole of fuel consumes 11.146156 O2 and produces 5.292313 CO2, 2.707687 CO and 9 H2O with nitrogen carried through. At 300 K the retained CO accounts for 6.707843 MJ/kg of a nominal 44 MJ/kg liquid LHV. Heat release is 37.292157 MJ/kg. Both gas endpoints use u(300 K) = 246 kJ/kg. The reference correction per kg fuel is 246000 + 300(14.4 Rproducts − 13.4 Rair) = 373822.93 J/kg, separate from heat. No second formation heat or latent heat term. No injector inventory, dissociation, recombination, knock or two-zone model. Changing AFR requires a new balanced endpoint and coefficients. Run `python scripts/thermo_reference.py` with optional Cantera 3.2 to reproduce the independent constants.

**Controls and road.** The smoothstep pedal drives a slew-limited exponential plate. Effective throttle area uses 1 − cos(π plate/2), idle leakage, a small low-speed bypass and a 0.75 discharge factor. Compressible flow and plenum energy determine filling. Timeline load is an additional opposing shaft torque. Above the redline the limiter gates upcoming spark events until speed falls by the configured hysteresis. Overrun requires pedal below 1%, plate below 2.5%, speed above the entry threshold and a settling delay. Pedal at least 1.5% or speed below resume restores fuel. Existing burns finish. No audio gate.

Neutral integrates kinetic energy from indicated work minus friction and applied load. In gear the no-slip relation is v = ωr/G and reflected inertia is (mr² + Jwheels)/G². Half of wheel inertia travels with the undriven axle. Road force is mg Crr + 0.5 ρ CdA v² with ρ = 1.20 kg/m³ on level ground. Directional transmission efficiency applies to drive and coast. Rear grip bounds the impulse using static rear fraction and longitudinal weight transfer. Tire saturation can separate shaft and road speeds. No launch, clutch slip, shifts or reverse gear. Negative speed, nonpositive energy and inconsistent loss signs reject a run.

**Exhaust and mechanics.** Conservative variable-area HLLC ducts use MC slopes and two RK stages. Cylinder sources are held over both stages. Each bank feeds a finite collector. Signed flow also drives a small-signal segmented duct with nominal temperature and valve fluctuation proportional to Mach. Both paths use a causal two-pole unflanged mouth approximation with low-frequency end correction 0.6133 radius. Radiation and reflection use the same incident wave in each path. A complementary 800 Hz split can still cancel coherent content. The 0.65 CFL ceiling, state checks and gas energy and mass guards remain active. No absolute microphone calibration.

The descending sin² lift crosses the assumed lash with velocity v. Group impulse is valve count × moving mass × (1+e)v. For finite contact, normalized compression x follows x″ = −max(x,0) max(1+b x′,0) with initial speed 1 and b determined by log[(1+b)/(1−be)] = b(1+e). A 128-bin integral of force is applied at fractional event times to damped modal states. Duration is 5.0272 √(mass/stiffness), about 132 µs at 45 g and 65 MN/m. `python scripts/check_contact.py` independently integrates this case. This acoustic excitation adds no crank drag. Unknown seating ramps and modal coupling dominate uncertainty. The earlier 4550 Hz line at 6500 rpm shifted only +0.01 dB from tick to finite contact in the mix. **The 4.6 kHz structural tone remains unresolved.**

## Isolated intake transport

`./rugir intake-bench results/intake.csv` runs 40 straight-duct cases. Case 0/1 sends a 5 Pa Gaussian forward/backward, 2 checks rest, 3 a 10:1 shock and 4 an advected air/product contact. The 300 mm runner uses 6/12/24 cells at 96 kHz and repeats 24 cells at 192 kHz. The MUSCL-Hancock half-step predicts primitive variables using MC slopes and frozen sound speed. End cells stay first order. Both methods share one conservative HLLC flux per face. At 650 Hz positive loss fell from 7.23/3.70/1.58 dB to 3.36/0.81/0.15 dB. At 192 kHz the fine result was 0.184 dB. Residual columns sum density changes across cells minus boundary contributions, in kg/m³ and J/m³ per step. The mixed contact pressure excursion remained below 0.10 Pa.

**Deferred boundary.** Earlier tests returned only 0.053 of the incident 650 Hz wave from a sealed 1.5 L volume, against ideal unit magnitude. The matched duct test cannot validate that junction. TODO: demonstrate correct reactive reflection and conservation at the plenum before coupling any runners. No divided topology, tuning switch or geometry optimization is active.

## Reproduction and reference points

The V12 is inspired by the [Ferrari F50 specification](https://cdn.ferrari.com/cms/network/media/pdf/CS_Ferrari_F50_Legacy_Tour_end_2025_gbr.pdf) and [owner manual](https://www.iw1axr.eu/manuali_uso/1995%20FERRARI%20F50%203ed%20Uso%20Manutenzione%20pages%20181.pdf), sections 1.6 and 3.4. The 85 × 69 mm geometry yields 4698.49 cc, compression 11.3. Intake opens 18° before gas-exchange TDC and closes 54° after BDC. Exhaust opens 61° before BDC and closes 21° after gas-exchange TDC. Relative to firing TDC the two windows are 342–594° and 119–381°. The model alternates banks every 60° in order 1-12-5-8-3-10-6-7-2-11-4-9. Even phasing is an assumption. The 65° bank angle has no separate structural geometry here.

Illustrative choices include lift and flow, 22° advance, nominal 58° burn, 8500 rpm fuel gating with 200 rpm hysteresis, six primaries per bank feeding a common collector, 0.15 kg m² crank assembly, 1380 kg rolling mass, 0.321 m radius and 6.222 third-gear ratio. No switchable exhaust or tuned intake butterflies. A physics-only transfer test cannot establish OEM sound, throttle, torque or ECU calibration.

Run the README commands with Blood 0.0.23. Reproduce the short v1 comparison by copying the common fields of v2/6500.json into a v1 scenario and retaining version 1. Both use 120 ms settling and 240 ms measured at full pedal, 48 kHz × 2 with 50 mm nominal cells. Net indicated torque is total cylinder work divided by shaft radians. These are regression points with a short conditioning period.

| Engine profile | Events | Net indicated Nm | Peak K | Raw mix RMS |
|---|---:|---:|---:|---:|
| v1 inline-four-baseline | 52 | 105.580 | 2778 | 0.004065 |
| v2 i4 | 52 | 194.675 | 2689 | 0.001052 |
| v2 v6 | 78 | 284.487 | 2707 | 0.001304 |
| v1 v8-full | 104 | 255.031 | 2837 | 0.004729 |
| v2 v8 | 104 | 434.416 | 2532 | 0.001786 |
| v2 v12 | 156 | 481.428 | 2707 | 0.001731 |

These comparisons change the combustion, gas and sound paths together. They cannot attribute differences to an individual mechanism. For the V12 subtract the assumed 15 + 0.09ω Nm friction to obtain **405.17 Nm estimated brake** at 6500 rpm, below the published 471 Nm brake. No correction was fitted. The earlier shared-plenum calculation still overemphasizes lower speeds and falls short of rated high-speed power.

| V12 scenario | Frames | Peak rpm | Final rpm | Mean indicated Nm | Fuel g | Heat kJ |
|---|---:|---:|---:|---:|---:|---:|
| 6500 | 11520 | 6500 | 6500 | 481.428 | 4.6513 | 173.455 |
| neutral | 124800 | 8534.95 | 1441.33 | 60.182 | 5.8587 | 218.484 |
| third | 384000 | 8268.83 | 7820.01 | 365.361 | 107.7882 | 4019.653 |

Each dynamic file is one continuous simulation. Times below are seconds. Fuel request edges are from the original high-rate research traces. The CLI exports sampled controller states.

* **neutral.wav** starts at 2800 rpm. 0.000–0.150 hold 7.5%, 0.150–0.480 rise to 60%, 0.480–0.550 hold, 0.550–0.680 lift, 0.680–2.600 closed. Limiter requests at 0.545427–0.576375, 0.586948–0.612531 and 0.623552–0.650094. Overrun cut 0.769979–1.801802.
* **third.wav** starts at 3000 rpm. 0.000–0.300 hold 7.5%, 0.300–0.850 rise to 24%, 0.850–1.400 rise to full, 1.400–6.650 hold, 6.650–7.050 lift, 7.050–8.000 closed. Overrun cut 7.105021–8.000. No limiter.

On the original Linux release toolchain the unmodified float stereo mixes have these SHA-256 references. Use metric tolerances across toolchains. Mechanical output is now the actual mono stem in place of the research instrumentation stream.

```text
349d4fb333020bd4c3fbfd3d0f5b07da6aff6d4b1d096e69cebac3b4539d48fa  steady.wav
f66abee504df5eab854ff18ad4f544096805c96c601fec94f7c7093ddc777d88  neutral.wav
f28ecd722907382d100fe2cd7bda5da9150d11b25a329c67a50678c8bb8a1bc4  third.wav
```

Technical context includes [nonlinear valve seating](https://doi.org/10.4271/2014-01-2873), [pipe radiation impedance](https://arxiv.org/abs/0811.3625), [multicomponent reconstruction](https://doi.org/10.1016/j.jcp.2006.04.018) and [Cantera thermodynamic reference](https://cantera.org/stable/examples/python/thermo/sound_speed.html). None supplies the missing F50 modal measurements.

## Migration acceptance

Build the approved revision outside the working tree with the same Blood and Clang versions. The following check takes two fresh 5.2 s renders per engine plus two short coasts.

```sh
legacy=$(mktemp -d)
git archive be4e0652ee42776776275e06394e6c4cff894dca | tar -x -C "$legacy"
(cd "$legacy" && blood build --release --opt 3 -o rugir)
python scripts/verify_migration.py --legacy "$legacy/rugir"
```

The integration uses unchanged `inline-four-baseline.json` and `v8-full.json` with v1 `baseline-rev.json` for the compatibility check. The v2 I4 example derives instead from the 86 × 86 mm inline-four-full geometry. The legacy I4 is 87 × 84 mm. Keep cross-profile comparisons separate from the byte-for-byte check. The v1 schema now enforces the existing native rule of one weight per cylinder per mode. No v1 output columns or golden values change.

With the v2 V12 in neutral, start at 6000 rpm with a closed pedal and automatic overrun enabled. Only crank inertia differs. Across the same 0.099990–0.299990 s window, both runs remain unfueled above 1650 rpm with the limiter inactive.

| Inertia kg m² | Start rpm | End rpm | Deceleration rpm/s |
|---:|---:|---:|---:|
| 0.15 | 5372.43 | 4107.44 | 6324.98 |
| 0.19 | 5501.08 | 4476.08 | 5124.99 |

The 19% decrease is consistent with added inertia. The implied mean braking torques differ by about 2.6% as friction and gas exchange vary with speed.

Fresh Linux release builds of be4e065 and the integration reproduced all four v1 WAV files per engine byte for byte, 249600 frames each. All 520 × 12 CSV fields per engine matched, as did both JSON sidecars. No additive changes to legacy outputs. The mix SHA-256 values were `78d1d206c4649c4202002607d6c4a8b82842fea70f7f817679f0a1c36c1f8f34` (I4) and `a5cbe92bae3e44b5ea4cdaf469f9c7ff2a152e48539246b702a6a5fc736b13fd` (V8).

With the same 5.2 s command and fixed output gain, switching from legacy to the new profiles kept 418 I4 and 837 V8 combustion events. Raw RMS changed from 0.002481 to 0.000578 for the I4 and from 0.003048 to 0.001079 for the V8. Mean indicated torque changed from 61.16 to 115.33 Nm and from 149.65 to 269.89 Nm respectively. All four runs had zero limited steps and zero clipped samples. These are profile changes, not evidence of improved audio realism.
