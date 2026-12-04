# Tutorial 3: Your First Command

A command is one thing the robot does, like running the intake. In this tutorial you'll write a command that runs the intake from [Tutorial 2](Tutorial-2-Your-First-Subsystem.md) and bind it to a button.

## Generate the file

```
make command NAME=SpinIntake SUBSYSTEM=Intake
```

This creates `include/commands/spinIntakeCommand.h` with a class called `SpinIntakeCommand` that takes a pointer to the intake, and adds `SpinIntakeCommand spinIntakeCmd{&intakeSub};` to the commands section of `src/robot.cpp`, below the subsystem it uses.

## Fill in the command

Open `include/commands/spinIntakeCommand.h`. The generated class already stores the subsystem and calls `addRequirements()`. Fill in the lifecycle methods:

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

When the command is scheduled, the scheduler calls `initialize()` once, then `execute()` every loop until `isFinished()` returns true or the command is interrupted, then `end()` once. This one runs the intake every loop, never finishes on its own, and stops the motor when it ends.

`addRequirements(m_subsystem)` tells the scheduler that this command controls the intake. Only one command can control a subsystem at a time: scheduling another command that needs the intake interrupts this one.

## Bind it to a button

In `configureBindings()` in `src/robot.cpp`:

```cpp
void configureBindings() {
    controller.R1().whileTrue(&spinIntakeCmd);
}
```

`whileTrue` runs the command while R1 is held and cancels it when R1 is released. Bindings take a pointer, so use `&`. If the starter code already binds R1, remove or change that line.

Build, upload and hold R1: the intake spins until you let go.

## A command without a class

For a behavior this simple, a subsystem can build the command for you from a lambda, with no new file:

```cpp
auto outtakeCmd = intakeSub.run([] { intakeSub.outtake(); });

void configureBindings() {
    controller.R1().whileTrue(&spinIntakeCmd);
    controller.R2().whileTrue(outtakeCmd.get());
}
```

`run()` returns a smart pointer, so the binding uses `.get()` instead of `&`. Note that this version doesn't call `stop()` when R2 is released; the next tutorial fixes that with a default command. See [Subsystems](Subsystems.md#command-factory-methods) for `run()`, `runOnce()`, `runFor()` and `runUntil()`.

Continue with [Tutorial 4: Driver Control](Tutorial-4-Driver-Control.md). For the full story on commands, see [Commands](Commands.md) and [Binding Commands to Buttons](Binding-Commands-to-Buttons.md).
