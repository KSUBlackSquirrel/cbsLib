# Command-Based Scheduler - project setup and code generators
#
# Run once after "pros c apply command-based-scheduler" in a new project, to
# replace PROS's demo main.cpp/main.h and create the standard folders:
#
#     make cbs-patch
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
CBS_SCRIPTS:=$(FWDIR)/command-based-scheduler

.PHONY: cbs-patch subsystem command

cbs-patch:
	@sh "$(CBS_SCRIPTS)/patch.sh" "$(FORCE)"

subsystem:
	@sh "$(CBS_SCRIPTS)/new.sh" subsystem "$(NAME)" "" "$(CBS_AUTO_REGISTER)"

command:
	@sh "$(CBS_SCRIPTS)/new.sh" command "$(NAME)" "$(SUBSYSTEM)" "$(CBS_AUTO_REGISTER)"

# Nothing starts the scheduler until main.cpp calls Scheduler::begin() -
# remind projects that haven't run "make cbs-patch" yet
ifeq ($(filter cbs-patch subsystem command,$(MAKECMDGOALS)),)
ifeq ($(shell grep -l "Scheduler::getInstance().begin()" $(SRCDIR)/*.cpp 2>/dev/null),)
$(warning Command-Based Scheduler: nothing in src/ starts the scheduler - run "make cbs-patch" once to set up main.cpp)
endif
endif
