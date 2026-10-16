<#
.SYNOPSIS
    Installs or updates the VexU command framework in a PROS project.

.DESCRIPTION
    Workflow for a new robot project:
        1. pros conduct new-project <dir>    (PROS kernel)
        2. install LemLib into it             (see the LemLib docs)
        3. run this script against <dir>      (this framework)

    Every file in manifest.json has a role:
        core - framework-owned. Installed, and replaced on every update.
        seed - a starting point you're expected to edit (robot.cpp, auto.cpp,
               globals.h). Only copied if it doesn't exist yet - never
               overwritten.

    The script writes framework.lock.json into the project, recording the hash
    of every core file it installed. On the next update, a core file whose
    hash no longer matches the lock has been edited in the project; it is
    skipped with a warning instead of being clobbered (use -Force to overwrite
    it anyway - a .bak copy is kept). Commit framework.lock.json with the
    project.

    Run it again with a newer package to update. Re-running with the same
    package is a no-op.

.PARAMETER Target
    The PROS project to install into. Defaults to the current directory.

.PARAMETER Force
    Overwrite locally edited core files (keeping a .bak copy), and install even
    if the kernel/LemLib check fails.

.PARAMETER DryRun
    Show what would happen without changing anything.

.EXAMPLE
    ./install.ps1 -Target C:\robots\my-robot -DryRun
#>
[CmdletBinding()]
param(
    [string]$Target = (Get-Location).Path,
    [switch]$Force,
    [switch]$DryRun
)

$ErrorActionPreference = 'Stop'

$packageDir = $PSScriptRoot
$payloadDir = Join-Path $packageDir 'files'
$manifest = Get-Content -Raw -LiteralPath (Join-Path $packageDir 'manifest.json') | ConvertFrom-Json

function Get-NormalizedHash([string]$Path) {
    if (-not (Test-Path -LiteralPath $Path -PathType Leaf)) { return $null }
    $text = [IO.File]::ReadAllText($Path).Replace("`r`n", "`n")
    $sha = [Security.Cryptography.SHA256]::Create()
    try { $bytes = $sha.ComputeHash([Text.Encoding]::UTF8.GetBytes($text)) } finally { $sha.Dispose() }
    return ([BitConverter]::ToString($bytes) -replace '-', '').ToLowerInvariant()
}

$script:changes = 0
function Report([string]$Tag, [string]$Path, [ConsoleColor]$Color, [string]$Note = '') {
    $script:changes++
    Write-Host ('  {0,-10} {1}' -f $Tag, $Path) -ForegroundColor $Color -NoNewline
    if ($Note) { Write-Host "  ($Note)" -ForegroundColor DarkGray } else { Write-Host '' }
}

function Install-File([string]$From, [string]$To, [bool]$Backup) {
    if ($DryRun) { return }
    if ($Backup) { Copy-Item -LiteralPath $To -Destination "$To.bak" -Force }
    New-Item -ItemType Directory -Force -Path (Split-Path -Parent $To) | Out-Null
    Copy-Item -LiteralPath $From -Destination $To -Force
}

# ---------------------------------------------------------------------------
# Sanity checks: is this a PROS project with the expected kernel and LemLib?
# ---------------------------------------------------------------------------
if (-not (Test-Path -LiteralPath $Target -PathType Container)) { throw "Target '$Target' does not exist." }
$Target = (Resolve-Path -LiteralPath $Target).Path
$projectFile = Join-Path $Target 'project.pros'
if (-not (Test-Path -LiteralPath $projectFile)) {
    throw "'$Target' is not a PROS project (no project.pros). Create one with 'pros conduct new-project', or pass -Target <project dir>."
}

$templates = (Get-Content -Raw -LiteralPath $projectFile | ConvertFrom-Json).'py/state'.templates
$problems = @()
foreach ($req in $manifest.requires.PSObject.Properties) {
    $installed = $templates.($req.Name)
    if (-not $installed) {
        $problems += "$($req.Name) is not installed in this project (framework expects $($req.Value))."
    } elseif ($installed.version -ne $req.Value) {
        Write-Host "Note: project has $($req.Name) $($installed.version); framework was validated against $($req.Value)." -ForegroundColor Yellow
    }
}
if ($problems) {
    $problems | ForEach-Object { Write-Host $_ -ForegroundColor Red }
    if (-not $Force) { throw 'Install the missing templates first (or re-run with -Force).' }
}

