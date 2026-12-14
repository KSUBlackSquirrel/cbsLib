# FAQ

**What do I need to use cbsLib?**

The PROS CLI (or the PROS VSCode extension) and a project on PROS kernel 4.2.3 or newer. cbsLib has no other dependencies. See [Installation](Installation.md).

**Can I use other PROS libraries with cbsLib?**

Yes. cbsLib only provides the command framework; it doesn't control your motors or sensors itself. Wrap another library's objects inside a subsystem, and have commands call that subsystem's methods.

**My default command never runs.**

Default commands have to be set inside `robotInit()`. Calling `setDefaultCommand()` next to the declarations at the top of `robot.cpp` does nothing, because the scheduler hasn't started yet when that code runs. See [Structuring a Project](Structuring-a-Project.md#default-commands-belong-in-robotinit).

**My command starts and immediately stops.**

Check `isFinished()`: a command ends the first loop it returns true. Also check that another command, bound to a button or scheduled by a group, isn't taking over the same subsystem and interrupting it.

**Pressing a button does nothing.**

Check that the binding is in `configureBindings()`, and that the command isn't already running: scheduling a running command again is ignored. If another command using the same subsystem is non-interruptible, the new command isn't scheduled; press the button again after that command ends.

**The brain screen shows "FATAL: ParallelCommandGroup ..." and the program stops.**

Two commands in a `ParallelCommandGroup` require the same subsystem, which can't work: they would fight over the same motors. Put them in a `SequentialCommandGroup`, or split the work across different subsystems. See [Command Compositions](Command-Compositions.md#parallelcommandgroup).

**When should I use `&` and when `.get()`?**

Use `&cmd` for a command you declared as an object (`SpinIntakeCommand spinIntakeCmd{&intakeSub};`). Use `.get()` for a command held with `auto`, which is what factory methods like `run()` and decorators like `withTimeout()` return. See [Binding Commands to Buttons](Binding-Commands-to-Buttons.md#pointers--or-get).

**Can I use `pros::delay()` in a command?**

No. Every command, subsystem and binding shares one scheduler loop, so a delay in one freezes all of them. Use a `WaitCommand` in a sequence, `runFor()`, `withTimeout()`, or check elapsed time in `isFinished()`.

**What units does cbsLib use?**

Times are in seconds (`WaitCommand`, `withTimeout()`, `runFor()`). Joystick thresholds use the controller's -127 to 127 range. Everything else, like motor speeds and positions, is whatever your subsystems use.

**How fast does the scheduler run?**

Every 20 milliseconds, about 50 times a second, in every competition state. See [The Scheduler](The-Scheduler.md).

**Can I edit the library files?**

Don't: an upgrade replaces them, and every build warns when one has changed. Put changes in your own files instead. If you need something the library can't do, open an issue or a discussion. See [Upgrading](Upgrading.md#edited-library-files).

**I'm coming from WPILib. What's different?**

See [What Is Command-Based?](What-Is-Command-Based.md#differences-from-wpilib).
