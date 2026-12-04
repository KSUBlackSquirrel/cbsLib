/**
 * @file robot.cpp
 * @brief Robot configuration and lifecycle implementation
 *
 * This file is where you instantiate subsystems, commands, and bind them to
 * controller buttons. It also contains the lifecycle functions that main.cpp
 * calls during different robot states.
 *
 * Key sections:
 * - CONTROLLER: Controller instance creation
 * - SUBSYSTEMS: One line per subsystem instance
 * - COMMANDS: One line per command instance
 * - BUTTON BINDINGS: Map controller buttons to commands
 * - ROBOT LIFECYCLE: User functions called by main.cpp
 *
 * The autonomous period (robotAutoInit()/robotAuto()) lives in its own file,
 * src/auto.cpp, so this file stays focused on wiring/bindings.
 *
 * Create new subsystems and commands with:
 *
 *     make subsystem NAME=Intake
 *     make command NAME=SpinIntake SUBSYSTEM=Intake
 *
 * or copy the blank ones in include/subsystems/ and include/commands/.
 *
 * Declare subsystems and commands as plain objects, in the order they depend
 * on each other - a subsystem above any command that takes a pointer to it:
 *
 *     IntakeSubsystem   intakeSub;
 *     SpinIntakeCommand spinIntakeCmd{&intakeSub};
 */
#include "main.h"

// Include the subsystem/command headers this file uses.
// cbs:includes - "make subsystem" / "make command" add their #include above this line

// ============================================================================
// CONTROLLER
// ============================================================================
Controller controller(pros::E_CONTROLLER_MASTER);

// ============================================================================
// SUBSYSTEMS
// ============================================================================
// One subsystem per physical part of the robot (drive, intake, lift, etc.).
// cbs:subsystems - "make subsystem NAME=..." adds new subsystems above this line

// ============================================================================
// COMMANDS
// ============================================================================
// One command per robot behavior, declared below the subsystems it uses.
// cbs:commands - "make command NAME=..." adds new commands above this line

// ============================================================================
// BUTTON BINDINGS
// ============================================================================
// - onTrue(cmd)    : run once when the button is pressed
// - whileTrue(cmd) : run while the button is held, cancel on release
// - onFalse(cmd)   : run once when the button is released
//
// Buttons: A, B, X, Y, UP, DOWN, LEFT, RIGHT, L1, L2, R1, R2
// Joysticks: LeftJoyX/LeftJoyY/RightJoyX/RightJoyY(threshold) bind the same way

/**
 * @brief Configure button and joystick bindings
 *
 * Called once from initialize() to wire up all controller input, e.g.:
 *     controller.R1().whileTrue(&spinIntakeCmd);
 */
void configureBindings() {
}

// ============================================================================
// ROBOT LIFECYCLE FUNCTIONS
// ============================================================================

/**
 * @brief Called once when the robot program starts
 *
 * The place to set default commands - setDefaultCommand() does nothing
 * before the scheduler exists, e.g.:
 *     driveSub.setDefaultCommand(&driveCmd);
 */
void robotInit() {
}

/**
 * @brief Called repeatedly while robot is disabled (~50 times/second)
 */
void robotDisabled() {
}

/**
 * @brief Called repeatedly before autonomous at a competition (~50 times/second)
 *
 * Runs every cycle, only while connected to Field Management System or the
 * VEX Competition Switch, until autonomous or opcontrol starts. Use for an
 * autonomous selector.
 */
void robotCompInit() {
}

/**
 * @brief Called repeatedly during the teleoperated period (~50 times/second)
 *
 * Use this for telemetry only - control logic belongs in commands.
 */
void robotTeleop() {
}
