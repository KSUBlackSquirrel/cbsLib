# Contributing to the Command-Based Scheduler

Thanks for helping out. This covers where to ask questions, how to set up the repo, how to test and release, and how to get a change merged. For how to *use* cbsLib, see the [wiki](https://github.com/KSUBlackSquirrel/cbsLib/wiki).

## Questions, ideas and bugs

Ask questions and share ideas in [Discussions](https://github.com/KSUBlackSquirrel/cbsLib/discussions). Use [Issues](https://github.com/KSUBlackSquirrel/cbsLib/issues) for bugs and for feature requests that are ready to be worked on. The issue forms ask for what a maintainer needs to reproduce a problem, so please fill them in.

## What this repo is

This repo is the framework's source, and also a PROS project with the starter code installed, so changes are built and tested here before a release. It's for working on cbsLib itself: to use cbsLib on a robot, install it into your own project from the depot (see [Installation](https://github.com/KSUBlackSquirrel/cbsLib/wiki/Installation)). A copy of this repo can't be upgraded with `make cbs-upgrade`.

## Setting up a fresh clone

The PROS kernel and LVGL aren't committed to this repo, so a fresh clone doesn't build until `make setup` installs them.

1. Install the [PROS CLI](https://pros.cs.purdue.edu/v5/getting-started/installation.html) and the Arm toolchain. The PROS VSCode extension installs both. CI uses fixed versions, listed in [`.github/actions/setup-pros/action.yml`](.github/actions/setup-pros/action.yml).
2. Install [uv](https://docs.astral.sh/uv/) to run the tests, plus the tools in the "Needs" column under [Testing](#testing) for the tests you want to run.
3. Clone, set up and build:

   ```
   git clone https://github.com/KSUBlackSquirrel/cbsLib.git
   cd cbsLib
   make setup                       # installs the PROS kernel and LVGL
   make                             # builds the starter project
   uv run tests/run_all.py --fast   # quick check
   ```

`make setup` applies `kernel@$(CBS_DEV_KERNEL)` and `liblvgl@$(CBS_DEV_LVGL)` (set in the `Makefile`) from the PROS CLI, downloading them the first time. That installs `common.mk`, `include/api.h`, `include/pros/`, `include/liblvgl/`, `firmware/*.a` and `firmware/v5*.ld`, all in `.gitignore`. PROS rewrites `.gitignore` and `project.pros` when it applies a template, so `make setup` puts both back afterwards. Running it again is safe.

To move to a newer kernel, run `pros c apply kernel@<version>` (it updates `project.pros`), undo its `.gitignore` change with `git checkout .gitignore`, set `CBS_DEV_KERNEL` in the `Makefile` to match (and `CBS_KERNELS` if the templates need the newer kernel), then run the full tests.

The starter project builds and uploads like any PROS project (`pros make`, `pros upload`, or the PROS extension's buttons), so you can try changes on a robot.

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
- Names follow the [naming conventions](https://github.com/KSUBlackSquirrel/cbsLib/wiki/Naming-Conventions).
- New or changed behavior comes with a test in `tests/host/scheduler_tests.cpp`, which `tests/test_scheduler.py` runs.
- A change to how teams use the framework also updates the wiki pages in [`docs/wiki/`](docs/wiki/), and the starter code (`src/robot.cpp`, `src/auto.cpp`, `variants/minimum/`) if it shows the old way.

## Design notes

- Subsystems and commands are plain global objects in `robot.cpp`, built in the same line they're declared. `SubsystemBase` and `Controller` queue themselves until `Scheduler::begin()` registers them; the comment block at the top of `robot.cpp` and the wiki's [Structuring a Project](https://github.com/KSUBlackSquirrel/cbsLib/wiki/Structuring-a-Project) page explain why that's safe.
- Commands inherit from `CommandHelper<YourCommand>`, which makes the copies the scheduler runs, so there's no `clone()` to write.
- Autonomous schedules commands rather than calling `pros::delay()` directly. `robotAutoInit()` in `src/auto.cpp` builds a command group out of the same commands that drive teleop and schedules it once, so autonomous runs the same tested subsystem code as teleop.
- Library code never includes the team's files (`main.h`, `globals.h`), so everything in starter code can be changed or removed.

## Repo layout

```
include/command-based-scheduler/   # Library headers: replaced on upgrade
  api.h                            # Single include for the whole library
  scheduler.h                      # Scheduler singleton + LoopMonitor hook
  controller.h                     # Controller + button/joystick bindings
  commandBase.h                    # CommandBase, CommandHelper, WaitCommand, command groups, ...
  subsystemBase.h                  # SubsystemBase + runOnce()/run()/runFor()/runUntil()
  templates/                       # Blank subsystem/command used by "make subsystem/command"
  extensions/watchdog.h            # Optional: reports slow scheduler loops
src/command-based-scheduler/       # Library implementation

include/main.h                     # Includes the library and globals.h
include/globals.h                  # Starter constants (motor ports, PID gains, ...)
include/subsystems/                # Starter subsystem (example_subsystem.h)
include/commands/                  # Starter command (example_command.h)
src/robot.cpp                      # Starter subsystems, commands and bindings
src/auto.cpp                       # Starter autonomous routine
src/main.cpp                       # PROS entry points; runs robot.cpp/auto.cpp in each competition state

firmware/command-based-scheduler.mk  # The "make cbs-patch" / "make cbs-upgrade" / "make subsystem" / "make command" targets
firmware/command-based-scheduler/    # The scripts they run (new.sh, patch.sh, edits.sh, upgrade.sh), plus the main.cpp/main.h copies and checksum lists added when packaging

variants/minimum/                  # Blank robot.cpp/auto.cpp/globals.h the minimum template installs in place of the starter code

docs/wiki/                         # The wiki, published to the GitHub Wiki on push to stable
tests/                             # Test suite: uv run tests/run_all.py
.github/                           # CI, release and wiki workflows, and the depot updater
```

## Testing

```
uv run tests/run_all.py            # everything
uv run tests/run_all.py --fast     # skip the tests that install templates into PROS projects
uv run tests/run_all.py -k depot   # any pytest option
```

[uv](https://docs.astral.sh/uv/) installs pytest on the fly. Each file in `tests/` covers one part of the repo:

| File | Covers | Needs |
|---|---|---|
| `test_scheduler.py` | Library behavior: scheduling, requirements, default commands, groups, decorators, bindings, loop monitoring. Built from `tests/host/` with a desktop compiler and stand-in PROS headers, one process per test | `g++` |
| `test_generator.py` | `make subsystem` / `make command` | `sh`, `make` |
| `test_patch.py` | `make cbs-patch` | `sh`, `make` |
| `test_edits.py` | Library edit detection: the checksum lists, the build warning and `make cbs-upgrade`, against a stand-in PROS CLI | `sh`, `make` |
| `test_compile.py` | Library headers, templates, the watchdog, the minimum variant and generated code compile for the V5 | Arm toolchain |
| `test_packaging.py` | What `make template` puts in each zip | PROS CLI |
| `test_install.py` | Each template in a fresh PROS project: patch, generators, full builds, the watchdog, edit detection, upgrades | PROS CLI, Arm toolchain |
| `test_depot.py` | The depot updater the release workflow runs | |
| `test_source.py` | Repo rules: library code includes only itself and PROS, the generator's markers and template lines exist, shipped scripts stay portable `sh`, doc style, wiki links and sidebar | |

A test whose tool isn't installed is skipped locally and fails in CI. Tests that install templates add them to the PROS cache and remove them when the run ends. The [CI workflow](.github/workflows/ci.yml) runs every test on every push and pull request.

## Writing docs

User documentation lives in the wiki, whose source is [`docs/wiki/`](docs/wiki/). The [Wiki workflow](.github/workflows/wiki.yml) publishes it to the GitHub Wiki on every push to `stable` that changes it, so edit the files there, never the wiki on github.com: the next publish replaces web edits.

- One file per page. The file name is the page name with hyphens for spaces (`Command-Compositions.md` is the "Command Compositions" page).
- Link to other pages as `[text](Page-Name.md)`. Publishing removes the `.md`, and `tests/test_source.py` checks every link points at a page that exists.
- Add every new page to `_Sidebar.md`; the tests check that too.

The wiki pages and the Markdown files in the repo root follow the style `tests/test_source.py` checks: one line per paragraph, and no em dashes, en dashes or spaced hyphens used as dashes in prose.

## Building the templates

```
make template
```

builds every template zip (including the `cbs`/`cbsm`/`cbsw` short names) into `template/`, from the file lists in the `Makefile`.

## Releasing

Releases are made by maintainers. Don't change `VERSION` in the `Makefile` in a pull request.

1. Set `VERSION:=` in the `Makefile` to the new version and commit it.
2. Publish a GitHub Release tagged `v<VERSION>` (e.g. `v0.4.1`). Tick "Set as a pre-release" to publish it as a beta first.
3. To promote a tested beta, edit its release, untick "Set as a pre-release" and save.

The [Release workflow](.github/workflows/release.yml) builds and tests every template, attaches the zips to the release, and adds them to the `depot` branch: `beta.json` for a pre-release, `stable.json` for a release. Promoting a beta adds the zips already attached to it to `stable.json` without building again, and it stays in `beta.json` too. The workflow stops without publishing anything when the tag doesn't match `VERSION`.

GitHub runs the Release workflow as it was at the release's tagged commit. To use the current workflow for an older release (for example to promote a beta tagged before a workflow fix), open the Release workflow on the Actions tab, choose "Run workflow" and enter the tag: it adds that release's attached zips to `beta.json` or `stable.json`, whichever matches the release.

## Code of conduct

Everyone taking part in this project follows the [Code of Conduct](.github/CODE_OF_CONDUCT.md). Report a problem to ksuroboticsteam@gmail.com.
