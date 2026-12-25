# SPDX-License-Identifier: LGPL-3.0-only
# Reads the facts for a meta chain pack (docs/todo.md, section 1a, item b) from the Guild Wars 2
# Wiki's api.php and the GW2 API, and writes them as one JSON facts file for Build-MetaPack.ps1.
# Kept and extended in place for future packs; never rewritten from scratch (owner, 2026-12-19).
#
# Usage (from the repository root):
#   powershell -NoProfile -ExecutionPolicy Bypass -File tools/meta_pack/Get-MetaFacts.ps1 -Source tools/meta_pack/src/en/heart-of-thorns.json -Out private/meta_pack_facts/heart-of-thorns.facts.json
#   ... -NamesOnly   reads only the official names again, into the stored -Out (nothing else in it changes)
#   ... -Compare     writes the new facts into the cache folder and lists what differs from the stored
#                    -Out, which stays as it is (exit code 2 when something differs)
#
# What it does (README.md next to this file has more):
# - the schedule from the wiki's Widget:Event_timer/data.json (minutes from 00:00 UTC): a map's
#   "timer" (the whole entry) or its "timers" (a list of { timer, segments }: only those segments,
#   for the world bosses, which share one entry across many maps); a map with neither has no
#   schedule (most zone metas have no fixed times);
# - each meta page's revision id and event names; each listed NPC's location;
# - every waypoint of each map from the GW2 API (name, id, chat_link, position), its chat code
#   computed from the id, and the wiki sub-area page that lists it with the same id;
# - the waypoint nearest to each listed area (by GW2 API positions: a guess, flagged as one);
# - "names": the official German, French and Spanish names of the maps, areas, waypoints, events, pages,
#   NPCs and the source's own "names" (GW2 API first, then the wiki's language links). A name that isn't
#   found is null, and stays English in a translated pack (docs/design.md).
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
    [int]$DelayMs = 700,                       # between wiki requests, to be polite
    [switch]$NamesOnly,
    [switch]$Compare,
    [string]$WikiApi = "https://wiki.guildwars2.com/api.php" # another one only on this PC, to test a refusal
)
$ErrorActionPreference = "Stop"
Set-StrictMode -Version 2.0

$ToolVersion = "1.0"
$UserAgent   = "GW2ChatMessages-MetaPackTool/$ToolVersion (+https://github.com/Marthisdil/GW2_Chat_Messages; builds chat macro packs from wiki facts)"
$Gw2Api      = "https://api.guildwars2.com/v2"
$MaxBytes    = 2MB      # one response
$MaxWikitext = 400000   # characters of one page's wikitext
$root        = Split-Path -Parent (Split-Path -Parent $PSScriptRoot)

. (Join-Path $PSScriptRoot "MetaCommon.ps1")

if ($WikiApi -cne "https://wiki.guildwars2.com/api.php" -and $WikiApi -notmatch '^http://localhost:\d{1,5}/') { Write-Host "PROBLEM: '$WikiApi' isn't the wiki's address" -ForegroundColor Red; exit 1 }
if ($NamesOnly -and $Compare) { Write-Host "PROBLEM: -NamesOnly or -Compare, not both" -ForegroundColor Red; exit 1 }
$src = Read-JsonFile $Source
if (Get-Field $src "language") { Write-Host "PROBLEM: $Source is a translation: the facts are read from the English source, in tools/meta_pack/src/en/" -ForegroundColor Red; exit 1 }
$own = "$($src.pack).facts.json"; $given = Split-Path -Leaf $Out
if ($given -ne $own) { Write-Host "PROBLEM: the facts of $Source go into $own, not $given" -ForegroundColor Red; exit 1 }
$stored = $null
if ($NamesOnly -or $Compare) { $stored = Read-JsonFile $Out }

[Net.ServicePointManager]::DefaultConnectionLimit = 6 # .NET's own limit is 2 per address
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

# Several GW2 API addresses, six at a time (never the wiki): address -> its JSON, or $null when it failed.
function Get-ManyJson([string[]]$Urls) {
    Add-Type -AssemblyName System.Net.Http
    $client = New-Object Net.Http.HttpClient
    $client.Timeout = [TimeSpan]::FromSeconds(60)
    $client.MaxResponseContentBufferSize = $MaxBytes
    $client.DefaultRequestHeaders.TryAddWithoutValidation("User-Agent", $UserAgent) | Out-Null
    $result = @{}
    try {
        for ($i = 0; $i -lt $Urls.Count; $i += 6) {
            $tasks = [ordered]@{}
            foreach ($u in $Urls[$i..([Math]::Min($i + 5, $Urls.Count - 1))]) { $tasks[$u] = $client.GetByteArrayAsync($u) }
            foreach ($u in $tasks.Keys) {
                try { $result[$u] = [Text.Encoding]::UTF8.GetString($tasks[$u].GetAwaiter().GetResult()) | ConvertFrom-Json }
                catch { $result[$u] = $null }
            }
        }
    } finally { $client.Dispose() }
    return $result
}

