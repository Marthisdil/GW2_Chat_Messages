# SPDX-License-Identifier: LGPL-3.0-only
# The clang part of the security audit (docs/security-audit.md): clang-tidy (checks in
# .clang-tidy) and clangd --check on our own sources (src\ and tools\pack_check\), using build\compile_commands.json.
# Reports go to build\audit\ (ignored by git); a summary is printed at the end.
#
# Usage:
#   powershell -NoProfile -ExecutionPolicy Bypass -File tools\run_audit.ps1            # all of them
#   powershell -NoProfile -ExecutionPolicy Bypass -File tools\run_audit.ps1 -Changed   # files changed vs main
#   ... -Base <ref>   compare with another branch, tag or commit instead of main
#   ... -Tests        also audit tests\*.cpp
#   ... -Jobs <n>     how many files at once. Without it: one per processor on GitHub, and half of
#                     the processors on a PC, at low priority, so a game can go on running.
# Exit code: 0 = no findings, 1 = findings to review, 2 = the audit couldn't run, or not for every file.
param([switch]$Changed, [string]$Base = "main", [switch]$Tests, [int]$Jobs = 0)

$ErrorActionPreference = "Stop"
$root   = Split-Path -Parent $PSScriptRoot
$llvm   = "C:\Program Files\LLVM\bin"
$tidy   = Join-Path $llvm "clang-tidy.exe"
$clangd = Join-Path $llvm "clangd.exe"
foreach ($exe in $tidy, $clangd) {
    if (-not (Test-Path $exe)) { Write-Host "Not found: $exe (install LLVM)"; exit 2 }
}

& powershell -NoProfile -ExecutionPolicy Bypass -File (Join-Path $root "tools\compile_commands.ps1")
$db = Join-Path $root "build\compile_commands.json"
if (-not (Test-Path $db)) { Write-Host "No build\compile_commands.json"; exit 2 }
if (-not (Test-Path (Join-Path $root "build\obj\Release\gen\BuildStampGen.h"))) {
    Write-Host "Build Release once first (the build stamp header is missing)."; exit 2
}

# Which files.
$dirs = @("src", "tools/pack_check") + $(if ($Tests) { @("tests") } else { @() })
if ($Changed) {
    # A failed git call (a mistyped or unfetched -Base) must not read as "nothing changed" (SEC-057).
    $ErrorActionPreference = "Continue"
    # @(...) keeps each result an array: one name alone is a string, and += would glue strings.
    $names = @(& git -C $root diff --name-only "$Base...HEAD" -- $dirs)
    if ($LASTEXITCODE -ne 0) { Write-Host "The audit couldn't run: git diff against base '$Base' failed (does it exist? try git fetch)."; exit 2 }
    $names += @(& git -C $root diff --name-only -- $dirs)  # uncommitted edits too
    if ($LASTEXITCODE -ne 0) { Write-Host "The audit couldn't run: git diff of the uncommitted edits failed (base '$Base')."; exit 2 }
    $names += @(& git -C $root ls-files --others --exclude-standard -- $dirs)  # and new files not added yet
    if ($LASTEXITCODE -ne 0) { Write-Host "The audit couldn't run: git ls-files failed (base '$Base')."; exit 2 }
    $ErrorActionPreference = "Stop"
    $files = $names | Where-Object { $_ -match '\.cpp$' } | Sort-Object -Unique |
             ForEach-Object { Join-Path $root $_ } | Where-Object { Test-Path $_ }
    # A changed header: audit the .cpp next to it.
    $headers = $names | Where-Object { $_ -match '\.h$' } | ForEach-Object { Join-Path $root ($_ -replace '\.h$', '.cpp') } | Where-Object { Test-Path $_ }
    $files = @($files) + @($headers) | Sort-Object -Unique
} else {
    $files = $dirs | ForEach-Object { Get-ChildItem (Join-Path $root $_) -Filter *.cpp } | ForEach-Object { $_.FullName }
}
if (-not $files) { Write-Host "No C++ files to audit."; exit 0 }

$out = Join-Path $root "build\audit"
New-Item -ItemType Directory -Force $out | Out-Null
$tidyLog   = Join-Path $out "clang-tidy.txt"
$clangdLog = Join-Path $out "clangd.txt"
# Kept in memory and written once at the end: appending per file fails now and then while
# Dropbox is syncing the log ("Stream was not readable").
$tidyText   = New-Object System.Text.StringBuilder
$clangdText = New-Object System.Text.StringBuilder

$tidyFindings = @()
$clangdErrors = @()
$unfinished   = @()
$bdir = Join-Path $root "build"
$onGitHub = $env:GITHUB_ACTIONS -eq "true"
if ($Jobs -lt 1) { $Jobs = if ($onGitHub) { [Environment]::ProcessorCount } else { [Math]::Max(1, [int][Math]::Floor([Environment]::ProcessorCount / 2)) } }

