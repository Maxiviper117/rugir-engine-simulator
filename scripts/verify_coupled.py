"""End-to-end contract, transport and physics checks for the native v2 CLI."""
import argparse
import csv
import json
import subprocess
from pathlib import Path
from tempfile import TemporaryDirectory

import jsonschema
import numpy as np
from scipy.io import wavfile

ROOT = Path(__file__).resolve().parents[1]
CONFIG = ROOT / "examples/v2"
ENGINES = {"i4": 194.675187, "v6": 284.486535, "v8": 434.415546, "v12": 481.427624}


def example(name):
    return CONFIG / (name + ".json")


def load(path):
    return json.loads(path.read_text())


def run(*args, expected=0):
    p = subprocess.run([ROOT / "rugir", *args], capture_output=True, text=True)
    assert p.returncode == expected, (args, p.returncode, p.stderr)


def contracts(tmp):
    validators = []
    for kind, names in [("engine", ENGINES), ("scenario", ("6500", "neutral", "third", "baseline-rev"))]:
        schema = load(ROOT / f"schemas/{kind}-v2.schema.json")
        jsonschema.Draft202012Validator.check_schema(schema)
        check = jsonschema.Draft202012Validator(schema)
        validators.append(check)
        for name in names:
            check.validate(load(example(name)))
    for name in ENGINES:
        for case in ("6500", "neutral", "third", "baseline-rev"):
            run("validate", example(name), example(case))
    bad = tmp / "bad.json"
    # Both versions must enforce mode participation before rendering.
    for version, engine, scenario in [
        ("", ROOT/"examples/engines/v8-full.json", ROOT/"examples/scenarios/baseline-rev.json"),
        ("-v2", example("v12"), example("neutral")),
    ]:
        schema = load(ROOT/f"schemas/engine{version}.schema.json")
        for unknown in (False, True):
            invalid = load(engine)
            if unknown:
                invalid["mechanical"]["unknown"] = True
            else:
                invalid["mechanical"]["modes"][0]["weights"] = [1.0]
            assert not jsonschema.Draft202012Validator(schema).is_valid(invalid)
            bad.write_text(json.dumps(invalid))
            run("validate", bad, scenario, expected=2)
    for index, key, val in [
        (0, "combustion.air_fuel_ratio", 14.7), (0, "turbo", {}),
        (0, "mechanical.restitution", .4), (0, "mechanical.stiffness_n_m", -1),
        (0, "schema_version", 1), (0, "intake.divided", True),
        (1, "overall_ratio", .01), (1, "plate_tau_s", 0),
        (1, "overrun", 1), (1, "exhaust_solver", "waveguide"),
    ]:
        pair = [example("v12"), example("third")]
        data = load(pair[index])
        obj = data
        *parents, leaf = key.split(".")
        for parent in parents:
            obj = obj[parent]
        obj[leaf] = val
        assert not validators[index].is_valid(data)
        bad.write_text(json.dumps(data))
        pair[index] = bad
        run("validate", *pair, expected=1 if key == "overrun" else 2)
    bad.write_text(example("v12").read_text().replace('"bore_mm":', '"bore_mm":85,"bore_mm":'))
    run("validate", bad, example("neutral"), expected=2)
    for patch in [dict(overall_ratio=6), dict(dfco_resume_rpm=2300)]:
        bad.write_text(json.dumps({**load(example("6500")), **patch}))
        run("validate", example("v12"), bad, expected=2)
    run("validate", example("v12"), ROOT / "examples/scenarios/baseline-rev.json", expected=2)
    run("validate", ROOT / "examples/engines/v8-full.json", example("6500"), expected=2)


def transport(tmp):
    path = tmp / "duct.csv"
    run("intake-bench", path)
    rows = np.genfromtxt(path, names=True, delimiter=",")
    assert len(rows) == 40 and rows["min_pa"].min() > 0
    for key, tol in [("mass_error", 1e-12), ("product_error", 1e-12), ("energy_error", 1e-8)]:
        assert rows[key].max() < tol
    assert rows[rows["case"] == 2]["delta_pa"].max() < 1e-6
    assert rows[rows["case"] == 4]["delta_pa"].max() < .1
    for direction in (0, 1):
        losses = rows[rows["case"] == direction]["loss650_db"]
        np.testing.assert_allclose(losses, [7.228, 3.705, 1.582, 1.902, 3.357, .806, .150, .184], atol=.002)


