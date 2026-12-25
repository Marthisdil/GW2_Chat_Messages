# SPDX-License-Identifier: LGPL-3.0-only
# Checks docs\macros.schema.json (the format of macros.json and exports) with check-jsonschema:
#  - the schema itself is valid;
#  - these pass: tests\samples\macros_format*.json, tests\samples\schema\good\*.json, the packs
#    (packs\<language>\*.json, each folder there is), build\tests\meta_pack\*.json (written by the meta pack scripts' tests)
#    and build\tests\schema\*.json (written by the unit tests);
#  - every file in tests\samples\schema\bad\ fails, with one error, at the path in its own
#    "must_fail_at" field (a field the schema doesn't know, so allowed).
# Usage: powershell -NoProfile -ExecutionPolicy Bypass -File tools\check_schema.ps1 [-Require]
# run_tests.ps1 runs it last. Needs Python with check-jsonschema (py -m pip install
# check-jsonschema). Without it the check is skipped and says so, or fails with -Require (CI).
param([switch]$Require)
$ErrorActionPreference = "Stop"
$root = Split-Path -Parent $PSScriptRoot

# "py" is the usual one on a PC, "python" on a CI runner. The first that has the module.
$python = $null
foreach ($name in @("py", "python"))
{
    if (-not (Get-Command $name -CommandType Application -ErrorAction SilentlyContinue)) { continue }
    & $name -c "import importlib.util, sys; sys.exit(0 if importlib.util.find_spec('check_jsonschema') else 3)"
    if ($LASTEXITCODE -eq 0) { $python = $name; break }
}
if (-not $python)
{
    $why = "check-jsonschema isn't installed (py -m pip install check-jsonschema)"
    if ($Require) { Write-Host "FAIL schema check: $why"; exit 1 }
    Write-Host "SKIPPED schema check: $why. docs\macros.schema.json was NOT checked against the samples."
    exit 0
}

Push-Location $root
try
{
    $schema = "docs\macros.schema.json"
    & $python -m check_jsonschema --quiet --check-metaschema $schema
    if ($LASTEXITCODE -ne 0) { Write-Host "FAIL schema check: $schema isn't a valid schema"; exit 1 }

    # Every pattern must find something: a moved folder must not turn the check into nothing.
    $good = @()
    $packs = @("packs\en\*.json") + @(Get-ChildItem "packs" -Directory | Where-Object { $_.Name -ne "en" } | ForEach-Object { "packs\$($_.Name)\*.json" })
    foreach ($pattern in @("tests\samples\macros_format*.json", "tests\samples\schema\good\*.json") + $packs + @("build\tests\meta_pack\*.json", "build\tests\schema\*.json"))
    {
        $found = @(Get-ChildItem $pattern -File -ErrorAction SilentlyContinue)
        if ($found.Count -eq 0) { Write-Host "FAIL schema check: no files match $pattern (run tools\run_tests.ps1 for build\)"; exit 1 }
        $good += $found | ForEach-Object { $_.FullName }
    }
    & $python -m check_jsonschema --quiet --schemafile $schema @good
    if ($LASTEXITCODE -ne 0)
    {
        & $python -m check_jsonschema --schemafile $schema @good # again, with the reasons
        Write-Host "FAIL schema check: a file that should pass doesn't"
        exit 1
    }

    $bad = @(Get-ChildItem "tests\samples\schema\bad\*.json" -File)
    if ($bad.Count -eq 0) { Write-Host "FAIL schema check: no bad samples"; exit 1 }
    $badPaths = $bad | ForEach-Object { $_.FullName }
    $report = (& $python -m check_jsonschema -o json --schemafile $schema @badPaths) -join "`n" | ConvertFrom-Json
    $failures = 0
    foreach ($file in $bad)
    {
        $want = (Get-Content $file.FullName -Raw -Encoding UTF8 | ConvertFrom-Json).must_fail_at
        $got = @($report.errors | Where-Object { $_.filename -and (Split-Path -Leaf $_.filename) -eq $file.Name } | ForEach-Object { $_.path })
        if (-not $want -or $got.Count -ne 1 -or $got[0] -cne $want)
        {
            Write-Host "FAIL $($file.Name): should fail once, at '$want'; failed at: '$($got -join "', '")'"
            $failures++
        }
    }
    if ($failures) { Write-Host "FAIL schema check: $failures bad sample(s) not refused as they should be"; exit 1 }
    Write-Host "Schema: $($good.Count) files pass, $($bad.Count) bad samples refused"
}
finally { Pop-Location }
exit 0
