# PackCheck Implementation Plan (macro pack library, part 1, this repository)

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** `PackCheck.exe`, a small program that reads a submitted pack with the addon's own import
code, refuses or cleans it, and writes the file the library publishes.

**Architecture:** The rules are one function without file access (`PackCheck::Run`), so the unit
tests call it directly; `main.cpp` only reads and writes files. It links the addon's own sources, so
a pack that passes is a pack the addon imports. The packs repository builds it from a fixed commit
([the other plan](2026-12-25-macro-pack-library-repo.md)).

**Tech Stack:** C++17, MSVC, nlohmann json, the addon's Nexus-free sources, PowerShell.

**Spec:** `docs/design.md`, "Macro pack library", above all "The repository" and "What the check does".

## Global Constraints

- x64, C++17 (no C++20), builds with v143 and v145, runtime linked statically (`/MT`).
- No Nexus, ImGui or network code in `tools/pack_check/`.
- Messages are plain English literals, not `TR`: the program has no language files.
- Paths only through `PathText::Utf8` and `PathText::FromUtf8`.
- Limits: file 1 MB (1,048,576 bytes), 1,000 macros, 6 folder levels with the pack's own folder,
  chat line 199, recipient 29 (`ChatLine::kMaxChatLength`, `kMaxRecipientLength`).
- The submitted file is untrusted: nothing in it may crash the program or make it run for long.
- Branch `feature/pack-check`. No `CHANGELOG.md` entry and "Wiki: no change" for tasks 1 to 4
  (players see nothing). The PR body has the usual lines (audit, code review, saved files: none).
- Every new file starts with `SPDX-License-Identifier: LGPL-3.0-only`.

## Review Focus

1. **A small file that grows:** 1 MB of compact JSON becomes far bigger when written with
   indentation. The written pack over 1 MB is refused too (task 1).
2. **Checking twice gives another file:** publishing compares bytes, so cleaning a cleaned pack must
   change nothing. Tested on all 48 packs (task 2).
3. **A pack name the folder can't have:** empty, only spaces, or over 100 bytes in UTF-8 (30 Chinese
   characters are 90 bytes). Refused with the reason, never cut in silence (task 1).
4. **Accented or non-Latin pack names on a runner with another code page:** the name comes in a JSON
   file, never on the command line (task 3).
5. **A whole library sent instead of an export** (`"kind": "library"`): refused, and the message says
   how to export a folder (task 1).

## Decisions this plan adds to the design

- **Ids are left out** of the written pack instead of made new: the addon gives new ones on import
  anyway, and the same input then always gives the same file.
- **One folder at the top is renamed** to the pack's name; anything else at the top is wrapped into a
  new folder. Wrapping a single folder would only add a level.
- **PackCheck does what needs the addon's rules.** Text patterns for the reviewer (web addresses,
  account names, commands, broadcasts, notes), the 32 KB limit on names and `contents.md` are in the
  packs repository's scripts, where they can change without a new build here.
- **The `pack` credit field comes with part 2,** which adds it to the addon. Until then PackCheck takes
  it out like any field it doesn't know, without a point for the reviewer.

## Files

| File | What it does |
|---|---|
| `tools/pack_check/PackCheck.h/.cpp` | The rules: `Run`, `ToJson` |
| `tools/pack_check/OfficialPacks.h/.cpp` | What `tests/PackTests.cpp` checks today, for our own packs |
| `tools/pack_check/main.cpp` | Commands `check` and `official` |
| `tools/pack_check/build.ps1` | Builds `build\pack_check\PackCheck.exe` |
| `tests/PackCheckTests.cpp` | Tests for `PackCheck::Run` |
| `tests/PackTests.cpp` | Shrinks to calling `OfficialPacks::Check` |
| `tools/run_tests.ps1`, `tools/run_audit.ps1`, `tools/compile_commands.ps1`, `.github/workflows/build.yml` | Take the new files in |

---

### Task 1: Read a pack and refuse what can't be published

