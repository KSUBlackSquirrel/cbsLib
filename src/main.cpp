/**
 * @file main.cpp
 * @brief Main program entry points for robot lifecycle
 *
 * This file contains the PROS framework entry points that are called during
 * different robot states (initialize, disabled, autonomous, opcontrol).
 * Each entry point calls user-defined functions from robot.cpp through the
 * scheduler's run loop.
 */
#include "main.h"

// Forward declarations for robot functions
extern void configureBindings();
extern void robotInit();
extern void robotDisabled();
extern void robotCompInit();
extern void robotAutoInit();
extern void robotAuto();
extern void robotTeleop();

/**
 * @brief Called once when the program starts
 *
 * This function runs once when the robot powers on. It sets up the command-based
 * framework before any competition modes begin.
 *
 * Initialization order:
 * 1. Scheduler::begin() - registers subsystems/controllers and starts the scheduler
 * 2. robotInit() - User initialization code
 * 3. configureBindings() - Set up button/joystick bindings
 *
 * Keep this function fast - long operations here will block competition modes.
 */
void initialize() {
    Scheduler::getInstance().begin();

    robotInit();

    configureBindings();
}

/**
 * @brief Called when robot is disabled
 *
 * Runs while the robot is in the disabled state of Field Management System or
 * the VEX Competition Switch, following either autonomous or opcontrol.
 * When the robot is enabled, this task will exit.
 *
 * Every state below runs the scheduler through Scheduler::runState(), which
 * cancels all previous commands, calls the init function (if given) once,
 * then calls the periodic function and the scheduler every 20ms (~50Hz).
 */
void disabled() {
    Scheduler::getInstance().runState(false, nullptr, robotDisabled);
}

/**
 * @brief Called before autonomous when connected to competition control
 *
 * Runs after initialize(), and before autonomous when connected to the Field
 * Management System or the VEX Competition Switch. This is intended for
 * competition-specific initialization routines, such as an autonomous selector
 * on the LCD.
 *
 * This task will exit when the robot is enabled and autonomous or opcontrol starts.
 */
void competition_initialize() {
    Scheduler::getInstance().runState(true, nullptr, robotCompInit);
}

/**
 * @brief Called during autonomous period
 *
 * Runs the user autonomous code. This function will be started in its own task
 * with the default priority and stack size whenever the robot is enabled via
 * the Field Management System or the VEX Competition Switch in the autonomous
 * mode. Alternatively, this function may be called in initialize or opcontrol
 * for non-competition testing purposes.
 *
 * robotAutoInit() runs once, right when this task starts - the place to
 * schedule the autonomous routine. robotAuto() then runs every cycle after
 * that, same as the other states.
 *
 * If the robot is disabled or communications is lost, the autonomous task
 * will be stopped. Re-enabling the robot will restart the task from
 * robotAutoInit() again, not resume it from where it left off.
 */
void autonomous() {
    Scheduler::getInstance().runState(true, robotAutoInit, robotAuto);
}

/**
 * @brief Called during teleoperated period
 *
 * Runs the operator control code. This function will be started in its own task
 * with the default priority and stack size whenever the robot is enabled via
 * the Field Management System or the VEX Competition Switch in the operator
 * control mode.
 *
 * If no competition control is connected, this function will run immediately
 * following initialize().
 *
 * If the robot is disabled or communications is lost, the operator control task
 * will be stopped. Re-enabling the robot will restart the task, not resume it
 * from where it left off.
 */
void opcontrol() {
    Scheduler::getInstance().runState(true, nullptr, robotTeleop);
}
