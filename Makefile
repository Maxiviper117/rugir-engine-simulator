.DEFAULT_GOAL := help

PYTHON ?= python
BLOOD ?= blood
VERIFY_PYTHON ?= uv run --no-project --with-requirements scripts/requirements.txt python
SCENARIO ?= neutral
PASS ?= examples/live/flyby.json

ifeq ($(OS),Windows_NT)
CLI := rugir.exe
else
CLI := rugir
endif

CORE := package.blood $(wildcard src/*.blood src/*/*.blood src/*/*/*.blood native/*.c native/*.h)
DASH := $(wildcard dashboard/src/*.blood dashboard/src/*.h) dashboard/package.blood dashboard/package.lock scripts/build_dashboard.py

# Resolve the same preset names for live playback, validation and rendering.
# Keep the original argument intact for paths containing spaces.
alias_m3 := s54
alias_gtr := p60
alias_lfa := v10
PRESET = $(or $(alias_$(ENGINE)),$(ENGINE))
ENGINE_FILE = $(if $(filter %.json,$(ENGINE)),$(ENGINE),examples/v2/$(PRESET).json)
LIVE_ENGINE = $(if $(filter lfa,$(ENGINE)),lfa,$(ENGINE_FILE))
RUN_FILE = $(if $(filter %.json,$(SCENARIO)),$(SCENARIO),examples/v2/$(SCENARIO).json)

.PHONY: help build cli ui run live validate render flyby check test lint verify verify-full clean
help:
	@echo Rugir - GNU Make targets
	@echo   make build        Release CLI and, on Windows, Blood dashboard
	@echo   make cli          Release CLI only
	@echo   make ui           Build the Windows Blood dashboard
	@echo   make run          Launch the Blood dashboard, ENGINE=v12
	@echo   make live         Launch the original Windows dashboard, ENGINE=v12
	@echo   make validate     Check ENGINE=v12 with SCENARIO=neutral
	@echo   make render       Float WAV and stems, OUT=results/render.wav
	@echo   make flyby        Controlled ENGINE=s1000rr pass, OUT=results/flyby.wav
	@echo   make check        Blood type check
	@echo   make test         Blood unit tests, optional TEST_FLAGS=--release
	@echo   make lint         Blood lint
	@echo   make verify       Check, test, lint, build CLI and verify baseline
	@echo   make verify-full  Also check contact physics and coupled drives
	@echo   make clean        Remove built executables only
	@echo Engines: i4 v6 v8 lfa v12 m3 gtr mt10 gallardo s1000r s1000rr s1e2 or a v2 JSON path

build: cli
cli: $(CLI)
$(CLI): $(CORE)
	$(BLOOD) build --release --opt 3 -o $@

run live validate render: ENGINE ?= v12
flyby: ENGINE ?= s1000rr
render: OUT ?= results/render.wav
flyby: OUT ?= results/flyby.wav

ifeq ($(OS),Windows_NT)
build: ui
ui: rugir-ui.exe
rugir-ui.exe: $(CORE) $(DASH)
	$(PYTHON) scripts/build_dashboard.py

run: ui
	@$(PYTHON) -c "import subprocess,sys; subprocess.Popen(sys.argv[1:])" ./rugir-ui.exe "$(ENGINE)"

live: cli
	./$(CLI) live "$(LIVE_ENGINE)" $(LIVE_FLAGS)
else
run ui live:
	$(error The dashboards require Windows. Use make cli, make render or make flyby)
endif

validate: cli
	./$(CLI) validate "$(ENGINE_FILE)" "$(RUN_FILE)"

render flyby: cli
	@$(PYTHON) -c "import pathlib,sys; pathlib.Path(sys.argv[1]).parent.mkdir(parents=True,exist_ok=True)" "$(OUT)"
	./$(CLI) $(if $(filter flyby,$@),flyby "$(LIVE_ENGINE)" "$(PASS)",render-f32 "$(ENGINE_FILE)" "$(RUN_FILE)") "$(OUT)"

check:
	$(BLOOD) check
test:
	$(BLOOD) test $(TEST_FLAGS)
lint:
	$(BLOOD) lint
verify: check test lint cli
	$(VERIFY_PYTHON) scripts/verify.py --binary ./$(CLI)
verify-full: verify
	$(VERIFY_PYTHON) scripts/check_contact.py
	$(VERIFY_PYTHON) scripts/verify_coupled.py --full

clean:
	@$(PYTHON) -c "from pathlib import Path; [Path(p).unlink(missing_ok=True) for p in ('$(CLI)', 'rugir-ui.exe')]"
