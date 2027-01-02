# SPDX-License-Identifier: LGPL-3.0-only
# Builds and runs the standalone unit tests (tests\*.cpp + the Nexus-free sources they test).
# Usage: powershell -NoProfile -ExecutionPolicy Bypass -File tools\run_tests.ps1
# Output goes to build\tests\ (ignored by git). Exits non-zero if a test fails.
# -RequireSchemaCheck: a missing check-jsonschema fails the run instead of skipping its check (CI).
param([switch]$RequireSchemaCheck)
$ErrorActionPreference = "Stop"
$root = Split-Path -Parent $PSScriptRoot

$vswhere = "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe"
$vs = & $vswhere -latest -products * -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
if (-not $vs) { throw "Visual Studio C++ tools not found" }
$vcvars = Join-Path $vs "VC\Auxiliary\Build\vcvars64.bat"

$out = Join-Path $root "build\tests"
New-Item -ItemType Directory -Force -Path $out | Out-Null

# Every test file, plus the Nexus-free sources under test. Add new ones here.
$sources = @(
    "tests\TestMain.cpp", "tests\MacroTreeTests.cpp", "tests\ChatLineTests.cpp", "tests\SendPlanTests.cpp", "tests\ChatLookTests.cpp", "tests\HotkeyTests.cpp", "tests\FilterTests.cpp", "tests\PlaceholderTests.cpp", "tests\ExchangeTests.cpp", "tests\LinkSyncTests.cpp", "tests\TextSizeTests.cpp", "tests\ErrorReportTests.cpp", "tests\ReportFormTests.cpp", "tests\TrashTests.cpp", "tests\SearchTests.cpp", "tests\LocalizationTests.cpp", "tests\PathTextTests.cpp", "tests\GameKeysTests.cpp", "tests\GameBindsTests.cpp", "tests\MapCatalogTests.cpp", "tests\CooldownTests.cpp", "tests\ChatWaitTests.cpp", "tests\ExamplesTests.cpp", "tests\BackupsTests.cpp", "tests\QuickListsTests.cpp", "tests\AdvancedTests.cpp", "tests\FormatTests.cpp", "tests\EditorLayoutTests.cpp", "tests\WelcomeTests.cpp", "tests\WorkQueueTests.cpp", "tests\PerfTests.cpp", "tests\LiteDbTests.cpp", "tests\ChatShortsTests.cpp", "tests\PerfSampleTests.cpp", "tests\SetupCheckTests.cpp", "tests\HotkeyListTests.cpp", "tests\SettingsFileTests.cpp", "tests\ChecklistTests.cpp", "tests\SendLogTests.cpp", "tests\PieThemeTests.cpp", "tests\LabelTextTests.cpp", "tests\AlertTextTests.cpp", "tests\CursorSizeTests.cpp", "tests\RandomLineTests.cpp", "tests\CodePageTests.cpp", "tests\PasteRulesTests.cpp", "tests\ClipboardTests.cpp", "tests\CharLabTests.cpp", "tests\TextQueueTests.cpp", "tests\QuickWindowTests.cpp", "tests\OnScreenButtonsTests.cpp", "tests\ButtonBoxesTests.cpp", "tests\CustomColourTests.cpp", "tests\ButtonPickerTests.cpp", "tests\ChainTests.cpp", "tests\ScheduleTests.cpp", "tests\ScheduleChainTests.cpp", "tests\SoundTests.cpp", "tests\SoundPlayerTests.cpp", "tests\ScheduleBoxesTests.cpp", "tests\SeriesBoxesTests.cpp", "tests\ScheduledTests.cpp", "tests\SeriesTests.cpp", "tests\ChainStepsTests.cpp", "tests\LibraryOrderTests.cpp", "tests\PackTests.cpp", "tests\PackCheckTests.cpp", "tests\SchemaTests.cpp", "tests\ShareCodeTests.cpp", "tests\LicencesTests.cpp", "tests\ScreenshotModeTests.cpp", "tests\CharPickerTests.cpp", "tests\BoxSymbolsTests.cpp", "tests\PackFetchTests.cpp", "tests\PackLibraryTests.cpp", "tests\PackMarkTests.cpp", "tests\PackShareTests.cpp", "tests\PackUpdateTests.cpp", "tests\PackConnectTests.cpp", "tests\HttpTests.cpp",
    "src\MacroTree.cpp", "src\Schedule.cpp", "src\ScheduleChain.cpp", "src\Sound.cpp", "src\SoundPlayer.cpp", "src\ScheduleBoxes.cpp", "src\FolderColours.cpp", "src\CustomColour.cpp", "src\PieTheme.cpp", "src\LabelText.cpp", "src\AlertText.cpp", "src\ChatLine.cpp", "src\SendPlan.cpp", "src\ChatLook.cpp", "src\Hotkey.cpp", "src\Placeholders.cpp", "src\Exchange.cpp", "src\ShareCode.cpp", "src\LinkSync.cpp", "src\TextSize.cpp", "src\ErrorReport.cpp", "src\ReportForm.cpp", "src\Search.cpp", "src\Localization.cpp", "src\PathText.cpp", "src\GameKeys.cpp", "src\GameBinds.cpp", "src\MapCatalog.cpp", "src\Cooldown.cpp", "src\ChatWait.cpp", "src\Examples.cpp", "src\Backups.cpp", "src\QuickLists.cpp", "src\Advanced.cpp", "src\EditorLayout.cpp", "src\Welcome.cpp", "src\ReleaseNotes.cpp", "src\WorkQueue.cpp", "src\Perf.cpp", "src\LiteDb.cpp", "src\ChatShorts.cpp", "src\PerfSample.cpp", "src\SetupCheck.cpp", "src\HotkeyList.cpp", "src\SettingsFile.cpp", "src\Checklist.cpp", "src\SendLog.cpp", "src\CursorSize.cpp", "src\RandomLine.cpp", "src\CodePage.cpp", "src\PasteRules.cpp", "src\Clipboard.cpp", "src\CharLab.cpp", "src\TextQueue.cpp", "src\QuickWindow.cpp", "src\OnScreenButtons.cpp", "src\ButtonBoxes.cpp", "src\ButtonPicker.cpp", "src\ChainSteps.cpp", "src\LibraryOrder.cpp", "src\ScreenshotMode.cpp", "src\CharPicker.cpp", "src\CharTable.cpp", "src\BoxSymbols.cpp", "src\BoxSymbolTable.cpp", "src\PackFetch.cpp", "src\PackLibrary.cpp", "src\Sha256.cpp", "src\PackMark.cpp", "src\PackShare.cpp", "src\PackUpdate.cpp", "src\PackConnect.cpp", "src\Http.cpp",
    "tools\pack_check\PackCheck.cpp", "tools\pack_check\OfficialPacks.cpp"
) | ForEach-Object { "`"$(Join-Path $root $_)`"" }
$includes = "/I `"$root\src`" /I `"$root\tests`" /I `"$root\tools\pack_check`" /I `"$root\vendor\json\single_include`""
# /Z7 keeps debug info in the .obj files (compile-time PDBs fail inside Dropbox folders).
# /utf-8: test sources contain UTF-8 string literals.
# CHATMSG_UNIT_TESTS: compiles in what only local builds have (src/PerfSample.*, src/Checklist.*,
# src/ScreenshotMode.*, src/CharLab.*), to test it.
# The sources go in a response file: with every path in full, a long checkout path (a worktree)
# made the command line too long for cmd.
$rsp = Join-Path $out "sources.rsp"
Set-Content -Path $rsp -Value ($sources -join "`r`n") -Encoding Default
$cl = "cl /nologo /std:c++17 /utf-8 /EHsc /W3 /Z7 /MTd /DCHATMSG_UNIT_TESTS $includes `"@$rsp`" /Fo`"$out\\`" /Fe`"$out\UnitTests.exe`""

cmd /c "`"$vcvars`" >nul && $cl"
if ($LASTEXITCODE -ne 0) { throw "Test build failed" }

# From the repository root: the localization tests read localization\*.json.
Push-Location $root
try { & "$out\UnitTests.exe"; $code = $LASTEXITCODE } finally { Pop-Location }
if ($code -ne 0) { exit $code }

# The docs' UI-name checker, on a made-up sample (run it by hand for the real docs).
& powershell -NoProfile -ExecutionPolicy Bypass -File (Join-Path $PSScriptRoot "check_doc_places.ps1") -SelfTest
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }

# The meta pack scripts, on a made-up pack (its two results are checked by the schema check below).
& powershell -NoProfile -ExecutionPolicy Bypass -File (Join-Path $PSScriptRoot "meta_pack\Test-MetaPack.ps1")
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }

# localization\en.json and template.json must list exactly the texts in the code.
& powershell -NoProfile -ExecutionPolicy Bypass -File (Join-Path $PSScriptRoot "localization.ps1")
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }

# The samples, the packs and what the tests just wrote against docs\macros.schema.json. Last, so
# its "SKIPPED" (no check-jsonschema on this PC) is the last thing the run says.
$schemaArgs = @(); if ($RequireSchemaCheck) { $schemaArgs += "-Require" }
& powershell -NoProfile -ExecutionPolicy Bypass -File (Join-Path $PSScriptRoot "check_schema.ps1") @schemaArgs
exit $LASTEXITCODE
