# SPDX-License-Identifier: LGPL-3.0-only
# Tests the meta pack scripts on the made-up pack in tests\samples\meta_pack\: no network, and
# nothing from private\. Run by tools\run_tests.ps1, or by hand from the repository root:
#   powershell -NoProfile -ExecutionPolicy Bypass -File tools/meta_pack/Test-MetaPack.ps1
# Writes below build\tests\meta_pack\ (the two good packs right in it, for tools\check_schema.ps1).
# Plain ASCII, like every script here: accented letters are written as [char] codes.
$ErrorActionPreference = "Stop"
Set-StrictMode -Version 2.0
$root    = Split-Path -Parent (Split-Path -Parent $PSScriptRoot)
$builder = Join-Path $PSScriptRoot "Build-MetaPack.ps1"
$samples = "tests/samples/meta_pack"
$work    = "build/tests/meta_pack"
$utf8    = New-Object Text.UTF8Encoding($false)

$script:checks = 0
$script:failures = 0
$script:cases = 0
function Check([string]$What, [bool]$Ok, [string]$Got = "") {
    $script:checks++
    if (-not $Ok) { $script:failures++; Write-Host "FAIL meta pack: $What$(if ($Got) { " -- got: $Got" })" }
}

function Read-Text([string]$Path) { return [IO.File]::ReadAllText((Join-Path $root $Path), [Text.Encoding]::UTF8) }
function Save-Json([string]$Path, $Value) {
    $full = Join-Path $root $Path
    New-Item -ItemType Directory -Force -Path (Split-Path -Parent $full) | Out-Null
    [IO.File]::WriteAllText($full, (ConvertTo-Json -InputObject $Value -Depth 20), $utf8)
}

# Runs the builder in this process: its exit code and everything it said.
function Invoke-Builder([string]$Source, [string]$FactsFile, [string]$Out) {
    $global:LASTEXITCODE = 0
    try { $said = (& $builder -Source $Source -Facts $FactsFile -Out $Out 6>&1 | Out-String); $code = $LASTEXITCODE }
    catch { $said = $_.Exception.Message; $code = 1 }
    return [pscustomobject]@{ Code = $code; Said = ($said -replace '\s+', ' ') }
}

# Files are removed, never folders: Dropbox holds a new folder for a moment, and removing it fails.
New-Item -ItemType Directory -Force -Path (Join-Path $root $work) | Out-Null
Get-ChildItem (Join-Path $root "$work/*.json") -File | Remove-Item -Force

# --- The two good packs ---------------------------------------------------------------------
$r = Invoke-Builder "$samples/src/en/sample.json" "$samples/sample.facts.json" "$work/sample.json"
Check "the English sample builds" ($r.Code -eq 0) $r.Said
if ($r.Code -eq 0) {
    $folder = (Read-Text "$work/sample.json" | ConvertFrom-Json).chains.children[0]
    $note = $folder.children[0].chain_note -split "`n"
    Check "English: the note's first line" ($note[0] -ceq "Sample pack: Test chain (Test Map, map 1).") $note[0]
    Check "English: the schedule in the note" ($note[1] -ceq "Starts (UTC): 01:00 03:00") $note[1]
}

$ue = [string][char]0xFC
$r = Invoke-Builder "$samples/src/de/sample.json" "$samples/sample.facts.json" "$work/sample_de.json"
Check "the German sample builds" ($r.Code -eq 0) $r.Said
if ($r.Code -eq 0) {
    $folder = (Read-Text "$work/sample_de.json" | ConvertFrom-Json).chains.children[0]
    $chain = $folder.children[0]
    $note = $chain.chain_note -split "`n"
    Check "German: the folder says its language" ($folder.name -ceq "Sample (DE)") $folder.name
    Check "German: the note's first line, with the map's official name" ($note[0] -ceq "Paket Sample (DE): Pr${ue}fkette (Pr${ue}fkarte, Karte 1).") $note[0]
    Check "German: the credit, read as UTF-8" ($note[2].Contains("f${ue}r dieses Paket")) $note[2]
    Check "German: both waypoint codes" ($chain.children[1].lines[0].message.Contains("[&BAwAAAA=], Norden [&BAsAAAA=]")) $chain.children[1].lines[0].message
}

