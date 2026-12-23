# SPDX-License-Identifier: LGPL-3.0-only
# Reads the facts for a meta chain pack (docs/todo.md, section 1a, item b) from the Guild Wars 2
# Wiki's api.php and the GW2 API, and writes them as one JSON facts file for Build-MetaPack.ps1.
# Kept and extended in place for future packs; never rewritten from scratch (owner, 2026-12-19).
#
# Usage (from the repository root):
#   powershell -NoProfile -ExecutionPolicy Bypass -File tools/meta_pack/Get-MetaFacts.ps1 -Source packs/src/heart-of-thorns.json -Out packs/heart-of-thorns.facts.json
#
# What it does (README.md next to this file has more):
# - the schedule from the wiki's Widget:Event_timer/data.json (minutes from 00:00 UTC): a map's
#   "timer" (the whole entry) or its "timers" (a list of { timer, segments }: only those segments,
#   for the world bosses, which share one entry across many maps); a map with neither has no
#   schedule (most zone metas have no fixed times);
# - each meta page's revision id and event names; each listed NPC's location;
# - every waypoint of each map from the GW2 API (name, id, chat_link, position), its chat code
#   computed from the id, and the wiki sub-area page that lists it with the same id;
# - the waypoint nearest to each listed area (by GW2 API positions: a guess, flagged as one).
# It stops (exit 1) on any mismatch: a computed code that differs from the API's chat_link, a wiki
# id that differs from the API's, a schedule chat link that isn't a waypoint of its map, or a code in
# src/Examples.cpp that isn't one of the waypoints read.
#
# Everything read is untrusted data: sizes are capped, nothing is evaluated, only fixed addresses
# are read (the titles come from the source file and the GW2 API's sector names).
param(
    [Parameter(Mandatory = $true)][string]$Source,
    [Parameter(Mandatory = $true)][string]$Out,
    [string]$Cache = "build/meta_pack_cache",  # raw wikitext, for writing the messages (not committed)
    [int]$DelayMs = 700                        # between wiki requests, to be polite
)
$ErrorActionPreference = "Stop"
Set-StrictMode -Version 2.0

$ToolVersion = "1.0"
$UserAgent   = "GW2ChatMessages-MetaPackTool/$ToolVersion (+https://github.com/Marthisdil/GW2_Chat_Messages; builds chat macro packs from wiki facts)"
$WikiApi     = "https://wiki.guildwars2.com/api.php"
$Gw2Api      = "https://api.guildwars2.com/v2"
$MaxBytes    = 2MB      # one response
$MaxWikitext = 400000   # characters of one page's wikitext
$root        = Split-Path -Parent (Split-Path -Parent $PSScriptRoot)

[Net.ServicePointManager]::SecurityProtocol = [Net.SecurityProtocolType]::Tls12
$script:problems = New-Object System.Collections.Generic.List[string]
$script:warnings = New-Object System.Collections.Generic.List[string]
function Fail([string]$m) { $script:problems.Add($m); Write-Host "PROBLEM: $m" -ForegroundColor Red }
function Warn([string]$m) { $script:warnings.Add($m); Write-Host "warning: $m" -ForegroundColor Yellow }

function Get-Text([string]$Url) {
    $r = Invoke-WebRequest -UseBasicParsing -Uri $Url -UserAgent $UserAgent -TimeoutSec 60
    $bytes = $r.RawContentStream.ToArray()
    if ($bytes.Length -gt $MaxBytes) { throw "Response too big ($($bytes.Length) bytes): $Url" }
    return [Text.Encoding]::UTF8.GetString($bytes)
}

function Get-Json([string]$Url) { return (Get-Text $Url | ConvertFrom-Json) }

function Get-WikiPage([string]$Title) {
    Start-Sleep -Milliseconds $DelayMs
    $u = "$WikiApi`?action=parse&format=json&formatversion=2&redirects=1&prop=wikitext%7Crevid&page=" + [Uri]::EscapeDataString($Title)
    $j = Get-Json $u
    if ($j.PSObject.Properties.Name -contains "error") { return $null }
    $w = [string]$j.parse.wikitext
    if ($w.Length -gt $MaxWikitext) { throw "Wikitext too long ($($w.Length)): $Title" }
    $p = [pscustomobject]@{ requested = $Title; title = [string]$j.parse.title; revid = [int64]$j.parse.revid; wikitext = $w }
    $safe = ($p.title -replace '[^A-Za-z0-9 _().,''-]', '_')
    [IO.File]::WriteAllText((Join-Path $cacheDir "$safe.wikitext.txt"), $w, (New-Object Text.UTF8Encoding($false)))
    return $p
}

