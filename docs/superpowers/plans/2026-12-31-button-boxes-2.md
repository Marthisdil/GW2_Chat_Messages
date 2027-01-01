# Button Boxes, Part 2: Implementation Plan (schedules, and the clip)

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Scheduled macros and schedule chains can be squares in a button box, and their box opens beside it by itself when a turn is due.

**Architecture:** The schedule's box stays what it is: `ScheduleBoxes::List` keeps the turns, `DrawBox` draws it, `ApplyBoxAct` is the only place that sends from it. New is where it's drawn and when:
while a shown button box has a square for it, `DrawBox` gets a place beside that button box, and is only drawn while it's "out". The rules for that (which button box, out or tucked away, how the square looks, the places) are in `ButtonBoxes`, without ImGui.

**Tech Stack:** C++17, MSVC, nlohmann json, Dear ImGui 1.80, Nexus API 6.

**Spec:** `docs/design.md`, "Button boxes", above all "Schedules", "What a click does", "Making and filling one" and "Rules for the build"; with "Scheduled macros" and "Schedule chains".

**Branch:** `feature/button-box-schedules`, from `main` at `0025a7e`. The last of the three pull requests.

## Decisions the design leaves open

1. **When a square is gold.** The design says "Ready or due". A schedule without hours ("every 15 minutes") is **Ready** all the time until Start is clicked, and again after its last turn, so it would stay gold although nothing is due.
   So: gold for a due turn, and for **Ready** once its hours or its start time have begun. **Ready** without hours has its normal colour.
2. **When its square comes onto the screen with the schedule already on** (after a restart of the game, a box that was dragged in, a hidden button box shown again): a gold one has its box open beside the button box, any other starts tucked away.
   So a turn that was waiting is never only a colour.
3. **A scheduled macro that's moved out of Scheduled loses its squares,** and the question before the move says so. Otherwise a square that always opened a box would send at the next click.
4. **The map doesn't dim a schedule's square,** since its box works anywhere (**Force**). Dimmed only means off. The tooltip and the box say "Not set for this map", as now. The same for a linked macro while Advanced options are off: the box opens, and its button is greyed.
5. **Go to stage** in the square's menu also opens the box, as its stage is due then. It's greyed while the schedule is off.
6. **Taking out a schedule that's on** shows its box on the screen also when **Hide until due** is ticked, until it's due the next time. Otherwise it would seem to be gone.
7. **A box that opens by itself stays behind our other windows,** as the ordinary ones do. Opened by a click on its square it comes to the front once, as a chain's window does.
8. **Places:** an open box whose item has a square takes none, also when that button box is hidden. So **Add...** for a schedule that's on works with every place taken.

## Global Constraints

- x64, C++17, builds with v143 and v145. ImGui stays 1.80. No new submodule or library. Nothing in `vendor/` is edited.
- `Sender`, `SendPlan`, `Hotkeys`, `Placeholders`, `ChatLine`, `PasteRules`, `Clipboard` and `TextInput` aren't touched. No message is stopped.
- A box never sends by itself. `ApplyBoxAct` stays the only place with `ESendFrom::Box` and `BoxStart`, and its send code doesn't change. Opening, tucking away, adding, moving and removing never send.
- Only **Cancel** and **Cancel all** turn a schedule off. Nothing here calls `List::Cancel`.
- A click counts only when the press began on the same square. In a box, `PressGuard`'s half second counts from when it can be seen.
- Limits as they are: 10 button boxes, 50 places.
- Saved files: nothing new. A schedule's square is an entry in `"button_boxes"` like any other. Out or tucked away isn't saved. `macros.json` doesn't change.
- No new text boxes. If one is needed after all: `InputString`, or `NoUndoRedo` (SEC-092 to SEC-094).
- Not behind Advanced options. Everything works the same with the box off and on.
- Frame rate: nothing while there's no button box and no open schedule box. Per shown square: lookups by id only. The countdown is rebuilt once a second. No walk of the library per frame.
- Every text goes through `T`, `TX` or `TR`, in all four languages. Sizes in `Ui.cpp` go through `Px()` or are measured.
- "The tests" are `tools\run_tests.ps1`, exit code 0. "The build" is the local Release build in `CLAUDE.md`, in this worktree only, without new warnings. They run at the same time.
- `docs/todo.md` isn't edited (Sonnet session). In-game checks go on from **BA14**, picture ids from **#186**.