# --- What stops a translated pack -------------------------------------------------------------
# Applies a change to the German sample ($de, and $case.Out / $case.Facts) and builds that.
function Invoke-Case([scriptblock]$Change) {
    $script:cases++
    $dir = "$work/case$($script:cases)" # each case has its own folder
    New-Item -ItemType Directory -Force -Path (Join-Path $root "$dir/src/en"), (Join-Path $root "$dir/out") | Out-Null
    Copy-Item (Join-Path $root "$samples/src/en/sample.json") (Join-Path $root "$dir/src/en/sample.json")
    $de = Read-Text "$samples/src/de/sample.json" | ConvertFrom-Json
    $factData = Read-Text "$samples/sample.facts.json" | ConvertFrom-Json
    $case = @{ Out = "$dir/out/sample_de.json"; Facts = "$dir/sample.facts.json" }
    . $Change
    if (Test-Path (Join-Path $root $case.Out)) { Remove-Item -Force (Join-Path $root $case.Out) }
    Save-Json "$dir/src/de/sample.json" $de
    Save-Json "$dir/sample.facts.json" $factData
    $r = Invoke-Builder "$dir/src/de/sample.json" $case.Facts $case.Out
    $r | Add-Member Written (Test-Path (Join-Path $root $case.Out))
    return $r
}
function Expect-Problem([string]$Name, [scriptblock]$Change, [string]$Pattern) {
    $r = Invoke-Case $Change
    Check "$Name is refused" ($r.Code -eq 1 -and $r.Said -match $Pattern) "exit $($r.Code), $($r.Said)"
    Check "$Name writes nothing" (-not $r.Written)
}

$where = "Chain 'Pr${ue}fkette', step 'Danke'"
Expect-Problem "a letter of another language" { $de.chains[0].steps[2].lines[0].text = "Ma" + [char]0xF1 + "ana" } $where
Expect-Problem "a letter with a separate accent" { $de.chains[0].steps[2].lines[0].text = "Scho" + [char]0x308 + "n" } $where
Expect-Problem "a curly apostrophe" { $de.chains[0].steps[2].lines[0].text = "Los geht" + [char]0x2019 + "s" } $where
Expect-Problem "a no-break space" { $de.chains[0].steps[2].lines[0].text = "Los" + [char]0xA0 + "jetzt" } $where
Expect-Problem "a wrong letter in a name" { $de.chains[0].steps[2].name = "Ma" + [char]0xF1 + "ana" } "name"
Expect-Problem "a line over the limit" { $de.chains[0].steps[2].lines[0].text = [string][char]0xE4 * 200 } "200 characters"
Expect-Problem "a folder without its language" { $de.folder = "Sample" } "\(DE\)"
Expect-Problem "a file name without its language" { $case.Out = "$dir/out/sample.json" } "sample_de\.json"
Expect-Problem "an unknown language" { $de.language = "xx" } "language 'xx'"
Expect-Problem "a missing step" { $de.chains[0].steps = @($de.chains[0].steps[0], $de.chains[0].steps[1]) } "English source"
Expect-Problem "two steps swapped" {
    $a = $de.chains[0].steps[1].lines[0].text
    $de.chains[0].steps[1].lines[0].text = $de.chains[0].steps[2].lines[0].text; $de.chains[0].steps[2].lines[0].text = $a
} "English source"
Expect-Problem "another waypoint" { $de.chains[0].steps[0].lines[0].text = "Treffen bei <<wp:South Waypoint>>" } "English source"
Expect-Problem "another map" {
    $m2 = $factData.maps[0] | ConvertTo-Json -Depth 20 | ConvertFrom-Json; $m2.key = "m2"
    $factData.maps = @($factData.maps[0], $m2); $de.chains[0].map = "m2"
} "English source"
Expect-Problem "another schedule segment" {
    $s2 = $factData.maps[0].schedule[0] | ConvertTo-Json -Depth 20 | ConvertFrom-Json; $s2.segment = 2
    $factData.maps[0].schedule = @($factData.maps[0].schedule[0], $s2); $de.chains[0].schedule[0].segment = 2
} "English source"
Expect-Problem "a missing chain" { $de.chains = @() } "English source"
Expect-Problem "a map without an official name" { $factData.names[0].de = $null } "no official de name for the map 'Test Map'"
Expect-Problem "facts without names" { $factData.PSObject.Properties.Remove("names") } "no official de name for the map 'Test Map'"
Expect-Problem "a missing facts file" { $case.Facts = "$dir/none.facts.json" } ("Not found: " + [Regex]::Escape((Join-Path $root "")) + ".*none\.facts\.json.*full path")

$r = Invoke-Case { $de.chains[0].steps[1].lines = @(
    [pscustomobject]@{ channel = "squad"; text = "Norden <<wp:North Waypoint>>" },
    [pscustomobject]@{ channel = "squad"; text = "S" + [char]0xFC + "den <<wp:South Waypoint>>" }) }
Check "a step split into two lines builds" ($r.Code -eq 0 -and $r.Written) $r.Said
$r = Invoke-Case { $case.Facts = (Join-Path $root "$samples/sample.facts.json"); $case.Out = "$dir/out/sample_de.json" }
Check "a full path to the facts works" ($r.Code -eq 0 -and $r.Written) $r.Said

Write-Host "Meta pack scripts: $($script:checks) checks, $($script:failures) failures"
if ($script:failures) { exit 1 }
exit 0
