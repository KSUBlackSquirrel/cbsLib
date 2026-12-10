# Installation

cbsLib is distributed as PROS templates. You need the [PROS CLI](https://pros.cs.purdue.edu/v5/getting-started/installation.html) (the PROS VSCode extension includes it) and a project on PROS kernel 4.2.3 or newer. Run the commands below in the PROS integrated terminal.

## Depot install (recommended)

A depot tells the PROS CLI where to find a template and its new versions. Add the cbsLib depot once per computer, then install into a project:

```
pros c add-depot command-based-scheduler https://raw.githubusercontent.com/KSUBlackSquirrel/cbsLib/depot/stable.json
pros c new-project my-robot v5     # or use an existing project
cd my-robot
pros c apply command-based-scheduler   # short name: cbs. Installs the library and starter code
make cbs-patch                         # one-time setup, see below
```

Build and upload the project as usual (`pros mu`, or the PROS extension's buttons).

### Beta depot

New versions are published to the beta depot first. To try them, add it next to the stable one:

```
pros c add-depot command-based-scheduler-beta https://raw.githubusercontent.com/KSUBlackSquirrel/cbsLib/depot/beta.json
```

> **Warning:** beta versions may not be fully tested or documented yet. Don't switch to one right before a competition.

## Manual install

Every release on the [Releases page](https://github.com/KSUBlackSquirrel/cbsLib/releases) has the template zips attached. Download the one you want, then from your project folder:

```
pros c fetch command-based-scheduler@0.4.1.zip   # short name: cbs@0.4.1.zip
pros c apply command-based-scheduler             # short name: cbs
make cbs-patch
```

## Choosing a template

| Template | Short name | What it installs |
|---|---|---|
| `command-based-scheduler` | `cbs` | The library plus working starter code: `robot.cpp`, `auto.cpp`, `globals.h`, an example subsystem and an example command |
| `command-based-scheduler-minimum` | `cbsm` | The library plus blank `robot.cpp`, `auto.cpp` and `globals.h`, and blank subsystem and command files to copy |
| `command-based-scheduler-watchdog` | `cbsw` | The [Watchdog](Watchdog.md) extension, added on top of either of the above |

The short names are the same templates under a second name, so `pros c apply cbs` and `pros c apply command-based-scheduler` do the same thing. Install exactly one of `cbs` or `cbsm` per project. New teams should start with `cbs`: the tutorials use its starter code.

## make cbs-patch

`make cbs-patch` is a one-time setup step after the first install. It:

- replaces PROS's demo `src/main.cpp` and `include/main.h` with the framework's versions, which start the scheduler
- removes PROS's other unused `main` files
- creates `include/subsystems/`, `include/commands/`, `src/subsystems/` and `src/commands/`

It refuses to replace a `main.cpp` that isn't PROS's demo, so it never deletes your code. If you already wrote code in `main.cpp`, move it somewhere else, then run `make cbs-patch FORCE=1`. Running it in a project that's already patched does nothing.

Until a project is patched, every build prints a warning that nothing starts the scheduler.

## Extensions

Extensions add optional features. Apply them on top of any install, before or after `make cbs-patch`:

```
pros c apply command-based-scheduler-watchdog   # short name: cbsw
```

An extension only adds its own files under `include/command-based-scheduler/extensions/`. It never changes your code or the library, and does nothing until you turn it on in your code. See [Watchdog](Watchdog.md).

## Next steps

Continue with [Tutorial 1: Getting Started](Tutorial-1-Getting-Started.md). When a new version comes out, see [Upgrading](Upgrading.md).
