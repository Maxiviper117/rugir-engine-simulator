# Collector resistance during deceleration

Investigated 2027-01-01. This updates the [initial resonance hypothesis](2027-01-01-coast-rasp.md) and the instantaneous resistance model in the [earlier merge report](2027-01-01-merge-results.md).

## What caused the buzz?

Pipe travel time selects where the LFA swells. The artificial edge depended strongly on how the model changed acoustic resistance at the merge.

1. After revising the walls and silencer, the second-gear LFA peak fell only 0.6 dB. Extending the collector pipe delay by 5% in isolation moved the neutral peak from 3,715 to 3,584 RPM. The corresponding primary, chamber and tailpipe trials gave 3,740, 3,689 and 3,637 RPM.
2. In a temporary build, sample-by-sample pressure traces weighted by the square root of local admittance reproduced the uninstrumented master exactly. Around 3,700 ±150 RPM, the high-band forward power at one collector pipe exit reached 5.75 W versus 0.12 W around 4,200. At the corresponding chamber and tailpipe exits it was 4.14 and 2.82 W. The burst was present upstream of the silencer. These plane-wave estimates omit mean convection. A frequency band alone cannot establish a total energy balance.
3. Suppressing the resistance while retaining the source drive in a diagnostic build moved the LFA second-gear peak from −19.5 to −37.8 dBFS. This control breaks the source's normal load relation and was discarded. The earlier additive source test left the changing resistance active.
4. The revised model keeps a dissipative load between pulses. In fixed-gain listening the abrupt metallic buzz receded on the LFA and S54. A smooth swell remained on the LFA during slow engine braking. The Gallardo changed least during the braked sweep.

## Shared live model

- [Wall transport](../../src/coupled/flow/wave_transport.blood) uses the existing [wide-tube attenuation](https://ntrs.nasa.gov/api/citations/19900012284/downloads/19900012284.pdf#page=96) with eight positive relaxation terms approximating the square-root diffusion operator. The implicit update includes both dispersion and attenuation.
- [Silencer steps](../../src/coupled/flow/area_step.blood) use the [Jaouen and Chevillotte length correction](https://matelys.com/apmr/BasicsAcoustics/LengthCorrections/index.html) for a coaxial area discontinuity. The series mass is density times effective length divided by the smaller area. A linearised Borda–Carnot term dissipates energy in the expansion direction. This is a low-frequency plane-wave approximation. Existing transverse modes and outlet controls remain.
- [Collector resistance](../../src/coupled/exhaust/merge.blood) previously took the steady differential value 2Δp/Q at every sample, reverting to zero without mixing. A passive load that changes abruptly can redistribute a strong low-frequency pulse into higher frequencies. Let P be the instantaneous mixing power, Q the incoming volume flow and Δp = P/Q for positive flow. A well-mixed control volume V replaces a fraction of its gas at rate Q/V. The new closure integrates V dR/dt = 2Δp − QR − VλR by backward Euler, with λ = 32ν/D² from round-pipe viscous drag. The drive is bounded by 2√(RP) so drive times acoustic flow minus resistive dissipation cannot exceed P. With no mixing power, the drive stops and the load can only absorb. Turbine loading stays separate.
- The effective mixing length of one outlet diameter and the approximate gas temperature inferred with γ = 4/3 are modelling assumptions. No engine-specific correction, recorded source, wind, RPM gate or master EQ was added. The offline JSON baseline is unchanged.

## Results

Strongest exhaust window in 5,000–3,000 RPM, dBFS. Stereo powers averaged at fixed gain, 1,024-point Hann, 120-sample hop, bins 43–349 at 48 kHz, one-sided window-energy correction. This measures 2.02–16.36 kHz including natural harmonics. A lower value alone does not prove fidelity.

| Engine | Neutral before → after | Second with braking before → after | Second without braking, final |
| --- | ---: | ---: | ---: |
| Lexus LFA | −19.8 → −41.0 | −18.9 → −37.9 | −36.5 |
| Gallardo | −43.0 → −57.5 | −50.0 → −51.2 | −48.6 |
| BMW S54 | −28.2 → −52.1 | −26.0 → −50.2 | −50.2 |
| Ferrari F50 | −33.1 → −46.6 | −31.7 → −42.4 | −42.6 |

Mean power at 94–938 Hz changed by at most 0.6 dB across the paired runs. Repeated the neutral pedal sequence from the earlier study. For second gear, initialise wheel speed at 5,300 crank RPM, accelerate for 450 ms, lift, then brake from 850 ms or coast for the full 12 seconds. All four unbraked sweeps stayed in fuel cut with negative transmitted torque throughout the band. A separate all-12 check delayed braking to 1.45 s. Every engine entered back-drive and traversed the band with finite PCM and a master peak at or below 0.94. The S54 met the combined second-gear, cut and negative-torque condition for about 90% of its braked band. The other eleven met it throughout.

As a control, compare the acceleration interval from sample 130,000 through 153,599 in the neutral sequence. Mean high-band power changed by −0.39 dB on the LFA, −0.71 on the S54, −0.73 on the Gallardo and +0.16 on the F50. The large reductions on lift did not recur under full throttle in that interval.

## Numerical checks and limits

The isolated chamber test checks convergence against continuous complex impedance at 6 kHz. Wall tests check the loss law at 500 Hz, 2 kHz and 8 kHz across 48, 96 and 192 kHz. Tests also cover impulse energy, steady resistance, stalled flow, source work and turbine load isolation.

For a separate LFA second-gear sensitivity check, temporary native builds changed live rate and frames per block together, retaining 10 ms controls. The high-band peak was −37.9, −39.7 and −40.4 dBFS respectively. The former dominant 3,700 RPM burst no longer led at any rate. The strongest window was near 4,930 RPM. Remaining differences include per-sample control coefficients elsewhere in the simulator. This does not establish full-engine convergence. Production stays at 48 kHz.

Verified the flyby reports for the LFA (46 tubes) and grouped I4 (21 tubes), each with 264,000 samples per directional power probe. See [live measurement instructions](../live-audio.md). All temporary builds, traces and listening clips stayed outside the repository. No real recordings were used to fit or validate these runs.
