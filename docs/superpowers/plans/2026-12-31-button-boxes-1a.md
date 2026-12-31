# Button Boxes, Part 1a: Implementation Plan (todo section 1, item f)

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** A small window on the screen that holds macros, folders and chains as coloured squares, each doing what its on-screen button does.

**Architecture:** `ButtonBoxes` holds the rules without ImGui: the saved list, the limits, the grid, the label, and where windows go.
`Ui.cpp` draws the boxes and lets the present folder and chain windows open beside a square. A macro's square sends through `SendMacro`, as its
button does. The sending code isn't touched.

**Tech Stack:** C++17, MSVC, nlohmann json, Dear ImGui 1.80, Nexus API 6.

**Spec:** `docs/design.md`, "Button boxes" (approved 2026-12-30), with "On-screen buttons" and "Chained macros", which it builds on.

**Three pull requests, released together** (owner, 2026-12-31: the design's first one is split in two):

| PR | Branch | Holds |
|---|---|---|
| **1a (this plan)** | `feature/button-boxes` | The boxes, squares, dragging, **Add...**, colours and letters |
| 1b | `feature/button-box-symbols` | The 298 symbols, the icon font, the symbol list, the credits |
| 2 | `feature/button-box-schedules` | Scheduled macros and schedule chains, and the clip (about 15 seconds) |

1b and 2 get their own plans once the one before is merged. Opus, effort high.

## Decisions the design leaves open

1. **The 50 places.** Today a hidden button also takes one of the 50 saved entries. Every button dragged into a box leaves such an entry behind, so 25 squares would
   use all 50. From now on only what the design lists counts (shown buttons, squares, open schedule boxes). When the saved list is full, the oldest
   hidden entry is dropped to make room; only its remembered place is lost.
2. **Moving is free.** A button dragged into a box, or a square taken out as a button, uses the place it already had, so it works at 50 of 50.
3. **A macro moved into a chain, Scheduled or a schedule chain loses its squares,** as its on-screen button is hidden today. The question before the move says so:
   "Its squares in button boxes are removed." Deleting an item asks nothing new: its square stays, greyed, and works again after a restore.
4. **A drop counts only on a button box the player can see at the pointer.** With another window of ours in front of it there, it doesn't light up or take the drop.
5. **The symbols' private characters** (U+E000 on) are read and kept in a label from the start, but 1a draws the default label for them.

## Global Constraints

- x64, C++17, builds with v143 and v145. ImGui stays 1.80. No new submodule or library.
- `Sender`, `SendPlan`, `Hotkeys`, `Placeholders`, `ChatLine`, `PasteRules`, `Clipboard` and `TextInput` aren't touched. No message is stopped.
- Sending only through `SendMacro`: `ESendFrom::Button` from a macro's square. Opening, tucking away, adding and moving never send.
- A click counts only when the press began on the same square and the square still stands for the same item. A drag never sends.
- Limits: 10 button boxes; 50 places shared; name 1 to 40 characters; label 1 to 3; columns 1 to 10 (4); square 28 to 56 px (40).
- Saved: `"button_boxes"` in `settings.json`, **additive**. `macros.json` doesn't change. Exports, share codes and packs leave boxes out.
- Not behind Advanced options. Everything works the same with the box off and on.
- Schedules stay out until part 2: their boxes can't be dragged in, and **Add...** doesn't list them.
- Frame rate: nothing while there's no button box. No walk of the library per frame. Saving only on a change, and for a drag when it ends.
- Every text goes through `T`, `TX` or `TR`; `tools\localization.ps1 -Write`, then `de`, `fr`, `es` and `pt-br` in this PR.
- Sizes in `Ui.cpp` go through `Px()` or are measured.
- "The tests" are `tools\run_tests.ps1`, exit code 0. "The build" is the local Release build in `CLAUDE.md`, without new warnings.
- `docs/todo.md` isn't edited here (Sonnet session). In-game session letter **BA** (check it's still free), picture ids from **#180**.

## Review Focus

1. **Many buttons hidden over time.** 50 saved entries, most of them hidden: a drag into a box or a new button still works (task 1).
2. **A box behind the library window.** A button let go there, over a box that can't be seen, stays a button (task 2, `DropTarget`).
3. **Everything is hidden in the middle of a drag** (loading screen, the keybind, or the item was deleted). The drag ends, nothing is moved or sent, and the
   square is where it was (task 2, `DragGoesOn`).
