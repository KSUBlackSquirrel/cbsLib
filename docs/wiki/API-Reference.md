# API Reference

Every public class and method in cbsLib, grouped by header. Include everything at once with `#include "command-based-scheduler/api.h"` (`main.h` already does). Methods marked internal are used by the framework and shouldn't be called from your code.

## CommandBase

`commandBase.h`. The base class of every command. Your commands inherit from `CommandHelper<YourCommand>`, which inherits from this. See [Commands](Commands.md).

| Method | Description |
|---|---|
| `virtual void initialize()` | Called once each time the command is scheduled |
| `virtual void execute()` | Called every scheduler loop while the command runs |
| `virtual void end(bool interrupted)` | Called once when the command ends; `interrupted` is true if it was cancelled |
| `virtual bool isFinished()` | Return true to end the command. Required. |
| `virtual std::string getName() const` | Name for debugging output. Defaults to the class name. |
| `void addRequirements(SubsystemBase* subsystem)` | Declares that the command controls a subsystem. Call it in the constructor. |
| `const std::vector<SubsystemBase*>& getRequiredSubsystems() const` | The subsystems the command requires |
| `void setInterruptible(bool interruptible)` | False makes the scheduler refuse conflicting commands instead of interrupting this one |
| `InterruptionBehavior getInterruptionBehavior() const` | `kCancelSelf` (interruptible) or `kCancelIncoming` |
| `void setRunsWhenDisabled(bool runsWhenDisabled)` | True lets the command run while the robot is disabled |
| `bool runsWhenDisabled() const` | Whether the command runs while disabled |
| `virtual CommandBase* clone() const` | Makes the copy the scheduler runs. `CommandHelper` writes it for you. |

### Decorators

