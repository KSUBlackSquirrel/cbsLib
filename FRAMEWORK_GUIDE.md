# Command-Based Scheduler Guide

This guide explains how the command-based framework is organized and where to put your code.

## Directory Structure

```
include/
├── command-based-scheduler/       # The library - replaced on upgrade, don't edit
│   ├── api.h                      # Single include for the whole library
│   ├── commandBase.h              # CommandBase, CommandHelper, built-in commands, groups
│   ├── subsystemBase.h            # SubsystemBase + command factory methods
│   ├── controller.h               # Controller bindings
│   ├── scheduler.h                # Command scheduler + LoopMonitor hook
│   ├── templates/
│   │   ├── template_subsystem.h   # Blank subsystem
│   │   └── template_command.h     # Blank command
│   └── extensions/
│       └── watchdog.h             # Optional slow-loop reporting
│
├── subsystems/
│   ├── example_subsystem.h        # Working example (starter code)
│   └── [yourSubsystem.h]          # Your subsystems here
│
├── commands/
│   ├── example_command.h          # Working example (starter code)
│   └── [yourCommand.h]            # Your commands here
│
├── globals.h                      # Your constants and utilities
└── main.h                         # Includes the library and globals.h

src/
├── main.cpp                       # PROS entry point (opcontrol, autonomous, etc.)
├── robot.cpp                      # Robot configuration (subsystems, commands, bindings)
├── auto.cpp                       # Autonomous routine (robotAutoInit / robotAuto)
├── subsystems/                    # Your subsystem .cpp files (if needed)
├── commands/                      # Your command .cpp files (if needed)
└── command-based-scheduler/       # Library implementation - don't edit
```

Everything under `command-based-scheduler/` belongs to the library and is replaced when you upgrade it with `make cbs-upgrade`. Every build warns when a library file changed since it was installed, and `make cbs-upgrade` stops until the change is moved into your own files (or backed up with `make cbs-upgrade FORCE=1`). Everything else is yours: the starter code (`robot.cpp`, `auto.cpp`, `globals.h`, the examples) is copied in once and never overwritten, so change or delete any of it.

## Declaring Subsystems and Commands in robot.cpp

Subsystems and commands are plain global objects in `robot.cpp`, constructed in the same line they're declared:

```cpp
IntakeSubsystem intakeSub;              // built immediately
IntakeCommand   intakeCmd{&intakeSub};   // built immediately, takes a pointer
```

Wherever the framework wants a pointer (a button binding, a command group, `Scheduler::schedule()`), take the address with `&`.

### Why this works

