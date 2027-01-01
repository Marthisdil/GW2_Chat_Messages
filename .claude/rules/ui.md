---
paths:
  - "src/{Ui,QuickLists,QuickWindow,OnScreenButtons,ButtonBoxes,BoxSymbols,BoxSymbolTable,SavedPlace,ButtonPicker,Advanced,CharPicker,CharTable,LabelText}.*"
  - "src/{SymbolFont,IconFont,EmbeddedFont,EditorLayout,Welcome,ReleaseNotes,TextSize,UiFont,AlertText,CursorSize,GameCursor,PieTheme,PieUi}.*"
  - "tests/{QuickLists,QuickWindow,OnScreenButtons,ButtonBoxes,BoxSymbols,ButtonPicker,Advanced,CharPicker}Tests.cpp"
  - "tests/{EditorLayout,Welcome,TextSize,AlertText,CursorSize,PieTheme}Tests.cpp"
  - "tests/LabelTextTests.cpp"
  - "tools/build_symbol_font.py"
---

# The windows

- `src/Ui.*`: the library window (tree + details pane), popups, and debounced saving. The tree is
  only touched on the render thread. Never change the tree while drawing it: queue an `Action`
  and apply it after. Open popups at the main window's ID level, not from inside a child window.
- `src/LabelText.*`: names as ImGui labels (SEC-052): ImGui hides what follows a `##` in a label, so a macro, folder
  or file name that is a widget's label (a menu entry, a selectable, a combo's preview) goes through `Label`,
  which puts a space after a `#` that another follows. Display only: saved names never change. Names drawn with
  `"%s"` need nothing. No Nexus or ImGui dependency. Tested by `tests/LabelTextTests.cpp`.
- `src/QuickLists.*`: the quick menu's Favourites and Recently sent lists (`Recent`, `Build`) and
  the `"recently_sent"` / `"recent_count"` settings. No Nexus or ImGui dependency. Tested by
  `tests/QuickListsTests.cpp`. The favourite mark itself is `Node::Favourite` (`MacroTree`); the pinned
  order is `Tree::Pinned` (saved as the top-level `"pinned"` list, never exported; `Build` lists the
  pinned favourites first). Favourites come from all four trees (`docs/design.md`, "Favourite chains and scheduled macros"); `Recent`
  lists library macros only. `Ui.cpp` caches the lists (`MenuListsOf`) and draws an event item's row with `DrawMenuChain` or
  `DrawMenuScheduledItem`, so a click there follows their rules: a chain sends its step, a scheduled item only opens its box.
- `src/QuickWindow.*`: the hotkey quick menu window's rules (`docs/design.md`, "Quick menu
  window"): where it opens (`AtPointer`, `AtSpot`, `Clamp`), its height (`MaxHeight`), the idle
  timer, why it closes (`Decide`) and its four `settings.json` keys. No Nexus or ImGui
  dependency. Tested by `tests/QuickWindowTests.cpp`. `Ui.cpp` draws it (`DrawQuickMenuWindow`)
  and its folder-in-place list (`DrawFolderList`, used by the on-screen folder buttons too).
- `src/OnScreenButtons.*`: the on-screen buttons' rules (`docs/design.md`, "On-screen buttons"):
  the saved list (`List`, `"screen_buttons"`; `"screen_buttons_shown"`), where a button and its
  folder window go (`ButtonPos`, `FolderWindowPos`, always fully on the screen), a click only
  when the press began on it (`PressStartedIn`, SEC-071), the states (`StateOf`), why the folder
  window closes (`Decide`) and the cut label (`FitLabel`). No Nexus or ImGui dependency. Tested
  by `tests/OnScreenButtonsTests.cpp`. `Ui.cpp` draws them (`DrawScreenButtons`,
  `DrawScreenButtonWindow`: the window chained macros will reuse, `DrawFolderWindow`); the
  "Show/hide on-screen buttons" InputBind is in `entry.cpp`. The box (`DrawScreenButtonBox`), the right-click
  menu's item (`DrawScreenButtonItem`) and **New** > **Button** all go through `SetScreenButton`; a scheduled
  macro's item opens or cancels its box instead, and a schedule chain has **Open box**.