def inspect(path, case):
    m = load(Path(str(path)+".json"))
    s = load(example(case))
    assert m["frames"] == round(48000*s["duration_s"])
    assert m["limited_steps"] == m["clipped_samples"] == 0
    assert m["gas_max_mass_error_kg"] < 1e-12 and m["gas_max_energy_error_j"] < 1e-7
    assert m["max_mass_balance_error_kg"] < 1e-15 and m["gas_max_cfl"] <= .65
    assert m["min_cylinder_pa"] > 0 and 2200 < m["peak_temp_k"] < 3200
    assert abs(m["heat_j"]/m["fuel_kg"] - 37292157.43302601) < .01
    def read(stem):
        rate, data = wavfile.read(str(path)+stem)
        assert rate == 48000 and data.dtype == np.float32 and len(data) == m["frames"]
        assert np.isfinite(data).all() and 0 < np.max(abs(data)) < 1
        return data
    x = read("")
    assert x.shape == (m["frames"], 2)
    summed = read(".exhaust.wav") + (read(".intake.wav")+read(".mechanical.wav"))[:, None]
    np.testing.assert_allclose(x, summed, atol=3e-9)
    return m


def drive(path, case):
    m = inspect(path, case)
    with open(str(path)+".telemetry.csv") as f:
        rows = list(csv.DictReader(f))
    def vals(key):
        return np.array([float(r[key]) for r in rows])
    limited = np.array([r["limiter"] == "true" for r in rows])
    cut = np.array([r["dfco"] == "true" for r in rows])
    assert cut.any() and np.ptp(vals("fuel_kg")[cut][3:]) < 1e-10
    assert np.max(abs(vals("pedal") - vals("throttle"))) > .01
    assert np.all((vals("throttle") >= 0) & (vals("throttle") <= 1))
    if case == "neutral":
        assert limited.any() and not cut[-1] and np.max(abs(vals("speed_m_s"))) == 0
        assert vals("fuel_kg")[-1] > vals("fuel_kg")[cut][-1]
        expected = [8534.949606, 1441.327056, 60.181999]
    else:
        assert not limited.any() and cut[-1]
        rolling = vals("rpm")*np.pi/30*.321/6.222
        np.testing.assert_allclose(vals("speed_m_s"), rolling, atol=.002)
        assert vals("speed_m_s")[-1] < vals("speed_m_s").max()
        expected = [8268.831947, 7820.005145, 365.361341]
    np.testing.assert_allclose([m["max_rpm"], m["final_rpm"], m["mean_indicated_torque_nm"]],
                               expected, atol=.002, rtol=0)


def pcm_controls(tmp):
    control = load(example("6500"))
    control["duration_s"] = .1
    control["timeline"][-1]["time_s"] = .1
    scenario = tmp / "pcm.json"
    for point in control["timeline"]:
        point["fuel_cut"] = True
    scenario.write_text(json.dumps(control))
    path = tmp / "motored.wav"
    run("render", example("i4"), scenario, path)
    m = load(Path(str(path)+".json"))
    assert m["fuel_kg"] == m["heat_j"] == m["combustion_events"] == 0
    assert m["mean_indicated_torque_nm"] < 0
    rate, data = wavfile.read(path)
    assert rate == 48000 and data.shape == (4800, 2) and data.dtype == np.int16
    for point in control["timeline"]:
        point["fuel_cut"] = False
    control["output_gain"] = 10
    scenario.write_text(json.dumps(control))
    refused = tmp / "refused.wav"
    run("render", example("i4"), scenario, refused, expected=4)
    assert not refused.exists()


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--full", action="store_true", help="also run both long dynamic scenarios")
    args = parser.parse_args()
    with TemporaryDirectory() as directory:
        tmp = Path(directory)
        contracts(tmp)
        transport(tmp)
        pcm_controls(tmp)
        for name, torque in ENGINES.items():
            path = tmp / (name+".wav")
            run("render-f32", example(name), example("6500"), path)
            m = inspect(path, "6500")
            assert m["combustion_events"] == 13*int(name[1:])
            assert abs(m["mean_indicated_torque_nm"]-torque) < .001
        assert abs(m["peak_temp_k"]-2707.149608) < .01
        repeat = tmp / "repeat.wav"
        run("render-f32", example("v12"), example("6500"), repeat)
        assert path.read_bytes() == repeat.read_bytes()
        config = tmp / "control.json"
        control = load(example("v12"))
        control["mechanical"]["contact"] = "fractional"
        config.write_text(json.dumps(control))
        run("render-f32", config, example("6500"), repeat)
        assert path.read_bytes() != repeat.read_bytes()
        for stem in [".exhaust.wav", ".intake.wav", ".telemetry.csv"]:
            assert Path(str(path)+stem).read_bytes() == Path(str(repeat)+stem).read_bytes()
        if args.full:
            for case in ["neutral", "third"]:
                run("render-f32", example("v12"), example(case), path)
                drive(path, case)
        print("PASS coupled profiles, negative contracts, transport, physics, stems, determinism",
              "and dynamic drives" if args.full else "(use --full for drives)")


if __name__ == "__main__":
    main()