function Get-WikiRaw([string]$Title) {
    Start-Sleep -Milliseconds $DelayMs
    $u = "$WikiApi`?action=query&format=json&formatversion=2&prop=revisions&rvprop=content%7Cids&rvslots=main&titles=" + [Uri]::EscapeDataString($Title)
    $j = Get-Json $u
    $rev = $j.query.pages[0].revisions[0]
    return [pscustomobject]@{ title = $Title; revid = [int64]$rev.revid; content = [string]$rev.slots.main.content }
}

# A waypoint's chat code: byte 0x04, then the id as 4 bytes little-endian, in base64.
function Get-ChatCode([int64]$Id) {
    if ($Id -le 0 -or $Id -gt [uint32]::MaxValue) { throw "Bad id $Id" }
    $b = New-Object byte[] 5
    $b[0] = 4
    for ($i = 0; $i -lt 4; $i++) { $b[$i + 1] = [byte](($Id -shr (8 * $i)) -band 0xFF) }
    return "[&" + [Convert]::ToBase64String($b) + "]"
}

# The id inside a waypoint chat code, or -1 when it isn't one.
function Get-CodeId([string]$Code) {
    if ($Code -notmatch '^\[&([A-Za-z0-9+/=]{4,16})\]$') { return -1 }
    try { $b = [Convert]::FromBase64String($Matches[1]) } catch { return -1 }
    if ($b.Length -ne 5 -or $b[0] -ne 4) { return -1 }
    return [int64]$b[1] + ([int64]$b[2] -shl 8) + ([int64]$b[3] -shl 16) + ([int64]$b[4] -shl 24)
}

function Format-Minute([int]$m) { return "{0:D2}:{1:D2}" -f [int][Math]::Floor($m / 60), ($m % 60) }

# The day's timeline from data.json: "partial" from 00:00 UTC, then "pattern" repeated.
function Get-Schedule($Event) {
    $steps = @($Event.sequences.partial) + @()
    $pattern = @($Event.sequences.pattern)
    $patLen = 0; foreach ($s in $pattern) { $patLen += [int]$s.d }
    $partLen = 0; foreach ($s in $steps) { $partLen += [int]$s.d }
    # An empty pattern is fine when "partial" alone covers the day (the hard world bosses).
    if ($patLen -le 0 -and $partLen -lt 1440) { throw "Empty pattern, and the partial part covers only $partLen minutes" }
    $t = 0; $timeline = New-Object System.Collections.Generic.List[object]
    foreach ($s in $steps) { $timeline.Add(@{ r = [int]$s.r; start = $t; d = [int]$s.d }); $t += [int]$s.d }
    while ($t -lt 1440) { foreach ($s in $pattern) { $timeline.Add(@{ r = [int]$s.r; start = $t; d = [int]$s.d }); $t += [int]$s.d } }
    # The phase running across midnight: if the day begins with the same one, 00:00 isn't a start.
    $acrossMidnight = $timeline | Where-Object { $_.start -lt 1440 -and ($_.start + $_.d) -gt 1440 } | Select-Object -First 1
    $segments = @()
    foreach ($segProp in $Event.segments.PSObject.Properties) {
        $r = [int]$segProp.Name; $seg = $segProp.Value
        # A segment that only continues one from before midnight isn't a start: the same phase
        # crossing midnight, or one the data names "(continued)".
        $starts = @($timeline | Where-Object {
            $_.r -eq $r -and $_.start -lt 1440 -and -not ($_.start -eq 0 -and
                ($seg.name -eq "(continued)" -or ($acrossMidnight -and $acrossMidnight.r -eq $r))) })
        $durations = @(@($pattern) + @($steps) | Where-Object { $_ -and [int]$_.r -eq $r } | ForEach-Object { [int]$_.d })
        $hasLink = $seg.PSObject.Properties.Name -contains "chatlink"
        $segments += [pscustomobject]@{
            segment       = $r
            name          = [string]$seg.name
            wiki_link     = $(if ($seg.PSObject.Properties.Name -contains "link") { [string]$seg.link } else { $null })
            duration_min  = $(if ($durations.Count) { $durations[0] } else { $null })
            starts_utc    = @($starts | ForEach-Object { Format-Minute $_.start })
            chatlink      = $(if ($hasLink) { [string]$seg.chatlink } else { $null })
        }
    }
    return $segments
}

