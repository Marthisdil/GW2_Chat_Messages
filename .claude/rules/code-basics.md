---
paths:
  - "src/**"
  - "tests/**"
  - "tools/{run_tests,build_stamp,set_version,compile_commands}.ps1"
  - "/*.vcxproj"
  - "/*.sln"
---

# Code basics

- `src/entry.cpp`: `GetAddonDef`, `AddonLoad`/`AddonUnload`, render/options/keybind callbacks.
  The addon `Signature` is `0x523CBA0E`. Never change it.
- `src/Version.h`: the version (`YYYY.MM.DD.HHMM`, numbers only, date and time both UTC) and,
  apart from it, the channel (`Dev|Beta|Rel`), written by
  `tools\set_version.ps1`; never edit it by hand. The `.rc` uses it for the DLL's version info.
- `src/BuildStamp.*`: the build stamp (git short SHA, `+changes` for uncommitted edits, UTC build
  time), from `BuildStampGen.h`, which `tools\build_stamp.ps1` writes into `build\obj\<config>\gen\`
  before every build (a pre-build step in the `.vcxproj`; never committed). Shown in the Nexus log,
  the options page, error reports and the DLL's Properties (Comments). Only `BuildStamp.cpp` and the
  `.rc` include the generated header.
- `src/HostInfo.*`: the Nexus version (the file version of the DLL holding Nexus' API, read on
  the writer thread) and the system (Windows, or Wine/Proton and its host, from ntdll at load),
  for the error report's and the test report's first lines. `FormatVersion` is inline and tested
  in `tests/ChecklistTests.cpp`.
- `src/Globals.h`: `g_Api`, the addon name, the version constants (from `Version.h`),
  and `LogF`.
- `tests/`: `TestMain.cpp` runs every `Run*Tests()`, and `TestCheck.h` has `CHECK`. Add new test
  files and their sources to `tools/run_tests.ps1`.
- `src/WorkQueue.*`: one background thread running jobs in order; a job with a key replaces
  the waiting one with that key; exceptions are caught and counted; `Flush` waits; `Stop`
  drains. Before `Start` a job runs at once. No Nexus or ImGui dependency. Tested by
  `tests/WorkQueueTests.cpp`.
- `src/PathText.*`: paths to and from UTF-8 without throwing (a bad sequence becomes U+FFFD).
  Never call `path::u8string()`, `path::string()` or `fs::u8path()`: use `PathText::Utf8` and
  `PathText::FromUtf8`. No Nexus, ImGui or windows.h dependency. Tested by
  `tests/PathTextTests.cpp`.
- `vendor/`: submodules `nexus`, `mumble`, `imgui` (tag v1.80) and `json` (nlohmann v3.11.3,
  shallow). Include json as `<nlohmann/json.hpp>`.
- `GW2_Chat_Messages.sln` / `.vcxproj`: VS project (v143, x64 only). Add new files to the
  `.vcxproj`.
- Addon data lives in `<GW2>\addons\GW2_Chat_Messages\`. Nexus does not create this folder.
