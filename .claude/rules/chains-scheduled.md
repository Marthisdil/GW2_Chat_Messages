---
paths:
  - "src/{ChainSteps,Schedule,ScheduleBoxes,MacroTree}.*"
  - "tests/{Chain,ChainSteps,Schedule,ScheduleBoxes,Scheduled}Tests.cpp"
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
- `src/ScheduleBoxes.*`: the boxes of scheduled macros (`docs/design.md`, "Scheduled macros", "As built:
  the boxes"): the open boxes (`List`), their runs, turns and states (`Tick`, once a second), what Skip
  and Cancel do, the events for the send log, `"scheduled_boxes"` (an untrusted input) and
  `"scheduled_sound"`, the texts (`When`) and when a press counts (`PressGuard`). The time (`Now`) and the
  zone's offset come in from outside. **It can't send, and a turn is used up only by
  `SendEnded(sent)`, Skip, or passing.** `Restart` begins an open box again where it is (a pack's update changed its macro) and logs
  nothing. No Nexus, ImGui or windows.h dependency. Tested by
  `tests/ScheduleBoxesTests.cpp`. `Ui.cpp` draws the boxes (`DrawBox`, sharing
  `DragButtonWindow` with the on-screen buttons), steps them (`StepBoxes`) and acts on a click
  (`ApplyBoxAct`: the only place that may use `ESendFrom::Box` and `BoxStart`); opening one always goes
  through `OpenBox`, which never sends.
