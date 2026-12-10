# Watchdog

The watchdog is an optional extension that times each step of the scheduler loop and prints a breakdown to the PROS terminal whenever a loop is slow. Use it when the robot feels laggy or a command reacts late.

## Install

From your project folder, on top of any cbsLib install:

```
pros c apply command-based-scheduler-watchdog   # short name: cbsw
```

This adds `include/command-based-scheduler/extensions/watchdog.h` and nothing else. `make cbs-upgrade` keeps it up to date along with the library.

## Turn it on

The watchdog does nothing until you install it as the scheduler's loop monitor, usually in `robotInit()`:

```cpp
#include "command-based-scheduler/extensions/watchdog.h"

void robotInit() {
    Scheduler::getInstance().setLoopMonitor(&Watchdog::getInstance());
}
```

## Reading the output

The scheduler runs every 20 milliseconds, so a loop has 20 milliseconds to do all of its work before it starts delaying the next one. The watchdog reports a loop as slow when either:

- any **one step** takes more than the **step threshold**, 5 milliseconds unless you [change it](#changing-the-step-threshold)
- **all four steps together** take more than **20 milliseconds**, the scheduler's loop time

For each slow loop the watchdog prints a breakdown. In this example the loop was reported because `commands.execute()` took 12 milliseconds, over the 5 millisecond limit for one step, even though the whole loop (13 milliseconds) still fit in 20:

```
[WATCHDOG] WARNING: Slow loop detected!
[WATCHDOG] Performance Summary:
  subsystems.periodic(): 1ms
  controllers.poll(): 0ms
  commands.execute(): 12ms
  defaults.schedule(): 0ms
  Total Loop: 13ms
```

| Step | What's slow when it's high |
|---|---|
| `subsystems.periodic()` | One of your subsystems' `periodic()` methods |
| `controllers.poll()` | Binding checks, plus the `initialize()` of commands that bindings scheduled |
| `commands.execute()` | One of your commands' `execute()`, `isFinished()` or `end()` |
| `defaults.schedule()` | Starting default commands, plus their `initialize()` |

Common causes are `pros::delay()` inside a command or subsystem (never block in the scheduler loop), heavy brain screen drawing every loop, and slow sensor reads.

## Changing the step threshold

If the watchdog keeps reporting a step you know is fine, for example a subsystem that redraws the brain screen every loop, raise the step threshold with `setThreshold()`:

```cpp
void robotInit() {
    Scheduler::getInstance().setLoopMonitor(&Watchdog::getInstance());
    Watchdog::getInstance().setThreshold(10);   // allow up to 10 ms per step
}
```

The threshold is in milliseconds and only applies to single steps. The 20 millisecond limit for the whole loop doesn't change, because it's how often the scheduler runs. `getThreshold()` returns the current value.

## Turning it off

Remove the `setLoopMonitor()` line, or pass `nullptr`:

```cpp
Scheduler::getInstance().setLoopMonitor(nullptr);
```

## Writing your own monitor

The watchdog is a `LoopMonitor`. To measure the loop your own way, for example to log timings to the SD card, write a class that implements the three methods and install it instead:

```cpp
class MyMonitor : public LoopMonitor {
public:
    void beginLoop() override { /* the loop is starting */ }
    void phaseDone(const char* name) override { /* the step "name" just finished */ }
    void endLoop() override { /* the loop is done */ }
};

MyMonitor myMonitor;

void robotInit() {
    Scheduler::getInstance().setLoopMonitor(&myMonitor);
}
```

Only one monitor is installed at a time, and it must stay alive as long as the program runs (a global, like above).
