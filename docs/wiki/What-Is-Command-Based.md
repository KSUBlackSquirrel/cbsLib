# What Is Command-Based Programming?

Command-based programming is a way of organizing robot code around two ideas: **subsystems**, which own hardware, and **commands**, which describe what the robot does with that hardware. A **scheduler** runs the commands, and **bindings** connect controller buttons to commands. cbsLib brings this design, made popular in FRC by [WPILib](https://docs.wpilib.org/en/stable/docs/software/commandbased/what-is-command-based.html), to VEX V5 and PROS.

## The pieces

**Subsystems** are the robot's parts: a drivetrain, an intake, a lift. Each one owns its motors and sensors and offers simple methods like `intake()` or `tankDrive(left, right)`. Nothing else touches its hardware directly. See [Subsystems](Subsystems.md).

**Commands** are the robot's actions: drive with the joysticks, run the intake, move the lift to the top. A command says which subsystems it needs, and has a small lifecycle: start, run every loop, check whether it's done, end. See [Commands](Commands.md).

**The scheduler** runs every 20 milliseconds. Each loop it updates the subsystems, checks the controller, runs every active command and starts default commands for idle subsystems. It also makes sure two commands never control the same subsystem at once. See [The Scheduler](The-Scheduler.md).

**Bindings** connect inputs to commands: "while R1 is held, run the intake", "when A is pressed, raise the lift". See [Binding Commands to Buttons](Binding-Commands-to-Buttons.md).

## Why use it?

Without a framework, robot code often grows into one big `opcontrol()` loop full of `if` statements and `pros::delay()` calls, and autonomous becomes a separate copy of the same logic. Command-based code is:

- **Declarative.** You say *what* should happen ("R1 runs the intake") and the scheduler handles *when*.
- **Safe by default.** The scheduler won't let two commands drive the same motors. A new command that needs a busy subsystem interrupts the old one cleanly.
- **Reusable.** The same `SpinIntakeCommand` runs from a button during driver control and inside a routine during autonomous.
- **Easy to grow.** Adding a mechanism means adding a subsystem file and a few commands, not editing a giant loop.

## A small example

```cpp
// A subsystem owns hardware
IntakeSubsystem intakeSub;

// A command uses it
SpinIntakeCommand spinIntakeCmd{&intakeSub};

// A binding triggers it
void configureBindings() {
    controller.R1().whileTrue(&spinIntakeCmd);
}
```

## Differences from WPILib

If you're coming from FRC, most concepts carry over directly. The main differences:

- Subsystems and commands are global objects in `robot.cpp` rather than members of a `RobotContainer` class. See [Structuring a Project](Structuring-a-Project.md).
- Bindings use the controller's buttons directly (`controller.A().onTrue(...)`) instead of `Trigger` objects, and support `onTrue`, `onFalse` and `whileTrue`.
- Commands inherit from `CommandHelper<YourCommand>`, which writes the `clone()` method the scheduler uses. See [Commands](Commands.md).
- The compositions available are sequential and parallel groups plus a few decorators. See [Command Compositions](Command-Compositions.md).

Next: [Commands](Commands.md).
