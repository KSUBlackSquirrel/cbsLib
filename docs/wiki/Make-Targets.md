# Make Targets

cbsLib adds these targets to your project's `make`. Run them from the project folder, in the PROS terminal.

| Command | What it does |
|---|---|
| `make cbs-patch` | One-time setup after installing. See [Installation](Installation.md#make-cbs-patch). |
| `make cbs-upgrade` | Upgrades the library and every installed extension. See [Upgrading](Upgrading.md). |
| `make subsystem NAME=...` | Creates a subsystem from the template |
| `make command NAME=... [SUBSYSTEM=...]` | Creates a command from the template |

## make subsystem

```
make subsystem NAME=Intake
```

- Creates `include/subsystems/intakeSubsystem.h` with a class `IntakeSubsystem`. `Subsystem` is added to the name if you leave it off, so `NAME=Intake` and `NAME=IntakeSubsystem` do the same thing.
- Adds `#include "subsystems/intakeSubsystem.h"` to `src/robot.cpp`, above the `cbs:includes` comment.
- Adds the declaration `IntakeSubsystem intakeSub;` above the `cbs:subsystems` comment.

## make command

```
make command NAME=SpinIntake SUBSYSTEM=Intake
make command NAME=Rumble
```

- Creates `include/commands/spinIntakeCommand.h` with a class `SpinIntakeCommand`. `Command` is added to the name if you leave it off.
- With `SUBSYSTEM`, the command takes a pointer to that subsystem and requires it, and is declared as `SpinIntakeCommand spinIntakeCmd{&intakeSub};`. The subsystem must already exist (create it with `make subsystem` first).
- Without `SUBSYSTEM`, the command has no requirements and no constructor arguments, and is declared as `RumbleCommand rumbleCmd;`.
- Adds the `#include` above `cbs:includes` and the declaration above `cbs:commands` in `src/robot.cpp`.
- Prints a suggested binding. Bindings are up to you: add one to `configureBindings()`.

## Rules for both

- Names may use letters, digits and `_`, and must start with a letter.
- The generator never overwrites an existing file.
- If one of the `cbs:` marker comments is missing from `robot.cpp`, the generator prints the line to add yourself instead.

## Turning off robot.cpp edits

To have the generators only create the file and print the lines for you to add, put this in your project's `Makefile`:

```make
CBS_AUTO_REGISTER:=0
```

## Build warnings

Two warnings come from cbsLib during a normal build:

- **"nothing in src/ starts the scheduler"**: the project hasn't been set up yet. Run `make cbs-patch`.
- **"library files changed since they were installed"**: a file under `command-based-scheduler/` was edited. See [Upgrading](Upgrading.md#edited-library-files).
