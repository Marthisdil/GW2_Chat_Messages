# Button Boxes, Part 1b: Implementation Plan (the 298 symbols)

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** A square in a button box can show one of 298 symbols, picked from a list with search in **Change look...**.

**Architecture:** A script turns 249 icons from game-icons.net into a font that's built into the DLL and loaded through Nexus, as the character picker's font is.
`BoxSymbols` holds the list, the search and the saved recent symbols, without ImGui. `Ui.cpp` draws the list and the symbols. A picked symbol is an ordinary
`"label"` of one character, so `ButtonBoxes` and its saved form don't change.

**Tech Stack:** C++17, MSVC, nlohmann json, Dear ImGui 1.80, Nexus API 6; Python 3 with fontTools for the script only.

**Spec:** `docs/design.md`, "Button boxes": "Game symbols", "The symbol list", "Saved files", "Rules for the build". The icons: `docs/reference/button-box-symbols.md`.

**Branch:** `feature/button-box-symbols`, from `main` at `58a4a2e`. Part 2 (schedules, the clip) isn't in this plan.

## Checked before writing this (2026-12-31)

- All 249 icons are at the pinned commit. One folder isn't spelled as its artist in the list: HeavenlyDog's is `heavenly-dog`.
- Each file is 512 by 512 and has two paths: the black background `M0 0h512v512H0z`, always the same, and one white shape. No transforms, strokes or even-odd fills. 0.4 MB in all.
- The 49 shapes are all in the character picker's table and font.
- `license.txt` at that commit names all ten artists, and asks for "Icons made by {author}". CC BY 3.0, section 4, asks for the author, the title, a link to the licence, and a note
  of the change. The design's credits table covers that.
- fontTools isn't on this PC, so `tools/build_symbol_font.py` couldn't run either.

## Decisions the design leaves open

1. **The list gets a file of its own,** `src/BoxSymbols.*` with `src/BoxSymbolTable.cpp`, not `src/ButtonBoxes.*` as the design says: it's long, and it's about something else.
2. **One symbol alone is a symbol, however it got there.** With ♥ typed in the letters box, the next opening of **Change look...** shows the box empty and ♥ marked in the list. Nothing
   extra is saved. Together with letters ("A♥") it's letters.
3. **With a corner mark, the icon is a little smaller** and moves away from the mark, so the two don't run into each other. Letters stay as they are.
4. **While a search is typed,** the **Recent** row isn't shown (its symbols would be there twice), and a click on a heading does nothing.
5. **A symbol's number in a macro's name** is never drawn as a symbol: default labels leave private characters out.
6. **The font's size in Nexus' texture is 48 px.** The biggest square needs about 44 at the base text size. Task 1 measures what it costs; if it looks poor in the list or on the biggest squares, 40 or 56.

## Global Constraints

- x64, C++17, builds with v143 and v145. ImGui stays 1.80. No new submodule or library in the DLL. Nothing in `vendor/` is edited.
- `Sender`, `SendPlan`, `Hotkeys`, `Placeholders`, `ChatLine`, `PasteRules`, `Clipboard`, `TextInput`, `CharTable.cpp` and `symbols.ttf` aren't touched. Nothing here sends.
- An icon's number (U+E000 to U+E0F8, in the list's order) is saved: never changed or used again; new icons go at the end.
- Saved: `"button_box_symbols"` in `settings.json`, **additive**: `{"recent": ["★"], "folded": ["other", "shapes"]}`. `"button_boxes"` and `macros.json` don't change.
- Text boxes: the search goes through `InputString` (so `ForgetOldUndo` and `DropBrokenUndo`: SEC-093, SEC-094). The letters box, which a pick empties, keeps `NoUndoRedo` (SEC-092).
- Not behind Advanced options. Everything works the same with the box off and on.
- Frame rate: the list is only built while **Change look...** is open, and again only when the search or a fold changes. A square's look stays cached (`UpdateSquareLook`).
- Every text goes through `T`, `TX` or `TR`, in all four languages. The symbols' names are English only (as in the character picker).
- Sizes in `Ui.cpp` go through `Px()` or are measured.
- "The tests" are `tools\run_tests.ps1`, exit code 0. "The build" is the local Release build in `CLAUDE.md`, in this worktree only, without new warnings.
- `docs/todo.md` isn't edited (Sonnet session). In-game checks go on from **BA11**, picture ids from **#185**.

