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

## Reading the evidence

The live studies used development builds during a session based on `aeeb1c7`. Intermediate builds included uncommitted changes. Their measurements are historical observations, and that commit alone cannot reproduce them. Follow the linked source paths for the current implementation and [live measurement guide](../live-audio.md) for probe definitions.

The reports distinguish dry source signals, the propagated stereo receiver and independent recordings. Levels in dBFS describe digital signal amplitude. Absolute sound pressure at a real microphone remains uncalibrated. Wind generation stayed off. Recordings were reserved for validation. Audio, plots, traces and external analysis tools remain outside the repository.
