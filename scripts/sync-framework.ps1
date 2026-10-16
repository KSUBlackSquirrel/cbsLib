<#
.SYNOPSIS
    Keeps the framework package (framework/files/) in sync with the framework
    files in this reference repo, in both directions.

.DESCRIPTION
    This repo is a full, buildable PROS + LemLib project used to validate the
    framework. framework/ is the drop-in package other projects install from.
    Every file listed in framework/manifest.json has three hashes compared:

        repo     - the file in this project (include/custom/..., src/..., ...)
        package  - the copy under framework/files/
        manifest - the hash recorded at the last sync

    and the side that differs from the manifest wins:

        repo changed, package untouched     -> copied repo -> package
        package changed, repo untouched     -> copied package -> repo
        both changed (and differ)           -> CONFLICT, nothing copied
        deleted in repo, package untouched  -> removed from package + manifest

    Hashes ignore CRLF vs LF so git line-ending settings don't cause false
    changes. Files that appear under the manifest's watchDirs (on either side)
    but aren't in the manifest are reported; pass -IncludeNew to add them as
    "core" files.

.PARAMETER Check
    Report only - change nothing. Exits 1 if anything is out of sync, so it
    can be used as a pre-commit hook or CI step.

.PARAMETER IncludeNew
    Add untracked files found under watchDirs to the package as "core" files.

.PARAMETER Version
    Set the package version recorded in the manifest (e.g. 0.2.0).

.EXAMPLE
    ./scripts/sync-framework.ps1 -Check
.EXAMPLE
    ./scripts/sync-framework.ps1 -Version 0.2.0
#>
[CmdletBinding()]
param(
    [switch]$Check,
    [switch]$IncludeNew,
    [string]$Version
)

$ErrorActionPreference = 'Stop'

$repoRoot     = (Resolve-Path (Join-Path $PSScriptRoot '..')).Path
$packageDir   = Join-Path $repoRoot 'framework'
$payloadDir   = Join-Path $packageDir 'files'
$manifestPath = Join-Path $packageDir 'manifest.json'

function Get-NormalizedHash([string]$Path) {
    if (-not (Test-Path -LiteralPath $Path -PathType Leaf)) { return $null }
    $text = [IO.File]::ReadAllText($Path).Replace("`r`n", "`n")
    $sha = [Security.Cryptography.SHA256]::Create()
    try { $bytes = $sha.ComputeHash([Text.Encoding]::UTF8.GetBytes($text)) } finally { $sha.Dispose() }
    return ([BitConverter]::ToString($bytes) -replace '-', '').ToLowerInvariant()
}

function Copy-Framework([string]$From, [string]$To) {
    New-Item -ItemType Directory -Force -Path (Split-Path -Parent $To) | Out-Null
    Copy-Item -LiteralPath $From -Destination $To -Force
}

