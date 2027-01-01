# When reducing periodicity goes too far

**Research date** — 2027-01-01, 11:42–12:54 local time. S 1000 RR development renders.

## Two different kinds of repetition

A pressure waveform can repeat each engine cycle. Random pressure fluctuations can also grow and decay at the firing rate even when the underlying waveform changes completely. A listener may hear a steady hiss when the second effect is weak. The distinction between periodic and fluctuating engine components also appears in [Pieren et al. (2016)](https://www.mdpi.com/2076-3417/6/1/5).

Compare the angle-averaged waveform with the power envelope of the residual after subtracting that average. Average complete 720° cycles and examine separate stems before adding propagation. A fixed microphone observing a moving engine also experiences changing delay, which complicates direct averaging.

## Archived measurements

Each saved analysis covered 630 cycles. The labels identify the historical analysis files. Dry power uses internal units. Work is the reported closed-valve work per cycle.

| Render | Work (J) | Work coefficient of variation | Exhaust 4–8 kHz power | Synchronous fraction | Residual firing coherence squared |
| --- | ---: | ---: | ---: | ---: | ---: |
| rr-physics | 2,072.45 | 0.780% | unavailable | unavailable | unavailable |
| rr-gas | 2,072.44 | 0.780% | 0.004419 | 60.15% | 0.378 |
| rr-unified | 1,388.51 | 0.106% | 0.000802 | 4.18% | 0.021 |

The last two runs show a large fall in both repeatable treble and residual modulation. Work also fell by about a third. Multiple model changes and a different work output prevent assigning the difference to radiation alone. These values establish no ideal percentage of randomness.

## Separate excitation from radiation

1. Compare cylinder pressure, valve flow and primary pressure at matched work and crank speed.
2. Follow incident and reflected pipe pressure through the [collector](../../src/coupled/exhaust/collectors.blood) and [outlet](../../src/coupled/exhaust/live_exhaust.blood). A large internal standing wave can coexist with weak net outgoing power.
3. Measure the aperture and free jet separately before combining their delayed signals at the [receiver](../../src/coupled/audio/propagation.blood). Keep relative phase when summing banks.
4. Compare the resulting firing harmonics and treble modulation with the [trackside checks](2027-01-01-trackside.md). The receiver modulation statistic differs from the dry coherence statistic above.

The [live measurement guide](../live-audio.md#controlled-pass-measurements) describes the current probes. Preserve the distinction between a change in combustion work, a change in radiation efficiency and cancellation at the listener.
