# Rugir research archive

Dates use the development machine's local calendar (UTC+02:00 for the January session). The January dates come from the analysis files and research session. Paper publication years appear separately in the reports.

| Date | Report | Main finding |
| --- | --- | --- |
| 2026-12-26 and 2026-12-31 | [Numerical baselines](2026-12-baselines.md) | Historical documentation dates. The sealed runner boundary remains unresolved. |
| 2027-01-01 | [Periodic sound and harmonic balance](2027-01-01-harmonics.md) | Less periodic treble can coincide with weaker firing modulation. |
| 2027-01-01 | [S 1000 RR trackside validation](2027-01-01-trackside.md) | Approach and departure respond differently to changes in radiation. |
| 2027-01-01 | [Intake hiss across 11 engines](2027-01-01-intake.md) | The selected band fell much more at idle than under load. |
| 2027-01-01 | [V12 flyby isolation](2027-01-01-v12-flyby.md) | Removing one collector pressure term substantially reduced the whoosh. |
| 2027-01-01 | [Collector aeroacoustics literature review](2027-01-01-collector.md) | The missing step is estimating how fluctuating forces excite duct waves. |
| 2027-01-01 | [Proposed experiments](2027-01-01-experiments.md) | Test each mechanism separately before comparing engines. |
| 2027-01-01 | [Collector implementation and validation](2027-01-01-merge-results.md) | The new junction reduced V12 broadband noise. S 1000 RR harmonic and modulation errors remain. |
| 2027-01-01 | [Airy noise during neutral revs](2027-01-01-neutral-revs.md) | Valve shear dominates the light-throttle rush. Lift-off has different contributors. |
| 2027-01-01 | [Exhaust rasp on falling revs](2027-01-01-coast-rasp.md) | The LFA burst moves with pipe travel time. Three other engines show different patterns. |
| 2027-01-01 | [Collector resistance during deceleration](2027-01-01-collector-residence.md) | Finite gas residence reduces the abrupt buzz. Includes neutral, back-drive and sample-rate checks. |
| 2027-01-01 | [Rasp and sample-rate sensitivity](2027-01-01-rasp-and-rate.md) | Cycle averaging shows which harmonics disappeared. A controlled wave exposes a propagation error. |
| 2027-01-01 | [F50 reference and short revs](2027-01-01-f50-reference.md) | Direct outlet pressure sharpens the attacks but leaves idle and decay comparatively smooth. |
| 2027-01-01 | [Live exhaust changes and validation](2027-01-01-live-exhaust-validation.md) | All 12 engines completed neutral and second-gear runs at 48 kHz. Includes rate comparisons. |
| 2027-01-01 | [M3 GTR high-frequency sensitivity](2027-01-01-gtr-rate.md) | The dry exhaust changes most near 4,600 RPM. Tests implicate bidirectional nonlinear transport and numerical diffusion. |
| 2027-01-01 | [Second-order live waves](2027-01-01-second-order.md) | Less numerical diffusion in the GTR sweep. F50 and LFA high-band sensitivity increased. |
| 2027-01-01 | [F50 and LFA overrun](2027-01-01-overrun-rate.md) | Downstream pressure reconstruction accounts for much of the upper-band rate difference. |
| 2027-01-01 | [F50 rasp origin and solver experiments](2027-01-01-rasp-origin.md) | The old solver creates false treble on a smooth pulse. The current solver loses some real steepening. |
| 2027-01-01 | [Curvature-aware wave transport](2027-01-01-curvature.md) | The upper-band rate gap shrank on all 11 live presets. Includes selective 2× and 4× trials. |
| 2027-01-01 | [LFA silencer and intake](2027-01-01-lfa.md) | Shared outlets reduced the overrun swell and lowered the dry exhaust by 7 dB in second gear. |

## Reading the evidence

The initial live studies used development builds during a session based on `aeeb1c7`. Intermediate builds included uncommitted changes. The later collector comparison uses `4bfe43a` as its baseline. Follow the linked source paths for the current implementation and [live measurement guide](../live-audio.md) for probe definitions.

The reports distinguish dry source signals, the propagated stereo receiver and independent recordings. Levels in dBFS describe digital signal amplitude. Absolute sound pressure at a real microphone remains uncalibrated. Wind generation stayed off. Recordings were reserved for validation. Audio, plots, traces and external analysis tools remain outside the repository.
