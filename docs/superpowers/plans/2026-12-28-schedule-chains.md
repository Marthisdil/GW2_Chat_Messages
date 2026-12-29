# Schedule Chains Implementation Plan (todo section 1, item e; was 1g)

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** One event made of stages, each with a message, a timer and a count, followed by one box on the screen.

**Architecture:** `ScheduleChain` holds the timing rules and the saved form of a stage and a start time. `MacroTree` gets a fourth
tree for schedule chains, and one function that says whose message a stage sends. `ScheduleBoxes` runs a chain's box
beside the single ones, with the same states and press rules. `Ui.cpp` draws, and only a click sends.

**Tech Stack:** C++17, MSVC, nlohmann json, Dear ImGui 1.80, Nexus API 6.

**Spec:** `docs/design.md`, "Schedule chains" (approved by the owner 2026-12-28), with "Scheduled macros" and "Chained macros", which it builds on.

**Three pull requests**, all on Opus:

| PR | Branch | Tasks | Players see | A release right after it |
|---|---|---|---|---|
| 1 | `feature/schedule-chains-core` | 1 to 5 | Nothing: rules, the tree, the saved format, exports | Allowed |
| 2 | `feature/schedule-chains-library` | 6 to 8 | The **Schedule Chains** folder, the chain's and the stages' pages, moving, import | **Not allowed** (no box yet) |
| 3 | `feature/schedule-chains-boxes` | 9 to 12 | The box, **Go to stage**, the quick menu, the log, the wiki | After "Before the release" below |

PR 1 changes nothing in `Ui.cpp` (at most a `case` in a `switch` over `ESection`), so it can go while other sessions work there. A release after it is
harmless: it would import a schedule chain without showing it, but no version that can make one is out yet. Before PR 2's and PR 3's first edit of `Ui.cpp`: `git
fetch`, start from `origin/main`, look at the open pull requests, and ask the owner who goes first if another one has `Ui.cpp` work.

