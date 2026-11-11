"""The one-time project setup: firmware/command-based-scheduler/patch.sh, run by "make cbs-patch"."""

from conftest import REPO, require, run


def patch(project, force=""):
    return run(["sh", "firmware/command-based-scheduler/patch.sh", force], cwd=project, check=False)


def test_replaces_pros_demo_main_files(skeleton):
    assert patch(skeleton).returncode == 0
    assert (skeleton / "src/main.cpp").read_text() == (REPO / "src/main.cpp").read_text()
    assert (skeleton / "include/main.h").read_text() == (REPO / "include/main.h").read_text()


def test_removes_pros_unused_main_files(skeleton):
    extras = ["src/main.c", "src/main.cc", "include/main.hpp", "include/main.hh"]
    for path in extras:
        (skeleton / path).write_text("// PROS default\n")
    patch(skeleton)
    for path in extras:
        assert not (skeleton / path).exists(), path


def test_creates_the_standard_folders(skeleton):
    patch(skeleton)
    for folder in ["include/subsystems", "include/commands", "src/subsystems", "src/commands"]:
        assert (skeleton / folder).is_dir(), folder


def test_keeps_existing_folders(skeleton):
    (skeleton / "src/subsystems").mkdir(parents=True)
    (skeleton / "src/subsystems/intake.cpp").write_text("// team code\n")
    patch(skeleton)
    assert (skeleton / "src/subsystems/intake.cpp").read_text() == "// team code\n"


def test_second_run_changes_nothing(skeleton):
    patch(skeleton)
    (skeleton / "include/main.h").write_text("// team edit\n")
    result = patch(skeleton)
    assert result.returncode == 0
    assert "Already patched" in result.stdout
    assert (skeleton / "include/main.h").read_text() == "// team edit\n"


def test_refuses_to_replace_team_main_cpp(skeleton):
    (skeleton / "src/main.cpp").write_text("// team code\n")
    result = patch(skeleton)
    assert result.returncode != 0
    assert "FORCE=1" in result.stderr
    assert (skeleton / "src/main.cpp").read_text() == "// team code\n"


def test_force_replaces_team_main_cpp(skeleton):
    (skeleton / "src/main.cpp").write_text("// team code\n")
    assert patch(skeleton, "1").returncode == 0
    assert "Scheduler::getInstance().begin()" in (skeleton / "src/main.cpp").read_text()


def test_missing_framework_copies_is_an_error(skeleton):
    (skeleton / "firmware/command-based-scheduler/main.cpp").unlink()
    result = patch(skeleton)
    assert result.returncode != 0
    assert "--force-apply" in result.stderr


def test_make_cbs_patch_runs_the_patch(skeleton):
    require("make")
    run(["make", "-f", "firmware/command-based-scheduler.mk", "FWDIR=firmware", "SRCDIR=src", "cbs-patch"], cwd=skeleton)
    assert "Scheduler::getInstance().begin()" in (skeleton / "src/main.cpp").read_text()


def test_make_cbs_patch_passes_force(skeleton):
    require("make")
    (skeleton / "src/main.cpp").write_text("// team code\n")
    run(["make", "-f", "firmware/command-based-scheduler.mk", "FWDIR=firmware", "SRCDIR=src", "cbs-patch", "FORCE=1"],
        cwd=skeleton)
    assert "Scheduler::getInstance().begin()" in (skeleton / "src/main.cpp").read_text()


def test_build_warns_until_patched(skeleton):
    require("make")
    args = ["make", "-f", "firmware/command-based-scheduler.mk", "FWDIR=firmware", "SRCDIR=src",
            "--eval", "noop: ; @:", "noop"]
    assert "nothing in src/ starts the scheduler" in run(args, cwd=skeleton).stderr
    patch(skeleton)
    assert "nothing in src/ starts the scheduler" not in run(args, cwd=skeleton).stderr
