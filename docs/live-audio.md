# Live audio

## Signal path

The Windows host sends controls to Blood every 480 stereo frames. Blood preallocates each engine and renders at 48 kHz. Changing engines crossfades both the processed outputs and the seven stereo stem pairs.

1. **Cylinder pressure and exhaust.** A one-degree pressure table separates compression work from heat release. Interpolation preserves fractional ignition timing. Each cylinder retains some variation from its preceding firing. Pressure at exhaust opening, backpressure and the returning primary wave shape the outgoing pulse. The brake torque curve sets mean engine speed. Fluctuating cylinder torque excites a damped crankshaft mode that changes the spacing of firing pulses.
2. **Heat and overrun.** Gas heats and cools faster than the pipe walls. Both change wave travel time and the collector and silencer resonances. Above 2,350 RPM, a closed throttle and back-driven crank taper fuel to zero over 360 ms. Reopening the throttle, dropping below 1,650 RPM, pressing the clutch or selecting neutral restores fuel over up to 85 ms. Pumping loss depends on displacement and speed. On a hot lift, oxygen and residual fuel can produce an initial crackle followed by smaller bursts in the firing cylinder's bank. They stop when the fuel runs out and add no shaft torque.
3. **Induction.** A throttle orifice fills the plenum against four-stroke air demand. Each open valve samples reflected pressure in its runner. This changes the next trapped charge. The intake mix combines local pulses with delayed arrivals at the airbox, using runner length and estimated port spacing. The plenum resonance depends on volume and throttle diameter. This live approximation is independent of the offline runner bench.
4. **Mechanics and shifting.** Pressure loads and valve-seat impacts excite the engine's structural modes. Valve spring motion drives a timing-chain resonance with an estimated sprocket size. The two-mass driveline models clutch slip, shaft windup, lash and tyre grip. Torque changes excite the transmission case. The GTR's mesh follows shaft speed and the crown wheel follows tyre speed.

5. **Listening position.** Cockpit resonances and filtered stereo exhaust approximate the interior. The MT-10 rider view emphasizes the low intake pulse, reduces the midrange around 240 Hz and softens the rear exhaust. All views omit wind noise. The Road fader controls tyre slip and the GTR's driveline vibration. Engine and exhaust views emphasize near-field sources. Tunnel mode blends early wall reflections with a four-path feedback network. The early delays change slightly with distance driven. Short all-pass filters scatter each return, and longer paths absorb more treble. Garage mode uses two shorter, fixed reflections. Trackside places a fixed listener 5 m outside the near straight of a 1.5 km oval. A moving fractional delay gives a Doppler shift and pans the car past the listener. The environment fader blends the trackside sound with the direct signal.
6. **Output.** A 12 Hz DC blocker precedes a stereo-linked peak limiter with a 0.94 sample ceiling and a 65 ms release. Only the nonlinear output stage runs at 2× with linear interpolation and a three-tap decimation filter. Metering uses a 24-band mono filter bank and stereo peak and RMS envelopes. Queue depth excludes downstream device latency. An underrun means a previously running queue was observed empty.

## Quickshifter

Press **K** to toggle the assist per engine. It defaults to on for the MT-10. All other presets and custom files start with normal clutch shifts. The same limits apply in manual and automatic modes. Assist requires at least 20 km/h, 2,100 RPM going up or 2,000 RPM going down, and a change between forward gears. Holding the clutch overrides it.

A larger ratio change or heavier transmitted torque takes longer. Higher RPM shortens the interruption. The model sets the duration once at shift onset. On an upshift the gearbox unloads for the first 20% and the engine restores torque and combustion together over the final 24%. A short-lived charge in the ports strengthens the first exhaust pulses on recovery. On a downshift the gearbox unloads for 60% of the interval and the throttle blips toward the target RPM. Fuel can return within 12 ms during a blip. These timings and the acoustic parameters are estimates.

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
| mechanical | 0–2 | Cylinder, valve-seat and cam-drive vibration gain |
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
