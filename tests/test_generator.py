"""The subsystem/command generator: firmware/command-based-scheduler/new.sh,
run by "make subsystem" and "make command"."""

from conftest import require, run


def generate(project, kind, name, subsystem="", auto_register="1"):
    return run(["sh", "firmware/command-based-scheduler/new.sh", kind, name, subsystem, auto_register],
               cwd=project, check=False)


def robot(project):
    return (project / "src/robot.cpp").read_text()


# ---------------------------------------------------------------------------
# Subsystems
# ---------------------------------------------------------------------------

def test_subsystem_name_gets_suffix(skeleton):
    assert generate(skeleton, "subsystem", "Intake").returncode == 0
    assert (skeleton / "include/subsystems/intakeSubsystem.h").exists()


def test_subsystem_suffix_is_not_doubled(skeleton):
    generate(skeleton, "subsystem", "IntakeSubsystem")
    assert (skeleton / "include/subsystems/intakeSubsystem.h").exists()
    assert not (skeleton / "include/subsystems/intakeSubsystemSubsystem.h").exists()


def test_lowercase_name_is_capitalized(skeleton):
    generate(skeleton, "subsystem", "lift")
    assert "class LiftSubsystem : public SubsystemBase" in (skeleton / "include/subsystems/liftSubsystem.h").read_text()


def test_subsystem_file_is_the_renamed_template(skeleton):
    generate(skeleton, "subsystem", "Intake")
    text = (skeleton / "include/subsystems/intakeSubsystem.h").read_text()
    assert "class IntakeSubsystem : public SubsystemBase" in text
    assert "IntakeSubsystem() {}" in text
    assert "Template" not in text


def test_generated_file_has_no_template_instructions(skeleton):
    generate(skeleton, "subsystem", "Intake")
    text = (skeleton / "include/subsystems/intakeSubsystem.h").read_text()
    assert "/**" not in text
    assert "Copy this file" not in text


def test_subsystem_is_added_to_robot_cpp(skeleton):
    generate(skeleton, "subsystem", "Intake")
    text = robot(skeleton)
    assert '#include "subsystems/intakeSubsystem.h"\n// cbs:includes' in text
    assert "IntakeSubsystem intakeSub;\n// cbs:subsystems" in text


def test_subsystems_are_added_in_order(skeleton):
    generate(skeleton, "subsystem", "Intake")
    generate(skeleton, "subsystem", "Lift")
    text = robot(skeleton)
    assert text.index("IntakeSubsystem intakeSub;") < text.index("LiftSubsystem liftSub;") < text.index("cbs:subsystems")


def test_existing_subsystem_is_not_overwritten(skeleton):
    generate(skeleton, "subsystem", "Intake")
    path = skeleton / "include/subsystems/intakeSubsystem.h"
    path.write_text("// team code\n")
    result = generate(skeleton, "subsystem", "Intake")
    assert result.returncode != 0
    assert "already exists" in result.stderr
    assert path.read_text() == "// team code\n"


def test_missing_name_is_an_error(skeleton):
    result = generate(skeleton, "subsystem", "")
    assert result.returncode != 0
    assert "NAME is required" in result.stderr


def test_invalid_name_is_an_error(skeleton):
    for name in ["1Intake", "my-intake", "in take"]:
        result = generate(skeleton, "subsystem", name)
        assert result.returncode != 0, name
        assert "not a valid name" in result.stderr


def test_name_of_only_the_suffix_is_an_error(skeleton):
    assert generate(skeleton, "subsystem", "Subsystem").returncode != 0
    assert generate(skeleton, "command", "Command").returncode != 0


def test_unknown_kind_is_an_error(skeleton):
    result = generate(skeleton, "widget", "Intake")
    assert result.returncode != 0
    assert "unknown kind" in result.stderr


# ---------------------------------------------------------------------------
# Commands
# ---------------------------------------------------------------------------

def test_command_with_subsystem_controls_it(skeleton):
    generate(skeleton, "subsystem", "Intake")
    assert generate(skeleton, "command", "SpinIntake", "Intake").returncode == 0
    text = (skeleton / "include/commands/spinIntakeCommand.h").read_text()
    assert "class SpinIntakeCommand : public CommandHelper<SpinIntakeCommand>" in text
    assert '#include "subsystems/intakeSubsystem.h"' in text
    assert "explicit SpinIntakeCommand(IntakeSubsystem* subsystem)" in text
    assert "addRequirements(m_subsystem);" in text
    assert "Template" not in text


