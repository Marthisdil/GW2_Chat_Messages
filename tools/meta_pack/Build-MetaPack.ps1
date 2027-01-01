# SPDX-License-Identifier: LGPL-3.0-only
# Builds a meta chain pack (an export file the addon imports: format 2, a folder of chains at the
# top of Chains) from its source (the messages) and the facts file Get-MetaFacts.ps1 wrote.
# Kept and extended in place for future packs; never rewritten from scratch (owner, 2026-12-19).
#
# Usage (from the repository root):
#   powershell -NoProfile -ExecutionPolicy Bypass -File tools/meta_pack/Build-MetaPack.ps1 -Source tools/meta_pack/src/en/heart-of-thorns.json -Facts private/meta_pack_facts/heart-of-thorns.facts.json -Out build/meta_packs/en/heart-of-thorns.json
#
# A source with a "language" (de, fr, es, pt-br) is a translation: languages.json has that language's
# letters, folder mark and note texts, and it must have the chains, steps and waypoints of the
# English source (../en/<same file name>).
#
# In a message, <<wp:Name>> is replaced by that waypoint's chat code from the facts (the chain's
# map only; the name exactly as the GW2 API has it). Codes are never typed into the source.
# It stops (exit 1, nothing written) when a rule is broken: see README.md, "Checks".
param(
    [Parameter(Mandatory = $true)][string]$Source,
    [Parameter(Mandatory = $true)][string]$Facts,
    [Parameter(Mandatory = $true)][string]$Out
)
$ErrorActionPreference = "Stop"
Set-StrictMode -Version 2.0

$ToolVersion  = "1.0"
$MaxChatUnits = 199   # src/ChatLine.h: the game's limit, in UTF-16 units
$MaxNameBytes = 100   # MacroTree::kMaxNameLength
$MaxNoteBytes = 1000  # MacroTree::kMaxNoteLength (the import adds its source line to macros, not chains)
$MaxNoteLines = 10    # MacroTree::kMaxNoteLines
$root = Split-Path -Parent (Split-Path -Parent $PSScriptRoot)

$script:problems = New-Object System.Collections.Generic.List[string]
function Fail([string]$m) { $script:problems.Add($m); Write-Host "PROBLEM: $m" -ForegroundColor Red }

. (Join-Path $PSScriptRoot "MetaCommon.ps1")

$src      = Read-JsonFile $Source
$factData = Read-JsonFile $Facts
$lang     = Get-Field $src "language"
if (-not $lang) { $lang = "en" }
$texts = Get-Field (Read-JsonFile (Join-Path $PSScriptRoot "languages.json")) $lang
if (-not $texts) { Write-Host "PROBLEM: no language '$lang' in languages.json: the pack was NOT written." -ForegroundColor Red; exit 1 }
$built = (Get-Date).ToUniversalTime().ToString("yyyy-MM-dd HH:mm 'UTC'")
$sha1  = [Security.Cryptography.SHA1]::Create()
$ids   = @{}

# A fixed id from the item's path, so a rebuild gives the same ids (the import makes them unique).
function New-Id([string]$Path) {
    $h = $sha1.ComputeHash([Text.Encoding]::UTF8.GetBytes("$($src.pack)|$Path"))
    $id = -join ($h[0..7] | ForEach-Object { $_.ToString("x2") })
    if ($ids.ContainsKey($id)) { Fail "Two items have the id $id ($Path)" }
    $ids[$id] = $true
    return $id
}

# Plain ASCII and the language's own letters, unit by unit: a separate accent, a curly apostrophe or
# a no-break space looks right and isn't one of them. (Not a regex: -match ignores case.)
function Test-Letters([string]$Text) {
    foreach ($ch in $Text.ToCharArray()) {
        if (([int]$ch -lt 0x20 -or [int]$ch -gt 0x7E) -and ([string]$texts.letters).IndexOf($ch) -lt 0) { return $false }
    }
    return $true
}

# The map's official name in the pack's language (Get-MetaFacts.ps1 reads them). A language the game
# doesn't have ("english_map_names" in languages.json) uses the English one.
function Get-MapName($Map) {
    if ($lang -eq "en" -or (Get-Field $texts "english_map_names")) { return [string]$Map.name }
    $found = @(Get-Field $factData "names") | Where-Object { $_ -and $_.kind -eq "map" -and $_.en -ceq $Map.name } | Select-Object -First 1
    $name = Get-Field $found $lang
    if (-not $name) { Fail "The facts have no official $lang name for the map '$($Map.name)'"; return "?" }
    return [string]$name
}