Each returns a new command, as a `std::unique_ptr<CommandBase>`, wrapping a copy of the original. See [Command Compositions](Command-Compositions.md#decorators).

| Method | Description |
|---|---|
| `withTimeout(double seconds)` | Ends after the given time if the command hasn't finished |
| `andThen(const CommandBase* next)` | Runs this command, then `next` |
| `withName(const std::string& name)` | Reports a different name |
| `withInterruptBehavior(InterruptionBehavior behavior)` | Uses the given interruption behavior |
| `ignoringDisable(bool shouldIgnoreDisable = true)` | Runs even while the robot is disabled |

## CommandHelper\<Derived\>

`commandBase.h`. Inherit from `CommandHelper<YourCommand>` instead of `CommandBase`: it implements `clone()` by copying every member of your command.

## Built-in commands

`commandBase.h`. See [Command Compositions](Command-Compositions.md#built-in-commands). Each one that takes subsystems accepts one `SubsystemBase*` or a list `{&a, &b}`, and the subsystems are optional.

| Class | Constructor |
|---|---|
| `WaitCommand` | `WaitCommand(double seconds)` |
| `InstantCommand` | `InstantCommand(std::function<void()> action, subsystems)` |
| `RunForCommand` | `RunForCommand(std::function<void()> action, double seconds, subsystems)` |
| `FunctionalCommand` | `FunctionalCommand(onInit, onExecute, onEnd, isFinished, subsystems, std::string name = "Functional")` |
| `SequentialCommandGroup` | `SequentialCommandGroup(cmd1, cmd2, ...)` taking command pointers |
| `ParallelCommandGroup` | `ParallelCommandGroup(cmd1, cmd2, ...)` taking command pointers |

`TimeoutCommand` and `NamedCommand` are what `withTimeout()` and `withName()` build; you don't create them directly.

## SubsystemBase

`subsystemBase.h`. The base class of every subsystem. See [Subsystems](Subsystems.md).

| Method | Description |
|---|---|
| `virtual void periodic()` | Called every scheduler loop, whether or not a command uses the subsystem |
| `virtual std::string getName() const` | Name for debugging output. Defaults to the class name. |
| `void setDefaultCommand(CommandBase* cmd)` | Sets the command that runs when nothing else requires the subsystem. Call it in `robotInit()`. |
| `CommandBase* getCurrentCommand() const` | The command using the subsystem, or `nullptr` |
| `runOnce(std::function<void()> action)` | A command that runs `action` once |
| `run(std::function<void()> action)` | A command that runs `action` every loop until interrupted |
| `runFor(std::function<void()> action, double seconds)` | A command that runs `action` every loop for the given time |
| `runUntil(std::function<void()> action, std::function<bool()> condition)` | A command that runs `action` every loop until `condition` is true |
| `static void setScheduler(Scheduler* sch)` | Internal |

The four factory methods return `std::unique_ptr<CommandBase>` and require the subsystem.

## Controller

`controller.h`. A `pros::Controller` with binding methods. See [Binding Commands to Buttons](Binding-Commands-to-Buttons.md).

| Method | Description |
|---|---|
| `Controller(pros::controller_id_e_t id)` | `pros::E_CONTROLLER_MASTER` or `pros::E_CONTROLLER_PARTNER` |
| `A()`, `B()`, `X()`, `Y()`, `UP()`, `DOWN()`, `LEFT()`, `RIGHT()`, `L1()`, `L2()`, `R1()`, `R2()` | A `ButtonBinder` for that button |
| `LeftJoyX(int threshold)`, `LeftJoyY(...)`, `RightJoyX(...)`, `RightJoyY(...)` | A `JoystickBinder` for that axis. A positive threshold triggers at or above it, a negative one at or below it. |
| `static void setScheduler(Scheduler* sch)` | Internal |

All of `pros::Controller`'s methods (`get_analog()`, `get_digital()`, `rumble()`, `print()` and the rest) are available too.

## ButtonBinder and JoystickBinder

`controller.h`. Returned by the `Controller` methods above.

| Method | Description |
|---|---|
| `onTrue(const CommandBase* cmd)` | Schedule `cmd` when the input becomes active |
| `onFalse(const CommandBase* cmd)` | Schedule `cmd` when the input becomes inactive |
| `whileTrue(const CommandBase* cmd)` | Schedule `cmd` when the input becomes active, cancel it when the input becomes inactive |

## Scheduler

`scheduler.h`. Get it with `Scheduler::getInstance()`. See [The Scheduler](The-Scheduler.md).

| Method | Description |
|---|---|
| `static Scheduler& getInstance()` | The scheduler |
| `CommandBase* schedule(const CommandBase* cmd)` | Schedules a copy of `cmd` and returns the running copy, or `nullptr` if it couldn't be scheduled |
| `void cancel(CommandBase* commandInstance)` | Interrupts a running command (the pointer `schedule()` returned) |
| `void cancelAll()` | Interrupts every running command |
| `bool isScheduled(const CommandBase* cmd) const` | True while a copy of `cmd` is running |
| `CommandBase* requiring(SubsystemBase* subsystem) const` | The command using a subsystem, or `nullptr` |
| `void setDefaultCommand(SubsystemBase* sub, CommandBase* cmd)` | Same as `sub->setDefaultCommand(cmd)` |
| `void onCommandInitialize(std::function<void(CommandBase*)> action)` | Calls `action` whenever any command starts |
| `void onCommandExecute(std::function<void(CommandBase*)> action)` | Calls `action` every time any command's `execute()` runs |
| `void onCommandFinish(std::function<void(CommandBase*)> action)` | Calls `action` whenever any command finishes normally |
| `void onCommandInterrupt(std::function<void(CommandBase*)> action)` | Calls `action` whenever any command is interrupted |
| `void setLoopMonitor(LoopMonitor* monitor)` | Installs a loop monitor, or removes it with `nullptr` |
| `std::size_t size() const` | Number of running commands |
| `bool empty() const` | True if no commands are running |
| `std::size_t defaultSize() const` | Number of default commands set |
| `void enable()`, `void disable()`, `bool isEnabled() const` | Pause and resume the scheduler |
| `bool isRobotEnabled() const` | Whether the robot is currently enabled |
| `void begin()` | Internal: called once by `main.cpp` |
| `void runState(...)` | Internal: runs the scheduler for one competition state, called by `main.cpp` |
| `void run()` | Internal: runs one loop |
| `void setRobotEnabled(bool enabled)` | Internal: set by `runState()` |
| `void registerController(...)`, `void registerSubsystemForPeriodic(...)` | Internal |

## LoopMonitor

`scheduler.h`. Implement it to observe every scheduler loop. See [Watchdog](Watchdog.md#writing-your-own-monitor).

| Method | Description |
|---|---|
| `virtual void beginLoop()` | Called when a loop starts |
| `virtual void phaseDone(const char* name)` | Called after each step: `subsystems.periodic()`, `controllers.poll()`, `commands.execute()`, `defaults.schedule()` |
| `virtual void endLoop()` | Called when a loop ends |

## Watchdog

`extensions/watchdog.h`, from the `cbsw` extension. A `LoopMonitor` that prints slow loops. See [Watchdog](Watchdog.md).

| Method | Description |
|---|---|
| `static Watchdog& getInstance()` | The watchdog |
| `void printEpochs() const` | Prints the last loop's step timings |
| `uint32_t getTotalTime() const` | The last loop's total time, in milliseconds |
| `bool hasSlowEpochs() const` | True if the last loop had a step longer than the step threshold, or took longer than 20 ms in total |
| `void setThreshold(uint32_t thresholdMs)` | Sets the step threshold in milliseconds (default 5). The 20 ms whole-loop limit doesn't change. |
| `uint32_t getThreshold() const` | The current step threshold, in milliseconds |