# ---------------------------------------------------------------------------
# Install
# ---------------------------------------------------------------------------
$lockPath = Join-Path $Target 'framework.lock.json'
$oldLock = @{}
$oldVersion = $null
if (Test-Path -LiteralPath $lockPath) {
    $lockJson = Get-Content -Raw -LiteralPath $lockPath | ConvertFrom-Json
    $oldVersion = $lockJson.version
    foreach ($p in $lockJson.files.PSObject.Properties) { $oldLock[$p.Name] = $p.Value }
}

$action = if (-not $oldVersion) { "Installing framework $($manifest.version)" }
          elseif ($oldVersion -ne $manifest.version) { "Updating framework $oldVersion -> $($manifest.version)" }
          else { "Checking framework $($manifest.version)" }
if ($DryRun) { $action += ' (dry run - nothing will be written)' }
Write-Host "$action in $Target"

$newLock = @{}
$skipped = 0

foreach ($f in $manifest.files) {
    $src  = Join-Path $payloadDir $f.path
    $dst  = Join-Path $Target $f.path
    $have = Get-NormalizedHash $dst

    if ($f.role -eq 'seed') {
        if ($null -eq $have) {
            Install-File $src $dst $false
            Report 'added' $f.path Green 'starter file - yours to edit'
        }
        continue
    }

    $newLock[$f.path] = $f.sha256
    $installed = $oldLock[$f.path]

    if ($have -eq $f.sha256) { continue }

    if ($null -eq $have) {
        Install-File $src $dst $false
        Report 'added' $f.path Green
        continue
    }

    if ($installed -and $have -ne $installed -and -not $Force) {
        Report 'SKIPPED' $f.path Red 'edited in this project - re-run with -Force to overwrite (keeps a .bak)'
        $newLock[$f.path] = $installed   # still the version we last installed
        $skipped++
        continue
    }

    # Back up anything we didn't put there ourselves (e.g. the PROS default
    # main.cpp on first install, or a local edit being forced over).
    $backup = $have -ne $installed
    Install-File $src $dst $backup
    Report 'updated' $f.path Cyan $(if ($backup) { "previous copy saved as $($f.path).bak" } else { '' })
}

# Core files dropped from the framework since the last install.
foreach ($path in $oldLock.Keys) {
    if ($newLock.ContainsKey($path)) { continue }
    $dst = Join-Path $Target $path
    $have = Get-NormalizedHash $dst
    if ($null -eq $have) { continue }
    if ($have -eq $oldLock[$path] -or $Force) {
        if (-not $DryRun) {
            if ($have -ne $oldLock[$path]) { Copy-Item -LiteralPath $dst -Destination "$dst.bak" -Force }
            Remove-Item -LiteralPath $dst -Force
        }
        Report 'removed' $path Yellow 'no longer part of the framework'
    } else {
        Report 'SKIPPED' $path Red 'removed from the framework but edited here - delete it by hand (or -Force)'
        $skipped++
    }
}

if (-not $DryRun) {
    $entries = @($newLock.Keys | Sort-Object | ForEach-Object { '    "{0}": "{1}"' -f $_, $newLock[$_] })
    $text = @(
        '{'
        ('  "framework": "{0}",' -f $manifest.name)
        ('  "version": "{0}",' -f $manifest.version)
        '  "files": {'
        ($entries -join ",`n")
        '  }'
        '}'
        ''
    ) -join "`n"
    [IO.File]::WriteAllText($lockPath, $text, (New-Object Text.UTF8Encoding $false))
}

if ($skipped -gt 0) {
    Write-Host "Done, but $skipped file(s) were skipped - see above." -ForegroundColor Yellow
    exit 1
}
if ($script:changes -eq 0) {
    Write-Host 'Already up to date.' -ForegroundColor Green
    exit 0
}
Write-Host 'Done. Build with "pros make". See FRAMEWORK_GUIDE.md to get started.' -ForegroundColor Green
