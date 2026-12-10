# Tutorial 1: Getting Started

This tutorial tours the project that `pros c apply command-based-scheduler` and `make cbs-patch` created (see [Installation](Installation.md)), builds it, and tries the starter code on a robot.

## The files you'll edit

| File | What it's for |
|---|---|
| `src/robot.cpp` | Declares your controller, subsystems and commands, binds buttons to commands, and holds the lifecycle functions. In WPILib terms, this is your `RobotContainer`. |
| `src/auto.cpp` | Your autonomous routine. |
| `include/globals.h` | Constants: motor ports, gear ratios, speeds, PID gains. |
| `include/subsystems/` | One header per subsystem. |
| `include/commands/` | One header per command. |

`src/main.cpp` holds the PROS entry points (`initialize()`, `autonomous()`, `opcontrol()` and so on). It starts the scheduler and calls the functions in `robot.cpp` and `auto.cpp` at the right times, so you rarely need to open it. See [Structuring a Project](Structuring-a-Project.md) for how the pieces fit together.

Everything under `command-based-scheduler/` belongs to the library. Don't edit it: an upgrade replaces it (see [Upgrading](Upgrading.md)).

## A tour of robot.cpp

Open `src/robot.cpp`. From top to bottom:

1. **Includes** for each subsystem and command the file uses.
2. **The controller**: `Controller controller(global::drive::kMainControllerID);`
3. **Subsystems**: one line each, like `ExampleSubsystem exampleSub;`
4. **Commands**: one line each. A command takes a pointer to the subsystem it controls, like `ExampleCommand exampleToZeroCmd{&exampleSub, 0};`
5. **`configureBindings()`**: connects buttons to commands.
6. **Lifecycle functions**: `robotInit()` runs once at startup, and `robotDisabled()`, `robotCompInit()` and `robotTeleop()` run every loop in their competition state.

Subsystems and commands are ordinary global objects, declared and built in one line. A subsystem has to be declared above any command that uses it; the compiler tells you if you get the order wrong.

## What the starter code does

The starter code drives one motor on port 1 (set in `globals.h`) through an `ExampleSubsystem`:

| Input | Command | What happens |
|---|---|---|
| Right joystick, up and down | Default command | Spins the motor at the joystick's speed whenever no other command is using it |
| A, press | `exampleToTargetCmd` with a 3 second timeout | Turns to 900 degrees, giving up after 3 seconds |
| B, press | `exampleToZeroCmd` | Turns back to 0 degrees |
| R1, hold | `exampleSpinCmd` | Spins at half speed while held |
| X, release | `exampleResetCmd` | Makes the current position read as 0 |

The brain screen shows which command is running and the motor's position. Pressing A while the joystick is moving the motor interrupts the joystick command, because both need the same subsystem. When A's move finishes, joystick control comes back on its own.

## Build and upload

Plug a motor into port 1, then build and upload:

```
pros mu
```

Try each button. Watch the brain screen switch between `idle`, `Run`, `MoveTo(900)` and the other commands as they take over the motor.

## Next steps

Delete the `example*` code once you're comfortable, or keep it as a reference while you write your own. Continue with [Tutorial 2: Your First Subsystem](Tutorial-2-Your-First-Subsystem.md).
