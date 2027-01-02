# How exhaust collector turbulence reaches the listener

This report describes the original collector. See [implementation and validation](2027-01-01-merge-results.md) for the subsequent model.

**Research date** — 2027-01-01. Literature review following the [V12 source isolation](2027-01-01-v12-flyby.md). Years beside papers are publication years.

## Where the model makes an assumption

[Bulk flow](../../src/coupled/flow/bulk_flow.blood) collects mass, turbulent energy, axial momentum and kinetic energy. It already estimates the energy lost when parallel streams of different speeds mix. [Live exhaust](../../src/coupled/exhaust/live_exhaust.blood) adds that loss to the energy entering a shared gas volume.

[Flow radiation](../../src/coupled/exhaust/flow_radiation.blood) then computes a pressure scale from chamber density ρ, collector bulk speed U and a local turbulent velocity sample u′.

$$
p'_c = \rho U u'
$$

This has pressure units. It does not establish the amplitude, phase or direction of the propagating plane wave. The current code adds the sample directly to the downstream travelling pressure after junction scattering. Reflections can return later. The source itself has no simultaneous upstream launch or explicit calculation of acoustic work.

## What the literature supports

### Fluctuating forces and pressure loss

[Nelson and Morfey (1981)](https://resource.isvr.soton.ac.uk/staff/pubs/PubPDFs/Pub9214.pdf) treat forces on duct obstructions as sources of sound. The [2015 reassessment of that scaling](https://www.sciencedirect.com/science/article/pii/S0022460X15005015) examines force estimates based on momentum flux and the choice of area. These low-Mach constriction studies motivate a force balance. They provide no universal conversion coefficient for a hot six-branch collector.

### Velocity ratios and geometry

[Aeroacoustics of T-junction merging flow (2013)](https://pubmed.ncbi.nlm.nih.gov/23363089/) connects relative branch speeds, unsteady wall forces and acoustic generation in a two-dimensional simulation. [Payri et al. (2000)](https://saemobilus.sae.org/papers/experimental-analysis-influence-exhaust-manifold-junction-geometry-fluid-dynamic-behavior-2000-01-0914) studied twelve physical exhaust junctions. Their results show how branch dimensions affect reflection and transmission.

Rugir retains scalar moments of the inlet velocities. They cannot distinguish two junctions with equal axial input statistics and different branch orientations. Measure the sensitivity to angle, taper and area before choosing defaults for missing geometry.

### Acoustic feedback and propagation direction

[Sound amplification at a rectangular T-junction with merging mean flows (2016)](https://www.sciencedirect.com/science/article/abs/pii/S0022460X15010548) describes energy exchange in terms of the interaction of vorticity, flow and acoustic particle velocity. The low-Mach form of Howe's energy relation is

$$
\langle P\rangle = -\rho_0 \int_V
\langle (\boldsymbol{\omega}\times\mathbf v)\cdot\mathbf u_a \rangle\,dV .
$$

The sign depends on the relative motion. A junction can amplify or attenuate an incident wave. Rugir lacks the resolved vorticity field required to evaluate this integral. A reduced model should track work at each port and test the sign of net energy exchange.

[Measurement of Flow-Generated Noise inside Mufflers (2017)](https://saemobilus.sae.org/papers/measurement-flow-generated-noise-inside-mufflers-2017-01-1795) illustrates separating passive transmission from internally generated sound in an active two-port description. A collector requires enough ports for its connected branches.

### Pulsating flow

[Unsteady compressible three-way junction study (2015)](https://saemobilus.sae.org/papers/study-pressure-losses-unsteady-compressible-flows-three-way-junctions-2015-24-2399) found discrepancies near pulse onset and deceleration when testing steady-derived loss coefficients against unsteady simulations. [Pulsating pipe experiments](https://www.jstage.jst.go.jp/article/jsme1958/28/246/28_246_2915/_article/-char/en) provide background for tracking the evolution of turbulence.

At 6,000 RPM a four-stroke V12 averages 600 firings per second, or 300 per six-cylinder bank. The mean interval per bank is 3.33 ms. Compare this with the time history of the collector's gas inventory and turbulent energy. Smoothing may weaken the firing envelope even if total energy is plausible.

## Spatial coherence remains an open question

The collector's [eddy sampler](../../src/coupled/flow/turbulence.blood) passes zero for its patch parameter, bypassing the spatial averaging used by the intake. A single velocity sample therefore drives each bank's plane-wave source. For N independent equal-area patches of equal variance, averaging reduces RMS by a factor of √N. Correlated patches can behave very differently.

| Independent patches | Reduction in RMS level |
| ---: | ---: |
| 1 | 0 dB |
| 4 | 6.0 dB |
| 16 | 12.0 dB |
| 64 | 18.1 dB |
| 256 | 24.1 dB |

This idealized calculation cannot identify a patch count from the measured reduction when the entire source was disabled. Estimate spatial correlation independently for each scale. The [experiment plan](2027-01-01-experiments.md) separates coherence, force generation and propagation.