# One wiki request at a time on this PC, also when several packs are read at once, with a pause before
# each. A refusal ends the run: the facts are only written at the very end.
$wikiGate = New-Object Threading.Mutex($false, "Local\GW2ChatMessagesMetaPackWiki")
function Get-WikiJson([string]$Url) {
    $answer = $null; $refused = $null
    try { $wikiGate.WaitOne() | Out-Null } catch [Threading.AbandonedMutexException] { } # another run was stopped: it's ours now
    try { Start-Sleep -Milliseconds $DelayMs; $answer = Get-Json $Url }
    catch {
        $refused = $_.Exception.Message
        if ($_.Exception -is [Net.WebException] -and $_.Exception.Response) { $refused = "$([int]$_.Exception.Response.StatusCode) $($_.Exception.Response.StatusCode)" }
    }
    finally { $wikiGate.ReleaseMutex() }
    if ($refused) {
        Write-Host "PROBLEM: The wiki refused the request ($refused): nothing was written. Try again later." -ForegroundColor Red
        exit 1
    }
    return $answer
}

function Get-WikiPage([string]$Title) {
    $u = "$WikiApi`?action=parse&format=json&formatversion=2&redirects=1&prop=wikitext%7Crevid&page=" + [Uri]::EscapeDataString($Title)
    $j = Get-WikiJson $u
    if ($j.PSObject.Properties.Name -contains "error") { return $null }
    $w = [string]$j.parse.wikitext
    if ($w.Length -gt $MaxWikitext) { throw "Wikitext too long ($($w.Length)): $Title" }
    $p = [pscustomobject]@{ requested = $Title; title = [string]$j.parse.title; revid = [int64]$j.parse.revid; wikitext = $w }
    $safe = ($p.title -replace '[^A-Za-z0-9 _().,''-]', '_')
    [IO.File]::WriteAllText((Join-Path $cacheDir "$safe.wikitext.txt"), $w, (New-Object Text.UTF8Encoding($false)))
    return $p
}

