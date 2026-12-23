# Lists UI names in the docs that the addon no longer has: tabs, headings and bold control names in
# docs\in-game-tests.md, docs\screenshots.md, docs\wiki\*.md and README.md that match no text in
# localization\en.json, and tabs or settings headings that src\Ui.cpp doesn't draw.
#
# Run it by hand after moving or renaming a control:
#   powershell -NoProfile -ExecutionPolicy Bypass -File tools\check_doc_places.ps1
# A hit is something to look at, not always a mistake: a check's own macro names and other programs'
# buttons are bold too. -Path checks other files. -SelfTest checks the script against a made-up
# sample (run_tests.ps1 runs that one).
param(
    [string[]]$Path,
    [switch]$SelfTest
)
$ErrorActionPreference = "Stop"
$root = Split-Path -Parent $PSScriptRoot

# Other programs' names, and words the docs bold for emphasis.
$others = @(
    "Options", "Keybinds", "Game Keybinds", "Control Options", "Save Bindings", "Chat", "Squad Broadcast",
    "Nexus", "Quick Access", "Log", "Details", "Ctrl+V", "Ctrl+F", "pass", "fail", "skipped", "question", "Needed", "Captured", "Before", "Can wait", "Done"
)

# "Text###id" -> "Text"; "< Prev", "Next >", "[TAG]" and a trailing ":", "?" or "..." are dropped
# on both sides.
function Get-PlainName([string]$s) {
    $s = $s -replace '###.*$', '' -replace '\s+', ' '
    $s = $s.Trim() -replace '^(< |\[)', '' -replace '( >|\])$', ''
    return ($s -replace '(\.\.\.|[:?.,!])+$', '').Trim()
}

# Known names: every text, a regex for those with %-codes, and the tabs and headings Ui.cpp draws.
function Get-Known([string[]]$texts, [string]$ui) {
    $names = @{}
    $patterns = @()
    foreach ($t in $texts) {
        foreach ($line in ($t -split "`n")) {
            $n = Get-PlainName $line
            if (-not $n) { continue }
            # "Cooldown: %s" also names "Cooldown", and a text that quotes "Only active..." names it.
            if ($n -match '^([^:%(]{3,}?)(:| \()') { $names[$matches[1]] = $true }
            foreach ($q in [regex]::Matches($line, '"([^"%]{3,60})"')) { $names[(Get-PlainName $q.Groups[1].Value)] = $true }
            if ($n -match '%') {
                $re = [regex]::Escape(($n -replace '%%', '%')) -replace '%(zu|u|d|s|\.\d+f)', '.+'
                if (($re -replace '\.\+', '').Length -ge 4) { $patterns += "^$re$" }
            }
            else { $names[$n] = $true }
        }
    }
    $tabs = @{}
    foreach ($m in [regex]::Matches($ui, 'TX?\("([^"#]+)###chatmsg_tab_')) { $tabs[$m.Groups[1].Value] = $true }
    $headings = @{}
    foreach ($m in [regex]::Matches($ui, 'SettingsHeading\(T\("([^"]+)"\)')) { $headings[$m.Groups[1].Value] = $true }
    return @{ Names = $names; Patterns = $patterns; Tabs = $tabs; Headings = $headings }
}

function Test-Known($known, [string]$name) {
    if ($known.Names.ContainsKey($name) -or $others -contains $name) { return $true }
    foreach ($p in $known.Patterns) { if ($name -match $p) { return $true } }
    return $false
}

