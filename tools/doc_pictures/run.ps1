# SPDX-License-Identifier: LGPL-3.0-only
# Takes the docs' pictures and makes their clips without the game (README.md in this folder).
# Usage: powershell -NoProfile -ExecutionPolicy Bypass -File tools\doc_pictures\run.ps1 [-Script name,name] [-Nexus path]
# -Script: only these from the scripts folder (without .txt); all of them without it.
# -Nexus: Nexus' DLL, if the game isn't in Steam's usual folder.
# -Addon: another build of the addon; without it, build\doc_pictures\addon\ is built, the way
#         players get it (without the tools only local builds have).
# The results go to build\doc_pictures\out\ (ignored by git), never straight into docs\images\:
# look at them first.
param(
    [string[]]$Script,
    [string]$Nexus = "${env:ProgramFiles(x86)}\Steam\steamapps\common\Guild Wars 2\d3d11.dll",
    [string]$Addon
)
$ErrorActionPreference = "Stop"
$root = Split-Path -Parent (Split-Path -Parent $PSScriptRoot)
if (-not (Test-Path $Nexus)) { throw "Nexus wasn't found at $Nexus. Give its DLL with -Nexus." }

$vswhere = "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe"
$vs = & $vswhere -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
if (-not $vs) { throw "Visual Studio C++ tools not found" }
$vcvars = Join-Path $vs "VC\Auxiliary\Build\vcvars64.bat"
$out = Join-Path $root "build\doc_pictures"
$obj = Join-Path $out "obj"
New-Item -ItemType Directory -Force -Path $obj | Out-Null

if (-not $Addon)
{
    # Two backslashes at a quoted path's end: one would escape the quote (PowerShell 5.1).
    $toolset = (Get-ChildItem (Join-Path $vs "MSBuild\Microsoft\VC") -Directory -Filter "v1*" | Sort-Object Name | Select-Object -Last 1).Name
    $toolset = if ($toolset -eq "v180") { "v145" } else { "v143" }
    # What the linker kept of the last build: after a big change it can't use it (LNK1318).
    foreach ($kept in "iobj", "ipdb")
    {
        $file = Join-Path $out "addon_obj\GW2_Chat_Messages.$kept"
        if (Test-Path $file) { Remove-Item $file }
    }
    $env:_CL_ = "/Z7" # no compile-time PDB: those fail in a Dropbox folder (CLAUDE.md)
    & (Join-Path $vs "MSBuild\Current\Bin\MSBuild.exe") (Join-Path $root "GW2_Chat_Messages.vcxproj") /m /v:m /nologo /p:Configuration=Release `
        /p:Platform=x64 "/p:PlatformToolset=$toolset" /p:ChatMsgNoPerfRecorder=true "/p:SolutionDir=$root\\" `
        "/p:OutDir=$out\addon\\" "/p:IntDir=$out\addon_obj\\" | Out-Host
    $env:_CL_ = ""
    if ($LASTEXITCODE -ne 0) { throw "The addon's build failed" }
    $Addon = Join-Path $out "addon\GW2_Chat_Messages.dll"
}

