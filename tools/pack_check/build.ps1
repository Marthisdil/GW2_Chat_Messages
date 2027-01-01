# SPDX-License-Identifier: LGPL-3.0-only
# Builds PackCheck.exe, the macro pack library's check (docs/design.md, "Macro pack library"), into
# build\pack_check\ (ignored by git). The packs repository's workflows run this script too, on a
# checkout of a fixed commit: it needs only the submodule vendor\json.
# Usage: powershell -NoProfile -ExecutionPolicy Bypass -File tools\pack_check\build.ps1 [-Test]
# -Test: also runs the program on good and bad files and fails if it doesn't answer as it should.
param([switch]$Test)
$ErrorActionPreference = "Stop"
$root = Split-Path -Parent (Split-Path -Parent $PSScriptRoot)

$vswhere = "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe"
$vs = & $vswhere -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
if (-not $vs) { throw "Visual Studio C++ tools not found" }
$vcvars = Join-Path $vs "VC\Auxiliary\Build\vcvars64.bat"

$out = Join-Path $root "build\pack_check"
New-Item -ItemType Directory -Force -Path $out | Out-Null
$exe = Join-Path $out "PackCheck.exe"
if (Test-Path $exe) { Remove-Item $exe } # a failed build must not leave an older one behind

$sources = @("tools\pack_check\main.cpp", "tools\pack_check\PackCheck.cpp", "tools\pack_check\OfficialPacks.cpp") + @(
    "Exchange", "MacroTree", "ChatLine", "SendPlan", "Placeholders", "Advanced", "PasteRules", "CodePage", "Schedule", "ScheduleChain", "Sound",
    "FolderColours", "CustomColour", "Hotkey", "Cooldown", "Localization", "PathText", "ShareCode", "ChatShorts", "LiteDb", "PackMark" |
    ForEach-Object { "src\$_.cpp" })
