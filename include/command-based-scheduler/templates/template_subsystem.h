#pragma once

#include "command-based-scheduler/subsystemBase.h"

/**
 * A blank subsystem. Copy this file into include/subsystems/, rename the file
 * and the class, then declare one instance in robot.cpp:
 *
 *     IntakeSubsystem intakeSub;
 *
 * A subsystem owns a piece of hardware (motors, sensors, pistons) and exposes
 * simple public methods that commands call. It registers itself with the
 * scheduler when constructed. Wire its default command in robotInit():
 *
 *     intakeSub.setDefaultCommand(&idleCmd);
 *
 * @see include/subsystems/example_subsystem.h for a working subsystem
 */
class TemplateSubsystem : public SubsystemBase {
 public:
  // Construct and configure hardware (brake mode, reversed, etc.).
  TemplateSubsystem() {}

  // Runs every scheduler loop (~50Hz), even when no command is using it.
  // Use for sensor updates, safety checks and telemetry.
  void periodic() override {}

  // Name shown in debugging output. Optional - defaults to the class name.
  std::string getName() const override { return "TemplateSubsystem"; }

  // Add public methods that commands call, e.g. void setSpeed(int percent);

 private:
  // Declare hardware here, e.g. pros::Motor m_motor;
};
