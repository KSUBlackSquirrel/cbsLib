# Subsystems

A subsystem represents one part of the robot, like the drivetrain, an intake or a lift. It owns that part's motors and sensors and gives commands simple methods to control it. Every subsystem inherits from `SubsystemBase`.

## Writing a subsystem

Generate one with `make subsystem` (see [Make Targets](Make-Targets.md)), or copy `include/command-based-scheduler/templates/template_subsystem.h` into `include/subsystems/` and rename the class:

```cpp
#pragma once

#include "command-based-scheduler/subsystemBase.h"
#include "globals.h"
#include "pros/motors.hpp"

class IntakeSubsystem : public SubsystemBase {
 public:
  IntakeSubsystem() : m_motor(global::intake::kMotorPort, global::intake::kGearset) {}

  void intake() { m_motor.move(127); }
  void outtake() { m_motor.move(-127); }
  void stop() { m_motor.move(0); }

 private:
  pros::Motor m_motor;
};
```

Then declare one instance in `robot.cpp`:

```cpp
IntakeSubsystem intakeSub;
```

A subsystem registers itself with the scheduler when it's built; there's nothing else to wire up. If its logic grows large, move the method bodies into `src/subsystems/intakeSubsystem.cpp`.

## periodic()

The scheduler calls `periodic()` every loop, about 50 times a second, whether or not a command is using the subsystem. Use it to read sensors once per loop, run safety checks and show telemetry:

```cpp
void periodic() override {
    // Read the sensor once per loop so every command sees the same value
    m_position = m_motor.get_position();

    // Safety check
    if (m_motor.get_temperature() > 55) {
        m_motor.move(0);
    }

    // Telemetry on the brain screen
    pros::screen::print(pros::E_TEXT_MEDIUM, 1, "Position: %.0f", m_position);
}
```

`getCurrentCommand()` returns the command currently using the subsystem (or `nullptr` when idle), which is handy for telemetry.

## Default commands

A default command runs whenever no other command requires the subsystem, and comes back automatically when the command that interrupted it ends. Driver control is the classic example (see [Tutorial 4](Tutorial-4-Driver-Control.md)):

```cpp
void robotInit() {
    driveSub.setDefaultCommand(&tankDriveCmd);
}
```

Set default commands in `robotInit()`, never at file scope: before the scheduler starts, `setDefaultCommand()` does nothing. See [Structuring a Project](Structuring-a-Project.md#default-commands-belong-in-robotinit).

A default command should require its subsystem and never finish on its own (`isFinished()` returns false).

## Command factory methods

For simple behaviors you don't need a command class. A subsystem builds a command from a lambda, with the subsystem already added as a requirement:

| Method | The command |
|---|---|
| `runOnce(action)` | Runs `action` once, then finishes |
| `run(action)` | Runs `action` every loop until interrupted |
| `runFor(action, seconds)` | Runs `action` every loop for the given time, then finishes |
| `runUntil(action, condition)` | Runs `action` every loop until `condition` returns true |

```cpp
auto spinCmd  = intakeSub.run([] { intakeSub.intake(); });
auto resetCmd = liftSub.runOnce([] { liftSub.resetPosition(); });
auto pulseCmd = intakeSub.runFor([] { intakeSub.intake(); }, 0.5);
auto homeCmd  = liftSub.runUntil([] { liftSub.setSpeed(-30); },
                                 [] { return liftSub.isHome(); });

void configureBindings() {
    controller.R1().whileTrue(spinCmd.get());
}
```

Each returns a smart pointer: store it with `auto` and pass `.get()` wherever a command pointer is needed. The lambdas can use the global subsystem directly, since it's declared above them.

## Best practices

### Subsystems don't read the controller

Commands read inputs; subsystems act on them. Keeping the controller out of subsystems means the same subsystem works from buttons, autonomous routines and tests:

```cpp
// Wrong: the subsystem only works with a controller
void update() {
    m_motor.move(controller.get_analog(pros::E_CONTROLLER_ANALOG_LEFT_Y));
}

// Right: the subsystem takes a value...
void setSpeed(int speed) { m_motor.move(speed); }

// ...and a command reads the controller and passes it on
void execute() override {
    m_subsystem->setSpeed(m_controller->get_analog(pros::E_CONTROLLER_ANALOG_LEFT_Y));
}
```

### Keep methods simple

Each method should do one clear thing. Decisions about *when* belong in commands:

```cpp
// Right: one action per method
void intake()  { m_motor.move(127); }
void outtake() { m_motor.move(-127); }
void stop()    { m_motor.move(0); }

// Wrong: the subsystem is making decisions a command should make
void run(bool intaking, bool outtaking) {
    if (intaking && !outtaking) m_motor.move(127);
    else if (outtaking && !intaking) m_motor.move(-127);
    else m_motor.move(0);
}
```

### Keep hardware private

Declare motors and sensors in the `private` section. Commands should only reach hardware through the subsystem's methods, so the subsystem stays the one place that knows how the hardware works.

Next: [Binding Commands to Buttons](Binding-Commands-to-Buttons.md).
