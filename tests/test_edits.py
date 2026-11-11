"""Library edit detection: firmware/command-based-scheduler/edits.sh, the
build warning, and "make cbs-upgrade" (upgrade.sh), run against a stand-in
PROS CLI that records what it's asked to do."""

import os

import pytest

from conftest import copy_repo_files, require, run

SCRIPTS = "firmware/command-based-scheduler"
LIBRARY = ["include/command-based-scheduler/api.h", "src/command-based-scheduler/scheduler.cpp",
           "firmware/command-based-scheduler.mk", f"{SCRIPTS}/edits.sh", f"{SCRIPTS}/upgrade.sh"]
WATCHDOG = ["include/command-based-scheduler/extensions/watchdog.h"]
EDITED = "include/command-based-scheduler/api.h"

PROJECT_PROS = """{
    "py/state": {
        "project_name": "robot",
        "templates": {
            "cbs": {"name": "cbs", "version": "0.1.0"},
            "cbsw": {"name": "cbsw", "version": "0.1.0"},
            "kernel": {"name": "kernel", "version": "4.2.1"}
        }
    }
}
"""

FAKE_PROS = '#!/bin/sh\nprintf \'%s\\n\' "$*" >> "$PROS_LOG"\n'


@pytest.fixture
def installed(tmp_path):
    """A project folder holding some library files and their checksum lists, as an install leaves them."""
    require("sh")
    copy_repo_files(tmp_path, *LIBRARY, *WATCHDOG)
    for name, files in [("library", LIBRARY), ("watchdog", WATCHDOG)]:
        manifest = run(["sh", f"{SCRIPTS}/edits.sh", "manifest", *files], cwd=tmp_path).stdout
        (tmp_path / SCRIPTS / f"{name}.cksum").write_text(manifest, newline="\n")
    (tmp_path / "project.pros").write_text(PROJECT_PROS)
    return tmp_path


@pytest.fixture
def pros_log(tmp_path):
    """Puts a stand-in pros on PATH; returns (env, log file) for running the upgrade."""
    bin_dir = tmp_path / "fake-bin"
    bin_dir.mkdir()
    fake = bin_dir / "pros"
    fake.write_text(FAKE_PROS, newline="\n")
    fake.chmod(0o755)
    log = tmp_path / "pros.log"
    env = {**os.environ, "PATH": f"{bin_dir}{os.pathsep}{os.environ['PATH']}", "PROS_LOG": str(log)}
    return env, log


def edited(project):
    return run(["sh", f"{SCRIPTS}/edits.sh", "list"], cwd=project).stdout.splitlines()


def edit(project, path=EDITED):
    with open(project / path, "a", newline="\n") as f:
        f.write("// team edit\n")


def upgrade(project, env, force=""):
    return run(["sh", f"{SCRIPTS}/upgrade.sh", force], cwd=project, env=env, check=False)


def pros_calls(log):
    return log.read_text().splitlines() if log.exists() else []


def make(project, *args, env=None):
    require("make")
    return run(["make", "-f", "firmware/command-based-scheduler.mk", "FWDIR=firmware", "SRCDIR=src", *args],
               cwd=project, env=env)


# ---------------------------------------------------------------------------
# edits.sh
# ---------------------------------------------------------------------------

def test_fresh_install_has_no_edits(installed):
    assert edited(installed) == []


def test_lists_an_edited_file(installed):
    edit(installed)
    assert edited(installed) == [EDITED]


def test_lists_an_edited_extension_file(installed):
    edit(installed, WATCHDOG[0])
    assert edited(installed) == WATCHDOG


def test_lists_a_deleted_file(installed):
    (installed / EDITED).unlink()
    assert edited(installed) == [f"{EDITED} (deleted)"]


def test_line_ending_changes_are_not_edits(installed):
    path = installed / EDITED
    path.write_bytes(path.read_bytes().replace(b"\r\n", b"\n").replace(b"\n", b"\r\n"))
    assert edited(installed) == []