# --- Read the source -------------------------------------------------------------------------
$srcPath = Join-Path $root $Source
$src = [IO.File]::ReadAllText($srcPath, [Text.Encoding]::UTF8) | ConvertFrom-Json
$cacheDir = Join-Path $root $Cache
New-Item -ItemType Directory -Force -Path $cacheDir | Out-Null

Write-Host "Reading the wiki's event timer data..."
$timerRaw = Get-WikiRaw "Widget:Event_timer/data.json"
$timer = $timerRaw.content | ConvertFrom-Json

$maps = @()
$allCodes = New-Object "System.Collections.Generic.Dictionary[string,string]" # code -> "map: waypoint" (codes are case-sensitive)
foreach ($m in $src.maps) {
    Write-Host "Map $($m.map_id) ($($m.key))..."
    $info = Get-Json "$Gw2Api/maps/$($m.map_id)"
    $floorBase = "$Gw2Api/continents/$($info.continent_id)/floors/$($info.default_floor)/regions"
    try { $floor = Get-Json "$floorBase/$($info.region_id)/maps/$($m.map_id)" }
    catch {
        # The API's region_id is sometimes wrong (Mount Maelstrom), and its default_floor sometimes
        # lacks the map (Path of Fire): look through the regions of the default floor, then of the
        # map's other floors.
        $region = $null
        foreach ($fl in @($info.default_floor) + @($info.floors)) {
            $floorBase = "$Gw2Api/continents/$($info.continent_id)/floors/$fl/regions"
            try { $regions = @(Get-Json $floorBase) } catch { continue }
            foreach ($rid in $regions) { if (@(Get-Json "$floorBase/$rid/maps") -contains [int]$m.map_id) { $region = $rid; break } }
            if ($null -ne $region) { break }
        }
        if ($null -eq $region) { throw "Map $($m.map_id) isn't in any region of its floors" }
        Warn "Map $($info.name): the GW2 API says region $($info.region_id) on floor $($info.default_floor), the floor data has it in region $region of floor $fl"
        $floor = Get-Json "$floorBase/$region/maps/$($m.map_id)"
    }
    if ([string]$floor.name -ne [string]$info.name) { Fail "Map $($m.map_id): the floor data's name '$($floor.name)' isn't '$($info.name)'" }

    $sectors = @()
    foreach ($sp in $floor.sectors.PSObject.Properties) {
        $s = $sp.Value
        $sectors += [pscustomobject]@{ id = [int64]$s.id; name = [string]$s.name; coord = @([double]$s.coord[0], [double]$s.coord[1]) }
    }
    $waypoints = @()
    foreach ($pp in $floor.points_of_interest.PSObject.Properties) {
        $p = $pp.Value
        if ([string]$p.type -ne "waypoint") { continue }
        $code = Get-ChatCode ([int64]$p.id)
        if ($code -cne [string]$p.chat_link) { Fail "Waypoint '$($p.name)' ($($p.id)): computed $code, the GW2 API says $($p.chat_link)" }
        $waypoints += [pscustomobject]@{ name = [string]$p.name; id = [int64]$p.id; chat_link = $code; coord = @([double]$p.coord[0], [double]$p.coord[1]); wiki_page = $null; wiki_revid = $null }
        $allCodes[$code] = "$($info.name): $($p.name)"
    }
    $names = $waypoints | Group-Object name | Where-Object { $_.Count -gt 1 }
    foreach ($g in $names) { Warn "Map $($info.name): two waypoints are called '$($g.Name)'" }

    # The wiki's sub-area pages: each waypoint should be listed on one with the same id.
    foreach ($s in $sectors) {
        $page = Get-WikiPage $s.name
        if (-not $page) { Warn "No wiki page for the area '$($s.name)'"; continue }
        if ($page.wikitext -notmatch ('\|\s*within\s*=\s*\[?\[?' + [Regex]::Escape([string]$info.name))) {
            Warn "Wiki page '$($page.title)' (for the area '$($s.name)') isn't marked as within $($info.name): its waypoints aren't used"
            continue
        }
        foreach ($mm in [Regex]::Matches($page.wikitext, '\{\{\s*map objective\s*\|\s*waypoint\s*\|\s*([^|}]+?)\s*\|\s*id\s*=\s*(\d+)\s*\}\}', "IgnoreCase")) {
            $wname = $mm.Groups[1].Value; $wid = [int64]$mm.Groups[2].Value
            $wp = $waypoints | Where-Object { $_.name -eq $wname }
            if (-not $wp) { Warn "Wiki page '$($page.title)' lists '$wname' (id $wid), which the GW2 API doesn't have on this map"; continue }
            foreach ($w in @($wp)) {
                if ($w.id -ne $wid) { Fail "Waypoint '$wname': the wiki ('$($page.title)') says id $wid, the GW2 API $($w.id)" }
                $w.wiki_page = $page.title; $w.wiki_revid = $page.revid
            }
        }
    }
    foreach ($w in $waypoints) { if (-not $w.wiki_page) { Warn "Waypoint '$($w.name)' ($($w.id)) isn't on any of $($info.name)'s wiki area pages" } }

    # The schedule and its chat links.
    $uses = @()
    if ($m.PSObject.Properties.Name -contains "timers") {
        foreach ($u in $m.timers) { $uses += @{ timer = [string]$u.timer; segments = @($u.segments | ForEach-Object { [int]$_ }) } }
    } elseif ($m.PSObject.Properties.Name -contains "timer") { $uses += @{ timer = [string]$m.timer; segments = $null } }
    $schedule = @()
    foreach ($u in $uses) {
        $ev = $timer.events.PSObject.Properties[$u.timer]
        if (-not $ev) { throw "No event timer entry '$($u.timer)'" }
        $all = @(Get-Schedule $ev.Value)
        if ($u.segments) {
            foreach ($r in $u.segments) { if (-not ($all | Where-Object { $_.segment -eq $r })) { Fail "Timer '$($u.timer)' has no segment $r" } }
            $all = @($all | Where-Object { $u.segments -contains $_.segment })
        }
        foreach ($seg in $all) { $seg | Add-Member timer $u.timer }
        $schedule += $all
    }
    foreach ($seg in $schedule) {
        if ($seg.chatlink) {
            $w = $waypoints | Where-Object { $_.chat_link -ceq $seg.chatlink }
            if (-not $w) { Fail "Schedule '$($seg.name)': its chat link $($seg.chatlink) isn't a waypoint of $($info.name)" }
            else { $seg | Add-Member chatlink_waypoint (@($w)[0].name) }
        }
    }

    # The meta pages.
    $pages = @()
    foreach ($t in $m.pages) {
        $page = Get-WikiPage $t
        if (-not $page) { Fail "No wiki page '$t'"; continue }
        $events = @([Regex]::Matches($page.wikitext, '\{\{\s*event\s*\|\s*([^|}]+?)\s*[|}]', "IgnoreCase") | ForEach-Object { $_.Groups[1].Value } | Select-Object -Unique -First 200)
        $heads = @([Regex]::Matches($page.wikitext, '(?m)^==+\s*(.+?)\s*==+\s*$') | ForEach-Object { $_.Groups[1].Value } | Select-Object -First 100)
        # Waypoints the page names ({{waypoint|Name}} or {{waypoint|id}}), resolved on this map.
        $mentioned = @()
        foreach ($wm in [Regex]::Matches($page.wikitext, '\{\{\s*waypoint\s*\|\s*([^|}]+?)\s*[|}]', "IgnoreCase")) {
            $ref = $wm.Groups[1].Value
            $w = $null
            if ($ref -match '^\d+$') { $w = $waypoints | Where-Object { $_.id -eq [int64]$ref } }
            else { $w = $waypoints | Where-Object { $_.name -eq $ref -or $_.name -eq "$ref Waypoint" } }
            if (-not $w) { Warn "Page '$($page.title)' names the waypoint '$ref', which isn't one of $($info.name)'s"; continue }
            $w = @($w)[0]
            if (-not ($mentioned | Where-Object { $_.name -eq $w.name })) {
                $mentioned += [pscustomobject]@{ written = $ref; name = $w.name; chat_link = $w.chat_link }
            }
        }
        $pages += [pscustomobject]@{ requested = $t; title = $page.title; revid = $page.revid; headings = $heads; events = $events; waypoints_named = $mentioned }
    }

    # NPCs: where they stand.
    $npcs = @()
    foreach ($n in @($m.npcs)) {
        if (-not $n) { continue }
        $page = Get-WikiPage $n
        if (-not $page) { Fail "No wiki page '$n'"; continue }
        $loc = $null
        if ($page.wikitext -match '\|\s*location\s*=\s*([^\r\n|}]+)') { $loc = $Matches[1].Trim() }
        if (-not $loc) { Warn "NPC '$n': no location on the wiki" }
        $npcs += [pscustomobject]@{ name = $page.title; location = $loc; revid = $page.revid }
    }

    # The waypoint nearest to an area (GW2 API positions; straight-line distance, so a guess).
    $near = @()
    foreach ($a in @($m.near)) {
        if (-not $a) { continue }
        $s = $sectors | Where-Object { $_.name -eq $a }
        if (-not $s) { Fail "Area '$a' isn't one of $($info.name)'s areas in the GW2 API"; continue }
        $s = @($s)[0]
        $ranked = $waypoints | ForEach-Object {
            [pscustomobject]@{ name = $_.name; chat_link = $_.chat_link; distance = [Math]::Round([Math]::Sqrt([Math]::Pow($_.coord[0] - $s.coord[0], 2) + [Math]::Pow($_.coord[1] - $s.coord[1], 2))) }
        } | Sort-Object distance | Select-Object -First 3
        $near += [pscustomobject]@{ area = $a; guess = $true; nearest = @($ranked) }
    }

    $maps += [pscustomobject]@{
        key = [string]$m.key; map_id = [int]$m.map_id; name = [string]$info.name; timer = @($uses | ForEach-Object { $_.timer }) -join ", "
        schedule = $schedule; pages = $pages; npcs = $npcs; near = $near
        waypoints = @($waypoints | Sort-Object id); sectors = @($sectors | Sort-Object id)
    }
}

