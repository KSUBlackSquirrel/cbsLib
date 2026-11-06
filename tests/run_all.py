# /// script
# requires-python = ">=3.10"
# dependencies = ["pytest==9.2.0"]
#
# [tool.uv]
# exclude-newer = "2026-11-06T00:00:00Z"
# ///
"""Runs every test in tests/.

    uv run tests/run_all.py              everything
    uv run tests/run_all.py --fast       skip tests that install templates into PROS projects
    uv run tests/run_all.py -k depot     any pytest option, e.g. only tests matching "depot"
"""

import sys
from pathlib import Path

import pytest


def main():
    args = sys.argv[1:]
    if "--fast" in args:
        args.remove("--fast")
        args += ["-m", "not slow"]
    tests = Path(__file__).resolve().parent
    sys.exit(pytest.main([str(tests), "-p", "no:cacheprovider", *args]))


if __name__ == "__main__":
    main()
