#pragma once

#include "command-based-scheduler/commandBase.h"
#include "subsystems/example_subsystem.h"

/**
 * A working command that moves the ExampleSubsystem to a position and ends
 * once it gets there. Shows the full lifecycle: initialize() starts the move,
 * isFinished() checks the sensor, end() stops the motor - whether the move
 * finished or was interrupted.
 *
 *     ExampleCommand toTargetCmd{&exampleSub, 900};
 *     controller.A().onTrue(&toTargetCmd);
 *
 * Starter code: delete it once you have real commands.
 */
class ExampleCommand : public CommandHelper<ExampleCommand> {
 public:
  ExampleCommand(ExampleSubsystem* subsystem, double targetDegrees)
      : m_subsystem(subsystem), m_target(targetDegrees) {
    addRequirements(m_subsystem);
  }

  void initialize() override { m_subsystem->moveTo(m_target); }

  bool isFinished() override { return m_subsystem->isAtPosition(m_target); }

  void end(bool interrupted) override { m_subsystem->stop(); }

  std::string getName() const override { return "MoveTo(" + std::to_string(static_cast<int>(m_target)) + ")"; }

 private:
  ExampleSubsystem* m_subsystem;
  double m_target;
};
