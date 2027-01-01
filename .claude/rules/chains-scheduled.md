---
paths:
  - "src/{ChainSteps,Schedule,ScheduleChain,ScheduleBoxes,Sound,SoundPlayer,MacroTree}.*"
  - "tests/{Chain,ChainSteps,Schedule,ScheduleChain,ScheduleBoxes,Series,SeriesBoxes,Scheduled,Sound,SoundPlayer}Tests.cpp"
  - "src/Ui.cpp"
---

# Chains and scheduled macros

- `src/ChainSteps.*`: chained macros' sending side (`docs/design.md`, "Chained macros"): a chain's
  current step (`Resolve`, `At`, Prev/Next/Start over: `HasPrev`, `HasNext`, `AtLast`, the counter),
  the `"chain_positions"` setting (`Positions`: chain id -> macro id and step), which chain the
  Prev/Next keybinds move (`KeyTarget`: the window last used, else the only one shown) and what a library
  change does to it (`Check`: the current macro gone -> the one now in its place; a chain in the bin
  keeps its step). No Nexus or ImGui dependency. Tested by `tests/ChainStepsTests.cpp`. `Ui.cpp` draws
  the chain window (`DrawChainFace` inside `DrawScreenButtonWindow`), the quick menu's Chains entry
  and its name search (`DrawMenuChains`, `MenuChainMatches`: a click only, never Enter), and runs
  `SyncChainPositions` once after every library change. Only Prev, Next, Start over and "Make this
  the current step" move a chain; every send goes through `SendMacro` and never moves it.
- `src/Schedule.*`: a scheduled macro's schedule: its limits, strict reading of its JSON (an untrusted
  input: anything wrong is "not set", an unknown kind is kept), the typed times (`ParseTyped`) and
  its words (`Title`, `Words`; 12 or 24 hours). No Nexus, ImGui or windows.h dependency. Tested by
  `tests/ScheduleTests.cpp`. Nothing here ever sends: a schedule may only lead to a box the player clicks. `Ui.cpp` draws the node
  (`DrawScheduledNode`), the section (`DrawScheduleSection`) and the question before a move that loses
  something (`DrawSectionMovePopup`, for chains too).
- `src/ScheduleChain.*`: schedule chains' rules (`docs/design.md`, "Schedule chains"): a stage's timer and count, the
  start time, their strict JSON (untrusted: a wrong timer is "not set", a wrong start is written as `{"kind":"unset"}` so it
  never turns into "no start time"), the limits (`Check`, `Why`), the turns (`First`, `Next`, `Join`: which turn a late Start
  stands in for) and the words. A run is only its current turn, so edits never need a list of turns. No Nexus, ImGui or
  windows.h dependency. Tested by `tests/ScheduleChainTests.cpp`. It never sends.
- `src/ScheduleBoxes.*`: the boxes of scheduled macros (`docs/design.md`, "Scheduled macros", "As built:
  the boxes"): the open boxes (`List`), their runs, turns and states (`Tick`, once a second), what Skip
  and Cancel do, the events for the send log, `"scheduled_boxes"` and `"scheduled_box_places"` (where each box was left; both untrusted inputs),
  the texts (`When`) and when a press counts (`PressGuard`). The time (`Now`) and the
  zone's offset come in from outside. **It can't send, and a turn is used up only by
  `SendEnded(sent)`, Skip, or passing.** `Restart` begins an open box again where it is (a pack's update changed its macro) and logs
  nothing. No Nexus, ImGui or windows.h dependency. Tested by
  `tests/ScheduleBoxesTests.cpp`. `Ui.cpp` draws the boxes (`DrawBox`, sharing
  `DragButtonWindow` with the on-screen buttons), steps them (`StepBoxes`) and acts on a click
  (`ApplyBoxAct`: the only place that may use `ESendFrom::Box` and `BoxStart`); opening one always goes
  through `OpenBox`, which never sends. **An item with a square in a shown button box** has its box drawn beside that button box (`docs/design.md`,
  "Button boxes", "Schedules"): `List` knows nothing of squares, and only **Cancel** turns a schedule off. **Schedule chains' boxes** are in the same `List` (`Box::Series`; `OpenSeries`, `SyncSeries`,
  `GoToStage`, `StageNow`, `SeriesToJson`/`SeriesFromJson` for `"schedule_chain_boxes"`, an untrusted input): one box for the whole chain, whose run is only
  its current turn. Tested by `tests/SeriesBoxesTests.cpp`. In `Ui.cpp`: `BoxStage` and `BoxStageLines` (texts, once a second), `DrawGoToStage`, and
  `s_BoxSend` (which box started the send under way: only `ApplyBoxAct` sets it, so a **Send now** never counts for a box). `ApplyBoxAct` sends the stage
  `StageNow` gives, and nothing when that isn't the one that was drawn at the press.
- `src/Sound.*`: the scheduled macros' sounds (`docs/design.md`, "Sounds for scheduled macros"): the names
  they're saved under (ids that never change, or `file:` and a file name), a macro's choice (`Choice`: as in General, on, off) and
  its `"sound"` field, General's three settings, which sound plays (`Resolve`), one sound for boxes due together
  (`Spacing`), the WAV reader with its limits and the volume. Names and files are untrusted inputs: **a name never becomes a path**, and
  a wrong one costs only the sound, never the schedule. No Nexus, ImGui or windows.h dependency. Tested by `tests/SoundTests.cpp`.
- `src/SoundPlayer.*`: the thread that plays them, the only place that uses `waveOut`, Windows' sound files and the
  registry's default sound. Everything but `Shutdown` returns at once, so the render thread may call it. One sound at a time: a new
  one replaces the one before. `Shutdown` runs right after `Ui::Shutdown`. No Nexus or ImGui dependency (the log
  comes in with `SetLog`). Tested by `tests/SoundPlayerTests.cpp` with made-up files and a made-up device, and with
  real files in `build\tests\sounds`. The player's own files (`SetFolder`: `<addon>\sounds`) are listed first (`ReadFolder`: no folders, no links,
  200 at most), and a `file:` name is only looked up in that list: **the path that's opened is made from the listed file's name**.
  **The thread never touches a network drive** (`OnNetwork`, asked before the folder is listed and before Windows' default sound is
  opened; SEC-087): a call to one that stopped answering can't be ended, not with `CancelSynchronousIo` either, and `Shutdown` waits for the
  thread. Every new file it opens needs that check, and long work asks `GiveUp` in between. `Ui.cpp`: `DrawSoundPicker` with `DrawSoundList` (both lists and
  **Play**), `DrawScheduleSound` (a macro's row) and `DrawScheduledSoundOption` (General's). **A changed sound never ends
  a run** (`Schedule::SameTimes` leaves it out, and a pack's update doesn't restart a box for it), and nothing here sends or skips a turn.
