# Tutorial 4: Driver Control

Driving isn't bound to a button: it should run whenever nothing else is using the drivetrain. That's what a **default command** is for. In this tutorial you'll build a tank drive and make it the drivetrain's default command.

## The drive subsystem

```
make subsystem NAME=Drive
```

Add the ports to `include/globals.h`, inside `namespace drive` (which already holds the controller ID):

```cpp
const std::initializer_list<int8_t> kLeftPorts = {1, -2, 3};    // negative = reversed
const std::initializer_list<int8_t> kRightPorts = {-4, 5, -6};
```

Then fill in `include/subsystems/driveSubsystem.h`:

```cpp
#pragma once

#include "command-based-scheduler/subsystemBase.h"
#include "globals.h"
#include "pros/motor_group.hpp"

class DriveSubsystem : public SubsystemBase {
 public:
  DriveSubsystem()
      : m_left(global::drive::kLeftPorts, pros::MotorGears::blue),
        m_right(global::drive::kRightPorts, pros::MotorGears::blue) {}

  // Each side from -127 to 127
  void tankDrive(int left, int right) {
    m_left.move(left);
    m_right.move(right);
  }

  void stop() { tankDrive(0, 0); }

 private:
  pros::MotorGroup m_left;
  pros::MotorGroup m_right;
};
```

## The drive command

The command reads the joysticks, so it needs the controller as well as the subsystem:

```
make command NAME=TankDrive SUBSYSTEM=Drive
```

Give the generated `include/commands/tankDriveCommand.h` a second constructor argument. It also needs the controller header, which the generated file doesn't include:

```cpp
#include "command-based-scheduler/controller.h"

class TankDriveCommand : public CommandHelper<TankDriveCommand> {
 public:
  TankDriveCommand(DriveSubsystem* subsystem, Controller* controller)
      : m_subsystem(subsystem), m_controller(controller) {
    addRequirements(m_subsystem);
  }

  void execute() override {
    m_subsystem->tankDrive(m_controller->get_analog(pros::E_CONTROLLER_ANALOG_LEFT_Y),
                           m_controller->get_analog(pros::E_CONTROLLER_ANALOG_RIGHT_Y));
  }

  void end(bool interrupted) override { m_subsystem->stop(); }

  bool isFinished() override { return false; }

 private:
  DriveSubsystem* m_subsystem;
  Controller* m_controller;
};
```

The command requires the drivetrain but not the controller: many commands can read the controller at once, but only one may drive the motors.

In `src/robot.cpp`, update the generated declaration to pass the controller too. The controller is declared at the top of the file, so it's already available:

```cpp
TankDriveCommand tankDriveCmd{&driveSub, &controller};
```

## Make it the default command

Set default commands in `robotInit()`:

```cpp
void robotInit() {
    driveSub.setDefaultCommand(&tankDriveCmd);
}
```

> **Important:** always set default commands inside `robotInit()`, never next to the declarations at the top of the file. `setDefaultCommand()` does nothing until the scheduler has started, and it hasn't started yet when the global declarations run. See [Structuring a Project](Structuring-a-Project.md#default-commands-belong-in-robotinit).

The scheduler now runs `tankDriveCmd` whenever no other command requires the drivetrain. If you bind a button to another drive command, pressing it interrupts the tank drive, and the tank drive comes back by itself as soon as that command ends.

The same trick fixes the outtake from [Tutorial 3](Tutorial-3-Your-First-Command.md): give the intake a default command that stops it.

```cpp
auto intakeIdleCmd = intakeSub.run([] { intakeSub.stop(); });

void robotInit() {
    driveSub.setDefaultCommand(&tankDriveCmd);
    intakeSub.setDefaultCommand(intakeIdleCmd.get());
}
```

## Try it

Build, upload and drive. Continue with [Tutorial 5: Autonomous](Tutorial-5-Autonomous.md).
