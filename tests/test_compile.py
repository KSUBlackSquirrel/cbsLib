"""Code compiles for the V5 brain with the Arm toolchain and PROS's flags.
Syntax-only checks, so they're fast; test_install.py does full builds."""

import shutil

import pytest

from conftest import REPO, require, run

ARM_FLAGS = [
    "-fsyntax-only", "-mcpu=cortex-a9", "-mfpu=neon-fp16", "-mfloat-abi=hard", "-mthumb", "-std=gnu++23",
    "-Wall", "-Wextra", "-Wno-psabi", "-Wno-unused-parameter",
    "-D_POSIX_THREADS", "-D_UNIX98_THREAD_MUTEX_ATTRIBUTES", "-D_POSIX_TIMERS", "-D_POSIX_MONOTONIC_CLOCK",
    "-D_PROS_INCLUDE_LIBLVGL_LLEMU_H", "-D_PROS_INCLUDE_LIBLVGL_LLEMU_HPP",
]

LIBRARY_HEADERS = sorted((REPO / "include/command-based-scheduler").rglob("*.h"))


def compile_cpp(source, *include_dirs, werror=False):
    require("arm-none-eabi-g++")
    args = ["arm-none-eabi-g++", *ARM_FLAGS, *(["-Werror"] if werror else [])]
    for folder in [*include_dirs, REPO / "include"]:
        args += ["-iquote", folder]
    return run([*args, source])


@pytest.mark.parametrize("header", LIBRARY_HEADERS, ids=lambda p: p.relative_to(REPO / "include").as_posix())
def test_library_header_compiles_on_its_own(tmp_path, header):
    source = tmp_path / "check.cpp"
    source.write_text(f'#include "{header.relative_to(REPO / "include").as_posix()}"\n')
    compile_cpp(source, werror=True)


def test_templates_can_be_instantiated(tmp_path):
    source = tmp_path / "check.cpp"
    source.write_text(
        '#include "command-based-scheduler/templates/template_command.h"\n'
        "TemplateSubsystem subsystem;\n"
        "TemplateCommand command{&subsystem};\n"
    )
    compile_cpp(source, werror=True)


def test_watchdog_is_a_loop_monitor(tmp_path):
    source = tmp_path / "check.cpp"
    source.write_text(
        '#include "command-based-scheduler/extensions/watchdog.h"\n'
        "void install() { Scheduler::getInstance().setLoopMonitor(&Watchdog::getInstance()); }\n"
    )
    compile_cpp(source, werror=True)


@pytest.mark.parametrize("path", ["src/robot.cpp", "src/auto.cpp"])
def test_minimum_variant_compiles(tmp_path, path):
    """The minimum's own files, with the main.h cbs-patch installs."""
    shutil.copytree(REPO / "variants/minimum", tmp_path, dirs_exist_ok=True)
    shutil.copy2(REPO / "include/main.h", tmp_path / "include/main.h")
    compile_cpp(tmp_path / path, tmp_path / "include")


def test_generated_subsystem_and_commands_compile(skeleton):
    for args in [["subsystem", "Intake", ""], ["command", "SpinIntake", "Intake"], ["command", "Rumble", ""]]:
        run(["sh", "firmware/command-based-scheduler/new.sh", *args, "1"], cwd=skeleton)
    source = skeleton / "check.cpp"
    source.write_text(
        '#include "commands/spinIntakeCommand.h"\n'
        '#include "commands/rumbleCommand.h"\n'
        "IntakeSubsystem intakeSub;\n"
        "SpinIntakeCommand spinIntakeCmd{&intakeSub};\n"
        "RumbleCommand rumbleCmd;\n"
    )
    compile_cpp(source, skeleton / "include", werror=True)
