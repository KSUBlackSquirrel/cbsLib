# VexU Code Template

A starting point for VEX V5 / VEX U robot code on [PROS](https://pros.cs.purdue.edu/), built
around a small FRC/WPILib-style command-based framework (subsystems, commands, a scheduler,
button bindings) plus [LemLib](https://lemlib.readthedocs.io/) for drivetrain motion.

If you know WPILib's Java command framework, this will feel familiar: subsystems own hardware,
commands read/act on subsystems, a scheduler resolves conflicts, and `robot.cpp` is your
`RobotContainer`.

## Getting started

1. **Use this template** (the green "Use this template" button on GitHub), or clone it directly.
2. Install the [PROS CLI](https://pros.cs.purdue.edu/v5/getting-started/installation.html) and
   the PROS VSCode extension.
3. Open the project folder in VSCode. Build with `pros make`, upload with `pros upload` (or the
   matching buttons in the PROS extension).
4. Read [`FRAMEWORK_GUIDE.md`](./FRAMEWORK_GUIDE.md) - it explains the framework, how to add a
   subsystem/command, and the conventions the codebase follows.
5. Start editing [`src/robot.cpp`](./src/robot.cpp): that's the only file you need to touch to
   wire up your own subsystems, commands, and bindings. Copy
   [`include/custom/subsystem/template_subsystem.h`](./include/custom/subsystem/template_subsystem.h)
   and [`include/custom/command/template_command.h`](./include/custom/command/template_command.h)
   as starting points for your own hardware and behaviors, and delete the `TemplateSubsystem`/
   `TemplateCommand` example wiring in `robot.cpp` once you have real ones.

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
  robot.cpp                 # <-- you edit this: subsystems, commands, bindings, auto/teleop
  main.cpp                  # PROS entry points; wires robot.cpp into the competition states
  custom/                   # Framework implementation (.cpp side of the headers above)
```

## What's different from a typical PROS starter

- **No `std::unique_ptr`/`std::make_unique` boilerplate in `robot.cpp`.** Subsystems and
  commands are declared as plain global objects, built in the same line they're declared -
  see the comment block at the top of `robot.cpp` and the "Declaring Subsystems and Commands"
  section of `FRAMEWORK_GUIDE.md` for why that's safe here.
- **Autonomous should schedule commands, not call `pros::delay()` directly.** `robotAuto()` in
  `robot.cpp` shows the pattern: build a `SequentialCommandGroup`/`ParallelCommandGroup` out of
  the same commands (or `subsystem.runFor(...)`/`runOnce(...)`/`runUntil(...)` one-liners) that
  drive teleop, and hand it to `Scheduler::getInstance().schedule(...)` once. That way autonomous
  reuses tested subsystem code instead of a second, hand-tuned copy of the control logic.

## License

MIT - see [`LICENSE`](./LICENSE).
