# Numerical baselines and unresolved boundaries

**Documentation dates** — 2026-12-26 for the initial v1 report (`f1563ee`) and 2026-12-31 for the coupled baseline (`3d51141`). Exact experiment dates are unavailable.

## How much high-frequency content survives transport?

The [v1 numerical report and bibliography](../research.md) compares the same small traveling wave across reconstruction methods. At 16 cells per wavelength after four periods, MC with RK2 retained 74.50% of the amplitude. WENO-Z with SSPRK3 retained 99.99%. At four cells per wavelength even the latter retained only 1.60%.

In the separate 4,000 RPM inline-four study, reducing cell width from 50 to 5 mm while increasing the physics rate raised the 1–8 kHz energy fraction from 0.198% to 0.767%. Indicated torque moved only from 108.530 to 108.562 Nm. Agreement on torque alone leaves substantial acoustic uncertainty. Both space and time resolution changed together.

## Does a runner reflect correctly?

The [coupled baseline](../coupled.md#isolated-intake-transport) records 40 straight-duct cases. At 24 cells and 96 kHz the improved scheme reduced the reported 650 Hz loss from 1.58 to 0.15 dB. The sealed 1.5 L termination returned only 0.053 of the incident amplitude where a lossless reactive load should return unit magnitude.

Keep that bench isolated. Check reflected magnitude, phase and conservation at the compliance before connecting runners. The live airbox approximation and the offline runner experiment use different models.

## Reproduction

Follow the [project quick start](../../README.md) for the matched inline-four and cross-plane V8 renders. Inspect fixed-gain output and individual stems before listening normalization. See the [v2 reference points](../coupled.md#reproduction-and-reference-points) for torque, energy accounting and drive cases.
