"""What "make template" puts in each template zip."""

import zipfile

import pytest

from conftest import REPO, SHORT_NAMES, TEMPLATE_NAMES, copy_repo_files, makefile_var, normalize, require, run, template_state

STARTER_FILES = ["src/robot.cpp", "src/auto.cpp", "include/globals.h",
                 "include/subsystems/example_subsystem.h", "include/commands/example_command.h"]
BLANK_TEMPLATE_COPIES = ["include/subsystems/template_subsystem.h", "include/commands/template_command.h"]
PATCH_COPIES = {"firmware/command-based-scheduler/main.cpp": "src/main.cpp",
                "firmware/command-based-scheduler/main.h": "include/main.h"}
CHECKSUM_LISTS = {"cbs": "firmware/command-based-scheduler/library.cksum",
                  "cbsm": "firmware/command-based-scheduler/library.cksum",
                  "cbsw": "firmware/command-based-scheduler/watchdog.cksum"}


def library_files():
    """Every file the starter and minimum templates own and replace on upgrade."""
    files = [p.relative_to(REPO).as_posix() for p in [
        *(REPO / "include/command-based-scheduler").glob("*.h"),
        *(REPO / "include/command-based-scheduler/templates").glob("*.h"),
        *(REPO / "src/command-based-scheduler").glob("*.cpp"),
    ]]
    scripts = [f"firmware/command-based-scheduler/{s}" for s in ["new.sh", "patch.sh", "edits.sh", "upgrade.sh"]]
    return sorted([*files, "firmware/command-based-scheduler.mk", *scripts, *PATCH_COPIES, CHECKSUM_LISTS["cbs"]])


def minimum_files():
    variant = REPO / "variants/minimum"
    return sorted([*(p.relative_to(variant).as_posix() for p in variant.rglob("*") if p.is_file()), *BLANK_TEMPLATE_COPIES])


def read(zip_path, member):
    """A zip member's bytes, line endings and all."""
    with zipfile.ZipFile(zip_path) as z:
        return z.read(member)


def test_builds_every_template(templates):
    assert sorted(templates) == TEMPLATE_NAMES


@pytest.mark.parametrize("name", TEMPLATE_NAMES)
def test_template_metadata(templates, version, name):
    state = template_state(templates[name])
    assert state["name"] == name
    assert state["version"] == version
    assert state["target"] == "v5"
    assert state["supported_kernels"] == makefile_var("CBS_KERNELS")


@pytest.mark.parametrize("name", TEMPLATE_NAMES)
def test_zip_holds_exactly_its_listed_files(templates, name):
    state = template_state(templates[name])
    with zipfile.ZipFile(templates[name]) as z:
        members = sorted(m for m in z.namelist() if m != "template.pros")
    assert members == normalize(state["system_files"] + state["user_files"])


@pytest.mark.parametrize("short", SHORT_NAMES)
def test_short_name_is_the_same_template(templates, short):
    a, b = template_state(templates[short]), template_state(templates[SHORT_NAMES[short]])
    assert normalize(a["system_files"]) == normalize(b["system_files"])
    assert normalize(a["user_files"]) == normalize(b["user_files"])


@pytest.mark.parametrize("name", ["cbs", "cbsm"])
def test_library_files_are_system_files(templates, name):
    assert normalize(template_state(templates[name])["system_files"]) == library_files()


def test_starter_code_is_user_files(templates):
    assert normalize(template_state(templates["cbs"])["user_files"]) == sorted(STARTER_FILES)


def test_minimum_code_is_user_files(templates):
    assert normalize(template_state(templates["cbsm"])["user_files"]) == minimum_files()


def test_watchdog_holds_only_the_extension(templates):
    state = template_state(templates["cbsw"])
    assert normalize(state["system_files"]) == sorted(["include/command-based-scheduler/extensions/watchdog.h",
                                                       CHECKSUM_LISTS["cbsw"]])
    assert state["user_files"] == []


@pytest.mark.parametrize("name", CHECKSUM_LISTS)
def test_checksum_list_covers_every_other_system_file(templates, name):
    listed = [line.split()[2] for line in read(templates[name], CHECKSUM_LISTS[name]).decode().splitlines()]
    system_files = normalize(template_state(templates[name])["system_files"])
    assert sorted(listed) == [f for f in system_files if f != CHECKSUM_LISTS[name]]


@pytest.mark.parametrize("name", CHECKSUM_LISTS)
def test_unzipped_template_has_no_edits(templates, tmp_path, name):
    require("sh")
    with zipfile.ZipFile(templates[name]) as z:
        z.extractall(tmp_path)
    if not (tmp_path / "firmware/command-based-scheduler/edits.sh").exists():
        copy_repo_files(tmp_path, "firmware/command-based-scheduler/edits.sh")
    assert run(["sh", "firmware/command-based-scheduler/edits.sh", "list"], cwd=tmp_path).stdout == ""


@pytest.mark.parametrize("name", ["cbs", "cbsm"])
def test_core_templates_leave_out_extensions(templates, name):
    state = template_state(templates[name])
    assert not [f for f in normalize(state["system_files"] + state["user_files"]) if "/extensions/" in f]


@pytest.mark.parametrize("name", TEMPLATE_NAMES)
def test_nothing_outside_a_pros_project_is_shipped(templates, name):
    state = template_state(templates[name])
    for path in normalize(state["system_files"] + state["user_files"]):
        assert path.startswith(("include/", "src/", "firmware/")), path


@pytest.mark.parametrize("name", ["cbs", "cbsm"])
@pytest.mark.parametrize("copy", PATCH_COPIES)
def test_patch_copies_match_the_repo_main_files(templates, name, copy):
    assert read(templates[name], copy) == (REPO / PATCH_COPIES[copy]).read_bytes()


@pytest.mark.parametrize("path", STARTER_FILES)
def test_starter_files_match_the_repo(templates, path):
    assert read(templates["cbs"], path) == (REPO / path).read_bytes()


@pytest.mark.parametrize("path", ["src/robot.cpp", "src/auto.cpp", "include/globals.h"])
def test_minimum_files_match_the_variant(templates, path):
    assert read(templates["cbsm"], path) == (REPO / "variants/minimum" / path).read_bytes()


@pytest.mark.parametrize("path", BLANK_TEMPLATE_COPIES)
def test_minimum_blank_templates_have_no_copy_instructions(templates, path):
    text = read(templates["cbsm"], path).decode()
    assert "/**" not in text
    assert "class Template" in text


def test_minimum_blank_command_includes_the_blank_subsystem(templates):
    text = read(templates["cbsm"], "include/commands/template_command.h").decode()
    assert '#include "subsystems/template_subsystem.h"' in text
    assert "command-based-scheduler/templates/" not in text