# The codes already built into the addon (src/Examples.cpp, Auric Basin's) must be among the
# waypoints read, when that map is one of them.
$examples = ""
if ($src.maps | Where-Object { [int]$_.map_id -eq 1043 }) { $examples = [IO.File]::ReadAllText((Join-Path $root "src/Examples.cpp")) }
foreach ($mm in [Regex]::Matches($examples, '\[&[A-Za-z0-9+/=]+\]')) {
    $c = $mm.Value
    if ((Get-CodeId $c) -lt 0) { continue }
    if ($allCodes.ContainsKey($c)) { Write-Host "Examples.cpp $c = $($allCodes[$c])" }
    else { Fail "src/Examples.cpp has $c, which isn't one of the waypoints read" }
}

$facts = [pscustomobject]@{
    tool = "tools/meta_pack/Get-MetaFacts.ps1"; tool_version = $ToolVersion
    read_utc = (Get-Date).ToUniversalTime().ToString("yyyy-MM-dd HH:mm 'UTC'")
    source = $Source
    credit = "Facts from the Guild Wars 2 Wiki (wiki.guildwars2.com, GNU FDL 1.3) and the GW2 API; no wiki text copied."
    timer_data = [pscustomobject]@{ title = $timerRaw.title; revid = $timerRaw.revid }
    maps = $maps
    warnings = @($script:warnings)
}
$json = $facts | ConvertTo-Json -Depth 12
# PowerShell 5.1 writes ' < > & as \u0027 etc.: put them back (still valid JSON).
$json = $json -replace '\\u0027', "'" -replace '\\u003c', '<' -replace '\\u003e', '>' -replace '\\u0026', '&'
if ($script:problems.Count) {
    Write-Host "`n$($script:problems.Count) problem(s): the facts file was NOT written." -ForegroundColor Red
    exit 1
}
[IO.File]::WriteAllText((Join-Path $root $Out), $json + "`n", (New-Object Text.UTF8Encoding($false)))
Write-Host "`nWrote $Out ($($maps.Count) maps, $($script:warnings.Count) warning(s))."
