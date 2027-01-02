# Live audio

## Signal path

The Windows host sends controls to Blood every 480 stereo frames. Blood preallocates each engine and renders at 48 kHz. Changing engines crossfades both the processed outputs and the seven stereo stem pairs.

1. **Cylinder pressure and exhaust.** Each cylinder stores mass, fresh charge and internal energy continuously. Slider-crank geometry gives volume. A Wiebe table sets the fraction burned and a first-law update includes compression work, fuel energy, enthalpy exchange and wall heat. The signed mass flow at the valve drives the primary and the acoustic delay line. Cylinder pressure excites the crank and block. The existing brake torque curves still scale drivetrain response.
2. **Heat and overrun.** Gas heats and cools faster than the pipe walls. Both change wave travel time and the collector and silencer resonances. Above 2,350 RPM, a closed throttle and back-driven crank taper fuel to zero over 360 ms. Reopening the throttle, dropping below 1,650 RPM, pressing the clutch or selecting neutral restores fuel over up to 85 ms. Pumping loss depends on displacement and speed. On a hot lift, oxygen and residual fuel can produce an initial crackle followed by smaller bursts in the firing cylinder's bank. They stop when the fuel runs out and add no shaft torque.
3. **Induction.** The plenum gains air from the throttle and loses the signed mass taken by each open valve. Reverse flow returns mass to the plenum. Each open valve samples reflected pressure in its runner. This changes the next trapped charge. Signed intake mass flow and fluctuating port pressure drive volume flow through the runners. The airbox neck radiates through a pressure-release termination. Runner lengths are equal unless the geometry supplies extra travel to the intake feed. The plenum resonance depends on volume and throttle diameter. This live approximation is independent of the offline runner bench.
4. **Mechanics and shifting.** Pressure loads and valve-seat impacts excite the engine's structural modes. Changes in valve spring load excite the cam drive. When the chain goes slack, individual links can strike the guide at intervals set by the estimated sprocket size. Piston reversal briefly excites the bore, with stronger impacts when cold. Guide clearance and skirt roughness vary independently of the combustion model. The two-mass driveline models clutch slip, shaft windup, lash and tyre grip. Torque changes excite the transmission case.

5. **Listening position.** Cockpit resonances and filtered stereo exhaust approximate the interior. The MT-10 rider view emphasizes the low intake pulse, reduces the midrange around 240 Hz and softens the rear exhaust. All views omit wind noise. The Road fader controls tyre slip. Engine and exhaust views emphasize near-field sources. Tunnel mode blends early wall reflections with a four-path feedback network. The early delays change slightly with distance driven. Short all-pass filters scatter each return, and longer paths absorb more treble. Garage mode uses two shorter, fixed reflections. Trackside places a fixed listener 5 m outside the near straight of a 1.5 km oval. Each exhaust bank, the intake, block, transmission, final drive and tyre signal travel independently to both microphones. The environment fader blends the trackside sound with the direct signal.
6. **Output.** A 12 Hz DC blocker precedes a stereo-linked peak limiter with a 0.94 sample ceiling and a 65 ms release. Only the nonlinear output stage runs at 2× with linear interpolation and a three-tap decimation filter. Metering uses a 24-band mono filter bank and stereo peak and RMS envelopes. Queue depth excludes downstream device latency. An underrun means a previously running queue was observed empty.

## Live exhaust layout

Edit [exhaust.json](../examples/live/exhaust.json) and restart the simulator. The same settings apply to the dashboard, live CLI and controlled flyby. The offline JSON renderer keeps the engine definition unchanged.

The table describes the standard independent bank layout. Each entry sets all banks of one engine. Use the library filename without its extension or `custom:ENGINE NAME` for an external engine. Unlisted engines use a catalyst, silencer, moving bypass and 1.5 mm walls. The supplied V12 entry selects a straight-through setup as a simulation variant. Remove that entry to restore its filtered layout.

| Field | Effect |
| --- | --- |
| `catalyst` | Enables the frequency-dependent catalyst stage. Gas losses remain active in both configurations. |
| `silencer` | Uses the configured chamber bore and one outlet filter at `muffler_cutoff_hz`. When false the chamber takes the pipe bore and the radiated outlet feeds the microphones directly. |
| `bypass` | Crossfades between filtered and direct radiated pressure on a silenced layout. Both paths share the same chamber. Stereo microphone taps use cubic interpolation when the delay permits. Set false for a fixed silencer or straight pipe. |
| `wall_mm` | Steel thickness from 0.4 through 5 mm for both chamber and tailpipe. |

