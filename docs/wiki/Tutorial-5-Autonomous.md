# Tutorial 5: Autonomous

An autonomous routine is a list of commands, built from the same subsystems you drive with. In this tutorial you'll make a short routine with the drivetrain and intake from the earlier tutorials.

## Open auto.cpp

The routine goes in `src/auto.cpp`. At the top, include your subsystems and commands, and declare them `extern` so this file can use the ones from `robot.cpp`:

```cpp
#include "main.h"
#include "subsystems/driveSubsystem.h"
#include "subsystems/intakeSubsystem.h"
#include "commands/spinIntakeCommand.h"

extern DriveSubsystem driveSub;
extern IntakeSubsystem intakeSub;
extern SpinIntakeCommand spinIntakeCmd;
```

## Build the routine

Put this in `robotAutoInit()`, which runs once when autonomous starts. It drives forward, pauses, drives slowly while running the intake, then stops:

```cpp
void robotAutoInit() {
    static WaitCommand settle{0.25};

    static ParallelCommandGroup driveAndIntake(
        driveSub.runFor([] { driveSub.tankDrive(40, 40); }, 2.0).get(),
        spinIntakeCmd.withTimeout(2.0).get());

    static SequentialCommandGroup autoRoutine(
        driveSub.runFor([] { driveSub.tankDrive(80, 80); }, 1.0).get(),   // forward for 1s
        &settle,                                                          // pause
        &driveAndIntake,                                                  // drive and intake for 2s
        driveSub.runOnce([] { driveSub.stop(); }).get()                   // stop
    );

    Scheduler::getInstance().schedule(&autoRoutine);
}
```

A few things to note:

- **`SequentialCommandGroup` runs commands one after another. `ParallelCommandGroup` runs them at the same time.**
- **Commands running at the same time must use different subsystems.** Two drivetrain commands in one `ParallelCommandGroup` stops the program with a `FATAL` message.
- **`withTimeout(2.0)`** stops `spinIntakeCmd` after 2 seconds, since it never stops on its own.

## Run it

Build and upload, then start autonomous with a competition switch or field control:

```
pros mu
```

Each time autonomous starts, the routine runs again from the beginning.

## Learn more

- [Command Compositions](Command-Compositions.md): command groups, `withTimeout()` and the other decorators
- [Subsystems](Subsystems.md#command-factory-methods): `runFor()`, `runOnce()` and `runUntil()`
- [Structuring a Project](Structuring-a-Project.md#autocpp-the-autonomous-routine): how `auto.cpp` fits into the project

You've built a complete robot program. Keep going with the [Command-Based Programming](What-Is-Command-Based.md) pages, starting with [Commands](Commands.md).
