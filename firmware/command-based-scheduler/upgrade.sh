#!/bin/sh
# Upgrades every Command-Based Scheduler template installed in the project
# (the library and any extensions). Run it through make from the project
# folder (see command-based-scheduler.mk):
#
#     make cbs-upgrade
#
# An upgrade replaces every library file, so it stops and lists any library
# file that changed since it was installed. With FORCE=1 it copies those files
# into cbs-backup/<date-time>/ first, then upgrades.
#
# Usage: upgrade.sh [force]

set -e

force=${1:-0}
dir=firmware/command-based-scheduler

fail() {
    printf 'error: %s\n' "$1" >&2
    exit 1
}

[ -f project.pros ] || fail "no project.pros here - run this from the PROS project folder"
command -v pros >/dev/null 2>&1 || fail "the PROS CLI (pros) isn't on PATH - run this from the PROS terminal"

names=$(tr -d '\r' < project.pros | sed -n 's/.*"name": *"\([^"]*\)".*/\1/p' |
    grep -E '^(cbs[a-z]*|command-based-scheduler(-[a-z]+)*)$' || true)
[ -n "$names" ] || fail "project.pros lists no Command-Based Scheduler template"

edited=$(sh "$dir/edits.sh" list)
if [ -n "$edited" ]; then
    if [ "$force" != 1 ]; then
        printf 'error: these library files changed since they were installed, and an upgrade replaces them:\n' >&2
        printf '%s\n' "$edited" | sed 's/^/    /' >&2
        printf 'Move your changes into your own files, or back them up and upgrade with: make cbs-upgrade FORCE=1\n' >&2
        exit 1
    fi
    backup=cbs-backup/$(date +%Y%m%d-%H%M%S)
    printf '%s\n' "$edited" | while IFS= read -r path; do
        case "$path" in *" (deleted)") continue ;; esac
        mkdir -p "$backup/$(dirname "$path")"
        cp "$path" "$backup/$path"
    done
    printf 'Backed up the edited library files to %s/\n' "$backup"
fi

for name in $names; do
    printf 'Upgrading %s\n' "$name"
    pros c upgrade "$name"
done

# pros exits 0 even when an upgrade fails, so check the files it replaces
still=$(sh "$dir/edits.sh" list)
if [ -n "$still" ]; then
    printf 'warning: these library files still differ from the installed version (was there a newer version to install?):\n' >&2
    printf '%s\n' "$still" | sed 's/^/    /' >&2
fi
