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
 * Everything named example* is working starter code - replace it with your
 * own subsystems and commands. Start new ones by copying the templates in
 * include/command-based-scheduler/templates/.
 *
 * ----------------------------------------------------------------------------
 * SUBSYSTEMS AND COMMANDS ARE PLAIN OBJECTS
 * ----------------------------------------------------------------------------
 * Declare and construct a subsystem/command in a single line, the same way
 * WPILib's Java RobotContainer declares its fields:
 *
 *     IntakeSubsystem intakeSub;              // built immediately
 *     IntakeCommand   intakeCmd{&intakeSub};   // built immediately, takes a pointer
 *
 * Just write the type, the name, and the constructor arguments once. Wherever
 * the framework wants a pointer (a button binding, a command group,
 * Scheduler::schedule()), take the address with "&foo".
 *
 * This works because these are global objects, constructed before main()
 * even runs. SubsystemBase queues itself for scheduler registration until
 * the scheduler exists (see SubsystemBase::m_pendingSubsystems), so
 * subsystems/commands are fully built and ready by the time initialize()
 * calls robotInit() below.
 *
 * The one rule to follow: declare things in the order they depend on each
 * other, top to bottom - a subsystem must appear above any command that
 * takes a pointer to it. The compiler enforces this for you: using a name
 * before its declaration is a compile error, not a runtime crash.
 */
#include "main.h"

// Include the subsystem/command headers this file uses. When you add your
// own, #include them here too - no need to touch main.h.
#include "subsystems/example_subsystem.h"
#include "commands/example_command.h"
// cbs:includes - "make subsystem" / "make command" add their #include above this line

// ============================================================================
// CONTROLLER
// ============================================================================
Controller controller(global::drive::kMainControllerID);

// ============================================================================
// SUBSYSTEMS
// ============================================================================
// One subsystem per physical part of the robot (drive, intake, lift, etc.).
// Each is automatically registered with the scheduler as soon as it's built.
ExampleSubsystem exampleSub;
// cbs:subsystems - "make subsystem NAME=..." adds new subsystems above this line

// ============================================================================
// COMMANDS
// ============================================================================
// One command per robot behavior. Commands take a pointer ("&subsystem") to
// every subsystem they control, so they must be declared below those
// subsystems.

// The same command class with different arguments gives different behaviors.
ExampleCommand exampleToTargetCmd{&exampleSub, global::example::kTargetPosition};
ExampleCommand exampleToZeroCmd{&exampleSub, 0};

// Decorators wrap a command with extra behavior: this one gives up after 3s
// if the motor never reaches the target (e.g. something is blocking it).
auto exampleToTargetTimedCmd = exampleToTargetCmd.withTimeout(3.0);

// Factory methods build simple commands from a lambda - no class needed.
// run() repeats until cancelled, runOnce() runs a single time and ends.
auto exampleJoystickCmd = exampleSub.run([] {
    // Joystick reads -127 to 127; setSpeed() takes -100 to 100.
    exampleSub.setSpeed(controller.get_analog(pros::E_CONTROLLER_ANALOG_RIGHT_Y) * 100 / 127);
});
auto exampleSpinCmd  = exampleSub.run([] { exampleSub.setSpeed(50); });
auto exampleResetCmd = exampleSub.runOnce([] { exampleSub.resetPosition(); });
// cbs:commands - "make command NAME=..." adds new commands above this line

// ============================================================================
// BUTTON BINDINGS
// ============================================================================
// Map controller buttons to commands. Binding types:
// - onTrue(cmd)    : run once when the button is pressed
// - whileTrue(cmd) : run while the button is held, cancel on release
// - onFalse(cmd)   : run once when the button is released
//
// Buttons: A, B, X, Y, UP, DOWN, LEFT, RIGHT, L1, L2, R1, R2
// Joysticks: LeftJoyX/LeftJoyY/RightJoyX/RightJoyY(threshold) bind the same way
// Bindings take a pointer: "&exampleToZeroCmd", or ".get()" for the auto ones.

/**
 * @brief Configure button and joystick bindings
 *
 * Called once from initialize() to wire up all controller input.
 */
void configureBindings() {
    controller.A().onTrue(exampleToTargetTimedCmd.get());   // move to target, give up after 3s
    controller.B().onTrue(&exampleToZeroCmd);               // move back to 0
    controller.R1().whileTrue(exampleSpinCmd.get());        // spin while held
    controller.X().onFalse(exampleResetCmd.get());          // zero the position on release
}

// ============================================================================
// ROBOT LIFECYCLE FUNCTIONS
// ============================================================================
// These functions are called automatically at different points in the
// robot's lifecycle. Use them to wire up defaults and start behavior -
// keep the actual control logic inside commands and subsystems.

/**
 * @brief Called once when the robot program starts
 *
 * Runs once during initialize(), after the scheduler is ready. This is the
 * ONE place default commands must be wired up: setDefaultCommand() silently
 * does nothing if called before the scheduler exists, and at file scope
 * (where the objects above are constructed) the scheduler doesn't exist yet.
 *
 * Use this to:
 * - Set default commands for subsystems
 * - Configure sensors or calibrate systems
 * - Load saved configuration from SD card
 *
 * Note: Button bindings are configured separately in configureBindings().
 */
void robotInit() {
    // Runs whenever no other command is using exampleSub, and resumes after
    // one ends - e.g. joystick control comes back once A's move finishes.
    exampleSub.setDefaultCommand(exampleJoystickCmd.get());
}

/**
 * @brief Called repeatedly while robot is disabled (~50 times/second)
 *
 * Use this for monitoring, status displays, or preparing for the next
 * enabled period. Motors and pneumatics cannot be controlled while disabled.
 */
void robotDisabled() {
}

/**
 * @brief Called repeatedly before autonomous at a competition (~50 times/second)
 *
 * Runs every cycle while connected to Field Management System or the VEX
 * Competition Switch, after initialize() and until autonomous or opcontrol
 * starts. Use for an autonomous selector or other competition-only setup.
 * Does NOT run during untethered testing.
 */
void robotCompInit() {
}

// robotAutoInit() and robotAuto() (the autonomous period) live in
// src/auto.cpp - see that file for the routine itself.

/**
 * @brief Called repeatedly during the teleoperated period (~50 times/second)
 *
 * Use this for telemetry, monitoring, and debugging only - NOT for control
 * logic. Reading the controller and driving motors belongs in commands,
 * triggered through configureBindings() or a default command; putting that
 * logic here bypasses the scheduler's subsystem-conflict protection.
 */
void robotTeleop() {
}
