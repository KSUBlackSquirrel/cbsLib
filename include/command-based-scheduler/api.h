/**
 * @file api.h
 * @brief Single include for the Command-Based Scheduler
 *
 * Pulls in every public header of the library: the scheduler, controller
 * bindings and the subsystem/command base classes.
 * Include this from main.h (or any file) instead of the individual
 * headers:
 *
 *     #include "command-based-scheduler/api.h"
 *
 * Everything under include/command-based-scheduler/ and
 * src/command-based-scheduler/ is owned by the library and is replaced when
 * you upgrade it. Put your own code somewhere else (e.g. include/subsystems/).
 */
#pragma once

#include "command-based-scheduler/scheduler.h"
#include "command-based-scheduler/controller.h"

#include "command-based-scheduler/subsystemBase.h"
#include "command-based-scheduler/commandBase.h"
