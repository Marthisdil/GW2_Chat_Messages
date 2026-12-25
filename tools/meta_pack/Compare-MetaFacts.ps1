# SPDX-License-Identifier: LGPL-3.0-only
# Lists what differs between two facts files of one pack: what to look at after a game update. Compared:
# the maps, their pages (revision, events), schedules (name, start times, length, waypoint link),
# waypoints (id, name) and NPCs (location). Not compared: official names, areas and which waypoint is
# near them, positions, headings, and the revisions of NPC pages and of the timer data.
#
# Usage (from the repository root; Get-MetaFacts.ps1 -Compare runs it on a fresh copy):
#   powershell -NoProfile -ExecutionPolicy Bypass -File tools/meta_pack/Compare-MetaFacts.ps1 -Old private/meta_pack_facts/heart-of-thorns.facts.json -New build/meta_pack_cache/heart-of-thorns.facts.json
#
# Exit code: 0 nothing differs, 2 something does (one line each), 1 an error.
param(
    [Parameter(Mandatory = $true)][string]$Old,
    [Parameter(Mandatory = $true)][string]$New
)
$ErrorActionPreference = "Stop"
Set-StrictMode -Version 2.0
$root = Split-Path -Parent (Split-Path -Parent $PSScriptRoot)
. (Join-Path $PSScriptRoot "MetaCommon.ps1")

$before = Read-JsonFile $Old
$after  = Read-JsonFile $New
$lines  = New-Object System.Collections.Generic.List[string]

# Pairs up two lists by a key: each side's item, or $null where the other list has none.
function Join-Lists($A, $B, [scriptblock]$Key) {
    $a = @($A | Where-Object { $_ }); $b = @($B | Where-Object { $_ })
    foreach ($x in $a) { $k = & $Key $x; [pscustomobject]@{ Key = $k; Old = $x; New = ($b | Where-Object { (& $Key $_) -ceq $k } | Select-Object -First 1) } }
    foreach ($y in $b) { $k = & $Key $y; if (-not ($a | Where-Object { (& $Key $_) -ceq $k })) { [pscustomobject]@{ Key = $k; Old = $null; New = $y } } }
}

foreach ($m in @(Join-Lists $before.maps $after.maps { param($x) [string]$x.key })) {
    if (-not $m.New) { $lines.Add("$($m.Key): map is gone"); continue }
    if (-not $m.Old) { $lines.Add("$($m.Key): new map"); continue }

    foreach ($p in @(Join-Lists $m.Old.pages $m.New.pages { param($x) [string]$x.title })) {
        $what = "$($m.Key): page '$($p.Key)'"
        if (-not $p.New) { $lines.Add("$what is gone"); continue }
        if (-not $p.Old) { $lines.Add("$($m.Key): new page '$($p.Key)'"); continue }
        if ($p.Old.revid -ne $p.New.revid) { $lines.Add("$what revision $($p.Old.revid) -> $($p.New.revid)") }
        foreach ($e in @($p.New.events | Where-Object { @($p.Old.events) -cnotcontains $_ })) { $lines.Add("$what has the new event '$e'") }
        foreach ($e in @($p.Old.events | Where-Object { @($p.New.events) -cnotcontains $_ })) { $lines.Add("$what no longer has the event '$e'") }
    }
    # Older facts have no timer: then a segment is found by its number alone.
    $noTimer = @(@($m.Old.schedule) + @($m.New.schedule) | Where-Object { $_ -and -not (Get-Field $_ "timer") }).Count -gt 0
    foreach ($s in @(Join-Lists $m.Old.schedule $m.New.schedule { param($x) $(if ($noTimer) { "schedule segment $($x.segment)" } else { "schedule '$($x.timer)' segment $($x.segment)" }) })) {
        if (-not $s.New) { $lines.Add("$($m.Key): $($s.Key) is gone"); continue }
        if (-not $s.Old) { $lines.Add("$($m.Key): new $($s.Key)"); continue }
        if ($s.Old.name -cne $s.New.name) { $lines.Add("$($m.Key): $($s.Key) is called '$($s.Old.name)' -> '$($s.New.name)'") }
        $x = Get-Field $s.Old "duration_min"; $y = Get-Field $s.New "duration_min"
        if ($x -ne $y) { $lines.Add("$($m.Key): $($s.Key) lasts $x -> $y minutes") }
        $x = [string](Get-Field $s.Old "chatlink"); $y = [string](Get-Field $s.New "chatlink")
        if ($x -cne $y) { $lines.Add("$($m.Key): $($s.Key) links to '$x' -> '$y'") }
        $x = @($s.Old.starts_utc) -join " "; $y = @($s.New.starts_utc) -join " "
        if ($x -cne $y) { $lines.Add("$($m.Key): $($s.Key) starts $x -> $y") }
    }
    foreach ($w in @(Join-Lists $m.Old.waypoints $m.New.waypoints { param($x) [string]$x.id })) {
        if (-not $w.New) { $lines.Add("$($m.Key): waypoint $($w.Key) '$($w.Old.name)' is gone"); continue }
        if (-not $w.Old) { $lines.Add("$($m.Key): new waypoint $($w.Key) '$($w.New.name)'"); continue }
        if ($w.Old.name -cne $w.New.name) { $lines.Add("$($m.Key): waypoint $($w.Key) '$($w.Old.name)' -> '$($w.New.name)'") }
    }
    foreach ($n in @(Join-Lists $m.Old.npcs $m.New.npcs { param($x) [string]$x.name })) {
        if (-not $n.New) { $lines.Add("$($m.Key): NPC '$($n.Key)' is gone"); continue }
        if (-not $n.Old) { $lines.Add("$($m.Key): new NPC '$($n.Key)'"); continue }
        if ($n.Old.location -cne $n.New.location) { $lines.Add("$($m.Key): NPC '$($n.Key)' is at '$($n.New.location)', was '$($n.Old.location)'") }
    }
}
$lines
if ($lines.Count) { exit 2 }
exit 0
