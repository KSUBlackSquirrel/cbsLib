# Contributing to the Command-Based Scheduler

Thanks for helping out. This covers where to ask questions, how to report bugs and how to get a change merged.

## Questions, ideas and bugs

Ask questions and share ideas in [Discussions](https://github.com/KSUBlackSquirrel/cbsLib/discussions). Use [Issues](https://github.com/KSUBlackSquirrel/cbsLib/issues) for bugs and for feature requests that are ready to be worked on. The issue forms ask for what a maintainer needs to reproduce a problem, so please fill them in.

## Setting up

Follow [Setting up a fresh clone](README.md#setting-up-a-fresh-clone) in the README: install the PROS CLI, clone the repo, run `make setup`, then `make`.

## Making a change

1. Fork the repo and create a branch from `stable`.
2. Make your change. Keep each pull request to one fix or feature.
3. Run the tests. `uv run tests/run_all.py --fast` is quick enough to run while you work. Run the full `uv run tests/run_all.py` before opening the pull request if you have the PROS CLI and Arm toolchain installed. CI runs every test either way.
4. Open a pull request against `stable` and fill in the template. CI has to pass, and a member of the cbs-maintainers team has to approve it before it's merged.

## Rules for library code

Library code is everything a template installs as a system file: `include/command-based-scheduler/`, `src/command-based-scheduler/` and the scripts in `firmware/command-based-scheduler/`. Teams can't change these files without losing the change on the next upgrade, so library code has to work for everyone as shipped.

- Library code includes only itself, PROS and the standard library. It never includes `main.h`, `globals.h` or anything else from starter code. `tests/test_source.py` checks this.
- Library headers have include guards.
- Shipped scripts are portable `sh`, with no bash-only features.
- Names follow the [naming conventions](FRAMEWORK_GUIDE.md#naming-conventions) in the guide.
- New or changed behavior comes with a test in `tests/host/scheduler_tests.cpp`, which `tests/test_scheduler.py` runs.
- A change to how teams use the framework also updates `FRAMEWORK_GUIDE.md`, and the starter code (`src/robot.cpp`, `src/auto.cpp`, `variants/minimum/`) if it shows the old way.

## Writing docs

The Markdown files in the repo root follow the style `tests/test_source.py` checks: one line per paragraph, and no em dashes, en dashes or spaced hyphens used as dashes in prose.

## Versions and releases

Don't change `VERSION` in the `Makefile` in a pull request. Maintainers set it when they make a release. See [Releasing](README.md#releasing) for how releases and betas work.

## Code of conduct

Everyone taking part in this project follows the [Code of Conduct](.github/CODE_OF_CONDUCT.md). Report a problem to ksuroboticsteam@gmail.com.
