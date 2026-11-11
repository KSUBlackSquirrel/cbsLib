#!/bin/sh
# One-time setup after installing the Command-Based Scheduler into a new PROS
# project. Run it through make from the project folder (see
# command-based-scheduler.mk):
#
#     pros c apply command-based-scheduler
#     make cbs-patch
#
# Replaces PROS's demo src/main.cpp and include/main.h with the framework's,
# removes PROS's other unused main files and creates the standard folders.
#
# Usage: patch.sh [force]

set -e

force=${1:-0}
from=firmware/command-based-scheduler

fail() {
    printf 'error: %s\n' "$1" >&2
    exit 1
}

if grep -q 'Scheduler::getInstance().begin()' src/main.cpp 2>/dev/null; then
    printf 'Already patched - src/main.cpp starts the scheduler.\n'
    exit 0
fi

[ -f "$from/main.cpp" ] && [ -f "$from/main.h" ] ||
    fail "$from/main.cpp or main.h is missing - reinstall with: pros c apply command-based-scheduler --force-apply"

if [ -f src/main.cpp ] && ! grep -q 'Hello PROS User!' src/main.cpp && [ "$force" != 1 ]; then
    fail "src/main.cpp isn't PROS's demo and would be replaced. Move your code out of it, then run: make cbs-patch FORCE=1"
fi

cp "$from/main.cpp" src/main.cpp
cp "$from/main.h" include/main.h
printf 'Replaced src/main.cpp and include/main.h\n'

for f in src/main.c src/main.cc include/main.hpp include/main.hh; do
    if [ -f "$f" ]; then
        rm "$f"
        printf 'Removed %s\n' "$f"
    fi
done

for d in include/subsystems include/commands src/subsystems src/commands; do
    if [ ! -d "$d" ]; then
        mkdir -p "$d"
        printf 'Created %s/\n' "$d"
    fi
done

printf 'Done - build with: pros make\n'
