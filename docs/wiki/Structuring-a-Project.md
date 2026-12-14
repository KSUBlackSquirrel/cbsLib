# Structuring a Project

A cbsLib project has the same shape as a WPILib command-based project. This page explains what goes where, and the few rules that keep it working. It follows WPILib's [Structuring a Command-Based Robot Project](https://docs.wpilib.org/en/stable/docs/software/commandbased/structuring-command-based-project.html).

| cbsLib | WPILib | Role |
|---|---|---|
| `src/main.cpp` | `Robot` | Starts the scheduler and runs it in each competition state. You rarely edit it. |
| `src/robot.cpp` | `RobotContainer` | Declares the controller, subsystems and commands, and binds buttons |
| `src/auto.cpp` | `getAutonomousCommand()` | The autonomous routine |
| `include/globals.h` | `Constants` | Ports, gear ratios, speeds, tuning values |
| `include/subsystems/` | `subsystems` package | One file per subsystem |
| `include/commands/` | `commands` package | One file per command |

## main.cpp: the PROS entry points

`main.cpp` connects PROS's competition functions to your code. Like WPILib's `Robot` class, it's mostly empty, because the scheduler does the work:

| PROS function | What runs |
|---|---|
| `initialize()` | Starts the scheduler (`Scheduler::begin()`), then calls `robotInit()` and `configureBindings()` once |
| `disabled()` | `robotDisabled()` every loop |
| `competition_initialize()` | `robotCompInit()` every loop |
| `autonomous()` | `robotAutoInit()` once, then `robotAuto()` every loop |
| `opcontrol()` | `robotTeleop()` every loop |

In every state, the scheduler runs every 20 milliseconds (about 50 times a second). Entering a new state cancels every running command, so nothing carries over from autonomous into driver control. While the robot is disabled, commands are cancelled and can't be scheduled unless they're marked to run when disabled (see [Commands](Commands.md#interruption-and-disabled-behavior)).

`main.cpp` is installed by `make cbs-patch` and belongs to you, but it rarely needs changes.

## robot.cpp: declaring everything

Subsystems and commands are plain global objects, built in the same line they're declared:

```cpp
Controller controller(global::drive::kMainControllerID);

IntakeSubsystem intakeSub;                   // built immediately
SpinIntakeCommand spinIntakeCmd{&intakeSub}; // built immediately, takes a pointer

auto outtakeCmd = intakeSub.run([] { intakeSub.outtake(); });
```

Wherever the framework wants a pointer (a binding, a command group, `Scheduler::schedule()`), take the address with `&`, or use `.get()` for commands held with `auto`.

`make subsystem` and `make command` add their declarations above the `cbs:subsystems` and `cbs:commands` marker comments in `robot.cpp`, and their `#include` above `cbs:includes`. Keep those three comments where they are.

Include subsystem and command headers at the top of the files that use them (`robot.cpp`, `auto.cpp`), not in `main.h`.

### Why this works

These objects are constructed before `main()` runs; that's how C++ global objects work. At that point the scheduler hasn't started, so `SubsystemBase` and `Controller` add themselves to a waiting list, and `Scheduler::begin()` registers everything on the list at the top of `initialize()`. By the time `robotInit()` and `configureBindings()` run, every subsystem, command and controller is built and registered, with nothing extra for you to do.

### Declare things in dependency order

A command's constructor takes a pointer to its subsystems, so each subsystem must be declared **above** the commands that use it, and the controller above any command that reads it. The compiler enforces this: using a name before it's declared is a compile error, not a crash.

### Default commands belong in robotInit()

`setDefaultCommand()` does nothing until the scheduler has started, and it hasn't started yet while the global declarations run. Always set default commands inside `robotInit()`:

```cpp
DriveSubsystem driveSub;
TankDriveCommand tankDriveCmd{&driveSub, &controller};

void robotInit() {
    driveSub.setDefaultCommand(&tankDriveCmd);   // correct: the scheduler exists now
}
```

### The lifecycle functions

| Function | Use it for |
|---|---|
| `robotInit()` | Default commands, sensor calibration, one-time setup |
| `configureBindings()` | Button and joystick bindings |
| `robotDisabled()` | Status displays while disabled. Nothing should cause movement while disabled. |
| `robotCompInit()` | Competition-only setup like an autonomous selector. Only runs when connected to a competition switch or field control. |
| `robotTeleop()` | Telemetry and debugging only |

Keep control logic out of `robotTeleop()`. Reading the controller and moving motors there bypasses the scheduler, so nothing stops it from fighting a command for the same motors. Put that logic in a command and bind it or make it a default command.

## auto.cpp: the autonomous routine

Autonomous has its own file so a long routine doesn't clutter `robot.cpp`. `robotAutoInit()` runs once when autonomous starts and is where you build and schedule the routine; `robotAuto()` runs every loop after that and is for telemetry only.

`auto.cpp` uses the subsystems and commands that `robot.cpp` declares through `extern` declarations:

```cpp
extern DriveSubsystem driveSub;
extern IntakeSubsystem intakeSub;
```

See [Tutorial 5: Autonomous](Tutorial-5-Autonomous.md) for a full routine.

## globals.h: constants

Put values you might tune or change in `include/globals.h`, grouped into a namespace per subsystem inside `namespace global`:

```cpp
namespace global {

namespace intake {
const int kMotorPort = 2;
const pros::MotorGears kGearset = pros::MotorGears::green;
} // namespace intake

namespace outtake {
const int kMotorPort = 3;
const double kSpeed = 0.8;
} // namespace outtake

// Add a namespace like these for each new subsystem: lift, drive, ...

} // namespace global
```

Subsystems then use `global::intake::kMotorPort` instead of a bare `2`, and changing a port means editing one line.

## Subsystem and command files

Each subsystem and command gets its own header in `include/subsystems/` or `include/commands/`. When a file's logic grows large, move the method bodies into a matching `.cpp` in `src/subsystems/` or `src/commands/`. See [Project Layout](Project-Layout.md) for the whole tree and [Naming Conventions](Naming-Conventions.md) for names.

Next: [The Scheduler](The-Scheduler.md).
