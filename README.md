# Command-Based Scheduler

An FRC/WPILib-style command-based framework for VEX V5 / VEX U robots on
[PROS](https://pros.cs.purdue.edu/): subsystems, commands, a scheduler and button bindings.
PROS is the only dependency.

If you know WPILib's command framework, this will feel familiar: subsystems own hardware,
commands read/act on subsystems, a scheduler resolves conflicts, and `robot.cpp` is your
`RobotContainer`.

This repo is the framework's source and a complete, buildable PROS project with the starter
code installed - it's where changes are built and tested before a release.

## Installing into a PROS project

The framework is distributed as PROS templates through this repo's `depot` branch:

```
pros c add-depot command-based-scheduler https://raw.githubusercontent.com/KSUBlackSquirrel/VexU-Code-Template/depot/stable.json
pros c apply command-based-scheduler
```

No release has been published yet, so the depot is empty. Until then, use this repo directly
(below).

Templates:

| Template | Contents |
|---|---|
| starter (default) | The library plus working starter code: `main.cpp`, `robot.cpp`, `auto.cpp`, `globals.h`, an example subsystem and command |
| minimum | The library and the minimum code needed to run it |
| extensions | Optional add-ons, e.g. the watchdog |

Library files are replaced when you upgrade. Starter code is copied once and never
overwritten - it's yours to change or delete.

## Working from this repo

1. **Use this template** (the green "Use this template" button on GitHub), or clone it.
2. Install the [PROS CLI](https://pros.cs.purdue.edu/v5/getting-started/installation.html) and
   the PROS VSCode extension.
3. Open the project folder in VSCode. Build with `pros make`, upload with `pros upload` (or the
   matching buttons in the PROS extension).
4. Read [`FRAMEWORK_GUIDE.md`](./FRAMEWORK_GUIDE.md) - it explains the framework, how to add a
   subsystem/command, and the conventions the codebase follows.
5. Start editing [`src/robot.cpp`](./src/robot.cpp) (subsystems, commands, bindings) and
   [`src/auto.cpp`](./src/auto.cpp) (the autonomous routine). Create new subsystems and
   commands with:
   ```
   make subsystem NAME=Intake
   make command NAME=SpinIntake SUBSYSTEM=Intake
   ```
   and delete the `example*` starter code once you have real ones.

## Layout

```
include/command-based-scheduler/   # Library headers - replaced on upgrade, don't edit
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

firmware/command-based-scheduler.mk      # The "make subsystem" / "make command" targets
firmware/command-based-scheduler-new.sh  # The generator they run
```

## Design notes

- Subsystems and commands are declared as plain global objects in `robot.cpp`, built in the
  same line they're declared - see the comment block at the top of `robot.cpp` and the
  "Declaring Subsystems and Commands" section of `FRAMEWORK_GUIDE.md` for why that's safe.
- Commands inherit from `CommandHelper<YourCommand>`, which makes the copies the scheduler
  runs - no `clone()` to write.
- Autonomous schedules commands rather than calling `pros::delay()` directly.
  `robotAutoInit()` in `src/auto.cpp` shows the pattern: build a
  `SequentialCommandGroup`/`ParallelCommandGroup` out of the same commands (or
  `subsystem.runFor(...)`/`runOnce(...)`/`runUntil(...)` one-liners) that drive teleop, and
  hand it to `Scheduler::getInstance().schedule(...)` once. Autonomous runs the same tested
  subsystem code as teleop.
- Library code never includes your files (`main.h`, `globals.h`), so everything in starter
  code can be changed or removed.

## License

MIT - see [`LICENSE`](./LICENSE).