function Get-RelativeFiles([string]$Root, [string[]]$Dirs) {
    foreach ($dir in $Dirs) {
        $full = Join-Path $Root $dir
        if (-not (Test-Path -LiteralPath $full)) { continue }
        Get-ChildItem -LiteralPath $full -Recurse -File | ForEach-Object {
            $_.FullName.Substring($Root.Length).TrimStart('\', '/') -replace '\\', '/'
        }
    }
}

# Hand-formatted so the manifest diffs cleanly (one file per line), which
# ConvertTo-Json in Windows PowerShell 5.1 doesn't do.
function Write-Manifest($Manifest, [string]$Path) {
    $requires = @($Manifest.requires.PSObject.Properties | ForEach-Object { '    "{0}": "{1}"' -f $_.Name, $_.Value })
    $watch    = @($Manifest.watchDirs | ForEach-Object { '    "{0}"' -f $_ })
    $files    = @($Manifest.files | ForEach-Object {
        '    {{ "path": "{0}", "role": "{1}", "sha256": "{2}" }}' -f $_.path, $_.role, $_.sha256
    })
    $text = @(
        '{'
        ('  "name": "{0}",' -f $Manifest.name)
        ('  "version": "{0}",' -f $Manifest.version)
        '  "requires": {'
        ($requires -join ",`n")
        '  },'
        '  "watchDirs": ['
        ($watch -join ",`n")
        '  ],'
        '  "files": ['
        ($files -join ",`n")
        '  ]'
        '}'
        ''
    ) -join "`n"
    [IO.File]::WriteAllText($Path, $text, (New-Object Text.UTF8Encoding $false))
}

$manifest = Get-Content -Raw -LiteralPath $manifestPath | ConvertFrom-Json
$verb = if ($Check) { 'would ' } else { '' }

$drift = 0           # changes that need (or got) syncing
$conflicts = 0       # changes that need a human
$untrackedLeft = 0   # new files not added (no -IncludeNew)
$packageChanged = $false
$manifestChanged = $false
$kept = New-Object System.Collections.Generic.List[object]

function Report([string]$Tag, [string]$Path, [ConsoleColor]$Color, [string]$Note = '') {
    Write-Host ('  {0,-16} {1}' -f $Tag, $Path) -ForegroundColor $Color -NoNewline
    if ($Note) { Write-Host "  ($Note)" -ForegroundColor DarkGray } else { Write-Host '' }
}

Write-Host "Framework package $($manifest.name) v$($manifest.version)"

foreach ($f in $manifest.files) {
    $repoFile = Join-Path $repoRoot $f.path
    $pkgFile  = Join-Path $payloadDir $f.path
    $r = Get-NormalizedHash $repoFile
    $p = Get-NormalizedHash $pkgFile
    $m = if ($f.sha256) { $f.sha256 } else { $null }

    if ($null -eq $r -and $null -eq $p) {
        Report 'MISSING' $f.path Red "${verb}drop from manifest - not in repo or package"
        $drift++; $manifestChanged = $true
        continue
    }

    if ($r -eq $p) {
        if ($m -ne $r) { $f.sha256 = $r; $manifestChanged = $true }
        $kept.Add($f)
        continue
    }

    if ($null -eq $r) {
        if ($p -eq $m) {
            Report 'deleted' $f.path Yellow "${verb}remove from package"
            if (-not $Check) { Remove-Item -LiteralPath $pkgFile -Force }
            $drift++; $packageChanged = $true; $manifestChanged = $true
        } else {
            Report 'CONFLICT' $f.path Red 'deleted in repo but edited in package - resolve by hand'
            $conflicts++; $kept.Add($f)
        }
        continue
    }

    if ($null -eq $p -or $p -eq $m) {
        Report 'repo -> package' $f.path Cyan
        if (-not $Check) { Copy-Framework $repoFile $pkgFile }
        $f.sha256 = $r; $drift++; $packageChanged = $true; $manifestChanged = $true
    } elseif ($r -eq $m) {
        Report 'package -> repo' $f.path Magenta
        if (-not $Check) { Copy-Framework $pkgFile $repoFile }
        $f.sha256 = $p; $drift++; $manifestChanged = $true
    } else {
        Report 'CONFLICT' $f.path Red 'changed in both repo and package - make them match, then re-run'
        $conflicts++
    }
    $kept.Add($f)
}

# Files under the watched framework directories that the manifest doesn't know about.
$known = @{}
foreach ($f in $manifest.files) { $known[$f.path] = $true }
$untracked = @(
    @(Get-RelativeFiles $repoRoot $manifest.watchDirs) + @(Get-RelativeFiles $payloadDir $manifest.watchDirs) |
        Where-Object { -not $known.ContainsKey($_) } | Sort-Object -Unique
)
foreach ($path in $untracked) {
    if (-not $IncludeNew) {
        Report 'untracked' $path Yellow 'not in manifest - re-run with -IncludeNew to add it'
        $untrackedLeft++
        continue
    }
    $repoFile = Join-Path $repoRoot $path
    $pkgFile  = Join-Path $payloadDir $path
    $r = Get-NormalizedHash $repoFile
    $p = Get-NormalizedHash $pkgFile
    if ($null -ne $r -and $null -ne $p -and $r -ne $p) {
        Report 'CONFLICT' $path Red 'new on both sides with different contents'
        $conflicts++
        continue
    }
    Report 'added' $path Green
    if (-not $Check) {
        if ($null -eq $p) { Copy-Framework $repoFile $pkgFile } elseif ($null -eq $r) { Copy-Framework $pkgFile $repoFile }
    }
    $kept.Add([pscustomobject]@{ path = $path; role = 'core'; sha256 = $(if ($r) { $r } else { $p }) })
    $drift++; $packageChanged = $true; $manifestChanged = $true
}

if ($Version -and $Version -ne $manifest.version) {
    Write-Host "  version          $($manifest.version) -> $Version" -ForegroundColor Green
    $manifest.version = $Version
    $manifestChanged = $true
}

$manifest.files = $kept.ToArray()

if (-not $Check -and $manifestChanged) { Write-Manifest $manifest $manifestPath }

if ($drift -eq 0 -and $conflicts -eq 0 -and $untrackedLeft -eq 0) {
    Write-Host 'Everything in sync.' -ForegroundColor Green
} elseif ($Check) {
    Write-Host "$drift file(s) out of sync, $untrackedLeft untracked, $conflicts conflict(s). Run without -Check to sync." -ForegroundColor Yellow
} else {
    Write-Host "Synced $drift file(s)." -ForegroundColor Green
    if ($untrackedLeft -gt 0) { Write-Host "$untrackedLeft untracked file(s) not added - see above." -ForegroundColor Yellow }
    if ($conflicts -gt 0) { Write-Host "$conflicts conflict(s) left untouched - see above." -ForegroundColor Red }
    if ($packageChanged -and -not $Version) {
        Write-Host "Package contents changed - consider bumping the version (currently $($manifest.version)) with -Version." -ForegroundColor DarkGray
    }
}

if ($conflicts -gt 0 -or ($Check -and ($drift -gt 0 -or $untrackedLeft -gt 0))) { exit 1 }
