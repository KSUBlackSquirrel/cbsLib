"""Rules the source tree follows, checked without building anything."""

import re

import pytest

from conftest import REPO, makefile_var

LIBRARY_FILES = sorted(
    p for p in [*(REPO / "include/command-based-scheduler").rglob("*.h"), *(REPO / "src/command-based-scheduler").rglob("*.cpp")]
)
SHIPPED_SCRIPTS = sorted((REPO / "firmware/command-based-scheduler").glob("*.sh"))
ROBOT_CPPS = [REPO / "src/robot.cpp", REPO / "variants/minimum/src/robot.cpp"]
WIKI = REPO / "docs/wiki"
WIKI_PAGES = sorted(WIKI.glob("*.md"))
DOCS = sorted([*REPO.glob("*.md"), *WIKI_PAGES])


def rel(path):
    return path.relative_to(REPO).as_posix()


@pytest.mark.parametrize("path", LIBRARY_FILES, ids=rel)
def test_library_includes_only_itself_pros_and_the_standard_library(path):
    for include in re.findall(r'^\s*#include\s+"([^"]+)"', path.read_text(), re.MULTILINE):
        assert include.startswith(("command-based-scheduler/", "pros/")), f"{rel(path)} includes {include}"


@pytest.mark.parametrize("path", [p for p in LIBRARY_FILES if p.suffix == ".h"], ids=rel)
def test_library_headers_have_include_guards(path):
    text = path.read_text()
    assert "#pragma once" in text or re.search(r"#ifndef \w+\s+#define \w+", text), rel(path)


def test_template_command_has_the_lines_the_generator_edits():
    """make command without SUBSYSTEM edits these exact lines of template_command.h."""
    text = (REPO / "include/command-based-scheduler/templates/template_command.h").read_text()
    for line in [
        '#include "command-based-scheduler/templates/template_subsystem.h"',
        "  // Store the subsystem and declare it as a requirement so no other command",
        "  // can control it at the same time.",
        "  explicit TemplateCommand(TemplateSubsystem* subsystem) : m_subsystem(subsystem) {",
        "    addRequirements(m_subsystem);",
        "  TemplateSubsystem* m_subsystem;",
    ]:
        assert line in text.splitlines(), line


@pytest.mark.parametrize("name", ["template_subsystem.h", "template_command.h"])
def test_templates_have_one_removable_doc_comment(name):
    """The generator removes the /** ... */ block that starts at column 0."""
    lines = (REPO / "include/command-based-scheduler/templates" / name).read_text().splitlines()
    assert lines.count("/**") == 1
    assert " */" in lines[lines.index("/**"):]


@pytest.mark.parametrize("path", ROBOT_CPPS, ids=rel)
def test_robot_cpp_has_the_generator_markers(path):
    text = path.read_text()
    for marker in ["// cbs:includes", "// cbs:subsystems", "// cbs:commands"]:
        assert text.count(marker) == 1, f"{rel(path)}: {marker}"
    assert text.index("cbs:includes") < text.index("cbs:subsystems") < text.index("cbs:commands")


@pytest.mark.parametrize("path", ["src/robot.cpp", "src/auto.cpp", "include/globals.h"])
def test_minimum_variant_has_its_own_starter_files(path):
    assert (REPO / "variants/minimum" / path).is_file()


def test_minimum_variant_has_no_example_code():
    for path in (REPO / "variants/minimum").rglob("*"):
        if path.is_file():
            assert "example" not in path.read_text().lower(), rel(path)


@pytest.mark.parametrize("path", SHIPPED_SCRIPTS, ids=rel)
def test_shipped_scripts_are_portable_sh(path):
    """These run on every team's machine through the PROS toolchain's sh."""
    text = path.read_text()
    assert text.startswith("#!/bin/sh\n")
    assert "[[" not in text
    assert not re.search(r"^\s*(local|function)\s", text, re.MULTILINE)
    assert "sed -i" not in text, "sed -i differs between GNU and macOS"
    assert "\r" not in text


def test_version_is_semver():
    assert re.fullmatch(r"\d+\.\d+\.\d+(-[0-9A-Za-z.]+)?", makefile_var("VERSION"))


# ---------------------------------------------------------------------------
# Doc style: no em/en dashes, no " - " dashes in prose, one line per paragraph
# ---------------------------------------------------------------------------

def prose_lines(path):
    """(line number, text) of every line outside code blocks."""
    in_code = False
    for number, line in enumerate(path.read_text(encoding="utf-8").splitlines(), 1):
        if line.lstrip().startswith("```"):
            in_code = not in_code
            continue
        if not in_code:
            yield number, line


def starts_block(line):
    stripped = line.strip()
    return not stripped or stripped.startswith(("#", "|", "- ", "* ", ">", "```")) or re.match(r"\d+\. ", stripped)


@pytest.mark.parametrize("path", DOCS, ids=rel)
def test_docs_have_no_em_or_en_dashes(path):
    bad = [n for n, line in enumerate(path.read_text(encoding="utf-8").splitlines(), 1) if "—" in line or "–" in line]
    assert not bad, f"{rel(path)} lines {bad}"


@pytest.mark.parametrize("path", DOCS, ids=rel)
def test_doc_prose_has_no_dashes(path):
    bad = [n for n, line in prose_lines(path) if " - " in re.sub(r"`[^`]*`", "", line.strip())]
    assert not bad, f"{rel(path)} lines {bad}"


@pytest.mark.parametrize("path", DOCS, ids=rel)
def test_doc_paragraphs_are_one_line(path):
    lines = list(prose_lines(path))
    wrapped = [
        n for (n, line), (next_n, next_line) in zip(lines, lines[1:])
        if next_n == n + 1 and line.strip() and not line.strip().startswith(("#", "|")) and not starts_block(next_line)
    ]
    assert not wrapped, f"{rel(path)} lines {wrapped} continue on the next line"


# ---------------------------------------------------------------------------
# Wiki: docs/wiki/ is published to the GitHub Wiki by .github/workflows/wiki.yml
# ---------------------------------------------------------------------------

def test_wiki_has_home_and_sidebar():
    assert (WIKI / "Home.md").is_file() and (WIKI / "_Sidebar.md").is_file()


@pytest.mark.parametrize("path", WIKI_PAGES, ids=rel)
def test_wiki_links_point_to_wiki_pages(path):
    """Links between pages are written Page-Name.md (publishing strips the .md)."""
    text = path.read_text(encoding="utf-8")
    targets = re.findall(r"\]\(([^)#:\s]+\.md)(?:#[^)]*)?\)", text)
    missing = sorted({t for t in targets if not (WIKI / t).is_file()})
    assert not missing, f"{rel(path)} links to missing pages: {missing}"


def test_every_wiki_page_is_in_the_sidebar():
    sidebar = (WIKI / "_Sidebar.md").read_text(encoding="utf-8")
    pages = {p.name for p in WIKI_PAGES if not p.name.startswith("_")}
    missing = sorted(p for p in pages if f"({p})" not in sidebar)
    assert not missing, f"pages missing from _Sidebar.md: {missing}"
