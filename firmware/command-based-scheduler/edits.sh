#!/bin/sh
# Finds library files that changed since they were installed. Each template
# ships a checksum list in firmware/command-based-scheduler/*.cksum, one line
# per file it replaces on upgrade:
#
#     <checksum> <size> <path>
#
# Checksums ignore carriage returns, so a checkout that converts line endings
# doesn't count as an edit.
#
# Usage:
#     edits.sh manifest FILE...   print the checksum list for FILEs
#     edits.sh list               print each installed file that differs from its list

set -e

dir=firmware/command-based-scheduler

sum() {
    tr -d '\r' < "$1" | cksum
}

case "$1" in
    manifest)
        shift
        for f in "$@"; do
            printf '%s %s\n' "$(sum "$f")" "$f"
        done
        ;;
    list)
        for manifest in "$dir"/*.cksum; do
            [ -f "$manifest" ] || continue
            tr -d '\r' < "$manifest" | while read -r crc size path; do
                [ -n "$path" ] || continue
                if [ ! -f "$path" ]; then
                    printf '%s (deleted)\n' "$path"
                elif [ "$(sum "$path")" != "$crc $size" ]; then
                    printf '%s\n' "$path"
                fi
            done
        done
        ;;
    *)
        printf 'usage: edits.sh manifest FILE... | edits.sh list\n' >&2
        exit 2
        ;;
esac
