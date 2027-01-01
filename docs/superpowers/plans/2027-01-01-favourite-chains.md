# Favourite Chains and Scheduled Macros: Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Chains, schedule chains and scheduled macros can be favourites and be pinned to the quick menu, and steps, stages and scheduled macros no longer fill **Recently sent**.

**Architecture:** The favourite mark (`Node::Favourite`) and the pinned list (`Tree::Pinned`) stay as they are. One new function in `MacroTree` says what may have the mark, and reading, moving, ticking, pinning and the menus all ask it.
`QuickLists` walks all four trees. `Ui.cpp` draws the rows with the functions that draw them lower in the menu, so clicks keep their rules.

**Tech Stack:** C++17, MSVC, nlohmann json, Dear ImGui 1.80, Nexus API 6.

**Spec:** `docs/design.md`, "Favourite chains and scheduled macros" (approved by the owner 2027-01-01, with "be sure to include the screenshots/clips as needed").

**Branch:** `feature/pin-chains`, from `main` at `45783b5`. One pull request.

## Decisions the design leaves open

1. **The pin icon of a chain's row is faded as its row is:** when its current step can't be sent here, also while another step could.
2. **The settings' list** shows an event item's folders with its section ("Meta formups  (Chains > Meta trains)"), since the name alone doesn't say what it is.
3. **The screenshot mode's library doesn't change.** A new favourite there would change every picture of the quick menu. The new picture's script pins its items itself.
4. **A new sample file,** `tests/samples/macros_favourites.json`, instead of a change to `macros_format4.json`, which shows what that version saved.

## Global Constraints

- x64, C++17, builds with v143 and v145. ImGui stays 1.80. Nothing in `vendor/` is edited.
- The input path's files aren't touched. A chain's row sends only through `SendMacro`, a scheduled item's row only opens its box through `OpenBox`. The press must begin on the row (SEC-071). Enter never sends a chain or opens a box. A right-click never sends.
- Saved files: **additive**, no `kFormatVersion` change.
- 10 favourites in all (`kMaxFavourites` == `kMaxPinned`). Pinned means favourite.
- The mark is never in a copy, an export, a share code or an import.
- Not behind Advanced options. Everything works the same with the box off and on.
- Frame rate: the favourites and recent lists are worked out again only after a change of `s_TreeGen`, the map, the game mode, the recent ids or their number, and at most `kCacheRefreshSec` later. Nothing runs while the menu is closed.
- Every text goes through `T`, `TX` or `TR`, in all four languages. Sizes go through `Px()` or are measured.
- "The tests" are `tools\run_tests.ps1`, exit code 0. "The build" is the local Release build in `CLAUDE.md`, in this worktree, without new warnings.
- `docs/todo.md` isn't edited here (Sonnet session).

## Review Focus

1. **A hand-edited `macros.json`** with `"favourite": true` on a step, a stage or a folder in Chains, Scheduled or Schedule Chains, and its id in `"pinned"`: dropped without a word, never listed (task 1).
2. **Ten favourites are marked, one of them a chain,** and an eleventh is ticked anywhere: refused with the reason; the count is over all four trees (task 2).
3. **A pinned scheduled macro is dragged into a chain:** mark and pin both go, and the question says so, also when its schedule isn't set (task 1 for the tree, task 3 for the question).
4. **The pinned chain is deleted or emptied while the menu is open:** the row goes or turns grey at the next frame, and no pointer into the old tree is used (task 3: the cache is keyed on `s_TreeGen`).
5. **`settings.json` from before** has steps' ids in `"recently_sent"`: they're skipped, and ordinary macros behind them still fill the list (task 2).

---

### Task 1: What can be a favourite

**Files:** Modify `src/MacroTree.h`, `src/MacroTree.cpp`, `docs/macros.schema.json`. Create `tests/samples/macros_favourites.json`. Test `tests/ChainTests.cpp`, `tests/ScheduledTests.cpp`, `tests/SeriesTests.cpp`, `tests/ExchangeTests.cpp`, `tests/QuickListsTests.cpp`; `tools/check_schema.ps1` if it lists its samples by name.

