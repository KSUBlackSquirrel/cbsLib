# Tutorial 4: Driver Control

Driving shouldn't need a button held down: it should just work whenever nothing else is using the drivetrain. That's what a **default command** does. In this tutorial you'll make a tank drive and set it as the drivetrain's default command.

## Make the drive subsystem

```
make subsystem NAME=Drive
```

Add the motor ports to `include/globals.h`, inside the `drive` namespace that's already there:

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

## Make the drive command

```
make command NAME=TankDrive SUBSYSTEM=Drive
```

This command reads the joysticks, so it also needs the controller. Fill in `include/commands/tankDriveCommand.h`, adding the controller header at the top:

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

In `src/robot.cpp`, change the generated line so it passes the controller too:

```cpp
TankDriveCommand tankDriveCmd{&driveSub, &controller};
```

## Set it as the default command

In `robotInit()` in `src/robot.cpp`:

```cpp
void robotInit() {
    driveSub.setDefaultCommand(&tankDriveCmd);
}
```

A few things to note:

- **Always set default commands in `robotInit()`.** Anywhere else in `robot.cpp` they're ignored.
- **Other commands can still take over the drivetrain.** When they finish, the tank drive comes back by itself.

## Build

```
pros mu
```

Drive the robot with both joysticks.

## Learn more

- [Subsystems](Subsystems.md#default-commands): how default commands work
- [Structuring a Project](Structuring-a-Project.md#default-commands-belong-in-robotinit): why default commands go in `robotInit()`
- [Commands](Commands.md#requirements): why the command requires the drivetrain but not the controller

Next: [Tutorial 5: Autonomous](Tutorial-5-Autonomous.md).