## Review Focus

1. **A send that's refused or fails, with the box beside the button box:** the box stays open and the square gold (task 1, `SquareBoxFollows`).
2. **The button box is hidden or removed while a turn is due:** the box is on the screen in its own place in the next frame, not lost (task 1, `Hosts`; task 3).
3. **A hand-edited `settings.json`** with an on-screen button for a scheduled macro, or a square for a stage or a folder of Scheduled: greyed, never a button that sends (task 2).
4. **The turn changes at the moment of the click,** in a box beside a button box: nothing is sent, as in an ordinary box (`PressGuard`, `BoxLook`; task 3).
5. **The square is clicked while its message is being sent, or waits for chat to close:** the box tucks away, and the turn counts only when it was sent (task 1, `SquareBoxFollows`).

---

### Task 1: The rules

**Files:** Modify `src/ScheduleBoxes.h`, `src/ScheduleBoxes.cpp`, `src/ButtonBoxes.h`, `src/ButtonBoxes.cpp`, `tests/ScheduleBoxesTests.cpp`, `tests/SeriesBoxesTests.cpp`, `tests/ButtonBoxesTests.cpp`.

**Interfaces (produces):**

```cpp
// ScheduleBoxes
struct Box { ...; unsigned Answered = 0; };  // not saved: turns and runs that were offered (Ready, Due) and then sent, skipped or missed
bool Awaits(const Box&);                     // Due, or Ready with hours or a start time
std::string ShortCountdown(int64_t aSeconds); // "2:14", "59:59", "1 h" (whole hours, rounded down)

// ButtonBoxes
size_t   List::CountWithout(const std::vector<uint64_t>& aItems) const; // how many of them have no square, in hidden boxes neither
uint64_t List::HostOf(uint64_t aItem, uint64_t aKeep) const;            // aKeep while it's shown and has the item, else the first shown box that has it; 0: none

struct TurnFacts { bool Awaits = false, Alert = false; unsigned Answered = 0; };
struct SquareBox { uint64_t Host = 0; bool Out = false; unsigned Answered = 0; }; // where an item's schedule box is, this session
void Follow(SquareBox&, const List&, uint64_t aItem, const TurnFacts&);           // once a frame for each open box
enum class EBoxClick { Out, Tucked, PointOut };
EBoxClick Click(SquareBox&, uint64_t aBox, unsigned aAnswered);                   // on its square in aBox

struct ScheduleFacts { bool Exists = false, CanOpen = false, On = false, Awaits = false, Waiting = false; };
struct ScheduleLook  { bool Greyed = false, Dimmed = false, BrightMark = false, Gold = false, Countdown = false; };
ScheduleLook LookOf(const ScheduleFacts&, int aSquarePx);                         // Countdown from kCountdownSquare (36) up
```

`Follow`: no host → everything back to the start. A host for the first time → `Out = Awaits`. Else a changed `Answered` tucks it away, and then `Alert` takes it out. `Out` keeps its host while that one is shown; tucked away, the host is the first shown.