**Files:**
- Create: `tools/pack_check/PackCheck.h`, `tools/pack_check/PackCheck.cpp`, `tests/PackCheckTests.cpp`
- Modify: `tools/run_tests.ps1` (both files, include path `tools\pack_check`), `tests/TestMain.cpp`

**Interfaces:**
- Consumes: `Exchange::FromJsonText`, `Exchange::BuildPlan`, `SendPlan::Build`, `MacroTree::Tree`.
- Produces:

```cpp
namespace PackCheck
{
    constexpr size_t kMaxFileBytes = 1024 * 1024; // the file as sent, and the pack as written
    constexpr size_t kMaxMacros    = 1000;
    constexpr size_t kMaxErrors    = 50;          // then "...and N more."
    constexpr size_t kMaxPoints    = 500;         // the same

    struct Point { std::string Kind, Where, Text; }; // for the reviewer
    struct Result
    {
        std::vector<std::string> Errors;   // refused, in words for the submitter
        std::vector<std::string> Cleaned;  // what was taken out or renamed
        std::vector<Point>       Points;
        std::string              PackJson; // the pack to publish; empty when refused
        bool Ok() const { return Errors.empty(); }
    };
    // aName: the pack's name. aMaxFormat: the newest export format the released addon reads.
    Result Run(const std::string& aJson, const std::string& aName, int aMaxFormat);
}
```

- [ ] **Step 1: Write the failing tests** in `RunPackCheckTests()`. A helper
  `std::string Export(const std::function<void(MacroTree::Tree&)>&)` builds a tree and returns
  `Exchange::ExportPickedText` with everything picked. `Refused(r, "part")` is true when `!r.Ok()`,
  `r.PackJson.empty()` and one error holds that part.

```cpp
CHECK(Run(good, "Test pack", 2).Ok());                               // one folder, one macro "/s hi"
CHECK(Refused(Run("nonsense", "Test pack", 2), "isn't valid JSON"));
CHECK(Refused(Run("{\"a\":1}", "Test pack", 2), "isn't a Chat Messages export"));
CHECK(Refused(Run(library, "Test pack", 2), "whole library"));       // Tree::ToJson("library")
CHECK(Refused(Run(std::string(kMaxFileBytes + 1, ' '), "Test pack", 2), "over 1 MB"));
CHECK(Refused(Run(compactButBigWhenWritten, "Test pack", 2), "over 1 MB"));
CHECK(Refused(Run(empty, "Test pack", 2), "nothing to import"));
CHECK(Refused(Run(scheduled, "Test pack", 2), "newer version of the addon")); // format 3
CHECK(Run(scheduled, "Test pack", 3).Ok());
CHECK(Refused(Run(format99, "Test pack", 3), "newer version of the addon"));
CHECK(Refused(Run(macros1001, "Test pack", 2), "1,000 macros"));
CHECK(Refused(Run(deep7, "Test pack", 2), "nested"));                // the import's own warning
CHECK(Refused(Run(line200, "Test pack", 2), "too long for chat"));
CHECK(Refused(Run(unknownChannel, "Test pack", 2), "channel"));
CHECK(Refused(Run(usesTxt, "Test pack", 2), "{txt}"));               // and {json}
CHECK(Refused(Run(whisperTo("Some Name"), "Test pack", 2), "whisper"));
CHECK(Run(whisperTo("{map}"), "Test pack", 2).Ok());                 // a placeholder is fine
CHECK(Run(whisperTo(""), "Test pack", 2).Ok());                      // the player fills it in
CHECK(Refused(Run(onlyEmptyLines, "Test pack", 2), "nothing to send"));
CHECK(Refused(Run(good, "  ", 2), "name"));
CHECK(Refused(Run(good, std::string(101, 'a'), 2), "100 bytes"));
CHECK(Run(sixtyBadLines, "Test pack", 2).Errors.size() == kMaxErrors + 1);
```

