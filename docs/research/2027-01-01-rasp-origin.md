# F50 overrun rasp and downstream wave reconstruction

Investigated 2027-01-01 on `cfcc274`. Follow-up to [overrun sensitivity](2027-01-01-overrun-rate.md). Temporary native Blood builds outside the checkout used the current outlet routing. The old update came from the two flow files at `b0b14bd`. No microphone recording, noise generator, EQ or vehicle-specific correction was used.

**The old 48 kHz burst had a large numerical component. The present update also loses some genuine steepening.** This conclusion applies to the simulated wave equation. It cannot establish the spectrum of an actual F50 on lift. [Exhaust pressure measurements](https://saemobilus.sae.org/papers/shock-wave-development-propagation-automobile-exhaust-systems-880082) demonstrate shock formation in a running engine under different conditions.

## Full second-gear descent

Same 5,300 RPM start, lift at 450 ms, brake from 850 ms and 5,000–3,000 RPM analysis as the previous study. Dry exhaust power at fixed gain, in dBFS. Whole sweep uses 21.33 ms Hann windows and 8.016–16.36 kHz. The first quarter by time and peak locations use 25 ms windows and 8 to below 16.4 kHz. Both use a 2.5 ms hop.

| Rate | Old whole | Current whole | Old first quarter | Current first quarter | Old peak RPM | Current peak RPM |
|---|---:|---:|---:|---:|---:|---:|
| 48 kHz | −63.26 | −71.15 | −59.1 | −70.0 | 4539 | 4217 |
| 96 kHz | −65.55 | −66.87 | −61.5 | −66.7 | 4538 | 4215 |
| 192 kHz | −68.77 | −65.88 | −65.5 | −65.3 | 4330 | 4215 |
| 384 kHz | −68.89 | −65.59 | −67.7 | −65.0 | 4100 | 4123 |

The old early burst falls 8.6 dB with refinement. The current one rises 5 dB. Despite its small whole-sweep change between the two highest rates, the old method still redistributes energy across RPM. Neither 384 kHz simulation is ground truth. These are separate coupled drives with changing valve pressure, reflections, wall losses and microphone interpolation.

## Identical incident pressure, independent reference

Take the first bank's forward pressure from the current 192 kHz run at 1.28–1.38 s. Subtract its mean, use a Tukey taper (0.4), retain Fourier bins through 16 kHz and resample this one periodic input at each test rate. Propagate it in Blood through three 0.35 m sections using only the nonlinear update. Remove the known stage latency. Freeze the pressure mean at zero. Exclude reflections, convection, wall loss, fractional delay and outlet radiation. Use the production stage allocations at 820 K. For both updates prescribe the same nonlinear coefficient K = 0.875 L / (580 × 101325) seconds per pascal.

Before characteristics intersect, each incident point (τ, p) reaches retarded time t = τ − Kp with unchanged pressure. The largest K dp/dτ was 0.435, below the crossing threshold of one. Inverting this monotone map on a 3.072 MHz grid provides an independent reference. It predicts 8 to below 16 kHz RMS pressures of 1.189, 1.297 and 1.516 Pa at the three exits. This particular pulse steepens without developing a shock in the isolated model.

| Rate | Old exit level error dB | Current exit level error dB | Old waveform error Pa RMS | Current waveform error Pa RMS |
|---|---:|---:|---:|---:|
| 48 kHz | +11.28 | −2.30 | 30.601 | 1.137 |
| 96 kHz | +6.88 | −0.70 | 16.140 | 0.345 |
| 192 kHz | +2.29 | −0.12 | 8.306 | 0.081 |
| 384 kHz | −0.34 | −0.02 | 4.211 | 0.019 |
| 768 kHz | −0.80 | approximately 0 | 2.126 | 0.005 |

Waveform error covers the full signal. In the upper band alone the current relative waveform error falls from 55.5% to 14.8% to 2.4% over the first three rates. Matching band power can hide large phase errors.

## Why a smooth wave can sound rough

Send a 400 Hz, 8 kPa sine through the same line. Repeat with a +9 kPa offset while holding the reference mean fixed. Constant bias translates the exact solution in retarded time without changing its harmonic magnitudes. Compare eight complete settled cycles per case. At normalized distance σ = 0.3143, the [Bessel–Fubini solution](https://doc.comsol.com/6.3/doc/com.comsol.help.models.aco.nonlinear_acoustics_westervelt_1d/nonlinear_acoustics_westervelt_1d.html) gives harmonic amplitude 2A Jₙ(nσ)/(nσ). Harmonics 20–39 together should contain about 0.0000044 Pa RMS, below the precision of these float captures.

| Update at 48 kHz | Crosses zero, Pa RMS | Always positive, Pa RMS |
|---|---:|---:|
| Old split update | 7.090 | 0.00038 |
| Current limited linear | 1.251 | 0.607 |
| Experimental parabolic | 0.00595 | 0.00041 |
| Parabolic with simple slope guard | 1.250 | 0.588 |

The old method sends positive and negative pressure contributions to opposite neighbours. Its separate flux components have a curvature discontinuity at zero. The near disappearance of high harmonics when shifting the wave away from zero implicates that switch. At 384 kHz the old crossing case still emits 1.113 Pa and the current one 0.00325 Pa. The current limiter also switches off the slope at extrema. The bias test alone cannot assign all remaining error to one mechanism.

## Candidate tested and rejected

A temporary solver fits a quadratic preserving each cell average. It integrates pressure swept to the face along a characteristic and subtracts the quadratic displacement cost. It selects the larger incoming contribution and falls back to the current method near the displacement cap. This reduces pulse waveform error to 0.851 Pa at 48 kHz, yet loses 3.09 dB in the upper band and fails the impulse and shock checks. A guard requiring same-sign differences within a factor of two and the displacement bound passes all five targeted tests but recovers little useful accuracy (−2.16 dB on the pulse). Neither version is suitable for deployment.

Signed 96 minus 48 kHz dry exhaust differences in the earlier braking sweep, in dB. These are sensitivity measurements. The unguarded experiment is included to show why a better sine result is insufficient.

| Engine | Current | Parabolic |
|---|---:|---:|
| F50 | 4.28 | 5.22 |
| LFA | 2.82 | 2.76 |
| E46 M3 | 3.40 | 3.21 |
| Gallardo | 4.55 | 4.31 |
| I4 | 1.82 | 2.86 |
| V6 | 2.05 | 2.26 |
| V8 | 2.10 | 2.03 |
| S1 E2 | 4.91 | 4.63 |
| S 1000 R | 2.41 | 2.15 |
| S 1000 RR | 2.15 | 1.99 |
| MT-10 | 3.22 | 3.06 |

## Recommended order of work

1. Make the bias invariance, characteristic pulse, integral, stationary shock, expansion and energy tests permanent with generated analytic inputs. Check complex harmonic errors and timing as well as power.
2. Test [curvature consistency across neighbouring cells](https://www.sciencedirect.com/science/article/abs/pii/S0021999108001435) to distinguish smooth extrema from discontinuities. Retain one conservative face flux and a bounded entropy solution near unresolved fronts. Include the extra stencil latency in the acoustic travel budget.
3. Test 2× and 4× internal rates around the downstream network with matched band-limited input and output. Keep both wave directions and junction pressure coupled on the same clock. Account for filter delay inside the travel budget. Compare against 192 and 384 kHz references before committing to a real-time design. The isolated rate tests do not prove a multirate implementation.
4. Repeat with wall loss, moving gas, reflections, microphone delay and finally live valves, adding one interaction at a time. Run every preset under load and on lift, including unbraked deceleration. Require bounded pulses, stable energy, converging front arrival, and measured audio queue headroom. Preserve physical geometry and wind-off behaviour throughout.