4. **A small screen after a large one.** Ten columns of 56 px squares at the largest text size: fewer columns are drawn, the whole box stays on the screen, and the
   saved number of columns doesn't change (task 2, `MakeGrid`).
5. **A name without letters, or in a script the font lacks.** The square still shows something: a dot at worst (task 2, `DefaultLabel`).

---

### Task 1: The list, its JSON and the places

**Files:**
- Create: `src/ButtonBoxes.h`, `src/ButtonBoxes.cpp`, `tests/ButtonBoxesTests.cpp`
- Modify: `src/OnScreenButtons.cpp` (`List::SetShown`), `tests/OnScreenButtonsTests.cpp`, `GW2_Chat_Messages.vcxproj`, `tools/run_tests.ps1`, `tests/TestMain.cpp`, `.claude/rules/ui.md` (entry and `paths:`)

**Interfaces (produces), namespace `ButtonBoxes`:**

```cpp
using QuickWindow::Vec; using QuickWindow::Spot;
constexpr const char* kSetting = "button_boxes";
constexpr size_t kMaxBoxes = 10, kMaxName = 40, kMaxLabel = 3; // characters, not bytes
constexpr int kMinColumns = 1, kMaxColumns = 10, kDefaultColumns = 4;
constexpr int kMinSquare = 28, kMaxSquare = 56, kDefaultSquare = 40;

struct Square { uint64_t Id = 0; std::string Label, Colour; };   // empty: Default
struct Box { uint64_t Id = 0; std::string Name; bool Shown = true, Locked = false, ShowName = true;
             int Columns = kDefaultColumns, SquarePx = kDefaultSquare; Spot Place; std::vector<Square> Squares; };
enum class EAdd { Added, AlreadyThere, Full, Locked, NoBox };

std::string CleanName(const std::string&);  // no control characters, trimmed, cut to kMaxName; may be empty
std::string CleanLabel(const std::string&); // no control or invisible characters, cut to kMaxLabel

class List {
public:
    void FromJson(const nlohmann::json&);
    nlohmann::json ToJson() const;
    const std::vector<Box>& Boxes() const;
    const Box* Find(uint64_t aBox) const;
    size_t CountSquares() const;                     // hidden boxes' too
    bool HasItem(uint64_t aItem) const;
    bool AddBox(uint64_t aNewId, const std::string& aName);         // false: 10 already, id 0 or taken, empty name
    bool RemoveBox(uint64_t aBox);
    EAdd Add(uint64_t aBox, uint64_t aItem, size_t aAt, size_t aOthers); // aOthers: places taken outside the boxes
    bool Take(uint64_t aBox, uint64_t aItem);        // false when locked or not there
    bool RemoveItem(uint64_t aItem);                 // from every box, locked or not
    bool Move(uint64_t aBox, uint64_t aItem, size_t aGap);          // false when locked or nothing changes
    bool SetLook(uint64_t aBox, uint64_t aItem, const std::string& aLabel, const std::string& aColour);
    bool Rename(uint64_t, const std::string&); bool SetShown(uint64_t, bool); bool SetLocked(uint64_t, bool);
    bool SetShowName(uint64_t, bool); bool SetColumns(uint64_t, int); bool SetSquarePx(uint64_t, int);
    bool SetPlace(uint64_t, const Spot&);
    uint64_t Gen() const;
};
```

`Move`'s and `Add`'s position is a gap: 0 is before the first square, `size()` after the last. A gap beside the square itself changes nothing.

- [x] **Step 1: Write the failing tests** in `tests/ButtonBoxesTests.cpp` (`RunButtonBoxesTests`):
  - `RoundTrip`: the design's JSON example is read and written back equal; a **Default** look writes no `"label"` or `"colour"`; a box never moved writes no `"x"`.
  - `WrongJson`: `null`, `{}`, `"x"` and `5` give no boxes. Entries `7`, `{}`, `{"id":"zz"}`, id 0, a repeated id and the 11th are skipped. Wrong name → `"Button box"`.
    `"columns"` 0, 11, 4.5 and `"4"` → 4; `"square"` 27, 57 and `null` → 40; `"shown": 1` → true; `"locked": "yes"` → false. `"x": 1e300` → no place.
  - `WrongSquares`: `"squares": {}` → none; squares without an id or with a repeated one are skipped; 60 squares over two boxes → 50 in all.
  - `Labels`: `"ABCDE"` → `"ABC"`; `"A\nB"` → `"AB"`; zero-width and direction marks go; `"\uE005"` stays; `"éèêë"` → 3 characters; broken UTF-8 → no crash, valid UTF-8 out. Colour `"mauve"` is kept and written back.
  - `Limits`: the 11th `AddBox` is false. With 10 squares: `Add(..., 39)` → `Added`, `Add(..., 40)` → `Full`.
  - `AddAndMove`: the same item twice in one box → `AlreadyThere`, in two boxes → `Added` with separate looks. Squares A B C: `Move(A, 3)` → B C A; `Move(B, 1)` and `Move(B, 2)` on A B C → false.
  - `LockedBox`: `Add` → `Locked`; `Move` and `Take` → false; `RemoveItem` → true.
