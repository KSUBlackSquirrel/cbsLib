# Naming Conventions

cbsLib's code, the starter code and the generators follow these conventions. Following them in your own code keeps everything consistent with what `make subsystem` and `make command` produce.

| What | Style | Example |
|---|---|---|
| Classes | PascalCase, ending in `Subsystem` or `Command` | `IntakeSubsystem`, `SpinIntakeCommand` |
| Methods | camelCase | `tankDrive()`, `setSpeed()` |
| Member variables | `m_` then camelCase | `m_speed`, `m_subsystem` |
| Constants | `k` then PascalCase | `kMotorPort`, `kWheelDiameter` |
| Parameters and local variables | camelCase, no prefix | `speed`, `subsystem` |
| Files | camelCase, named after the class | `intakeSubsystem.h`, `spinIntakeCommand.h` |
| Subsystem instances | camelCase, ending in `Sub` | `intakeSub` |
| Command instances | camelCase, ending in `Cmd` | `spinIntakeCmd` |
| Constant namespaces | lowercase, one per subsystem, inside `global` | `global::intake::kMotorPort` |

```cpp
// include/subsystems/intakeSubsystem.h
class IntakeSubsystem : public SubsystemBase {
 public:
  void setSpeed(int speed) { m_motor.move(speed); }

 private:
  pros::Motor m_motor{global::intake::kMotorPort};
};

// src/robot.cpp
IntakeSubsystem intakeSub;
SpinIntakeCommand spinIntakeCmd{&intakeSub};
```
