# Tutorial 1: Getting Started

After [installing](Installation.md) cbsLib, your project already has working starter code. In this tutorial you'll look around the project, then build it and try it on a robot.

## The files you'll edit

| File | What it's for |
|---|---|
| `src/robot.cpp` | Your controller, subsystems, commands and button bindings |
| `src/auto.cpp` | Your autonomous routine |
| `include/globals.h` | Constants like motor ports and speeds |
| `include/subsystems/` | One file per subsystem |
| `include/commands/` | One file per command |

Leave everything in `command-based-scheduler/` alone: it's the library, and upgrading replaces those files, so anything you change there is lost.

## Look at robot.cpp

Open `src/robot.cpp`. From top to bottom it has:

1. The controller
2. The subsystems, one line each
3. The commands, one line each
4. `configureBindings()`, which connects buttons to commands
5. `robotInit()` and the other functions that run in each part of a match

## Build and upload

Plug a motor into port 1, then:

```
pros mu
```

## Try the starter code

| Input | What happens |
|---|---|
| Right joystick | Spins the motor |
| A | Turns the motor to 900 degrees |
| B | Turns it back to 0 |
| Hold R1 | Spins at half speed |
| Release X | Resets the position to 0 |

A few things to note:

- **The brain screen shows which command is running.** Watch it change as you press buttons.
- **Pressing A interrupts the joystick**, because both need the same motor. When A's move finishes, the joystick works again on its own.

## Learn more

- [Structuring a Project](Structuring-a-Project.md): what each file is for and how they fit together
- [Project Layout](Project-Layout.md): every file in the project, and which ones are yours
- [What Is Command-Based?](What-Is-Command-Based.md): the ideas behind subsystems, commands and the scheduler

Next: [Tutorial 2: Your First Subsystem](Tutorial-2-Your-First-Subsystem.md).