- [x] **Step 1: Write the failing tests:**
  - `Answered` (ScheduleBoxes): a Start and a Send that were sent, **Skip** at Ready and at Due, a missed turn and a missed run each add one. A send that failed, **Skip** while waiting or before its time, `Restart`, `Cancel` of another box and a loaded box add none. In `SeriesBoxesTests` the same, and `GoToStage` adds none, also from Due.
  - `AwaitsTurn`: true for Due, and Ready with hours or a chain's start time; false for Before, Waiting, and Ready without hours, before Start and after the last turn.
  - `ShortCountdowns`: -5 → `"0:00"`, 9 → `"0:09"`, 134 → `"2:14"`, 3599 → `"59:59"`, 3600 and 7199 → `"1 h"`, 86400 → `"24 h"`.
  - `WithoutSquare`: three open boxes, one with a square in a shown box, one in a hidden box, one in two boxes → 0; a fourth without one → 1.
  - `Hosts`: in boxes 2 and 3 → 2; 2 hidden → 3; kept 3 while both are shown → 3; kept 3 that's hidden → 2; all hidden, or removed → 0.
  - `SquareBoxFollows`: a waiting one starts tucked away, an awaiting one out. Alert → out. `Answered` changed → tucked away; changed with Alert in the same frame (missed, and the next one is due) → out. Nothing changed (a failed send, a send under way) → as it was. Tucked away by a click while it awaits → stays so until the next Alert. The host hidden while out → the other box, still out; none → all back to the start.
  - `SquareBoxClicks`: tucked away → `Out`, its host is the clicked box; out there → `Tucked`; out beside another box → `PointOut`, nothing changes. Opened by a click, then `Answered` changes → tucked away.
  - `ScheduleLooks`: gone → greyed; can't be opened → greyed; off → dimmed with a bright mark; on and waiting at 36 and 35 px → countdown, none; awaiting → gold without a countdown; before its time → plain.
- [x] **Step 2: Run the tests.** Expected: the test build fails.
- [x] **Step 3: Implement.** `Answered` goes up in `SendEnded` (sent), in `Skip` when it was `CanSend`, and where `Step` adds a missed event for Ready or Due. Every present test passes unchanged.
- [x] **Step 4: Run the tests.** Expected: exit code 0.
- [x] **Step 5: Commit** `Add the rules for schedules in a button box`.

### Task 2: A schedule's square

**Files:** Modify `src/Ui.cpp` (`ButtonRef`, `ButtonRefOf`, `SquareLook`, `UpdateSquareLook`, `SquareColour`, `SquareState`, `DrawSquare`, `DrawSquares`, `DrawBoxMenu`, `BoxWhen`, `BoxTooltip`, `PlacesOutside`, `OpenBox`, `UpdateButtonPickerRows`, `DrawButtonPicker`, `AddPickedSquare`).