$flags = "/nologo /MP /std:c++17 /utf-8 /EHsc /W3 /O2 /Z7 /MT /DNOMINMAX /DWIN32_LEAN_AND_MEAN /DCHATMSG_UNIT_TESTS " +
    (("src", "vendor\json\single_include", "vendor\imgui", "vendor\nexus", "vendor\mumble" | ForEach-Object { "/I `"$root\$_`"" }) -join " ")
function Invoke-Tool([string]$Command)
{
    cmd /c "`"$vcvars`" >nul 2>nul && $Command" | Where-Object { $_ -match ": (fatal )?error |: warning " } | Out-Host
    if ($LASTEXITCODE -ne 0) { throw "DocPictures' build failed" }
}
function Test-Fresh([string]$Result, $Watched)
{
    if (-not (Test-Path $Result)) { return $false }
    $made = (Get-Item $Result).LastWriteTimeUtc
    return -not ($Watched | Where-Object { $_.LastWriteTimeUtc -gt $made })
}
function New-Objects([string[]]$Sources, [string]$To)
{
    New-Item -ItemType Directory -Force -Path $To | Out-Null
    $rsp = Join-Path $To "sources.rsp"
    Set-Content -Path $rsp -Value (($Sources | ForEach-Object { "`"$(Join-Path $root $_)`"" }) -join "`r`n") -Encoding Default
    Invoke-Tool "cl /c $flags `"@$rsp`" /Fo`"$To\\`""
}

# ImGui with its Direct3D 11 backend, and what the unit tests build of the addon (its parts without
# Nexus), for the screenshot mode's library. Only built again when one of them changed.
$tests = Get-Item (Join-Path $root "tools\run_tests.ps1")
$parts = Join-Path $out "parts.lib"
if (-not (Test-Fresh $parts (@(Get-ChildItem (Join-Path $root "src") -File) + $tests)))
{
    if (Test-Path $parts) { Remove-Item $parts }
    $sources = @([regex]::Matches((Get-Content $tests -Raw), '"(src\\\w+\.cpp)"') | ForEach-Object { $_.Groups[1].Value } | Select-Object -Unique) + @(
        "imgui", "imgui_draw", "imgui_tables", "imgui_widgets", "backends\imgui_impl_dx11" | ForEach-Object { "vendor\imgui\$_.cpp" })
    New-Objects $sources "$obj\parts"
    Invoke-Tool "lib /nologo `"/out:$parts`" `"$obj\parts\*.obj`""
}
$exe = Join-Path $out "DocPictures.exe"
if (-not (Test-Fresh $exe (@(Get-ChildItem $PSScriptRoot -File -Include *.cpp, *.h -Recurse) + (Get-Item $parts))))
{
    if (Test-Path $exe) { Remove-Item $exe } # a failed build must not leave an older one behind
    New-Objects @("main", "FakeNexus", "Renderer", "ScreenText" | ForEach-Object { "tools\doc_pictures\$_.cpp" }) "$obj\own"
    Invoke-Tool ("link /nologo /debug `"/out:$exe`" `"$obj\own\*.obj`" `"$parts`" user32.lib ole32.lib shell32.lib shlwapi.lib " +
        "d3d11.lib d3dcompiler.lib windowscodecs.lib winhttp.lib dbghelp.lib")
}

$scripts = Get-ChildItem (Join-Path $PSScriptRoot "scripts\*.txt")
if ($Script)
{
    $Script = $Script -split "," # -File gives "a,b" as one text
    foreach ($name in $Script) { if ($scripts.BaseName -notcontains $name) { throw "No script called $name" } }
    $scripts = $scripts | Where-Object { $Script -contains $_.BaseName }
}
# A few at a time: they mostly wait, since time passes as in the game.
$atOnce = 4
# The made-up libraries (no programs) stay out of the checkout: in a Dropbox folder the addon's saves
# were refused now and then.
$work = Join-Path $env:TEMP "doc_pictures_$PID"
$runs = New-Object System.Collections.ArrayList
$failed = 0
foreach ($s in $scripts)
{
    while (@($runs | Where-Object { -not $_.Process.HasExited }).Count -ge $atOnce) { Start-Sleep -Milliseconds 200 }
    $log = Join-Path $out "$($s.BaseName).log"
    $arguments = @($s.FullName, $Addon, $Nexus, (Join-Path $work $s.BaseName), (Join-Path $out "out")) | ForEach-Object { "`"$_`"" }
    $p = Start-Process $exe -ArgumentList $arguments -PassThru -NoNewWindow -RedirectStandardOutput $log -RedirectStandardError "$log.err"
    $null = $p.Handle # or ExitCode stays empty (PowerShell 5.1)
    [void]$runs.Add(@{ Name = $s.BaseName; Process = $p; Log = $log })
}
foreach ($r in $runs)
{
    $r.Process.WaitForExit()
    Write-Host $r.Name
    Get-Content $r.Log -Encoding UTF8 | Out-Host
    if ($r.Process.ExitCode -ne 0) { Write-Host "  exit code $($r.Process.ExitCode)"; Get-Content "$($r.Log).err" | Out-Host; $failed++ }
}
if (Test-Path $work) { Remove-Item $work -Recurse -Force }
if ($failed) { Write-Host "$failed script(s) failed"; exit 1 }
Write-Host "Done: $(Join-Path $out 'out')"
exit 0
