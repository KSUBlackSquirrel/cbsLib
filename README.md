# cbsLib: Command-Based Scheduler

[![CI](https://github.com/KSUBlackSquirrel/cbsLib/actions/workflows/ci.yml/badge.svg?branch=stable)](https://github.com/KSUBlackSquirrel/cbsLib/actions/workflows/ci.yml) [![Release](https://img.shields.io/github/v/release/KSUBlackSquirrel/cbsLib)](https://github.com/KSUBlackSquirrel/cbsLib/releases) [![License](https://img.shields.io/github/license/KSUBlackSquirrel/cbsLib)](./LICENSE)

---

A command-based framework for VEX V5 robots on [PROS](https://pros.cs.purdue.edu/), modeled on FRC's [WPILib command-based framework](https://docs.wpilib.org/en/stable/docs/software/commandbased/index.html). Subsystems own the hardware, commands describe what the robot does, a scheduler decides what runs, and controller buttons are bound to commands. PROS is its only dependency.

If you know WPILib's command framework, this feels familiar: `robot.cpp` is your `RobotContainer`, `globals.h` is your `Constants`, and the same command that runs from a button during driver control runs inside your autonomous routine.

> Documentation, tutorials and the API reference are in the **[wiki](https://github.com/KSUBlackSquirrel/cbsLib/wiki)**.

## Features

- **Subsystems and commands** with WPILib's lifecycle: `initialize()`, `execute()`, `isFinished()`, `end()`
- **A scheduler** that runs everything every 20 ms and never lets two commands drive the same motors
  - interrupts a command when a new one needs its subsystem, or refuses the new one if the running command is non-interruptible
  - default commands that take over whenever a subsystem is idle
  - callbacks when any command starts, finishes or is interrupted
- **Button and joystick bindings**: `onTrue`, `onFalse` and `whileTrue` on every button and joystick axis
- **Compositions**: sequential and parallel command groups, plus `withTimeout()`, `andThen()` and other decorators
- **Commands without a class**: `run()`, `runOnce()`, `runFor()` and `runUntil()` build commands from a lambda
- **Generators**: `make subsystem` and `make command` create the file and register it in `robot.cpp`
- **Safe upgrades**: `make cbs-upgrade` replaces only library files, and stops if you edited one
- **Extensions**: an optional watchdog that reports slow scheduler loops

## Quick install

```
pros c add-depot command-based-scheduler https://raw.githubusercontent.com/KSUBlackSquirrel/cbsLib/depot/stable.json
pros c apply command-based-scheduler   # short name: cbs
make cbs-patch
```

Run these from a PROS project on kernel 4.2.3 or newer. See [Installation](https://github.com/KSUBlackSquirrel/cbsLib/wiki/Installation) for the beta depot, manual installs and the other templates, then start with [Tutorial 1: Getting Started](https://github.com/KSUBlackSquirrel/cbsLib/wiki/Tutorial-1-Getting-Started).

## Example

```cpp
// include/subsystems/intakeSubsystem.h: a subsystem owns hardware
class IntakeSubsystem : public SubsystemBase {
 public:
  void intake() { m_motor.move(127); }
  void stop() { m_motor.move(0); }

 private:
  pros::Motor m_motor{2};
};

// src/robot.cpp: declare subsystems and commands, then bind buttons
IntakeSubsystem intakeSub;
auto spinIntakeCmd = intakeSub.run([] { intakeSub.intake(); });
auto stopIntakeCmd = intakeSub.run([] { intakeSub.stop(); });

void configureBindings() {
    controller.R1().whileTrue(spinIntakeCmd.get());   // intake while R1 is held
}

void robotInit() {
    intakeSub.setDefaultCommand(stopIntakeCmd.get()); // stopped the rest of the time
}
```

The `cbs` template installs a complete, working example project; see [`src/robot.cpp`](./src/robot.cpp) and [`src/auto.cpp`](./src/auto.cpp).

## Documentation

Everything is in the [wiki](https://github.com/KSUBlackSquirrel/cbsLib/wiki):

- **[Installation](https://github.com/KSUBlackSquirrel/cbsLib/wiki/Installation)** and **[Upgrading](https://github.com/KSUBlackSquirrel/cbsLib/wiki/Upgrading)**
- **Tutorials**, from [Getting Started](https://github.com/KSUBlackSquirrel/cbsLib/wiki/Tutorial-1-Getting-Started) to [Autonomous](https://github.com/KSUBlackSquirrel/cbsLib/wiki/Tutorial-5-Autonomous)
- **Command-Based Programming**: [commands](https://github.com/KSUBlackSquirrel/cbsLib/wiki/Commands), [compositions](https://github.com/KSUBlackSquirrel/cbsLib/wiki/Command-Compositions), [subsystems](https://github.com/KSUBlackSquirrel/cbsLib/wiki/Subsystems), [bindings](https://github.com/KSUBlackSquirrel/cbsLib/wiki/Binding-Commands-to-Buttons), [project structure](https://github.com/KSUBlackSquirrel/cbsLib/wiki/Structuring-a-Project) and [the scheduler](https://github.com/KSUBlackSquirrel/cbsLib/wiki/The-Scheduler)
- **Reference**: [make targets](https://github.com/KSUBlackSquirrel/cbsLib/wiki/Make-Targets), [project layout](https://github.com/KSUBlackSquirrel/cbsLib/wiki/Project-Layout), [naming conventions](https://github.com/KSUBlackSquirrel/cbsLib/wiki/Naming-Conventions) and the [API reference](https://github.com/KSUBlackSquirrel/cbsLib/wiki/API-Reference)

## FAQ

**What do I need?** The PROS CLI or the PROS VSCode extension, and a project on PROS kernel 4.2.3 or newer. There are no other dependencies.

**Can I use other PROS libraries with it?** Yes. cbsLib only provides the command framework: wrap another library's objects inside a subsystem and control them from commands.

**My default command never runs.** Set default commands inside `robotInit()`, not next to the declarations at the top of `robot.cpp`: the scheduler hasn't started when those run.

**Can I edit the library files?** Don't: upgrades replace them, and every build warns when one has changed. Put changes in your own files.

More in the [FAQ](https://github.com/KSUBlackSquirrel/cbsLib/wiki/FAQ). Questions not answered there go in [Discussions](https://github.com/KSUBlackSquirrel/cbsLib/discussions).

## Contributing

Contributions are welcome. See [`CONTRIBUTING.md`](./CONTRIBUTING.md) for setting up the repo, running the tests and how pull requests are reviewed.

## Code of Conduct

Everyone taking part follows the [Code of Conduct](.github/CODE_OF_CONDUCT.md).

## License

MIT, see [`LICENSE`](./LICENSE).

## Acknowledgements

cbsLib's design follows FRC's [WPILib](https://github.com/wpilibsuite/allwpilib) command-based framework, and it runs on [PROS](https://pros.cs.purdue.edu/) by Purdue ACM SIGBots.
