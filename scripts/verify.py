"""Reproducible checks for the native Rugir executable. Run from any directory."""
import argparse
import csv
import json
from pathlib import Path
import subprocess
import tempfile
import numpy as np
from scipy.io import wavfile
from scipy.signal import welch
import jsonschema

ROOT = Path(__file__).resolve().parents[1]

def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--binary", type=Path, default=ROOT / "rugir")
    args = ap.parse_args()
    exe = args.binary.resolve()
    def run(*cmd, rc=0):
        result = subprocess.run([str(exe), *map(str, cmd)], capture_output=True, text=True)
        assert result.returncode == rc, (cmd, result.returncode, result.stdout, result.stderr)
        return result
    engines = ROOT / "examples/engines"
    scenarios = ROOT / "examples/scenarios"
    for kind, path in (("engine", engines), ("scenario", scenarios)):
        schema = json.loads((ROOT / f"schemas/{kind}.schema.json").read_text())
        for item in path.glob("*.json"):
            jsonschema.Draft202012Validator(schema).validate(json.loads(item.read_text()))
    engine = engines / "inline-four-full.json"
    scenario = scenarios / "resolution-coarse.json"
    run("validate", engine, scenario)
    with tempfile.TemporaryDirectory(prefix="rugir-verify-") as tmp:
        tmp = Path(tmp)
        config = json.loads(engine.read_text())
        for mutate in (
            lambda e: e.update(misspelled=True),
            lambda e: e["exhaust_banks"][0].update(jet_model="typo"),
            lambda e: e["cylinders"][0].update(primary_end_diameter_m=0),
            lambda e: e["exhaust_banks"][0].update(pipe_roughness_m=-0.1),
            lambda e: e["mechanical"]["modes"][0].update(weights=[1.0]),
            lambda e: e["exhaust_banks"][0].update(radiation_source="other"),
        ):
            test = json.loads(engine.read_text())
            mutate(test)
            path = tmp / "invalid.json"
            path.write_text(json.dumps(test))
            run("validate", path, scenario, rc=2)
        path = tmp / "duplicate.json"
        path.write_text(engine.read_text().replace('"bore_mm":', '"bore_mm": 86, "bore_mm":', 1))
        run("validate", path, scenario, rc=2)
        wav = tmp / "first.wav"
        other = tmp / "repeat.wav"
        run("render-f32", engine, scenario, wav)
        run("render-f32", engine, scenario, other)
        assert wav.read_bytes() == other.read_bytes()
        metrics = json.loads(Path(str(wav) + ".json").read_text())
        fs, sound = wavfile.read(wav)
        assert fs == 48000 and sound.shape == (metrics["frames"], 2)
        assert np.isfinite(sound).all()
        assert metrics["combustion_events"] == 53, metrics
        assert metrics["limited_steps"] == 0 and metrics["gas_max_mass_error_kg"] < 1e-12
        assert metrics["gas_max_energy_error_j"] < 1e-7
        f, p = welch(sound.mean(axis=1), fs, nperseg=min(8192, len(sound)))
        expected = 4000 * 4 / 120
        assert p[abs(f-expected) < 15].sum() > 0.005 * p.sum()
        # Hold all physics and gain settings fixed. The valve source can
        # change only the exhaust stem and its contribution to the mix.
        config["exhaust_banks"][0]["jet_model"] = "strouhal-blowdown"
        jsonschema.Draft202012Validator(json.loads(
            (ROOT / "schemas/engine.schema.json").read_text())).validate(config)
        candidate = tmp / "blowdown.json"
        candidate.write_text(json.dumps(config))
        enabled = tmp / "enabled.wav"
        audible = tmp / "audible.json"
        controls = json.loads(scenario.read_text())
        controls.update(intake_gain=0.25, mechanical_gain=0.1)
        audible.write_text(json.dumps(controls))
        reference = tmp / "reference.wav"
        run("render-f32", engine, audible, reference)
        run("render-f32", candidate, audible, enabled)
        run("render-f32", candidate, audible, other)
        assert enabled.read_bytes() == other.read_bytes()
        for suffix in (".telemetry.csv", ".intake.wav", ".mechanical.wav"):
            assert Path(str(reference) + suffix).read_bytes() == Path(str(enabled) + suffix).read_bytes()
        changed = wavfile.read(enabled)[1]
        assert np.isfinite(changed).all() and not np.array_equal(wavfile.read(reference)[1], changed)
        updated = json.loads(Path(str(enabled) + ".json").read_text())
        for key in ("combustion_events", "limited_steps", "gas_max_mass_error_kg",
                    "gas_max_energy_error_j", "mean_indicated_torque_nm"):
            assert updated[key] == metrics[key]
        # Float output intentionally exceeds unity at high gain; PCM must refuse
        # before creating files. No silent clipping or normalization.
        over = json.loads(scenario.read_text())
        over.update(output_gain=10)
        over_path = tmp / "over.json"
        over_path.write_text(json.dumps(over))
        target = tmp / "clip.wav"
        run("render", engine, over_path, target, rc=4)
        assert not target.exists()
        bench = tmp / "wave.csv"
        run("wave-bench", bench)
        rows = list(csv.DictReader(bench.open()))
        case = next(r for r in rows if r["scheme"] == "2" and r["cells_per_wavelength"] == "16" and r["cfl"] == "0.15")
        assert case["valid"] == "true"
        assert abs(float(case["gain"])-1) < 0.02
        assert abs(float(case["phase_error_deg"])) < 2
    print("PASS: schemas, invalid inputs, deterministic rendering, firing cadence, conservation, no clipping and wave accuracy")

if __name__ == "__main__":
    main()
