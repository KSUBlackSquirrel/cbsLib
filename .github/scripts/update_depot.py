# /// script
# requires-python = ">=3.10"
# dependencies = []
#
# [tool.uv]
# exclude-newer = "2026-11-06T00:00:00Z"
# ///
"""Adds a release's template zips to the PROS depot files on the depot branch.

Each zip's name, version, supported kernels and target come from the
template.pros inside it. Stable releases go in stable.json, prereleases in
beta.json. Entries with the same template name and version are replaced, so
re-running a release is safe.

Usage: uv run update_depot.py <depot folder> <zip folder> <release tag> <owner/repo> [--prerelease]
"""

import json
import re
import sys
import urllib.parse
import zipfile
from pathlib import Path


def version_key(version):
    """Sort key putting newer versions first; prereleases sort below their release."""
    core, _, pre = version.partition("-")
    numbers = [int(n) for n in re.findall(r"\d+", core)]
    return (numbers, pre == "", pre)


def entry_for(zip_path, tag, repo):
    """The depot entry for one template zip attached to release `tag`."""
    with zipfile.ZipFile(zip_path) as z:
        state = json.loads(z.read("template.pros"))["py/state"]
    asset = urllib.parse.quote(zip_path.name)
    return {
        "metadata": {"location": f"https://github.com/{repo}/releases/download/{tag}/{asset}"},
        "name": state["name"],
        "py/object": "pros.conductor.templates.base_template.BaseTemplate",
        "supported_kernels": state["supported_kernels"],
        "target": state["target"],
        "version": state["version"],
    }


def update(depot, zips, tag, repo, prerelease=False):
    """Add every zip in `zips` to the depot file; returns the entries added."""
    depot_file = Path(depot) / ("beta.json" if prerelease else "stable.json")

    new_entries = [entry_for(z, tag, repo) for z in sorted(Path(zips).glob("*.zip"))]
    if not new_entries:
        raise SystemExit(f"no template zips in {zips}")

    entries = json.loads(depot_file.read_text()) if depot_file.exists() else []
    replaced = {(e["name"], e["version"]) for e in new_entries}
    entries = [e for e in entries if (e["name"], e["version"]) not in replaced] + new_entries
    entries.sort(key=lambda e: version_key(e["version"]), reverse=True)
    entries.sort(key=lambda e: e["name"])

    depot_file.write_text(json.dumps(entries, indent=2) + "\n")
    return new_entries


def main():
    args = [a for a in sys.argv[1:] if not a.startswith("--")]
    if len(args) != 4:
        raise SystemExit(__doc__)
    depot, zips, tag, repo = args
    prerelease = "--prerelease" in sys.argv
    for e in update(depot, zips, tag, repo, prerelease):
        print(f"{'beta' if prerelease else 'stable'}.json: {e['name']}@{e['version']}")


if __name__ == "__main__":
    main()
