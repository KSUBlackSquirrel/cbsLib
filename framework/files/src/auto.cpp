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
#include "custom/subsystem/template_subsystem.h"

// Subsystems/commands the routine below needs are declared in robot.cpp;
// extern-declare the ones used here so this file can reference the same
// instances without redeclaring or owning them.
extern TemplateSubsystem exampleSub;

/**
 * @brief Called once, right when the autonomous period starts
 *
 * This is the ONE place to schedule the autonomous routine - it runs a
 * single time per entry into autonomous (see main.cpp's run_helper()).
 * robotAuto() below runs every cycle after that, driven by the scheduler.
 *
 * Compose the routine from subsystem/command behavior (SequentialCommandGroup,
 * ParallelCommandGroup, the runOnce()/runFor()/runUntil() factory methods)
 * rather than calling pros::delay() and poking at subsystems directly, so
 * autonomous runs the same tested subsystem code that teleop uses.
 */
void robotAutoInit() {
    // TODO: Replace this with your real autonomous routine. Example of the
    // pattern (uncomment and adapt once you have real subsystems/commands):
    //
    //     static SequentialCommandGroup autoRoutine(
    //         driveSub.runFor([]{ driveSub.tankDrive(100, 100); }, 1.5).get(),
    //         intakeSub.runFor([]{ intakeSub.intake(); }, 1.0).get()
    //     );

    static SequentialCommandGroup autoRoutine(
        exampleSub.runOnce([] { customPrint::printf("Autonomous started\n"); }).get(),
        exampleSub.runFor([] { exampleSub.setSpeed(100); }, 1.5).get(),
        exampleSub.runOnce([] { exampleSub.stop(); }).get()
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