**Interfaces (produces):**
```cpp
// MacroTree.h
bool CanBeFavourite(ESection aSection, const Node& aNode); // by the kind: for a node that isn't in a tree yet
bool CanBeFavourite(const Node& aNode);                    // in a tree; false for the four top nodes
```
Library: every folder and macro. Chains: `IsChain()`. Scheduled: `IsMacro()`. Schedule Chains: `IsSeries()`.

- [ ] **Step 1: Write the failing tests.**
  - `ChainTests`: a chain with the mark and a pin survives `ToJson`/`FromJson`, a move into a folder of chains, and the bin (restored: `Favourite`, not `IsPinned`). `"favourite": true` on a folder of chains and on a step is dropped (`TestParserRules` has both). `MakeChainFromFolder` of a favourite folder gives a chain without the mark.
  - `ScheduledTests`: `Clean` now only forbids the mark on a folder there. `TestMoves`: `ready` keeps `Favourite` and `IsPinned` going in, and back out; then into a chain both are false. `TestCopies`: copies and duplicates of a favourite have no mark. `TestHostile`: "Loaded" is a favourite and pinned, "Takes Examples" isn't; `CountFavourites(t) == 1`.
  - `SeriesTests`: `Clean` allows the mark on `IsSeries()` only. "Bad start" keeps it, "First" and the folder don't. A favourite scheduled macro moved into a series loses mark and pin.
  - `ExchangeTests`: the export and the share code of a favourite chain and schedule chain don't contain `favourite`, and importing them gives `!Favourite`. A file made by hand with the mark on a chain imports without it.
  - `QuickListsTests`: `macros_favourites.json` is read without a warning and written back with the same `"pinned"`.
- [ ] **Step 2: Run the tests.** Expected: the new checks fail.
- [ ] **Step 3: Implement.** The three `node->Favourite = false` in the parser become one `if (!CanBeFavourite(Section, *node)) node->Favourite = false;`. `StripForScheduled` no longer clears the mark. `Tree::Move` unpins when `!CanBeFavourite(*moving)` instead of outside the library. Schema: the texts of `favourite`, `pinned` and `scheduledMacro`.
- [ ] **Step 4: Run the tests.** Expected: pass, the schema check too.
- [ ] **Step 5: Commit** `Let chains and scheduled macros be favourites`.

### Task 2: The quick menu's lists

**Files:** Modify `src/QuickLists.h`, `src/QuickLists.cpp`. Test `tests/QuickListsTests.cpp`.

**Interfaces:** consumes `CanBeFavourite`. Signatures don't change: `CountFavourites` and `Build` cover all four trees, and `Lists::Recent` has library macros only.

- [ ] **Step 1: Write the failing tests.** `TestEventItems`: a library with a favourite macro, chain, schedule chain and scheduled macro: `CountFavourites == 4`; order without pins library, Chains, Schedule Chains, Scheduled; with the scheduled macro and then the chain pinned, those two come first in that order; a chain is `Active` when any step is, an empty one is listed and not `Active`; with 10 marked over the four trees `CanAddFavourite` is false. `TestRecentLibraryOnly`: recent ids of a step, a stage, a scheduled macro and three library macros, asked for three: the three library macros.
- [ ] **Step 2: Run the tests.** Expected: the new checks fail.
- [ ] **Step 3: Implement** by walking `Root()`, `Chains()`, `ScheduleChains()`, `Scheduled()` in that order.
- [ ] **Step 4: Run the tests.** Expected: pass.
- [ ] **Step 5: Commit** `List event items in Favourites, only library macros as recent`.

### Task 3: The windows

**Files:** Modify `src/Ui.cpp`, `localization/*.json`.

