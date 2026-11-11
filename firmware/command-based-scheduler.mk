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
#
# Upgrade the library and every installed extension:
#
#     make cbs-upgrade
#
# Library files are replaced on upgrade, so every build warns about library
# files that changed since they were installed, and "make cbs-upgrade" stops
# until they're moved into your own files. "make cbs-upgrade FORCE=1" copies
# them into cbs-backup/ and upgrades anyway.

CBS_AUTO_REGISTER?=1
CBS_SCRIPTS:=$(FWDIR)/command-based-scheduler

.PHONY: cbs-patch cbs-upgrade subsystem command

cbs-patch:
	@sh "$(CBS_SCRIPTS)/patch.sh" "$(FORCE)"

cbs-upgrade:
	@sh "$(CBS_SCRIPTS)/upgrade.sh" "$(FORCE)"

subsystem:
	@sh "$(CBS_SCRIPTS)/new.sh" subsystem "$(NAME)" "" "$(CBS_AUTO_REGISTER)"

command:
	@sh "$(CBS_SCRIPTS)/new.sh" command "$(NAME)" "$(SUBSYSTEM)" "$(CBS_AUTO_REGISTER)"

# Nothing starts the scheduler until main.cpp calls Scheduler::begin() -
# remind projects that haven't run "make cbs-patch" yet
ifeq ($(filter cbs-patch cbs-upgrade subsystem command,$(MAKECMDGOALS)),)
ifeq ($(shell grep -l "Scheduler::getInstance().begin()" $(SRCDIR)/*.cpp 2>/dev/null),)
$(warning Command-Based Scheduler: nothing in src/ starts the scheduler - run "make cbs-patch" once to set up main.cpp)
endif

# Library files edited since they were installed (checked when the installed
# templates' checksum lists are present)
ifneq ($(wildcard $(CBS_SCRIPTS)/*.cksum),)
CBS_EDITED:=$(shell sh "$(CBS_SCRIPTS)/edits.sh" list 2>/dev/null)
ifneq ($(CBS_EDITED),)
$(warning Command-Based Scheduler: library files changed since they were installed, and an upgrade replaces them: $(CBS_EDITED))
endif
endif
endif