def test_reads_a_checksum_list_with_crlf_line_endings(installed):
    manifest = installed / SCRIPTS / "library.cksum"
    manifest.write_bytes(manifest.read_bytes().replace(b"\n", b"\r\n"))
    edit(installed)
    assert edited(installed) == [EDITED]


def test_ignores_files_outside_the_checksum_lists(installed):
    (installed / "src/robot.cpp").parent.mkdir(exist_ok=True)
    (installed / "src/robot.cpp").write_text("// team code\n")
    assert edited(installed) == []


def test_no_checksum_lists_means_no_edits(installed):
    for manifest in (installed / SCRIPTS).glob("*.cksum"):
        manifest.unlink()
    edit(installed)
    assert edited(installed) == []


# ---------------------------------------------------------------------------
# Build warning
# ---------------------------------------------------------------------------

BUILD = ["--eval", "noop: ; @:", "noop"]


def test_build_warns_about_edited_files(installed):
    edit(installed)
    stderr = make(installed, *BUILD).stderr
    assert "library files changed since they were installed" in stderr
    assert EDITED in stderr


def test_build_is_quiet_without_edits(installed):
    assert "library files changed" not in make(installed, *BUILD).stderr


# ---------------------------------------------------------------------------
# make cbs-upgrade
# ---------------------------------------------------------------------------

def test_upgrades_every_installed_cbs_template(installed, pros_log):
    env, log = pros_log
    assert upgrade(installed, env).returncode == 0
    assert pros_calls(log) == ["c upgrade cbs", "c upgrade cbsw"]


def test_refuses_while_library_files_are_edited(installed, pros_log):
    env, log = pros_log
    edit(installed)
    result = upgrade(installed, env)
    assert result.returncode != 0
    assert EDITED in result.stderr
    assert "FORCE=1" in result.stderr
    assert pros_calls(log) == []
    assert "// team edit" in (installed / EDITED).read_text()


def test_force_backs_up_edited_files_then_upgrades(installed, pros_log):
    env, log = pros_log
    edit(installed)
    assert upgrade(installed, env, "1").returncode == 0
    backups = list((installed / "cbs-backup").glob(f"*/{EDITED}"))
    assert len(backups) == 1
    assert backups[0].read_text() == (installed / EDITED).read_text()
    assert pros_calls(log) == ["c upgrade cbs", "c upgrade cbsw"]


def test_force_skips_backing_up_deleted_files(installed, pros_log):
    env, _ = pros_log
    (installed / EDITED).unlink()
    assert upgrade(installed, env, "1").returncode == 0
    assert not list((installed / "cbs-backup").glob(f"*/{EDITED}"))


def test_warns_when_files_still_differ_after_upgrading(installed, pros_log):
    env, _ = pros_log
    edit(installed)
    result = upgrade(installed, env, "1")
    assert "still differ" in result.stderr


def test_needs_a_cbs_template_in_the_project(installed, pros_log):
    env, log = pros_log
    (installed / "project.pros").write_text('{"py/state": {"templates": {"kernel": {"name": "kernel"}}}}')
    result = upgrade(installed, env)
    assert result.returncode != 0
    assert "no Command-Based Scheduler template" in result.stderr
    assert pros_calls(log) == []


def test_needs_a_project_folder(installed, pros_log):
    env, _ = pros_log
    (installed / "project.pros").unlink()
    result = upgrade(installed, env)
    assert result.returncode != 0
    assert "project.pros" in result.stderr


def test_make_cbs_upgrade_runs_the_upgrade(installed, pros_log):
    env, log = pros_log
    make(installed, "cbs-upgrade", env=env)
    assert pros_calls(log) == ["c upgrade cbs", "c upgrade cbsw"]


def test_make_cbs_upgrade_passes_force(installed, pros_log):
    env, log = pros_log
    edit(installed)
    make(installed, "cbs-upgrade", "FORCE=1", env=env)
    assert pros_calls(log) == ["c upgrade cbs", "c upgrade cbsw"]
