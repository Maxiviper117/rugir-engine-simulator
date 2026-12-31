# Live audio

## Signal path

The Windows host sends controls to Blood every 480 stereo frames. Blood preallocates each engine and renders at 48 kHz. Changing engines crossfades both the processed outputs and the seven stereo stem pairs.

1. **Cylinder pressure and exhaust.** A one-degree table uses slider-crank volume, a polytropic exponent of 1.32 and the configured Wiebe burn to separate motored compression from the pressure added by heat release. Per-cycle charge and timing scatter vary the forces and blowdown. The torque curve advances the car. The alternating part of pressure times volume change perturbs crank angle, so the indicated idle can stay near 950 RPM (1,300 on the MT-10) while firing intervals fluctuate.
2. **Heat and overrun.** A load-dependent heat state changes propagation delays in the independent exhaust paths. When the wheels drive the engine above 2,350 RPM with the throttle closed, fuel tapers to zero over 360 ms. Each cylinder takes its next charge at the start of its cycle. Reopening the throttle, dropping below 1,650 RPM, pressing the clutch or selecting neutral restores fuel over up to 85 ms. Air pumped through the exhaust follows mean piston speed during the cut. Free revs and the hard rev limiter remain independent of overrun. Residual film, oxygen and heat gate a short afterfire pulse in the firing cylinder’s own bank. These are reduced-order estimates, with no claim of chemical or temperature calibration.
3. **Induction.** A throttle orifice fills the plenum against four-stroke air demand. Intake valve area excites one delayed reflection per port. Effective lengths shorten around the profile switch point. The plenum resonance depends on volume and throttle diameter. This live approximation is independent of the offline runner bench.
4. **Chassis.** Two rotational masses, clutch capacity, elastic windup, differential lash, tyre compliance and grip determine road speed and slip. Clutch work drives vibration. The GTR mesh follows shaft speed, and the crown wheel follows the driven tyres. Automatic shifts account for shaft speed when the tyres slip. On the MT-10, clutchless upshifts interrupt torque and combustion for 60 ms while the throttle follows the rider. Downshifts briefly open the throttle toward the new gear's target RPM and restore charge within 12 ms of the blip. The simulated gearbox transmits no torque for the first 12 ms going up or 45 ms going down. Torque changes excite frame and gearbox resonances on the gearbox stem. These timings are estimates.
5. **Listening position.** Cockpit resonances and filtered stereo exhaust approximate the interior. The MT-10 rider view emphasizes the low intake pulse, reduces the midrange around 240 Hz and softens the rear exhaust. A low-pass filter on the speed-dependent road signal approximates helmet buffeting. Lower the Road fader to reduce it. Engine and exhaust views emphasize near-field sources. Tunnel mode blends early wall reflections with a four-path feedback network. The early delays change slightly with distance driven. Short all-pass filters scatter each return, and longer paths absorb more treble. Garage mode uses two shorter, fixed reflections. Trackside places a fixed listener 5 m outside the near straight of a 1.5 km oval. A moving fractional delay gives a Doppler shift and pans the car past the listener. The environment fader blends the trackside sound with the direct signal.
6. **Output.** A 12 Hz DC blocker precedes a stereo-linked peak limiter with a 0.94 sample ceiling and a 65 ms release. Only the nonlinear output stage runs at 2× with linear interpolation and a three-tap decimation filter. Metering uses a 24-band mono filter bank and stereo peak and RMS envelopes. Queue depth excludes downstream device latency. An underrun means a previously running queue was observed empty.

## Driving the oval

Press **B** until **Trackside** is selected. Select automatic shifting with **A** and hold **W**. The orange dot follows the car and the green line marks the listener at the start/finish line. The car begins 48 m before its first crossing. A lap counts after each full 1.5 km beyond that crossing.

Two 450 m straights join two 300 m semicircular turns, each about 95.5 m in radius. Speed determines distance along the circuit. The bends affect sound and position only, with no steering or cornering speed limit. The car passes left to right on the near straight and returns right to left on the far side. Distance attenuation is gentler at long range to keep the car audible. Changing engines preserves lap position and the delayed signal. Selecting another space pauses oval progress until you return.

## Tuning

The optional [live profiles](../examples/live) correspond to the dashboard presets. They are read at launch, outside the audio loop. Missing or invalid profiles fall back to generic settings. A custom engine slot uses the generic profile. The values are illustrative tuning choices. No changes to the v2 JSON contract are needed.

| Setting | Unit and range | Effect |
| --- | --- | --- |
| long_mm | 140–700 mm | Low-speed effective runner length |
| short_mm | 100 mm up to long_mm | High-speed effective length |
| switch_rpm | 1500–12000 RPM | Center of a 500 RPM transition |
| induction | 0–2 | Intake and turbulence gain |
| mechanical | 0–2 | Valve-seat vibration gain |
| body_hz | 60–250 Hz | Dominant chassis resonance |
| cutoff_hz | 400–4000 Hz | Interior exhaust low-pass cutoff |
| rasp | 0–2 | High-frequency panel excitation |

## Playback checks on Windows

Build from the repository root and start `./rugir.exe live gtr`. Use a low monitor volume.

1. Select cockpit and automatic, start a recording, then accelerate through second. Move the gearbox fader to zero. The master should lose the whine while the dry gearbox recording continues.
2. Select tunnel, garage and trackside. Reset faders with **Home**. Switch engines during the pass and check the dashboard for empty queues.
3. Stop with **R**, start again and close the dashboard. Both take directories should have eight equal-length stereo float files. Inspect raw peaks before creating listening copies. Stems may be silent when the source is inactive.
4. Compare the default backend with `$env:RUGIR_WINMM=1` and remove that variable afterward. Compare queue depth and underruns at the same volume. On WASAPI set `RUGIR_BUFFER_MS` before starting each trial.

The live path approximates engine and acoustic behavior for interactive use. Use the offline coupled commands for thermodynamic telemetry and conservation checks.
