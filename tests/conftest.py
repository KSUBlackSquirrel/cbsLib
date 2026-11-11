"""Shared helpers and fixtures for the test suite. Run everything with:

    uv run tests/run_all.py

Tests that need a tool (make, the PROS CLI, a compiler) skip when it isn't
installed, and fail instead when the CI environment variable is set.

Each test works on its own copy of what it needs. Slow setup (building the
template zips, creating a PROS project per template) happens once per run and
is copied into each test's own folder.
"""

import json
import os
import re
import shutil
import subprocess
import zipfile
from pathlib import Path

import pytest

REPO = Path(__file__).resolve().parent.parent

SHORT_NAMES = {
    "cbs": "command-based-scheduler",
    "cbsm": "command-based-scheduler-minimum",
    "cbsw": "command-based-scheduler-watchdog",
}
TEMPLATE_NAMES = sorted([*SHORT_NAMES, *SHORT_NAMES.values()])

# Version the upgrade tests move projects to - higher than any real release
UPGRADE_VERSION = "999.0.0"

DEMO_MAIN_CPP = '#include "main.h"\nvoid initialize() { pros::lcd::set_text(1, "Hello PROS User!"); }\n'


def pytest_configure(config):
    config.addinivalue_line("markers", "slow: installs templates into fresh PROS projects")


def require(*tools):
    """Skip the test when a tool isn't installed (fail in CI, where everything has to run)."""
    for tool in tools:
        if shutil.which(tool) is None:
            message = f"{tool} is not installed"
            if os.environ.get("CI"):
                pytest.fail(message)
            pytest.skip(message)


def run(args, cwd=REPO, check=True, env=None):
    """Run a command, returning the CompletedProcess; raises with its output when check fails."""
    result = subprocess.run(
        [str(a) for a in args], cwd=cwd, env=env, capture_output=True, text=True, encoding="utf-8", errors="replace"
    )
    if check and result.returncode != 0:
        raise AssertionError(
            f"{' '.join(map(str, args))} exited {result.returncode}\n{result.stdout}\n{result.stderr}"
        )
    return result


def makefile_var(name):
    """A NAME:=value variable from the repo Makefile."""
    match = re.search(rf"^{name}:=(.*)$", (REPO / "Makefile").read_text(), re.MULTILINE)
    assert match, f"{name} isn't set in the Makefile"
    return match.group(1).strip()


def template_state(zip_path):
    """The template.pros contents of a template zip."""
    with zipfile.ZipFile(zip_path) as z:
        return json.loads(z.read("template.pros"))["py/state"]


def normalize(paths):
    """Template file lists use the build machine's path separator."""
    return sorted(p.replace("\\", "/") for p in paths)


def copy_repo_files(destination, *paths):
    """Copy repo files into destination, keeping their relative paths."""
    for path in paths:
        target = destination / path
        target.parent.mkdir(parents=True, exist_ok=True)
        shutil.copy2(REPO / path, target)


def kernel_version():
    """The PROS kernel version this repo's project.pros records."""
    templates = json.loads((REPO / "project.pros").read_text())["py/state"]["templates"]
    kernel = templates["kernel"]
    return kernel.get("py/state", kernel)["version"]


def pros(*args, expect):
    """Run a PROS CLI command. pros exits 0 on errors, so `expect` (a path that
    the command creates) is what shows it worked."""
    result = run(["pros", *args])
    if not Path(expect).exists():
        raise AssertionError(f"pros {' '.join(map(str, args))} didn't create {expect}\n{result.stdout}\n{result.stderr}")
    return result


@pytest.fixture(scope="session")
def version():
    return makefile_var("VERSION")


@pytest.fixture(scope="session")
def templates(tmp_path_factory, version):
    """Every template zip built by "make template", by template name."""
    require("make", "pros")
    out = tmp_path_factory.mktemp("templates")
    result = run(["make", "template", f"CBS_OUT={out.as_posix()}"])
    zips = {p.name.split("@")[0]: p for p in out.glob("*.zip")}
    if sorted(zips) != TEMPLATE_NAMES:
        raise AssertionError(f"make template built {sorted(zips)}\n{result.stdout}\n{result.stderr}")
    return zips


@pytest.fixture(scope="session")
def fetched(templates, version):
    """The templates added to the PROS cache; removed again when the run ends."""
    for zip_path in templates.values():
        run(["pros", "c", "fetch", zip_path])
    yield templates
    for name in templates:
        run(["pros", "c", "purge-template", f"{name}@{version}", "--force"], check=False)
        run(["pros", "c", "purge-template", f"{name}@{UPGRADE_VERSION}", "--force"], check=False)


@pytest.fixture(scope="session")
def pristine(fetched, version, tmp_path_factory):
    """pristine(template, patched) -> a PROS project with the template installed.

    Built once per run; tests copy it with the `project` fixture instead of
    changing it.
    """
    require("arm-none-eabi-g++")
    cache = {}

    def make(template, patched):
        key = (template, patched)
        if key not in cache:
            folder = tmp_path_factory.mktemp(f"{template}-{'patched' if patched else 'installed'}") / "project"
            if patched:
                shutil.copytree(make(template, False), folder)
                run(["make", "cbs-patch"], cwd=folder)
            else:
                pros("c", "new-project", folder, "v5", kernel_version(), "--no-default-libs",
                     expect=folder / "project.pros")
                pros("c", "apply", f"{template}@{version}", "--project", folder,
                     expect=folder / "src/robot.cpp")
            cache[key] = folder
        return cache[key]

    return make


@pytest.fixture
def project(pristine, tmp_path):
    """project(template, patched=True) -> this test's own copy of an installed PROS project."""

    def make(template, patched=True):
        folder = tmp_path / "project"
        shutil.copytree(pristine(template, patched), folder)
        return folder

    return make


@pytest.fixture
def skeleton(tmp_path):
    """A folder with only what the generator and cbs-patch use: the .mk, the
    scripts, the library templates, the framework main.cpp/main.h copies,
    PROS's demo main.cpp/main.h, and the starter robot.cpp."""
    require("sh")
    copy_repo_files(
        tmp_path,
        "firmware/command-based-scheduler.mk",
        "firmware/command-based-scheduler/new.sh",
        "firmware/command-based-scheduler/patch.sh",
        "include/command-based-scheduler/templates/template_subsystem.h",
        "include/command-based-scheduler/templates/template_command.h",
        "src/robot.cpp",
    )
    shutil.copy2(REPO / "src/main.cpp", tmp_path / "firmware/command-based-scheduler/main.cpp")
    shutil.copy2(REPO / "include/main.h", tmp_path / "firmware/command-based-scheduler/main.h")
    (tmp_path / "src/main.cpp").write_text(DEMO_MAIN_CPP)
    (tmp_path / "include/main.h").write_text("// PROS default main.h\n")
    return tmp_path
