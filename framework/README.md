# VexU Command Framework (drop-in package)

An FRC/WPILib-style command-based framework (subsystems, commands, a scheduler, button
bindings) that installs on top of a PROS + LemLib project.

## New project

1. **PROS** - create the project:
   ```
   pros conduct new-project my-robot v5
   ```
2. **LemLib** - install it into the project:
   ```
   cd my-robot
   pros c add-depot LemLib https://raw.githubusercontent.com/LemLib/LemLib/depot/stable.json
   pros c apply LemLib
   ```
3. **This framework** - overlay it, using either of these:
   - **Script (recommended):** from the project folder run
     ```
     powershell -ExecutionPolicy Bypass -File path\to\framework\install.ps1
     ```
     (or `pwsh path/to/framework/install.ps1` on macOS/Linux), or on Windows drag the project
     folder onto `install.cmd`. Add `-DryRun` to preview.
   - **By hand:** copy the *contents* of `files/` into the project root and let it overwrite
     `src/main.cpp` and `include/main.h`. This works, but you won't get a
     `framework.lock.json`, so later updates can't tell framework files you edited from ones
     you didn't.

Then `pros make`, and read `FRAMEWORK_GUIDE.md` (installed into the project root).

## Updating a project

Get the newer `framework/` folder and run `install.ps1` against the project again. It:

- replaces **core** files (framework internals, `main.cpp`, `main.h`, the templates, the
  guide) with the new version,
- **never** touches **seed** files once they exist (`src/robot.cpp`, `src/auto.cpp`,
  `include/custom/globals.h`) - those are yours,
- **skips** any core file you edited in your project and tells you (compared against the
  hashes in `framework.lock.json`); re-run with `-Force` to overwrite it, keeping a `.bak`,
- deletes core files the new version dropped, if you never edited them.

Commit `framework.lock.json` with your project.

## What's in here

| Path            | Purpose                                                              |
|-----------------|----------------------------------------------------------------------|
| `files/`        | The payload, laid out exactly like a PROS project                    |
| `manifest.json` | Version, required PROS kernel/LemLib versions, every file's role + hash |
| `install.ps1`   | Installer/updater (Windows PowerShell 5.1+ or PowerShell 7)          |
| `install.cmd`   | Windows launcher for `install.ps1`, no execution-policy change needed |

This package is generated from the framework's reference repo by
`scripts/sync-framework.ps1` - don't hand-edit `manifest.json`.
