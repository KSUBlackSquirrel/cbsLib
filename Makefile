################################################################################
######################### User configurable parameters #########################
# filename extensions
CEXTS:=c
ASMEXTS:=s S
CXXEXTS:=cpp c++ cc

# probably shouldn't modify these, but you may need them below
ROOT=.
FWDIR:=$(ROOT)/firmware
BINDIR=$(ROOT)/bin
SRCDIR=$(ROOT)/src
INCDIR=$(ROOT)/include

WARNFLAGS+=
EXTRA_CFLAGS=
EXTRA_CXXFLAGS=

# Set to 1 to enable hot/cold linking
USE_PACKAGE:=1

# Add libraries you do not wish to include in the cold image here
# EXCLUDE_COLD_LIBRARIES:= $(FWDIR)/your_library.a
EXCLUDE_COLD_LIBRARIES:= 

# Set this to 1 to add additional rules to compile your project as a PROS library template
IS_LIBRARY:=0
# Be sure that your header files are in the include directory inside of a folder with the
# same name as what you set LIBNAME to below.
LIBNAME:=command-based-scheduler
VERSION:=0.4.2
# EXCLUDE_SRC_FROM_LIB= $(SRCDIR)/unpublishedfile.c
# this line excludes opcontrol.c and similar files
EXCLUDE_SRC_FROM_LIB+=$(foreach file, $(SRCDIR)/main,$(foreach cext,$(CEXTS),$(file).$(cext)) $(foreach cxxext,$(CXXEXTS),$(file).$(cxxext)))

# files that get distributed to every user (beyond your source archive) - add
# whatever files you want here. This line is configured to add all header files
# that are in the directory include/LIBNAME
TEMPLATE_FILES=$(INCDIR)/$(LIBNAME)/*.h $(INCDIR)/$(LIBNAME)/*.hpp

################################################################################
# Command-Based Scheduler packaging
#
# "make template" builds one PROS template zip per variant into $(CBS_OUT):
#   command-based-scheduler          - library + starter code (the default)
#   command-based-scheduler-minimum  - library + variants/minimum/
#   command-based-scheduler-watchdog - the watchdog extension
# plus the same templates under the short names "cbs", "cbsm" and "cbsw", so
# "pros c apply cbs" works too.
#
# Library files are system files (replaced on upgrade). Starter and minimum
# files are user files (copied once, never overwritten).
#
# src/main.cpp and include/main.h ship as library copies in
# firmware/command-based-scheduler/ - "make cbs-patch" installs them over
# PROS's demo versions once, after which they belong to the team.
#
# Files under variants/minimum/ install at the same paths as the starter
# files they replace, e.g. variants/minimum/src/robot.cpp -> src/robot.cpp.
# The minimum template also gets blank copies of the library templates in
# include/subsystems/ and include/commands/.
CBS_KERNELS:=^4.2.3
CBS_OUT:=template
CBS_STAGE:=$(CBS_OUT)/stage

CBS_SCRIPT_DIR:=firmware/command-based-scheduler
CBS_TEMPLATES:=include/command-based-scheduler/templates
CBS_LIBRARY_FILES:=$(wildcard include/command-based-scheduler/*.h) \
                   $(wildcard $(CBS_TEMPLATES)/*.h) \
                   $(wildcard src/command-based-scheduler/*.cpp) \
                   firmware/command-based-scheduler.mk \
                   $(CBS_SCRIPT_DIR)/new.sh $(CBS_SCRIPT_DIR)/patch.sh \
                   $(CBS_SCRIPT_DIR)/edits.sh $(CBS_SCRIPT_DIR)/upgrade.sh \
                   $(CBS_SCRIPT_DIR)/main.cpp $(CBS_SCRIPT_DIR)/main.h
CBS_STARTER_FILES:=src/robot.cpp src/auto.cpp include/globals.h \
                   include/subsystems/example_subsystem.h \
                   include/commands/example_command.h
CBS_MINIMUM_DIR:=variants/minimum
CBS_MINIMUM_FILES:=$(patsubst $(CBS_MINIMUM_DIR)/%,%,$(wildcard $(CBS_MINIMUM_DIR)/src/*.cpp $(CBS_MINIMUM_DIR)/include/*.h)) \
                   include/subsystems/template_subsystem.h \
                   include/commands/template_command.h
CBS_WATCHDOG_FILES:=include/command-based-scheduler/extensions/watchdog.h

# $(call cbs_template,name,system files,user files,folder the user files are copied from,short name,checksum list)
# Files already in the stage folder are kept; the rest are copied from the
# given folder when it has them, otherwise from the repo. With a short name,
# a second template with the same files is built under that name. The
# checksum list, $(CBS_SCRIPT_DIR)/<checksum list>.cksum, records the system
# files as shipped, for edits.sh to compare installed files against.
define cbs_template
	@for f in $(2) $(3); do \
		d="$(CBS_STAGE)/$(1)/$$f"; [ -e "$$d" ] && continue; mkdir -p "$$(dirname "$$d")"; \
		if [ -n "$(4)" ] && [ -e "$(4)/$$f" ]; then cp "$(4)/$$f" "$$d"; else cp "$$f" "$$d"; fi; \
	done
	@mkdir -p "$(CBS_STAGE)/$(1)/$(CBS_SCRIPT_DIR)"
	@cd "$(CBS_STAGE)/$(1)" && sh "$(CURDIR)/$(CBS_SCRIPT_DIR)/edits.sh" manifest $(2) > "$(CBS_SCRIPT_DIR)/$(6).cksum"
	$(foreach n,$(1) $(5),pros c create-template "$(CBS_STAGE)/$(1)" $(n) $(VERSION) --target v5 --kernels "$(CBS_KERNELS)" \
		--destination "$(CBS_OUT)/$(n)@$(VERSION).zip" \
		$(foreach f,$(2) $(CBS_SCRIPT_DIR)/$(6).cksum,--system "$(f)") $(foreach f,$(3),--user "$(f)") \
		&& test -f "$(CBS_OUT)/$(n)@$(VERSION).zip" || { echo "error: pros didn't create $(n)@$(VERSION).zip" >&2; exit 1; };)
endef

# $(call cbs_stage_patch,name) - the main.cpp/main.h copies "make cbs-patch" installs
define cbs_stage_patch
	@mkdir -p "$(CBS_STAGE)/$(1)/$(CBS_SCRIPT_DIR)"
	@cp src/main.cpp include/main.h "$(CBS_STAGE)/$(1)/$(CBS_SCRIPT_DIR)/"
endef

# $(call cbs_stage_blank_templates,name) - copies of the library templates,
# without their "copy this file" doc comment, as starting files
define cbs_stage_blank_templates
	@mkdir -p "$(CBS_STAGE)/$(1)/include/subsystems" "$(CBS_STAGE)/$(1)/include/commands"
	@sed -e '/^\/\*\*/,/^ \*\//d' $(CBS_TEMPLATES)/template_subsystem.h > "$(CBS_STAGE)/$(1)/include/subsystems/template_subsystem.h"
	@sed -e '/^\/\*\*/,/^ \*\//d' -e 's|command-based-scheduler/templates/|subsystems/|' \
		$(CBS_TEMPLATES)/template_command.h > "$(CBS_STAGE)/$(1)/include/commands/template_command.h"
