"""Compare the approved v1 CLI with the integration build, then perturb v2 inertia."""
import argparse
import csv
from hashlib import sha256
import json
from pathlib import Path
import subprocess
from tempfile import TemporaryDirectory
import numpy as np
from scipy.io import wavfile

ROOT = Path(__file__).resolve().parents[1]


def render(binary, engine, scenario, path):
    proc = subprocess.run([binary, "render-f32", engine, scenario, path],
                          check=True, text=True, stdout=subprocess.PIPE)
    return json.loads(proc.stdout)


def compare(first, second):
    for ext in ("", ".exhaust.wav", ".intake.wav", ".mechanical.wav"):
        a, b = [Path(str(p)+ext) for p in (first, second)]
        fs, x = wavfile.read(a)
        rate, y = wavfile.read(b)
        assert x.shape == y.shape and len(x) == 249600 and fs == rate == 48000
        assert np.isfinite(x).all() and np.max(abs(x-y)) == 0
        assert a.read_bytes() == b.read_bytes()
        print(a.name, sha256(a.read_bytes()).hexdigest())
    with open(str(first)+".telemetry.csv") as f, open(str(second)+".telemetry.csv") as g:
        old, new = csv.DictReader(f), csv.DictReader(g)
        assert set(old.fieldnames) <= set(new.fieldnames)
        count = 0
        for a, b in zip(old, new, strict=True):
            assert all(a[key] == b[key] for key in a)
            count += 1
        assert count == 520
        print(count, "identical rows across", len(old.fieldnames), "columns")
    assert Path(str(first)+".json").read_bytes() == Path(str(second)+".json").read_bytes()


def inertia(tmp):
    config = ROOT / "examples/v2"
    engine = json.loads((config/"v12.json").read_text())
    control = json.loads((config/"neutral.json").read_text())
    control.update(duration_s=.30, timeline=[
        dict(time_s=t, rpm=6000, throttle=0, load_nm=0, fuel_cut=False) for t in (0, .30)])
    scenario = tmp/"coast.json"
    scenario.write_text(json.dumps(control))
    decels = []
    for j in (.15, .19):
        engine["crankshaft"]["inertia_kg_m2"] = j
        spec = tmp/f"engine-{j}.json"
        spec.write_text(json.dumps(engine))
        path = tmp/f"coast-{j}.wav"
        metrics = render(ROOT/"rugir", spec, scenario, path)
        assert metrics["limited_steps"] == 0
        with open(str(path)+".telemetry.csv") as f:
            rows = list(csv.DictReader(f))
        assert all(r["limiter"] == "false" for r in rows)
        # Both runs are fully in overrun by 100 ms, well above resume RPM.
        segment = [r for r in rows if .099 <= float(r["time_s"]) < .30]
        assert len(segment) == 21
        assert all(r["dfco"] == "true" and float(r["rpm"]) > 1650 for r in segment)
        assert len({r["fuel_kg"] for r in segment}) == 1
        a, b = segment[0], segment[-1]
        rate = (float(a["rpm"])-float(b["rpm"]))/(float(b["time_s"])-float(a["time_s"]))
        print(j, a["rpm"], b["rpm"], rate, "RPM/s deceleration")
        decels.append(rate)
    assert 0 < decels[1] < decels[0]
    # Friction and pumping torque depend on RPM. Allow 10% torque change.
    assert abs(.19*decels[1]/(.15*decels[0])-1) < .1


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--legacy", type=Path, required=True, help="fresh be4e065 executable")
    args = parser.parse_args()
    with TemporaryDirectory() as d:
        tmp = Path(d)
        for profile in ("inline-four-baseline", "v8-full"):
            engine = ROOT / f"examples/engines/{profile}.json"
            scenario = ROOT / "examples/scenarios/baseline-rev.json"
            a, b = tmp/(profile+".wav"), tmp/"new.wav"
            render(args.legacy.resolve(), engine, scenario, a)
            render(ROOT/"rugir", engine, scenario, b)
            compare(a, b)
        inertia(tmp)


if __name__ == "__main__":
    main()