# What a translation must share with the English source, as one text per chain and per step.
function Get-ChainShape($Chain) {
    $schedule = @($Chain.schedule | ForEach-Object { "$($_.segment)/$(Get-Field $_ 'timer')" }) -join ", "
    return "map $($Chain.map), pages $(@($Chain.pages) -join ', '), schedule $schedule, $(@($Chain.steps).Count) steps"
}
function Get-StepShape($Step) {
    $all = @($Step.lines | ForEach-Object { [string]$_.text }) -join "`n"
    return "waypoints: " + (@([Regex]::Matches($all, '<<wp:([^>]+)>>') | ForEach-Object { $_.Groups[1].Value } | Sort-Object) -join ", ")
}
function Test-SameShape($Mine, $English) {
    $a = @($Mine.chains); $b = @($English.chains)
    if ($a.Count -ne $b.Count) { Fail "The English source has $($b.Count) chains, this one $($a.Count)"; return }
    for ($i = 0; $i -lt $a.Count; $i++) {
        $x = Get-ChainShape $a[$i]; $y = Get-ChainShape $b[$i]
        if ($x -cne $y) { Fail "Chain '$($a[$i].name)' has $x; the English source's '$($b[$i].name)' has $y"; continue }
        for ($j = 0; $j -lt @($a[$i].steps).Count; $j++) {
            $x = Get-StepShape $a[$i].steps[$j]; $y = Get-StepShape $b[$i].steps[$j]
            if ($x -cne $y) { Fail "Chain '$($a[$i].name)', step '$($a[$i].steps[$j].name)' has $x; the English source's '$($b[$i].steps[$j].name)' has $y" }
        }
    }
}

function Test-Name([string]$What, [string]$Name) {
    if (-not $Name -or $Name.Trim() -ne $Name) { Fail "$What has an empty name or spaces around it: '$Name'" }
    if ([Text.Encoding]::UTF8.GetByteCount($Name) -gt $MaxNameBytes) { Fail "$What's name is over $MaxNameBytes bytes: '$Name'" }
    if (-not (Test-Letters $Name)) { Fail "$What's name has a character that isn't plain ASCII or one of $lang's letters: '$Name'" }
}

function Resolve-Text([string]$Where, [string]$Text, $Map) {
    if ($Text -match '\[&') { Fail "$Where types a chat code by hand; use <<wp:Name>>" }
    $result = [Regex]::Replace($Text, '<<wp:([^>]+)>>', {
        param($mm)
        $name = $mm.Groups[1].Value
        $w = @($Map.waypoints | Where-Object { $_.name -eq $name })
        if ($w.Count -ne 1) { Fail "$Where names the waypoint '$name': $($w.Count) such waypoints on $($Map.name)"; return "?" }
        return [string]$w[0].chat_link
    })
    if ($result -match '<<|>>') { Fail "$Where has a token that wasn't replaced: $result" }
    # Plain ASCII (every code page has it) and the language's letters (all in 1252); no { }
    # (placeholders), no / first (a command).
    if (-not (Test-Letters $result)) { Fail "$Where has a character that isn't plain printable ASCII or one of $lang's letters: $result" }
    if ($result -match '[{}]') { Fail "$Where has { or }: placeholders aren't used in packs: $result" }
    if ($result.TrimStart().StartsWith("/")) { Fail "$Where starts with /: $result" }
    if ($result.Trim().Length -eq 0) { Fail "$Where is empty" }
    if ($result.Length -gt $MaxChatUnits) { Fail "$Where is $($result.Length) characters, over $MaxChatUnits`: $result" }
    return $result
}

