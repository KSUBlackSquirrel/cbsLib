# Binding Commands to Buttons

Bindings connect controller inputs to commands. Once bound, the scheduler checks the input every loop and schedules or cancels the command for you. Bindings are set up in `configureBindings()` in `robot.cpp`.

## The controller

`robot.cpp` declares the controller at the top:

```cpp
Controller controller(global::drive::kMainControllerID);
```

`Controller` is a `pros::Controller` with binding methods added, so everything from PROS (`get_analog()`, `rumble()`, `print()` and so on) still works. For a second driver, declare another one with `pros::E_CONTROLLER_PARTNER`.

## Button bindings

Pick a button, then a binding type:

```cpp
void configureBindings() {
    controller.A().onTrue(&liftUpCmd);          // schedule when A is pressed
    controller.B().onFalse(&liftDownCmd);       // schedule when B is released
    controller.R1().whileTrue(&spinIntakeCmd);  // run while R1 is held, cancel on release
}
```

| Binding | Behavior |
|---|---|
| `onTrue(cmd)` | Schedules the command when the button is pressed. It then runs until it finishes or is interrupted. |
| `onFalse(cmd)` | Schedules the command when the button is released. It also runs until it finishes or is interrupted. |
| `whileTrue(cmd)` | Schedules the command when the button is pressed and cancels it when the button is released. |

Buttons: `A()`, `B()`, `X()`, `Y()`, `UP()`, `DOWN()`, `LEFT()`, `RIGHT()`, `L1()`, `L2()`, `R1()`, `R2()`.

Pressing a button again while its command is still running does nothing: scheduling a command that's already running is ignored. A command bound with `whileTrue()` should normally never finish on its own (`isFinished()` returns false), since the release is what ends it.

## Joystick bindings

A joystick axis can act like a button that's "pressed" past a threshold. The axis reads from -127 to 127:

```cpp
controller.LeftJoyY(20).whileTrue(&manualLiftCmd);   // while pushed forward past 20
controller.RightJoyX(-50).onTrue(&turnLeftCmd);      // when pushed left past -50
```

A positive threshold triggers when the axis is at or above it; a negative threshold triggers when the axis is at or below it. The axes are `LeftJoyX()`, `LeftJoyY()`, `RightJoyX()` and `RightJoyY()`, and they take the same `onTrue`, `onFalse` and `whileTrue` bindings.

For continuous driving, don't use a joystick binding: use a default command that reads the joysticks every loop. See [Tutorial 4: Driver Control](Tutorial-4-Driver-Control.md).

## Pointers: & or .get()

Bindings take a pointer to a command:

- for a command you declared, use `&`: `controller.A().onTrue(&liftUpCmd);`
- for a command from a factory method or decorator, which is held in a smart pointer, use `.get()`:

```cpp
auto spinCmd = intakeSub.run([] { intakeSub.intake(); });
auto liftUpTimedCmd = liftUpCmd.withTimeout(2.0);

void configureBindings() {
    controller.R1().whileTrue(spinCmd.get());
    controller.A().onTrue(liftUpTimedCmd.get());
}
```

## One command on several buttons

The same command can be bound to more than one button:

```cpp
controller.A().onTrue(&clampCmd);
controller.X().onTrue(&clampCmd);
```

Give each button one binding. PROS tracks presses and releases per button, so two bindings of the same type on one button may not both fire.

Next: [Structuring a Project](Structuring-a-Project.md).
