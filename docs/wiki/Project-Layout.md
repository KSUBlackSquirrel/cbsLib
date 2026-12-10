# Project Layout

This is what a project looks like after `pros c apply command-based-scheduler` and `make cbs-patch`. Files marked **library** belong to cbsLib and are replaced on upgrade; everything else is yours.

```
include/
├── command-based-scheduler/       # library: don't edit
│   ├── api.h                      # single include for the whole library
│   ├── commandBase.h              # CommandBase, CommandHelper, built-in commands, groups
│   ├── subsystemBase.h            # SubsystemBase and its command factory methods
│   ├── controller.h               # Controller and button/joystick bindings
│   ├── scheduler.h                # Scheduler and LoopMonitor
│   ├── templates/
│   │   ├── template_subsystem.h   # blank subsystem used by "make subsystem"
│   │   └── template_command.h     # blank command used by "make command"
│   └── extensions/
│       └── watchdog.h             # only with the watchdog extension (cbsw)
│
├── subsystems/
│   ├── example_subsystem.h        # starter code
│   └── intakeSubsystem.h          # your subsystems
│
├── commands/
│   ├── example_command.h          # starter code
│   └── spinIntakeCommand.h        # your commands
│
├── globals.h                      # your constants
└── main.h                         # includes PROS, the library and globals.h

src/
├── command-based-scheduler/       # library: don't edit
├── main.cpp                       # PROS entry points, installed by make cbs-patch
├── robot.cpp                      # your subsystems, commands and bindings
├── auto.cpp                       # your autonomous routine
├── subsystems/                    # .cpp files for large subsystems (optional)
└── commands/                      # .cpp files for large commands (optional)

firmware/
├── command-based-scheduler.mk     # library: the make targets
└── command-based-scheduler/       # library: the scripts behind them
```

## What belongs to whom

**Library files** (`include/command-based-scheduler/`, `src/command-based-scheduler/`, `firmware/command-based-scheduler*`) are replaced by `make cbs-upgrade`. Every build warns if one of them was edited. See [Upgrading](Upgrading.md#edited-library-files).

**Starter code** (`robot.cpp`, `auto.cpp`, `globals.h`, the `example_*` files) is copied in once and never overwritten. Change or delete any of it. Library code never includes your files, so removing the examples won't break anything.

**`main.cpp` and `main.h`** are installed by `make cbs-patch` and belong to you from then on.

The minimum template (`cbsm`) has the same layout, with blank `robot.cpp`, `auto.cpp` and `globals.h`, and blank `template_subsystem.h` and `template_command.h` copies in `include/subsystems/` and `include/commands/` instead of the examples.

See [Structuring a Project](Structuring-a-Project.md) for how these files work together.
