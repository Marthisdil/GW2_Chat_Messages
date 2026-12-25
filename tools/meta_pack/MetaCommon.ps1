# SPDX-License-Identifier: LGPL-3.0-only
# What the meta pack scripts share: paths, and reading and writing their JSON files.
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
    [IO.File]::WriteAllText((Resolve-RepoPath $Path), $json + "`n", (New-Object Text.UTF8Encoding($false)))
}

# A property's value, or $null when the object doesn't have it (strict mode stops on those).
function Get-Field($Object, [string]$Name) {
    if ($null -ne $Object -and $Object.PSObject.Properties.Name -contains $Name) { return $Object.$Name }
    return $null
}
