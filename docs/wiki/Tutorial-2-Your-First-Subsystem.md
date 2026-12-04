# Tutorial 2: Your First Subsystem

A subsystem owns one part of the robot's hardware and gives commands simple methods to control it. In this tutorial you'll make an intake subsystem with one motor.

## Generate the file

From the project folder, in the PROS terminal:

```
make subsystem NAME=Intake
```

This creates `include/subsystems/intakeSubsystem.h` with a class called `IntakeSubsystem`, and adds two lines to `src/robot.cpp`: the `#include`, and the declaration `IntakeSubsystem intakeSub;` in the subsystems section. See [Make Targets](Make-Targets.md) for the details.

## Add the constants

Put the motor's port in `include/globals.h`, in its own namespace inside `global`:

```cpp
namespace intake {
const int kMotorPort = 2;
const pros::MotorGears kGearset = pros::MotorGears::green;
} // namespace intake
```

Keeping ports and tuning values in one file means you change them in one place when the robot changes.

## Fill in the subsystem

Open `include/subsystems/intakeSubsystem.h` and give it a motor and the methods commands will call:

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

A few things to notice:

- **Each method does one simple thing.** Commands decide *when* to intake; the subsystem only knows *how*.
- **The subsystem never reads the controller.** That keeps it usable from button bindings, autonomous routines and tests alike.
- **`periodic()` runs every scheduler loop**, whether or not a command is using the subsystem. It's the place for sensor updates, safety checks and brain screen output. It's empty here, which is fine.

The generated file also has a `getName()` method. It's optional: without it, the name shown in debugging output is the class name.

## Build

```
pros mu
```

Nothing moves yet: a subsystem only does something when a command tells it to. Continue with [Tutorial 3: Your First Command](Tutorial-3-Your-First-Command.md). For more on subsystems, see [Subsystems](Subsystems.md).
