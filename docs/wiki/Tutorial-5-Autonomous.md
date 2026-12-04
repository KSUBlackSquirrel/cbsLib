# Tutorial 5: Autonomous

In cbsLib, autonomous doesn't call motors and `pros::delay()` directly. Instead you build a routine out of commands, the same tested commands that run during driver control, and schedule it once. This tutorial builds a short routine with the drivetrain and intake from the earlier tutorials.

## Where autonomous lives

The routine goes in `src/auto.cpp`, which has two functions:

| Function | When it runs |
|---|---|
| `robotAutoInit()` | Once, right when autonomous starts. Build and schedule the routine here. |
| `robotAuto()` | Every loop during autonomous. Use it for telemetry only: the scheduler is already running the routine. |

Subsystems and commands are declared in `robot.cpp`. To use them in `auto.cpp`, include their headers and declare them `extern`:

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

Drive forward, pause, then drive slowly while running the intake, then stop:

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

How it fits together:

- **`SequentialCommandGroup`** runs its commands one after another. **`ParallelCommandGroup`** runs them all at once and finishes when the last one does. See [Command Compositions](Command-Compositions.md).
- **`runFor()`, `runOnce()` and `runUntil()`** build small commands from a lambda. See [Subsystems](Subsystems.md#command-factory-methods).
- **`withTimeout(2.0)`** makes `spinIntakeCmd`, which never finishes on its own, stop after 2 seconds.
- **Groups copy the commands you give them**, so passing temporary commands from `.get()` is safe, and the same command can also stay bound to a button.
- The groups are `static` so they're built once, the first time autonomous runs.

> **Important:** commands in a `ParallelCommandGroup` must each use a different subsystem. Two commands that need the drivetrain can't run at the same time, and building such a group stops the program with a `FATAL` message on the brain screen.

## Running it

Run autonomous with a competition switch or field control. Each time autonomous starts, `robotAutoInit()` runs again and schedules a fresh run of the routine, so you can test it repeatedly without rebooting. When autonomous ends, the scheduler cancels the routine and the default commands take over again.

## Next steps

You've built a complete robot program. To go deeper, read the [Command-Based Programming](What-Is-Command-Based.md) pages, starting with [Commands](Commands.md).
