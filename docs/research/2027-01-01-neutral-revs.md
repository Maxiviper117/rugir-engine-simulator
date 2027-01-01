# Airy noise during neutral revs

**Research date** — 2027-01-01. The live build included the revised collectors and S1 E2 work. This investigation used temporary diagnostic builds outside the checkout. The production simulator stayed unchanged.

## Finding

The strongest contributor to the light-throttle rush in these runs was the **exhaust valve shear term in the primary pipe**. Its influence fell substantially after throttle release. The [earlier V12 flyby](2027-01-01-v12-flyby.md) involved a different operating point, listener position and collector implementation.

## Listening and controls

The initial exterior listening pass covered the Gallardo, LFA, S54, M3 GTR, MT-10, S 1000 RR and F50. Each stayed stationary in neutral with wind off. Long full-throttle holds reached the limiter, so the follow-up used short blips on four engines. No external recording supplied a signal or a calibration target.

The four-second runs used the live keyboard input path at 48 kHz. The light pedal (16%) ran from 0.55 to 1.15 s and full pedal from 1.95 to 2.21 s. The pedal was released otherwise. The unmodified diagnostic outputs matched the earlier master captures sample for sample. Measured stereo peaks stayed below full scale. The master and dry exhaust, intake and mechanical stems were inspected separately.

The table shows the change in stereo mean-square output, in dB, when removing **only the fluctuating exhaust valve shear force**. The pressure pulses from the signed mass flow and the wall term remained active. A sixth-order Butterworth bandpass design covered 1,007–16,384 Hz. A negative value means less energy in that band. A change in broadband noise alone cannot be inferred because this band includes firing harmonics and resonances.

| Engine | Light pedal, 0.67–1.12 s | Opening, 1.96–2.20 s | Lift, 2.28–2.65 s |
| --- | ---: | ---: | ---: |
| Gallardo | −10.8 | −7.3 | −0.8 |
| LFA | −17.1 | −11.1 | −1.2 |
| S54 | −18.0 | −9.1 | −1.8 |
| F50 | −16.4 | −7.9 | −0.6 |

About 97.5–98.9% of the original light-pedal band power was concentrated between roughly 1 and 4 kHz. This estimate uses 2,048-sample Hann windows, 512-sample hops and FFT bins 43–171 relative to 43–699. A median across those 657 bins gives very little weight to the loudest region. That explains why the earlier spectral-floor comparison emphasized the external jet. Removing the jet changed integrated light-pedal energy by at most 0.1 dB despite a clear change in the median on some engines.

## Competing explanations

- Removing just the primary wall term reduced light-pedal energy by 0.7–0.8 dB. Removing the collector excitation alone changed it by less than 0.1 dB. The primary terms share a random velocity sample, so their effects cannot be added as independent powers.
- Removing primary stress only during reverse valve flow had negligible effect during the light pedal. Removing it on forward flow reduced the band by 11.2–20.2 dB. Changing the primary eddy seeds once moved light-pedal results by at most 0.7 dB. This is a sensitivity check, not a confidence interval.
- Increasing the [valve flux solver](../../src/coupled/engine/live_valve.blood) from nine to nineteen bisections had less than 0.1 dB effect at light pedal. This checks numerical precision only. It leaves the assumed discharge law intact.
- Suppressing the frequency-dependent [wall loss](../../src/coupled/flow/wave_transport.blood) increased light-pedal energy by 1.8–2.7 dB. Suppressing only the mean-flow correction at the [pipe mouth](../../src/coupled/flow/acoustics.blood) changed the measured band by less than 0.1 dB. Neither test validates the entire transfer function.
- Disabling afterfire produced identical audio for these blips. The [overrun logic](../../src/coupled/engine/live_cycle.blood) requires a connected driveline to enter fuel cut. Repeat in gear before drawing conclusions about engine braking.
- Holding the modelled [silencer bypass](../../src/coupled/exhaust/live_exhaust.blood) closed reduced the LFA lift band by 5.6 dB. Removing nonlinear wave steepening reduced the F50 lift band by 4.5 dB. The corresponding effects on the other engines were smaller. Neither experiment establishes that the real vehicle would sound better with the mechanism removed.

## Physics and interpretation

The [live cylinder loop](../../src/coupled/live.blood) estimates the velocity difference at the open valve from mass flow, effective aperture and nominal pipe density. It deposits half the squared velocity difference as specific turbulent energy in outgoing gas. A local eddy velocity from the first primary cell then multiplies both the valve and wall terms. The valve contribution is approximately

$$
p'_{valve}=\rho\,\Delta U\,(A_{eff}/A_{pipe})\,u'.
$$

The [wave solver](../../src/coupled/flow/acoustics.blood) adds this directly to the forward wave after the first quarter of the primary. The local velocity sample represents the complete opening. The model does not integrate a spatial cross-spectrum across the moving valve curtains, solve the force against both acoustic loads or deduct radiated work from the local mixing budget. This makes excessive coupling plausible. A source-removal test cannot tell us the true conversion efficiency.

| Research | Implication for Rugir |
| --- | --- |
| [Experimental investigation of in-duct orifice noise](https://pubmed.ncbi.nlm.nih.gov/28863568/) | Spatial correlation of surface forces matters. A fixed plate cannot supply a universal coefficient for a moving poppet valve. |
| [Holmberg et al., dynamic exhaust-valve flow](https://doi.org/10.4271/2019-01-0058) and [impact on blowdown](https://doi.org/10.4271/2019-01-2346) | Check pressure ratio, valve opening speed and pumping work when evaluating the quasi-steady mass-flow model. |
| [Experimental work on finite-amplitude exhaust noise](https://doi.org/10.4271/871924) | Interacting compression waves can steepen into sharp transients. This is a plausible contributor to rasp during lift. |
| [Peters et al., propagation and pipe-end reflection](https://pure.tue.nl/ws/files/4382792/605459.pdf) and [hot duct termination measurements](https://www.sciencedirect.com/science/article/abs/pii/S0022460X13007840) | Test reflected magnitude and phase together across frequency, temperature and flow. |
| [Tunable racing silencer study](https://doi.org/10.4271/2016-28-0193) | A physical bypass changes transmission and backpressure. Rugir currently blends filtered and less-filtered output signals. |

## Next experiments

1. Hold the signed valve mass-flux solution fixed. Split valve and wall excitation into separate probes and spatially average the force over open curtain area. Use the current lift and valve count. Bound the acoustic work against the available shear loss, accounting for any energy retained in the gas.
2. Solve the force as a pressure jump with flow continuity and both travelling waves. Test zero flow, zero lift, reversal, cancellation and passivity. Check sensitivity to the current quarter-pipe injection position.
3. Independently test the blowdown discharge law against pressure ratio and opening rate. Verify cylinder work, mass flow and pulse timing before comparing sound.
4. Repeat neutral and in-gear lifts. Check LFA bypass impedance and F50 steepening convergence separately. Track crank-synchronous and residual power alongside ordinary spectra. Use independent recordings only after fixing model inputs.

No observed dB change is a target for equalization or a prescribed source gain.