- [ ] **Step 2: Run** `powershell -NoProfile -ExecutionPolicy Bypass -File tools\run_tests.ps1`.
  Expected: "Test build failed" (`PackCheck.h` isn't there).
- [ ] **Step 3: Implement `Run`** in this order, stopping after the first group that found something:
  1. The name (`Tree::CleanName(aName) == aName`, not empty) and the size.
  2. `Exchange::FromJsonText`: its `Error`, every one of its `Warnings`, `FromNewerVersion()`, and
     `"kind": "library"`.
  3. Per macro, with its path ("Folder > Chain > Macro, line 2"): unknown channel, removed
     placeholders, a written-out whisper name (`!WhisperTo.empty() && !Placeholders::HasPlaceholders`).
     Then `SendPlan::Build(lines, true, {}, 65001)` on a copy whose empty recipients are "X": code
     page 65001 is UTF-8, so nothing is missing from it and what's left is length, control
     characters and empty macros.
  4. The macro count, the format it will be written in (`Exchange::ExportJson(...)["format"]`)
     against `aMaxFormat`, and the written size.
  Walk the tree without recursion deeper than the 6 levels the reader allows.
- [ ] **Step 4: Run the tests.** Expected: 0 failures.
- [ ] **Step 5: Commit** "Add the pack check's refusals".

### Task 2: Clean it, give it its shape, and list what a reviewer should see

**Files:** Modify `tools/pack_check/PackCheck.cpp`, `tests/PackCheckTests.cpp`

**Interfaces:**
- Produces: `Result::PackJson` (2-space JSON and a final line break), `Cleaned`, and `Points` of the
  kinds `"characters"`, `"advanced"` and `"recipient"`.

- [ ] **Step 1: Write the failing tests.**

```cpp
// Shape: one folder per section, named like the pack.
CHECK(TopNames(Run(oneFolder("Raids"), "My raids", 2)) == names{"My raids"});
CHECK(Has(Run(oneFolder("Raids"), "My raids", 2).Cleaned, "renamed"));
CHECK(Run(oneFolder("My raids"), "My raids", 2).Cleaned.empty());
CHECK(TopNames(Run(twoFolders, "My raids", 2)) == names{"My raids"});     // wrapped
CHECK(TopNames(Run(looseMacro, "My raids", 2)) == names{"My raids"});
CHECK(ChainTopNames(Run(looseChain, "My raids", 2)) == names{"My raids"}); // a chain alone is wrapped
CHECK(ChainTopNames(Run(folderAndChains, "My raids", 2)) == names{"My raids"}); // in both sections
CHECK(Refused(Run(sixLevelsTwoTops, "My raids", 2), "nested"));           // wrapping makes it 7
// Cleaning: none of these words is in the written pack.
for (const char* key : {"\"id\"", "\"hotkey\"", "\"favourite\"", "\"expanded\"", "\"saved_by\"",
                        "\"link_file\"", "\"from_the_future\"", "\"no-such-colour\""})
    CHECK(Run(everything, "My raids", 2).PackJson.find(key) == std::string::npos);
CHECK(Has(Run(everything, "My raids", 2).Cleaned, "1 hotkey"));
// Kept: notes, filters, a known colour, "random_line", "cooldown_sec", a schedule (format 3).
// Points
CHECK(PointAt(Run(star, "My raids", 2), "characters", "My raids > Hello, line 1"));   // ★
CHECK(PointAt(Run(cooldown, "My raids", 2), "advanced", "My raids > Hello"));
CHECK(PointAt(Run(whisperTo(""), "My raids", 2), "recipient", "My raids > Hello, line 1"));
// Checking twice changes nothing: here, and for every file in packs\.
const Result once = Run(everything, "My raids", 2);
CHECK(Run(once.PackJson, "My raids", 2).PackJson == once.PackJson);
CHECK(Run(once.PackJson, "My raids", 2).Cleaned.empty());
```

- [ ] **Step 2: Run the tests.** Expected: these fail, task 1's pass.
- [ ] **Step 3: Implement.** On the package's tree: clear `Hotkey`, `Favourite`, every `Extra`
  (nodes, lines, schedules) and an unknown `Colour`, counting each kind. Rename or wrap per section
  (wrapping one section: the way `WrapTop` in `src/Exchange.cpp` does it; check `FolderHeight`
  first). Then `ExportJson` of each section's top items, and take `saved_by`, `id` and `expanded` out
  of the JSON. A schedule of an unknown kind is refused, not cleaned. Characters:
  `CodePage::Missing(message, 1252)`, with `PasteRules::Sort` saying whether the addon pastes them or
  refuses the line on a Western PC.
- [ ] **Step 4: Run the tests.** Expected: 0 failures.
- [ ] **Step 5: Commit** "Clean submitted packs and list what to review".

### Task 3: The program, its build and CI

**Files:**
- Create: `tools/pack_check/main.cpp`, `tools/pack_check/build.ps1`
- Modify: `.github/workflows/build.yml`, `tools/run_audit.ps1`, `tools/compile_commands.ps1`

**Interfaces:**
- Produces, for the packs repository:
  - `powershell -NoProfile -ExecutionPolicy Bypass -File tools\pack_check\build.ps1` writes
    `build\pack_check\PackCheck.exe`. It needs only the submodule `vendor/json`.
  - `PackCheck.exe check <request.json> <out folder>`. The request is
    `{"pack": "<path>", "name": "<name>", "max_format": 2}`. It writes `result.json`
    (`{"ok", "errors": [], "cleaned": [], "points": [{"kind", "where", "text"}]}`) and, when it
    passes, `pack.json`. Exit code **0** passed, **1** refused, **2** couldn't run (no result to trust).

- [ ] **Step 1: Write `build.ps1`** after the pattern of `tools/run_tests.ps1` (vswhere, vcvars64, a
  response file) with `/std:c++17 /utf-8 /EHsc /W3 /O2 /MT /sdl /GS /guard:cf`, without
  `CHATMSG_UNIT_TESTS`. Sources: the two new `.cpp` and `Exchange`, `MacroTree`, `ChatLine`,
  `SendPlan`, `Placeholders`, `Advanced`, `PasteRules`, `CodePage`, `Schedule`, `FolderColours`,
  `Hotkey`, `Cooldown`, `Localization`, `PathText`, `ShareCode`, `ChatShorts`, `LiteDb` from `src\`
  (add what the linker still asks for).
- [ ] **Step 2: Write `main.cpp`.** Everything inside one `try`; an exception is exit code 2. Reads at
  most `kMaxFileBytes + 1` bytes of the pack.
- [ ] **Step 3: Add `build.ps1 -Test`**, which after building runs the program and fails unless:
  - `packs/en/end-of-dragons.json` with the name "End of Dragons" gives exit code 0 and a `pack.json`;
  - the same with the name "Équipe 团队" gives 0, and `pack.json` has that name in UTF-8;
  - a file holding `{}` gives 1, and no `pack.json`;
  - a request naming a missing file gives 2.
- [ ] **Step 4: Run** `tools\pack_check\build.ps1 -Test`. Expected: "PackCheck: 4 of 4 as expected".
- [ ] **Step 5: CI and the audit.** In `build.yml`, Debug job, after "Unit tests": a step running
  `build.ps1 -Test`. `run_audit.ps1`: `tools\pack_check` joins `src` in `$dirs`.
  `compile_commands.ps1`: entries for its `.cpp` files with the test flags.
  Run `py -m check_jsonschema --builtin-schema vendor.github-workflows .github/workflows/build.yml`
  (expected: ok) and `tools\run_audit.ps1 -Changed -Tests` (expected: no findings).
- [ ] **Step 6: Commit** "Build PackCheck and run it in CI".

### Task 4: The checks for our own packs, usable by the packs repository

**Files:**
- Create: `tools/pack_check/OfficialPacks.h`, `tools/pack_check/OfficialPacks.cpp`
- Modify: `tests/PackTests.cpp`, `tools/run_tests.ps1`, `tools/pack_check/build.ps1`, `tools/pack_check/main.cpp`

**Interfaces:**
- Produces:

```cpp
namespace OfficialPacks
{
    struct File { std::filesystem::path Path; std::string Pack, Lang; }; // "heart-of-thorns", "de"
    // Every rule tests/PackTests.cpp had. Each problem starts with the file's path. Empty: all fine.
    std::vector<std::string> Check(const std::vector<File>& aFiles);
}
```

  - `PackCheck.exe official <packs folder>`: takes every `<id>/pack.json` whose `info.json` has
    `"official": true`; the language is `info.json`'s, and the pack is the id without `-<lang>`
    (English: the whole id). Prints the problems. Exit code 0, 1 or 2 as above, and 2 when it finds
    no official pack at all.

- [ ] **Step 1: Write the failing test** in `PackTests.cpp`: `RunPackTests` collects the files of
  `packs/<lang>/` (its file-name checks stay there), then `CHECK(OfficialPacks::Check(files).empty())`
  and, on copies changed in `build\tests\official\`, one problem naming the file for each of: a first
  step in squad chat, a note taken out, a German pack without " (DE)", a German pack with one chain
  fewer, a line over 199, and two packs with the same folder name.
- [ ] **Step 2: Run the tests.** Expected: the test build fails (no `OfficialPacks.h`).
- [ ] **Step 3: Move the rules** from `PackTests.cpp` into `Check`, a problem text for every `CHECK`.
  No rule is dropped: every `CHECK` in `git show main:tests/PackTests.cpp` has its line.
- [ ] **Step 4: Run the tests and `build.ps1 -Test`** (now also: `official` on a folder with one good
  pack gives 0, on an empty folder 2). Expected: 0 failures, 6 of 6.
- [ ] **Step 5: The docs.** `.claude/rules/chain-packs.md`: the four new files, and `tools/pack_check/**`
  in its `paths:`. `docs/security-review.md`: `tools/pack_check/` in the scope, and the submitted file
  as an untrusted input (it runs in the packs repository's workflow with a read-only token).
- [ ] **Step 6: Commit** "Check our own packs with PackCheck too", push, open the PR. Then as
  `CLAUDE.md` says: wait for CI, ask about the code review (medium: not the input path) and audit.

**After the merge:** the merge commit on `main` is the first pin. Put it into the packs repository's
`scripts/pack_check_pin.json` (task 1 of the other plan).

---

### Task 5: Move our 48 packs out (a second PR, only once the library's website shows them)

**Files:**
- Delete: `packs/`
- Create: `tests/samples/official/en/heart-of-thorns.json`, `tests/samples/official/de/heart-of-thorns_de.json`
- Modify: `tests/PackTests.cpp`, `tests/ShareCodeTests.cpp`, `tools/check_schema.ps1`,
  `tools/pack_check/build.ps1`, `tools/meta_pack/README.md`, `.claude/rules/chain-packs.md`,
  `.claude/rules/library.md`, `CLAUDE.md` (the `chain-packs.md` line), `docs/design.md`,
  `docs/in-game-tests.md` (session AS), `docs/wiki/Chain-Packs.md`, `docs/wiki/Import-and-Export.md`,
  `docs/nexus-library-listing.md` and its HTML copy if their text changes, `CHANGELOG.md`

**Interfaces:**
- Consumes: the website's address and pack ids from the packs repository
  (`https://marthisdil.github.io/GW2_Chat_Messages_Macro_Packs/`).

- [ ] **Step 1: Check the library first.** Its `packs.json` lists 48 packs with `"official": true`, and
  a downloaded one imports in the addon that's released. If not, stop here.
- [ ] **Step 2: Point the tests at the two samples** (copies of today's files) and delete `packs/`.
  Run `git grep -n -E "packs[/\\]" -- ":!docs/todo.md" ":!CHANGELOG.md"`: every line left is about the
  packs repository or history.
- [ ] **Step 3: `Build-MetaPack.ps1` needs no change** (`-Out` takes any path); its README says to write
  into the packs repository's clone and to run that repository's `scripts/import_official.py`.
- [ ] **Step 4: The wiki.** `Chain-Packs` keeps its table of what's in each pack and links to the website
  instead of the 48 files. **Publish it straight after the merge:** the old links stop working then.
- [ ] **Step 5: Run the tests and `build.ps1 -Test`.** Expected: 0 failures.
- [ ] **Step 6: Commit** "Move the chain packs to the pack library", push, open the PR.