**In-game checks to run before PR 3 (Claude's recommendation; the owner decides).** Scheduled macros and chains are released, but 63 of
their checks are open (AU 18, AV 26, AP 17, AQ 2). PR 3 builds on the same box code, so a fault there would be found late and in two
places. Run at least the 16 marked [P1] first: AU6, AU10, AV1 to AV10, AV16, AV18, AP3 and AQ20. PRs 1 and 2 don't have to wait.

## Global Constraints

- x64, C++17, builds with v143 and v145. ImGui stays 1.80. No new submodule or library.
- Every post is sent by the player's own click, through `SendMacro` from `ApplyBoxAct`. Nothing in `ScheduleChain`, `MacroTree` or `ScheduleBoxes` can send.
- `Sender`, `SendPlan`, `Hotkeys`, `Placeholders`, `ChatLine`, `PasteRules`, `Clipboard` and `TextInput` aren't touched. No message is stopped, no key pressed.
- Limits: 20 stages; every 1 to 1440 minutes; 1 to 99 times; with a start time at most 1410 minutes from the first turn to the last.
- Saved: `"schedule_chains"` in `macros.json` and exports (**breaking**, format 4, no upgrade step), `"schedule_chain_boxes"` in `settings.json` (**additive**).
- Not behind Advanced options. Everything works the same with the box off and on.
- The present tests of `Schedule`, `ScheduleBoxes`, `ScheduledTests` and `ChainTests` pass unchanged, except the ones that use format 4 as "a newer version's" (they use 5) and the one that says the newest format is 3.
- Every text goes through `T`, `TX` or `TR`; `tools\localization.ps1 -Write`, then German, French and Spanish in the same PR.
- Frame rate: no walk of the library per frame; each open box once a second; texts rebuilt only when they change.
- New files start with `SPDX-License-Identifier: LGPL-3.0-only` and go into the `.vcxproj`, `tools/run_tests.ps1`, `tests/TestMain.cpp`,
  `tools/pack_check/build.ps1` (what `MacroTree` needs), and `chains-scheduled.md` in `.claude/rules/` (entry and `paths:`).
- "The tests" are `$env:CL="/MP8"` and `tools\run_tests.ps1`; exit code 0. Throwaway programs only under this checkout's `build\`.
- In-game session letters **AY**, picture ids **#170 to #179**. `docs/todo.md` isn't edited here.

## Review Focus

What the design implies but doesn't say, most likely first. Each has a test in the task named.

1. **The PC sleeps through several turns and a change of stage.** The box lands on the turn a running PC would be on, with one missed entry per
   stage, and never offers a turn that's over (task 9).
2. **A send is held for chat while the player picks another stage, edits the timer or cancels.** The held send must not go out for what's gone, and one that
   had already started counts for nothing in the new run (tasks 9 and 10).
3. **A stage is added at the end while the last turn waits its 30 minutes.** The run goes on: the new stage's first turn comes at its time, or at once
   if that has passed (task 9).
4. **A stage without any text**, made with **Add a stage** and forgotten. The chain's page says so. In the box its **Send** is refused as for any empty macro, and
   the turn stays (tasks 7 and 10).
5. **The box is opened after the last turn, within its 30 minutes.** Start sends the last stage's message and the event is done; it isn't moved to tomorrow (tasks 1 and 9).

## Decisions this plan adds to the design

Small ones, Claude's calls. PR 1 writes them into `docs/design.md`.

- **A start time that can't be read** is written back as `"start": {"kind": "unset"}`, because leaving it out would mean "no start time" the next time.
  A stage's timer that can't be read is left out, which means "not set".
- **A new stage** starts with the timer and count of the stage before it, and a first one with every 15 minutes, 4 times. The tick is off.
- **A scheduled macro with a limit** ("every 10 minutes, at most 6 times") brings both numbers when it's moved or copied in. One without a limit brings the minutes, with 4 times.
- **In code** a schedule chain is a *series* (`Node::Series`, `ESection::ScheduleChains`), so it can't be mixed up with `Node::Chain`. Players never see that word.

## Files

| File | What it does | PR |
|---|---|---|
| `src/ScheduleChain.*`, `tests/ScheduleChainTests.cpp` | A stage and a start time: limits, JSON, turns, joining late, times, words | 1 |
| `src/MacroTree.*`, `tests/SeriesTests.cpp` | The fourth tree, format 4, `MessageOf`, the tick's rules | 1 |
| `src/Exchange.*`, `tools/pack_check/PackCheck.cpp` | Exports, share codes, the import plan | 1 |
| `src/{Advanced,Search,LibraryOrder,SetupCheck,ButtonPicker}.*` | The fourth tree, and `MessageOf` instead of a stage's own lines | 1 |
| `docs/macros.schema.json`, `tests/samples/` | Format 4 | 1 |
| `src/ScheduleBoxes.*`, `tests/SeriesBoxesTests.cpp` | A chain's box: turns, Go to stage, edits, restart, texts | 3 |
| `src/Ui.cpp` | The library side; then the box | 2, 3 |
| `src/ScreenshotMode.cpp`, `tools/doc_pictures/scripts/` | The sample chain and the pictures | 3 |

---

# Pull request 1: the rules and the saved form

### Task 1: Stages, the start time and the turns

**Files:** Create `src/ScheduleChain.h/.cpp`, `tests/ScheduleChainTests.cpp`.

**Interfaces, produces:**

```cpp
namespace ScheduleChain
{
    constexpr const char *kStartField = "start", *kStageField = "stage", *kSameField = "same_message";
    constexpr size_t kMaxStages = 20;
    constexpr int kDefaultEvery = 15, kDefaultTimes = 4, kMaxSpanMin = 23 * 60 + 30, kLastTurnSec = 30 * 60;

    struct Stage { bool Set = false; int EveryMin = kDefaultEvery; int Times = kDefaultTimes; std::shared_ptr<const nlohmann::json> Extra; };
    enum class EStart : uint8_t { None, At, NotSet, Unknown }; // no start time; one; unreadable; a newer version's
    struct Start { EStart Kind = EStart::None; int At = 19 * 60; Schedule::EDays Days = Schedule::EDays::Daily;
                   uint8_t DayMask = Schedule::D_All; std::string UnknownKind; std::shared_ptr<const nlohmann::json> Extra; };

    Stage StageFromJson(const nlohmann::json& aJson, bool& aProblem); // untrusted
    Start StartFromJson(const nlohmann::json& aJson, bool& aProblem);
    nlohmann::json ToJson(const Stage& aStage); // null when not set
    nlohmann::json ToJson(const Start& aStart); // null for None

    struct Step { uint64_t Id = 0; Stage Time; };          // a stage's macro and its timer
    struct Plan { Start Begin; std::vector<Step> Stages; }; // what a box runs
    enum class EProblem : uint8_t { None, NoStages, TooMany, StageNotSet, StartNotSet, StartNewer, TooLong };
    EProblem Check(const Plan& aPlan, size_t* aStage = nullptr); // aStage: which one isn't set
    std::string Why(EProblem aProblem, size_t aStage);           // TR, one sentence
    bool SameStart(const Start& aA, const Start& aB);
    bool SameTimer(const Stage& aA, const Stage& aB);

    struct Turn { uint64_t Stage = 0; int Number = 1; double At = 0.0; }; // seconds, on whichever clock the caller uses
    Turn First(const Plan& aPlan, double aStart);
    bool Next(const Plan& aPlan, const Turn& aTurn, Turn& aOut); // false after the last, or when its stage is gone
    struct Joined { Turn Answers; bool More = false; Turn Coming; };
    Joined Join(const Plan& aPlan, double aStart, double aClick);
    int  SpanMinutes(const Plan& aPlan); // from the first turn to the last
    int  Total(const Plan& aPlan);       // turns in all
    struct Between { int From = 0, To = 0; }; // minutes from the start
    std::vector<Between> Times(const Plan& aPlan);

    std::string StageWords(const Stage& aStage, bool aShort = false); // "every 10 minutes, 6 times"; "every 10 min, 6 times"; "not set"
    std::string StartWords(const Start& aStart, bool a12Hours);       // "7:45 pm, Tue, Thu"; "no start time"; "not set"
}
```

- [ ] **Step 1: Write the failing tests.** `Evening()` is the owner's plan: ids 1, 2, 3 with {3, 6}, {10, 6}, {15, 2}, at 19:45 on Tue and Thu. `M(h, m)` is minutes from 19:45, in seconds.

```cpp
// The owner's evening, walked with Next from First: 14 turns, then false.
CHECK(Walk(Evening()) == "1/1 19:45, 1/2 19:48, 1/3 19:51, 1/4 19:54, 1/5 19:57, 1/6 20:00, "
                         "2/1 20:10, 2/2 20:20, 2/3 20:30, 2/4 20:40, 2/5 20:50, 2/6 21:00, 3/1 21:15, 3/2 21:30");
CHECK(Total(Evening()) == 14 && SpanMinutes(Evening()) == 105);
// Join: the turn it answers, then the coming one.
CHECK(JoinText(19, 45, 5) == "1/1 > 1/2 19:48" && JoinText(19, 46, 0) == "1/1 > 1/2 19:48");
CHECK(JoinText(19, 47, 0) == "1/2 > 1/3 19:51" && JoinText(19, 59, 0) == "1/6 > 2/1 20:10");
CHECK(JoinText(20, 2, 0) == "1/6 > 2/1 20:10" && JoinText(20, 4, 59) == "1/6 > 2/1 20:10");
CHECK(JoinText(20, 5, 0) == "2/1 > 2/2 20:20"); // exactly halfway: the later one
CHECK(JoinText(21, 29, 0) == "3/2 > done" && JoinText(21, 55, 0) == "3/2 > done");
// A first stage with one turn: a click seconds late still sends it. A plan of one turn: "1/1 > done".
// Next of a turn whose stage isn't in the plan: false. Next after a number beyond the stage's count: the next stage's first.
CHECK(Check({}) == EProblem::NoStages); // 21 stages: TooMany; Set == false: StageNotSet and its index
// 1410 minutes with a start time: None; 1411: TooLong; 1411 without a start time: None.
CHECK(StageWords({true, 10, 6}) == "every 10 minutes, 6 times" && StageWords({true, 120, 1}) == "every 2 hours, once");
```

  JSON: `{"every_min":3,"times":6}` and `{"kind":"at","at":"19:45","days":["tue","thu"]}` read and written back the same. A problem, and not set:
  0, 1441, 3.5, `"3"`, null, `[]`, times 0 and 100, `"7:45"`, `"24:00"`, an empty or unknown day list, a missing `days`, a missing field. `{"kind":"unset"}`
  is `NotSet` without a problem, and `NotSet` writes it. `{"kind":"utc","every_min":120}` is `Unknown` and written back whole. A kind that `Schedule::ValidKindName` refuses is a problem.
- [ ] **Step 2: Run the tests.** Expected: fails (`ScheduleChain.h`).
- [ ] **Step 3: Implement.** `days` and `at` go through `Schedule`'s own readers: move what's needed out of `Schedule.cpp`'s unnamed namespace, don't copy it.
  `Join` answers the turn with the smallest distance to the click, the later one on a tie; before the first turn, the first.
- [ ] **Step 4: Run the tests.** Expected: exit code 0.
- [ ] **Step 5: Commit** "Add the stages and turns of schedule chains".

### Task 2: The fourth tree and format 4

**Files:** Modify `src/MacroTree.h/.cpp`, `docs/macros.schema.json`, `tests/{Format,Chain,Exchange,Scheduled,Schema}Tests.cpp`. Create `tests/SeriesTests.cpp`,
`tests/samples/macros_format4.json`, `tests/samples/schema/bad/series_*.json`.

**Interfaces, produces:**

```cpp
constexpr int kFormatVersion = 4, kFormatWithScheduleChains = 4;
constexpr uint64_t kScheduleChainsNodeId = 0x53434843484E3031ull; // "SCHCHN01"
enum class ESection : uint8_t { Library, Chains, Scheduled, ScheduleChains };
enum class ESavedObject : uint8_t { /* as now, then */ ScheduleChains, Stage, Start };
// Node:
bool                 Series = false;      // a schedule chain: folder-type, "type": "schedule_chain"
ScheduleChain::Start Start;               // a series only
Sound::Choice        SeriesSound;         // a series only, saved as "sound"
ScheduleChain::Stage Stage;               // a macro in a series only
bool                 SameMessage = false; // a macro in a series only
bool IsSeries() const;      // folder-type and Series; IsChain() is false for it
bool IsPlainFolder() const; // neither a chain nor a series
// Free functions:
bool InScheduleChains(const Node& aNode);
const Node* SeriesOf(const Node& aNode);         // the schedule chain a stage is in, or nullptr
void StripForSeries(Node& aMacro);               // hotkey, cooldown, favourite, schedule; keeps RandomLine
ScheduleChain::Plan PlanOf(const Node& aSeries); // its start and stages, in order
// Tree:
Node& ScheduleChains();
bool HasScheduleChains() const;                             // anything in it, or in its part of the bin
Result AddSeries(Node* aParent, const std::string& aName); // nullptr: the top; empty, the caller adds "Stage 1"
Result CopyToSeries(const Node& aMacro, Node& aSeries);    // at its end; the message as shown, never the link file
```

- [ ] **Step 1: Write the failing tests** (`SeriesTests`), modelled on `ChainTests` and `ScheduledTests`:
  - A tree with a folder, `WvW Rally` and three stages: written as format 4, read back equal. Without it: 3, 2 or 1 as before. Only in the bin: still 4.
  - Refused with a reason: a schedule chain in a chain, in Scheduled's own tree, in the library or in another one; a folder or chain in a schedule chain; a macro in Schedule Chains
    outside a schedule chain; a 21st stage; a folder of schedule chains into Scheduled, and one of Scheduled into Schedule Chains.
  - **Every route in drops and adds the right things** (`FitSection`): moved from the library, a chain, Scheduled, the bin. A scheduled macro "every 10, 6 times" gets `Stage {true, 10, 6}`;
    "every 10" gets {true, 10, 4}; one at a set time or not set gets the timer of the stage before it. Moved out: no stage and no tick; into Scheduled it gets `Schedule::Default()`.
  - `SortChildren` and `Step` never reorder stages by name, and a stage stays in its chain. `Duplicate` puts a stage right below, with its timer.
  - **`TreeCopier` copies the fourth tree** and its `Extra` (a save loses the section otherwise), `Find` covers it, `NewId` never hands out the new fixed id, and a file that uses that id gets a new one.
  - Reading: every line of the design's "Reading it", each with its warning. Stage 21 is skipped. `stage` and `same_message` in the library, Chains and Scheduled are dropped.
- [ ] **Step 2: Run the tests.** Expected: fails to compile.
- [ ] **Step 3: Implement.** Go through every use of `ESection`, `Scheduled()`, `Chains()`, `IsChain()` and `m_Scheduled` in `MacroTree.cpp`, and make each choice on purpose. Where `IsFolder() && !IsChain()` means a plain folder it becomes
  `IsPlainFolder()`; where `IsChain()` means "holds steps in order" it becomes `IsChain() || IsSeries()`. `TreeCopier::m_NextTree` runs to 3.
- [ ] **Step 4: The schema.** `schedule_chains` needs `format` 4, the maximum is 4, `trash` is refused in an export. `same_message` true forbids `lines`, `random_line` and `link_file`. Bad samples: in format 3; no `children`; a stage outside
  a chain; `every_min` 0; `times` 100; an unknown day; `same_message` with `lines`; a stage with a hotkey; a stage with a `schedule`.
- [ ] **Step 5: Run the tests** (they end with `check_schema.ps1`). Expected: exit code 0. **Commit** "Keep schedule chains in the library file (format 4)".

### Task 3: Same message as the stage before

**Files:** Modify `src/MacroTree.h/.cpp`, `src/Advanced.cpp`, `src/Search.cpp`, `src/SetupCheck.cpp`, `tests/{Series,Advanced,Search,SetupCheck}Tests.cpp`.

**Interfaces, produces:**

```cpp
// Whose lines, link file and random-line choice a send of aNode uses: for a ticked stage the nearest earlier stage
// without the tick, else aNode itself.
const Node& MessageOf(const Node& aNode);
Result Tree::SetSameMessage(Node& aStage, bool aOn); // on: its own lines and link file go; off: it gets MessageOf's lines and random-line choice
```

A ticked stage has no lines of its own in memory. `SendsRandomLine` and `HasUnknownChannel` ask `MessageOf`.

- [ ] **Step 1: Write the failing tests.** Stages A (own text "a"), B (ticked), C (ticked), D (own text "d"), E (ticked):
  - `MessageOf` gives A, A, A, D, D. After an edit of A's lines made directly on the node, as link files do it, B and C give the new text.
  - Unticking B: B has "a", C now gets it from B. `SetSameMessage` on the first stage fails.
  - **No stage's text changes by moving, deleting, adding or copying in:** compare every stage's `MessageOf` lines before and after. Delete A: B has "a" without the tick, C follows B. Move D before B: B has "a" and no tick, C follows B.
    Move E to the front: "d", no tick. Restore A from the bin at its old place: nothing else changes. Delete the last stage: no tick changes.
  - Move or copy B out to the library, a chain, Scheduled or another schedule chain, and export B alone: it has "a". A macro copied out of a linked source has its lines and no link file.
  - Saved without `lines`, `random_line` and `link_file`; read back, `MessageOf` is the same.
  - With A linked to a file: `Advanced::Blocks(B)` is true, `Count` counts A, B and C. Search finds B by A's text, also after A's text changed (`FoldCache::Fingerprint` uses `MessageOf`).
- [ ] **Step 2: Run the tests.** Expected: fails (`MessageOf`).
- [ ] **Step 3: Implement.** One helper in `MacroTree.cpp` for all operations on a schedule chain's order: note each ticked stage's source and keep its lines before the change; after it, a stage whose source is another one, or that has become the first, gets those lines and loses the tick.
- [ ] **Step 4: Run the tests.** Expected: exit code 0. **Commit** "Let a stage use the message of the stage before".

### Task 4: Exports, share codes and imports

**Files:** Modify `src/Exchange.h/.cpp`, `tools/pack_check/PackCheck.cpp`, `tools/pack_check/build.ps1`, `tests/{Exchange,ShareCode,PackCheck,PackLibrary,PackUpdate}Tests.cpp`.

**Interfaces, produces:** `Exchange::Plan` gets `std::vector<PlanItem> ScheduleChainItems`. `PackCheck::Run` keeps its signature.

- [ ] **Step 1: Write the failing tests:**
  - A schedule chain exported and imported into an empty library: the same stages, timers, ticks, start time, sound and note; new ids; at the top of Schedule Chains; format 4. A taken name gets " (2)", never merged.
  - Through a share code: the same, without notes. **Export some...** with only stage 2 (ticked) picked: the exported chain holds that stage with its text and no tick.
  - One stage exported on its own: an ordinary macro under `"root"`, with its text, as format 1.
  - A whole library wraps schedule chains in a folder of the library's name. Its trash and link files are left out.
  - An import over the limits, with a wrong start or a newer kind: the warnings of task 2, nothing lost beside it.
  - `PackCheck::Run` with `max_format` 3 refuses a pack with a schedule chain ("It needs a newer version of the addon"). With 4 it passes, and a `file:` sound on the chain is refused.
  - A marked file with a folder in Schedule Chains: that folder gets no mark. `PackUpdate` and `PackConnect` find nothing there.
- [ ] **Step 2: Run the tests.** Expected: fails.
- [ ] **Step 3: Implement** wherever `Exchange.cpp` names `Chains()` or `Scheduled()`. Picking some stages of a chain goes through task 3's helper on a copy, so a ticked stage without its source gets the text.
- [ ] **Step 4: Run the tests, and build PackCheck** with `tools\pack_check\build.ps1`. Expected: both exit code 0. **Commit** "Export and import schedule chains".

### Task 5: Order and the button picker; the pull request

**Files:** Modify `src/{LibraryOrder,ButtonPicker}.*`, their tests, `docs/design.md`, `docs/security-review.md`, `docs/security-audit.md`, `.claude/rules/{chains-scheduled,library}.md`.

**Interfaces, produces:** `void ButtonPicker::AddScheduled(const Node& aScheduled, const Node& aScheduleChains, const Search::Result&, std::vector<Row>&)`; `Row` gets `bool Series`. The old overload stays until PR 3 uses the new one.

- [ ] **Step 1: Tests, then code:** sorting covers the fourth tree's folders and chains and never a chain's stages. The picker lists schedule chains under the **Scheduled** heading, after its macros, pickable; their stages aren't listed.
- [ ] **Step 2: Docs.** "Decisions this plan adds" into the design; format 4 into "Saved files" and "Data model"; `schedule_chains` into the security review; `ScheduleChain` into area A; the rule files.
- [ ] **Step 3: Verify.** The tests, `tools\run_audit.ps1 -Tests`, and a Release build with v145, at the same time where they don't share a build folder. The samples of formats 1, 2 and 3 are still written back with their own number.
- [ ] **Step 4: Ask** about code review and quick audit (`CLAUDE.md`), then open the PR: "Saved files: **breaking**, format 4, written only with schedule chains", "Render-thread budget: no change", "Wiki: no change", "Pictures: no change", "Clips: none needed yet". No changelog line yet.

---

# Pull request 2: the library

### Task 6: The Schedule Chains folder in the tree

**Files:** Modify `src/Ui.cpp`.

- [ ] **Step 1:** Draw the node first inside `DrawScheduledNode`, in `kScheduledColor`, always, with its menu (**New schedule chain**, **New folder**, **Sort contents A-Z**, **Expand/Collapse all inside**) and a page that says what schedule chains are. Rows as in the design: "WvW Rally  (3 stages)" with `StartWords`, stages numbered with
  `StageWords(..., true)` and "(same message)". The Scheduled count adds the schedule chains.
- [ ] **Step 2:** Making and moving: **New** > **Schedule chain** (a name, then one stage called `TR("Stage 1")`), **Copy to schedule chain...**, **Move to schedule chain...**, drags in, out and within, **Move up/down**, **Duplicate**, delete and restore. `DrawSectionMovePopup` lists what's lost: into one, a scheduled macro's times and sound; out of one,
  the timer. The Move to window gets a mode that lists only the Schedule Chains tree.
  If sharing packs from the game is built by then (its design was merged in #420), it isn't offered on schedule chains, their folders and stages: the packs repository would refuse them.
- [ ] **Step 3:** Search, "only active here", the trash bin's texts, the warm-up of the fold cache and every other list of the three trees (`&s_Tree.Scheduled()`) get the fourth.
- [ ] **Step 4:** The tests and a Release build. **Commit** "Show schedule chains in the library".

### Task 7: The chain's page and a stage's page

**Files:** Modify `src/Ui.cpp`.

- [ ] **Step 1: The chain's page:** the start time box with the typed time and days (the controls of `DrawScheduleSection`, shared, not copied), the sound row (`DrawScheduleSound` on `SeriesSound`), the stage list with `Times()` as clock times or "0:15 to 1:15 after Start", "same message", when it ends, **Add a stage** (greyed at 20, with the reason), note, colour and filter. `Check()`'s
  sentence in red when it isn't `None`; a stage without text is named in yellow. The rows' texts are cached on `s_TreeGen`, the text size and the language.
- [ ] **Step 2: A stage's page:** "stage 2 of 3", the **Stage** section (minutes or hours, times, the sentence), and `T("Same message as the stage before")`, not drawn on the first stage. Ticked: the lines of `MessageOf` greyed, nothing in them editable, no Raw text, link or random-line control, and a line that names the stage they come from. Ticking asks first when the stage has text of its own:
  "Replace this stage's text?".
- [ ] **Step 3: `MessageOf` everywhere:** go through every use of `.Lines`, `.LinkFile` and `.RandomLine` in `Ui.cpp` (`grep -n -E '(->|\.)(Lines|LinkFile|RandomLine)\b' src/Ui.cpp`). What shows, previews, tags, logs or sends a message asks `MessageOf`; what edits, links or syncs works on the node itself and is never reached for a ticked stage. `SendMacro` takes the message once, at its top.
- [ ] **Step 4:** The tests and a Release build. **Commit** "Edit schedule chains and their stages".

### Task 8: Import preview, export window, texts, and the pull request

- [ ] **Step 1:** Take out `Exchange::LeaveOutScheduleChains`, its call in `LoadImport` and its test (SEC-089: until now imports leave
  schedule chains out, as the preview couldn't show them). The import preview lists them under **Schedule Chains** with the start time, "your local time" and every stage's timer; the export window lists them after Scheduled.
- [ ] **Step 2:** Translations. In-game checks AY1 to AY7 (below), and re-test labels on the AU checks whose screens changed. No wiki page, picture or changelog line yet: the feature isn't usable before PR 3. **`docs/design.md`** says that no release goes out between PR 2 and PR 3.
- [ ] **Step 3:** Verify and ask as in task 5; code review **medium**. The PR body names the "Render-thread budget" (the tree's rows, the pages' cached texts) and says "Pictures: come with the next PR".

---

# Pull request 3: the box

### Task 9: A chain's box, its turns and Go to stage

**Files:** Modify `src/ScheduleBoxes.h/.cpp`. Create `tests/SeriesBoxesTests.cpp`.

**Interfaces, consumes:** task 1's `Plan`, `Turn`, `Join`, `Next`, `Check`. **Produces:**

```cpp
constexpr const char* kSeriesSetting = "schedule_chain_boxes";
// Box: bool Series = false; ScheduleChain::Plan Plan; ScheduleChain::Turn At; (Waiting, Due: the turn, on the box's clock)
// Event: uint64_t Stage = 0; (0: the whole run)
using PlanFn = std::function<const ScheduleChain::Plan*(uint64_t)>; // null when it isn't a schedule chain (any more)
EOpen List::OpenSeries(uint64_t aId, const ScheduleChain::Plan& aPlan, const Now& aNow, size_t aOthers);
bool  List::GoToStage(uint64_t aId, uint64_t aStage, const Now& aNow); // never sends; false while busy or unknown
void  List::SyncSeries(const PlanFn& aPlans, const Now& aNow);
void  List::SeriesFromJson(const nlohmann::json& aJson, const PlanFn& aPlans, const Now& aNow);
nlohmann::json List::SeriesToJson() const;
uint64_t StageNow(const Box& aBox, const Now& aNow); // the stage the main button sends, or the coming turn's
```

`Skip`, `Cancel`, `SendStarted`, `SendEnded`, `Tick`, `SetPlace`, `When` and the rest work on both kinds. `Sync`, `FromJson` and `ToJson` leave the series boxes alone, and the other way round.

- [ ] **Step 1: Write the failing tests** with the `Pc` harness of `ScheduleBoxesTests`:
  - **The owner's evening** from opening at 19:40, a click on every turn: 14 sends, the stage line and "n/N" at each step, then **Before** for Thursday. The same without a start time from a click at 19:52:30, ending in **Ready** and "Done: 14 of 14".
  - Every late Start of task 1, sent through `Click`. A Start whose send failed: still **Ready**.
  - Unanswered: 20:00's turn is missed at 20:10, when stage 2's comes; the very last at 22:00. Skip on **Waiting** at stage 1's last turn: stage 2's first is the coming one.
  - **Go to stage** from Before, Ready, Waiting, Due and after "Done"; to the same stage, back and forward. At 20:01 to stage 1: Due at once, then 20:04 ... 20:16, then 20:26. A due turn left behind is one Skipped event. It never changes what `CanSend` needs: a click still has to come.
  - Begun early at 19:30 and done after 19:45: the next is Thursday. Done at 11:45 on Tuesday: the next is 19:45 today, for chosen days and for once. A once event whose time has passed: the box closes.
  - **Edits in a run:** a later stage's timer, count, place, addition and deletion; an earlier one's; names. The turn stays. The current one's timer, count or deletion, the start time, the days: one Cancelled event and as just opened. The last stage deleted: closed. A changed sound: nothing.
  - **A stage added while the last turn waits:** at 21:35, a stage "every 10, 1 time": its turn is 21:40. Added at 21:50: due at once, and 21:30 is missed.
  - **Asleep** from 19:50 to 20:45: Missed for stage 1 (its count) and for stage 2, then 20:40 is due.
  - **Restart** in each stage, after Go to stage, and after the last turn; without a start time: **Ready**. Both clock changes, the clock set back 10 minutes, another time zone: a run's turns keep their moments, and one that hasn't begun follows the local time.
  - **Opened at 21:45:** Ready; Start sends stage 3 and the event is done. Opened at 22:01: Thursday.
  - Untrusted: not a list, 60 entries, unknown ids, repeated ones, a stage not in the chain, number 0 and 7 of 6, a moment that's text, a year away or before the run's day. None opens a run that hadn't begun, and none sends.
  - Busy: `GoToStage` returns false. A send under way when the chain is edited or cancelled counts for nothing.
- [ ] **Step 2: Run the tests.** Expected: fails to compile.
- [ ] **Step 3: Implement.** For a series, `Window` is the start and the last turn plus `kLastTurnSec`; `b.Times.UsesDays()` becomes `Dated(b)`, true for a series with a start time. `NextDay` picks the first allowed start after the run's end. Days ahead, jitter, `kMaxBoxes` and the merge of missed events (now also only for the same `Stage`) stay as they are.
- [ ] **Step 4: Run the tests**, the old `ScheduleBoxesTests` unchanged among them. Expected: exit code 0. **Commit** "Run a schedule chain's box".

### Task 10: The box on the screen

**Files:** Modify `src/Ui.cpp`, `src/SendLog.*` if its texts need it.

- [ ] **Step 1:** `DrawBox` draws the stage line ("Stage 2 of 3: 1st Hour") and "3/6"; `BoxLook` includes the stage, so `PressGuard` starts its half second again when it changes. The label, bar colour, tooltip, map check and `IsBlocked` use the current stage's node. The tooltip's stage list has clock times and "(you are here)".
- [ ] **Step 2:** **Go to stage** as the first item of the right-click menu, its press under SEC-071's rule. It queues an `EBoxAct`; `ApplyBoxAct` calls `GoToStage`, drops a click held for chat of the stage left behind (as **Cancel all...** does), and **sends nothing**.
- [ ] **Step 3:** `ApplyBoxAct` sends `StageNow`'s macro; the box is busy under the chain's id, so `PollSender` and `TickChatWait` need the box a send belongs to, not only the macro (`s_ChatWaitBox` has it already). A **Send now** on the same stage must never use up the box's turn.
- [ ] **Step 4:** `StepBoxes` calls `SyncSeries` after a library change, with plans cached on `s_TreeGen`. The sound comes from `SeriesSound`. Load and save `"schedule_chain_boxes"`. **Open box** on the chain's page and in its menu; **Cancel all** covers both kinds.
- [ ] **Step 5:** The log and Recently sent say "WvW Rally: Form Up". The quick menu's **Schedule Chains** folder under **Scheduled**, its name search, and **New** > **Button** (task 5's `AddScheduled`): a click only opens the box, through `OpenBox`.
- [ ] **Step 6:** The tests and a Release build. **Commit** "Show a schedule chain's box and go to a stage".

### Task 11: The wiki, pictures and checks

- [ ] **Step 1: The wiki.** A new page **Schedule chains** (`Schedule-Chains.md`; `Home.md` and `_Sidebar.md`, same place in both, after Scheduled macros) that builds the owner's evening step by step, with late starts, **Go to stage**, what a restart does and the older version's read-only library. Also Scheduled macros (a link), Send log, quick menu, Import and Export, Share codes, Files and data, Get packs ("not in packs yet"),
  ArenaNet's policies (a box reminds, only a click sends).
- [ ] **Step 2: Pictures** (scripts in `tools/doc_pictures/scripts/`, the sample chain "WvW rally" with made-up guild lines in `ScreenshotMode.cpp`):

| # | Picture | Shows |
|---|---|---|
| 170 | `schedule-chain-page.png` | The chain's page with three stages and their times |
| 171 | `schedule-chain-stage.png` | A stage's page with its timer |
| 172 | `schedule-chain-same-message.png` | The tick and the greyed lines |
| 173 | `schedule-chain-tree.png` | Schedule Chains in the tree |
| 174 | `schedule-chain-box-start.png` | The box, ready to start |
| 175 | `schedule-chain-box-due.png` | The box, a post due |
| 176 | `schedule-chain-go-to-stage.png` | The right-click menu |
| 177 | `schedule-chain-import.png` | The import preview |
| 178, 179 | Kept free | For what the review or the owner asks for |

- [ ] **Step 3: A clip: yes, suggested** (`docs/videos.md`: several steps, and the countdown is the point): `clip-schedule-chain`, on the new page, 25 to 30 seconds: Start, a due post, the change to stage 2, **Go to stage**. Ask the owner; make it in this PR if they agree.
- [ ] **Step 4: In-game checks,** session **AY. Schedule chains** (priority tier 1, right after AV; setup: a party or your own guild, a WvW map for AY13). Each with its Progress row and the *(new, date)* label:

| Check | | PR |
|---|---|---|
| AY1 [P2] | A backup first; format 4 is written, and format 1 to 3 comes back when the last one is deleted | 2 |
| AY2 [P2] | Making one; the pages; times that can't be read | 2 |
| AY3 [P1] | Moving macros in and out, and what's lost | 2 |
| AY4 [P2] | **Same message:** ticking, editing the first, moving and deleting stages | 2 |
| AY5 [P2] | The trash bin, export, import and a share code | 2 |
| AY6 [P2] | The release before opens it read-only and loses nothing | 2 |
| AY7 [P3] | Search, order, filters, Advanced options on with a linked stage | 2 |
| AY8 [P1] | A whole short event (every 1 minute, 2 times, three stages): each post in chat once, only on a click | 3 |
| AY9 [P1] | Clicks that must not send: as the stage changes, right after **Go to stage**, a camera drag over the box | 3 |
| AY10 [P1] | **Go to stage** back, forward and to the same one; while a send waits for chat | 3 |
| AY11 [P1] | A start time: a late Start, a missed post, Skip, the next day | 3 |
| AY12 [P1] | A restart in the middle of stage 2 | 3 |
| AY13 [P3] | A real WvW evening; not set for this map; **Force Send** | 3 |
| AY14 [P3] | Edits while the box is open; the log; the quick menu; **New** > **Button** | 3 |
| AY15 [P3] | Two boxes at once, the sounds, the frame rate | 3 |
| AY16 [P4] | Text sizes, 24 hours, languages, Pie UI | 3 |

  In "What to run next", a heading of its own for this release, apart from the smaller release before it. What it waits for, in this order: AY8, AY9, AY10, AY11, AY12, AY3, AY1, AY6. The re-tests of AV1 to AV4 and AV16 *(re-test, date: the boxes' code changed)* go right after them.
- [ ] **Step 5:** `tools\update_screenshots.ps1`, then the tests (they read both lists). **Commit** "Document schedule chains".

### Task 12: The pull request

- [ ] **Step 1:** Translations, changelog, "As built" in the design, `docs/security-review.md` (`"schedule_chain_boxes"`), rule files, `docs/nexus-library-listing.md` with its `.html` copy (a major feature).
- [ ] **Step 2:** Verify and ask as in task 5. Code review **high**: no input path file changes, but this decides what a click sends. `/simplify` isn't run on `ApplyBoxAct` and `ScheduleBoxes`.
- [ ] **Step 3:** The PR body: "Saved files: **additive** (`schedule_chain_boxes`)", "Render-thread budget", "Wiki", "Pictures", "Clips", "Raidcore listing".

## Before the release

1. The checks named in task 11, step 4, passed with a build of `main` that has all three PRs.
2. **The full security audit** (changes-only scans, areas A to D, one per session), because `"schedule_chains"` and `"schedule_chain_boxes"` are new untrusted inputs. It runs once, after PR 3 and the fixes from the checks. Findings fixed or accepted by the owner.
3. Its own release, after the smaller one with todo section 7, items bb to ff. PR 2 is merged only once that one is out.
4. The media check and the Raidcore reminder (`CLAUDE.md`).
5. The packs repository's pin may go to that release's commit, with `max_format` 3. **4 only when schedule chains are wanted in packs** ("Packs, later" in the design).

## Not in this plan

Snooze, times in UTC, event presets, schedule chains in Get packs, updates of them, and anything that sends by itself.