- [ ] **Step 1: Sending.** In `SendMacro`, `s_Recent.Sent` and `SaveRecent` only when `SectionOf(aMacro) == ESection::Library`.
- [ ] **Step 2: Setting it.** `SetFavourite`, `SetPinned`, `DrawPinContext` and the library's right-click menu ask `CanBeFavourite`. `DrawFavouriteRow` leaves the on-screen button's box out for a scheduled macro and a schedule chain. It's drawn in `DrawChainDetails` (in place of `DrawScreenButtonBox`), in `DrawSeriesDetails` above the colour row, and in a scheduled macro's editor above the grey line.
- [ ] **Step 3: The rows.** `DrawMenuChain` and `DrawMenuScheduledItem` call `DrawPinContext` right after their tooltip, before any return. `DrawMenuChain` draws a chain without macros as a greyed `"%s: %s"` with `T("No macros yet")`. `DrawQuickLists` picks the row by kind, and its `label` no longer knows steps or scheduled macros.
- [ ] **Step 4: The cache.** `const QuickLists::Lists& MenuListsOf(const Here&)`, keyed as in Global Constraints; `DrawQuickLists` and the "nothing to list" check of `DrawQuickMenu` use it.
- [ ] **Step 5: The question before a move.** `LosesOnMove` and `MoveLossLines`: no favourite line for a move into Scheduled; "It's no longer a favourite." for one from Scheduled into a chain or a schedule chain. The closing grey line only when something is lost.
- [ ] **Step 6: Texts.** "In Scheduled: no hotkey, cooldown or on-screen button."; "Scheduled macros have no hotkeys."; the **Favourite** tooltip names chains and scheduled macros; the Duplicate tooltip in Scheduled says the copy isn't a favourite; the settings' list uses `FoldersAbove` for event items. Comments that say "never favourites" go. `tools\localization.ps1 -Write`, then translate in `de`, `fr`, `es` and `pt-br`.
- [ ] **Step 7: The build and the tests.** Expected: no new warnings, exit code 0.
- [ ] **Step 8: Commit** `Show favourite chains and scheduled macros in the quick menu`.

### Task 4: Pictures and clips

**Files:** Create `tools/doc_pictures/scripts/quick-menu-pinned-chains.txt`. Modify `docs/images/*`, `docs/screenshots.md`, `docs/videos.md` if a clip changes.

- [ ] **Step 1: The new picture** `quick-menu-pinned-chains.png` (next free id): the quick menu window with a pinned macro, chain, schedule chain and scheduled macro and one favourite that isn't pinned. `expect` the chain's "2/4" and the schedule chain's start time.
- [ ] **Step 2: Find what else changed.** Run every script with the new DLL and compare each result with `docs/images/`. Look at each one that differs. Take over the ones that show a changed screen: at least `chain-details`, `schedule-chain-page`, the scheduled macro's editor, and the question before the move to Scheduled.
- [ ] **Step 3: The clips,** by the same comparison: each `clip-*` script whose screens changed is made again and looked at, and stays under 3 MB. Say whether the overview would mislead. A new clip isn't needed: a still picture shows it (`docs/videos.md`, "When a feature needs a clip").
- [ ] **Step 4:** `tools\update_screenshots.ps1`, the rows in `docs/screenshots.md`.
- [ ] **Step 5: Commit** `Take the pictures for favourite chains`.

### Task 5: Documents, and the pull request

**Files:** `docs/wiki/` (Sending-Macros, Chained-Macros, Scheduled-Macros, Schedule-Chains, The-Macro-Library, Editing-Macros, Quick-Start-Guide), `docs/in-game-tests.md`, `CHANGELOG.md`, `docs/design.md` (As built; the older sections it replaces point to it), `.claude/rules/library.md`, `.claude/rules/ui.md`.

- [ ] **Step 1: The wiki.** Every sentence that says these are never favourites, or that a step is in **Recently sent**.
- [ ] **Step 2: In-game checks.** New ones from AL10 on: a pinned chain sends its current step and stays on it; a pinned schedule chain and scheduled macro open their box and send nothing; Recently sent stays free of steps; moves and the question; the limit over all sections. AP, AU and AY checks that say otherwise are rewritten, and a passed one is moved back as a re-test.
- [ ] **Step 3:** Changelog, design, rule files.
- [ ] **Step 4: The build and the tests** again. Ask the owner about the code review and the audit. Then push and open the pull request with the lines `CLAUDE.md` asks for.
