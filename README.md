# Rugir

**Physics-driven combustion engine sound synthesis, written in Blood.**

Rugir ("to roar" in Portuguese) is an experimental engine simulator. It synthesizes sound from engine geometry, combustion, gas flow and mechanical vibration using physics and conventional DSP only. The CLI accepts detailed JSON engine and driving scenarios and exports audio stems alongside numerical telemetry.

> Research prototype: not a calibrated engine-design or dyno tool. Physical fidelity and perceptual realism are work in progress. The high-resolution models currently run offline, not in real time.

See the [source map](docs/layout.md) for the CLI, solver, live audio and dashboard entry points.

## Make shortcuts

From the repository root, run `make help` to list the targets. GNU Make, Blood and Python 3 are required for the full workflow. The Windows dashboard also needs the [UI build tools](#optional-blood-ui-dashboard).

```powershell
make build
make run ENGINE=s1000rr
make live ENGINE=gtr
make validate ENGINE=i4 SCENARIO=baseline-rev
make render ENGINE=v12 SCENARIO=neutral OUT=results/neutral.wav
make flyby
make verify
```

- **Build and run** â€” `make build` builds the release CLI and, on Windows, the Blood dashboard. Use `make cli` or `make ui` for one executable. `make run` opens the Blood dashboard and returns to the terminal. `make live` runs the original dashboard. Both rebuild changed sources first and default to the V12. Close the relevant app before rebuilding it.
- **Render** â€” `make render` writes a float WAV, stems and telemetry. The default is `results/render.wav`. `ENGINE` and `SCENARIO` accept preset names or JSON paths. Output directories are created automatically.
- **Flyby** â€” `make flyby` writes the S 1000 RR pass to `results/flyby.wav`. For another engine, use a pass file with RPM below its limit, e.g. `make flyby ENGINE=mt10 PASS=my-pass.json OUT=results/mt10.wav`.
- **Test** â€” Run `make check`, `make test`, `make test TEST_FLAGS=--release` or `make lint` individually. `make verify` runs checks, tests, lint, the release CLI build and baseline verification. `make verify-full` adds contact and coupled driving tests. Verification uses `uv` to load development dependencies. With [the dependencies](scripts/requirements.txt) installed, use `make verify VERIFY_PYTHON=python`.
- **Clean** â€” `make clean` removes the built executables and keeps recordings and render results.

## Live engines on Windows

The F50-inspired V12 starts with straight pipes. Configure the catalyst, silencer, moving bypass and steel wall thickness per engine in [exhaust.json](examples/live/exhaust.json). See [live exhaust layout](docs/live-audio.md#live-exhaust-layout) for the defaults and how to restore the silenced V12.

From the repository root in PowerShell, build once and launch the dashboard.

```powershell
blood build --release --opt 3 -o rugir.exe
.\rugir.exe live
```

The resizable Windows dashboard opens with the driver controls, mixer and dyno side by side when they fit. Maximize it or drag a corner to scale the instruments. In the compact layout, **D** switches the right panel between mixer and dyno. In the wide layout, **D** clears the plot. The bottom buttons in the wide layout work with the mouse as well as the keyboard.

### Optional Blood UI dashboard

Double-click `rugir-ui.exe` for the experimental Windows dashboard. It opens without a console and starts on the V12. Choose a preset from **Engine library** or launch a specific one from PowerShell.

```powershell
python scripts/build_dashboard.py
.\rugir-ui.exe mt10
```

The build uses Blood 0.0.27, Python and Visual Studio C++ Build Tools with `editbin.exe`. The script fetches the packages pinned in `dashboard/package.lock` and stages a temporary Blood workspace to compile the Windows UI. The original `rugir.exe` build stays independent.

Press **A** and hold **W** to drive. Switch between **Dyno**, **Mixer** and **Flyby** on the right. The plot collects torque and power as you accelerate. **Clear** resets it. Mixer buttons adjust each stem in 10% steps. **R** records the master and stems under `results` beside the executable. **Esc** exits.

This version has a 1200 Ã— 716 layout and supports the twelve built-in engines. Use the original dashboard for crossover mode, the oval map and the scrolling crank-order display.

### Live spectrogram

Press **F2** or click **Spectrogram** in the Blood dashboard to open a separate resizable window. The newest sound enters at the right. The plot shows ten seconds of the stereo master before monitor volume, so you can turn the volume down and still see the engine harmonics.

- Move the pointer over the plot to read frequency and time. The vertical scale is logarithmic from 32 Hz to 16,384 Hz.
- **Drag vertically** across the plot to hear only that frequency range. The green lines mark the band and the header shows both edges in Hz. For example, drag from 64 to 128 Hz to listen for low rumble. Drag again to select a different range.
- **Right-click** to restore the full mix. Closing the window also clears isolation. The plot, meters and recordings always use the full mix.
- Click without dragging to freeze the plot while the engine keeps running. You can still select a band on the frozen plot to monitor live audio. Click again to start a fresh history.
- Press **F2** again or close the spectrogram window to keep driving without the plot. **Esc** closes the focused window.

The analyzer uses a 4,096-sample Hann window at 48 kHz with a new column every 20 ms. It combines power from the two channels so opposite-phase signals remain visible. The color scale spans âˆ’90 to 0 dBFS. If drawing falls behind, the analyzer can skip samples to keep playback running.

### Starting, tuning and listening

Live mode starts warm in neutral. For a cold pull, press **J** while stationary in neutral, wait for the starter to catch, press **A** and hold **W**. To hear the same engine from outside as you move around it, press **U**. All twelve presets keep wind off.

| Key | Control |
| --- | --- |
| I | Switch ignition off or restart, stationary in neutral |
| J | Coast to a stop and crank cold, stationary in neutral |
| Z | Hold with throttle in neutral or with the clutch held in first for the launch limiter. Release the clutch to launch. |
| P | Toggle earlier exhaust bypass opening and more spark retard on lift |
| F | Toggle a persistent ignition fault on the first cylinder in firing order |
| H | With the dyno visible in neutral, toggle RPM hold at the current speed (at least 1,800 RPM on the presets) |
| Page Up / Page Down | Adjust dyno brake by 5 percentage points or hold target by 250 RPM |
| Comma / period | With the dyno visible, retard or advance spark by 1Â° within Â±10Â° |
| X | Open or close the window in cockpit view |
| O | Open or close the bonnet for a closer engine sound outside |
| T | Toggle reflections from a roadside barrier and passing buildings |
| U | Toggle a moving listener circling the car every nine seconds |

**Dyno pull.** Stay in manual neutral. Press **H**, raise the target with **Page Up**, then hold **W**. The brake absorbs excess torque. It cannot raise RPM with the throttle closed. Shift into gear or hide the dyno to release the brake. **Home** resets faders and clears the plot. **P**, **F** and spark trim belong to the selected preset.

The plot samples estimated crank torque (Nm) and mechanical horsepower against RPM. The pressure trace spans 720Â° for the first cylinder, starting at compression BDC. Adjacent bars show recent peak cylinder pressures in array order. The scrolling spectrum tracks harmonics of crank rotation from 1Ã— at the bottom to 12Ã— at the top. MAP is estimated plenum pressure in kPa. EGT and AFR are model estimates. A zero AFR display means fuel cut or engine off. Readings include transients and drivetrain load, so use steady pulls for comparisons.

### Switch engines while driving

Click **Engine library** in the Blood dashboard. Filter by **Cars** or **Motorcycles**, or choose **All** to see all twelve engines. Click a card to switch and return to driving. **Back** or **Esc** returns without switching. The active engine is marked in the library.

The original Windows dashboard uses clickable engine tabs. Both dashboards start on the V12 by default. Engine selection has no keyboard shortcuts.

Switches preserve road speed, held controls and volume. If the current gear would exceed the incoming redline, Rugir moves up to a suitable gear or selects neutral if none fits. The sound crossfades for 70 ms. When you make several selections quickly, the latest choice takes effect after the current fade. With `--crossover`, only two-bank engines use the balance pipe.

Rugir loads the presets from `examples/v2` at launch. Restart after editing their JSON. A directly loaded `v10.json` appears as **File** in the original Windows dashboard with the standard drivetrain, so you can compare it with **LFA**.

### Flybys with custom engines

Both dashboards and the flyby renderer accept a valid v2 engine JSON. In the Blood dashboard, pass the file at launch. Relative paths start in the executable directory. The extra card in **Engine library > All** lets you return to the custom engine after trying another preset.

```powershell
.\rugir-ui.exe C:\Engines\my-engine.json
.\rugir.exe flyby C:\Engines\my-engine.json C:\Engines\pass.json my-pass.wav
```

Copy [flyby.json](examples/live/flyby.json) to create the pass file and set `rpm` within your engine's range. The same propagation model handles 1 to 16 cylinders and 1 to 4 occupied exhaust banks. Custom files use the standard drivetrain and a front-mounted engine by default. You can [specify acoustic geometry](docs/live-audio.md#source-profiles) independently of the drivetrain.

### BMW S 1000 RR flyby

Open **Engine library > Motorcycles > BMW S 1000 RR** or start `./rugir-ui.exe s1000rr`. Choose **Flyby** and click **Run flyby**. Use **F2** to watch the spectrogram. The 6.5 s measurement pauses normal driving, holds full load with a fixed mixer and returns to your previous scene. Click **Run flyby** again to repeat. For normal driving choose **Trackside** instead.

To reproduce a pass from a fresh engine state and export the stereo 48 kHz float master, run the following from the repository root.

```powershell
./rugir.exe flyby examples/v2/s1000rr.json examples/live/flyby.json rr.wav
```

Use any valid v2 engine file or `lfa`. Lower `rpm` in a copy of the [pass settings](examples/live/flyby.json) to stay within its redline. The CLI rejects out-of-range values. The dashboard caps RPM at the selected engine's limit. See [trackside acoustics](docs/live-audio.md#controlled-flybys) for controls and assumptions.

The RR is a separate preset based on [BMW's 2019 specifications, section 8](https://www.press.bmwgroup.com/canada/article/attachment/T0286678EN/418057#page=33). It uses the 999 cc geometry, 13.3 compression ratio and six-speed ratios. The torque curve interpolates around 113 Nm at 10,500 RPM and 152 kW at 13,500 RPM. Cam timing, runner lengths, exhaust, acoustic gains and directivity are estimates. The recording's exact model year and modifications are unknown.

### BMW S 1000 R comparison

Launch `./rugir-ui.exe s1000r` or select the S 1000 R under **Motorcycles**. **F2** opens the spectrogram. Compare the evenly spaced 180Â° pulses with the MT-10. Quickshift starts off for the BMW. **K** enables the simulated assist.

[Fraunhofer IBP report B-AK 4/2022, Figure 26a, printed page 50](https://www.ibp.fraunhofer.de/content/dam/ibp/ibp-neu/de/dokumente/publikationen/ak/berichtsteil-laute-fahrzeuge.pdf#page=51) shows a stock-exhaust S 1000 R with panniers accelerating in first gear. The middle panel is the near-exhaust measurement. For a repeatable offline comparison, use the exhaust stem from this run.

```powershell
./rugir.exe render-f32 examples/v2/s1000r.json examples/v2/s1000r-first.json results/s1000r-first.wav
```

The scenario covers about 11.4â€“20.6 s on the report clock. It prescribes engine speed from the approximate plotted road speed, a nominal 0.3204 m rear tyre radius and the 1.652 Ã— 2.647 Ã— 2.647 first-gear reduction. It assumes no slip, full throttle followed by a lift near 107 km/h, and fuel cut on overrun. The prescribed run bypasses vehicle dynamics. Live mode uses the simulated drivetrain and can follow a different speed trace.

The [BMW specification sheet, section 8](https://www.press.bmwgroup.com/hungary/article/attachment/T0153426HU/245771#page=16) matches the reference's 118 kW rating. It supplies the 80 Ã— 49.7 mm geometry, 12.0 compression ratio, valve diameters, gearbox ratios, tyre size and torque and power anchors. The single 96 mm equivalent throttle represents four 48 mm bodies. Valve timing, rod length, redline, pipe geometry, damping, rider mass and the rest of the torque curve are estimates. The near-exhaust distance is 0.5 m. Rugir does not model pannier reflections or calibrated microphone SPL.

### Audi Sport quattro S1 E2

Choose **Engine library > Cars > Audi Sport quattro S1 E2** or run `make run ENGINE=s1e2`. Press **A** and hold **W** to accelerate. Watch absolute manifold pressure (MAP) rise above atmospheric pressure as the turbo spools. Use `make flyby ENGINE=s1e2 OUT=results/s1e2.wav` for a controlled pass. The original dashboard accepts `./rugir.exe live s1e2`.

The [1985 Group B engine](examples/v2/s1e2.json) fires 1–2–4–5–3 at 144° intervals into one collector. The [technical specifications](https://pildid.audiclub.ee/s-audid/Teised_mudelid/SQ/Audi%20Sport%20Quattro%20S1%20%281985%29%20-%20Racing%20Cars.pdf) inform the 79.51 × 85 mm bore and stroke, 144 mm rods, 7.5:1 compression, 20 valves, K27 dimensions and six-speed ratios. The preset uses a 32:7 final drive and one equivalent axle with four-wheel grip. [Audi's quattro history](https://www.audi-mediacenter.com/en/40-years-of-quattro-the-all-conquering-technology-from-audi-12598/download) lists a 1,090 kg rally car.

Live playback and flybys use the [shaft energy model](src/coupled/intake/boost.blood). Exhaust flow drives the turbine and the compressor supplies the throttle. Rotor speed sets blade-pass frequency. The charge model assumes effective intercooling. The 8,200 RPM limit, 150 kPa gauge boost ceiling, turbine flow area, rotor inertia, valve timing and pipe geometry are estimates. Water injection and dedicated rally anti-lag are omitted. This preset has no measured power calibration. The offline v2 `render-f32` path uses the unboosted engine geometry.

### Lamborghini Gallardo 5.0 preset

Select **Gallardo** or launch with `./rugir.exe live gallardo`. Tap **A** and hold **W** for an automatic pull. Switch to the LFA V10 and back to the Gallardo to compare them at the same road speed.

The [original Gallardo](https://www.lamborghiniregistry.com/registries/models/lamborghini-gallardo-473/gallardo-388) uses 18Â° offset crankpins in a 90Â° V10. The [4,961 cc preset](examples/v2/gallardo.json) fires every 72Â° in the order 1â€“6â€“5â€“10â€“2â€“7â€“3â€“8â€“4â€“9. Each bank feeds its own collector. The live torque curve reaches 510 Nm at 4,500 RPM and about 368 kW at 7,800 RPM.

The [2004 road test](https://www.caranddriver.com/reviews/a15133329/lamborghini-gallardo-road-test-driving-impression-page-1/) informs the 1,000 RPM idle, 8,100 RPM limit and 1,615 kg mass. The [six gear ratios and 3.82 final drive](https://www.lambocars.com/gallardo-5-0-specs-performance) drive a single equivalent axle with all four tyres contributing grip. The [intake runner switch at 4,600 RPM](examples/live/gallardo.json), valve timing, pipe dimensions, inertia and cabin response are estimates.

### Yamaha MT-10 preset

Click **MT-10** or launch directly with `./rugir.exe live mt10`. Press **C** to switch between the exhaust outside and the stronger intake at the rider's ears. Tap **A** and hold **W** for a six-speed pull.

For a manual quickshift, tap **E** to engage first, hold **W** and tap **E** again without lifting. Release **W** and tap **Q** to hear the rev-matching blip. **QS UP** and **QS DOWN** appear briefly on the dashboard. Automatic mode uses the same assist. Hold **Shift** to operate the clutch yourself.

The assist follows the [MT-10 owner's manual](https://www.yamahacity.com.au/pub/4a02c700/editor-uploaded-file/B5Y-28199-21%20MT10.pdf#page=21) thresholds of 20 km/h and 2,100 RPM for upshifts or 2,000 RPM for downshifts. Slower changes and neutral use the existing clutch controls. Over-rev protection still blocks unsafe downshifts.

The [CP4](examples/v2/mt10.json) fires at 0Â°, 270Â°, 450Â° and 540Â° in each 720Â° cycle. The [uneven firing intervals](https://cdn2.yamaha-motor.eu/prod/product-assets/2020/MT10/Factsheets/2020-MT10_sr-Latn-RS.pdf#page=3) give the four pulses their distinctive rhythm as they travel down separate headers into one collector. Compare it with the evenly spaced inline-four on **1** at idle.

The 2022-inspired preset uses [Yamaha's engine and transmission specifications](https://www.yamaha-motor.co.jp/mc/lineup/mt-10/spec.html) and an estimated torque curve through 112 Nm at 9,000 RPM and 122 kW at 11,500 RPM. The simulation assumes a 75 kg rider, a 1,300 RPM idle and a 12,000 RPM limit. Valve timing, pipe dimensions, inertia and [intake tuning](examples/live/mt10.json) are estimates.

### BMW E46 M3 preset

Select the E46 M3 while driving or start directly from the repository root.

```powershell
.\rugir.exe live m3
```

The [S54 engine file](examples/v2/s54.json) models a naturally aspirated 3.2 L inline-six with an 8,000 RPM limit. The firing order is 1â€“5â€“3â€“6â€“2â€“4 at 120Â° intervals. The two exhaust groups represent cylinders 1â€“3 and 4â€“6 on a single inline engine. Selecting this preset or launching the unmodified S54 file activates the six-speed M3 gearing and a 3.62 final drive.

The geometry and firing order follow [BMW's E46 M training manual](https://bmwtechinfo.bmwgroup.com/tech_training_manual/ST041%20E46%20M%20Complete%20Vehicle.pdf). The live model uses [BMW's gearbox ratios](https://www.press.bmwgroup.com/usa/article/attachment/T0022127EN_US/41385#page=3) and approximates the [European M3 torque curve](https://www.bmw-m.com/en/topics/magazine-article-pool/bmw-m3-e46-portraet.html) with a 365 Nm peak. Pipe dimensions, valve timing, inertia, tyre radius and acoustic tuning are estimates.

### BMW M3 GTR race preset

Select the M3 GTR while driving. To launch directly, run

```powershell
.\rugir.exe live gtr
```

Press **C** for the cockpit mix. Tap **E** to engage first, hold **W**, then shift around 7,500 RPM. Lift off in gear to hear the change in gearbox tone as torque reverses. Press **N** while moving to hear the selected gear fade away while the differential keeps turning.

The [P60 preset](examples/v2/p60.json) uses the [94 Ã— 72 mm geometry and race power figures described by BMW](https://newsroom.bmwgroup.com/americas/bmw-na-50th-anniversary--50-stories-for-50-years--chapter-28-sibling-rivalry-bmw-na-battles-bmw-motorsport-for-the-2001-alms-title/). It models a [flat-plane V8](https://www.press.bmwgroup.com/usa/article/attachment/T0451411EN_US/634278#page=4) with alternating banks and one firing every 90Â°. The 8,200 RPM limiter, cylinder labels, valve and exhaust details, vehicle mass, six gear pairs and 3.90 final drive are simulation choices.

The live GTR uses the same tooth counts for drive ratios and straight-cut whine. Gearbox output revolutions per second times the selected driven gear's tooth count gives the tooth contact frequency. Shaft rotation modulates the tone, and a second gear pair adds harmonics tied to input speed. Torque sets the volume and changes the tone between acceleration and engine braking.

A modeled 39-tooth crown wheel and 10-tooth pinion give the differential a pitch tied to road speed. When the clutch takes up load after a shift or torque changes direction, a short burst excites two transmission case resonances. The gear geometry, shift timing and acoustic response are estimates. All sounds are synthesized in real time without recordings.

### Lexus LFA preset

For the Lexus LFA-inspired V10, launch from the repository root with

```powershell
.\rugir.exe live lfa
```

This preset loads [v10.json](examples/v2/v10.json) with the LFA's six transmission ratios, counter gear, final drive and 1,480 kg vehicle mass. Its 4.8 L V10 has an 88 mm bore, 79 mm stroke, 12:1 compression and a 9,000 RPM redline. Try shifting around 8,500 RPM. A simplified torque curve peaks at 480 Nm at 6,800 RPM. A traction limit controls wheel torque at launch.

The [Lexus specifications](https://media.lexus.co.uk/lexus-lfa/) and [sound design notes](https://prensa.lexusauto.es/wp-content/uploads/2009/10/Dossier%20Lexus_LFA%20ingles.pdf#page=10) inform the preset. Each bank has five equal-length primaries. The live model opens the exhaust bypass and blends in a secondary intake resonance around 3,000 RPM. It retains separate bank outputs. The real car's shared silencer and three outlets are approximated. Cylinder IDs label alternating 72-degree firing events. Pipe dimensions, cam timing, effective tyre radius, inertia and acoustic gains are estimates.

The v2 file works independently with the existing CLI. For example, `./rugir validate examples/v2/v10.json examples/v2/6500.json` checks an offline scenario. Passing the engine file directly to `live` uses the standard chassis and audio settings. Use `live lfa` for the matching drivetrain and intake tuning.

### Mixer and playback

Drag the seven level controls or press **Home** to restore unity. Levels follow engine changes. The 24-band mono spectrum, stereo peak and RMS measure the master before monitor volume. **Queue** estimates audio buffered by the app in milliseconds. **Underruns** counts observed empty queues during playback. Increase `RUGIR_BUFFER_MS` before starting the app if that count rises.

### Recording a drive

Press **R** or click **Record master + stems** to start and stop a take. The app writes a new directory under `results/live-*` with eight synchronized 48 kHz stereo float32 WAVs. Closing the window also finishes the take. For a quick test, run `./rugir.exe live gtr`, tap **A**, **C** and **R**, then hold **W**. Tap **B** to enter the tunnel, lift off and stop with **R**.

- `master.wav` captures the processed stereo mix before monitor volume. Even at 0% monitor volume, the recording and meters stay active.
- `exhaust.wav`, `intake.wav`, `mechanical.wav`, `gearbox.wav`, `differential.wav` and `road.wav` are dry, pre-fader sources. Their float peaks can exceed Â±1. Lower import gain before integer conversion or playback. All presets omit wind noise. Road carries tyre slip and, on the GTR, driveline vibration. The GTR also has straight-cut mesh and differential tones.
- `environment.wav` contains the stereo effect return before its fader. A dry open road can produce a silent return. Summing these stems will differ from the master because microphone filters, faders, distance, DC removal and linked limiting affect the master.

Allow about 184 MB per minute. A separate writer drains a bounded queue. An I/O error or a full queue stops recording and shows an error while playback continues. Check free space and restart the app after an error. Long takes stop automatically near the WAV size limit (about three hours).

See [live audio design and checks](docs/live-audio.md) for the simulation assumptions, profile settings and a repeatable drive.

### Keyboard controls

Press **A** or click **Manual** or **Automatic** to switch modes while driving. The setting stays with you across engine changes.

Press **K** to switch the quickshifter on or off for the selected engine. Rugir remembers each setting for the session. It starts on for the MT-10 and off for the cars. You can use it in manual or automatic mode. Hold **W** through an upshift or lift and tap **Q** for a downshift blip. An assisted shift varies with RPM, transmitted torque and the gap between ratios. Hold **Shift** to bypass the assist.

**Manual** is the default. Start in neutral. Tap **E** for first gear, hold **W** and tap **E** again around 7,500 RPM. You can keep the throttle held through each shift. The clutch works automatically unless you hold **Shift**. Hold **Space** to stop and tap **N** to free-rev again.

In **Automatic**, hold **W** to launch and accelerate. Light throttle shifts earlier, full throttle shifts near 94% of redline, and slowing down brings you back through the gears. **Q** and **E** override automatic shifts for one second. Hold **Shift** to take over the clutch. **N** holds neutral for free-revving until you tap **E** to resume driving.

Press **C** or click **Exterior** or **Cockpit** on a car. The MT-10 uses **Rider** for its onboard view. Exterior is the default and emphasizes stereo exhaust and intake. Cockpit filters the exhaust and adds cabin and body resonances. In the GTR it also brings the gearbox and differential forward. The mix fades over 60 ms and follows you across engine changes.

Click **ENG+EXH** or press **V** four times from Exterior for an equal blend of the engine bay and stereo exhaust microphones. Lower **Exhaust** for more engine detail, or lower **Intake** and **Mechanical** to bring the exhaust forward. **Home** resets the faders.

Use the **Rugir Live** window with a Windows playback device that supports 48 kHz stereo. Volume starts at 100%. The terminal stays occupied until the window closes.

| Key | Action |
| --- | --- |
| Hold W or Up | Full throttle |
| Hold S | Light throttle (16%) |
| R | Start or finish a master and stems recording |
| Home | Reset all seven faders |
| A | Toggle manual or automatic shifting |
| K | Toggle quickshifter for this engine |
| E / Q | Shift up / down one gear |
| Hold Shift | Press the clutch pedal to free-rev in gear. Release to re-engage drive. |
| N | Select neutral |
| C | Switch between exterior and cockpit sound |
| V | Cycle Exterior, Cockpit/Rider, Engine, Exhaust and ENG+EXH |
| B | Cycle open road, tunnel, garage and Trackside. Trackside loops around a 1.5 km oval at your driving speed. |
| Space or Down | Brake, overriding the throttle |
| Release the keys or switch windows | Lift off and coast in gear, or return to idle in neutral |
| âˆ’ / + | Adjust playback volume in 5% steps |
| Esc | Close the dashboard and stop audio |

The default chassis uses the overall ratios from [the F50 ownerâ€™s manual, section 1.8](https://s7abe6bda7f063e33.jimcontent.com/download/version/1669887570/module/13251492249/name/Ferrari%20F50%20Owner%27s%20Manual.pdf#page=17). The level-road model uses the vehicle settings from `examples/v2/third.json` as defaults for direct engine-file launches. It accounts for wheel inertia, grip, rolling resistance, drag and engine braking. The dashboard shows speed in km/h and estimated positive engine load as a percentage of available torque. Load affects cylinder pulses, intake sound and the exhaust bypass.

For a manual launch, hold **Shift**, tap **E** for first, raise RPM with **W**, then release **Shift**. While moving, hold **Shift** to coast, change gears with **Q** or **E** and match revs yourself. The dashboard shows **CLUTCH IN** while the pedal is down. Releasing it restores clutch capacity over 80 ms in the GTR or 130 ms in the other cars.

With the automatic clutch, shifts at speed take about 0.16 seconds in the GTR and 0.26 seconds in the other cars. The engine briefly lifts on an upshift and blips on a downshift. A downshift that would exceed redline flashes **SHIFT BLOCKED** and leaves the current gear engaged. From neutral at speed, **E** picks the lowest gear that fits below redline. The simulator models forward motion only.

Hold **W** in neutral or stay in a manual gear to hear the live rev limiter. When **LIMITER** lights up, Rugir starts skipping individual firings. At `redline_rpm` it cuts all new charges. As RPM falls, a few cylinders resume firing before full power returns at `redline_rpm` minus `crankshaft.limiter_hysteresis_rpm`. Skipped cylinders still compress and pump air. The bounce rate depends on crank inertia, friction and load. This is a shared simulation of limiter behavior, with no factory ECU calibration.

Live mode integrates individual combustion pressure against crank leverage. An angle-based filter feeds this work back into the flywheel, calibrated by each preset's torque envelope. Cutting a cylinder changes both the exhaust and the acceleration. Idle targets are 950 RPM, 1,000 on the Gallardo, 1,200 on the Audi and 1,300 on the motorcycles. The cold governor settles as the engine warms. Dynamic valve timing, port filling, spark maps, idle behavior and hardware resonances are illustrative estimates.

The live model estimates separate throttle volumes on the M3, GTR, LFA and MT-10. It models cam drive slack, piston reversal, bearing loads, mount motion, clutch chatter, gear mesh and torque reversals. The GTR retains its dedicated straight-cut transmission. The observer uses front, mid and rear placements, with the generic V8 as an example of a rear engine. These positions and the moving listener paths are approximations.

Blood renders the simulation and instruments in real time and generates stereo audio in 10 ms blocks. The Windows host uses event-driven shared WASAPI with float32 stereo and a 30 ms target queue. Set `$env:RUGIR_BUFFER_MS=40` before launch to tune buffering from 20 to 120 ms in 10 ms steps. A device that cannot open this stream falls back to WinMM (16-bit, up to 80 ms). Set `$env:RUGIR_WINMM=1` to force the fallback and remove that variable to restore automatic selection.

Each bank has separate collectors, silencer, bypass valve and acoustic delays. [Live secondary headers](examples/live/collectors.json) optionally group primaries into branches before the final collector. Group IDs are zero-based, consecutive and ordered like the engine's cylinder array. Each group must stay inside one bank. Set `secondary_mm` and `diameter_mm` for the branch pipes, or omit a preset for a direct collector such as the Gallardo's five-into-one per bank. Restart after editing. Returning pressure during valve overlap affects the next charge. Filtering approximates catalyst and port losses. High-amplitude waves incur extra dissipation. The two virtual microphones hear both outlets with different travel times and levels. Intake and mechanical sound are shared. Adjust each bank's `microphone_distance_m` and `pan` in the v2 engine JSON to change the stereo image. The bypass responds to throttle and RPM. Its timing and the resonances are approximations tuned by ear.

For comparison, append `--crossover` to the live command on two-bank engines. This enables a simplified low-frequency balance pipe between banks. Omit it to keep the V12 exhausts independent.

Live mode takes a v2 engine file only. It skips the offline thermodynamic and finite-volume gas solvers, so expect differences in sound and RPM response. Use the offline commands below for scenario playback, driving loads, WAV stems and telemetry.

## Offline quick start

Install [Blood v0.0.23](https://github.com/anomalyco/blood/releases/tag/v0.0.23) and a compatible native compiler (Clang was used for the Linux development build). From the repository root:

```sh
blood check
blood test
blood lint
blood build --release --opt 3 -o rugir

mkdir -p results
./rugir validate examples/v2/v12.json examples/v2/third.json
./rugir render-f32 examples/v2/v12.json examples/v2/6500.json results/steady.wav
./rugir render-f32 examples/v2/v12.json examples/v2/neutral.json results/neutral.wav
./rugir render-f32 examples/v2/v12.json examples/v2/third.json results/third.wav
./rugir render-f32 examples/v2/i4.json examples/v2/baseline-rev.json results/i4-v2.wav
./rugir render-f32 examples/v2/v8.json examples/v2/baseline-rev.json results/v8-v2.wav
```

**Version 2 is the coupled, naturally aspirated baseline.** The 0.24 s steady run is the quickest V12 check. The 2.6 s neutral and 8 s third-gear examples integrate shaft speed from cylinder work. Expect minutes of CPU time for a pull. Use the same scenario files with `i4.json`, `v6.json`, `v8.json` or `v12.json` in `examples/v2`. Choose road and pedal settings suitable for the engine.

Use the [v2 engine](schemas/engine-v2.schema.json) and [v2 scenario](schemas/scenario-v2.schema.json) contracts together. The [coupled model notes](docs/coupled.md) cover migration, control timing, raw metrics and limits. Only the shared intake volume is active. The improved runner transport has an isolated benchmark. The divided-plenum termination failed its reflection check. The high structural tone remains unresolved.

## Legacy v1 replay

The original fixtures and golden checks are preserved. Run these after building above.

```sh
./rugir validate examples/engines/inline-four-baseline.json examples/scenarios/baseline-rev.json
./rugir render-f32 examples/engines/inline-four-baseline.json examples/scenarios/baseline-rev.json results/i4.wav
./rugir render-f32 examples/engines/v8-full.json examples/scenarios/baseline-rev.json results/v8.wav
```

These runs use identical 5.2 s controls with a blip, ramp, fuel-cut lift and reapplication. The inline four assumes an 87 mm bore, 84 mm stroke and 1-3-4-2 firing order. The cross-plane V8 has two exhaust banks. The 1,800â€“6,120 RPM timeline is prescribed. The geometry and controls are illustrative.

Keep seed 2026, RK2, 50 mm cells, 350 ms warmup and 2Ã— oversampling at 48 kHz to reproduce the baseline. The fixed gain of 0.003 leaves headroom. For a listening copy, the reference used 30 ms cosine edge fades and constant gain to âˆ’26 LUFS per stereo clip. Keep the raw render for measurements.

The complete model is computationally expensive. For a quicker smoke test, use the linear waveguide with the supplied baseline configuration:

```sh
./rugir render-f32 examples/engines/v8-crossplane.json examples/scenarios/steady-2000.json results/quick.wav
```

The project was developed and tested on Linux. A Windows or macOS build has not yet been verified. If your Blood installation requires an explicit compiler, set `BLOOD_CC` to its executable.

## CLI

| Command | Purpose |
| --- | --- |
| `rugir validate ENGINE.json SCENARIO.json` | Validate inputs without simulating. |
| `rugir render ENGINE.json SCENARIO.json OUT.wav` | Render PCM16; refuse output that would clip. |
| `rugir render-f32 ENGINE.json SCENARIO.json OUT.wav` | Render IEEE float32 at fixed gain, preserving values beyond unity. |
| `rugir intake-bench OUT.csv` | Check isolated first-order and MUSCL-Hancock runner transport. |
| `rugir wave-bench OUT.csv` | Run the known-wave numerical accuracy benchmark. |

Each render writes a stereo mix, stereo exhaust stem, mono intake and mechanical stems, 100 Hz telemetry CSV, and JSON metrics. Output names are derived from the WAV path (for example `v8.wav.exhaust.wav`). Each file is atomically written; a collection of output files is not a single atomic transaction. Float output is not automatically normalized; reduce monitoring gain before playback.

## Legacy v1 configuration

The JSON contracts are documented in [engine schema](schemas/engine.schema.json) and [scenario schema](schemas/scenario.schema.json). Every declared property is required and the native parser rejects missing, unknown or duplicate keys. Runtime checks also validate cross-references, mode shapes, geometry and stability limits.

Engine configurations include:

- Bore, stroke, rod length, compression ratio, firing phase (720Â° cycle) and exhaust bank topology.
- Valve timing, lift, count and effective flow, intake plenum and two selectable combustion models.
- Primary/tailpipe geometry, taper, collector volume, resonators, wall thermal/friction properties, termination and radiation.
- Approximate turbo shaft dynamics, wastegate and compressor/turbine behavior; crank inertia and friction.
- Configurable structural mode frequencies, damping, participation per cylinder, valve seating mass/clearance and microphone distance.

Scenarios define a timeline of RPM, throttle, fuel cut and opposing load; sample rate, solver selection, mesh resolution, oversampling, deterministic seed and mix levels. Prescribed RPM is useful for labeled data generation; dynamic RPM integrates crankshaft energy. The example configurations are constructed engineering approximations, not manufacturer-certified data.

### Simulation modes

| Mode | Description |
| --- | --- |
| `waveguide` | Fast linear traveling-wave approximation. |
| `gasdynamics` | Baseline HLLC finite-volume solver with MC slope reconstruction and forward Euler time stepping. |
| `gasdynamics-rk2` | Conservative, stage-coupled second-order time integration. |
| `gasdynamics-weno` | WENO-Z reconstruction with SSPRK3 transport, variable-area ducts and checked mass/energy balances. |

Advanced modes include a causal approximate open-pipe radiation load, Darcy-Weisbach friction and convective heat transfer, volume-flow monopole radiation, flow-dependent Strouhal turbulence and pressure-driven structural modes. The full coupled engine is not uniformly third-order because external cylinder/valve sources are held over outer steps. Fine-resolution modes are intentionally expensive and checked for positivity and CFL stability.

### Legacy exhaust sound path

RK2 and WENO use a parallel acoustic path. Signed exhaust valve flow drives each primary, with seeded fluctuations that follow estimated valve Mach number and effective opening. Waves scatter at shared junctions and reflect from the valves and pipe ends. The radiated volume-flow derivative rolls off near the outlet aperture limit. An 800 Hz complementary crossover combines low frequencies from the gas solver with high frequencies from this duct path. The fluctuating source affects sound only. Gas mass, energy and crank motion still use the original valve discharge.

The acoustic path assumes constant nominal duct temperature and diameter per tube. The gas solver retains its taper and wall models. Broadband energy depends on grid resolution and turbulence assumptions. The test in `scripts/verify.py` checks a known spectrum for regressions, without assigning it a realism score.

## Testing

```sh
blood check
blood test
blood lint
blood build --release --opt 3 -o rugir
python -m pip install -r scripts/requirements.txt
python scripts/verify.py
python scripts/check_contact.py
python scripts/verify_coupled.py --full
```

Python is used for integration checks and reproducible analysis only. The simulator itself is native Blood. The [research notes](docs/research.md) document numerical results, reference comparisons and known gaps.

## Project status

- **Implemented:** deterministic headless rendering, checked JSON, alternative combustion and fluid solvers, fuel cut, dynamic crank, approximate forced induction, stems/telemetry, geometry-dependent gas and acoustic models.
- **Next:** calibrated real-engine validation, improved primary-pressure-to-audio radiation and multi-rate/low-dissipation acoustic propagation, measured valve and plenum boundaries, engine-specific modal measurements and performance optimization.
- **Not claimed:** full 3D CFD, real-time high-fidelity execution, accurate engineering predictions, or validated equivalence to a specific vehicle.

## Acknowledgments

Special thanks to **Ange Yaghi (AngeTheGreat)**, whose [original Engine Simulator](https://github.com/ange-yaghi/engine-sim) and [technical devlogs](https://www.youtube.com/@AngeTheGreat) inspired Rugir and provided a valuable reference for comparison. Rugir is an independent Blood implementation, not an official port or successor. No upstream C++ source, executable, recorded impulse responses, or other audio assets are bundled.

## License

Rugir is open source under the [MIT License](LICENSE), matching the license of the original Engine Simulator. The original copyright and license notice is preserved in [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).
