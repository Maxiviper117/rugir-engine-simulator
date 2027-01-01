# Exhaust collector implementation and validation

**Research date** — 2027-01-01. The control was the release build at `4bfe43a`. The revised build used the same engine and pass inputs. All results below concern the live synthesis path. The offline gas solver retains its own boundary model.

## From merging flow to a pressure jump

The [original isolation study](2027-01-01-v12-flyby.md) removed the old source for diagnosis. Here the source remains active. Each acoustic junction receives an instantaneous excitation computed from the streams entering that junction. The same equations apply to direct headers and to both stages of a grouped header.

For inlet masses $m_i$ crossing during one sample and velocity vectors $\mathbf v_i$, let $\bar{\mathbf v}$ be the mass-weighted velocity. The specific assumption is complete inelastic mixing of relative motion. A weighted online variance update evaluates the loss without subtracting two large kinetic energies.

$$
L = \frac{1}{2}\sum_i m_i \lVert\mathbf v_i - \bar{\mathbf v}\rVert^2,
\qquad P_{mix}=L/\Delta t.
$$

The control-volume estimate uses outlet density $\rho$, bulk volume flow $Q=\sum_i m_i/(\rho\Delta t)$ and equivalent pressure loss $D=P_{mix}/Q$. At zero flow or zero loss the source and resistance vanish. At fixed flow split the pressure loss scales quadratically with flow, giving differential resistance $R=2D/Q$.

The estimated relative speed is $\sqrt{2D/\rho}$. Linearizing dynamic pressure around it gives the local fluctuation scale. Integrating over the opening uses independent eddy patches with diameters 0.07, 0.0175 and 0.004375 times outlet diameter. The patch sizes and independence assumption are engineering estimates. They are shared with the intake model. The raw local estimate remains available as a diagnostic.

## Coupled pressure and energy

Let $E$ be the fluctuating axial force divided by outlet area, $Y=A/(\rho c)$ the outlet admittance, $p$ the common junction pressure, $b$ the incoming pressure wave from downstream and $q$ the outward acoustic volume flow. Solving the outlet and the junction together gives

$$
q=\frac{Y}{1+RY}(p+E-2b),\qquad \Delta p=E-Rq.
$$

The common pressure responds to the incoming waves at every port, the bank compliance and any crossover. The downstream pressure wave is $p+\Delta p-b$. Each upstream branch sees the common node pressure minus its own incident wave. This is how reflected waves feed back into source work.

For $R>0$, the instantaneous net acoustic input obeys

$$
P_{net}=E q-R q^2 \leq \frac{E^2}{4R}.
$$

Bounding $|E|$ by $\sqrt{4RP_{mix}}=\sqrt{8}D$ therefore bounds positive net work by mixing power. The transported turbulence receives the remaining mixing energy after positive net work. Absorbed acoustic energy is treated as dissipation. This is a local plane-wave energy check. It does not close a total thermal ledger for the engine.

## Matched flybys

The [V12 protocol](2027-01-01-v12-flyby.md) defines the time windows, median spectral floor and integrated band measurements. The default pass is 6,000 RPM, 120 km/h at 5 m. The custom case used a five-cylinder engine. The separate rrtrack case uses the S 1000 RR at 13,770 RPM and 293 km/h. The three values in each cell follow approach, crossing and departure. Work is the change in mean closed-valve work per cycle.

