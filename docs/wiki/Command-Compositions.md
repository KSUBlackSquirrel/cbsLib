# Command Compositions

Compositions build bigger commands out of smaller ones: run commands one after another, run them at the same time, or add a timeout. A composition is itself a command, so it can be scheduled, bound to a button, or put inside another composition.

## Command groups

### SequentialCommandGroup

Runs its commands one after another. Each starts when the previous one finishes, and the group finishes after the last one.

```cpp
SequentialCommandGroup scoreCmd(&liftUpCmd, &openClawCmd, &liftDownCmd);
```

If the group is interrupted, the command currently running is interrupted and the rest are skipped.

### ParallelCommandGroup

Runs all of its commands at the same time. The group finishes when **all** of them have finished; each command that finishes early ends on its own while the others keep running.

```cpp
ParallelCommandGroup driveAndIntakeCmd(&driveForwardCmd, &spinIntakeCmd);
```

> **Important:** commands in a parallel group must each require different subsystems. A group whose commands share a subsystem stops the program as soon as it's built, with a `FATAL` message on the brain screen, so the mistake shows up the first time you run the code rather than during a match.

### Building groups

Groups take pointers to commands: `&cmd` for a command you declared, or `.get()` for one returned by a factory method or decorator. Groups mix both freely, and can hold other groups:

```cpp
static WaitCommand pause{0.5};

static SequentialCommandGroup routine(
    liftSub.runOnce([] { liftSub.resetPosition(); }).get(),
    &liftUpCmd,
    &pause,
    &driveAndIntakeCmd
);
```

A group **copies** the commands it's given. That means:

- passing a temporary (like the result of `.get()` above) is safe
- the original command can still be bound to a button or used in another group
- changing the original after building the group doesn't affect the group

A group requires every subsystem that any of its commands requires.

## Decorators

Decorators return a new command that wraps a copy of the original with extra behavior. They return a smart pointer, so store the result with `auto` and pass it on with `.get()`:

```cpp
auto liftUpTimedCmd = liftUpCmd.withTimeout(2.0);
controller.A().onTrue(liftUpTimedCmd.get());
```

| Decorator | Returns a command that |
|---|---|
| `withTimeout(seconds)` | Ends when the original finishes or after `seconds`, whichever comes first |
| `andThen(&next)` | Runs the original, then `next` (a two-command sequential group) |
| `withName("name")` | Behaves like the original but reports a different `getName()` |
| `withInterruptBehavior(behavior)` | Uses the given interruption behavior: `InterruptionBehavior::kCancelSelf` (the default, can be interrupted) or `kCancelIncoming` (refuses conflicting commands while it runs) |
| `ignoringDisable()` | Keeps running while the robot is disabled |

## Built-in commands

The library includes a few command types for common patterns. Like groups, they're commands you can schedule, bind or put in a group.

| Command | What it does |
|---|---|
| `WaitCommand{seconds}` | Does nothing for the given time, then finishes. Useful in sequences. |
| `InstantCommand(action, &subsystem)` | Runs `action` once and finishes immediately |
| `RunForCommand(action, seconds, &subsystem)` | Runs `action` every loop for the given time |
| `FunctionalCommand(onInit, onExecute, onEnd, isFinished, &subsystem)` | A full command built from four lambdas. Pass `nullptr` for any you don't need; with no `isFinished`, it runs until interrupted. |

The subsystem argument is optional, and can be a list (`{&driveSub, &intakeSub}`) for a command that requires several. Usually you don't need these directly: a subsystem's `runOnce()`, `run()`, `runFor()` and `runUntil()` build them for you with the requirement already set. See [Subsystems](Subsystems.md#command-factory-methods).

Next: [Subsystems](Subsystems.md).
