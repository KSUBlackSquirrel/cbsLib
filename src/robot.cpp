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
 * Follow the templates in include/custom/command/ and include/custom/subsystem/
 * when adding new functionality.
 *
 * ----------------------------------------------------------------------------
 * SUBSYSTEMS AND COMMANDS ARE PLAIN OBJECTS - NO unique_ptr, NO make_unique
 * ----------------------------------------------------------------------------
 * Declare and construct a subsystem/command in a single line, the same way
 * WPILib's Java RobotContainer declares its fields:
 *
 *     IntakeSubsystem intakeSub;              // built immediately
 *     IntakeCommand   intakeCmd{&intakeSub};   // built immediately, takes a pointer
 *
 * There's nothing to type twice (no "std::unique_ptr<Foo> foo;" now and
 * "foo = std::make_unique<Foo>(...);" later) and nothing to unwrap later
 * (no ".get()" at every call site) - just write the type, the name, and the
 * constructor arguments once.
 *
 * This works because these are global objects, constructed before main()
 * even runs. SubsystemBase already queues itself for scheduler registration
 * until the scheduler exists (see SubsystemBase::m_pendingSubsystems), so
 * subsystems/commands are fully built and ready by the time initialize()
 * calls robotInit() below.
 *
 * The one rule to follow: declare things in the order they depend on each
 * other, top to bottom - a subsystem must appear above any command that
 * takes a pointer to it (exactly like the old code had to construct the
 * subsystem before the command in robotInit()). The compiler enforces this
 * for you: using a name before its declaration is a compile error, not a
 * runtime crash.
 *
 * Anywhere the old pattern used to write "foo.get()" (to hand a raw pointer
 * to a binding, a command group, or Scheduler::schedule()), just write
 * "&foo" instead.
 */
#include "main.h"

// Include the subsystem/command headers this file uses. When you add your
// own, #include them here too - no need to touch main.h.
#include "custom/subsystem/template_subsystem.h"
#include "custom/command/template_command.h"

// ============================================================================
// CONTROLLER
// ============================================================================
Controller controller(global::drive::kMainControllerID);

// ============================================================================
// SUBSYSTEMS
// ============================================================================
// One subsystem per physical part of the robot (drive, intake, lift, etc.).
// Each is automatically registered with the scheduler as soon as it's built.
//
// TODO: Replace this with your real subsystems, e.g.:
//     DriveSubsystem   driveSub;
//     IntakeSubsystem  intakeSub;
TemplateSubsystem exampleSub;

// ============================================================================
// COMMANDS
// ============================================================================
// One command per robot behavior. Commands take a pointer ("&subsystem") to
// every subsystem they control, so they must be declared below those
// subsystems.
//
// TODO: Replace this with your real commands, e.g.:
//     DriveCommand  driveCmd{&driveSub, &controller};
//     IntakeCommand intakeCmd{&intakeSub};
TemplateCommand exampleCmd{&exampleSub};

// ============================================================================
// BUTTON BINDINGS
// ============================================================================
// Map controller buttons to commands. Binding types:
// - onTrue(cmd)    : run once when the button is pressed
// - whileTrue(cmd) : run while the button is held, cancel on release
// - onFalse(cmd)   : run once when the button is released
//
// Buttons: A, B, X, Y, UP, DOWN, LEFT, RIGHT, L1, L2, R1, R2
// Bindings take a pointer to the command: "&exampleCmd", not "exampleCmd.get()".

/**
 * @brief Configure button and joystick bindings
 *
 * Called once from initialize() to wire up all controller input.
 */
void configureBindings() {
    // TODO: Replace with your real bindings, e.g.:
    //     controller.R1().whileTrue(&intakeCmd);
    //     controller.A().onTrue(&shootCmd);
    controller.R1().whileTrue(&exampleCmd);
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
    // TODO: Set your default commands here, e.g.:
    //     driveSub.setDefaultCommand(&driveCmd);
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
 * @brief Called once at competition start, before autonomous
 *
 * Runs once when connected to Field Management System or the VEX
 * Competition Switch. Use for an autonomous selector or other
 * competition-only setup. Does NOT run during untethered testing.
 */
void robotCompInit() {
}

/**
 * @brief Called repeatedly during the autonomous period (~50 times/second)
 *
 * Schedule your autonomous routine ONCE, then let the scheduler drive it.
 * Because this function runs every cycle, guard the schedule() call so it
 * only fires the first time - otherwise every cycle would re-schedule and
 * restart the routine, and it would never be allowed to finish.
 *
 * Prefer composing subsystem/command behavior (SequentialCommandGroup,
 * ParallelCommandGroup, the runOnce()/runFor()/runUntil() factory methods)
 * over calling pros::delay() and poking at subsystems directly - that's
 * what lets autonomous reuse the exact same, already-tested subsystem code
 * that teleop uses instead of a second copy of the control logic.
 */
void robotAuto() {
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

    static bool started = false;
    if (!started) {
        Scheduler::getInstance().schedule(&autoRoutine);
        started = true;
    }
}

/**
 * @brief Called repeatedly during the teleoperated period (~50 times/second)
 *
 * Use this for telemetry, monitoring, and debugging only - NOT for control
 * logic. Reading the controller and driving motors belongs in commands,
 * triggered through configureBindings() or a default command; putting that
 * logic here bypasses the scheduler's subsystem-conflict protection.
 */
void robotTeleop() {
    // TODO: Add your telemetry here, e.g.:
    //     customPrint::screenPrint(1, "Example: %s", exampleSub.getCurrentCommand() ? "busy" : "idle");
}