- `src/ButtonBoxes.*`: the button boxes' rules (`docs/design.md`, "Button boxes"): the saved list,
  the 50 places shared with the buttons, labels, the grid, windows beside a box, drags, the label's colour (`LabelColour`), and a schedule's square (`LookOf`, `SquareBox`:
  when its box is out beside it). It can't
  open or send anything. `SavedPlace.h` is shared with `OnScreenButtons.cpp`. Tested by
  `tests/ButtonBoxesTests.cpp`.
- `src/BoxSymbols.*` and `src/BoxSymbolTable.cpp`: the symbols a square can show (`docs/design.md`, "Game symbols", "The symbol list"): the
  list, equal to `docs/reference/button-box-symbols.md` (which says how to add an icon), what a label's symbol is (`SymbolOf`), the search
  (`Build`) and the `"button_box_symbols"` setting (`Saved`, untrusted). **An icon's number is saved: never change or reuse one.** Never
  for chat. No Nexus or ImGui dependency. Tested by `tests/BoxSymbolsTests.cpp`, also against the fonts.
- `src/ButtonPicker.*`: the library's **New** > **Button** picker's rules (`docs/design.md`, "The
  New button"): its rows for a search (`Build`: copies, never pointers; every folder open, the
  trash bin left out) and what a pick does (`Decide`: tick the box, show hidden buttons again, or
  nothing; never a second button). Scheduled macros and schedule chains are listed too (`AddScheduled`): a pick opens the box (`OpenBox`). No Nexus or ImGui dependency. Tested by
  `tests/ButtonPickerTests.cpp`. `Ui.cpp` draws the **New** menu and the picker (`DrawToolbar`,
  `DrawButtonPicker`); a pick goes through `SetScreenButton`, the box's own code.
- `src/Advanced.*`: the "Advanced options" checkbox's rules: which macros use a feature behind it
  (`Uses`, `Count`), which can't be sent while it's off (`Blocked`: linked macros), the cooldown
  in effect (`CooldownSec`), the `"advanced_options"` setting (`FromSettings`, off unless
  saved as true), and the Advanced tab's note of where advanced options show (`Places`: a new tab
  section, drawn with `AdvancedHeading`, needs its `EPlace` and row). `Ui.cpp` hides the features while it's off. Settings are always kept. A new feature behind the box: add its
  rule here, and hide it in the UI. No Nexus or ImGui dependency. Tested by `tests/AdvancedTests.cpp`.
- `src/CharPicker.*` and `src/CharTable.cpp`: the special character picker's rules
  (`docs/design.md`, "Special character picker"): the table (only characters tested in game;
  English names, not `TX`), how each gets into chat on this PC (`HowSent`), its Alt code, what
  shows (`Build`), the `"recent_characters"` setting (`Recent`) and where a click puts it (`Caret`,
  `Snap`, `Insert`). No Nexus or ImGui dependency. Tested by `tests/CharPickerTests.cpp`, also
  against the font: a new character needs `tools/build_symbol_font.py` run again (its docstring
  says how). `src/EmbeddedFont.*`: what the two built-in fonts share (Nexus loads them, and gets a text with their characters);
  `src/IconFont.*`: the button boxes' icons (`resources/fonts/game-icons.ttf`). `src/SymbolFont.*`: the built-in font (`resources/fonts/symbols.ttf`, resource type
  `TTF`, SIL OFL 1.1, licences beside it), loaded through Nexus; its `ImFont*` lives only between
  Nexus' callbacks. `Ui.cpp` draws the window (`DrawCharPicker`, `###chatmsg_charpicker`), the
  message box (`MessageInput`) and the "In chat:" line (`SymbolLine`).
- `src/EditorLayout.*`: the macro editor's folding sections (which are open, saved as
  `"editor_sections"` in `settings.json`) and the note's one-line summary (`ShortNote`). No Nexus
  or ImGui dependency. Tested by `tests/EditorLayoutTests.cpp`. The layout itself is in `Ui.cpp`
  (`docs/design.md`, "Macro editor layout"). Also `Headings` (`"library_headings"`): whether Chains, Scheduled, Schedule Chains
  and the trash bin are open. `KeepHeadings` in `Ui.cpp` saves them; **code that replaces `s_Tree` calls `ApplyHeadings` right after**.
