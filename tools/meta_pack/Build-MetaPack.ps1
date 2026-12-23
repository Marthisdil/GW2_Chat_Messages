# SPDX-License-Identifier: LGPL-3.0-only
# Builds a meta chain pack (an export file the addon imports: format 2, a folder of chains at the
# top of Chains) from its source (the messages) and the facts file Get-MetaFacts.ps1 wrote.
# Kept and extended in place for future packs; never rewritten from scratch (owner, 2026-12-19).
#
# Usage (from the repository root):
#   powershell -NoProfile -ExecutionPolicy Bypass -File tools/meta_pack/Build-MetaPack.ps1 -Source packs/src/heart-of-thorns.json -Facts packs/heart-of-thorns.facts.json -Out packs/heart-of-thorns.json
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

$src   = [IO.File]::ReadAllText((Join-Path $root $Source), [Text.Encoding]::UTF8) | ConvertFrom-Json
$factData = [IO.File]::ReadAllText((Join-Path $root $Facts), [Text.Encoding]::UTF8) | ConvertFrom-Json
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

function Test-Name([string]$What, [string]$Name) {
    if (-not $Name -or $Name.Trim() -ne $Name) { Fail "$What has an empty name or spaces around it: '$Name'" }
    if ([Text.Encoding]::UTF8.GetByteCount($Name) -gt $MaxNameBytes) { Fail "$What's name is over $MaxNameBytes bytes: '$Name'" }
    if ($Name -match '[^\x20-\x7E]') { Fail "$What's name isn't plain ASCII: '$Name'" }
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
    # Plain ASCII only (every code page has it); no { } (placeholders), no / first (a command).
    if ($result -match '[^\x20-\x7E]') { Fail "$Where isn't plain printable ASCII: $result" }
    if ($result -match '[{}]') { Fail "$Where has { or }: placeholders aren't used in packs: $result" }
    if ($result.TrimStart().StartsWith("/")) { Fail "$Where starts with /: $result" }
    if ($result.Trim().Length -eq 0) { Fail "$Where is empty" }
    if ($result.Length -gt $MaxChatUnits) { Fail "$Where is $($result.Length) characters, over $MaxChatUnits`: $result" }
    return $result
}

Test-Name "The pack's folder" $src.folder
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
    $noteLines.Add("$($src.folder) pack: $($c.name) ($($map.name), map $($map.map_id)).")
    foreach ($s in $c.schedule) {
        $seg = @($map.schedule | Where-Object { $_.segment -eq [int]$s.segment })
        # A map read from two timers (the world bosses) needs the entry to say which.
        if ($s.PSObject.Properties.Name -contains "timer") { $seg = @($seg | Where-Object { $_.timer -eq $s.timer }) }
        if ($seg.Count -ne 1 -or $seg[0].starts_utc.Count -eq 0) { Fail "Chain '$($c.name)': no schedule segment $($s.segment)"; continue }
        $noteLines.Add("$($s.label) (UTC): " + ($seg[0].starts_utc -join " "))
    }
    $noteLines.Add("Facts from the Guild Wars 2 Wiki (wiki.guildwars2.com) and the GW2 API; texts written for this pack, not copied.")
    $revs = @()
    foreach ($t in $c.pages) {
        $p = @($map.pages | Where-Object { $_.requested -eq $t -or $_.title -eq $t })
        if ($p.Count -ne 1) { Fail "Chain '$($c.name)': page '$t' isn't in the facts"; continue }
        $revs += "$($p[0].title) $($p[0].revid)"
    }
    $revs += "event timer data $($factData.timer_data.revid)"
    $noteLines.Add("Wiki revisions: " + ($revs -join ", ") + ".")
    $noteLines.Add("Built $built with tools/meta_pack (facts read $($factData.read_utc)).")
    $note = $noteLines -join "`n"
    if ($noteLines.Count -gt $MaxNoteLines) { Fail "Chain '$($c.name)': its note has $($noteLines.Count) lines, over $MaxNoteLines" }
    if ([Text.Encoding]::UTF8.GetByteCount($note) -gt $MaxNoteBytes) { Fail "Chain '$($c.name)': its note is over $MaxNoteBytes bytes" }
    if ($note -match '[^\x20-\x7E\n]') { Fail "Chain '$($c.name)': its note isn't plain ASCII" }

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
$json = ConvertTo-Json -InputObject $pack -Depth 20
$json = $json -replace '\\u0027', "'" -replace '\\u003c', '<' -replace '\\u003e', '>' -replace '\\u0026', '&'
[IO.File]::WriteAllText((Join-Path $root $Out), $json + "`n", (New-Object Text.UTF8Encoding($false)))
$steps = 0; foreach ($c in $chains) { $steps += $c.children.Count }
Write-Host "Wrote $Out ($($chains.Count) chains, $steps steps)."
