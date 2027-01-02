# Second-order live exhaust waves

2027-01-01. Baseline `b0b14bd`. Follow-up to the [GTR investigation](2027-01-01-gtr-rate.md). No wind, recordings, added noise or treble boost. The live dashboard, CLI and controlled flyby use the same exhaust solver. Offline gas dynamics and v1 fixtures are unchanged.

## Transport and outlet

In [wave_transport.blood](../../src/coupled/flow/wave_transport.blood), retarded time increases toward later arrivals. For excess pressure p about a frozen mean, the flux per increment is −k p²/2. The positive displacement scale k contains travel time, mean-flow correction and the local gas nonlinearity divided by stage count. The characteristic speed is −k p. A linear extension beyond |k p| = 1 bounds this speed. Strong fronts beyond that bound remain an approximation.

The new method reconstructs left and right pressure from a monotonized central slope. A Hancock half-step predicts both face states. For left state L and right state R, evaluate the magnitude of the integrated flux at max(0, −L, R). A fan crossing zero therefore passes zero flux. A compressive front uses the larger incoming magnitude. Each face contributes with opposite signs to its two neighbours. This conserves the pressure sum for a complete pulse at fixed conditions and allows dissipation at a shock. It does not solve the full shock thermodynamics.

Each stage buffers two samples, debited from the travel delay. One stage per five initial whole delay samples leaves room for convection and fractional interpolation. Stages are allocated at setup. A line shorter than five initial samples has no nonlinear stage. The stencil becomes first order at limited extrema. Travel and gas properties can change after configuration, so the remaining delay has a causal one-sample floor.

The [outlet](../../src/coupled/exhaust/live_exhaust.blood) previously filtered the configured silencer a second time at up to 1.6 kHz. Even the open valve used the muffled pressure. The closed path now takes the configured filter once and the bypass takes the radiated pressure directly. Both still share a chamber, so this is an outlet approximation. The straight-through V12 already used direct pressure.

## Analytical checks

- A 400 Hz pre-shock sine with 150 µs peak advance runs at 48, 96 and 192 kHz with 16, 32 and 64 stages. Require relative waveform error to drop by more than 60% per doubling. Check the third harmonic against implicit characteristics and the pressure sum over a period.
- A 100 Pa, 8.5 kHz ripple on a frozen 10 kPa plateau traverses a lossless 130 mm primary at 580 m/s. Relative waveform errors from a separate evaluation of the discrete update are 11.7%, 3.62% and 1.10%. The Blood test requires successive ratios below 0.35, including phase error. This isolates the nonlinear update from wall loss, interpolation and reflections.
- A bipolar rectangular pulse checks expansion through zero, stationary shock position, bounds, integrated pressure and a decrease in squared pressure. The port test now primes the entire return path before checking signed valve flow.

## Live measurements

Temporary native builds outside the checkout exercised the selector in exterior Road view at fixed gain. Two neutral blips ran from 0.90–1.04 and 1.95–2.19 s. Second gear started at 5,300 RPM with matched road speed, full throttle until 0.45 s and braking from 1.45 s. All 12 masters stayed finite within the 0.94 limiter ceiling. Floating-point dry stems can exceed unity before mixing. Listening copies only attenuated the louder member of each pair to equal RMS.

The table gives **changes in mean dry exhaust power** over the 5,000–3,000 RPM descent at 48 kHz. Hann windows contain 1,024 samples every 240 samples, averaging left and right powers. The last column is a different experiment, the new 96 kHz minus new 48 kHz level with braking from 0.85 s, 10 ms controls and the same physical window duration. The upper band spans 8.016–16.36 kHz.

| Engine | 2–8 kHz change dB | Upper band change dB | Upper band rate gap dB |
|---|---:|---:|---:|
| I4 | +5.6 | +1.8 | +1.82 |
| V8 | +6.7 | +18.9 | +2.10 |
| V6 | +6.6 | +0.9 | +2.05 |
| GTR | +5.7 | +16.4 | +2.52 |
| MT-10 | +6.7 | +8.2 | +3.22 |
| S 1000 R | +6.9 | +13.4 | +2.41 |
| S 1000 RR | +6.6 | +7.1 | +2.15 |
| S1 E2 | +8.1 | +21.7 | +4.91 |
| LFA | +1.4 | +4.5 | +2.82 |
| S54 | +6.5 | +16.2 | +3.40 |
| Gallardo | +7.9 | +12.8 | +4.55 |
| F50 | +0.6 | −7.7 | +4.28 |

These differences are relative to each engine's own signal. Some large increases start from very low levels. The S1 E2 still measured −82.08 dBFS in the 48 kHz early-brake upper band. On separate unbraked runs the LFA, S54, Gallardo, F50 and GTR all crossed 5,000–3,000 RPM in second with negative transmitted torque and fuel cut throughout that interval.

### Isolating the change

Mean upper-band dry exhaust levels in dBFS for the early-brake run.

| Engine and configuration | 48 kHz | 96 kHz | 192 kHz |
|---|---:|---:|---:|
| GTR baseline | −60.64 | −55.03 | −51.16 |
| GTR solver only | −49.51 | −47.46 | −47.01 |
| GTR final | −44.24 | −41.72 | −41.16 |
| F50 final | −71.15 | −66.87 | −65.88 |
| LFA final | −64.48 | −61.66 | −60.08 |

The GTR gap shrank from 5.61 to 2.52 dB, then to 0.56 dB on the next doubling. The F50 and LFA 48–96 kHz gaps grew from −2.29 and +0.63 dB respectively to +4.28 and +2.82 dB. The V12 result is identical with and without the outlet change. The isolated test shows convergence, but the full network still changes with rate. The next useful test is to drive each successive section with the same prescribed pressure history and track losses and front arrival before the microphone.

In matched stereo comparisons monitored in mono, the GTR and S54 had a clearer edge on lift. The F50 still sounded rounded on deceleration, even though its full-throttle dry upper band rose 6.5 dB. A brighter sound alone cannot validate the physics.

## Rendering cost

After the other renders finished, a temporary release build printed one RPM line after each 480-frame selector block. The host timed 439 consecutive intervals per engine during the 4.4 s second-gear run. This includes capture, pipe and scheduling overhead. It excludes startup and does not measure WASAPI underruns. The dashboard remained open.

| Engine | Mean ms | 95th percentile ms | Intervals above 10 ms |
|---|---:|---:|---:|
| I4 | 3.12 | 3.60 | 0 |
| V8 | 6.70 | 7.80 | 3 |
| V6 | 4.32 | 4.78 | 0 |
| GTR | 6.58 | 7.19 | 0 |
| MT-10 | 3.03 | 3.54 | 0 |
| S 1000 R | 3.07 | 3.91 | 0 |
| S 1000 RR | 2.93 | 3.51 | 0 |
| S1 E2 | 3.72 | 4.37 | 0 |
| LFA | 7.32 | 8.47 | 4 |
| S54 | 5.44 | 6.97 | 1 |
| Gallardo | 7.28 | 8.46 | 4 |
| F50 | 8.72 | 10.01 | 23 |

The F50 peaked at 14.99 ms. Accumulating excess over 10 ms and allowing faster blocks to catch up gave a maximum deficit of 12.44 ms. An earlier run under competing render load had 89 slow intervals. Short benchmarks cannot guarantee glitch-free playback.
