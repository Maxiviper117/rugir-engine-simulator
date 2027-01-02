# S 1000 RR trackside and low-frequency validation

**Research date** — 2027-01-01. Initial pass studies began at 10:53, the band report was saved at 13:18 and the intake follow-up at 13:42.

## Why a low stripe can be misleading

A four-stroke cycle spans two crank revolutions. At 12,000 RPM its frequency is 100 Hz, while an evenly firing four-cylinder engine produces 400 firing events per second. The low stripe and the airy noise isolated at 1,007–16,384 Hz are separate observations.

The table compares the earlier baseline with the subsequent acoustic boundary work. Dry measurements used unmastered live stems at full load and fixed speed. The recorded dashboard image involved changing gears and throttle, so the comparison only tests the steady operating points.

| RPM | Intake change in the 64–128 Hz band (dB) |
|---|---|
| 8000 | −18.0 |
| 9445 | −18.3 |
| 11000 | −18.9 |
| 12000 | −19.6 |
| 13000 | −20.0 |
| 14000 | −20.6 |

The baseline 100 Hz intake component has peak amplitude 0.02275 at 12000 RPM. Its RMS accounts for about 97% of the intake power in the band. This is the 720° order. Dry exhaust, structure and intake can interfere in the final mix. Do not add stem RMS values.

## Independent trackside check

One S 1000 RR recording was used for validation only. The simulated pass assumes 13770 RPM, 293 km/h and a 5 m offset. Recording geometry, microphone response and operating conditions are uncertain. Windows extend from 470 to 170 ms before and 230 to 830 ms after the crossing. Reference crossing times are 8.72 s for the video and 3.5 s for the render.

| Receiver metric | Previous | Updated | Recording |
|---|---|---|---|
| H2 relative to H1, approach (dB) | +4.25 | −10.70 | −14.71 |
| H2 relative to H1, departure (dB) | −3.79 | −12.06 | −11.76 |
| H3 relative to H1, approach (dB) | −16.84 | −27.90 | −21.78 |
| H3 relative to H1, departure (dB) | −22.11 | −22.65 | −3.34 |
| 4–8 kHz modulation, approach | 0.043 | 0.045 | 0.137 |
| 4–8 kHz modulation, departure | 0.111 | 0.078 | 0.260 |

Harmonic levels use Hann-weighted stereo power in ±42 Hz filtered bands around multiples of 602 Hz on approach and 371 Hz on departure. These can include unrelated sounds. Modulation is the normalized first circular moment of analytic treble power against tracked firing phase, averaged between ears. Local power normalization uses a 961-sample window. These comparisons use a single recording. The third harmonic on departure remained weak, as did treble modulation in both directions.

## Later intake follow-up

The follow-up used the S 1000 RR trackside recording for validation after implementation. The simulator assumed 13,770 RPM, 293 km/h and a 5 m offset. Recording speed, geometry and microphone response are uncertain. The measured second harmonic relative to the fundamental moved from −10.7 to −13.6 dB on approach (recording −14.7 dB), and from −12.1 to −1.4 dB on departure (recording −11.8 dB). The third harmonic remains low on departure. These measurements cover the entire mix, including interference between sources. They do not establish an idle noise target. No physical parameters were fitted to them.

The filter pore size and surface area, neck length, eddy coherence, and equivalent cubic airbox geometry are shared estimates. Absolute sound pressure and individual engine filter construction are uncalibrated.

The approach improved again while the departure regressed. An experiment that preserves each source's phase at both ears could distinguish interference from a change in source strength. The [intake report](2027-01-01-intake.md) covers the idle benefit separately.