- [x] **Step 2: Change the test for the places** in `tests/OnScreenButtonsTests.cpp`: with 50 entries of which one is hidden, `SetShown(0xffff, true)` is `Changed`, the hidden entry is gone and
  `Entries().size()` is 50. With 50 shown it's still `Full`. A hidden entry shown again with `aOthers = 50` is `Full` and stays hidden.
- [x] **Step 3: Run the tests.** Expected: the test build fails, `ButtonBoxes.h` isn't there.
- [x] **Step 4: Implement.** `List::SetShown` compares `CountShown() + aOthers` with `kMaxButtons`, for an entry that comes back too. Read ids and places as
  `OnScreenButtons.cpp` does. That code is in its anonymous namespace: move `ParseId`, `ReadNumber`, `ReadBool` and `ReadPlace` to `src/SavedPlace.h` as inline functions and use them from both.
- [x] **Step 5: Run the tests.** Expected: exit code 0.
- [x] **Step 6: Commit** `Add the button boxes' list and its saved form`.

### Task 2: Looks and geometry

**Files:** Modify `src/ButtonBoxes.h`, `src/ButtonBoxes.cpp`, `tests/ButtonBoxesTests.cpp`.

**Interfaces (produces):**

```cpp
using CanDraw = std::function<bool(uint32_t)>;
std::string DefaultLabel(const std::string& aName, const CanDraw&);                 // "WvW Rally" -> "WR", "Heal" -> "He"
std::string LabelOf(const Square&, const std::string& aName, const CanDraw&);       // the chosen one, else the default
bool DarkText(float r, float g, float b);                                           // black reads better than white (WCAG contrast)

struct Rect { Vec Min, Max; };
struct Grid { int Columns = 1, Rows = 1; float Square = 0, Gap = 0; Vec Size; };
Grid   MakeGrid(size_t aCount, int aColumns, float aSquare, float aGap, float aMaxWidth); // an empty box: one square's room
Rect   SquareRect(const Grid&, size_t aIndex);                                      // from the grid's top left
size_t GapAt(const Grid&, size_t aCount, Vec aPoint);                               // the nearest gap, 0..aCount

Vec BesidePos(const Rect& aBox, float aRowTop, Vec aTallest, const std::vector<Rect>& aOpen, Vec aScreen, float aGap);

struct WindowAt { uint64_t Box = 0; bool Dragged = false; };                        // under the pointer, front to back
uint64_t DropTarget(const std::vector<WindowAt>&);                                  // the front one that isn't dragged; 0: none

struct DragFacts { bool ButtonDown = true, Drawn = true, ItemThere = true, Locked = false; };
enum class EDrag { GoesOn, LetGo, Cancelled };
EDrag DragGoesOn(const DragFacts&);                                                 // Cancelled wins over LetGo
```

- [x] **Step 1: Write the failing tests:**
  - `DefaultLabels`: `"WvW Rally"` → `"WR"`; `"Heal"` → `"He"`; `"  two  words here"` → `"tw"`; `"x"` → `"x"`; `""` and `"???"` with a font that lacks `?` → `"•"`; `"Été chaud"` → `"Éc"`; `"集合 地点"` with a font that lacks it → `"•"`.
  - `ChosenLabels`: `"WP"` stays; `"\uE005"` and a label the font lacks give the default; `"W\uE005"` gives `"W"`.
  - `TextOnColours`: `DarkText` is true for every colour in `FolderColours::Palette()` and for white, false for black and `(0.2, 0.2, 0.5)`.
  - `Grids`: 6 squares, 4 columns → 2 rows; 10 columns of 56 with gap 4 in 300 → 5 columns; a width of 10 → 1 column; 0 squares → 1 by 1.
  - `Gaps`: left half of square 0 → 0, right half → 1; right of the last in a full row → the end of that row; below the last row → `aCount`.
  - `Beside`: room on the right → `Max.X + gap`, top at `aRowTop`; at the right edge → left; two open windows → below them; that column full → the next one out; always inside the screen, also for a window taller than it.
  - `Drops`: `{dragged, box 5}` → 5; `{dragged, 0, box 5}` → 0; `{dragged}` → 0.
  - `Drags`: `Drawn`, `ItemThere` false or `Locked` true → `Cancelled`, also with the button up; the button up alone → `LetGo`.