The standard live shell approximation integrates radial motion under pressure using steel density 7,900 kg/m³, Young's modulus 190 GPa and Poisson ratio 0.3. A transit-time average approximates the axial pressure. Compact volume acceleration radiates into the existing bank signal. This omits bending, mounts and feedback to the gas. The lip model adds a compact axial force from the changing convective momentum flux, averaged over an aperture crossing time. It shares the existing jet path. Neither component uses vehicle speed as a noise source.

Each merge adds reversible momentum storage at the effective opening. The equivalent incoming area comes from branch admittances. The existing control volume still governs mixing losses. Residual charge now carries a fraction of the previous combustion perturbation. Variation scales with the inverse square root of fresh mass relative to a swept cylinder at ambient density, bounded by compression ratio. The existing combustion variation parameter sets its scale.

### Shared silencer and split tank

The LFA library entry uses two optional profiles. To use either model on another engine, copy its JSON entry, change `engine` from `v10` to the library filename stem or `custom:ENGINE NAME`, and specify the geometry for that engine. Restart to reload. A direct launch of the V10 file uses the custom path. Removing a profile restores that component's standard behaviour.

- [silencers.json](../examples/live/silencers.json) sets the common duct length and bore in metres, material (`steel` or `titanium`), wall thickness in mm and one to eight outlets. Each tip has length, bore, lateral offset `x_m` and vertical offset `z_m` relative to the exhaust centre. Keep `silencer` enabled in exhaust.json. For this layout `bypass` controls a diverter upstream of the chamber. Set it false to hold the expansion path open. The shared shell uses its own wall thickness.
- The bank's original chamber length defines the quiet branch. The remaining length after the inlet and chamber defines the parallel direct branch. A first-order actuator with time constant `travel_s` follows a command at `switch_rpm`. A closed passage remains connected at its downstream end. Pressure reflections can travel back to either bank.
- [surge-tanks.json](../examples/live/surge-tanks.json) divides the existing plenum volume. The feed side takes `feed_fraction` and the runners take the rest. The connecting passage uses `link_m` and `bore_m`. Its air mass and losses couple the pressures. Engine speed changes pulse spacing and the existing runner control. No pitch curve is added.

In controlled flyby reports, `valve_fraction` measures actuator position and `direct_fraction` measures the share of bulk flow routed through the direct branch. Both are indexed by bank. The incident, reflected, net wave power, mouth, pipe, jet and outlet probes are indexed by tip in JSON order. The shared layout omits the standard post-filter and radiated-power rows. Read [LFA measurements](research/2027-01-01-lfa.md) for limitations.

## Combined engine and exhaust

Select **ENG+EXH** in the Sound row or cycle to it with **V**. The mix takes half of the Engine view and half of the Exhaust view before room effects and output protection. The two exhaust channels stay separate. The weights fade smoothly when you change views and carry over when you switch engines.

The **Exhaust**, **Intake** and **Mechanical** faders still adjust their individual sources. The recorded master includes the blend. The dry stems retain their original levels.

## Quickshifter

Press **K** to toggle the assist per engine. It defaults to on for the MT-10. All other presets and custom files start with normal clutch shifts. The same limits apply in manual and automatic modes. Assist requires at least 20 km/h, 2,100 RPM going up or 2,000 RPM going down, and a change between forward gears. Holding the clutch overrides it.

A larger ratio change or heavier transmitted torque takes longer. Higher RPM shortens the interruption. The model sets the duration once at shift onset. On an upshift the gearbox unloads for the first 20% and the engine restores torque and combustion together over the final 24%. A short-lived charge in the ports strengthens the first exhaust pulses on recovery. On a downshift the gearbox unloads for 60% of the interval and the throttle blips toward the target RPM. Fuel can return within 12 ms during a blip. These timings and the acoustic parameters are estimates.

## Driving the oval

Press **B** until **Trackside** is selected. Select automatic shifting with **A** and hold **W**. The orange dot follows the car and the green line marks the listener at the start/finish line. The car begins 48 m before its first crossing. A lap counts after each full 1.5 km beyond that crossing.

