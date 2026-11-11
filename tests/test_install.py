"""Templates installed into fresh PROS projects: what lands where, cbs-patch,
the generators, full builds, extensions and upgrades."""

import pytest

from conftest import UPGRADE_VERSION, require, run

pytestmark = pytest.mark.slow

VARIANT_FILES = {
    "cbs": ["include/subsystems/example_subsystem.h", "include/commands/example_command.h"],
    "cbsm": ["include/subsystems/template_subsystem.h", "include/commands/template_command.h"],
}
VARIANTS = sorted(VARIANT_FILES)


def builds(project):
    run(["make"], cwd=project)
    return (project / "bin/hot.package.bin").exists()


def enable_watchdog(project):
    robot = project / "src/robot.cpp"
    text = robot.read_text()
    text = text.replace('#include "main.h"\n', '#include "main.h"\n#include "command-based-scheduler/extensions/watchdog.h"\n', 1)
    text = text.replace("void robotInit() {\n", "void robotInit() {\n    Scheduler::getInstance().setLoopMonitor(&Watchdog::getInstance());\n", 1)
    robot.write_text(text)


# ---------------------------------------------------------------------------
# Installing
# ---------------------------------------------------------------------------

@pytest.mark.parametrize("template", VARIANTS)
def test_installs_its_starter_files(project, template):
    folder = project(template, patched=False)
    for path in ["src/robot.cpp", "src/auto.cpp", "include/globals.h", *VARIANT_FILES[template]]:
        assert (folder / path).is_file(), path


@pytest.mark.parametrize("template", VARIANTS)
def test_install_leaves_pros_main_until_patched(project, template):
    assert "Hello PROS User!" in (project(template, patched=False) / "src/main.cpp").read_text()


@pytest.mark.parametrize("template", VARIANTS)
def test_unpatched_project_warns_on_build(project, template):
    result = run(["make", "-n"], cwd=project(template, patched=False))
    assert "nothing in src/ starts the scheduler" in result.stderr


@pytest.mark.parametrize("template", VARIANTS)
def test_patch_installs_framework_main(project, template):
    assert "Scheduler::getInstance().begin()" in (project(template) / "src/main.cpp").read_text()


@pytest.mark.parametrize("template", VARIANTS)
def test_patched_project_builds(project, template):
    assert builds(project(template))


@pytest.mark.parametrize("template", VARIANTS)
def test_generated_code_builds(project, template):
    folder = project(template)
    run(["make", "subsystem", "NAME=Intake"], cwd=folder)
    run(["make", "command", "NAME=SpinIntake", "SUBSYSTEM=Intake"], cwd=folder)
    run(["make", "command", "NAME=Rumble"], cwd=folder)
    assert builds(folder)


# ---------------------------------------------------------------------------
# Extensions
# ---------------------------------------------------------------------------

@pytest.mark.parametrize("template", VARIANTS)
def test_watchdog_builds_on_top(project, version, template):
    folder = project(template)
    run(["pros", "c", "apply", f"cbsw@{version}", "--project", folder])
    assert (folder / "include/command-based-scheduler/extensions/watchdog.h").is_file()
    enable_watchdog(folder)
    assert builds(folder)


@pytest.mark.parametrize("template", VARIANTS)
def test_watchdog_leaves_team_files_alone(project, version, template):
    folder = project(template)
    before = {p: (folder / p).read_text() for p in ["src/main.cpp", "src/robot.cpp", "include/main.h"]}
    run(["pros", "c", "apply", f"cbsw@{version}", "--project", folder])
    assert before == {p: (folder / p).read_text() for p in before}


@pytest.mark.parametrize("template", VARIANTS)
def test_watchdog_installs_before_patch(project, version, template):
    folder = project(template, patched=False)
    run(["pros", "c", "apply", f"cbsw@{version}", "--project", folder])
    run(["make", "cbs-patch"], cwd=folder)
    assert (folder / "include/command-based-scheduler/extensions/watchdog.h").is_file()
    assert "Scheduler::getInstance().begin()" in (folder / "src/main.cpp").read_text()


# ---------------------------------------------------------------------------
# Upgrading
# ---------------------------------------------------------------------------

EDITED = "include/command-based-scheduler/api.h"


def edit_library(project):
    with open(project / EDITED, "a") as library_file:
        library_file.write("// team edit\n")


def edits(project):
    return run(["sh", "firmware/command-based-scheduler/edits.sh", "list"], cwd=project).stdout


