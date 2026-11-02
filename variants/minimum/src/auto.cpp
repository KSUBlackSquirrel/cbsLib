/**
 * @file auto.cpp
 * @brief Autonomous routine
 *
 * Kept separate from robot.cpp so that file stays focused on subsystem/
 * command wiring and button bindings, while the (often long) autonomous
 * routine gets its own file.
 *
 * Subsystems/commands are declared in robot.cpp - extern-declare the ones
 * used here, e.g.:
 *     extern IntakeSubsystem intakeSub;
 */
#include "main.h"

/**
 * @brief Called once, right when the autonomous period starts
 *
 * Build the routine from commands and schedule it here, e.g.:
 *
 *     static SequentialCommandGroup autoRoutine(
 *         intakeSub.runFor([] { intakeSub.setSpeed(100); }, 1.0).get(),
 *         &spinIntakeCmd
 *     );
 *     Scheduler::getInstance().schedule(&autoRoutine);
 */
void robotAutoInit() {
}

/**
 * @brief Called repeatedly during the autonomous period (~50 times/second)
 *
 * The scheduler drives the routine on its own - use this for telemetry only.
 */
void robotAuto() {
}
