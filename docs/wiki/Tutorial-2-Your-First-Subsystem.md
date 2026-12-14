# Tutorial 2: Your First Subsystem

A subsystem is one part of the robot, like the drivetrain or an intake. It holds that part's motors and sensors, and gives commands simple methods like `intake()` and `stop()` to control them. In this tutorial you'll make an intake with one motor.

## Generate the file

From the project folder, in the PROS terminal:

```
make subsystem NAME=Intake
```

This creates `include/subsystems/intakeSubsystem.h` and adds `IntakeSubsystem intakeSub;` to `src/robot.cpp`.

## Add the constants

In `include/globals.h`, add a namespace for the intake inside `global`:

```cpp
namespace intake {
const int kMotorPort = 2;
const pros::MotorGears kGearset = pros::MotorGears::green;
} // namespace intake
```

## Fill in the subsystem

Open `include/subsystems/intakeSubsystem.h` and give it a motor and three methods:

```cpp
#pragma once

#include "command-based-scheduler/subsystemBase.h"
#include "globals.h"
#include "pros/motors.hpp"

class IntakeSubsystem : public SubsystemBase {
 public:
  IntakeSubsystem() : m_motor(global::intake::kMotorPort, global::intake::kGearset) {}

  void periodic() override {}

  void intake() { m_motor.move(127); }
  void outtake() { m_motor.move(-127); }
  void stop() { m_motor.move(0); }

 private:
  pros::Motor m_motor;
};
```

A few things to note:

- **Each method does one simple thing.** Commands decide *when* to intake; the subsystem only knows *how*.
- **The subsystem never reads the controller.** That keeps it usable from button bindings, autonomous routines and tests alike.
- **`periodic()` always runs**, every scheduler loop, whether or not a command is using the subsystem. Whatever you put inside it keeps running. It's empty here, which is fine.

## Build

```
pros mu
```

Nothing moves yet: a subsystem only acts when a command tells it to. That's the next tutorial.

## Learn more

- [Subsystems](Subsystems.md): `periodic()`, default commands and how to design a good subsystem
- [Make Targets](Make-Targets.md#make-subsystem): everything `make subsystem` does
- [Structuring a Project](Structuring-a-Project.md): how `robot.cpp` and `globals.h` are organized

Next: [Tutorial 3: Your First Command](Tutorial-3-Your-First-Command.md).