endef

.PHONY: template clean-template
template: clean-template
	@mkdir -p "$(CBS_OUT)"
	$(call cbs_stage_patch,command-based-scheduler)
	$(call cbs_template,command-based-scheduler,$(CBS_LIBRARY_FILES),$(CBS_STARTER_FILES),,cbs,library)
	$(call cbs_stage_patch,command-based-scheduler-minimum)
	$(call cbs_stage_blank_templates,command-based-scheduler-minimum)
	$(call cbs_template,command-based-scheduler-minimum,$(CBS_LIBRARY_FILES),$(CBS_MINIMUM_FILES),$(CBS_MINIMUM_DIR),cbsm,library)
	$(call cbs_template,command-based-scheduler-watchdog,$(CBS_WATCHDOG_FILES),,,cbsw,watchdog)
	@rm -rf "$(CBS_STAGE)"

clean-template:
	-@rm -rf "$(CBS_OUT)"

################################################################################
# Development setup
#
# The PROS kernel and LVGL aren't committed to this repo. "make setup" installs
# them (common.mk, include/pros/, include/liblvgl/, firmware/*.a, ...) from the
# PROS CLI. PROS also rewrites .gitignore and project.pros when it applies a
# template, so those two are saved first and put back afterwards.
CBS_DEV_KERNEL:=4.2.3
CBS_DEV_LVGL:=9.2.0

.PHONY: setup
setup:
	@cp .gitignore .cbs-setup.gitignore && cp project.pros .cbs-setup.project.pros; \
	pros c apply kernel@$(CBS_DEV_KERNEL) --force-apply --no-upgrade-user-files && \
	pros c apply liblvgl@$(CBS_DEV_LVGL) --force-apply --no-upgrade-user-files; s=$$?; \
	mv .cbs-setup.gitignore .gitignore; mv .cbs-setup.project.pros project.pros; exit $$s
	@test -f common.mk || { echo "error: PROS didn't install the kernel (is the PROS CLI installed?)" >&2; exit 1; }

.DEFAULT_GOAL=quick

################################################################################
################################################################################
########## Nothing below this line should be edited by typical users ###########
-include ./common.mk
