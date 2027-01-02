# F50 and LFA high frequencies during engine braking

Investigated 2027-01-01. Follow-up to [second-order live exhaust waves](2027-01-01-second-order.md) at `465a351`. The production solver was left unchanged.

## Method

Native diagnostic builds in temporary directories drove the exterior Road mix in second gear from 5,300 RPM. Full throttle lasted 450 ms and braking began at 850 ms. Controls ran every 10 ms. The 5,000 to 3,000 RPM descent was measured at fixed gain using the earlier 21.33 ms Hann windows, 2.5 ms hop and bins 171–349 (8.016–16.36 kHz). The pressure probes reproduced both engines' archived masters, exhaust, intake, mechanics and telemetry sample for sample at both rates. No wind or recorded inputs.

The table gives mean dry exhaust levels at 48 kHz in dBFS and the change at 96 kHz in dB. A positive gap means more power at 96 kHz. Each diagnostic changed one part of the new build. Flat reconstruction sets the slope to zero in both travel directions, retaining the same stage count, delay, nonlinear flux and wall loss. The old solver comparison restores both wave transport source files from `b0b14bd` with the current outlet routing.

| Configuration | F50 level | F50 gap | LFA level | LFA gap |
|---|---:|---:|---:|---:|
| Original solver and original routing | −63.26 | −2.29 | −68.94 | +0.63 |
| Original solver with current routing | −63.26 | −2.29 | −66.45 | +1.08 |
| Current solver and routing | −71.15 | +4.28 | −64.48 | +2.82 |
| Flat everywhere | −63.36 | −2.05 | −65.65 | +0.50 |
| Flat in all four sections of each primary | −73.18 | +3.79 | −65.38 | +3.12 |
| Flat everywhere after the primaries | −63.25 | −1.88 | −65.23 | +0.41 |
| Flat only in F50 secondary branches | −72.58 | +4.02 | — | — |
| Flat only in the first pipe of each bank | −70.38 | +2.59 | −66.39 | +3.87 |
| Flat only in the chamber section | −70.03 | +2.28 | −64.62 | +1.29 |
| Flat only in the tailpipes | −69.36 | +1.67 | −62.13 | −0.30 |
| Cubic microphone interpolation only | −69.83 | +3.19 | −63.42 | +2.20 |

Do not sum the differences. Reflected waves change the pressure at each valve. In the tube array the first section of every primary comes first, followed by bank pipes and chamber/tail pairs, then three more sections per cylinder and finally any secondary branches. The grouped tests account for this ordering.

## What changed

**F50.** This preset bypasses the silencer. In the first two cylinders the outgoing upper-band pressure level increased by 4.6 dB at 48 kHz. At the two tailpipe exits it decreased by 9.0 dB. Flattening only the post-primary slopes restores the earlier level within 0.01 dB, while flattening the primaries alone loses another 2 dB. The change involves the interaction of multiple downstream sections.

The loss is concentrated near the start of overrun. With a second analysis using 25 ms windows, 40 Hz bins from 8 to below 16.4 kHz and four equal time intervals, the first interval fell from −59.1 to −70.0 dBFS. The last rose from −86.3 to −81.1. The strongest upper-band burst moved from about 4,540 to 4,220 RPM. In the original analysis the 94–938 Hz dry exhaust level barely moved (−19.31 to −19.32 dBFS). The 2–4 and 4–8 kHz bands gained about half a decibel each. The 8–16 kHz master fell by 4.39 dB while the mechanical stem changed by less than 0.01 dB. That combination is consistent with a softer early edge alongside a strong low note.

**LFA.** The upper band got louder at both rates. Opening the direct route accounts for 0.45 dB of the increase in the signed rate gap with the original solver. With current routing the new solver adds another 1.74 dB. Tailpipe reconstruction alone is a strong sensitivity point. The LFA has no secondary branch grouping in the supplied configuration.

## Interpretation

The strongest shared suspect is how slope limiting changes the shape and timing of travelling fronts in the downstream pipes. At 48 kHz an 8–16 kHz cycle spans only three to six samples. A change in sampling can change which slopes are clipped at a local extremum. Linear interpolation of the microphone delay contributes a smaller measurable difference. Neither the measurements nor a smaller two-rate gap establish which rendering is physically right. The earlier F50 level actually *decreased* with refinement. Restoring it by switching off reconstruction could restore a numerical artifact.

Next, replay the same incident pressure pulse at the entrance to each bank with fixed temperature, mean flow and termination. Measure the incident and reflected pressures separately, limiter activity, pulse energy and front arrival at 48, 96 and 192 kHz. Repeat with a common band-limited microphone delay. This separates errors within a section from changes in the coupled source and reflected waves.
