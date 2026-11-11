#pragma once

#include "command-based-scheduler/subsystemBase.h"
#include "globals.h"
#include "pros/motors.hpp"
#include "pros/screen.hpp"
#include <cmath>

/**
 * A working subsystem that owns one motor (port and cartridge set in
 * globals.h). Commands drive it with setSpeed(), moveTo() and stop() - they
 * never touch the motor directly.
 *
 * Starter code: delete it (and its commands) once you have real subsystems.
 */
class ExampleSubsystem : public SubsystemBase {
 public:
  ExampleSubsystem() : m_motor(global::example::kMotorPort, global::example::kGearset) {
    m_motor.set_brake_mode(pros::E_MOTOR_BRAKE_HOLD);
  }

  // Runs every scheduler loop. Reads the sensor once per loop so every
  // command sees the same value, and shows what the subsystem is doing.
  void periodic() override {
    m_position = m_motor.get_position();

    CommandBase* current = getCurrentCommand();
    pros::screen::print(pros::E_TEXT_MEDIUM, 1, "Example: %-20s pos %6.0f",
                        current ? current->getName().c_str() : "idle", m_position);
  }

  // Spin at a percentage of full speed (-100 to 100).
  void setSpeed(int percent) {
    m_motor.move_velocity(global::MotorTools::percentToVelocity(percent, global::example::kGearset));
  }

  // Start moving to a position (degrees) using the motor's built-in control.
  void moveTo(double degrees) { m_motor.move_absolute(degrees, 100); }

  void stop() { m_motor.brake(); }

  // Make the current position read as 0.
  void resetPosition() { m_motor.tare_position(); }

  double getPosition() const { return m_position; }

  bool isAtPosition(double degrees) const {
    return std::abs(degrees - m_position) < global::example::kPositionTolerance;
  }

 private:
  pros::Motor m_motor;
  double m_position = 0;
};
