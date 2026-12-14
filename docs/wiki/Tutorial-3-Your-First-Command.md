# Tutorial 3: Your First Command

A command is one thing the robot does, like running the intake. In this tutorial you'll make a command that runs the intake from [Tutorial 2](Tutorial-2-Your-First-Subsystem.md), and bind it to a button.

## Generate the file

```
make command NAME=SpinIntake SUBSYSTEM=Intake
```

This creates `include/commands/spinIntakeCommand.h` and adds `SpinIntakeCommand spinIntakeCmd{&intakeSub};` to `src/robot.cpp`.

## Fill in the command

Open `include/commands/spinIntakeCommand.h` and fill in `execute()` and `end()`:

```cpp
class SpinIntakeCommand : public CommandHelper<SpinIntakeCommand> {
 public:
  explicit SpinIntakeCommand(IntakeSubsystem* subsystem) : m_subsystem(subsystem) {
    addRequirements(m_subsystem);
  }

  void initialize() override {}

  void execute() override { m_subsystem->intake(); }

  void end(bool interrupted) override { m_subsystem->stop(); }

  bool isFinished() override { return false; }

 private:
  IntakeSubsystem* m_subsystem;
};
```

A few things to note:

- **`execute()` runs over and over** while the command runs. Here it keeps the intake spinning.
- **`end()` runs once when the command stops.** Here it stops the motor.
- **`isFinished()` returns false**, so the command never stops on its own. It stops when its `whileTrue()` button is released, or when another command needs the intake.

## Bind it to a button

In `configureBindings()` in `src/robot.cpp`:

```cpp
void configureBindings() {
    controller.R1().whileTrue(&spinIntakeCmd);
}
```

`whileTrue` runs the command while R1 is held. If the starter code already uses R1, remove that line.

## Build

```
pros mu
```

Hold R1: the intake spins until you let go.

## Learn more

- [Commands](Commands.md): the full command lifecycle, requirements and good habits
- [Binding Commands to Buttons](Binding-Commands-to-Buttons.md): every button, `onTrue`, `onFalse` and the joysticks
- [Subsystems](Subsystems.md#command-factory-methods): making simple commands without a class, like `intakeSub.run(...)`

Next: [Tutorial 4: Driver Control](Tutorial-4-Driver-Control.md).