Two 450 m straights join two 300 m semicircular turns, each about 95.5 m in radius. Speed determines distance along the circuit. The bends affect sound and position only, with no steering or cornering speed limit. The car passes left to right on the near straight and returns right to left on the far side. Pressure falls as 1/r with a 5 m gain reference. Changing engines preserves lap position and the delayed signal. Selecting another space pauses oval progress until you return.

## Source profiles

Trackside and Flyby use the same propagation model for every v2 engine. Each occupied exhaust bank has an independent outlet, filter state, direct path and reflected path to each microphone. Bank `pan` sets the lateral outlet location in units of 0.58 m. Cylinder IDs only determine ordering within a bank. Firing angles still come from the engine file.

[radiation.json](../examples/live/radiation.json) accepts an optional array of geometry entries. It defaults to empty. Supply the preset file stem or `custom:` followed by the exact custom engine name. The first match wins. Restart after editing.

```json
[{"engine":"custom:My V6","motorcycle":false,"engine_x_m":0.9,"centre_feed_depth_mm":100}]
```

`motorcycle` selects compact source placement. `engine_x_m` measures distance forward from vehicle centre. A positive `centre_feed_depth_mm` specifies the perpendicular distance from the centre inlet to the row of ports. The additional path to each port follows from its lateral position, using an estimated port pitch of 1.12 times bore. Zero uses a compact plenum with no additional port offsets. Source geometry cannot specify gain, shielding or resonant filters.

## Controlled flybys

The **Flyby** tab in the Blood dashboard runs a straight pass for the selected engine. The first sound takes time to arrive. The chassis crosses the mic line 3.5 s after launch. The remaining 3 s capture the departure. The road speed and crank speed are prescribed independently of the gearbox. Sixth gear is the drivetrain sound setting. The run bypasses normal driving inputs and uses unity faders. Use the CLI for deterministic comparisons from a cold DSP state. Repeated dashboard passes reuse the warm engine.

| Setting | Range | Default |
| --- | --- | --- |
| Speed | 20 to 360 km/h | 120 km/h |
| RPM | 1,000 to engine redline | 6,000 or redline |
| Mic distance | 2 to 30 m | 5 m |
| Mic height | 0.2 to 4 m | 1.5 m |
| Temperature | -20 to 45 degrees C | 20 degrees C |
| Mic spacing | 0 to 40 cm | 18 cm |

The dashboard shows centimetres. The JSON uses metres. Zero spacing gives mono. Headphones enables a frequency-dependent shadow on the far ear. Try 16 to 18 cm spacing for headphones. Asphalt reflection, atmospheric absorption and directivity can be toggled independently. These settings apply to the controlled pass. The oval uses the default acoustics. Neither mode adds wind.

The renderer deposits each pressure sample at its emission time plus its path length divided by the speed of sound. It interpolates geometry over 16 samples, writes four fractional-delay taps and compensates for changing arrival density. A mirrored source below ground models the reflected path. Three bands approximate directionality, air loss, shielding and asphalt reflection.

## Live physics and measurement

The same model runs for library engines and custom v2 engines. The offline gas solver and isolated runner bench keep their own integration schemes.