**Interfaces:**
- Consumes: task 1; `CanOpenBox`, `OpenBoxHint`, `DrawGoToStage`, `BoxStageLines`.
- Produces: `ButtonRef::Timed` (the scheduled macro or schedule chain; `Item` stays null then, so nothing that sends a button's macro can reach it); `BoxWin::Square` (a `ButtonBoxes::SquareBox`) and `BoxWin::Short` (the countdown); `EBoxDo::GoToStage`.

- [x] **Step 1: Find them.** `ButtonRefOf` also looks through `s_Tree.Scheduled()` and `s_Tree.ScheduleChains()`, and fills `Timed` for a scheduled macro or a schedule chain only: not for a stage or a folder there.
- [x] **Step 2: Places.** `PlacesOutside()` is the shown buttons plus `CountWithout` of the open boxes. `OpenBox` passes none for an item that has a square. `AddPickedSquare` passes one less when the item's box is open and it has no square yet. `SetScreenButton` uses the same count.
- [x] **Step 3: Draw it.** The corner mark; `LookOf`'s states; gold (`kTourColor`) with dark text and a gold border that pulses until the box's `PulseUntil`. With a countdown the label gets a little smaller and moves up, and the countdown is at the bottom, left of the corner mark, and made smaller when it's too wide.
  Default colour: the schedule chain's own, else its first stage's channel colour; a scheduled macro's first line's.
- [x] **Step 4: The tooltip:** name; when (the box's line) or "Off. A click opens its box, which turns the schedule on." or why it can't be opened; note and lines (a chain: of the stage that's next, and the list of stages); the schedule in words; what a click does; the line about dragging.
- [x] **Step 5: The menu:** **Go to stage** for a schedule chain (greyed while it's off or being sent, with the reason), **Open in the library**, **Change look...**, **Take out of the box**, **Remove from the box**. The tooltips of the last two say what happens to a schedule that's on: it goes on.
- [x] **Step 6: Add...** lists the **Scheduled** part too, with "is in this box" in place of "box open". A pick only adds the square. Its hint and the menu's **Add...** tooltip name scheduled macros and schedule chains.
- [x] **Step 7: Build, run the tests, and look at it** with `tools/doc_pictures` scripts: off, before its time, waiting, due, not set, in the bin; 28, 36, 40 and 56 px; two text sizes; `"59:59"` and `"1 h"`; the wrong settings of Review Focus 3.
- [x] **Step 8: Commit** `Show scheduled macros and schedule chains as squares`.

### Task 3: Its box beside the button box

**Files:** Modify `src/Ui.cpp` (`DrawBox`, `BoxTitleRow`, `DrawBoxContext`, `DrawBoxes`, `IsBoxHidden`, `OpenBox`, `ClickSquare`, `BesideBox`, `BoxWin`).

**Interfaces:**
- Consumes: tasks 1 and 2; `BesideBox`, `ShownSquare`.
- Produces: `DrawBox(..., const QuickWindow::Vec* aAt)`: with a place there's no grip, no title drag, no **Hide until due** and no **Lock**, and no place is saved. `float BoxTallest(...)`: the height with the **Send** button and "Not set for this map". `void OpenBoxRects(uint64_t aItem, std::vector<ButtonBoxes::Rect>&)`.

- [x] **Step 1: Which are drawn.** `DrawBoxes` calls `Follow` for each open box. With a host: drawn only while it's out and `ShownSquare` has that button box in this frame, settled. Without one: as today. Going from one to the other ends a drag, and an ordinary box without a place looks for a free one again.
- [x] **Step 2: Where.** `BesideBox` with the box's width and its tallest height, so it never moves when a turn comes. Chain windows, folder windows and schedule boxes keep clear of each other: each counts as its tallest.
- [x] **Step 3: The click.** On: `Click` shows it, tucks it away, or makes the one beside another box pulse. Off: `OpenBox`, beside the button box that was clicked. Not set or gone: nothing. Tucking a box away clears nothing in `ScheduleBoxes::List`, so the turn stays.
- [x] **Step 4: Opened from elsewhere:** `OpenBox` (the library, the quick menu, **New** > **Button**) takes it out beside its host, and points it out when it's out already. `IsBoxHidden` is true for one that's tucked away, so the library's **Show a button on the screen** shows it instead of cancelling it. **Go to stage** from the square's menu takes it out.
- [x] **Step 5: The pulse and the sound** come when the box can be seen, as now. In two button boxes every square is gold, and there's one sound.
- [x] **Step 6: Build, run the tests, and look at it** with scripts and the real DLL: a turn that comes while tucked away; tucked away while due, and the next turn; **Start**, **Send** (refused: it stays), **Skip** at Due and while waiting; **Cancel**; the button box hidden and removed while due; two button boxes; two schedules, a chain and a folder open near each screen edge; a schedule chain through two stages and **Go to stage**; a click in the first half second.
- [x] **Step 7: Commit** `Open a schedule's box beside its button box`.

### Task 4: Dragging in and out, removing, moving

**Files:** Modify `src/Ui.cpp` (`DrawBox`, `ApplyBoxDrop`, `StepSquareDrag`, `TakeSquareOut`, `RemoveButtonBox`, `LosesOnMove`, `MoveLossLines`, the `EAction` move).

**Interfaces:** Consumes tasks 1 to 3. Produces `void PutBoxAt(const Node&, QuickWindow::Vec)`: an open box without a shown square is on the screen there, also with **Hide until due**.

- [x] **Step 1: In.** While an ordinary box is dragged by its grip or title, `DragOverBoxes` lights up the button box, as for a button. Let go: `Add`, and the box's own place stays the one from before. The schedule, its run and its count don't change. `AlreadyThere` pulses the square.
- [x] **Step 2: Out,** by dragging and with **Take out of the box**: with the schedule on and no other shown square, `PutBoxAt` there. With it off, or with another shown square, only the square goes. To another button box: `MoveTo`, as for every square.
- [x] **Step 3: Removing.** **Remove from the box** and **Take them off the screen** only take squares away. **Turn them into buttons** puts the boxes of schedules that are on in the same row of steps as the buttons. `RoomForButtons` doesn't count schedules. The question's tooltips say that schedules that are on go on.
- [x] **Step 4: Moves.** Any macro that leaves its part of the library loses its squares (today: only when it leaves the library itself). `LosesOnMove` and `MoveLossLines` say so for a scheduled macro, also one without a schedule.
- [x] **Step 5: Build, run the tests, and look at it** with scripts: in and out by both ways, with the schedule off, waiting, due and in the middle of a send; 50 of 50 places; a locked box; removing a box with a due schedule; a move to the library; delete and restore.
- [x] **Step 6: Commit** `Drag schedules into and out of button boxes`.

### Task 5: Texts, docs, pictures, the clip and the checks

**Files:** `localization/*.json`, `CHANGELOG.md`, `README.md`, `docs/design.md`, `docs/wiki/` (`Button-Boxes.md`, `Scheduled-Macros.md`, `Schedule-Chains.md`, `Sending-Macros.md`, and `Files-and-Data.md` if it says otherwise), `docs/nexus-library-listing.md` and `-tinymce.html` if the page content changes, `docs/in-game-tests.md`, `docs/screenshots.md`, `docs/videos.md`, `docs/images/`, `tools/doc_pictures/scripts/`,
`docs/security-audit.md`, `docs/security-review.md`, `.claude/rules/ui.md`, `.claude/rules/chains-scheduled.md`, `docs/superpowers/plans/2026-12-31-button-boxes-1b.md`.

- [x] **Step 1: Texts.** `tools\localization.ps1 -Write`, then `de`, `fr`, `es` and `pt-br`.
- [x] **Step 2: Docs.** The changelog's button box entry with schedules in place of "can't go in yet". `design.md`: the table (2 built), the decisions above, what was settled while building. The wiki pages. `security-review.md`: a square may name a scheduled item, and nothing read opens its box or turns it on.
- [x] **Step 3: In-game checks,** in BA: **BA14** [P1] on, **Start**, **Send** and **Cancel** from a square; **BA15** [P1] a due box that appears under the pointer while clicking and while turning the camera; **BA16** [P1] a refused send, and a box tucked away while due; **BA17** [P2] in, out, hidden and removed with the schedule on; **BA18** [P3] two button boxes, and a restart; **BA19** [P3] a schedule chain with **Go to stage**.
  BA7 gets the move out of Scheduled. Passed checks on ordinary boxes that the changed `DrawBox` touches (drag, place, hide until due) are marked as a re-test. "What to run next" and "Progress" too.
- [x] **Step 4: Pictures.** New **#186** `button-box-schedule.png`: a due schedule beside a button box, its square gold, another square with its countdown. #180 again with a schedule's square. #182 again only if it looks different. `button-picker.png` isn't touched.
- [x] **Step 5: The clip** `clip-button-boxes.gif` (about 15 s, under 3 MB): buttons dragged into a button box, a square moved to another place, a chain's window opened from its square. Watch all of it, put it on the wiki page, and move its row in `videos.md`; a row under "Clips" in `screenshots.md`.
- [x] **Step 6: Part 1b's plan:** check its 36 steps against the code and tick what was done.
- [x] **Step 7: Check everything:** the build, the tests, `tools\run_audit.ps1 -Tests`, and frame times with no button box, and with 50 squares of which 10 have a running schedule (`docs/performance.md`).
- [ ] **Step 8: Commit,** report to the owner, and ask which review they want. Push and open the PR only after that answer. The body has: saved files (no change), the render-thread budget, Wiki, Pictures, Clips, Advanced options (no), the review and the audit.