## Review Focus

1. **Nexus builds its fonts again while Change look... is open** (another addon loads, the text size changes): the default label for a moment, no crash, then the symbol again (task 2).
2. **The icon font isn't there at all:** squares show the default label, the saved symbol stays, and the list says so instead of showing empty cells (tasks 2 and 4).
3. **`"button_box_symbols"` edited by hand or from another version:** wrong types, 1,000 entries, numbers that aren't in the list, unknown groups (task 3, `ReadsUntrusted`).
4. **Type in a box, pick a symbol, click the box, Ctrl+Z,** in the letters box and in the search: nothing happens, no crash (task 4, the SEC-092 step lists).
5. **A small screen or the biggest text size:** the pop-up is never taller than the screen, and **Default look** and **Close** stay reachable (task 4).

---

### Task 1: The table and the icon font

**Files:**
- Create: `src/BoxSymbols.h`, `src/BoxSymbolTable.cpp`, `src/BoxSymbols.cpp`, `tests/BoxSymbolsTests.cpp`, `tests/FontFile.h`, `tools/build_icon_font.py`, `resources/fonts/game-icons.ttf`
- Modify: `tests/CharPickerTests.cpp` (`FontHas` moves to `FontFile.h`), `tests/TestMain.cpp`, `tools/run_tests.ps1`, `GW2_Chat_Messages.vcxproj`, `docs/reference/button-box-symbols.md` (each icon's number, the folder note), `.claude/rules/ui.md`, `.claude/rules/resources.md`

**Interfaces (produces), namespace `BoxSymbols`:**

```cpp
struct Symbol { uint32_t Cp; const char* Name; const char* Icon; const char* Artist; }; // Icon, Artist: nullptr for the shapes
struct Part   { const char* Label; const Symbol* Symbols; size_t Count; };              // Label: TX text; nullptr: no small heading
struct Group  { const char* Key; const char* Label; const Part* Parts; size_t Count; bool StartsFolded; };
const Group* Groups();
size_t       GroupCount();               // 10
const Symbol* Find(uint32_t aCp);        // nullptr: not in the list
bool          IsIcon(uint32_t aCp);      // drawn with the icon font
uint32_t      SymbolOf(const std::string& aLabel); // the label is exactly one symbol of the list; else 0
```

Group keys, never changed: `calls`, `wvw`, `pvp`, `pve`, `raids`, `fractals`, `roleplaying`, `fighting`, `other`, `shapes`. The last two start folded. The shapes' names come from `CharPicker::Find`.

- [ ] **Step 1: Write the failing tests** (`RunBoxSymbolsTests`):
  - `Table`: 298 symbols, 249 of them icons; 111 in the first eight groups, 138 in `other` in seven parts, 49 in `shapes`. Icons are `0xE000 + i` in the table's order; no number, name or icon twice. Names are plain ASCII.
  - `MatchesTheList`: each row of `docs/reference/button-box-symbols.md` (number, name, icon, artist, under its heading) is the table's, in the same order, and the other way round.
  - `Pinned`: `Find(0xE000)` is Flag, `0xE00C` Castle, `0xE0F8` Exit. A change of these breaks saved labels.
  - `Fonts`: `FontHas` finds every icon in `game-icons.ttf` and every shape in `symbols.ttf`; `game-icons.ttf` has no `A` and no `0xE0F9`; `CharPicker::Find` knows no icon.
  - `SymbolOf`: `"★"` and `"\uE005"` give their numbers; `""`, `"A"`, `"★★"`, `"A★"` and `"\uE0F9"` give 0.
- [ ] **Step 2: Run the tests.** Expected: the test build fails.
- [ ] **Step 3: Write the table** with a throwaway script from the reference list, then the lookups.
- [ ] **Step 4: Write `tools/build_icon_font.py <bare clone>`.** It reads the table's `{0xE..., "name", "icon", "artist"}` rows, and each `<folder>/<icon>.svg` with `git cat-file --batch` at the pinned commit, so the content is the commit's by its hash.
  It stops when a file isn't exactly the known background and one white path. Font: 2048 units per em, ascent 2048 and descent 0 (so an icon fills its line exactly), scale 4, y flipped, curves through `Cu2QuPen` (at most 1 unit off), every advance 2048,
  fixed dates, name "Chat Game Icons" with the artists, the source and the licence in its name table. `--credits` prints the artists with their icons' names, wrapped at 100, for the notices.
- [ ] **Step 5: Get the tools and the source** (on the owner's OK): fontTools in `build\venv`, and one bare fetch of the pinned commit into `build\game-icons.git`. Both are ignored by git and removed at the end. Run the script twice: the two files are the same, byte for byte.
- [ ] **Step 6: Run the tests.** Expected: exit code 0.
- [ ] **Step 7: Look at all 249** in one picture drawn from the font at 48 and 24 px, next to the SVGs' own shapes: no hole filled in, none upside down or cut off.
- [ ] **Step 8: Commit** `Add the button boxes' symbol list and icon font`.

### Task 2: Load the font and draw symbols on squares

**Files:**
- Create: `src/EmbeddedFont.h`, `src/EmbeddedFont.cpp`, `src/IconFont.h`, `src/IconFont.cpp`
- Modify: `src/SymbolFont.cpp`, `src/resource.h` (`IDR_ICON_FONT 402`), `src/GW2_Chat_Messages.rc`, `src/entry.cpp`, `src/ButtonBoxes.cpp` (`DefaultLabel`), `tests/ButtonBoxesTests.cpp`, `src/Ui.cpp` (`SquareCanDraw`, `SquareLook::Glyph`, `UpdateSquareLook`, `DrawSquare`), `GW2_Chat_Messages.vcxproj`

**Interfaces:**
- Consumes: task 1.
- Produces: `EmbeddedFont`, a class with what `SymbolFont.cpp` does today (`Init(const char* aFontId, const char* aTextId, int aResource, float aSizePx, const std::vector<uint32_t>&, FONTS_RECEIVECALLBACK)`, `Shutdown`, `OnFont`, `Get`, `Gen`, `Has`, `Draw`,
  `Measure`), and namespace `IconFont` with the same functions as `SymbolFont`. `SymbolFont`'s own interface doesn't change.

- [ ] **Step 1: Write the failing test** in `DefaultLabels`: `"\uE005 Rally"` → `"Ra"`; `"\uE005"` → `"•"`, both with a font that can draw everything.
- [ ] **Step 2: Run the tests** (they fail), leave private characters out of `DefaultLabel`, and run them again (exit code 0).
- [ ] **Step 3: Move the loading into `EmbeddedFont`,** then add `IconFont`. Released Nexus takes a font's characters from the texts it knows, so the icons are one text of their own (`CHATMSG_GAME_ICONS`), emptied again in `Shutdown`. Both fonts are released in `AddonUnload`.
- [ ] **Step 4: Draw them.** `SquareCanDraw`: an icon only with `IconFont::Has`, another private character never, the rest as now. A glyph has a font (`Text`, `Symbol`, `Icon`), and an icon is never asked of the text font, which may have something else under that number. A look is stale when
  `IconFont::Gen()` changes too. A lone icon is 0.78 of the square, in the middle; with a corner mark 0.66, moved up and left by 0.06. A lone shape keeps the letters' size. An icon next to letters has their size.
- [ ] **Step 5: Build, run the tests, and look at it** with a `tools/doc_pictures` script whose `"button_boxes"` setting has icons on a macro, a folder and a greyed square, `"W\uE005"`, and `"\uF8FF"` (default label), at 28, 40 and 56 px and at two text sizes.
- [ ] **Step 6: Measure and note in `docs/design.md`:** what the DLL grew by, and Nexus' font texture with and without the icons (`FakeNexus` builds it as Nexus does).
- [ ] **Step 7: Commit** `Draw game symbols on a button box's squares`.

### Task 3: Search, recent symbols and folded groups

**Files:** Modify `src/BoxSymbols.h`, `src/BoxSymbols.cpp`, `tests/BoxSymbolsTests.cpp`.

**Interfaces (produces):**

```cpp
constexpr const char* kSetting = "button_box_symbols";
constexpr size_t kMaxRecent = 10;
class Saved {
public:
    void Picked(uint32_t aCp);                    // to the front, once; not in the list: ignored
    const std::vector<uint32_t>& Recent() const;  // newest first
    bool Folded(const char* aKey) const;
    void SetFolded(const char* aKey, bool aOn);
    void FromJson(const nlohmann::json&);         // untrusted
    nlohmann::json ToJson() const;
};
struct ViewPart  { const char* Label; std::vector<const Symbol*> Symbols; };
struct ViewGroup { const Group* What; bool Open; std::vector<ViewPart> Parts; };  // a folded one has no parts
std::vector<ViewGroup> Build(const std::string& aSearch, const Saved&);          // empty: nothing with this name
```

- [ ] **Step 1: Write the failing tests:**
  - `Recents`: 11 picks keep the last 10, newest first; picking one again moves it to the front; `0x41` is ignored.
  - `Folds`: at the start only `other` and `shapes` are folded; `SetFolded` on an unknown key changes nothing.
  - `RoundTrip`: the design's example is read and written back equal.
  - `ReadsUntrusted`: `null`, `5`, `[]` and `{}` give no recents and the start folds. In `"recent"`, `7`, `""`, `"A"`, `"★★"`, `"\uE0F9"` and a repeated one are skipped, and 1,000 entries keep 10. In `"folded"`, `"mauve"` and `3` are skipped; `"folded": []` opens every group; `"folded": "other"` gives the start folds.
  - `Searches`: `"sword"` finds Crossed swords and Sword, each under its own group; `"  WOLF "` finds Wolf with `other` folded, and the folds are the same after it; `"digit seven"` finds ⑦ under `shapes`; `"zzz"` gives an empty view; `""` gives ten groups, two of them closed.
- [ ] **Step 2: Run the tests.** Expected: the test build fails.
- [ ] **Step 3: Implement.** Names are folded with `Search::Fold`; the search is trimmed and has to be in the name as it is.
- [ ] **Step 4: Run the tests.** Expected: exit code 0.
- [ ] **Step 5: Commit** `Add search and recent symbols to the symbol list`.

### Task 4: The list in Change look...

**Files:** Modify `src/Ui.cpp` (`BoxEdit`, `EBoxDo::ChangeLook`, `DrawSquareLook`, the settings' loading and reset).

**Interfaces:** Consumes tasks 1 to 3. Produces `BoxSymbols::Saved s_BoxSymbols`; in `BoxEdit`: `Search`, `Recent` (the row as shown), `Hovered` (a symbol's number), the view and what it was built from; `uint32_t DrawSymbolList(...)`, the symbol that was clicked, or 0.

- [ ] **Step 1: The layout:** the square with its name, the colours and **Letters:** as in 1a, then **Symbol:** with the search box ("Search..."), the scrolling list, the credit line, **Default look** and **Close**. The list is ten cells wide (more when the pop-up is wider), and
  `Px(300)` high, less where the screen has no room for the whole pop-up.
- [ ] **Step 2: The list:** **Recent** (when there is one and no search is typed), then the groups with a heading that folds them, and small grey headings for the parts of **Other**. Cells look like the character picker's; the square's own symbol has a frame. The tooltip is the name.
  "No symbol with this name." when nothing fits; "The symbols can't be shown: their font didn't load." without `IconFont`.
- [ ] **Step 3: Hover and click.** The square on top shows the symbol under the pointer (drawn from last frame's `Hovered`); nothing is saved by that. A click (the press began on the cell) sets the label, empties `Letters`, and calls `Picked`; the window stays open and the shown **Recent** row doesn't move until it's opened again.
- [ ] **Step 4: Letters.** Opening with a label that's one symbol leaves the letters box empty. Typing a letter replaces the symbol, and emptying the box gives the default label. **Default look** clears the symbol too, and its tooltip and the menu's **Change look...** tooltip name symbols.
- [ ] **Step 5: The credit line:** "Icons from game-icons.net" (`DrawLink`). Its tooltip: "Icons made by %s.\nLicence: CC BY 3.0. Changed: made into a font, without the black background.\nA click opens game-icons.net.", with the ten artists from the table.
- [ ] **Step 6: Saving:** `"button_box_symbols"` through `Storage::SaveSetting` on a pick and on a fold; the square's label as every look (`SaveButtonBoxes`).
- [ ] **Step 7: Build, run the tests, and try it** with `tools/doc_pictures` scripts and the real DLL: pick, search, fold, letters after a symbol and a symbol after letters; the step lists that crashed in SEC-092 and SEC-093, now with a pick in place of **Default look**, in both boxes; the pop-up at the screen's
  bottom right corner, on a 1024 by 768 screen and at the biggest text size; German texts.
- [ ] **Step 8: Commit** `Let the player pick a symbol for a square`.

### Task 5: Credits, texts, docs and the checks

**Files:** `THIRD-PARTY-NOTICES.txt`, `tests/LicencesTests.cpp`, `README.md`, `localization/*.json`, `CHANGELOG.md`, `docs/design.md`, `docs/wiki/` (`Button-Boxes.md`, `Home.md`, `Files-and-Data.md`), `docs/nexus-library-listing.md` and `-tinymce.html`, `docs/security-audit.md`,
`docs/security-review.md`, `docs/in-game-tests.md`, `docs/screenshots.md`, `docs/images/`, `tools/doc_pictures/scripts/`.

- [ ] **Step 1: Write the failing test** in `LicencesTests`: every artist and every icon name in the table is in the notices, with `https://game-icons.net`, `https://github.com/game-icons/icons` and `https://creativecommons.org/licenses/by/3.0/`. The rules for plain lines of at most 110 characters stay.
- [ ] **Step 2: The credits,** in each place of the design's table. The notices get a section "Under the Creative Commons Attribution 3.0 licence (CC BY 3.0)" from `--credits`, with each artist's address where `license.txt` gives one, what was changed, and that the artists don't endorse the addon. Read `license.txt` and the licence again while writing. README's "License" says that the icon font isn't under the LGPL.
- [ ] **Step 3: Texts.** `tools\localization.ps1 -Write`, then `de`, `fr`, `es` and `pt-br`: 17 headings and about 8 texts.
- [ ] **Step 4: Docs.** The changelog's button box entry (symbols are part of the same unreleased feature). `design.md`: 1b built, the six decisions, the measurements, `BoxSymbols` in place of `ButtonBoxes` for the list. The wiki page's "Colour, letters and symbols", what `settings.json` keeps. `BoxSymbols` joins area A and the untrusted inputs.
- [ ] **Step 5: In-game checks:** BA6 rewritten for the new pop-up. New: **BA11** [P3] pick, search, fold and Ctrl+Z in both boxes; **BA12** [P3] symbols, recent ones and folds after a restart; **BA13** [P4] a change of Nexus' font or text size with **Change look...** open. In "What to run next" and "Progress" too.
- [ ] **Step 6: Pictures:** #180 and #183 again, with symbols; new **#185** `button-box-symbols.png` (a search in the list, with the square previewing it). `licences.png` again only if what it shows changed. No clip: part 2 has it.
- [ ] **Step 7: Check everything:** the build, the tests, `tools\run_audit.ps1 -Tests`, and frame times with no box, with 50 squares showing icons, and with **Change look...** open and every group unfolded (`docs/performance.md`).
- [ ] **Step 8: Commit,** report to the owner, and ask which review they want. Push and open the PR only after that answer. The body has: saved files (additive), the render-thread budget, Wiki, Pictures, Clips (in part 2), Advanced options (no), the review and the audit.
