"""Library behavior: tests/host/scheduler_tests.cpp, built with the desktop
compiler against the stand-in PROS headers in tests/host/pros/.

Each C++ TEST is its own test here and runs in its own process. Tests named
aborts* pass when the program stops with a FATAL message on the brain screen.
"""

import os
import re
import shutil

import pytest

from conftest import REPO, require, run

TESTS = re.findall(r"^TEST\((\w+)\)", (REPO / "tests/host/scheduler_tests.cpp").read_text(), re.MULTILINE)


@pytest.fixture(scope="session")
def scheduler_tests(tmp_path_factory):
    require("g++")
    exe = tmp_path_factory.mktemp("host") / ("scheduler_tests.exe" if os.name == "nt" else "scheduler_tests")
    sources = [REPO / "tests/host/scheduler_tests.cpp", REPO / "tests/host/hosttest.cpp",
               *sorted((REPO / "src/command-based-scheduler").glob("*.cpp"))]
    # The compiler's own folder first, so its tools load its own DLLs on Windows
    env = {**os.environ, "PATH": os.path.dirname(shutil.which("g++")) + os.pathsep + os.environ["PATH"]}
    run(["g++", "-std=gnu++23", "-g", "-D_GLIBCXX_DEBUG", "-Wall", "-Wextra", "-Werror", "-Wno-unused-parameter",
         "-iquote", REPO / "tests/host", "-iquote", REPO / "include", *sources, "-o", exe,
         *(["-static"] if os.name == "nt" else [])], env=env)
    return exe


def test_every_test_is_registered(scheduler_tests):
    listed = run([scheduler_tests, "--list"]).stdout.split()
    assert sorted(listed) == sorted(TESTS)


@pytest.mark.parametrize("name", TESTS)
def test_scheduler(scheduler_tests, name):
    result = run([scheduler_tests, name], check=False)
    if name.startswith("aborts"):
        assert result.returncode != 0, "expected the program to abort"
        assert "[screen] FATAL" in result.stderr
    else:
        assert result.returncode == 0, result.stderr
