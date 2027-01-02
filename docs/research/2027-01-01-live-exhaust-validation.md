# Live exhaust changes and validation

Tested 2027-01-01 against `1d092c6`. See [the sample-rate investigation](2027-01-01-rasp-and-rate.md), [F50 listening notes](2027-01-01-f50-reference.md) and [configuration](../live-audio.md#live-exhaust-layout). The solver uses native Blood. No recorded audio, response fitting, wind source or per-engine gain adjustment entered these tests.

## Model boundaries

1. Each [wave direction](../../src/coupled/flow/wave_transport.blood) now pipelines spatial increments inside its existing travel delay. The characteristic displacement is divided across the increments. Pressure deposited early, on time and late sums to the incoming pressure. The pipeline depth follows initial segment length and sample rate. The bound remains one sample per increment. Extreme waves can still hit it. This is a reduced simple-wave model.
2. The V12 starts with the straight-through option. The other presets retain their catalyst and silencer paths. All use the same routing code. The F50 comparison therefore includes both routing and solver changes.
3. Each merge carries reversible fluid momentum separately from its slower mixing resistance. A cylindrical opening correction based on equivalent incoming admittance approximates the unresolved contraction. A pulse test balances wave power against stored energy including reverse flow.
4. Fresh mass and retained gas set the amplitude and cycle memory of the existing stochastic combustion model. It retains a configurable variance. Fuel cut still prevents charge perturbations from creating fuel.
5. The chamber and tailpipe radiate through a one-way thin steel shell model. A compact axial momentum source supplements the jet. Shell pressure and jet radiation share the existing exhaust stem. Neither is an independently calibrated source. High-frequency directivity and radiation from mounts remain unresolved.

## Listening and deceleration

The same temporary driver used the real selector and live audio blocks at 48 kHz. All 12 engines ran stationary blips at 0.90–1.04 and 1.95–2.19 seconds. Each second-gear run started at 5,300 RPM with matched wheel speed. It accelerated for 450 ms, then lifted, with braking starting at 1.45 s. All entered fuel cut with negative transmitted torque before braking and passed through 5,000–3,000 RPM. The S54 met the combined cut, gear and torque condition for 89% of this band, the others for the full interval. All masters were finite with absolute peaks at or below 0.94. Dry float stems can exceed unity before the linked limiter. The highest measured exhaust stem peak in these braked runs was 2.92 on the S54.

In a separate test without brake input the F50, LFA, S54 and Gallardo held negative torque and fuel cut throughout the interval. Their sweep durations were 5.68, 5.51, 6.28 and 8.05 seconds. Listening to fixed-gain and RMS-matched copies revealed a sharper V12 bark, more pronounced S54 buzz and a smoother swell on the LFA than the old abrupt resistance artifact. The Gallardo changed less. A sustained pitched quality remains on long lifts. These observations do not establish agreement with the real cars.

## Rate sensitivity

Second gear, lift at 450 ms, brake at 850 ms. Each temporary build used 10 ms blocks at the specified rate. Values are peak 2.02–16.36 kHz dry exhaust band RMS in dBFS during 5,000–3,000 RPM, using the [previous measurement](2027-01-01-collector-residence.md) with FFT length and hop scaled by sample rate.

| Engine | 48 kHz | 96 kHz |
|---|---:|---:|
| I4 | −44.69 | −45.10 |
| V6 | −51.45 | −51.07 |
| V8 | −36.93 | −36.32 |
| LFA | −32.23 | −32.82 |
| F50 | −36.44 | −36.39 |
| S54 | −31.93 | −31.07 |
| M3 GTR | −23.64 | −22.29 |
| MT-10 | −69.15 | −68.25 |
| Gallardo | −50.01 | −49.48 |
| S 1000 R | −64.18 | −65.40 |
| S 1000 RR | −61.25 | −62.05 |
| Sport quattro S1 E2 | −58.44 | −58.12 |

The LFA peak at 192 kHz was −33.00 dBFS. Its three-rate spread decreased from 2.52 to 0.77 dB. The 400 Hz pre-shock analytical test converged below 0.2% relative RMS error at 192 kHz. Narrower bands still vary. The GTR's mean 8–16 kHz energy rose 5.6 dB from 48 to 96 kHz. Production remains at 48 kHz.

For a timing check, 4.4 seconds of live audio including process startup and file output took 3.57 s for the V12, 2.92 s for the LFA and 2.66 s for the GTR on this machine. This measures average throughput. Interactive device latency, engine-switch load and underruns require a hardware playback run.