function Get-WikiRaw([string]$Title) {
    $u = "$WikiApi`?action=query&format=json&formatversion=2&prop=revisions&rvprop=content%7Cids&rvslots=main&titles=" + [Uri]::EscapeDataString($Title)
    $j = Get-WikiJson $u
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

# The address of a map's floor data (its areas and waypoints).
function Get-DirectFloorUrl($Info) { return "$Gw2Api/continents/$($Info.continent_id)/floors/$($Info.default_floor)/regions/$($Info.region_id)/maps/$($Info.id)" }
function Find-MapFloorUrl($Info) {
    $id = [int]$Info.id
    $url = Get-DirectFloorUrl $Info
    try { Get-Json $url | Out-Null; return $url } catch { }
    # The API's region_id is sometimes wrong (Mount Maelstrom), and its default_floor sometimes
    # lacks the map (Path of Fire): try the same region on the map's other floors, then look through the regions of the default floor, then of the
    # map's other floors.
    $others = @(@($Info.floors) | Where-Object { $_ -ne $Info.default_floor })
    if ($others.Count) {
        $byFloor = Get-ManyJson @($others | ForEach-Object { "$Gw2Api/continents/$($Info.continent_id)/floors/$_/regions/$($Info.region_id)/maps/$id" })
        foreach ($fl in $others) {
            $url = "$Gw2Api/continents/$($Info.continent_id)/floors/$fl/regions/$($Info.region_id)/maps/$id"
            if ($byFloor[$url]) { Warn "Map $($Info.name): the GW2 API says floor $($Info.default_floor), the floor data has it on floor $fl"; return $url }
        }
    }
    foreach ($fl in @($Info.default_floor) + @($Info.floors)) {
        $floorBase = "$Gw2Api/continents/$($Info.continent_id)/floors/$fl/regions"
        try { $regions = @(Get-Json $floorBase) } catch { continue }
        $regions = @($regions | ForEach-Object { $_ })
        $lists = Get-ManyJson @($regions | ForEach-Object { "$floorBase/$_/maps" })
        foreach ($rid in $regions) {
            if (@($lists["$floorBase/$rid/maps"] | ForEach-Object { $_ }) -contains $id) {
                Warn "Map $($Info.name): the GW2 API says region $($Info.region_id) on floor $($Info.default_floor), the floor data has it in region $rid of floor $fl"
                return "$floorBase/$rid/maps/$id"
            }
        }
    }
    throw "Map $id isn't in any region of its floors"
}

# v1/event_details.json in the four languages, kept in the cache folder for a day (1.4 MB each).
function Get-EventIndex {
    $events = @{}
    foreach ($l in @("en", "de", "fr", "es")) {
        $file = Join-Path $cacheDir "event_details_$l.json"
        if (-not (Test-Path -LiteralPath $file) -or (Get-Item -LiteralPath $file).LastWriteTimeUtc -lt [DateTime]::UtcNow.AddHours(-24)) {
            [IO.File]::WriteAllText($file, (Get-Text "https://api.guildwars2.com/v1/event_details.json?lang=$l"), (New-Object Text.UTF8Encoding($false)))
        }
        $events[$l] = ([IO.File]::ReadAllText($file, [Text.Encoding]::UTF8) | ConvertFrom-Json).events
    }
    return New-EventIndex $events
}

# The official names of everything the facts name: a list of { kind, map, en, de, fr, es, source }.
function Get-OfficialNames($Maps, $Extra) {
    Write-Host "Reading the official names..."
    $list = New-Object System.Collections.Generic.List[object]
    $seen = @{}
    function Add-Name([string]$Kind, $MapName, [string]$English, $Found, $From) {
        $key = "$Kind|$MapName|$English"
        if ($seen.ContainsKey($key)) { return }
        $seen[$key] = $true
        $list.Add([pscustomobject]@{ kind = $Kind; map = $MapName; en = $English; de = $Found.de; fr = $Found.fr; es = $Found.es; source = $From })
    }
    $mapIds = @($Maps | ForEach-Object { [int]$_.map_id })
    $langs = @("de", "fr", "es")
    $infos = @{}
    foreach ($x in @(Get-Json "$Gw2Api/maps?ids=$(@($mapIds | Select-Object -Unique) -join ',')")) { foreach ($y in $x) { $infos[[int]$y.id] = $y } }
    $direct = Get-ManyJson @($infos.Values | ForEach-Object { $u = Get-DirectFloorUrl $_; $langs | ForEach-Object { "$u`?lang=$_" } })
    foreach ($m in $Maps) {
        $info = $infos[[int]$m.map_id]
        if (-not $info) { throw "The GW2 API has no map $($m.map_id)" }
        $url = Get-DirectFloorUrl $info
        $floors = @{}
        foreach ($l in $langs) { $floors[$l] = $direct["$url`?lang=$l"] }
        if (@($langs | Where-Object { -not $floors[$_] }).Count) {
            $url = Find-MapFloorUrl $info
            foreach ($l in $langs) { $floors[$l] = Get-Json "$url`?lang=$l" }
        }
        $found = @{}; foreach ($l in $floors.Keys) { $found[$l] = Get-CleanName ([string]$floors[$l].name) }
        Add-Name "map" $null $m.name $found "api"
        foreach ($part in @(@("sector", "sectors"), @("waypoint", "points_of_interest"))) {
            foreach ($x in @($m.($part[0] + "s"))) {
                if (-not $x) { continue }
                $found = @{}
                foreach ($l in $floors.Keys) { $found[$l] = Get-CleanName ([string](Get-Field (Get-Field $floors[$l].($part[1]) ([string]$x.id)) "name")) }
                Add-Name $part[0] $m.name $x.name $found "api"
            }
        }
    }

    # Events, pages, NPCs and the source's own names: the event list first, then the wiki.
    $index = Get-EventIndex
    $wanted = @()
    foreach ($m in $Maps) {
        foreach ($p in @($m.pages)) {
            if (-not $p) { continue }
            $wanted += ,@("page", [string]$p.title)
            foreach ($e in @($p.events)) { if ($e) { $wanted += ,@("event", [string]$e) } }
        }
        foreach ($n in @($m.npcs)) { if ($n) { $wanted += ,@("extra", [string]$n.name) } }
    }
    foreach ($n in @($Extra)) { if ($n) { $wanted += ,@("extra", [string]$n) } }
    $fromApi = @{}; $ask = New-Object System.Collections.Generic.List[string]
    foreach ($x in $wanted) {
        if ($fromApi.ContainsKey($x[1])) { continue }
        $f = Find-EventNames $x[1] $index $mapIds
        if ($f.warning) { Warn $f.warning }
        $fromApi[$x[1]] = $f
        # A title with one of these can't be a page (and | would ask for two).
        if (-not ($f.de -and $f.fr -and $f.es) -and $x[1] -notmatch '[|#<>\[\]{}]' -and $x[1].Length -le 200) { $ask.Add($x[1]) }
    }
    $fromWiki = @{}
    # The wiki refused addresses over about 2000 characters (403, seen 2026-12-24).
    foreach ($titles in @(Split-Titles $ask.ToArray() 1700)) {
        $answer = Get-WikiJson ("$WikiApi`?action=query&format=json&formatversion=2&redirects=1&prop=langlinks&lllimit=max&titles=" + [Uri]::EscapeDataString($titles -join "|"))
        if ((Get-Field $answer "error") -or (Get-Field $answer "continue")) { throw "The wiki's answer to $($titles.Count) titles is an error or incomplete: nothing was written." }
        $got = Get-WikiNames $answer $titles
        foreach ($t in $got.Keys) { $fromWiki[$t] = $got[$t] }
    }
    foreach ($x in $wanted) {
        $found = Merge-Names $fromApi[$x[1]] $fromWiki[$x[1]]
        Add-Name $x[0] $null $x[1] $found $found.source
    }
    return ,$list.ToArray()
}

function Write-NamesSummary($Names) {
    foreach ($l in @("de", "fr", "es")) { Write-Host "Names in $l`: $(@($Names | Where-Object { $_.$l }).Count) of $($Names.Count)" }
    foreach ($n in $Names) {
        $none = @(@("de", "fr", "es") | Where-Object { -not $n.$_ })
        if ($none.Count) { Write-Host "  no $($none -join ', '): $($n.kind) '$($n.en)'" }
    }
}

# --- Read the facts --------------------------------------------------------------------------
$cacheDir = Resolve-RepoPath $Cache
New-Item -ItemType Directory -Force -Path $cacheDir | Out-Null

if ($NamesOnly) {
    $names = Get-OfficialNames @($stored.maps) (Get-Field $src "names")
    $stored | Add-Member -Force names $names
    $stored | Add-Member -Force names_read_utc ((Get-Date).ToUniversalTime().ToString("yyyy-MM-dd HH:mm 'UTC'"))
    Write-JsonFile $Out $stored
    Write-NamesSummary $names
    Write-Host "Wrote the names into $Out."
    exit 0
}

Write-Host "Reading the wiki's event timer data..."
$timerRaw = Get-WikiRaw "Widget:Event_timer/data.json"
$timer = $timerRaw.content | ConvertFrom-Json

$maps = @()
$allCodes = New-Object "System.Collections.Generic.Dictionary[string,string]" # code -> "map: waypoint" (codes are case-sensitive)
foreach ($m in $src.maps) {
    Write-Host "Map $($m.map_id) ($($m.key))..."
    $info = Get-Json "$Gw2Api/maps/$($m.map_id)"
    $floor = Get-Json (Find-MapFloorUrl $info)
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

if ($script:problems.Count) {
    Write-Host "`n$($script:problems.Count) problem(s): the facts file was NOT written." -ForegroundColor Red
    exit 1
}

# -Compare doesn't look at the names: reading them would only risk a refusal that loses the result.
$names = $(if ($Compare) { @() } else { Get-OfficialNames $maps (Get-Field $src "names") })

$facts = [pscustomobject]@{
    tool = "tools/meta_pack/Get-MetaFacts.ps1"; tool_version = $ToolVersion
    read_utc = (Get-Date).ToUniversalTime().ToString("yyyy-MM-dd HH:mm 'UTC'")
    source = $Source
    credit = "Facts from the Guild Wars 2 Wiki (wiki.guildwars2.com, GNU FDL 1.3) and the GW2 API; no wiki text copied."
    timer_data = [pscustomobject]@{ title = $timerRaw.title; revid = $timerRaw.revid }
    maps = $maps
    names = $names
    names_read_utc = (Get-Date).ToUniversalTime().ToString("yyyy-MM-dd HH:mm 'UTC'")
    warnings = @($script:warnings)
}
$target = $(if ($Compare) { Join-Path $cacheDir (Split-Path -Leaf $Out) } else { Resolve-RepoPath $Out })
New-Item -ItemType Directory -Force -Path (Split-Path -Parent $target) | Out-Null
Write-JsonFile $target $facts
if (-not $Compare) { Write-NamesSummary $names }
Write-Host "`nWrote $target ($($maps.Count) maps, $($script:warnings.Count) warning(s))."
if ($Compare) {
    Write-Host "What differs from ${Out}:"
    & (Join-Path $PSScriptRoot "Compare-MetaFacts.ps1") -Old $Out -New $target
    exit $LASTEXITCODE
}
