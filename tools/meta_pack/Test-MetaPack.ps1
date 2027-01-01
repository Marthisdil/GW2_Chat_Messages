# SPDX-License-Identifier: LGPL-3.0-only
# Tests the meta pack scripts on the made-up pack in tests\samples\meta_pack\: no network, and
# nothing from private\. Run by tools\run_tests.ps1, or by hand from the repository root:
#   powershell -NoProfile -ExecutionPolicy Bypass -File tools/meta_pack/Test-MetaPack.ps1
# Writes below build\tests\meta_pack\ (the good packs right in it, for tools\check_schema.ps1).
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

# --- The good packs -------------------------------------------------------------------------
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

# The game has no Portuguese, and the facts have no "pt-br" names: the map keeps its English one.
$ecirc = [string][char]0xEA
$r = Invoke-Builder "$samples/src/pt-br/sample.json" "$samples/sample.facts.json" "$work/sample_pt-br.json"
Check "the Portuguese sample builds" ($r.Code -eq 0) $r.Said
if ($r.Code -eq 0) {
    $folder = (Read-Text "$work/sample_pt-br.json" | ConvertFrom-Json).chains.children[0]
    $chain = $folder.children[0]
    $note = $chain.chain_note -split "`n"
    Check "Portuguese: the folder says its language" ($folder.name -ceq "Sample (PT-BR)") $folder.name
    Check "Portuguese: the note's first line, with the map's English name" ($note[0] -ceq "Pacote Sample (PT-BR): Sequ${ecirc}ncia de teste (Test Map, mapa 1).") $note[0]
    Check "Portuguese: the note says it's machine-translated" ($note[2].Contains("Tradu" + [char]0xE7 + [char]0xE3 + "o autom" + [char]0xE1 + "tica")) $note[2]
    Check "Portuguese: both waypoint codes" ($chain.children[1].lines[0].message.Contains("[&BAsAAAA=] e sul [&BAwAAAA=]")) $chain.children[1].lines[0].message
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
Expect-Problem "a letter of another language" { $de.chains[0].steps[2].lines[0].text = "Cos" + [char]0xEC } $where
Expect-Problem "a letter with a separate accent" { $de.chains[0].steps[2].lines[0].text = "Scho" + [char]0x308 + "n" } $where
Expect-Problem "a curly apostrophe" { $de.chains[0].steps[2].lines[0].text = "Los geht" + [char]0x2019 + "s" } $where
Expect-Problem "a no-break space" { $de.chains[0].steps[2].lines[0].text = "Los" + [char]0xA0 + "jetzt" } $where
Expect-Problem "a wrong letter in a name" { $de.chains[0].steps[2].name = "Cos" + [char]0xEC } "name"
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
Expect-Problem "a map without an official French name" {
    $factData.names[0].fr = $null; $de.language = "fr"; $de.folder = "Sample (FR)"; $case.Out = "$dir/out/sample_fr.json"
} "no official fr name for the map 'Test Map'"
Expect-Problem "a map without an official Spanish name" {
    $factData.names[0].es = $null; $de.language = "es"; $de.folder = "Sample (ES)"; $case.Out = "$dir/out/sample_es.json"
} "no official es name for the map 'Test Map'"
Expect-Problem "facts without names" { $factData.PSObject.Properties.Remove("names") } "no official de name for the map 'Test Map'"
Expect-Problem "a missing facts file" { $case.Facts = "$dir/none.facts.json" } ("Not found: " + [Regex]::Escape((Join-Path $root "")) + ".*none\.facts\.json.*full path")

$r = Invoke-Case { $de.chains[0].steps[1].lines = @(
    [pscustomobject]@{ channel = "squad"; text = "Norden <<wp:North Waypoint>>" },
    [pscustomobject]@{ channel = "squad"; text = "S" + [char]0xFC + "den <<wp:South Waypoint>>" }) }
Check "a step split into two lines builds" ($r.Code -eq 0 -and $r.Written) $r.Said
$r = Invoke-Case { $case.Facts = (Join-Path $root "$samples/sample.facts.json"); $case.Out = "$dir/out/sample_de.json" }
Check "a full path to the facts works" ($r.Code -eq 0 -and $r.Written) $r.Said

# --- Official names --------------------------------------------------------------------------
. (Join-Path $PSScriptRoot "MetaCommon.ps1")
function Same($A, $B) { return ([string]$A -ceq [string]$B) -and (($null -eq $A) -eq ($null -eq $B)) }

Check "a name is trimmed" (Same (Get-CleanName "  Tequatl ") "Tequatl")
Check "an empty name is none" ($null -eq (Get-CleanName "  "))
Check "a name with a line break is none" ($null -eq (Get-CleanName "Teq`nuatl"))
Check "a name of 200 characters is kept" ((Get-CleanName ("a" * 200)).Length -eq 200)
Check "a name of 201 characters is none" ($null -eq (Get-CleanName ("a" * 201)))

Check "a name's no-break spaces, curly apostrophe and line break tag become plain" (Same (Get-CleanName ("L" + [char]0x2019 + "Or" + [char]0xA0 + ":" + [char]0x202F + "A<br>B")) "L'Or : A B")
$languages = Read-JsonFile "tools/meta_pack/languages.json"
$western = [Text.Encoding]::GetEncoding(1252, (New-Object Text.EncoderExceptionFallback), (New-Object Text.DecoderExceptionFallback))
foreach ($l in @("de", "fr", "es", "pt-br")) {
    try { $western.GetBytes([string]$languages.$l.letters) | Out-Null; $ok = $true } catch { $ok = $false }
    Check "$l`: every letter is in code page 1252" $ok
}
foreach ($l in @("de", "fr", "es")) { Check "$l`: needs the maps' official names" ($null -eq (Get-Field $languages.$l "english_map_names")) }
Check "fr: the letters of 'Mont Maelstr.m', an official map name" ($languages.fr.letters.IndexOf([char]0xF6) -ge 0)

function New-Events($Rows, [int]$Column) {
    $o = New-Object PSObject
    foreach ($row in $Rows) { $o | Add-Member $row[0] ([pscustomobject]@{ name = $row[$Column]; map_id = $row[1] }) }
    return $o
}
$rows = @(
    @("e1", 1, "Defeat the beast.",  "Besiegt das Biest.",    "Vaincre la bete.",   "Derrota a la bestia."),
    @("e2", 1, "Hold the gate.",     "Haltet das Tor.",       "Tenir la porte.",    "Defiende la puerta."),
    @("e3", 2, "Hold the gate.",     "Verteidigt das Portal.", "Garder le portail.", "Protege el portal."),
    @("e4", 1, "Escort the troops.", "Eskortiert die Truppe.", "Escorter la troupe.", "Escolta a la tropa."),
    @("e5", 1, "Escort the troops.", "Geleitet die Truppe.",  "Escorter la troupe.", "Escolta a la tropa."),
    @("e6", 3, "Break the wall.",    "Brecht die Mauer.",     "Briser le mur.",     "Rompe el muro."),
    @("e7", 4, "Break the wall.",    "Brecht die Mauer.",     "Briser le mur.",     "Rompe el muro."))
$index = New-EventIndex @{ en = (New-Events $rows 2); de = (New-Events $rows 3); fr = (New-Events $rows 4); es = (New-Events $rows 5) }
$n = Find-EventNames "defeat the BEAST" $index @(1)
Check "an event is found without case and full stop" ((Same $n.de "Besiegt das Biest") -and (Same $n.fr "Vaincre la bete") -and (Same $n.es "Derrota a la bestia") -and $n.source -eq "api event")
$n = Find-EventNames "Defeat the beast (meta event)" $index @(1)
Check "an event is found without '(meta event)'" (Same $n.de "Besiegt das Biest")
$n = Find-EventNames "Hold the gate" $index @(1)
Check "an event on the pack's map comes first" ((Same $n.de "Haltet das Tor") -and -not $n.warning) $n.de
$n = Find-EventNames "Escort the troops" $index @(1)
Check "different translations give no name" ($null -eq $n.de) $n.de
Check "different translations give a warning" ($n.warning -match "Escort the troops.*de")
Check "the languages that agree keep theirs" ((Same $n.fr "Escorter la troupe") -and (Same $n.es "Escolta a la tropa"))
$n = Find-EventNames "Break the wall" $index @(1)
Check "events of other maps count when they agree" ((Same $n.de "Brecht die Mauer") -and -not $n.warning)
$n = Find-EventNames "No such event" $index @(1)
Check "an unknown event has no name and no warning" ($null -eq $n.de -and $null -eq $n.source -and -not $n.warning)

Check "the names that differ are kept to check the wiki's against" (($n = Find-EventNames "Escort the troops" $index @(1)) -and (@($n.candidates.de) -join "|") -ceq "Eskortiert die Truppe|Geleitet die Truppe")
$none = [pscustomobject]@{ de = $null; fr = $null; es = $null }
$m = Merge-Names $n ([pscustomobject]@{ de = "Geleitet die Truppe"; fr = "Autre"; es = $null })
Check "the wiki may pick one of the event list's names" ((Same $m.de "Geleitet die Truppe") -and (Same $m.fr "Escorter la troupe") -and $m.source -ceq "wiki, api event") "$($m.de), $($m.fr), $($m.source)"
$m = Merge-Names $n ([pscustomobject]@{ de = "Begleitet die Truppen"; fr = $null; es = $null })
Check "a wiki name the event list doesn't have isn't official" ($null -eq $m.de) $m.de
$m = Merge-Names (Find-EventNames "No such event" $index @(1)) ([pscustomobject]@{ de = "Nur im Wiki"; fr = $null; es = $null })
Check "the wiki's name counts when the event list has none" ((Same $m.de "Nur im Wiki") -and $null -eq $m.fr -and $m.source -ceq "wiki")
$m = Merge-Names (Find-EventNames "No such event" $index @(1)) $none
Check "no name anywhere has no source" ($null -eq $m.de -and $null -eq $m.source)
Check "an event is found with the wiki's bracket in front" (Same (Find-EventNames "[Defeat the beast" $index @(1)).de "Besiegt das Biest")
$ranks = New-EventIndex @{ en = (New-Events @(@("r1", 1, "Open pods.", "Oeffnet Kapseln (Rang I)."), @("r2", 1, "Open pods.", "Oeffnet Kapseln (Rang II).")) 2)
    de = (New-Events @(@("r1", 1, "", "Oeffnet Kapseln (Rang I)."), @("r2", 1, "", "Oeffnet Kapseln (Rang II).")) 3); fr = (New-Object PSObject -Property @{ x = @{ name = "" } }); es = (New-Object PSObject -Property @{ x = @{ name = "" } }) }
Check "names that differ only in brackets are one name" (Same (Find-EventNames "Open pods" $ranks @(1)).de "Oeffnet Kapseln")

$answer = @"
{"query":{"normalized":[{"from":"the_Beast","to":"The Beast"}],
 "redirects":[{"from":"Small Beast","to":"List of beasts"},{"from":"the old gate","to":"The Old Gate"}],
 "pages":[
  {"title":"The Beast","langlinks":[{"lang":"de","title":"Das Biest"},{"lang":"fr","title":"La B\u00eate (m\u00e9ta)"},{"lang":"pl","title":"Bestia"}]},
  {"title":"List of beasts","langlinks":[{"lang":"de","title":"Liste der Biester"}]},
  {"title":"The Old Gate","langlinks":[{"lang":"de","title":"Das alte Tor"},{"lang":"es","title":"Puertas#Vieja"}]},
  {"title":"Nowhere","missing":true}]}}
"@ | ConvertFrom-Json
$w = Get-WikiNames $answer @("the_Beast", "Small Beast", "the old gate", "Nowhere")
Check "a wiki name through a normalized title" (Same $w["the_Beast"].de "Das Biest")
Check "a wiki name without what's in brackets" (Same $w["the_Beast"].fr ("La B" + [char]0xEA + "te"))
Check "a language without a link has no name" ($null -eq $w["the_Beast"].es)
Check "a redirect to another page gives no name" ($null -eq $w["Small Beast"].de) $w["Small Beast"].de
Check "a redirect that only changes case counts" (Same $w["the old gate"].de "Das alte Tor")
Check "a link to part of a page gives no name" ($null -eq $w["the old gate"].es)
Check "a missing page has no name" ($null -eq $w["Nowhere"].de)

$long = @(1..30 | ForEach-Object { "Defend the camp's {0:D2} long and winding road {1}" -f $_, ("x" * 60) })
$parts = @(Split-Titles $long 1800)
Check "titles are split by the address' length" ($parts.Count -gt 1 -and -not @($parts | Where-Object { [Uri]::EscapeDataString(($_ -join "|")).Length -gt 1800 }).Count) "$($parts.Count) parts"
Check "no title is lost or moved" ((@($parts | ForEach-Object { $_ }) -join "|") -ceq ($long -join "|"))
$parts = @(Split-Titles @(1..120 | ForEach-Object { "T$_" }) 1800)
Check "at most 50 titles a request" ($parts.Count -eq 3 -and $parts[0].Count -eq 50 -and $parts[2].Count -eq 20)
$parts = @(Split-Titles @("Only one") 1800)
Check "one title is one request" ($parts.Count -eq 1 -and $parts[0].Count -eq 1 -and $parts[0][0] -ceq "Only one")
Check "no titles, no request" (@(Split-Titles @() 1800).Count -eq 0)

# --- Comparing two facts files ------------------------------------------------------------------
$comparer = Join-Path $PSScriptRoot "Compare-MetaFacts.ps1"
function Invoke-Compare([scriptblock]$Change) {
    $factData = Read-Text "$samples/sample.facts.json" | ConvertFrom-Json
    . $Change
    Save-Json "$work/compare/new.facts.json" $factData
    $global:LASTEXITCODE = 0
    try { $said = @(& $comparer -Old "$samples/sample.facts.json" -New "$work/compare/new.facts.json"); $code = $LASTEXITCODE }
    catch { $said = @($_.Exception.Message); $code = 1 }
    return [pscustomobject]@{ Code = $code; Said = ($said -join "|") }
}
$r = Invoke-Compare { $factData.read_utc = "2026-02-02 02:02 UTC"; $factData.names = @() }
Check "the same facts: nothing to say" ($r.Code -eq 0 -and $r.Said -eq "") "exit $($r.Code), $($r.Said)"
$r = Invoke-Compare {
    $m2 = $factData.maps[0] | ConvertTo-Json -Depth 20 | ConvertFrom-Json; $m2.key = "m2"
    $m = $factData.maps[0]
    $m.pages[0].revid = 2; $m.pages[0].events = @("Defeat the test", "Hold the test")
    $m.schedule[0].starts_utc = @("01:00")
    $m.waypoints = @($m.waypoints[0]); $m.waypoints[0].name = "Northern Waypoint"
    $m.npcs = @([pscustomobject]@{ name = "Tester"; location = "Test area"; revid = 1 })
    $factData.maps = @($m, $m2)
}
$want = @("m1: page 'Test page' revision 1 -> 2", "m1: page 'Test page' has the new event 'Hold the test'",
    "m1: schedule 'test' segment 1 starts 01:00 03:00 -> 01:00", "m1: waypoint 11 'North Waypoint' -> 'Northern Waypoint'",
    "m1: waypoint 12 'South Waypoint' is gone", "m1: new NPC 'Tester'", "m2: new map") -join "|"
Check "every difference is listed" ($r.Code -eq 2 -and $r.Said -ceq $want) "exit $($r.Code), $($r.Said)"
$r = Invoke-Compare {
    $x = $factData.maps[0].schedule[0]
    $x.name = "Test two"; $x.chatlink = "[&BAwAAAA=]"; $x.duration_min = 20
}
$want = "m1: schedule 'test' segment 1 is called 'Test' -> 'Test two'|m1: schedule 'test' segment 1 lasts 15 -> 20 minutes|m1: schedule 'test' segment 1 links to '' -> '[&BAwAAAA=]'"
Check "a moved meeting point is listed" ($r.Code -eq 2 -and $r.Said -ceq $want) "exit $($r.Code), $($r.Said)"
$r = Invoke-Compare { $factData.maps[0].schedule[0].PSObject.Properties.Remove("timer"); $factData.maps[0].schedule[0].starts_utc = @("01:00") }
Check "older facts without a timer still match" ($r.Code -eq 2 -and $r.Said -ceq "m1: schedule segment 1 starts 01:00 03:00 -> 01:00") "exit $($r.Code), $($r.Said)"
$r = Invoke-Compare { $factData.maps = @() }
Check "a map that's gone" ($r.Code -eq 2 -and $r.Said -ceq "m1: map is gone") "exit $($r.Code), $($r.Said)"

# --- Get-MetaFacts.ps1, only what it does before reading anything -------------------------------
$getter = Join-Path $PSScriptRoot "Get-MetaFacts.ps1"
function Invoke-Getter($Arguments) {
    $global:LASTEXITCODE = 0
    try { $said = (& $getter @Arguments 6>&1 | Out-String); $code = $LASTEXITCODE } catch { $said = $_.Exception.Message; $code = 1 }
    return [pscustomobject]@{ Code = $code; Said = ($said -replace '\s+', ' ') }
}
$r = Invoke-Getter @{ Source = "$samples/src/en/sample.json"; Out = "$work/none/sample.facts.json"; NamesOnly = $true }
Check "names only needs the stored facts" ($r.Code -eq 1 -and $r.Said -match "Not found: .*none.sample\.facts\.json") $r.Said
$r = Invoke-Getter @{ Source = "$samples/src/en/sample.json"; Out = "$work/none/sample.facts.json"; WikiApi = "https://example.com/api.php" }
Check "only the wiki's own address" ($r.Code -eq 1 -and $r.Said -match "isn't the wiki's address") $r.Said
$r = Invoke-Getter @{ Source = "$samples/src/en/sample.json"; Out = "$work/none/sample.facts.json"; NamesOnly = $true; Compare = $true }
Check "names only and compare don't go together" ($r.Code -eq 1 -and $r.Said -match "not both") $r.Said

$r = Invoke-Getter @{ Source = "$samples/src/de/sample.json"; Out = "$samples/sample.facts.json"; NamesOnly = $true; WikiApi = "http://localhost:9/" }
Check "the facts are read from the English source only" ($r.Code -eq 1 -and $r.Said -match "English source") $r.Said
$r = Invoke-Getter @{ Source = "$samples/src/en/sample.json"; Out = "$work/other.facts.json"; NamesOnly = $true; WikiApi = "http://localhost:9/" }
Check "the facts file must be the source's own" ($r.Code -eq 1 -and $r.Said -match "sample\.facts\.json, not other\.facts\.json") $r.Said

$new = "$work/new$([Guid]::NewGuid().ToString('N'))/deeper/x.json"
try { Write-JsonFile $new @{ a = 1 }; $ok = Test-Path (Join-Path $root $new) } catch { $ok = $false }
Check "a file goes into a folder that doesn't exist yet" $ok

Write-Host "Meta pack scripts: $($script:checks) checks, $($script:failures) failures"
if ($script:failures) { exit 1 }
exit 0
