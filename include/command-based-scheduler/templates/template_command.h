#pragma once

#include "command-based-scheduler/commandBase.h"
#include "command-based-scheduler/templates/template_subsystem.h"

/**
 * A blank command. Copy this file into include/commands/, rename the file and
 * the class (in both places on the class line), point it at your subsystem,
 * then declare one instance in robot.cpp and bind it:
 *
 *     IntakeCommand intakeCmd{&intakeSub};
 *     controller.R1().whileTrue(&intakeCmd);
 *
 * Lifecycle: initialize() once, then execute() every loop until isFinished()
 * returns true or the command is interrupted, then end(interrupted) once.
 *
 * CommandHelper<TemplateCommand> handles copying the command for the
 * scheduler - keep the class name inside the <> matching the class.
 *
 * @see include/commands/example_command.h for a working command
 */
class TemplateCommand : public CommandHelper<TemplateCommand> {
 public:
  // Store the subsystem and declare it as a requirement so no other command
  // can control it at the same time.
  explicit TemplateCommand(TemplateSubsystem* subsystem) : m_subsystem(subsystem) {
    addRequirements(m_subsystem);
  }

  // Runs once each time the command is scheduled. Reset timers/state here.
  void initialize() override {}

  // Runs every scheduler loop (~50Hz) while the command is scheduled.
  void execute() override {}

  // Runs once when the command ends. interrupted is true if it was cancelled.
  void end(bool interrupted) override {}

  // Return true when the command is done. false = run until cancelled.
  bool isFinished() override { return false; }

 private:
  TemplateSubsystem* m_subsystem;
};