Test-Name "The pack's folder" $src.folder
$leaf = $(if ($lang -eq "en") { "$($src.pack).json" } else { "$($src.pack)_$lang.json" })
if ((Split-Path -Leaf $Out) -cne $leaf) { Fail "The $lang pack's file is called $leaf, not $(Split-Path -Leaf $Out)" }
if ($lang -ne "en") {
    if (-not ([string]$src.folder).EndsWith($texts.mark, [StringComparison]::Ordinal)) { Fail "The folder '$($src.folder)' doesn't end in '$($texts.mark)'" }
    $sourceDir = Split-Path -Parent (Resolve-RepoPath $Source)
    Test-SameShape $src (Read-JsonFile (Join-Path (Split-Path -Parent $sourceDir) "en\$(Split-Path -Leaf $Source)"))
}
$folderPath = "folder:$($src.folder)"
$chains = @()
$names = @{}
foreach ($c in $src.chains) {
    Test-Name "Chain '$($c.name)'" $c.name
    if ($names.ContainsKey($c.name)) { Fail "Two chains are called '$($c.name)'" }
    $names[$c.name] = $true
    $map = @($factData.maps | Where-Object { $_.key -eq $c.map })
    if ($map.Count -ne 1) { Fail "Chain '$($c.name)': no map '$($c.map)' in the facts"; continue }
    $map = $map[0]

    # The note: the schedule, the credit, the pages' revisions, when it was built.
    $noteLines = New-Object System.Collections.Generic.List[string]
    $noteLines.Add(($texts.header -f $src.folder, $c.name, (Get-MapName $map), $map.map_id))
    foreach ($s in $c.schedule) {
        $seg = @($map.schedule | Where-Object { $_.segment -eq [int]$s.segment })
        # A map read from two timers (the world bosses) needs the entry to say which.
        if ($s.PSObject.Properties.Name -contains "timer") { $seg = @($seg | Where-Object { $_.timer -eq $s.timer }) }
        if ($seg.Count -ne 1 -or $seg[0].starts_utc.Count -eq 0) { Fail "Chain '$($c.name)': no schedule segment $($s.segment)"; continue }
        $noteLines.Add("$($s.label) (UTC): " + ($seg[0].starts_utc -join " "))
    }
    $noteLines.Add($texts.credit)
    $revs = @()
    foreach ($t in $c.pages) {
        $p = @($map.pages | Where-Object { $_.requested -eq $t -or $_.title -eq $t })
        if ($p.Count -ne 1) { Fail "Chain '$($c.name)': page '$t' isn't in the facts"; continue }
        $revs += "$($p[0].title) $($p[0].revid)"
    }
    $revs += ($texts.timer -f $factData.timer_data.revid)
    $noteLines.Add(($texts.revisions -f ($revs -join ", ")))
    $noteLines.Add(($texts.built -f $built, $factData.read_utc))
    $note = $noteLines -join "`n"
    if ($noteLines.Count -gt $MaxNoteLines) { Fail "Chain '$($c.name)': its note has $($noteLines.Count) lines, over $MaxNoteLines" }
    if ([Text.Encoding]::UTF8.GetByteCount($note) -gt $MaxNoteBytes) { Fail "Chain '$($c.name)': its note is over $MaxNoteBytes bytes" }
    if (-not (Test-Letters ($noteLines -join " "))) { Fail "Chain '$($c.name)': its note has a character that isn't plain ASCII or one of $lang's letters" }

    $chainPath = "$folderPath/chain:$($c.name)"
    $macros = @()
    $stepNames = @{}
    $i = 0
    foreach ($st in $c.steps) {
        $where = "Chain '$($c.name)', step '$($st.name)'"
        Test-Name $where $st.name
        if ($stepNames.ContainsKey($st.name)) { Fail "$where`: two steps have this name" }
        $stepNames[$st.name] = $true
        $lines = @()
        $n = 0
        foreach ($l in $st.lines) {
            $n++
            # Owner, 2026-12-19: map chat for the formup (the first step), squad for the calls, no broadcast.
            $want = $(if ($i -eq 0) { "map" } else { "squad" })
            if ([string]$l.channel -ne $want) { Fail "$where, line $n`: channel '$($l.channel)', the rule says '$want'" }
            $text = Resolve-Text "$where, line $n" ([string]$l.text) $map
            $line = [ordered]@{ channel = $want; message = $text }
            if ($want -eq "squad") { $line["squad_broadcast"] = $false }
            $lines += $line
        }
        if ($lines.Count -eq 0) { Fail "$where has no lines" }
        $macro = [ordered]@{ type = "macro"; id = (New-Id "$chainPath/step:$($st.name)"); name = $st.name; lines = $lines }
        $macros += $macro
        $i++
    }
    if ($macros.Count -lt 2) { Fail "Chain '$($c.name)' has fewer than 2 steps" }
    $chains += [ordered]@{ type = "chain"; id = (New-Id $chainPath); name = $c.name; expanded = $false
                           map_ids = @([int]$map.map_id); chain_note = $note; children = $macros }
}

$folder = [ordered]@{ type = "folder"; id = (New-Id $folderPath); name = $src.folder; expanded = $true; children = $chains }
$pack = [ordered]@{ format = 2; saved_by = "meta_pack $ToolVersion"; kind = "export"
                    root = [ordered]@{ children = @() }; chains = [ordered]@{ children = @($folder) } }

if ($script:problems.Count) {
    Write-Host "`n$($script:problems.Count) problem(s): the pack was NOT written." -ForegroundColor Red
    exit 1
}
Write-JsonFile $Out $pack
$steps = 0; foreach ($c in $chains) { $steps += $c.children.Count }
Write-Host "Wrote $Out ($($chains.Count) chains, $steps steps)."