- [x] **Step 2: Run the tests.** Expected: the test build fails.
- [x] **Step 3: Implement.** The dot is `•`; when the font lacks it too, `.`.
- [x] **Step 4: Run the tests.** Expected: exit code 0.
- [x] **Step 5: Commit** `Add the button boxes' labels, grid and placing rules`.

### Task 3: A box on the screen, with macros

**Files:** Modify `src/Ui.cpp` (after `DrawFolderWindow`; the **New** menu; loading, `Ui::Shutdown`, `Ui::RenderQuickAccessMenu`).

**Interfaces:**
- Consumes: tasks 1 and 2; `ButtonRefOf`, `ButtonStateOf`, `ScreenButtonTooltip`, `DragButtonWindow`, `RightClickedHere`, `GripHandle`, `kButtonWinFlags`.
- Produces: `ButtonBoxes::List s_ButtonBoxes`; `void SaveButtonBoxes()`; `size_t PlacesOutside()` (shown buttons and open schedule boxes); `bool ButtonBoxesShown()`;
  `struct BoxView { ButtonWin Win; ButtonBoxes::Rect Drawn; ... }` by box id, with each square's label cache; `void DrawButtonBoxes(const Here&)`, called from `DrawScreenButtons` before `ApplyChainKey`.

- [x] **Step 1: Places.** `SetScreenButton` passes open boxes plus `CountSquares()`; `OpenBox` passes `CountShown()` plus `CountSquares()`. Both "full" texts become one: "You can have up to
  %d things on the screen: on-screen buttons, squares in button boxes and scheduled macros' open boxes. Take one away first, then add \"%s\"."
- [x] **Step 2: Early exits.** `DrawScreenButtons` returns early, and the Quick Access menu leaves out **Hide on-screen buttons**, only when there's no shown button and no shown button box either.
  `ButtonRefOf`'s map also holds the squares' ids, and is rebuilt when `s_ButtonBoxes.Gen()` changes.
- [x] **Step 3: Draw a box:** window `###chatmsg_btnbox_<id>`, `kButtonWinFlags`, unseen for `kAppearFrames`. The grip and the name, or the grip alone at the left of the squares. Each square: colour, label (made smaller when too wide), corner mark
  for folders and chains, `StateOf`'s dimmed and greyed. A label is drawn in the text font when it has every character, else in `SymbolFont`. An empty box says "Drag a button here, or right-click > Add...".
- [x] **Step 4: A macro's click.** Note the item's id at the press. At the release, send only when `PressStartedIn` holds, the id is the same, no drag began in this press and `Acts(state)`: `CloseFolderWindow(); SendMacro(*item, ESendFrom::Button);`
- [x] **Step 5: Tooltip and menus.** A square's tooltip: `ScreenButtonTooltip` with its last line replaced ("Click to send it." or "Click to open it.", and "Drag it to move it." while unlocked). Right-click a square: **Open in the
  library**, **Change look...** (task 6), **Take out of the box**, **Remove from the box**, then the box's own menu: **Add...** (task 5), **Rename...**, **Look...**, **Lock** / **Unlock**, **Hide this button box**, **Remove this button box...**. Acts are applied after drawing.
- [x] **Step 6: The pop-ups.** **Rename...** (**Rename** is greyed while the name is empty), **Look...** (columns, square size, **Show the name**, with live effect), and **Remove this button box...** with **Turn them into buttons**, **Take them off the screen** and **Cancel**. Turning them
  into buttons takes the squares out one by one, each a step of `Px(30)` from the last, starting where the box was. An item that's gone, or has a shown button, gets none.
