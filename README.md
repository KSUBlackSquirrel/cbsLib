# VexU Code Template

A starting point for VEX V5 / VEX U robot code on [PROS](https://pros.cs.purdue.edu/), built
around a small FRC/WPILib-style command-based framework (subsystems, commands, a scheduler,
button bindings) plus [LemLib](https://lemlib.readthedocs.io/) for drivetrain motion.

If you know WPILib's Java command framework, this will feel familiar: subsystems own hardware,
commands read/act on subsystems, a scheduler resolves conflicts, and `robot.cpp` is your
`RobotContainer`.

## This repo vs. the `framework/` package

This repo is a complete, buildable PROS + LemLib project with the framework already installed.
It's the **reference project** used to build and validate changes to the framework.

[`framework/`](./framework/) is the **drop-in package** you install into a new project:
create it with PROS, add LemLib, then overlay the framework. See
[`framework/README.md`](./framework/README.md) for those steps and for updating an existing
project.

### Keeping the two in sync

Make framework changes here (build and test them on the robot), then run:

```
powershell -ExecutionPolicy Bypass -File scripts/sync-framework.ps1          # sync
powershell -ExecutionPolicy Bypass -File scripts/sync-framework.ps1 -Check   # report only; exits 1 if out of sync
```

The sync script hashes every file listed in `framework/manifest.json`, both here and in
`framework/files/`, and compares them against the hash recorded at the last sync:

- **Changed here:** copied into the package.
- **Edited directly in the package:** copied back here.
- **Changed on both sides:** reported as a conflict, and neither copy is touched.

New files under `include/custom/` or `src/custom/` are reported; add them to the package with
`-IncludeNew`. Bump the package version with `-Version 0.2.0`.

## Getting started (working directly from this repo)

1. **Use this template** (the green "Use this template" button on GitHub), or clone it directly.
2. Install the [PROS CLI](https://pros.cs.purdue.edu/v5/getting-started/installation.html) and
   the PROS VSCode extension.
3. Open the project folder in VSCode. Build with `pros make`, upload with `pros upload` (or the
   matching buttons in the PROS extension).
4. Read [`FRAMEWORK_GUIDE.md`](./FRAMEWORK_GUIDE.md) - it explains the framework, how to add a
   subsystem/command, and the conventions the codebase follows.
5. Start editing [`src/robot.cpp`](./src/robot.cpp) (subsystems, commands, bindings) and
   [`src/auto.cpp`](./src/auto.cpp) (the autonomous routine) - those are the files you touch to
   wire up your own robot. Copy
   [`include/custom/subsystem/template_subsystem.h`](./include/custom/subsystem/template_subsystem.h)
   and [`include/custom/command/template_command.h`](./include/custom/command/template_command.h)
   as starting points for your own hardware and behaviors, and delete the `TemplateSubsystem`/
   `TemplateCommand` example wiring in `robot.cpp`/`auto.cpp` once you have real ones.

## Layout

```
include/custom/          # Framework headers - read before modifying (see FRAMEWORK_GUIDE.md)
  command/commandBase.h     # CommandBase + WaitCommand/SequentialCommandGroup/etc.
  subsystem/subsystemBase.h # SubsystemBase
  scheduler.h                # Scheduler singleton
  controller.h                # Controller + button/joystick bindings
  globals.h                    # Your constants (motor ports, PID gains, ...) go here
  print.h                       # customPrint::printf() / screenPrint() helpers

src/
  robot.cpp                 # <-- you edit this: subsystems, commands, bindings
  auto.cpp                  # <-- you edit this: the autonomous routine
  main.cpp                  # PROS entry points; wires robot.cpp/auto.cpp into the competition states
  custom/                   # Framework implementation (.cpp side of the headers above)

framework/                  # Drop-in package generated from the files above (see framework/README.md)
scripts/sync-framework.ps1  # Syncs this repo <-> framework/ by hash
```

## Design notes

- Subsystems and commands are declared as plain global objects in `robot.cpp`, built in the
  same line they're declared - see the comment block at the top of `robot.cpp` and the
  "Declaring Subsystems and Commands" section of `FRAMEWORK_GUIDE.md` for why that's safe.
- Autonomous schedules commands rather than calling `pros::delay()` directly.
  `robotAutoInit()` in `src/auto.cpp` shows the pattern: build a
  `SequentialCommandGroup`/`ParallelCommandGroup` out of the same commands (or
  `subsystem.runFor(...)`/`runOnce(...)`/`runUntil(...)` one-liners) that drive teleop, and
  hand it to `Scheduler::getInstance().schedule(...)` once. Autonomous runs the same tested
  subsystem code as teleop.

## License

MIT - see [`LICENSE`](./LICENSE).
