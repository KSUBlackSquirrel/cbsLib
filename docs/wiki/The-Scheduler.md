# The Scheduler

The scheduler runs everything: it updates subsystems, checks bindings, runs commands and resolves conflicts between them. There is only one scheduler, reached with `Scheduler::getInstance()`. `main.cpp` starts it and runs it, so most code only needs `schedule()`.

## The loop

`main.cpp` runs the scheduler every 20 milliseconds in every competition state. Each loop has four steps, in this order:

1. **Subsystems:** every subsystem's `periodic()` runs.
2. **Bindings:** every controller's bindings are checked, and commands are scheduled or cancelled.
3. **Commands:** every running command's `execute()` runs, then its `isFinished()` is checked. Finished commands get `end(false)` and are removed.
4. **Default commands:** each subsystem that no command requires gets its default command scheduled.

A loop that takes longer than 20 milliseconds delays the next one. The [Watchdog](Watchdog.md) extension reports which step is slow.

## Scheduling a command

```cpp
Scheduler::getInstance().schedule(&autoRoutine);
```

When a command is scheduled:

- The scheduler runs a **copy** of it, made with `clone()`. `schedule()` returns a pointer to that running copy.
- If the command's subsystems are free, it starts right away and `initialize()` runs.
- If a subsystem is busy, the command using it is interrupted (`end(true)`), unless that command is non-interruptible. In that case the new command isn't scheduled at all.
- If the same command is already running, nothing happens, and `schedule()` returns the copy that's running.
- While the robot is disabled, only commands marked to run when disabled are scheduled.

A command scheduled from inside another command's `execute()` starts at the end of that loop.

## Checking and cancelling

| Method | What it does |
|---|---|
| `isScheduled(&cmd)` | True while a copy of `cmd` is running. Pass the original command, not the copy. |
| `cancel(running)` | Interrupts a running command. Pass the pointer `schedule()` returned. |
| `cancelAll()` | Interrupts every running command. Entering a new competition state does this automatically. |
| `requiring(&subsystem)` | The command currently using a subsystem, or `nullptr` |
| `size()`, `empty()` | How many commands are running |

To cancel a command you scheduled yourself, keep what `schedule()` returned:

```cpp
CommandBase* running = Scheduler::getInstance().schedule(&spinIntakeCmd);
// later
Scheduler::getInstance().cancel(running);
```

## Command callbacks

The scheduler can call a function every time any command starts, runs, finishes or is interrupted. This is useful for logging:

```cpp
void robotInit() {
    auto& scheduler = Scheduler::getInstance();
    scheduler.onCommandInitialize([](CommandBase* cmd) { printf("start %s\n", cmd->getName().c_str()); });
    scheduler.onCommandFinish([](CommandBase* cmd) { printf("done %s\n", cmd->getName().c_str()); });
    scheduler.onCommandInterrupt([](CommandBase* cmd) { printf("interrupted %s\n", cmd->getName().c_str()); });
}
```

`onCommandExecute()` is also available, and runs every loop for every running command, so keep it cheap. Output from `printf` appears in the PROS terminal.

## Loop monitors

A `LoopMonitor` observes each scheduler loop: the scheduler tells it when a loop begins, when each step finishes and when the loop ends. Install one with `setLoopMonitor()`. The [Watchdog](Watchdog.md) extension is a ready-made monitor, and you can write your own by implementing `beginLoop()`, `phaseDone(name)` and `endLoop()`.

## Pausing the scheduler

`disable()` stops the scheduler from doing anything until `enable()` is called; `isEnabled()` reports which it is. `Scheduler::begin()` enables it at startup, so you normally never call these.

See the [API Reference](API-Reference.md#scheduler) for every method.
