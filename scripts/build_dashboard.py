"""Build the optional Windows dashboard with the locked Blood UI sources."""
from pathlib import Path
import os
import re
import shutil
import subprocess
import tempfile

root = Path(__file__).resolve().parents[1]
app = root / "dashboard"
cache = Path(os.environ["LOCALAPPDATA"]) / "blood/cache/v1/pkgs"


def find_editbin():
    tool = shutil.which("editbin")
    if tool:
        return tool
    vswhere = Path(os.environ["ProgramFiles(x86)"]) / "Microsoft Visual Studio/Installer/vswhere.exe"
    if vswhere.is_file():
        matches = subprocess.check_output([
            vswhere, "-products", "*", "-find",
            r"VC\Tools\MSVC\*\bin\Hostx64\x64\editbin.exe",
        ], text=True).splitlines()
        if matches:
            return matches[0]
    raise SystemExit("Install Visual Studio C++ Build Tools or add editbin.exe to PATH.")


editbin = find_editbin()
subprocess.run(["blood", "pkg", "fetch"], cwd=app, check=True)
# Blood 0.0.27 rejects Visual Studio SDK headers during external FFI linking.
# Compile the verified first-party sources as temporary workspace members.
with tempfile.TemporaryDirectory(prefix="rugir-ui-") as tmp:
    work = Path(tmp)
    for name, digest in re.findall(r'name: "([\w.]+)"[^}]*?hash: "blake3:([a-f0-9]{64})"', (app / "package.lock").read_text()):
        shutil.copytree(cache / digest, work / "pkg" / name)
    stage = work / "app"
    shutil.copytree(root / "native", stage / "native")
    shutil.copytree(root / "coupled", stage / "coupled")
    for path in root.glob("*.blood"):
        if path.name not in ("main.blood", "package.blood"):
            shutil.copy(path, stage)
    shutil.copy(app / "src/spectrogram.blood", stage / "coupled")
    # Test the DSP before adding the UI workspace and its upstream test dependencies.
    shutil.copy(root / "package.blood", stage)
    shutil.copy(root / "main.blood", stage)
    subprocess.run(["blood", "test", "-k", "spectrogram"], cwd=stage, check=True)
    (work / "workspace.blood").write_text('Workspace { members: ["app", "pkg/*"] }')
    shutil.copy(app / "src/main.blood", stage)
    for header in (app / "src").glob("*.h"):
        shutil.copy(header, stage / "native")
    manifest = (root / "package.blood").read_text()
    manifest = manifest.replace('libs: [', 'libs: ["comctl32", ')
    manifest = manifest.replace('src: "."', 'src: "."\n    deps: [Dep { name: "ui", allow_ffi: true }, Dep { name: "ui.tokens" }]')
    manifest = manifest.replace('symbols: [', 'symbols: ["rugir_dash_*", ')
    manifest = manifest.replace('common: Link {', 'common: Link { c_flags: ["-DRUGIR_BLOOD_UI"],')
    (stage / "package.blood").write_text(manifest)
    exe = work / "rugir-ui.exe"
    subprocess.run(["blood", "build", "--release", "--opt", "3", "-o", exe], cwd=stage, check=True)
    # Keep Blood's startup entry point and opt out of console allocation.
    subprocess.run([editbin, "/NOLOGO", "/SUBSYSTEM:WINDOWS", exe], check=True)
    shutil.copyfile(exe, root / exe.name)
    print(f"Built {root / exe.name}")
