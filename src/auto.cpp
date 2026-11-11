/**
 * @file auto.cpp
 * @brief Autonomous routine
 *
 * Kept separate from robot.cpp so that file stays focused on subsystem/
 * command wiring and button bindings, while the (often long) autonomous
 * routine gets its own file. Add more autonomous routines/helpers here as
 * the routine grows (e.g. an autonomous selector that picks between them).
 */
#include "main.h"
#include "subsystems/example_subsystem.h"
#include "commands/example_command.h"

// Subsystems/commands the routine below needs are declared in robot.cpp;
// extern-declare the ones used here so this file can reference the same
// instances without redeclaring or owning them.
extern ExampleSubsystem exampleSub;
extern ExampleCommand exampleToTargetCmd;
extern ExampleCommand exampleToZeroCmd;

/**
 * @brief Called once, right when the autonomous period starts
 *
 * This is the ONE place to schedule the autonomous routine - it runs a
 * single time per entry into autonomous (see autonomous() in main.cpp).
 * robotAuto() below runs every cycle after that, driven by the scheduler.
 *
 * Compose the routine from subsystem/command behavior (SequentialCommandGroup,
 * ParallelCommandGroup, the runOnce()/runFor()/runUntil() factory methods)
 * rather than calling pros::delay() and poking at subsystems directly, so
 * autonomous runs the same tested subsystem code that teleop uses.
 *
 * ParallelCommandGroup runs commands at the same time, but each one must use
 * a different subsystem - add it once you have more than one.
 */
void robotAutoInit() {
    static WaitCommand pause{0.5};

    static SequentialCommandGroup autoRoutine(
        exampleSub.runOnce([] { exampleSub.resetPosition(); }).get(),    // zero the sensor
        &exampleToTargetCmd,                                              // move out
        &pause,                                                           // wait half a second
        exampleSub.runFor([] { exampleSub.setSpeed(-30); }, 1.0).get(),  // back off for 1s
        exampleSub.runUntil([] { exampleSub.setSpeed(-50); },            // keep backing off
                            [] { return exampleSub.getPosition() < 0; }).get(), // until past 0
        &exampleToZeroCmd                                                 // settle on 0
    );

    Scheduler::getInstance().schedule(&autoRoutine);
}

/**
 * @brief Called repeatedly during the autonomous period (~50 times/second)
 *
 * robotAutoInit() already scheduled the routine and the scheduler drives it
 * to completion on its own - use this only for telemetry/monitoring, not
 * for scheduling more commands every cycle.
 */
void robotAuto() {
}