These objects are constructed before `main()` runs (that's how C++ global objects work). `SubsystemBase`'s constructor handles this: when the scheduler doesn't exist at that point, the subsystem queues itself in a pending list and registers the moment `Scheduler::begin()` runs from `initialize()`. `Controller` does the same. So by the time `robotInit()` and `configureBindings()` run, every subsystem and command above them is fully constructed and registered, with nothing extra to do.

### The one rule: declare things in dependency order

A command's constructor takes a pointer to the subsystem(s) it needs, so that subsystem is declared *above* the command, top to bottom in the file. The compiler enforces this for you: referencing a name before its declaration is a compile error, not a runtime crash.

### The one gotcha: default commands belong in `robotInit()`

`subsystem.setDefaultCommand(cmd)` silently does nothing while the scheduler isn't registered, and at file scope (where subsystems and commands are declared) it isn't. Always wire default commands from inside `robotInit()`, never at file scope:

```cpp
DriveSubsystem driveSub;
DriveCommand   driveCmd{&driveSub, &controller};

void robotInit() {
    driveSub.setDefaultCommand(&driveCmd);   // correct - scheduler exists by now
}
```

### Autonomous: `robotAutoInit()` vs `robotAuto()`

Every other lifecycle function (`robotDisabled()`, `robotCompInit()`, `robotTeleop()`) runs every cycle (~50 times/second) for the whole state and lives in `robot.cpp`. Autonomous is the one exception, in both timing and location: it also has `robotAutoInit()`, which runs exactly once, right when autonomous starts, and both functions live in their own file, `src/auto.cpp`, so a growing routine doesn't clutter `robot.cpp`'s subsystem/command/binding setup. `auto.cpp` reaches the subsystems it needs with an `extern` declaration for each one, since `robot.cpp` owns them:

```cpp
// auto.cpp
extern DriveSubsystem driveSub;
extern IntakeSubsystem intakeSub;
```

`robotAutoInit()` is the place to build and `schedule()` your autonomous routine:

```cpp
void robotAutoInit() {
    static SequentialCommandGroup autoRoutine(
        driveSub.runFor([]{ driveSub.tankDrive(100, 100); }, 1.5).get(),
        intakeSub.runFor([]{ intakeSub.intake(); }, 1.0).get()
    );
    Scheduler::getInstance().schedule(&autoRoutine);
}

void robotAuto() {
    // telemetry/monitoring only - the scheduler is already driving
    // autoRoutine to completion on its own
}
```

Because `robotAutoInit()` runs once per entry into autonomous, running autonomous a second time (e.g. testing it twice without rebooting) schedules a fresh run each time.

## How to Add New Functionality

### Generating a Subsystem or Command

From the project folder, in the PROS terminal:

```
make subsystem NAME=Intake
make command NAME=SpinIntake SUBSYSTEM=Intake
make command NAME=Rumble
```

- `NAME=Intake` creates `IntakeSubsystem` in `include/subsystems/intakeSubsystem.h`. `Subsystem`/`Command` is added to the name if you leave it off.
- `SUBSYSTEM` is optional. With it, the command takes a pointer to that subsystem and requires it; without it, the command has no requirements.
- The `#include` and a declaration (`IntakeSubsystem intakeSub;`, `SpinIntakeCommand spinIntakeCmd{&intakeSub};`) are added to `robot.cpp` above its `cbs:includes`, `cbs:subsystems` and `cbs:commands` marker comments. Button bindings are up to you; `make command` prints a suggestion.
- To only create the file and print the lines to add yourself, put `CBS_AUTO_REGISTER:=0` in your `Makefile`.

The generator never overwrites an existing file.

### Writing a Command by Hand

1. Copy `include/command-based-scheduler/templates/template_command.h` into `include/commands/`
2. Rename the file (e.g., `intakeCommand.h`)
3. Rename the class in both places on the class line: `class IntakeCommand : public CommandHelper<IntakeCommand>`
4. Update the subsystem pointer type
5. Implement the lifecycle methods (initialize, execute, end, isFinished)
6. If your command has complex logic, create `src/commands/intakeCommand.cpp`
7. Register the command in `robot.cpp`: one line, built immediately, below the subsystem it points to:

   ```cpp
   IntakeCommand intakeCmd{&intakeSub};
   controller.R1().whileTrue(&intakeCmd);
   ```

`CommandHelper<IntakeCommand>` gives the command a `clone()` that copies every member. The scheduler and command groups run copies, so the class name inside `<>` matches the class.

### Writing a Subsystem by Hand

1. Copy `include/command-based-scheduler/templates/template_subsystem.h` into `include/subsystems/`
2. Rename the file (e.g., `intakeSubsystem.h`)
3. Rename the class (e.g., `TemplateSubsystem` → `IntakeSubsystem`)
4. Add motor/sensor declarations in the private section
5. Implement control methods (setSpeed, stop, etc.)
6. If your subsystem has complex logic, create `src/subsystems/intakeSubsystem.cpp`
7. Create the subsystem in `robot.cpp`: one line, built immediately:

   ```cpp
   IntakeSubsystem intakeSub;
   ```

### Commands Without a Class

For simple behaviors, a subsystem's factory methods build a command from a lambda:

```cpp
auto spinCmd  = intakeSub.run([] { intakeSub.setSpeed(50); });             // until cancelled
auto resetCmd = intakeSub.runOnce([] { intakeSub.resetPosition(); });      // once
auto pulseCmd = intakeSub.runFor([] { intakeSub.setSpeed(100); }, 0.5);    // for 0.5s
auto homeCmd  = intakeSub.runUntil([] { intakeSub.setSpeed(-30); },
                                   [] { return intakeSub.isHome(); });      // until true

controller.R1().whileTrue(spinCmd.get());
```

Any command can be wrapped with a decorator: `cmd.withTimeout(3.0)` ends it after 3 seconds, `cmd.andThen(&next)` runs another command after it.

## Command Framework Best Practices

### Command Design

#### 1. Require Subsystems When Controlling Physical Components

Commands call `addRequirements()` when they control physical outputs like motors or pneumatics:

```cpp
// CORRECT - Command controls motors, needs exclusive access
MyCommand(MySubsystem* sub) : m_subsystem(sub) {
    addRequirements(sub);  // Required - prevents multiple commands controlling same motors
}

// ALSO OK - Command only reads sensors, no physical control
SensorMonitorCommand(MySubsystem* sub) : m_subsystem(sub) {
    // No addRequirements() - only reading sensor data, not controlling anything
}
```

**Why:** The scheduler uses requirements to prevent multiple commands from fighting for control of the same physical hardware. Reading sensors doesn't require exclusive access, but controlling motors does.

#### 2. Initialize in initialize(), Not Constructor

Set initial state in `initialize()`, not the constructor:

```cpp
// CORRECT
void initialize() override {
    m_timer.reset();      // Reset each time command starts
    m_subsystem->reset(); // Reset subsystem state
}

// WRONG - Constructor only runs once
MyCommand() {
    m_timer.reset();  // This only happens once, not each time command runs!
}
```

**Why:** Commands are reusable. The constructor runs once when created, but `initialize()` runs each time the command is scheduled.

#### 3. Clean Up in end() (Best Practice)

Always stop motors in `end()` for safety and predictability:

```cpp
// BEST PRACTICE - Explicit cleanup
void end(bool interrupted) override {
    m_subsystem->stop();  // Always stop, whether interrupted or finished normally
}

// WORKS BUT RISKY - Relies on default command to clean up
void end(bool interrupted) override {
    // No explicit cleanup - motors keep state until something else changes them
}
```

**Why:** It isn't strictly required (the next command takes control of the motors), but explicit cleanup makes command behavior predictable and serves as a safety measure.

#### 4. Use isFinished() Appropriately

Different command types need different `isFinished()` behavior:

```cpp
// CORRECT - Command with timeout
bool isFinished() override {
    return m_timer.get_time() > 2000;  // End after 2 seconds
}

// CORRECT - whileTrue() command
bool isFinished() override {
    return false;  // Never ends on its own, cancelled when button released
}

// CORRECT - Default command
bool isFinished() override {
    return false;  // Never ends, runs until another command needs subsystem
}
```

**Why:** Commands bound with `whileTrue()` can return false (releasing the button cancels them). Commands bound with `onTrue()` have a finish condition. Default commands return false. Best practice: give every non-default, non-whileTrue() command a finish condition so it can't run forever.

### Subsystem Design

#### 1. No Controller Access in Subsystems

Subsystems don't access the controller directly:

```cpp
// WRONG - Subsystem shouldn't know about controller
class DriveSubsystem {
    void update() {
        int speed = controller.get_analog(LEFT_Y);  // BAD!
        m_motor.move(speed);
    }
};

// CORRECT - Command handles controller, subsystem does action
class DriveSubsystem {
    void setSpeed(int speed) {
        m_motor.move(speed);
    }
};

class DriveCommand {
    void execute() {
        int speed = m_controller->get_analog(LEFT_Y);
        m_subsystem->setSpeed(speed);  // Command reads controller, subsystem executes
    }
};
```

**Why:** This keeps subsystems reusable. The same subsystem works with buttons, autonomous routines, or test scripts without changes.

#### 2. Keep Subsystem Methods Simple

Each method does one clear thing:

```cpp
// CORRECT - Simple, clear methods
class IntakeSubsystem {
    void intake() { m_motor.move(127); }
    void outtake() { m_motor.move(-127); }
    void stop() { m_motor.move(0); }
};

// WRONG - Method does too many things
class IntakeSubsystem {
    void run(bool intaking, bool outtaking) {
        if (intaking && !outtaking) {
            m_motor.move(127);
        } else if (outtaking && !intaking) {
            m_motor.move(-127);
        } else {
            m_motor.move(0);
        }
    }
};
```

**Why:** Simple methods are easier to understand, test, and reuse.

#### 3. Use periodic() for Monitoring

Use `periodic()` for continuous updates:

```cpp
void periodic() override {
    // Update sensor readings
    m_position = m_motor.get_position();

    // Safety checks
    if (m_motor.get_temperature() > 55) {
        m_motor.move(0);
    }

    // Telemetry on the brain screen
    pros::screen::print(pros::E_TEXT_MEDIUM, 1, "Position: %.0f", m_position);
}
```

**Why:** `periodic()` runs continuously, whether or not any command is running. Perfect for monitoring and safety checking.

## Extensions

Extensions are optional add-ons, installed separately from the library and turned on in your code. They build onto any existing install (starter `cbs` or minimum `cbsm`, before or after `make cbs-patch`), so apply them whenever you need them:

```
pros c apply cbsw
```

An extension adds only its own files under `include/command-based-scheduler/extensions/`. It never changes your code, `main.cpp`/`main.h`, or the library. It does nothing until you turn it on, and `make cbs-upgrade` upgrades it along with the library.

### Watchdog

Times each phase of the scheduler loop and prints a breakdown to the terminal whenever a loop is slow (any phase over 5ms, or the whole loop over 20ms). Turn it on in `robotInit()`:

```cpp
#include "command-based-scheduler/extensions/watchdog.h"

void robotInit() {
    Scheduler::getInstance().setLoopMonitor(&Watchdog::getInstance());
}
```

The watchdog is a `LoopMonitor`. To measure the loop your own way, implement `beginLoop()`, `phaseDone(name)` and `endLoop()` in your own class and pass it to `setLoopMonitor()` instead.

## Naming Conventions

```cpp
// Classes: PascalCase
class DriveSubsystem { };
class IntakeCommand { };

// Methods: camelCase
void tankDrive();
void setSpeed();

// Member variables: m_camelCase
int m_speed;
DriveSubsystem* m_subsystem;

// Constants: kPascalCase
const int kMotorPort = 1;
const double kWheelDiameter = 3.25;

// Parameters: camelCase (no prefix)
void setSpeed(int speed);
void DriveCommand(DriveSubsystem* subsystem);

// Files: camelCase, named after the class
intakeSubsystem.h
spinIntakeCommand.h
```

## Quick Start Example

### Simple Button-Controlled Subsystem

```cpp
// 1. Create subsystem (include/subsystems/intakeSubsystem.h)
class IntakeSubsystem : public SubsystemBase {
private:
    pros::Motor m_motor;
public:
    IntakeSubsystem() : m_motor(1, pros::MotorGearset::green) {}
    void intake() { m_motor.move(127); }
    void stop() { m_motor.move(0); }
    // getName() is optional - SubsystemBase already generates "IntakeSubsystem"
    // from the class name for you via RTTI.
};

// 2. Create command (include/commands/intakeCommand.h)
class IntakeCommand : public CommandHelper<IntakeCommand> {
private:
    IntakeSubsystem* m_subsystem;
public:
    IntakeCommand(IntakeSubsystem* sub) : m_subsystem(sub) {
        addRequirements(sub);
    }
    void execute() override { m_subsystem->intake(); }
    void end(bool interrupted) override { m_subsystem->stop(); }
    bool isFinished() override { return false; }
};

// 3. Register in robot.cpp - declare and construct in one line. Subsystems
//    register themselves with the scheduler automatically (see "Why this
//    works" above).
IntakeSubsystem intakeSub;
IntakeCommand   intakeCmd{&intakeSub};

void configureBindings() {
    controller.R1().whileTrue(&intakeCmd);
}
```

That's it! The subsystem runs while R1 is held, and stops when released.