@pytest.fixture(scope="session")
def upgrade_templates(fetched, tmp_path_factory):
    """The templates rebuilt as UPGRADE_VERSION, in the PROS cache (conftest removes them)."""
    out = tmp_path_factory.mktemp("upgrade")
    run(["make", "template", f"CBS_OUT={out.as_posix()}", f"VERSION={UPGRADE_VERSION}"])
    for template in [*VARIANTS, "cbsw"]:
        run(["pros", "c", "fetch", out / f"{template}@{UPGRADE_VERSION}.zip"])


@pytest.fixture
def upgraded(project, upgrade_templates):
    """upgraded(template) -> a patched project the team worked in and edited a library file in, then
    upgraded with "make cbs-upgrade FORCE=1"."""

    def make(template):
        require("pros")
        folder = project(template)
        run(["make", "subsystem", "NAME=Intake"], cwd=folder)
        edit_library(folder)
        run(["make", "cbs-upgrade", "FORCE=1"], cwd=folder)
        return folder

    return make


@pytest.mark.parametrize("template", VARIANTS)
def test_upgrade_records_the_new_version(upgraded, template):
    assert f'"version": "{UPGRADE_VERSION}"' in (upgraded(template) / "project.pros").read_text()


@pytest.mark.parametrize("template", VARIANTS)
def test_upgrade_keeps_robot_cpp(upgraded, template):
    assert "IntakeSubsystem intakeSub;" in (upgraded(template) / "src/robot.cpp").read_text()


@pytest.mark.parametrize("template", VARIANTS)
def test_upgrade_keeps_generated_files(upgraded, template):
    assert (upgraded(template) / "include/subsystems/intakeSubsystem.h").is_file()


@pytest.mark.parametrize("template", VARIANTS)
def test_upgrade_keeps_patched_main(upgraded, template):
    assert "Scheduler::getInstance().begin()" in (upgraded(template) / "src/main.cpp").read_text()


@pytest.mark.parametrize("template", VARIANTS)
def test_upgrade_replaces_library_files(upgraded, template):
    assert "// team edit" not in (upgraded(template) / EDITED).read_text()


@pytest.mark.parametrize("template", VARIANTS)
def test_forced_upgrade_backs_up_edited_library_files(upgraded, template):
    backups = list((upgraded(template) / "cbs-backup").glob(f"*/{EDITED}"))
    assert len(backups) == 1
    assert "// team edit" in backups[0].read_text()


@pytest.mark.parametrize("template", VARIANTS)
def test_upgraded_project_has_no_edits(upgraded, template):
    assert edits(upgraded(template)) == ""


@pytest.mark.parametrize("template", VARIANTS)
def test_upgrade_without_edits_needs_no_force(project, upgrade_templates, template):
    folder = project(template)
    run(["make", "cbs-upgrade"], cwd=folder)
    assert f'"version": "{UPGRADE_VERSION}"' in (folder / "project.pros").read_text()


@pytest.mark.parametrize("template", VARIANTS)
def test_upgrade_refuses_while_library_files_are_edited(project, upgrade_templates, version, template):
    folder = project(template)
    edit_library(folder)
    result = run(["make", "cbs-upgrade"], cwd=folder, check=False)
    assert result.returncode != 0
    assert EDITED in result.stderr
    assert "// team edit" in (folder / EDITED).read_text()
    assert f'"version": "{version}"' in (folder / "project.pros").read_text()


@pytest.mark.parametrize("template", VARIANTS)
def test_upgrade_includes_extensions(project, upgrade_templates, version, template):
    folder = project(template)
    run(["pros", "c", "apply", f"cbsw@{version}", "--project", folder])
    run(["make", "cbs-upgrade"], cwd=folder)
    assert f'"version": "{version}"' not in (folder / "project.pros").read_text()


# ---------------------------------------------------------------------------
# Edit detection
# ---------------------------------------------------------------------------

@pytest.mark.parametrize("template", VARIANTS)
def test_installed_project_has_no_edits(project, version, template):
    folder = project(template)
    run(["pros", "c", "apply", f"cbsw@{version}", "--project", folder])
    assert edits(folder) == ""


@pytest.mark.parametrize("template", VARIANTS)
def test_build_warns_about_edited_library_files(project, template):
    folder = project(template)
    assert "library files changed" not in run(["make", "-n"], cwd=folder).stderr
    edit_library(folder)
    assert EDITED in run(["make", "-n"], cwd=folder).stderr
