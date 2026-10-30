# Command-Based Scheduler - code generators
#
# Create a new subsystem or command from the templates in
# include/command-based-scheduler/templates/, from the project folder:
#
#     make subsystem NAME=Intake
#     make command NAME=SpinIntake SUBSYSTEM=Intake
#     make command NAME=Rumble
#
# "Subsystem"/"Command" is added to the name if you leave it off, so
# NAME=Intake creates IntakeSubsystem in include/subsystems/intakeSubsystem.h.
# SUBSYSTEM is optional: with it the command controls that subsystem, without
# it the command has no requirements.
#
# The new file is also added to src/robot.cpp (an #include and a declaration,
# placed above the "cbs:" marker comments). To only create the file and print
# the lines to add yourself, put this in your Makefile:
#
#     CBS_AUTO_REGISTER:=0

CBS_AUTO_REGISTER?=1
CBS_GENERATOR:=$(FWDIR)/command-based-scheduler-new.sh

.PHONY: subsystem command

subsystem:
	@sh "$(CBS_GENERATOR)" subsystem "$(NAME)" "" "$(CBS_AUTO_REGISTER)"

command:
	@sh "$(CBS_GENERATOR)" command "$(NAME)" "$(SUBSYSTEM)" "$(CBS_AUTO_REGISTER)"
