# SPDX-License-Identifier: LGPL-3.0-only
# What the meta pack scripts share: paths, reading and writing their JSON files, and finding a name's
# official translation in what the GW2 API and the wiki answered (nothing here reads the network).
# Dot-source it after setting $root (the repository root).

# A full path as it is (a worktree reads the main checkout's private\), anything else below $root.
function Resolve-RepoPath([string]$Path) {
    if ([IO.Path]::IsPathRooted($Path)) { return $Path }
    return (Join-Path $root $Path)
}

function Read-JsonFile([string]$Path) {
    $full = Resolve-RepoPath $Path
    if (-not (Test-Path -LiteralPath $full -PathType Leaf)) {
        $hint = $(if ($full -like "*.facts.json") { " The facts are only on the owner's PC, in private/meta_pack_facts/. In a worktree, pass the full path of the main checkout's file." } else { "" })
        throw "Not found: $full.$hint"
    }
    return [IO.File]::ReadAllText($full, [Text.Encoding]::UTF8) | ConvertFrom-Json
}

function Write-JsonFile([string]$Path, $Value) {
    $json = ConvertTo-Json -InputObject $Value -Depth 20
    # PowerShell 5.1 writes ' < > & as \u0027 etc.: put them back (still valid JSON).
    $json = $json -replace '\\u0027', "'" -replace '\\u003c', '<' -replace '\\u003e', '>' -replace '\\u0026', '&'
    $full = Resolve-RepoPath $Path
    New-Item -ItemType Directory -Force -Path (Split-Path -Parent $full) | Out-Null
    [IO.File]::WriteAllText($full, $json + "`n", (New-Object Text.UTF8Encoding($false)))
}

# A property's value, or $null when the object doesn't have it (strict mode stops on those).
function Get-Field($Object, [string]$Name) {
    if ($null -ne $Object -and $Object.PSObject.Properties.Name -contains $Name) { return $Object.$Name }
    return $null
}

# A name read from outside, trimmed; $null when it can't be one (empty, too long, control characters).
# No-break spaces, curly apostrophes and the API's <br> become plain: a pack has none of them.
function Get-CleanName([string]$Name) {
    $t = ($Name -replace '<br>', ' ').Replace([char]0xA0, ' ').Replace([char]0x202F, ' ').Replace([char]0x2019, "'").Trim()
    if ($t.Length -eq 0 -or $t.Length -gt 200) { return $null }
    foreach ($ch in $t.ToCharArray()) { if ([char]::IsControl($ch)) { return $null } }
    return $t
}

# Without "(meta event)" or another bracket at the end, and without a final full stop.
function Get-PlainTitle([string]$Title) { return ($Title.Trim() -replace '\s*\([^()]*\)$', '').TrimEnd('.').Trim() }

# The events of v1/event_details.json, ready to look up: $Events is language -> its "events" object.
function New-EventIndex($Events) {
    $byName = @{}   # the plain English name in lower case -> event ids
    foreach ($e in $Events["en"].PSObject.Properties) {
        $key = (Get-PlainTitle ([string]$e.Value.name)).ToLowerInvariant()
        if (-not $byName.ContainsKey($key)) { $byName[$key] = New-Object System.Collections.Generic.List[string] }
        $byName[$key].Add($e.Name)
    }
    $names = @{}    # language -> event id -> name
    $mapOf = @{}
    foreach ($l in @("de", "fr", "es")) {
        $names[$l] = @{}
        foreach ($e in $Events[$l].PSObject.Properties) { $names[$l][$e.Name] = [string]$e.Value.name }
    }
    foreach ($e in $Events["en"].PSObject.Properties) { $mapOf[$e.Name] = [int]$e.Value.map_id }
    return @{ ByName = $byName; Names = $names; MapOf = $mapOf }
}