# Returns "line: kind 'name'" for each name in $text that isn't known.
function Find-Unknown($known, [string]$text) {
    # One space for a line break inside a paragraph, so a name split over two lines still reads as
    # one. The length stays, so a match's offset still gives its line.
    $flat = $text -replace "`r", " " -replace "(?<!\n)\n(?!\s*(\n|[-*|#]\s|\d+\. ))", " "
    $hits = @()
    $add = {
        param($m, $kind, $name)
        $line = ($text.Substring(0, $m.Index) -split "`n").Count
        $script:found += "${line}: $kind '$name'"
    }
    $script:found = @()
    foreach ($m in [regex]::Matches($flat, '\*\*([^*`<>]{2,80}?)\*\*')) {
        $raw = $m.Groups[1].Value
        # A check's title ("A1. Loading.") or a sentence in bold isn't a control's name.
        if ($raw -match '^[A-Z]{1,2}\d+[a-z]?\.' -or $raw -match '[^.]\.$') { continue }
        # "**General** tab" is judged as a tab below.
        if ($flat.Substring($m.Index + $m.Length) -match '^\s+tab\b') { continue }
        # Bold opening a paragraph, a list item or a table cell is prose's own heading.
        $from = [Math]::Max(0, $m.Index - 12)
        if ($flat.Substring(0, $m.Index).Substring($from) -match '(^|\n|\| )\s*([-*] |\d+\. )?$') { continue }
        # A path: "**Import and export** > **Import...**" or "**New > Folder**".
        foreach ($part in ($raw -split ' > ')) {
            $n = Get-PlainName $part
            if ($n -and $n -cmatch '^[A-Z]' -and -not (Test-Known $known $n)) { & $add $m "bold" $n }
        }
    }
    # "General tab", "the **Library** tab", "Settings > Look and language tab".
    foreach ($m in [regex]::Matches($flat, '(\*{1,2})?\b([A-Z][a-z]+(?: and [a-z]+)?)(\*{1,2})? tab\b')) {
        $n = $m.Groups[2].Value
        if (-not $known.Tabs.ContainsKey($n) -and $n -notin @("The", "This", "Each", "That", "Its", "Every", "One", "Which")) {
            & $add $m "tab" $n
        }
    }
    # "*Map list* section", "*Sending macros* heading".
    foreach ($m in [regex]::Matches($flat, '(?<!\*)\*([A-Z][^*]{1,60})\*(?!\*)\s+(section|part|heading)\b')) {
        $n = Get-PlainName $m.Groups[1].Value
        if (-not $known.Headings.ContainsKey($n) -and -not (Test-Known $known $n)) { & $add $m "heading" $n }
    }
    return $script:found
}

if ($SelfTest) {
    $ui = 'SettingsTab(T("General###chatmsg_tab_general")) SettingsTab(T("Look and language###chatmsg_tab_text")) SettingsHeading(T("Map list"));'
    $texts = @("General###chatmsg_tab_general", "Look and language###chatmsg_tab_text", "Map list", "Send now",
        "Import...", "Recipient:", "Chains (%zu)", "< Prev",
        "Untick ""Only active..."" first.")
    $good = "**Prose heading** here.`n**A1. Loading.** Click **Send now** on the **General** tab, then **Import... > Send`nnow** and the *Map list*`nsection. **Chains (2)** and **Recipient** are there.`n- Look and language tab. Press **Prev** and **Only active**."
    $bad = "Press **Send it** on the Text tab.`nThe *Sounds* section."
    $known = Get-Known $texts $ui
    $g = @(Find-Unknown $known $good)
    $b = @(Find-Unknown $known $bad)
    $want = @("1: bold 'Send it'", "1: tab 'Text'", "2: heading 'Sounds'")
    if ($g.Count -ne 0) { Write-Host "check_doc_places self-test: false hits: $($g -join '; ')"; exit 1 }
    if (($b -join "|") -ne ($want -join "|")) { Write-Host "check_doc_places self-test: got: $($b -join '; ')"; exit 1 }
    Write-Host "check_doc_places self-test passed"
    exit 0
}

$utf8 = [Text.Encoding]::UTF8
# Each text is its own key. Not ConvertFrom-Json: it refuses keys that differ only in case.
$texts = @([regex]::Matches([IO.File]::ReadAllText((Join-Path $root "localization\en.json"), $utf8),
        '(?m)^\s*"((?:[^"\\]|\\.)*)": "') | ForEach-Object { [regex]::Unescape($_.Groups[1].Value) })
$known = Get-Known $texts ([IO.File]::ReadAllText((Join-Path $root "src\Ui.cpp"), $utf8))
if (-not $Path) {
    $Path = @((Join-Path $root "docs\in-game-tests.md"), (Join-Path $root "docs\screenshots.md"), (Join-Path $root "README.md")) +
        @(Get-ChildItem (Join-Path $root "docs\wiki\*.md") | ForEach-Object FullName)
}
$total = 0
foreach ($file in $Path) {
    $full = (Resolve-Path $file).Path
    foreach ($hit in @(Find-Unknown $known ([IO.File]::ReadAllText($full, $utf8)))) {
        Write-Host "$($full.Replace("$root\", '')):$hit"
        $total++
    }
}
Write-Host "$total name(s) to look at."
exit 0