# One file, in a runspace of its own. Each line of output as plain text: the tools write their
# progress to stderr, which PowerShell would otherwise wrap and decorate as errors.
$auditOne = {
    param($tidy, $clangd, $bdir, $f)
    # A program that can't start leaves the last exit code as it was, so -1 stands there first.
    $global:LASTEXITCODE = -1
    $t = @(& $tidy -p $bdir --quiet $f 2>&1 | ForEach-Object { "$_" })
    $tidyExit = $LASTEXITCODE
    # --check-locations=false: parse the file and report its errors, but skip clangd's own
    # refactoring and hover self-tests at every location (owner, 2026-12-17). They found nothing
    # of ours (their "tweak:" lines were always left out) and took about 10 minutes on Ui.cpp
    # alone, which pushed CI's job past its 30-minute limit.
    $global:LASTEXITCODE = -1
    $c = @(& $clangd "--check=$f" "--check-locations=false" "--compile-commands-dir=$bdir" 2>&1 | ForEach-Object { "$_" })
    [pscustomobject]@{ Tidy = $t; TidyExit = $tidyExit; Clangd = $c; ClangdExit = $LASTEXITCODE }
}

# The programs started from here take over a low priority.
$me = Get-Process -Id $PID
$priority = $me.PriorityClass
$results = @{}
$pool = [runspacefactory]::CreateRunspacePool(1, $Jobs)
try {
    if (-not $onGitHub) { $me.PriorityClass = "BelowNormal" }
    $pool.Open()
    # The biggest files first, so none of them is left to run alone at the end.
    $running = @(foreach ($f in @($files) | Sort-Object { (Get-Item $_).Length } -Descending) {
        $ps = [powershell]::Create()
        $ps.RunspacePool = $pool
        [void]$ps.AddScript($auditOne).AddArgument($tidy).AddArgument($clangd).AddArgument($bdir).AddArgument($f)
        [pscustomobject]@{ File = $f; Shell = $ps; Handle = $ps.BeginInvoke() }
    })
    while ($running.Count) {
        $done = @($running | Where-Object { $_.Handle.IsCompleted })
        foreach ($d in $done) {
            $results[$d.File] = $d.Shell.EndInvoke($d.Handle) | Select-Object -First 1
            $d.Shell.Dispose()
            Write-Host "[$($results.Count)/$(@($files).Count)] $($d.File.Substring($root.Length + 1))"
        }
        $running = @($running | Where-Object { $done -notcontains $_ })
        if (-not $done.Count) { Start-Sleep -Milliseconds 100 }
    }
} finally {
    $pool.Dispose()
    $me.PriorityClass = $priority
}

# A log that can't be written (Dropbox is reading it) must not cost the summary below.
$ErrorActionPreference = "Continue"

# In the files' own order, whichever was ready first.
foreach ($f in $files) {
    $rel = $f.Substring($root.Length + 1)
    $r = $results[$f]
    if (-not $r) { $unfinished += "$rel : not checked"; continue }
    [void]$tidyText.Append("===== $rel`r`n$($r.Tidy -join "`r`n")`r`n")
    [void]$clangdText.Append("===== $rel`r`n$($r.Clangd -join "`r`n")`r`n")
    $found = @($r.Tidy | Where-Object { $_ -match '(warning|error): .*\[([\w.-]+)\]' })
    # "tweak:" lines are clangd testing its own refactorings, not problems in the code.
    $errors = @($r.Clangd | Where-Object { $_ -match '^E\[' -and $_ -notmatch 'tweak:' } | ForEach-Object { "$rel : $_" })
    $tidyFindings += $found
    $clangdErrors += $errors
    # A tool that failed without naming a problem crashed or didn't start: that isn't "no findings".
    if ($r.TidyExit -ne 0 -and -not $found.Count) { $unfinished += "$rel : clang-tidy stopped with exit code $($r.TidyExit)" }
    if ($r.ClangdExit -ne 0 -and -not $errors.Count) { $unfinished += "$rel : clangd stopped with exit code $($r.ClangdExit)" }
}

Set-Content $tidyLog $tidyText.ToString()
Set-Content $clangdLog $clangdText.ToString()

# The same finding is printed once per file that includes the header: count it once.
$tidyFindings = $tidyFindings | ForEach-Object { $_.Trim() } | Sort-Object -Unique
Write-Host ""
Write-Host "clang-tidy: $($tidyFindings.Count) findings in $($files.Count) files (full output: build\audit\clang-tidy.txt)"
$tidyFindings | ForEach-Object { if ($_ -match '\[([\w.-]+)\]\s*$') { $Matches[1] } } | Group-Object | Sort-Object Count -Descending |
    ForEach-Object { Write-Host ("  {0,4}  {1}" -f $_.Count, $_.Name) }
Write-Host "clangd: $($clangdErrors.Count) errors (full output: build\audit\clangd.txt)"
$clangdErrors | Select-Object -First 20 | ForEach-Object { Write-Host "  $_" }
Set-Content (Join-Path $out "findings.txt") ($tidyFindings + $clangdErrors)
Write-Host "All findings, one per line: build\audit\findings.txt"
if ($unfinished.Count) {
    Write-Host "The audit isn't complete. Not checked in full:"
    $unfinished | ForEach-Object { Write-Host "  $_" }
    exit 2
}

if ($tidyFindings.Count -or $clangdErrors.Count) { exit 1 } else { exit 0 }