| Case | Floor change (dB) | Band change (dB) | Work change (%) | Peak after (dBFS) |
|---|---|---|---:|---:|
| custom | -0.3 / -1.1 / +0.0 | -0.3 / -0.6 / -0.0 | -0.0003 | -2.1 |
| gallardo | -2.6 / -2.4 / -2.2 | -0.9 / -1.6 / -1.7 | +0.0012 | -14.7 |
| i4 | -3.9 / -8.7 / -1.9 | -1.6 / -2.4 / -1.5 | +0.0058 | -5.3 |
| lfa | -4.0 / -4.0 / -4.0 | -0.5 / -1.0 / -1.1 | +0.0013 | -7.7 |
| mt10 | -2.7 / -2.8 / -2.5 | -1.2 / -1.5 / -2.0 | +0.0028 | -10.9 |
| p60 | -7.3 / -8.4 / -6.9 | -1.9 / -2.2 / -2.0 | -0.0362 | -1.8 |
| rrtrack | -2.1 / -1.6 / -1.6 | -0.3 / -1.0 / -1.7 | -0.0017 | -7.3 |
| s1000r | -2.6 / -2.7 / -2.2 | -0.8 / -1.4 / -1.9 | +0.0017 | -11.5 |
| s1000rr | -2.4 / -2.6 / -2.3 | -1.0 / -1.4 / -1.6 | +0.0004 | -10.1 |
| s54 | -1.1 / -1.3 / -0.7 | -0.1 / -0.3 / -0.1 | -0.0002 | -5.3 |
| v12 | -16.9 / -16.9 / -19.7 | -4.6 / -6.0 / -5.8 | -0.0007 | -14.3 |
| v6 | -3.6 / -8.5 / -1.1 | -1.0 / -2.1 / -0.9 | +0.0002 | -11.8 |
| v8 | -3.9 / -7.3 / -1.4 | -1.2 / -2.0 / -1.1 | -0.0151 | -4.3 |

All raw stereo captures were finite and below digital full scale. Across these runs the magnitude of the change in mean work stayed below 0.04%. The strong V12 result does not generalize to the same change in every vehicle. For example, the custom engine's departure floor barely shifted. The integrated band includes harmonics and responds less than the floor statistic.

Matched-gain listening covered all 11 presets, the custom five-cylinder and the high-speed bike pass. The V12 changed most. The steady rushing sound receded and more of the tonal sweep was audible. The S54 and custom engine sounded very similar across both runs. These judgments describe the rendered signals.

## Synthesis timing

Temporary release builds skipped the CLI analysis probes, trace and report. With the offline verification complete, two 6.5 s V12 renders took 4.87 and 5.05 s before the change and 4.96 and 5.14 s after it. One S 1000 RR render took 1.89 s before and 1.88 s after. These wall times include startup and WAV writing on one Windows machine. They do not measure individual block deadlines, WASAPI underruns or UI load.

## Validation with an external recording

The [previous trackside study](2027-01-01-trackside.md) defines the harmonic bands and firing-phase modulation statistic. This comparison reused that recording after the model and pass inputs were fixed. No recording enters synthesis. Prior exposure to the clip and uncertain measurement conditions limit its independence.

| Metric | Before | After | Recording |
| --- | ---: | ---: | ---: |
| Approach H2/H1 (dB) | −13.60 | −13.69 | −14.71 |
| Departure H2/H1 (dB) | −1.44 | −1.76 | −11.76 |
| Approach H3/H1 (dB) | −32.88 | −35.45 | −21.78 |
| Departure H3/H1 (dB) | −17.92 | −19.55 | −3.34 |
| Approach 4–8 kHz modulation | 0.0783 | 0.0888 | 0.1365 |
| Departure 4–8 kHz modulation | 0.0732 | 0.0582 | 0.2595 |

H2 moved slightly closer, but departure remains about 10 dB high. H3 moved farther away in both windows. Approach modulation improved while departure modulation worsened. Collect a second independent pass with known speed, RPM and geometry before attributing the mismatch to a particular source.

## Limits and next checks

The geometry fallback, one-volume secondary, forward bulk transport and compact linear acoustic resistance simplify a reversing, compressible flow. The model includes feedback through port impedance. It cannot resolve a moving vortex sheet, spatial correlations across a real junction or self-excited whistling. Future work should test timestep convergence and measured branch angles, then check pulse-resolved junction pressures separately from exterior radiation. See the [review](2027-01-01-collector.md), [tests](../../src/coupled/tests/merge.blood) and [probe definitions](../live-audio.md#controlled-pass-measurements).