# An event's official names. Several events can share an English name: those on $MapIds come first,
# and a language in which they still differ has no name and a warning (never the first one found): the
# names that differ are in "candidates", for Merge-Names. A bracket at the end ("(Rank I)") is no difference.
function Find-EventNames([string]$English, $Index, [int[]]$MapIds) {
    $r = [pscustomobject]@{ de = $null; fr = $null; es = $null; source = $null; warning = $null; candidates = @{ de = @(); fr = @(); es = @() } }
    $key = (Get-PlainTitle $English.TrimStart('[')).ToLowerInvariant() # some wiki events are written "[Kill the ..."
    if (-not $Index.ByName.ContainsKey($key)) { return $r }
    $ids = @($Index.ByName[$key])
    $here = @($ids | Where-Object { $MapIds -contains $Index.MapOf[$_] })
    if ($here.Count) { $ids = $here }
    $differ = @()
    foreach ($l in @("de", "fr", "es")) {
        $found = @($ids | ForEach-Object { $Index.Names[$l][$_] } | Where-Object { $_ } | ForEach-Object { Get-CleanName ($_.Trim().TrimEnd('.')) } | Where-Object { $_ } | Select-Object -Unique)
        if ($found.Count -gt 1) {
            $plain = @($found | ForEach-Object { Get-PlainTitle $_ } | Where-Object { $_ } | Select-Object -Unique)
            if ($plain.Count -eq 1) { $found = $plain }
        }
        if ($found.Count -eq 1) { $r.$l = $found[0]; $r.source = "api event" }
        elseif ($found.Count -gt 1) { $differ += $l; $r.candidates[$l] = $found }
    }
    if ($differ.Count) { $r.warning = "Events called '$English' have different names in $($differ -join ', '): one is used only if the wiki names the same" }
    return $r
}

# What Find-EventNames found, with the gaps filled from the wiki's names ($null when it wasn't asked). Where
# the event list has several names, the wiki's counts only if it's one of them: players write those pages.
function Merge-Names($FromApi, $FromWiki) {
    $r = [pscustomobject]@{ de = $null; fr = $null; es = $null; source = $null }
    $from = @()
    foreach ($l in @("de", "fr", "es")) {
        $wiki = Get-Field $FromWiki $l
        $known = @($FromApi.candidates[$l])
        if ($FromApi.$l) { $r.$l = $FromApi.$l; $from += "api event" }
        elseif ($wiki -and ($known.Count -eq 0 -or $known -ccontains $wiki)) { $r.$l = $wiki; $from += "wiki" }
    }
    if ($from.Count) { $r.source = @($from | Select-Object -Unique) -join ", " }
    return $r
}

# Titles in groups for one wiki request each: at most 50 (its limit), and at most $MaxLength characters
# once they're in the address.
function Split-Titles([string[]]$Titles, [int]$MaxLength) {
    $group = @(); $length = 0
    foreach ($t in $Titles) {
        $add = [Uri]::EscapeDataString("|$t").Length
        if ($group.Count -and ($group.Count -ge 50 -or $length + $add -gt $MaxLength)) { ,$group; $group = @(); $length = 0 }
        $group += $t; $length += $add
    }
    if ($group.Count) { ,$group }
}

# The wiki's language links (action=query&prop=langlinks&redirects=1, formatversion=2) for the titles
# asked for: title -> { de, fr, es }. A redirect to a page with another name gives nothing: that page
# is about something else. Neither does a link to a part of a page ("Page#Part").
function Get-WikiNames($Answer, [string[]]$Titles) {
    $query = Get-Field $Answer "query"
    $to = New-Object "System.Collections.Generic.Dictionary[string,string]"
    foreach ($n in @(Get-Field $query "normalized") + @(Get-Field $query "redirects")) { if ($n) { $to[[string]$n.from] = [string]$n.to } }
    $pages = New-Object "System.Collections.Generic.Dictionary[string,object]"
    foreach ($p in @(Get-Field $query "pages")) { if ($p) { $pages[[string]$p.title] = $p } }
    $result = @{}
    foreach ($t in $Titles) {
        $r = [pscustomobject]@{ de = $null; fr = $null; es = $null }
        $result[$t] = $r
        $title = $t
        for ($i = 0; $i -lt 4 -and $to.ContainsKey($title); $i++) { $title = $to[$title] }
        if ((Get-PlainTitle $title) -ne (Get-PlainTitle ($t -replace '_', ' ')) -or -not $pages.ContainsKey($title)) { continue }
        foreach ($link in @(Get-Field $pages[$title] "langlinks")) {
            if (-not $link -or @("de", "fr", "es") -cnotcontains $link.lang -or ([string]$link.title).Contains("#")) { continue }
            $r.($link.lang) = Get-CleanName (Get-PlainTitle ([string]$link.title))
        }
    }
    return $result
}
