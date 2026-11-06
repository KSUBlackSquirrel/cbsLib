"""The depot updater (.github/scripts/update_depot.py) the release workflow runs."""

import importlib.util
import json
import zipfile

import pytest

from conftest import REPO

spec = importlib.util.spec_from_file_location("update_depot", REPO / ".github/scripts/update_depot.py")
update_depot = importlib.util.module_from_spec(spec)
spec.loader.exec_module(update_depot)

REPO_NAME = "KSUBlackSquirrel/VexU-Code-Template"


def make_zip(folder, name, version, kernels="^4.2.1"):
    """A template zip like "make template" builds, with only its template.pros."""
    folder.mkdir(parents=True, exist_ok=True)
    path = folder / f"{name}@{version}.zip"
    state = {"name": name, "version": version, "supported_kernels": kernels, "target": "v5",
             "metadata": {}, "system_files": [], "user_files": []}
    with zipfile.ZipFile(path, "w") as z:
        z.writestr("template.pros", json.dumps({"py/object": "x", "py/state": state}))
    return path


def depot_entries(depot, file="stable.json"):
    return json.loads((depot / file).read_text())


def test_entry_has_the_fields_pros_reads(tmp_path):
    make_zip(tmp_path / "zips", "cbs", "1.0.0")
    update_depot.update(tmp_path, tmp_path / "zips", "v1.0.0", REPO_NAME)
    assert depot_entries(tmp_path) == [{
        "metadata": {"location": f"https://github.com/{REPO_NAME}/releases/download/v1.0.0/cbs%401.0.0.zip"},
        "name": "cbs",
        "py/object": "pros.conductor.templates.base_template.BaseTemplate",
        "supported_kernels": "^4.2.1",
        "target": "v5",
        "version": "1.0.0",
    }]


def test_kernels_come_from_the_zip(tmp_path):
    make_zip(tmp_path / "zips", "cbs", "1.0.0", kernels="^4.3.0")
    update_depot.update(tmp_path, tmp_path / "zips", "v1.0.0", REPO_NAME)
    assert depot_entries(tmp_path)[0]["supported_kernels"] == "^4.3.0"


def test_release_goes_in_stable_json(tmp_path):
    make_zip(tmp_path / "zips", "cbs", "1.0.0")
    update_depot.update(tmp_path, tmp_path / "zips", "v1.0.0", REPO_NAME)
    assert (tmp_path / "stable.json").exists()
    assert not (tmp_path / "beta.json").exists()


def test_prerelease_goes_in_beta_json(tmp_path):
    make_zip(tmp_path / "zips", "cbs", "1.1.0-beta.1")
    update_depot.update(tmp_path, tmp_path / "zips", "v1.1.0-beta.1", REPO_NAME, prerelease=True)
    assert (tmp_path / "beta.json").exists()
    assert not (tmp_path / "stable.json").exists()


def test_every_zip_in_the_release_is_added(tmp_path):
    for name in ["cbs", "cbsm", "cbsw"]:
        make_zip(tmp_path / "zips", name, "1.0.0")
    update_depot.update(tmp_path, tmp_path / "zips", "v1.0.0", REPO_NAME)
    assert {e["name"] for e in depot_entries(tmp_path)} == {"cbs", "cbsm", "cbsw"}


def test_rerunning_a_release_replaces_its_entries(tmp_path):
    make_zip(tmp_path / "zips", "cbs", "1.0.0")
    update_depot.update(tmp_path, tmp_path / "zips", "v1.0.0", REPO_NAME)
    update_depot.update(tmp_path, tmp_path / "zips", "v1.0.0", REPO_NAME)
    assert len(depot_entries(tmp_path)) == 1


def test_earlier_releases_are_kept(tmp_path):
    make_zip(tmp_path / "old", "cbs", "1.0.0")
    make_zip(tmp_path / "new", "cbs", "1.1.0")
    update_depot.update(tmp_path, tmp_path / "old", "v1.0.0", REPO_NAME)
    update_depot.update(tmp_path, tmp_path / "new", "v1.1.0", REPO_NAME)
    assert [e["version"] for e in depot_entries(tmp_path)] == ["1.1.0", "1.0.0"]


def test_newest_version_is_listed_first(tmp_path):
    for v in ["0.9.0", "0.10.0", "0.2.0"]:
        make_zip(tmp_path / v, "cbs", v)
        update_depot.update(tmp_path, tmp_path / v, f"v{v}", REPO_NAME)
    assert [e["version"] for e in depot_entries(tmp_path)] == ["0.10.0", "0.9.0", "0.2.0"]


def test_prerelease_sorts_below_its_release():
    versions = ["1.0.0-beta.1", "1.0.0", "0.9.0"]
    assert sorted(versions, key=update_depot.version_key, reverse=True) == ["1.0.0", "1.0.0-beta.1", "0.9.0"]


def test_entries_are_grouped_by_template_name(tmp_path):
    for v in ["1.0.0", "1.1.0"]:
        for name in ["cbsm", "cbs"]:
            make_zip(tmp_path / v, name, v)
        update_depot.update(tmp_path, tmp_path / v, f"v{v}", REPO_NAME)
    names = [e["name"] for e in depot_entries(tmp_path)]
    assert names == ["cbs", "cbs", "cbsm", "cbsm"]


def test_folder_without_zips_is_an_error(tmp_path):
    (tmp_path / "zips").mkdir()
    with pytest.raises(SystemExit):
        update_depot.update(tmp_path, tmp_path / "zips", "v1.0.0", REPO_NAME)


def test_depot_file_ends_with_newline(tmp_path):
    make_zip(tmp_path / "zips", "cbs", "1.0.0")
    update_depot.update(tmp_path, tmp_path / "zips", "v1.0.0", REPO_NAME)
    assert (tmp_path / "stable.json").read_text().endswith("]\n")