- [x] **Step 7: New > Button box...:** a name and **Create**, and below it the list of boxes with **Shown** and **Remove...**. **Create** shows all buttons again when they were hidden. At 10 boxes it's greyed, with the reason on hover.
- [x] **Step 8: Build, run the tests, and look at it** with a `tools/doc_pictures` script: make a box, hide and show it, rename it, change its columns, remove it.
- [x] **Step 9: Commit** `Draw button boxes and send from a macro's square`.

### Task 4: Folders and chains open beside a box

**Files:** Modify `src/Ui.cpp` (`FolderWin`, `OpenFolderWindow`, `DrawFolderWindow`, `DrawScreenButtonWindow`, `DrawScreenButtonContext`, `DrawScreenButtons`, `ButtonsNotDrawn`).

**Interfaces (produces):**
- `OpenFolderWindow(uint64_t aItem, uint64_t aBox = 0)`; `FolderWin::BoxId`, with the anchor taken from the square's box when it isn't 0.
- `struct SquareWin { uint64_t Item, Box; ButtonWin Win; QuickWindow::Vec Offset; bool Placed; };` and `std::vector<SquareWin> s_SquareWins` (open chain windows, not saved).
- `DrawScreenButtonWindow(..., const QuickWindow::Vec* aAt)`: with a place, there's no grip, no title drag, no **Lock** or **Hide**, and nothing is saved.
- `ButtonWin::PulseUntil`: a gold border until then, for pointing a window out.

- [x] **Step 1: The folder window** from a square: beside the whole box, level with the square's row. The second click closes it. It closes as today, and when its square or box goes.
- [x] **Step 2: Chain windows** from a square: placed once with `BesidePos`, kept as an offset from the box, moved only with it or to stay on the screen. The second click tucks it away. Clicks inside go through the same code
  as a normal chain window's: take the `switch` over `chainAct` out of `DrawScreenButtons` as `ApplyChainAct(const Node&, EChainAct, OnScreenButtons::EState)` and call it from both.
- [x] **Step 3: One window per item.** When the item has a shown normal button, or its window is open beside another box, a click only sets `PulseUntil` there. This goes for folders and chains, not macros.
- [x] **Step 4: The keybinds.** Open square windows join `s_ChainWinsShown`, and a click on one sets `s_ChainKeyLast`.
- [x] **Step 5: Build, run the tests, and look at it:** two chains and a folder open at once, near the left, right and bottom edges; hide the box with a chain open.
- [x] **Step 6: Commit** `Open folders and chains beside their button box`.

### Task 5: Dragging and Add...

**Files:** Modify `src/Ui.cpp` (`DrawScreenButtonWindow`, the task 3 code, `ButtonPickerState`, `DrawButtonPicker`, `PickForButton`).

