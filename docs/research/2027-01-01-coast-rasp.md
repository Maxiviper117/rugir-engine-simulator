# Exhaust rasp on falling revs

Investigated 2027-01-01 in the local live build with the collector changes. See also [neutral rev airflow](2027-01-01-neutral-revs.md).

## What repeats

The Lexus LFA has a bright, short buzz within a falling note. The exhaust stem alone reproduces it. I heard a quieter broken flutter on the Gallardo, a longer coarse buzz on the S54 and a smoother fade on the F50. A listener could describe all four as rasp. The measurements show different envelopes.

| Engine | Seconds after start, 5k to 3k | Strongest window, RPM | Peak above median, dB | Peak RPM with +5% / −5% travel time |
| --- | --- | ---: | ---: | ---: |
| Lexus LFA | 5.09–5.83 | 3663 | 15.1 | 3585 / 3872 |
| Gallardo V10 | 4.82–5.54 | 4328 | 15.6 | 3635 / 4242 |
| BMW S54 | 4.78–5.46 | 4903 | 8.0 | 4903 / 4008 |
| Ferrari F50 | 4.52–4.94 | 4802 | 10.9 | 4595 / 4855 |

These are maxima inside a bounded sweep. The S54 and F50 peaks sit near the upper edge. On the Gallardo several narrow peaks compete, and its strongest window was 23 dB below the LFA's at fixed gain. Only the LFA shows a pronounced interior swell with a clear inverse shift in both tests. Several ridges near 3,750 RPM line up with crank orders 55, 60 and 65 (about 3.44, 3.75 and 4.06 kHz). This is consistent with repeated pulses reinforcing in the pipes. The specific resonating section remains unknown.

## Controls

- In temporary native builds, scale each tube's integer-plus-fractional delay once at throttle release. Subsequent thermal retiming continues. This tests timing sensitivity without redesigning the pipe geometry. A separate attempt that compounded the scaling every block failed and was discarded.
- Holding the LFA [outlet bypass](../../src/coupled/exhaust/live_exhaust.blood) open changed the peak by less than 0.1 dB. Holding it closed reduced the peak by 9.9 dB. It was already fully open at the peak. Normal-mode closure only begins below 3,150 RPM. The bypass exposes the burst.
- Removing the afterfire term yielded sample-identical masters for all four runs. Suppressing primary stress, flare, merge drives, expansion, transverse, edge, entropy and free jet additions together changed the peak by +0.1 dB on the LFA, +3.2 on the Gallardo and −0.1 on each remaining car. This test retains mean flow and the coupled valve solution.
- Setting the [wave steepening](../../src/coupled/flow/wave_transport.blood) coefficient to zero before propagation left the peak intact on all four (+0.2 to +2.9 dB). Increasing port root iterations from 9 to 19 moved peak level by at most 0.3 dB.
- Reducing each tube's gain by 5% at lift dropped the LFA peak by 9.4 dB but also reduced its average 94–938 Hz power by 8.7 dB. The other engines also lost substantial bass. This is a poor basis for a global damping change.

## Physical interpretation and next experiment

[Experimental work on exhaust rasp](https://www.sciencedirect.com/science/article/pii/S0022460X0093459X) located high-frequency generation downstream of the manifold and proposed resonance coupling. [SAE 871924](https://saemobilus.sae.org/papers/study-generation-mechanism-abnormal-exhaust-noise-871924) found reflected pulses reinforcing later waves and steepening into shocks. Both mechanisms motivate testing. These runs support timing sensitivity in the LFA but do not establish shocks or realistic amplitudes.

Next, capture incident and reflected acoustic power at primary, collector, chamber and mouth together. Repeat with one segment's delay perturbed at a time, a slower sweep and a higher solver rate. Check whether the peaks follow physical travel time and converge with resolution before revising junction losses or silencer impedance. Repeat under in-gear back-drive separately.

## Method

Live selected-block driver, neutral, exterior road, stationary, wind off, 48 kHz stereo. Light throttle 0.90–1.70 s, full 2.55–3.90 s, then release through 6.50 s. Each baseline master matched the earlier fixed-gain render sample for sample. Raw peaks checked before listening. No recordings used. Temporary builds, WAVs and traces stayed outside the project.

Use first block ends below each RPM threshold after release. Sum exhaust FFT power in bins 43–349 (2.02–16.36 kHz), averaging channel powers with a 1,024-sample Hann window and 120-sample hop. Report the engine speed of the block containing the window centre. RPM labels have 10 ms granularity. This band includes harmonics and noise and serves as a brightness measure. It cannot independently identify perceived rasp.