- `src/Welcome.*`: the first-run welcome (`Decide`: a real first run only, which also adds the examples; `"welcome_shown"`, `"welcome_pending"`)
  and the library tour's steps (`Steps`, `TX` texts, `NeedsMacro`). `src/ReleaseNotes.*`: "What's
  new" after an update, from `CHANGELOG.md` built in as resource type `NOTES` (`Parse`, `Since`,
  `Decide`, `ToBlocks`; `"notes_seen"`, `"show_update_notes"`). No Nexus or ImGui dependency.
  Both tested by `tests/WelcomeTests.cpp`. `Ui.cpp` draws them: tour targets call `TourMark`
  after they're drawn (`docs/design.md`, "First-run welcome and tour", "Update notes").
- `src/TextSize.*`: the text size rules (which Nexus fonts the dropdown lists, the scale, window
  rescaling). No Nexus or ImGui dependency. Tested by `tests/TextSizeTests.cpp`.
  `src/UiFont.*`: the ImGui side: `Push`/`Pop` the chosen font around our windows, `Px()` for
  fixed sizes, `WindowFit` for window sizes, `Row` for button rows that wrap. Never hard-code a
  pixel size in `Ui.cpp`: use `Px()` or measure the text. Our windows push `TextWrapPos(0)`.
- `src/AlertText.*`: the lines of an on-screen alert (`docs/design.md`, "Alerts on the screen"): Nexus draws
  an alert on one line and never wraps it, so `Fit` puts the line breaks in (`Break`), and stops after
  `kMaxLines` when the error window has the whole text. The measuring comes in as a function:
  `UiFont::AlertWidth` and `AlertMaxWidth`, in the font Nexus draws alerts in. Every alert goes through
  `Alert` in `Ui.cpp`, never straight to `GUI_SendAlert`. No Nexus or ImGui dependency. Tested by
  `tests/AlertTextTests.cpp`.
- `src/CursorSize.*`: how far the game's cursor reaches from its hotspot (`Measure`, the
  visible pixels from its bitmaps) and the `style.MouseCursorScale` that keeps ImGui's tooltips
  clear of it (`ScaleFor`). No Nexus, ImGui or windows.h dependency. Tested by
  `tests/CursorSizeTests.cpp`. `src/GameCursor.*`: the Windows side (its own thread, started
  in `Init` and joined in `Shutdown`, calls `GetCursorInfo` 10 times a second and measures a
  new cursor once; the render thread only reads the scale from an atomic), and `Push`/`Pop`
  around our windows, the Quick Access menu and Nexus' options page (`docs/design.md`,
  "Tooltips and the cursor").
- **The Get packs window** (`Ui.cpp`, "Get packs"; `docs/design.md`, "The Get packs window"): all its state is `s_Packs`.
  `UpdatePacks` runs once a frame while it's open: it takes `PackFetch`'s answers, walks the library for marks and
  finds again only when something changed (`FindAgain`, `s_TreeGen` at most every `kCacheRefreshSec`). `OpenPacks` opens
  it, at a pack if given its id. `PackFit`s are folders to connect. "Update a pack" is `s_PackUpdate`. A pack's rating and
  the player's stars: `DrawPackRating`, `DrawStar` (a shape, never a character); a click only opens GitHub's form, so no text says it counted. The rules and texts from outside are in `pack-library.md`.
- **The share window** (`Ui.cpp`, "Share to the pack library..."; `docs/design.md`, "Sharing a pack"): state in `s_PackShare`,
  `DrawPackShare`, `###chatmsg_packshare`. The code's size, the notes and the counts are worked out only when it opens, when the notes
  tick changes and after a library change (`UpdatePackShare`, at most every `kCacheRefreshSec`), the address only after a typed
  change; notes out of view aren't laid out. It makes nothing public: the button copies or saves the pack and opens the
  form (`Storage::OpenPackShare`). The rules are in `pack-library.md`.
- `src/PieTheme.*`: Pie UI's theme contract (event names, the payload layout, written from its
  published `PieUiAPI.h`, never copied) and `Copy`, which checks the untrusted payload (null,
  version, count) before reading it; the `"pie_ui_theme"` setting. No Nexus or ImGui
  dependency. Tested by `tests/PieThemeTests.cpp`. `src/PieUi.*`: the Nexus side (subscribe and
  ask in `Init`, unsubscribe first in `AddonUnload`; handlers only copy under a lock; `Get` for
  the render thread). `Ui.cpp` pushes the colours around our own windows only
  (`docs/design.md`, "Pie UI theme"; `docs/security-review.md`).
