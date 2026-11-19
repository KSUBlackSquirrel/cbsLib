# Command-Based Scheduler

An FRC/WPILib-style command-based framework for VEX V5 / VEX U robots on [PROS](https://pros.cs.purdue.edu/): subsystems, commands, a scheduler and button bindings. PROS is the only dependency.

If you know WPILib's command framework, this feels familiar: subsystems own hardware, commands read and act on subsystems, a scheduler resolves conflicts, and `robot.cpp` is your `RobotContainer`.

This repo is the framework's source and a PROS project with the starter code installed (see [Developing the library](#developing-the-library) to set up a clone). Changes are built and tested here before a release.

## Installing into a PROS project

The framework is distributed as PROS templates through this repo's `depot` branch:

```
pros c add-depot command-based-scheduler https://raw.githubusercontent.com/KSUBlackSquirrel/cbsLib/depot/stable.json
pros c new-project my-robot v5
cd my-robot
pros c apply cbs          # or: pros c apply command-based-scheduler
make cbs-patch
```

`cbs`, `cbsm` and `cbsw` are short names for `command-based-scheduler`, `command-based-scheduler-minimum` and `command-based-scheduler-watchdog`: the same templates under a second name.

`make cbs-patch` is a one-time setup step. It replaces PROS's demo `src/main.cpp` and `include/main.h` with the framework's, removes PROS's other unused `main` files, and creates `include/subsystems/`, `include/commands/`, `src/subsystems/` and `src/commands/`. It refuses to replace a `main.cpp` that isn't PROS's demo (move your code out of it, then run `make cbs-patch FORCE=1`), and does nothing in a project that is already patched. In a project that isn't patched, every build warns that nothing starts the scheduler.

| Template | Short name | Contents |
|---|---|---|
| `command-based-scheduler` | `cbs` | The library plus working starter code: `robot.cpp`, `auto.cpp`, `globals.h`, an example subsystem and command |
| `command-based-scheduler-minimum` | `cbsm` | The library plus blank `robot.cpp`, `auto.cpp`, `globals.h`, and blank template copies in `include/subsystems/` and `include/commands/` |
| `command-based-scheduler-watchdog` | `cbsw` | Extension: reports slow scheduler loops. Install with `pros c apply cbsw` |

Starter and minimum install the same `main.cpp`/`main.h` through `make cbs-patch`. A project has exactly one of the four starter/minimum names installed.

### Getting started

1. Read [`FRAMEWORK_GUIDE.md`](./FRAMEWORK_GUIDE.md). It explains the framework, how to add a subsystem or command, and the conventions the codebase follows.
2. Start editing `src/robot.cpp` (subsystems, commands, bindings) and `src/auto.cpp` (the autonomous routine). Create new subsystems and commands with:

   ```
   make subsystem NAME=Intake
   make command NAME=SpinIntake SUBSYSTEM=Intake
   ```

   and delete the `example*` starter code once you have real ones.

### Extensions

Extensions add onto any existing install (starter or minimum, before or after `make cbs-patch`) and never change your files or the patch. Apply as many as you need on top:

```
pros c apply cbsm         # or cbs
make cbs-patch
pros c apply cbsw         # any extension, any time
```

Each extension adds only its own files under `include/command-based-scheduler/extensions/`, and does nothing until you turn it on in your code (see the extension's header, or [`FRAMEWORK_GUIDE.md`](./FRAMEWORK_GUIDE.md#extensions)). `make cbs-upgrade` upgrades them along with the library.

### Upgrading

```
make cbs-upgrade
```

upgrades the library and every installed extension to the newest version in the PROS cache (`pros c upgrade` for each Command-Based Scheduler template in `project.pros`). An upgrade replaces the library files (everything under `command-based-scheduler/`). Starter code, `main.cpp`/`main.h` and anything else you wrote stay untouched.

Library files are not meant to be edited. Each template ships a checksum list of its library files (`firmware/command-based-scheduler/*.cksum`), and:

- every build warns about library files that changed since they were installed
- `make cbs-upgrade` stops and lists them, so nothing is lost. Move the changes into your own files, or run `make cbs-upgrade FORCE=1` to copy the edited files into `cbs-backup/<date-time>/` and upgrade anyway.

Line ending changes don't count as edits. `pros c upgrade cbs` still works on its own, but replaces edited library files without checking.

### Building the templates

```
make template
```

builds every template zip (including the `cbs`/`cbsm`/`cbsw` short names) into `template/`, from the file lists in the `Makefile`.

### Releasing

1. Set `VERSION:=` in the `Makefile` to the new version and commit it.
2. Publish a GitHub Release tagged `v<VERSION>` (e.g. `v0.4.1`). Tick "Set as a pre-release" to publish it as a beta first.
3. To promote a tested beta, edit its release, untick "Set as a pre-release" and save.

The [Release workflow](.github/workflows/release.yml) builds and tests every template, attaches the zips to the release, and adds them to the `depot` branch: `beta.json` for a pre-release, `stable.json` for a release. Promoting a beta adds the zips already attached to it to `stable.json` without building again, and it stays in `beta.json` too. The workflow stops without publishing anything when the tag doesn't match `VERSION`.

GitHub runs the Release workflow as it was at the release's tagged commit. To use the current workflow for an older release (for example to promote a beta tagged before a workflow fix), open the Release workflow on the Actions tab, choose "Run workflow" and enter the tag: it adds that release's attached zips to `beta.json` or `stable.json`, whichever matches the release.

To try a beta, add the beta depot next to the stable one:

```
pros c add-depot command-based-scheduler-beta https://raw.githubusercontent.com/KSUBlackSquirrel/cbsLib/depot/beta.json
```

The [CI workflow](.github/workflows/ci.yml) runs the same build and tests on every push and pull request.

### Testing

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
| `test_source.py` | Repo rules: library code includes only itself and PROS, the generator's markers and template lines exist, shipped scripts stay portable `sh`, doc style | |

A test whose tool isn't installed is skipped locally and fails in CI. Tests that install templates add them to the PROS cache and remove them when the run ends.

## Developing the library

This repo is for working on the framework itself. To use it on a robot, install it into your own PROS project from the depot (see [Installing into a PROS project](#installing-into-a-pros-project)); a copy of this repo can't be upgraded with `make cbs-upgrade`.

### Setting up a fresh clone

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

### Trying the starter code

The starter project in this repo builds and uploads like any PROS project (`pros make`, `pros upload`, or the PROS extension's buttons). Start in [`src/robot.cpp`](./src/robot.cpp) (subsystems, commands, bindings) and [`src/auto.cpp`](./src/auto.cpp) (the autonomous routine), and see [`FRAMEWORK_GUIDE.md`](./FRAMEWORK_GUIDE.md) for how the framework works.

## Layout

```
include/command-based-scheduler/   # Library headers: replaced on upgrade, don't edit
  api.h                            # Single include for the whole library
  scheduler.h                      # Scheduler singleton + LoopMonitor hook
  controller.h                     # Controller + button/joystick bindings
  commandBase.h                    # CommandBase, CommandHelper, WaitCommand, command groups, ...
  subsystemBase.h                  # SubsystemBase + runOnce()/run()/runFor()/runUntil()
  templates/                       # Blank subsystem/command used by "make subsystem/command"
  extensions/watchdog.h            # Optional: reports slow scheduler loops
src/command-based-scheduler/       # Library implementation

include/main.h                     # Includes the library and globals.h
include/globals.h                  # Your constants (motor ports, PID gains, ...)
include/subsystems/                # Your subsystems (example_subsystem.h to start)
include/commands/                  # Your commands (example_command.h to start)
src/robot.cpp                      # <-- you edit this: subsystems, commands, bindings
src/auto.cpp                       # <-- you edit this: the autonomous routine
src/main.cpp                       # PROS entry points; runs robot.cpp/auto.cpp in each competition state

firmware/command-based-scheduler.mk  # The "make cbs-patch" / "make cbs-upgrade" / "make subsystem" / "make command" targets
firmware/command-based-scheduler/    # The scripts they run (new.sh, patch.sh, edits.sh, upgrade.sh), plus the main.cpp/main.h copies and checksum lists added when packaging

variants/minimum/                  # Blank robot.cpp/auto.cpp/globals.h the minimum template installs in place of the starter code

tests/                             # Test suite: uv run tests/run_all.py
.github/                           # CI and release workflows, and the depot updater they run
```

## Design notes

- Subsystems and commands are plain global objects in `robot.cpp`, built in the same line they're declared. The comment block at the top of `robot.cpp` and the "Declaring Subsystems and Commands in robot.cpp" section of `FRAMEWORK_GUIDE.md` explain why that's safe.
- Commands inherit from `CommandHelper<YourCommand>`, which makes the copies the scheduler runs, so there's no `clone()` to write.
- Autonomous schedules commands rather than calling `pros::delay()` directly. `robotAutoInit()` in `src/auto.cpp` shows the pattern: build a `SequentialCommandGroup`/`ParallelCommandGroup` out of the same commands (or `subsystem.runFor(...)`/`runOnce(...)`/`runUntil(...)` one-liners) that drive teleop, and hand it to `Scheduler::getInstance().schedule(...)` once. Autonomous runs the same tested subsystem code as teleop.
- Library code never includes your files (`main.h`, `globals.h`), so everything in starter code can be changed or removed.

## Contributing

Contributions are welcome. See [`CONTRIBUTING.md`](./CONTRIBUTING.md) for how to set up, the rules for library code and how pull requests are reviewed. Ask questions in [Discussions](https://github.com/KSUBlackSquirrel/cbsLib/discussions).

## License

MIT, see [`LICENSE`](./LICENSE).