- **Mass transport.** Three axial control volumes in each primary carry gas mass, advected momentum, composition, enthalpy and turbulent kinetic energy. Wall heat and turbulent dissipation affect the gas temperature. A linear compliance and outgoing impedance determine displacement between cells. The pressure wave still travels in a separate, faster acoustic line. Reverse flow exchanges gas with the primary, using the collector as a reservoir. Collector, chamber and tailpipe bulk transport remains forward only.
- **Turbulence.** The throttle, intake ports and exhaust regions retain specific turbulent kinetic energy k in J/kg. Wall production uses the smooth-pipe equilibrium intensity 0.16 Re^(-1/8) with a transition between 2300 and 4000. Dissipation follows 0.09^(3/4) k^(3/2)/L with a nominal duct scale of 0.07 diameters. The energy decays when flow stops. A closed intake valve blocks that port's source while its turbulence decays.
- **Mixing.** Valve and chamber expansions convert lost mean kinetic energy into turbulence. Each collector receives the mass-weighted velocity variance of incoming streams. The chamber core exchanges turbulent energy with a stagnant annular pocket. Expansion noise enters the chamber waveguide. Each bank has separate inventories and random states. The optional crossover exchanges equal and opposite volume flows through a resistive connection between the two collector volumes.
- **Radiation.** Independent seeded bands represent scales D, D/4 and D/16 with relative variance proportional to length to the two-thirds power. The nominal outer frequency is 0.2 times speed divided by diameter. Three round jet zones cover the first 12 outlet diameters with an assumed radial spread of 0.1 per axial metre. They entrain stationary ambient gas and conserve steady axial momentum at constant density. The pressure estimate uses fluctuating stress and Mach number squared. Vehicle speed never drives wind noise.
- **Gas exchange.** The chamber shares the offline temperature-dependent gas property polynomials. The fast nozzle uses a frozen heat capacity ratio of 4/3 and caps flow at choking. A bracketed solve matches valve mass flow to the primary impedance plus the incoming pressure wave at every open sample. Both valves can flow in either direction. A numerical guard limits total gas exchange to 15% of cylinder mass in a single sample. The intake remains a lumped plenum and port model. Retained product gas dilutes the next burn. Trapped fresh air limits energy release during enrichment. Fuel trims, spark timing, charge variation and the configured burn RPM exponent affect the cycle.
- **Flow-induced sound.** Valve shear and wall friction excite the primary. Stream mixing excites the collector. Each bank convects a history of velocity and enthalpy contrast over the chamber length. A downstream edge converts vortices and density fluctuations to pressure at the contraction. These estimates use a compact source approximation. The entropy source uses relative enthalpy as a constant-pressure approximation to normalized entropy.
- **Higher duct modes.** Two damped oscillators approximate the first diametral and first radial resonances in an expansion. Their frequencies combine the first axial half-wave and the rigid circular duct roots 1.84118 and 3.83171. Chamber temperature changes their frequencies. The incoming wave excites the radial mode and expansion shear excites the diametral mode. Each envelope travels at its modal group speed with a phase correction for the axial half-wave. Equal diameters disable expansion coupling. Modes near Nyquist fade out. This approximation does not resolve a full spatial modal scattering matrix.
- **Silencer area changes.** The live plane-wave solver matches volume velocity at each end of each expansion chamber. A [coaxial length correction](https://matelys.com/apmr/BasicsAcoustics/LengthCorrections/index.html) accounts for local gas inertia. Mean flow into a larger section adds resistance from the linearised Borda–Carnot loss. The approximation is strongest below transverse mode cut-on. The physical chamber, downstream outlet filter and moving bypass retain separate states.
- **Propagation.** Both waves travel at local sound speed plus or minus the estimated mean gas velocity, bounded to half the sound speed for the subsonic approximation. The [wave solver](research/2027-01-01-curvature.md) reconstructs a parabola across smooth faces in retarded time and integrates the pressure swept across each face. Inconsistent curvature or a large displacement switches the face to limited MUSCL–Hancock states with a Godunov flux. Adjacent cells share the same flux. Each stage uses two samples of the geometric travel delay. Allocate one stage per five whole samples of initial travel time, rounding down. Shorter lines use linear transport. A linear continuation of the quadratic flux caps characteristic displacement at one sample per stage. Eight positive relaxation terms approximate the square-root frequency dependence of viscothermal wall losses around the [wide-tube attenuation estimate](https://ntrs.nasa.gov/api/citations/19900012284/downloads/19900012284.pdf#page=96). A mixed gas volume in each chamber and tailpipe exchanges heat with its wall and receives mass from the preceding section. The wall coefficient comes from the gas solver. Each block updates travel times, modal frequencies and junction admittances from the thermal model. Ground reflection assumes 5 mm RMS surface relief and attenuates the coherent image by frequency and incidence angle. Lost energy is not redistributed to diffuse rays.
- **Structure.** Equal inertias in cylinder ID order approximate the crank layout. The steel shaft diameter is half the bore. A slider-crank approximation estimates side thrust from gas force and piston acceleration. Inelastic skirt contact uses a radial clearance of 0.025% of bore and an equivalent aluminium piston thickness of 30% of bore. These estimates can be wrong for a particular engine.

The distinction between periodic and fluctuating sound follows [Pieren et al.](https://www.mdpi.com/2076-3417/6/1/5). [SAE 2008-01-0404](https://saemobilus.sae.org/papers/flow-noise-level-prediction-methods-exhaust-system-tailpipe-noise-2008-01-0404) motivates treating flow and muffler geometry separately. The [pipe intensity correlation](https://help.altair.com/2023/hwcfdsolvers/acusolve/topics/acusolve/training_manual/inlet_turb_params_r.htm) is an approximation when applied to pulsating valve flow.

The [pulsating pipe experiments](https://www.jstage.jst.go.jp/article/jsme1958/28/246/28_246_2915/_article/-char/en) motivate evolving turbulent energy over time. The model uses a [mixing-length dissipation relationship](https://doc.openfoam.com/2312/tools/processing/numerics/fvoptions/sources/rtm/atmBuoyancyTurbSource/). Jet spread, mixing lengths and conversion of mixing losses into turbulence are engineering estimates. The live primary uses a reduced pressure and advection model. It does not solve the offline nonlinear characteristic or propagate reverse bulk flow through the full exhaust. Its cylinder pressure and work should be checked against offline cases.

### Intake flow and radiation

The live model updates the isothermal plenum from the previous sample of signed cylinder inlet mass flow. A bracketed solve couples the throttle nozzle, filter pressure loss and plenum storage. It permits flow in either direction and uses the same frozen heat capacity ratio and [choking limit](https://www.grc.nasa.gov/www/k-12/airplane/mflchk.html) as the live cylinder nozzle. A guard floors absolute plenum pressure at 2% of ambient. The acoustic runner delays affect the sound and next-cycle feedback separately from this mass balance.

The throttle applies a fluctuating axial force. Its equivalent duct pressure is the mean throttle drop times effective area fraction times the fractional momentum change, limited to the available drop. Flow or pressure loss going to zero removes this drive. A fluctuating curtain pressure at each valve also drives its runner. The modeled eddies cover independent patches of the opening. Their RMS contribution falls as the inverse square root of the number of patches. The assumed coherent diameters are 7%, 1.75% and 0.4375% of the local hydraulic diameter. This is a statistical approximation to spatial cancellation.

The neck flow responds to uniform compression and the first axial mode of an equivalent cubic airbox with opposite inlet and outlet faces. A backward Euler step couples these pressures to the neck mass, throttle resistance and porous filter. Only the resulting volume flow drives the radiating opening. The effective neck length is 100 mm plus the throttle diameter. The plenum volume doubles as the acoustic box volume. The filter model assumes four times the neck area, 50% open area, a 1 mm flow path and 25 µm equivalent pore radius. Parallel capillary resistance is `8 µ L / (r² A_open)`. These are shared engineering assumptions because the engine files omit filter and airbox details. The acoustic throttle resistance `2 |Δp/Q|` approximates a quadratic loss and is less accurate near choking. No recording or vehicle-speed noise enters this calculation.

### Collector flow and acoustic work

The [residence model](research/2027-01-01-collector-residence.md) evolves mixing resistance over the time required to replace gas in one outlet diameter. Between pulses, the resistance decays through viscous diffusion. The fluctuating source stops when the incoming streams supply no mixing power. Turbine resistance is added separately.

The [merge model](../src/coupled/exhaust/merge.blood) follows the header topology in [collectors.json](../examples/live/collectors.json). Each fitted secondary mixes its own primaries and carries bulk mass, enthalpy and turbulent energy through a finite volume to its bank. Pressure waves use the existing delay line. Direct headers feed the bank immediately. Bulk transport through a secondary remains one-way.

The default layout places touching inlet pipes on a ring around the local outlet. Bank convergence length is collector volume divided by outlet area, falling back to one outlet diameter at zero volume. The first merge of a grouped header uses one secondary diameter. The area ratio from primary bore to end bore adjusts the inlet speed. These are geometric estimates. They do not reconstruct a measured manifold.

When measured angles are available, supply an optional `examples/live/merge-geometry.json` array. Each object has `engine` (preset key or `custom:<engine name>`), `tilt_deg` and `azimuth_deg`. Both arrays list primary ends in cylinder array order, then secondary ends in group number order. Tilt is measured from the local outlet axis (0 to 90 degrees). Azimuth runs around it (−360 to 360 degrees). An invalid profile leaves all inferred directions intact. For a two-cylinder direct header, this example describes opposing inlets each tilted 15 degrees.

```json
[
  {"engine": "custom:Example Twin", "tilt_deg": [15, 15], "azimuth_deg": [0, 180]}
]
```

Each sample computes relative kinetic energy from the mass-weighted variance of the incoming velocity vectors. The equivalent loss pressure drives a fluctuating force averaged over eddy patches. The outlet presents both a pressure source and a positive incremental resistance to the common junction. Incident waves from either side affect the instantaneous volume flow. The [derivation and validation](research/2027-01-01-merge-results.md) describe the energy bound and limits of this approximation.

### Acoustic boundaries

Each sample starts by reading both incident waves. The live valve uses a signed flow perturbation `q = mdot - mean_mdot`. With incoming pressure `b` and impedance `Z = c / area`, the nozzle sees `p_base + 2b + Zq` and launches `b + Zq`. The rarefaction guard applies to the shared incoming value. A 50 ms running mean estimates transported mass flow through each branch. Afterfire and turbulent stress enter downstream. The collector uses a trapezoidal acoustic compliance `V / (rho c²)` and the outlet receives one propagated pressure signal.

The open pipe adds the incremental exit resistance of the mean jet to the radiation impedance. Reflected and emitted pressures share the same denominator. The transmitted velocity fluctuation modulates the outward momentum entering the jet. Trackside propagation uses separate rays for the opening and jet. An approximate disk aperture and lip shadow filter the pipe, and an axial quadrupole models jet directionality. This three-band approximation still assumes an axial outlet and a jet source two diameters downstream. It does not solve the full exterior field.

### Controlled pass measurements

The CLI writes `OUT.wav.analysis.json` alongside each controlled flyby. After one second it starts at the next 720° boundary. `mean_closed_work_j` integrates closed-valve gas torque over complete cycles, before driveline losses. `work_cov` is sample standard deviation divided by absolute mean. It returns zero for insufficient cycles or near-zero mean. The 144 five-degree bins in `high_band_power_5deg` measure intake plus mono exhaust above an approximate 3 kHz crossover before track propagation and limiting. They include the final partial cycle. Use `samples_5deg` to identify empty bins. Power is in internal signal units. Absolute acoustic calibration would require measured geometry and calibrated instrumentation.

The `sources` array contains one row per physical measurement, starting after a one-second warmup. `index` is the zero-based position of the measured cylinder, bank, group, tube or outlet. Each row contains the sample count, arithmetic mean, RMS and absolute peak. Pressure values are in pascals. `cylinder_pa` is absolute. Acoustic pressures are signed perturbations. `outlet_signal` uses internal signal units. No gain normalization or environment processing enters these measurements.

| Scope | Measurements |
|---|---|
| Cylinder | Absolute pressure, effective exhaust valve area, signed mass and enthalpy flow, outgoing valve pressure, primary turbulence, returning pressure and residual fraction |
| Bank | Collector, expansion, jet at the reference microphone, entropy, transverse modes, outlet signal and vortex-edge interaction |
| Merge | Local fluctuating pressure, source drive, pressure jump, available mixing power, source work and resistive dissipation |

Merge indices start with banks, then secondary groups. For two banks, group zero has index two. `merge_local_pa` is a local pressure estimate before spatial averaging. `merge_drive_pa` is the bounded source and `merge_jump_pa` includes the resistive response. The bank-only `collector_pa` reports the drive. Subtract the **mean** of `merge_heat_w` from the **mean** of `merge_work_w` to obtain net acoustic power supplied at that port. Compare it with the mean of `merge_available_w`. RMS readings lose the sign of the transfer.

Each probe reports `band_rms` over 64–128 Hz from complete non-overlapping 8192-sample Hann windows. Complex peak amplitudes `re` and `im` use crank angle with a negative exponential. The four positions represent the 720° cycle, the nominal firing rate, twice the firing rate and three times the firing rate. Fractional cycles and DC can leak into these estimates. Compare phase only where the amplitude is resolved. Moving receiver rows include Doppler shift, so their crank projections need separate interpretation.

- `outgoing_pa`, `junction_pa`, `chamber_forward_pa`, `incident_pa` and `reflected_pa` follow the pressure path. `mouth_pa` precedes the muffler filter and `radiated_pa` follows it.
- Each live flyby reports `inlet_forward_w`, `inlet_backward_w`, `exit_forward_w` and `exit_backward_w` for every tube. Forward points toward the tailpipe. Use the mean forward minus mean backward value at the same end for net plane-wave power. These estimates use pressure squared times local admittance and exclude convected enthalpy. They include residual pressure offsets. Tube indices follow cylinder-order first primary segments, bank-order collector pipes, one chamber and tailpipe pair per bank, three remaining segments per cylinder, then secondary groups. The frequency measurements of a power probe describe modulation of power. Use pressure signals for acoustic spectra.
- `collector_wave_w`, `chamber_wave_w` and `net_wave_w` estimate signed plane-wave power at the downstream ends from admittance times the difference of squared waves. `radiated_w` uses the termination's normalized outgoing wave before filtering. Compare time averages, allowing for storage, flow losses and residual mean pressure. These are model estimates.
- `pipe_signal` excludes the jet. The six `dry_*` rows isolate the mixer inputs. `receiver_left` and `receiver_right` follow propagation and precede the limiter.

The source rows describe local excitation. Reflections and nonlinear propagation make them unsuitable for adding directly to recover the final waveform.

The CLI also reports a `dry` array for exhaust, intake and mechanical sources. Exhaust uses the average of the two near-field channels. These measurements precede environmental propagation, faders and limiting. The CLI buffers samples for analysis after rendering. Live playback skips that buffer and the angular FFT.

| Field | Interpretation |
|---|---|
| `cycles` | Complete 720-degree cycles after warmup |
| `power_4_8khz` | Mean square in the nominal 4-8 kHz band after resampling to uniform crank angle |
| `synchronous_fraction` | Power of the phase-aligned mean waveform divided by total band power |
| `residual_firing_coherence_squared` | Weighted mean squared coherence of residual spectrum pairs separated by the cylinder count in cycle orders. Weights are products of the paired residual powers. |

The residual subtracts the ensemble mean at each angular frequency. It includes cycle variation and timing errors as well as turbulence. Zero energy or fewer than three cycles give zero residual coherence. Finite samples introduce positive bias. Compare passes with similar cycle counts. For uneven firing, the nominal rate captures only one of the possible modulation frequencies. A microphone envelope score and these dry statistics measure different quantities.

## Validation discipline

Choose the engine geometry, load, speed, microphone placement and weather independently of the sound being evaluated. The default pass is a synthetic benchmark with independently prescribed RPM and road speed. Use measured conditions for a real test. Freeze inputs and model parameters before listening. Compare raw levels only with calibrated microphone data. Report errors in order frequencies, timing, spectral balance and level changes. Keep recordings outside Rugir.

The earlier RR recording informed an experimental sound profile and microphone setup. That comparison cannot validate the model independently. Those overrides have been removed. Use fresh recordings for blind evaluation. The live renderer still uses approximate source weights, empirical flow noise, simplified thermal and combustion models and estimated geometry. Agreement with one clip cannot establish physical accuracy.

## Tuning

The optional [live profiles](../examples/live) correspond to the dashboard presets. They are read at launch, outside the audio loop. Missing or invalid profiles fall back to generic settings. A custom engine slot uses the generic profile. The values are illustrative tuning choices. No changes to the v2 JSON contract are needed.

| Setting | Unit and range | Effect |
| --- | --- | --- |
| long_mm | 140–700 mm | Low-speed effective runner length |
| short_mm | 100 mm up to long_mm | High-speed effective length |
| switch_rpm | 1500–12000 RPM | Center of a 500 RPM transition |
| induction | 0–2 | Intake and turbulence gain |
| mechanical | 0–2 | Cylinder, valve-seat and cam-drive vibration gain |
| body_hz | 60–250 Hz | Dominant chassis resonance |
| cutoff_hz | 400–4000 Hz | Interior exhaust low-pass cutoff |
| rasp | 0–2 | High-frequency panel excitation |

## Playback checks on Windows

Build from the repository root and start `./rugir.exe live m3`. Use a low monitor volume.

1. Select cockpit and automatic, start a recording, then accelerate through second. Move the gearbox fader to zero. The master should lose the gearbox sound while the dry gearbox recording continues.
2. Select tunnel, garage and trackside. Reset faders with **Home**. Switch engines during the pass and check the dashboard for empty queues.
3. Stop with **R**, start again and close the dashboard. Both take directories should have eight equal-length stereo float files. Inspect raw peaks before creating listening copies. Stems may be silent when the source is inactive.
4. Compare the default backend with `$env:RUGIR_WINMM=1` and remove that variable afterward. Compare queue depth and underruns at the same volume. On WASAPI set `RUGIR_BUFFER_MS` before starting each trial.

The live path approximates engine and acoustic behavior for interactive use. Use the offline coupled commands for thermodynamic telemetry and conservation checks.
