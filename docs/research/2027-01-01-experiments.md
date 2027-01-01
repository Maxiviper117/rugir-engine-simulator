# Experiments for a shared exhaust collector model

**Plan date** — 2027-01-01. These experiments are proposed. The existing observations are in the [V12 report](2027-01-01-v12-flyby.md) and [literature review](2027-01-01-collector.md).

## Implementation and test order

| Step | Change one mechanism at a time | Discriminating check |
| --- | --- | --- |
| 1 | Record local pressure estimates separately from incident and outgoing waves. | With zero flow and no incoming waves, emitted power must vanish. With an incident pulse at rest, verify passive scattering. |
| 2 | Compute fluctuating force from the momentum balance of the merging streams, including pressure and storage terms. | Equal parallel velocities give zero additional inelastic mixing loss. Keep wall friction separate. |
| 3 | Average fluctuating forces over spatial regions at each eddy scale. | Recover the independent-patch limit and the fully correlated limit. Subdividing the mesh at fixed physical coherence length must converge. |
| 4 | Couple the force source to all connected pipes using their acoustic impedances. | Check outgoing phases and signed volume flows against an analytic two-duct pressure jump before testing multiple branches. |
| 5 | Track production, convection and decay through each firing pulse. | Stop inflow and verify decay. Sweep firing rate at fixed mean flow and measure the phase lag of the turbulence envelope. |
| 6 | Account for mean flow work, acoustic flux, stored energy and dissipation. | Check the integrated balance over whole cycles and during transients, allowing stored energy to be released. |
| 7 | Add documented branch angles, merge lengths and area transitions. | At matched mass flow vary one dimension at a time. Check symmetry under equivalent branch relabelling. |
| 8 | Couple the incident sound back to the fluctuating force. | Sweep excitation phase and frequency. Identify where flow supplies or absorbs acoustic work and test stability as the time step shrinks. |

## Energy check

For a lossless plane wave at rest, a port of area A, density ρ and sound speed c with outward and inward RMS travelling pressures has mean outward power

$$
P = \frac{A}{\rho c}(p_{out}^2-p_{in}^2).
$$

Sum across ports using one outward sign convention. Test this limiting case first. Mean flow requires accounting for convected energy, and higher duct modes require their own flux estimates. A large standing-wave pressure alone is insufficient evidence of high radiated power.

## Validation sequence

1. Hold seed, gain, geometry, sample rate and operating point fixed. Log mass flow, work, RPM and temperatures so a change in excitation is visible.
2. Check raw separate stems for clipping and nonfinite samples. Compare synchronous power, residual firing modulation and harmonics at fixed RPM before adding the moving receiver.
3. Repeat the [V12 pass](2027-01-01-v12-flyby.md) and [S 1000 RR pass](2027-01-01-trackside.md). Report approach, crossing and departure independently. Keep the noise floor and integrated band power separate.
4. Repeat idle, loaded operation, acceleration and lift across the library and a custom engine. Keep banks separate and wind generation disabled. Check release performance on the live audio path.
5. Freeze the model before comparing with independent recordings. Record unknown microphone and operating conditions. Retain regressions in the report alongside improvements.

No measured dB reduction, harmonic ratio or recording waveform is a calibration target. Keep generated material and external analysis programs outside the checkout.
