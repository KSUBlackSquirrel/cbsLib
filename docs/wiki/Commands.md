# Commands

A command is one action the robot performs. Every command is a class that inherits from `CommandHelper<YourCommand>`, declares the subsystems it controls, and implements up to four lifecycle methods.

## The lifecycle

| Method | When the scheduler calls it |
|---|---|
| `initialize()` | Once, each time the command is scheduled |
| `execute()` | Every scheduler loop (about 50 times a second) while the command runs |
| `isFinished()` | After each `execute()`. Returning true ends the command. |
| `end(bool interrupted)` | Once, when the command ends. `interrupted` is true if it was cancelled or replaced, false if `isFinished()` returned true. |

Only `isFinished()` is required; the others do nothing by default.

## Writing a command

Generate one with `make command` (see [Make Targets](Make-Targets.md)), or copy `include/command-based-scheduler/templates/template_command.h` into `include/commands/` and rename the class. This example moves a lift to a height, using a `LiftSubsystem` with `moveTo()`, `isAt()` and `stop()` methods:

```cpp
#include "command-based-scheduler/commandBase.h"
#include "subsystems/liftSubsystem.h"

class LiftToCommand : public CommandHelper<LiftToCommand> {
 public:
  LiftToCommand(LiftSubsystem* subsystem, double height)
      : m_subsystem(subsystem), m_height(height) {
    addRequirements(m_subsystem);
  }

  void initialize() override { m_subsystem->moveTo(m_height); }

  bool isFinished() override { return m_subsystem->isAt(m_height); }

  void end(bool interrupted) override { m_subsystem->stop(); }

 private:
  LiftSubsystem* m_subsystem;
  double m_height;
};
```

Declare an instance in `robot.cpp`, below the subsystem it uses. The same class with different arguments gives different behaviors:

```cpp
LiftToCommand liftUpCmd{&liftSub, 600};
LiftToCommand liftDownCmd{&liftSub, 0};
```

If a command's logic grows large, move the method bodies into `src/commands/liftToCommand.cpp`.

## CommandHelper

The scheduler never runs your command object directly: it runs a **copy**. That lets one command be bound to a button and used in an autonomous routine at the same time. `CommandHelper<LiftToCommand>` writes the `clone()` method that makes those copies, copying every member. The name inside `<>` must match the class name.

Pointer members, like the subsystem pointer, point at the same object in every copy, which is what you want. A member that holds state, like a timer, is copied too, so reset it in `initialize()` (see below).

## Requirements

A command calls `addRequirements(subsystem)` in its constructor for every subsystem it **controls**. The scheduler uses requirements to make sure only one command controls a subsystem at a time: scheduling a command that needs a busy subsystem interrupts whatever is using it.

A command that only **reads** a subsystem's sensors doesn't need to require it:

```cpp
// Controls the motors: require the subsystem
DriveToCommand(DriveSubsystem* sub) : m_subsystem(sub) {
    addRequirements(sub);
}

// Only reads sensors: no requirement, so it can run alongside anything
ShowHeadingCommand(DriveSubsystem* sub) : m_subsystem(sub) {}
```

## Best practices

### Reset state in initialize(), not the constructor

The constructor runs once, when the program starts. `initialize()` runs every time the command is scheduled:

```cpp
// Right: runs every time the command starts
void initialize() override {
    m_startTime = pros::millis();
}

// Wrong: only runs once, so the second run sees a stale start time
MyCommand() {
    m_startTime = pros::millis();
}
```

### Stop motors in end()

`end()` runs whether the command finished or was interrupted. Stopping motors there makes every command leave its subsystem in a known state:

```cpp
void end(bool interrupted) override {
    m_subsystem->stop();
}
```

It isn't strictly required (the next command takes over the motors), but it makes behavior predictable and is an important safety habit.

### Give commands a way to finish

| How the command is used | `isFinished()` |
|---|---|
| Bound with `whileTrue()` | `return false;` releasing the button cancels it |
| A default command | `return false;` it runs until another command needs the subsystem |
| Anything else (`onTrue()`, autonomous) | A real finish condition, like a timer or sensor check |

A command bound with `onTrue()` that never finishes keeps running until something interrupts it. If a finish condition might never become true (a blocked mechanism, for example), add a timeout with `withTimeout()` (see [Command Compositions](Command-Compositions.md#decorators)).

## Interruption and disabled behavior

By default a command is **interruptible**: a new command that needs the same subsystem cancels it. To make a command finish before anything else can use its subsystems, call `setInterruptible(false)` in its constructor. While it runs, any command that needs one of its subsystems is refused: scheduling it does nothing.

By default a command is cancelled when the robot is disabled, and can't be scheduled while disabled. Call `setRunsWhenDisabled(true)` for commands that should keep running, like a status display. Commands that move motors should never run when disabled.

## Commands without a class

For simple behaviors, a subsystem's factory methods build a command from a lambda, and the library has a few ready-made command types. See [Subsystems](Subsystems.md#command-factory-methods) and [Command Compositions](Command-Compositions.md#built-in-commands).

## Naming commands

`getName()` returns the command's name for debugging output (the brain screen, logs, the scheduler callbacks). It defaults to the class name. Override it, or wrap a command with `withName()`, to show something more specific, like `MoveTo(900)`.

Next: [Command Compositions](Command-Compositions.md).