def test_command_with_subsystem_is_added_to_robot_cpp(skeleton):
    generate(skeleton, "subsystem", "Intake")
    generate(skeleton, "command", "SpinIntake", "Intake")
    text = robot(skeleton)
    assert '#include "commands/spinIntakeCommand.h"' in text
    assert "SpinIntakeCommand spinIntakeCmd{&intakeSub};\n// cbs:commands" in text


def test_command_suggests_a_binding(skeleton):
    result = generate(skeleton, "command", "Rumble")
    assert "controller.A().onTrue(&rumbleCmd);" in result.stdout


def test_command_subsystem_name_gets_suffix(skeleton):
    generate(skeleton, "subsystem", "Intake")
    assert generate(skeleton, "command", "SpinIntake", "intake").returncode == 0


def test_command_with_missing_subsystem_is_an_error(skeleton):
    result = generate(skeleton, "command", "SpinIntake", "Intake")
    assert result.returncode != 0
    assert "make subsystem NAME=Intake" in result.stderr
    assert not (skeleton / "include/commands/spinIntakeCommand.h").exists()


def test_command_without_subsystem_has_no_requirements(skeleton):
    assert generate(skeleton, "command", "Rumble").returncode == 0
    text = (skeleton / "include/commands/rumbleCommand.h").read_text()
    assert "RumbleCommand() {}" in text
    assert "m_subsystem" not in text
    assert "addRequirements" not in text
    assert "subsystems/" not in text
    assert "Template" not in text


def test_command_without_subsystem_keeps_a_private_section(skeleton):
    generate(skeleton, "command", "Rumble")
    text = (skeleton / "include/commands/rumbleCommand.h").read_text()
    assert " private:\n  // Declare state the command needs here" in text


def test_command_without_subsystem_is_declared_without_arguments(skeleton):
    generate(skeleton, "command", "Rumble")
    assert "RumbleCommand rumbleCmd;\n// cbs:commands" in robot(skeleton)


# ---------------------------------------------------------------------------
# robot.cpp registration
# ---------------------------------------------------------------------------

def test_auto_register_off_leaves_robot_cpp_alone(skeleton):
    before = robot(skeleton)
    result = generate(skeleton, "subsystem", "Intake", auto_register="0")
    assert robot(skeleton) == before
    assert "IntakeSubsystem intakeSub;" in result.stdout


def test_without_robot_cpp_lines_are_printed(skeleton):
    (skeleton / "src/robot.cpp").unlink()
    result = generate(skeleton, "subsystem", "Intake")
    assert result.returncode == 0
    assert "e.g. src/main.cpp" in result.stdout
    assert "IntakeSubsystem intakeSub;" in result.stdout


def test_missing_marker_prints_the_line(skeleton):
    path = skeleton / "src/robot.cpp"
    path.write_text(path.read_text().replace("// cbs:subsystems", "// subsystems"))
    result = generate(skeleton, "subsystem", "Intake")
    assert 'No "cbs:subsystems" marker' in result.stdout
    assert "IntakeSubsystem intakeSub;" not in robot(skeleton).splitlines()


def test_crlf_robot_cpp_keeps_crlf(skeleton):
    path = skeleton / "src/robot.cpp"
    path.write_bytes(path.read_bytes().replace(b"\r\n", b"\n").replace(b"\n", b"\r\n"))
    generate(skeleton, "subsystem", "Intake")
    data = path.read_bytes()
    assert b"IntakeSubsystem intakeSub;\r\n" in data
    assert b"\n" not in data.replace(b"\r\n", b"")


# ---------------------------------------------------------------------------
# make targets
# ---------------------------------------------------------------------------

def make(project, *args):
    require("make")
    return run(["make", "-f", "firmware/command-based-scheduler.mk", "FWDIR=firmware", "SRCDIR=src", *args],
               cwd=project, check=False)


def test_make_subsystem_runs_the_generator(skeleton):
    assert make(skeleton, "subsystem", "NAME=Intake").returncode == 0
    assert (skeleton / "include/subsystems/intakeSubsystem.h").exists()


def test_make_command_passes_the_subsystem(skeleton):
    make(skeleton, "subsystem", "NAME=Intake")
    assert make(skeleton, "command", "NAME=SpinIntake", "SUBSYSTEM=Intake").returncode == 0
    assert "SpinIntakeCommand spinIntakeCmd{&intakeSub};" in robot(skeleton)


def test_cbs_auto_register_setting_is_passed(skeleton):
    before = robot(skeleton)
    make(skeleton, "subsystem", "NAME=Intake", "CBS_AUTO_REGISTER=0")
    assert robot(skeleton) == before
