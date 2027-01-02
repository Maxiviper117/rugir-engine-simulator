# What made lift-off dull, and why does sample rate matter?

Investigated 2027-01-01 on `1d092c6`. Follow-up to [collector residence](2027-01-01-collector-residence.md). These are diagnostic experiments. The shipped simulator still runs at 48 kHz. No recording, wind, gain matching or per-engine tuning was used.

## The old rasp contained a repeatable engine note

I listened to fixed-gain master pairs. At 3,750 RPM the former LFA fuel-cut tone had a strong electrical buzz. The revised one was smoother and much less bright. The same difference was audible on the S54. Under full load the pairs sounded very similar.

Temporary native builds compared the current merge to the former instantaneous resistance and its drive bound, keeping the new wall and chamber models in both. The second-gear exhaust stems reproduced the corresponding earlier renders sample for sample. For a separate prescribed bench, hold 3,750 RPM, second gear, wheel speed matched, with either closed throttle and negative torque or full throttle and positive torque. Use the first 40 complete cycles starting after two seconds. Resample the left dry exhaust to 1,024 points per 720° using measured crank angle. Compare power of the phase average with mean cycle power in cycle harmonics 64–255 (2–8 kHz). The residual includes phase variation and noise. These are short, deterministic simulator runs.

| Engine and state | Total band dBFS, old → current | Phase-locked dBFS, old → current | Old locked share |
|---|---:|---:|---:|
| LFA fuel cut | −21.6 → −42.1 | −21.9 → −42.5 | 94% |
| S54 fuel cut | −35.9 → −59.6 | −35.9 → −61.8 | 99% |
| LFA full load | −32.4 → −32.5 | −45.8 → −47.1 | 4.5% |
| S54 full load | −34.8 → −34.7 | −47.2 → −47.2 | 5.6% |

A numerical artifact triggered by valve timing can repeat every cycle. In a separate 5,000–3,000 RPM braked sweep, the old LFA bank-zero resistance reached 2.13 billion Pa·s/m³ and changed by essentially that entire amount within one sample. Peak absolute merge pressure jump was 24.8 kPa versus 27 Pa today. The previous small-flow division was ill-conditioned. The current one-diameter, well-mixed closure could also understate fast pulse interactions. Real amplitude is unknown.

## Rate sensitivity

I repeated the [second-gear sweep](2027-01-01-collector-residence.md) at 48, 96 and 192 kHz with the same 10 ms controls. The instrumented masters matched the earlier rate runs sample for sample. Correcting selected per-sample time constants in temporary builds (plate, brake estimate, load, manifold, intake opening, fuel film, deposits, oxygen, torque mean and bypass) brought the first sampled back-drive/cut flag from 0.50 s at 192 kHz back to the 48 kHz value of 0.59 s. The 192 kHz high-band peak changed by only 0.04 dB. These controls explain timing better than the spectral difference.

The [transport routine](../../src/coupled/flow/wave_transport.blood) applies one [split flux update](../../src/coupled/flow/acoustics.blood) per segment. Its flux derivative saturates at one sample of advance or retard. Count where the central pressure excursion times beta, delay in samples and convective scale exceeds unity. Bank-zero collector, both directions pooled, same sweep window.

| Rate | Samples above threshold | Maximum pre-limit shift, samples | Tailpipe incident peak, 2–16.4 kHz relative to 48 kHz | Same comparison without steepening |
|---|---:|---:|---:|---:|
| 48 kHz | 80.8% | 9.58 | 0 dB | 0 dB |
| 96 kHz | 91.5% | 19.22 | −1.4 dB | +0.1 dB |
| 192 kHz | 95.8% | 38.41 | −1.4 dB | +0.7 dB |

Disabling steepening is a diagnostic. It also lowers the 48 kHz incident peak by about 11 dB. The 8–16 kHz mean still varies with rate even in the linearised run. Investigate delay interpolation, radiation, outlet filtering, stochastic forcing and stereo summation separately. A full engine rate change alters several processes together.

### Independent numerical control

Evaluate the existing split flux formula on one periodic 400 Hz sinusoid of unit amplitude with 150 µs peak nonlinear time shift. With phase distortion 2π × 400 × 0.00015 ≈ 0.377 below shock onset, solve the continuous characteristic relation y = sin(2π × 400 × (t + 0.00015 y)) by fixed-point iteration. Use periodic neighbours, no interpolation, attenuation, reflection or noise. Compare one update with N equal propagation increments, N = ceil(rate × 0.00015). These are spatial increments in the retarded-time equation. The reference experiment used an external numerical calculation, separate from native renders.

| Rate | One update, relative RMS error | Fraction of exact second harmonic | N | Subdivided error |
|---|---:|---:|---:|---:|
| 48 kHz | 14.58% | 24.4% | 8 | 0.53% |
| 96 kHz | 16.64% | 12.3% | 15 | 0.28% |
| 192 kHz | 17.70% | 6.2% | 29 | 0.15% |

The capped update loses harmonic generation as time resolution increases for this wave. This establishes a numerical defect in isolation. It does not quantify how bright a real car should sound or prove that all missing overrun harmonics originate here.

## Physical interpretation and next tests

- [Characterization of rasping noise in automotive engine exhaust ducts](https://www.sciencedirect.com/science/article/pii/S0022460X0093459X) located abrupt high-frequency generation downstream during acceleration and proposed coupling of resonant modes. [SAE 880082](https://saemobilus.sae.org/papers/shock-wave-development-propagation-automobile-exhaust-systems-880082) measured compression waves steepening at high speed. Neither establishes a target for fuel-cut overrun.
- [SAE 2015-24-2399](https://saemobilus.sae.org/papers/study-pressure-losses-unsteady-compressible-flows-three-way-junctions-2015-24-2399) examines pulse-dependent junction losses. [Karlsson and Åbom](https://www.sciencedirect.com/science/article/pii/S0022460X09009523) separate scattering and source terms in a duct junction. This motivates resolving the fast pressure response separately from slower turbulent mixing. Their geometries differ from Rugir's headers.
- First reproduce the controlled wave test in Blood. Develop a conservative, causal propagation reference with sufficient spatial resolution, account for the required future samples in the delay budget and check post-shock dissipation. Benchmark against real-time limits before adopting it. Avoid simply raising the stability cap.
- Then test a junction model with branch momentum and finite acoustic storage, explicit flow reversal and bounded mixing work. Hold the same trajectories across rates. Compare loaded pulls, closed-throttle coast and fuel cut separately using order power, broadband residual, pressure slopes and net wave power. Independent measurements can validate where real rasp occurs. Reintroducing the singular resistance or globally boosting highs would mask these distinctions.
