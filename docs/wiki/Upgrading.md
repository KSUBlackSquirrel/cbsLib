# Upgrading

From your project folder, in the PROS terminal:

```
make cbs-upgrade
```

This upgrades the library and every installed extension to the newest version the PROS CLI knows about (it runs `pros c upgrade` for each cbsLib template listed in `project.pros`). Run `pros c update` first if you want the CLI to check the depot for new versions.

## What an upgrade changes

An upgrade replaces the **library files**: everything under `include/command-based-scheduler/` and `src/command-based-scheduler/`, plus the scripts in `firmware/command-based-scheduler/`.

It never touches your code: `robot.cpp`, `auto.cpp`, `globals.h`, `main.cpp`, `main.h`, your subsystems and commands, and anything else you wrote. Starter code is copied into a project once and belongs to you from then on.

## Edited library files

Library files aren't meant to be edited, because an upgrade replaces them. To make sure an upgrade never silently throws away a change, each template ships a checksum list of its library files, and:

- every build warns about library files that changed since they were installed
- `make cbs-upgrade` stops and lists those files instead of upgrading

If you see the warning, move your change into your own files (a subclass, a helper in `globals.h`, or your own subsystem), then upgrade. To upgrade anyway, run:

```
make cbs-upgrade FORCE=1
```

This copies the edited files into `cbs-backup/<date-time>/` first, then upgrades. Line ending changes don't count as edits.

> **Note:** `pros c upgrade command-based-scheduler` still works on its own, but it replaces edited library files without checking. Prefer `make cbs-upgrade`.

## Upgrading the PROS kernel

cbsLib supports PROS kernel 4.2.3 and newer 4.x kernels. Upgrade the kernel the usual PROS way (`pros c upgrade kernel`); it doesn't affect cbsLib's files.