$rsp = Join-Path $out "sources.rsp"
Set-Content -Path $rsp -Value (($sources | ForEach-Object { "`"$(Join-Path $root $_)`"" }) -join "`r`n") -Encoding Default
$includes = "/I `"$root\src`" /I `"$root\tools\pack_check`" /I `"$root\vendor\json\single_include`""
$cl = "cl /nologo /MP /std:c++17 /utf-8 /EHsc /W3 /O2 /MT /sdl /GS /guard:cf $includes `"@$rsp`" /Fo`"$out\\`" /Fe`"$exe`" /link /guard:cf"
cmd /c "`"$vcvars`" >nul && $cl"
if ($LASTEXITCODE -ne 0 -or -not (Test-Path $exe)) { throw "PackCheck build failed" }
Write-Host "Built $exe"
if (-not $Test) { exit 0 }

# --- The program itself: its files and exit codes (the rules are in tests\PackCheckTests.cpp) ---
$work = Join-Path $out "test"
if (Test-Path $work) { Remove-Item -Recurse -Force $work }
New-Item -ItemType Directory -Force -Path $work | Out-Null
$utf8 = New-Object System.Text.UTF8Encoding($false)
$script:passed = 0
$script:cases  = 0

# Runs a program and returns its exit code. Not Start-Process: in PowerShell 5.1 its process object
# keeps no handle, so the exit code of a program that already ended can come back empty. This one
# holds the handle from the start. No new window; a stream without a file goes where the script's does.
function Invoke-Exe([string]$File, [string]$Arguments, [string]$StdOut, [string]$StdErr)
{
    $info = New-Object System.Diagnostics.ProcessStartInfo
    $info.FileName = $File
    $info.Arguments = $Arguments
    $info.UseShellExecute = $false
    $info.RedirectStandardOutput = [bool]$StdOut
    $info.RedirectStandardError = [bool]$StdErr
    $process = [System.Diagnostics.Process]::Start($info)
    $files = @()
    $copies = @()
    try
    {
        # Both pipes are read while the program runs: reading one after the other can deadlock.
        if ($StdOut)
        {
            $files += [IO.File]::Create($StdOut)
            $copies += $process.StandardOutput.BaseStream.CopyToAsync($files[-1])
        }
        if ($StdErr)
        {
            $files += [IO.File]::Create($StdErr)
            $copies += $process.StandardError.BaseStream.CopyToAsync($files[-1])
        }
        foreach ($copy in $copies) { $copy.Wait() }
        $process.WaitForExit()
        return $process.ExitCode
    }
    finally
    {
        foreach ($stream in $files) { $stream.Dispose() }
        $process.Dispose()
    }
}

function Test-Case([string]$Name, [string]$Pack, [string]$PackName, [int]$Want)
{
    $script:cases++
    $dir = Join-Path $work $Name
    New-Item -ItemType Directory -Force -Path $dir | Out-Null
    $request = @{ pack = $Pack; name = $PackName; max_format = 2 } | ConvertTo-Json
    [IO.File]::WriteAllText("$dir\request.json", $request, $utf8)
    [IO.File]::WriteAllText("$dir\pack.json", "from an earlier run", $utf8)
    # Its stderr goes to a file: a message there would stop this script (PowerShell 5.1).
    $code = Invoke-Exe $exe "check `"$dir\request.json`" `"$dir`"" "" "$dir\stderr.txt"
    $problem = ""
    if ($code -ne $Want) { $problem = "exit code $code, not $Want" }
    elseif ($Want -ne 2 -and -not (Test-Path "$dir\result.json")) { $problem = "no result.json" }
    elseif ((Test-Path "$dir\pack.json") -ne ($Want -eq 0)) { $problem = "pack.json is there, or isn't, against its exit code" }
    elseif ($Want -eq 0)
    {
        $folder = ([IO.File]::ReadAllText("$dir\pack.json", $utf8) | ConvertFrom-Json).chains.children[0].name
        if ($folder -cne $PackName) { $problem = "the folder is called '$folder'" }
    }
    if ($problem) { Write-Host "FAIL PackCheck, ${Name}: $problem" } else { $script:passed++ }
}

$good = Join-Path $root "tests\samples\official\en\heart-of-thorns.json"
$other = [string][char]0xC9 + "quipe " + [char]0x56E2 + [char]0x961F # accented and Chinese letters
[IO.File]::WriteAllText("$work\empty.json", "{}", $utf8)
Test-Case "good" $good "Heart of Thorns" 0
Test-Case "other_language" $good $other 0
Test-Case "not_an_export" "$work\empty.json" "Heart of Thorns" 1
Test-Case "missing_file" "$work\no-such-file.json" "Heart of Thorns" 2

# Our own packs' rules, on a folder laid out like the packs repository.
function Test-Official([string]$Name, [int]$Want)
{
    $script:cases++
    $code = Invoke-Exe $exe "official `"$work\$Name`"" "$work\$Name.txt" "$work\$Name.err.txt"
    if ($code -ne $Want) { Write-Host "FAIL PackCheck official, ${Name}: exit code $code, not $Want" } else { $script:passed++ }
}
function Add-Pack([string]$Folder, [string]$Id, [string]$Lang, [string]$From)
{
    New-Item -ItemType Directory -Force -Path "$work\$Folder\$Id" | Out-Null
    Copy-Item (Join-Path $root $From) "$work\$Folder\$Id\pack.json"
    [IO.File]::WriteAllText("$work\$Folder\$Id\info.json", (@{ official = $true; language = $Lang } | ConvertTo-Json), $utf8)
}
New-Item -ItemType Directory -Force -Path "$work\no_packs" | Out-Null
Add-Pack "own_packs" "heart-of-thorns" "en" "tests\samples\official\en\heart-of-thorns.json"
Add-Pack "own_packs" "heart-of-thorns-de" "de" "tests\samples\official\de\heart-of-thorns_de.json"
# A language whose code has a hyphen: the id ends in all of it.
$portuguese = [IO.File]::ReadAllText((Join-Path $root "tests\samples\official\de\heart-of-thorns_de.json"), $utf8).Replace("(DE)", "(PT-BR)")
[IO.File]::WriteAllText("$work\heart-of-thorns_pt-br.json", $portuguese, $utf8)
Add-Pack "own_packs" "heart-of-thorns-pt-br" "pt-br" "build\pack_check\test\heart-of-thorns_pt-br.json"
Add-Pack "no_english" "heart-of-thorns-de" "de" "tests\samples\official\de\heart-of-thorns_de.json"
Test-Official "own_packs" 0
Test-Official "no_english" 1
Test-Official "no_packs" 2
Write-Host "PackCheck: $script:passed of $script:cases as expected"
if ($script:passed -ne $script:cases) { exit 1 }
exit 0