**Interfaces (produces):** `struct BoxDrag { uint64_t Item, FromBox; bool Moved; ... } s_BoxDrag` (`FromBox` 0: a normal button); `uint64_t BoxUnderPointer(ImGuiID aDraggedWindow)`, which fills
`DropTarget`'s list from ImGui's windows, front to back, only while something is dragged; `ButtonPickerState::Box` (0: the library's own picker).

- [x] **Step 1: A button into a box:** while a normal button's or chain window's grip or title is dragged, the box from `BoxUnderPointer` lights up and a line shows the gap from `GapAt`. Letting go calls `Add` with `PlacesOutside() - 1`, then `HideScreenButton`; the button's
  saved place is the one from before the drag. `AlreadyThere`: the square pulses and the button goes back. A locked box doesn't light up.
- [x] **Step 2: A square within its box, or to another one:** a press past ImGui's drag threshold starts it, and the square follows the pointer. In its own box: `Move`. In another: `Add` with the look kept, then `Take`; `AlreadyThere` leaves both as they are.
- [x] **Step 3: A square out of its box:** let go elsewhere, it becomes a normal button there: `Take`, then `SetScreenButton` and `SetPlace`. With a shown button already, or an item that's gone, only the square goes. **Take out of the box** does the same beside the box.
- [x] **Step 4: Ends of a drag:** `DragGoesOn` decides each frame, and `ButtonsNotDrawn` cancels a drag. After any drag the release never clicks, also back on its own square.
- [x] **Step 5: Add...:** the picker opens from the box with `Box` set. It has no Scheduled part, "is in this box" in place of "has a button", and a pick calls `Add` at the end. It leaves normal buttons and the library's selection alone.
- [x] **Step 6: Build, run the tests, and look at it** with scripts: button in, reorder, square out, box to box, a drop over the library window in front of a box, a locked box, 50 of 50 places.
- [x] **Step 7: Commit** `Drag buttons into and out of button boxes`.

### Task 6: Change look...

**Files:** Modify `src/Ui.cpp`.

- [x] **Step 1: The pop-up:** **Default** and the eight folder colours as the folder colour picker draws them, a **Letters** box (cut by `CleanLabel` as it's typed), the square as it will be, **Default look** and **Close**. It works on (box id, item id), and closes when either goes. The
  symbols follow in 1b, so nothing here says "symbol" yet.
- [x] **Step 2: Default colour:** a folder's or chain's own colour, else the first line's channel colour (`FirstChannel`; a chain: its first macro's).
- [x] **Step 3: Saving:** on a colour's click, and for letters when the box is left or the pop-up closes, not at every key.
- [x] **Step 4: Build, run the tests, look at it** at two text sizes. **Commit** `Let the player change a square's colour and letters`.

### Task 7: Moves, texts, docs and the checks

**Files:** `src/Ui.cpp` (`LosesOnMove`, `MoveLossLines`, the `EAction` move), `localization/*.json`, `CHANGELOG.md`, `docs/design.md`, `docs/wiki/` (new `Button-Boxes.md`; `Home.md`, `_Sidebar.md`, `Sending-Macros.md`, `Chained-Macros.md`, `Files-and-Data.md`),
`docs/in-game-tests.md`, `docs/screenshots.md`, `docs/images/`, `tools/doc_pictures/scripts/`, `docs/security-audit.md`, `docs/security-review.md`.

- [x] **Step 1: Moves.** A macro with squares moved into a chain, Scheduled or a schedule chain: `LosesOnMove` is true, `MoveLossLines` adds "Its squares in button boxes are removed.", and the move calls `RemoveItem` and saves.
- [x] **Step 2: Texts.** `tools\localization.ps1 -Write`, then all four languages.
- [x] **Step 3: Docs.** `design.md`: the split into three and the five decisions above, "built" for what is. The changelog, and the wiki page linked from Home and the sidebar in the same order. `ButtonBoxes` goes into area A and the list of untrusted inputs.
- [x] **Step 4: In-game session BA:** a click on each kind of square; camera drags over a box, left and right button; a drag that ends on its own square; a loading screen during a drag; two text sizes; a resolution change; Advanced options off and on. The first four are [P1].
- [x] **Step 5: Pictures:** a box with its name and one without, **Look...**, **Change look...**, **New** > **Button box...**, a chain open beside a box. Run again every picture that shows the **New** menu.
- [x] **Step 6: Check everything:** the build, the tests, `tools\run_audit.ps1 -Tests`, and a frame-time comparison with no box and with 10 boxes of 5 squares (`docs/performance.md`). Expected: no difference without a box.
- [ ] **Step 7: Commit, push and open the PR** after asking the owner about the code review and quick audit. The body has: saved files (additive), the render-thread budget, Wiki, Pictures, Clips (in part 2) and Advanced options (no).

---

## What was built differently

- **`.claude/rules/ui.md`** (task 1) has no entry for `src/ButtonBoxes.*` and `src/SavedPlace.h` yet: the edit was blocked and waits for the owner's OK.
- **`SavedPlace.h`** holds the saved place's JSON, which `OnScreenButtons` and `ButtonBoxes` share.
- **`MakeGrid`** also takes the largest height: a box that's too tall for the screen gets more columns, and never more than it has squares.
- **`List::MoveTo`** moves a square between two boxes. **Add** and **Take** together would refuse when all 50 places are taken.
- **`Beside`, `KeepBeside` and `NeedsNewPlace`** place the windows beside a box. One that the screen's edge pushes over its box gets a new place once the box is let go of.
- **A new box** that was never moved starts a little above the place new on-screen buttons get, so the two don't cover each other.
- **Default letters** leave out signs, so `(WvW) Rally` gives `WR`.
- **Add...** stays open after a pick, and has **Close** in place of **Cancel**.
- **A chain window** opened by a click on its square comes to the front once, and its right-click menu keeps **Start over**.
- **A folder's list** that's open beside another box closes and opens beside this one, instead of pulsing.
- **A square let go of over a locked button box** goes back where it was. A button let go of there stays where it's dropped.
- **Translations** were filled in with each task, not all at the end.
