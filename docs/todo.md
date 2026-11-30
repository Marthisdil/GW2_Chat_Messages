# To-do and ideas

A place to collect ideas, brainstorming and possible features before they are designed or built.
Items here are **not decided**. Once an item is agreed, move it into `docs/design.md` (or a PR)
and remove it here.

The sections are in priority order (ranked 2026-11-23, updated the same day after the security
scan plan; sections 1 and 5 re-ranked 2026-11-24; section 2 refilled from section 5 on 2026-11-26, and the Blish HUD import moved to section 1): release blockers first, then quick wins,
bigger features, later items, and new ideas still to discuss. Within each section, items are in
priority order too.

## 1. Before a first public release

### Frame rate: the results on the wiki page (added 2026-11-28, owner: priority)

The README section and the wiki page `Frame-Rate.md` were written on 2026-11-29; the page's
**Results** section waits for in-game check X6. When it has run:
- publish one X6 recording's numbers (with the sample library), against a small library: the
  per-frame cost with the library closed, open and while sending, the 99th percentile, the
  slowest frames (`tools\perf_report.ps1`);
- decide whether a chart goes in (a screenshot row in `docs/screenshots.md` if so);
- take the "Early development" note off the page.

**Advanced option:** no. It's documentation.

### A gear that looks like a gear (added 2026-11-30, owner)

In game the settings gear at the end of the library's toolbar (after **Text size**) isn't
recognised: it's drawn from shapes (`GearButton` in `src/Ui.cpp`: eight thin teeth and a small
hole), and at the toolbar's size it looks like a sun, so the welcome's "the gear at the end of
the library's toolbar" points at something players don't see. Replace the drawing with a gear
**image** of our own:
- **The picture:** a new gear PNG made for this (a bold, simple cog: about six wide teeth and a
  clear centre hole, readable at 16 px), white on transparent so it can be tinted with the text
  colour (`ImGuiCol_Text`, and the disabled colour when it's dimmed). Draw it at a large size
  (for example 64 px) so it stays sharp at every text size. Make it with a script, as the Quick
  Access icon is (`tools/draw_chat_icon.ps1`), and keep the source with it.
- **Built in:** the GitHub updater ships only the DLL, so the PNG goes into the `.rc` as resource
  type `PNG` (like `IDB_ICON`), loaded with `Textures_LoadFromResource` in `AddonLoad` and drawn
  with `Textures_Get` as an image button the height of a frame. Nexus loads textures in the
  background: until it's there (or if it fails), keep drawing today's gear, so the button is
  never missing.
- **Clearer place:** check with it in game whether it still reads as part of the Text size
  dropdown next to it; if so, a little space before it, or the word **Settings** beside the gear.
  Reword the welcome's hint if the button changes ("the **Settings** gear at the end of the
  toolbar").
- **Tests and pictures:** in-game Y1 (the gear opens the Settings window) and the toolbar
  screenshots (`docs/screenshots.md`: `settings-window.png`, `welcome.png`, the library ones that
  show the toolbar) go back to "Needed"; check it at the smallest and biggest text size and with
  **Advanced options** off and on.
- **Frame rate:** one texture lookup per frame (no disk: the resource is loaded once).

**Advanced option?** No: it's how everyone reaches the settings.

### The welcome window stands out like the tour's box (added 2026-11-30, owner)

The welcome (`DrawWelcomeWindow` in `src/Ui.cpp`) has Nexus' thin grey border and see-through
background, so in game it blends into the library behind it, as the tour's box did before #121.
Give it the same look: a solid background and a coloured border, as thick as the tour's (the
tour's yellow, `kTourColor`, so the first-run windows match), with the style pushed only around
its `Begin`. Update in-game W1 and screenshot #44 `welcome.png` (back to "Needed"; the one taken
on 2026-11-30 shows the old look), and the wiki if it describes the window's look.

**Advanced option?** No: looks only, and the welcome is for everyone.

### Right-click the tree's empty space for a menu (added 2026-11-30, owner)

Right-clicking a folder or macro in the library's tree already opens its menu; right-clicking
the empty space under them (or between them) does nothing. Open a small menu there with:
**New folder**, **New macro**, **Expand all**, **Collapse all** and **Sort A-Z**, the same
actions as the toolbar buttons of those names (one shared code path, same texts, so no new
translations beyond what the toolbar has).
- **Where new items go:** empty space means "not on a folder", so **New folder** and **New
  macro** go to the **top level** there, not into the selected folder (say so in the menu, for
  example "New folder at the top level", if it's unclear in game). Decide when building.
- **How:** only when the right-click is in the tree pane and on no item (an item keeps its own
  menu); not on the Trash bin row. Per `CLAUDE.md`, pop-ups open at the main window's ID level,
  not from inside the tree's child window: note the click in the tree and open the menu after.
  Changes to the tree go through the `Action` queue, as the toolbar's do.
- **Also:** works while the search box filters the tree (Expand/Collapse all as the toolbar
  does then), and the tour is unaffected. A new in-game check (session for the library tree) and
  the wiki's The-Macro-Library page (right-click menus).
- **Frame rate:** one hover test per frame on the tree pane.

**Advanced option?** No: everyday library use, nothing to do with what's sent.

### Move up out of a folder (added 2026-11-30, owner)

Today **Move up** (right-click a folder or macro) only swaps it with the item above it
(`Tree::Shift`), so at the top of its folder it does nothing. The owner's rule: clicking **Move
up** again on an item that's already first in its folder moves it out to the **top level** of the
library (the same level as the Examples folder).
- **To decide when building:** straight to the top level (as asked), or one folder up at a time
  (placed just above the folder it came out of, so repeated clicks climb to the top level). Ask
  the owner; one level at a time is the usual pattern in tree editors and never jumps far.
  Where it lands at the top level: just above the top-level folder it came from is the closest
  match to "up".
- **Move down** at the bottom of its folder: the same rule mirrored (out of the folder, just
  below it), or leave as it is. Ask the owner.
- **Rules:** the move goes through `Tree::CanMove` (a name already used at the target level is
  refused with the usual error, never renamed silently); leaving a folder only makes things
  shallower, so the 6-level limit can't be broken. Still off while searching or with "Only
  active here" on, as Move up/down are today. A tree rule change needs a test
  (`tests/MacroTreeTests.cpp`).
- **Docs:** the wiki's The-Macro-Library (moving items), an in-game check in the library session.

**Advanced option?** No: everyday library use.

### "Move to..." in the right-click menu (added 2026-11-30, owner)

A **Move to...** item in the right-click menu of a folder or macro opens a window with the
library's folders as a tree (folders only, no macros) and a **Top level** entry at the top. Pick
the place and click **Move** (or **Cancel**); the item goes to the end of that folder (or of the
top level), the folder opens and the item stays selected.
- **What can't be picked** is shown dimmed with the reason on hover, using `Tree::CanMove`: the
  item itself and the folders inside it (a folder can't go into itself), a folder whose depth
  would pass 6 levels, a place where a sibling has the same name, and the folder it's already in.
- **The window:** its own window (`###chatmsg_moveto`), not a pop-up from inside the tree's child
  window (`CLAUDE.md`: pop-ups at the main window's ID level), with the folders' open state of its
  own, a search box for big libraries (`Search.*` rules), and the move applied through the
  `Action` queue. Works while the library is being searched (it doesn't depend on order), and not
  for items in the Trash bin (they have **Restore**).
- **Frame rate:** the folder list is cached on `s_TreeGen` (`docs/performance.md`), not rebuilt
  every frame.
- **Docs and tests:** `T("...")` texts translated (de, fr, es), the wiki's The-Macro-Library, an
  in-game check and a screenshot row (`move-to.png`, next free id) in `docs/screenshots.md`.

**Advanced option?** No: everyday library use, and dragging can already do the same thing (this
is the easier way for a big library or a long move).

### In-game testing

Work through `docs/in-game-tests.md` (A1 passed, A2 mostly; the rest is still to do). Session B,
whether the game takes the addon's keys and text, matters most: everything else depends on it.

The Blish HUD import (Chat Shorts' macros.db) was built on 2026-11-28 ("Import / export" in
`docs/design.md`).

### Cleanup PR for `Ui.cpp` after the in-game testing (added 2026-11-24)

**Reminder (owner):** once every session in `docs/in-game-tests.md` has been run and passed,
make one cleanup PR for `src/Ui.cpp` alone (about 4,200 lines, no unit tests): run `/simplify`
on it, with no feature changes in the same PR. Rules from `CLAUDE.md` ("`/simplify`"): behaviour
stays the same (texts, popup IDs, JSON keys, the `Action` queue), the input path is left out,
then the build, the tests, `/code-review`, and the in-game checks of every screen it touched,
named in the PR. Not before the in-game testing, so a break can't be mixed up with a feature
bug.

## 2. Quick wins

Built so far (in `docs/design.md`): the remaining messages translated ("Languages"), the filters'
map search ("Features"), the default-key warning ("Input safety", hotkeys), and the import and
export folders, ready to open ("Import / export"), Preview next to Send now ("Features"), the
per-macro hotkey cooldown ("Input safety", hotkeys), and the starter library with its
reserved id and "ask first, replace" button ("Starter library"), backups on a schedule with
a Restore tab ("Backups"), favourites and recently sent in the quick menu, and favourites shown
everywhere whatever the filters, folders too, at most 10 ("Features"), all on 2026-11-23. What was left out of them is under section 4.

Re-ranked 2026-11-23 after the starter library: smallest and safest first. "Export a selection"
(owner, 2026-11-24) was built the same day ("Import / export"), and so were filters on folders
("Features", Filters).

Refilled 2026-11-26 (owner): six items moved up from section 5, all small, low risk and useful
to everyone, smallest first.
Own language files outside Advanced options (their own opt-in) and the future compatibility of
language files were built on 2026-11-26 ("Languages", in `docs/design.md`).
Duplicate a macro, notes on a macro and refreshing the map list after a game update were built
on 2026-11-26 ("Features" and "Map names", in `docs/design.md`). Splitting a long line was
built on 2026-11-28 ("Split a long line").

### Keyboard use of the quick menu pop-up (suggested 2026-11-23)

Up/down arrows to move through the search results and Enter to send the highlighted one (today
Enter sends the first). Must never let the keys reach the game.

**Advanced option?** No (2026-11-26): plain menu navigation.

### Drag lines by a grab handle (added 2026-11-26)

In the macro editor's line rows ("Macro editor layout" in `docs/design.md`), a grab handle at the
row's end to drag a line to another place, as the Blish HUD module does, next to (or instead of)
the up/down arrows. Points to settle: whether the arrows stay (they work with big text sizes and
small windows, where dragging is fiddly), a clear drop marker between rows, and that a drag never
starts from a click in the message box. Only reorders lines within the macro; the tree's own
drag and drop is unchanged.

**Advanced option?** No (2026-11-26): plain editing, nothing surprising.

### UI review with the frontend-design skill (added 2026-11-29, owner: do them all)

The owner ran the frontend-design skill's rules over the addon's UI (2026-11-29) and wants all
of its suggestions built at some point. The skill is written for web pages; what carries over to
an ImGui addon inside Nexus is below. Kept as they are, on purpose: Nexus' ImGui theme (every
addon shares it, so a palette of our own would look foreign), the fonts (only Nexus' fonts until
"More text sizes from a font of our own" in section 4; pick that font deliberately, ideally one
with GW2's chat characters), and no animation (it would cost frames). Already in line: no
all-caps labels, buttons named for what they do, errors that say what happened. The biggest one,
Preview in the game's chat look, is in section 3. Each item must work with Advanced options off
and on; none goes behind the box (looks and wording only, nothing about what's sent).

#### Group and trim the library toolbar

Today it's nine buttons of the same weight, plus Text size and the gear, and it wraps onto
several rows at big text sizes (in-game check M3). Group it by what the buttons do: making
things (New folder, New macro), the view (Expand all, Collapse all, Sort A-Z), import and
export, and Settings (the gear, last). Fold the four import and export buttons (Import...,
Export all, Export some..., Exports folder) into one **Import and export** menu button, since
they're used rarely. Text size is now in the settings (General tab), so it can leave the
toolbar. To settle: the menu's name and order, whether groups get a gap or a separator, and the
tour's toolbar step (`Welcome::Steps`) and the wiki's toolbar list, which must follow.
**Advanced option?** No: layout only.

#### A blocked macro looks different from one that isn't active here

Both are dimmed the same way today (45% opacity, `kDimAlpha`), but they mean different things:
"not active on this map" (it'll work elsewhere) and "blocked because Advanced options are off"
(it won't send anywhere until the box is ticked). Give a blocked macro a small grey "(advanced
option)" after its name, in the tree and the quick menu, and keep the dimming for both.
**Advanced option?** No: it's what shows while the box is off.

#### Sending progress in normal text, not the warning colour

"Preparing..." and "Sending line 2 of 3..." are drawn in `kWarnColor`, the yellow every warning
uses, so a normal send looks like a problem. Use the normal text colour (or the line's channel
colour), and keep yellow for warnings only.
**Advanced option?** No.

#### Empty states that say what to do

An empty screen should invite the next step instead of just saying it's empty:
- library with no macros: "No macros yet. Click New macro, or add the example macros in
  Settings.";
- quick menu with no macros: "No macros yet: open the library to make one." (maybe with an
  **Open macro library** item);
- details pane with nothing selected: "Select a folder or macro, or make one with New macro.".
New `T()` texts, so `localization.ps1 -Write` and the three translations.
**Advanced option?** No.

#### The editor header's grey line in plain words

Today it's built with middle dots: "Examples > Basics · Ctrl+F1 · Everywhere" (a look the skill
lists as templated). Write it as short sentences instead: "In Examples > Basics. Hotkey Ctrl+F1.
Active everywhere." Whole sentences with `%s` codes (`TR`/`T` rules in `CLAUDE.md`), not English
pieces glued together.
**Advanced option?** No.

#### Don't show a macro's channel by colour alone

In the tree a macro's channel is shown only by the colour of its dot, which colour-blind players
can't tell apart. Check whether hovering a macro in the tree already names its channels; if not,
add a tooltip with its lines as the quick menu's preview shows them ("[Party] I'll wait...").
**Advanced option?** No: accessibility.

### Use Pie UI's theme for our windows (added 2026-11-29, owner)

[Pie UI](https://github.com/PieOrCake/pie_ui) is a Nexus addon that replaces the game's HUD and
has themes of its own. When it's installed and loaded, show a checkbox in the settings (General
tab, next to **Text size**), for example **Use Pie UI's colours in this addon's windows**, so our
windows match the theme the player picked in Pie UI. While Pie UI isn't loaded, the checkbox
isn't shown and our windows keep Nexus' look (the setting is kept for next time).

**How (from Pie UI's published API, `PieUiAPI.h` and `INTEGRATION.md`, API version 1):** plain
Nexus named events, so there's no hard dependency and nothing happens without Pie UI.
- **Is it there?** Raise `EV_PIE_UI_PING`; Pie UI answers `EV_PIE_UI_READY` (it also raises that
  when it loads). Show the checkbox only after a `READY` this session.
- **The colours:** subscribe to `EV_PIEUI_THEME` and raise `EV_PIEUI_REQUEST_THEME` on load. The
  payload is a `PieUiTheme`: `version` (1), `accent` (not an ImGui colour), `count` and
  `colors[96]`, `IM_COL32` values indexed by `ImGuiCol_`. Pie UI raises it again whenever the
  player changes theme or trim colour. The pointer is only valid during the call: copy it.
- **Our side:** the event handler may run on another thread, so it only copies the struct under a
  small lock (or into a double buffer); the render thread applies it. Push the colours only around
  our own windows (`PushStyleColor` for each slot, popped after), never into Nexus' shared
  `ImGuiStyle`, so Nexus and other addons are untouched. Copy `min(count, ImGuiCol_COUNT)`
  entries (ImGui 1.80 here); check that Pie UI's indexes match ours (same Nexus ImGui) and
  ignore a struct with another `version`.
- **Untrusted input:** the payload comes from another addon. Check for null, the version and the
  count before reading, and never keep the pointer. Add it to `docs/security-review.md`'s
  untrusted inputs.
- **Our own colours** (channel colours, the yellow and red notes, folder colour, dimming) stay as
  they are, but check that they read well on Pie UI's themes (all dark; Nyan Cat is the loud
  one). `accent` could outline the tour's target and the drop marker. Fonts aren't shared (only
  colours), so **Text size** is unchanged.
- **Licence:** Pie UI is closed source with a proprietary licence; its repository publishes the
  API for addon authors to use. Write our own few lines for the event names and the struct from
  the documented contract rather than copying files in, and check with its author if unsure.
- **Credit (owner, 2026-11-29), in the same PR as the feature:** add a line to the README's
  **Credits** section (and the wiki's `Home.md` Credits, which mirrors it) attributing Pie UI to
  its author, PieOrCake, with a link to the repository, for example: "To match
  [Pie UI](https://github.com/PieOrCake/pie_ui)'s theme, I use the cross-addon API that its
  author, [PieOrCake](https://github.com/PieOrCake), publishes for other addons. Thank you for
  making it available." First person, like the rest of the README. "AI Disclosure" stays the last
  section.
- **Unload:** unsubscribe from both events in `AddonUnload`.
- **Frame rate:** copying about 400 bytes when the theme changes; per frame, about 50
  `PushStyleColor` calls per window while the box is ticked. No disk or network.
- Ties in with the "UI review with the frontend-design skill" item above: that keeps Nexus'
  theme by default, and this is the player's own opt-in exception.

**Advanced option?** No (owner, 2026-11-29): the checkbox only shows when Pie UI is loaded, is its
own opt-in (off by default), and only changes colours, nothing about what's sent. Like
**Use language files from the localization folder**, it has its own checkbox instead.

## 3. Bigger features

### Preview in the game's chat look (added 2026-11-29, owner: from the UI review)

From the frontend-design review (see "UI review with the frontend-design skill" in section 2):
spend the UI's one bold touch on the thing at the heart of the addon, the chat line in GW2's own
channel colours. Today **Preview** shows the command that gets typed (`/p I'll wait for you...`,
`DrawLinePreview`). Show each line the way it will appear in the game's chat, in its channel's
colour, with the typed command small and grey under it, so players see the result rather than
the mechanics. The line rows in the editor could use the same look. Needs an in-game look at the
chat first: how each channel's lines read (tags, name, whisper "To"), with a screenshot for
reference in `docs/reference/`, and what to show for the player's own name (the character name
from MumbleLink, or "You"). A new screenshot row and in-game check when built.
**Advanced option?** No: it's how Preview looks, for everyone.

### On-screen icon bar for macros (added 2026-11-20)

Explore a small on-screen window that shows macros as icons, so a macro can be sent with one
click.

- A set of icons to choose from (Claude designs up to 30 full-colour icons, embedded as
  resources). In the macro editor, the user can assign one to a macro.
- The user can turn the icon window on. It shows only the icons, nothing else.
- Hovering over an icon shows the macro's title (and maybe its lines, like the quick menu).
- Clicking an icon sends the macro, exactly like its hotkey or the quick menu.
- An icon only shows when the macro's filters say it's active on the current map, so the window
  changes as you move between maps and game modes.

Points to settle:
- Layout: a row, a column or a grid; icon size; whether the window can be moved, locked and
  made click-through when not hovered; its position saved.
- Order of the icons (tree order, or the user's own order), and what happens when none are
  active (hide the window, or show an empty frame).
- Whether it hides during combat, cutscenes or loading screens (like the rest of Nexus UI), and
  whether a click can ever reach the game behind it (it must not, and it must not steal camera
  or movement input).
- Icon style: which 30 icons (callouts, emotes, LFG, guild, trade, waypoint...), how they look
  next to the GW2 UI, and whether users may add their own images later.
- Whether the same icon may be used for several macros.

**Advanced option?** No (2026-11-26): a way to send, like the quick menu; it's off until the
user turns the window on anyway.

### Emote list, and which emotes the player has (added 2026-11-21)

Start with a built-in list (no API key needed); the "which emotes the player has" part can come
later. Investigate pulling the list of emotes (from the wiki, or from the game/API directly), so
a line can pick an emote instead of typing `/wave` by hand. Also find out whether we can see
which emotes the player has: many have to be earned or unlocked. Then decide what to do about the
ones they don't have.

To look into (none of this is checked yet):
- **Where the list could come from:**
  - The GW2 API's `/v2/emotes` (no key needed, as far as I know) may list each emote's commands
    and the items that unlock it. It could be cached like `maps.json`.
  - The wiki's emote page as a fallback. Scraping a wiki page is fragile, so it's only for
    whatever the API lacks.
  - A built-in list, updated with addon releases.
  - Whether the game client itself exposes the list. Probably not, since MumbleLink has no emote
    data.
- **Emotes in the player's language:** the commands differ per language (`/wave`, `/winken` ...).
  Check whether the API gives every language's command.
- **Which emotes the player has:** the GW2 API's `/v2/account/emotes` may list the unlocked
  ones. It needs the player's API key with the `unlocks` permission. Nexus has no shared API key
  (as of API v6), so the addon would need a key field of its own, or
  another addon's shared key if one exists. The key must be stored safely, and never sent
  anywhere but the official API.
  - Without a key: the list is shown as "unknown" with no warnings, or only the default emotes
    are marked as known.
- **What to do about emotes they don't have (to decide):**
  - Show them greyed out with "Not unlocked" (and how to get it, from the API's unlock items).
  - Or hide them, or allow them with a warning. In game, a locked emote shows an error message
    in chat and does nothing.
  - Warn in the editor when a macro line uses a locked emote, the same way as the line-length
    warning.
  - Refresh the unlocked list now and then (unlocks change), like "Refresh map info".
- **UI idea:** an "Emote..." picker next to the line's message box (search box + list), which
  fills in `/command`. It could share the pop-up idea of the special character picker.

**Advanced option?** No (2026-11-26): a picker that fills in a normal chat command.

### Special character picker (added 2026-11-20)

Add an icon next to the message box that opens a small window of special characters, so they can
be clicked into a message.

- Research (2026-11-26): [docs/reference/gw2-chat-characters.md](reference/gw2-chat-characters.md)
  lists what the chat font draws, what it doesn't, and what that means for the picker.
- Only offer characters that actually show up correctly in Guild Wars 2's chat. This needed
  research: which symbols the game's chat font can draw (for example arrows, hearts, stars,
  music notes, box and block characters), and which ones show as empty boxes or get stripped.
- Points to settle:
  - Whether to test each character in game ourselves, or start from a community-tested list.
  - The addon's own window has to draw the characters too. That means adding those glyph ranges
    to the ImGui font, or the picker will show "?" boxes even when the game can show them.
  - Grouping (arrows, symbols, shapes...), a "recently used" row, and inserting at the text
    cursor rather than at the end of the message.
  - Each special character counts toward the 199-character limit (one or two units).
- **The picker's font (2026-11-26):** the game's own font can't be used: it's packed inside
  `Gw2.dat`, no API exposes it, and shipping it would mean handing out ArenaNet's files. What
  other players see depends only on their game's font, so what matters is offering only
  characters checked in game. For our own window:
  - Build in a font with an open licence (e.g. from the Noto family) as a resource and load it
    with `Fonts_AddFromResource`/`Fonts_AddFromMemory`, with ImGui glyph ranges set to just the
    picker's characters, so the window draws exactly those. Leave the CJK range out (atlas size).
  - At startup, test each picker character with `ImFont::FindGlyphNoFallback` and hide (and log)
    any the font lacks, so the picker never shows a "?" box. It may also show whether Nexus'
    own fonts already have them (not known yet).
  - Every tested character is one UTF-16 unit, which ImGui v1.80 handles as it is. Never keep the
    `ImFont*` (`CLAUDE.md`, Nexus addon rules).

**Advanced option?** No (2026-11-26): it only inserts text.

### Timed lines ("Pull in 5... 4... 3...") (moved from section 5, 2026-11-23, for more discussion)

**Advanced option (owner, 2026-11-25):** when it's built, it goes behind the **Advanced options**
checkbox (`src/Advanced.*`; `docs/design.md`, "Advanced options"): hidden, and not working, while
the box is off.

A delay per line (e.g. one second between lines) for countdowns. Raid leaders would like it, but
it's the idea closest to ArenaNet's macro policy. The policy was read on 2026-11-23 (see the
wiki's ArenaNet's policies page): it's about gameplay (skills, farming, bots, playing while
away) and asks that each macro is a single action you start again. A countdown is still one
press sending chat lines once, but it runs on its own for several seconds, so decide with
care (and say so when registering with Raidcore).

### Scheduled and repeating macros (added 2026-11-24)

**Advanced option (owner, 2026-11-25):** when it's built, it goes behind the **Advanced options**
checkbox (`src/Advanced.*`; `docs/design.md`, "Advanced options"): hidden, and not working, while
the box is off.

- **Scheduled:** the user sets a date and time, and the macro sends itself then (for example a
  guild event reminder at 19:55).
- **Repeating:** the user starts the macro, and it sends again on a timer they set (every N
  minutes), either until they stop it or for X repeats.
- **Must (owner):** before every send, the addon checks that the chat box isn't open and the user
  isn't typing. If it is, the send **waits** until the box is free, and doesn't skip it or
  interrupt. All the existing send rules still apply on top (game focused, in gameplay, one macro
  at a time; see `docs/design.md`, "Input safety").
- Points to settle:
  - **ArenaNet's macro policy:** this is the closest idea to it, closer than timed lines. A
    macro that sends on its own, or again and again, is the "automation" and "while away" the
    policy warns about, and repeated chat can count as spam. Read the policy again (the wiki's
    ArenaNet's policies page), decide limits (for example a minimum interval, a maximum number of
    repeats, stop when the map changes or the player is idle), and say so when registering with
    Raidcore. This may decide whether it's built at all.
  - How long a waiting send may wait (the user typing for minutes), and whether it's dropped or
    still sent after that. Is a late scheduled message still useful?
  - What shows that something is scheduled or repeating: a line in the library, the quick menu,
    an on-screen marker, and a clear **Stop** (and whether a hotkey stops it too).
  - What happens on a map change, a loading screen, a character switch, alt-tab, or the game
    closing. Are schedules kept across restarts?
  - Times: the user's local time or UTC, and one-off dates versus "every day at".
  - Whether it shares the per-line delay with timed lines (above): both are "wait, then send".

## 4. Later, or when someone asks

### More text sizes from a font of our own (added 2026-11-21)

Build together with "Fonts for other scripts" (next). The Text size dropdown (built, see
`docs/design.md`, "Text size") offers only the fonts Nexus provides, so there are usually just
2-4 sizes. If that's not enough:

- Add a font of our own with `Fonts_AddFromFile`/`FromMemory` and change its size with
  `Fonts_Resize` (it arrives through a callback; never keep the `ImFont*`), offering for example
  12-28 px, or a slider.
- Whether to follow the game's own interface size (MumbleLink's identity `uisz`) as the default.

### Fonts for other scripts (added 2026-11-21)

Nexus' fonts cover Latin with accents. Chinese, Korean, Russian, etc. would show `?` boxes. Load a
font of our own with those glyph ranges (ties in with "More text sizes from a font of our own").

### Brainstorm: more languages that need no new fonts (added 2026-11-23)

Brainstorm a list of languages we could add easily because Nexus' fonts already cover their
letters (Latin with accents), for example which ones GW2 players are likely to want, and what
each needs (a translator, or AI with a native speaker to check).

### Brainstorm: languages that need other fonts (added 2026-11-23)

Brainstorm a list of languages that would need fonts of their own (for example Chinese, Korean,
Japanese, Russian and other Cyrillic, Greek, Arabic or Hebrew), and for each: where to get a font
with a licence that allows shipping it (Noto, for example), how big it is, how the addon would
store it (embedded as a resource, since the updater ships only the DLL, or downloaded into the
addon folder), and how it's loaded (`Fonts_AddFromMemory`, glyph ranges; see "Fonts for other
scripts" above).

### Signed language files (added 2026-11-21)

Security signatures on translation files where the checksum is checked to make sure the file
comes from our repository and not some random 3rd party (where the file is rejected if it
doesn't pass the test).

- Points to settle: a real signature (a private key kept by the maintainer, the public key in
  the DLL) versus a list of checksums built into each release (which only covers files that
  existed at release time); what happens to a translator's own file while they test it (an
  "unsigned, use anyway" switch?); and how the release workflow signs the files.

### Read the player's real keybinds (left from the default-key warning, 2026-11-23)

**Advanced option (owner, 2026-11-25):** when it's built, it goes behind the **Advanced options**
checkbox (`src/Advanced.*`; `docs/design.md`, "Advanced options"): hidden, and not working, while
the box is off.

The hotkey editor only knows GW2's default keys. Reading the player's own binds: a newer Nexus
API with a getter for its game-bind table (API v6 has none; ask Raidcore?), or the newest saved
profile in `Documents\Guild Wars 2\InputBinds\` (can be out of date). Also: secondary binds,
and mouse buttons in the game's binds.

### The GW2 wiki as a map fallback (left from the map picker, 2026-11-23)

Old or removed maps the API doesn't list. The wiki refused automated requests when this was
tried (HTTP 403), so this needs another way in, or a list built into the addon.

### More mouse buttons as hotkeys (added 2026-11-20)

Mouse 3/4/5 now need Ctrl, Alt or Shift (built 2026-11-21, see `docs/design.md`, "Hotkeys").
The left and right mouse buttons stay refused, with or without Ctrl, Alt or Shift (decided by the
owner 2026-11-23, documented in the README and the wiki's Sending Macros page). Still to look at:

- Extra mouse buttons beyond 5 (gaming mice usually send them as keyboard keys, which already
  work).
- Depends on in-game check F2: whether mouse buttons reach our hook at all while the pointer is
  over the addon window.

## 5. New ideas to discuss (suggested 2026-11-23)

Ranked 2026-11-23: low risk and most use first (re-ranked 2026-11-24: Duplicate first, then
the clipboard fallback before the character placeholders). Preview, cooldown, favourites, the
starter library and backups moved up to section 2. Filters by character or profession were
dropped (not needed), and timed lines moved to section 3 for more discussion (owner,
2026-11-23). Duplicate, the map refresh after a game update, own language files, notes, split a
long line and the quick menu keyboard moved up to section 2, and the Blish HUD import to
section 1 (owner, 2026-11-26).

### A random pick inside the macro: `{pick a|b|c}`

**Advanced option (owner, 2026-11-25):** when it's built, it goes behind the **Advanced options**
checkbox (`src/Advanced.*`; `docs/design.md`, "Advanced options"): hidden, and not working, while
the box is off.

Sends one of the choices at random, e.g. `/s {pick hi|hello|o/}`. It brings back the most-used
part of `{txt}` (a random line) with no file reading: every choice is written in the macro.

- Points to settle: the separator (`|`), how to write a literal `|`, whether empty choices are
  allowed, and a limit on the number of choices. The chosen text is a value, so the SEC-013
  mask applies (it can't start a command), and the length check uses the longest choice.

### Copy to clipboard as a fallback

**Advanced option (owner, 2026-11-25):** when it's built, it goes behind the **Advanced options**
checkbox (`src/Advanced.*`; `docs/design.md`, "Advanced options"): hidden, and not working, while
the box is off.

When a send is refused (game not focused, a text box already open...), offer "Copy the text"
so the user can paste it themselves. The sender itself still never uses the clipboard; this is
only a user action, and only for one line at a time (or all lines joined).

### Character placeholders: `{name}`, `{profession}`, `{spec}`

From MumbleLink's identity (already read for the map), e.g. "LF2M, {spec} here".

- Points to settle: profession and specialization names in the user's language (the GW2 API
  gives them; ids alone come from MumbleLink), and what to send when the identity isn't there
  yet (an error, like an unknown map).

**Advanced option?** No (2026-11-26): like `{map}`, it fills in text from MumbleLink.

### Location placeholders: `{wp}`, `{poi}`, `{area}` (added 2026-11-28)

Chat Shorts (Blish HUD) has these three: the nearest waypoint's and point of interest's chat
link, and the name of the area you're in (check exactly what each sends in bhm-chat-macros'
source). Here they're sent as typed, and the Blish HUD import warns about them. This reopens
the "no `{wp}`, `{poi}` or `{area}`" decision of 2026-11-20 (`docs/design.md`, "Placeholders").

- Points to settle: where the positions come from (the GW2 API's continent and floor data, much
  bigger than the map list; fetched how, cached in `maps.json` or a file of its own, refreshed
  when), how the player's MumbleLink position maps onto those coordinates, what "nearest"
  means (straight line, same map only), and what to send while the data isn't there yet (an
  error, like an unknown map). Underwater and instanced maps, and areas the API has no name for.
- **If/when they're built:** update the Blish HUD import (`src/ChatShorts.cpp`,
  `FixPlaceholders` and its `kMissing` list) so they come through without the warning, and the
  tests, `docs/design.md` ("From Blish HUD") and the wiki's Import-and-Export page with it.

**Advanced option?** Suggested no (2026-11-28, owner to confirm): like `{map}`, it fills in text
from MumbleLink and the GW2 API, and a waypoint link is ordinary chat text.

### A tabbed macro editor, chosen in the settings (added 2026-11-26)

From the layout brainstorm for "Look at the layout of the macro settings" (built 2026-11-26, `docs/design.md`): the owner
picked layout **B** (one column, most-used first: the lines, then folding sections for where
it's active, hotkey and favourite, and the note, with one Advanced section at the bottom) as the
default. Layout **C**, tabs, should be offered too, as a choice on the options page (e.g.
**Macro editor:** One page / Tabs), saved in `settings.json`.

- **Tabs:** the header keeps the name, **Send now** and **Preview**, and a summary line (folder
  path, hotkey, where it's active). Under it the tabs **Lines (n)**, **Where**, **Hotkey**,
  **Note**, and **Advanced** only while the Advanced options box is ticked. The shortest pane:
  good for small windows and big text sizes.
- Points to settle: a mark on a tab that holds a warning (a shared hotkey, "can't be active
  anywhere", a line over 199 characters), so a problem isn't hidden on a tab you're not on;
  whether the open tab is remembered between macros; what a folder shows (no Lines, Hotkey or
  Note tabs); and that a macro using an advanced feature while the box is off still shows its
  note and faded Send now above the tabs.
- Build it after layout B, sharing B's pieces (the line rows and each section's contents), so
  both layouts draw the same controls and only the arrangement differs. Every UI check and
  screenshot then needs both layouts, with the Advanced options box off and on.

**Advanced option?** No (2026-11-26): a display preference on the options page, useful to
anyone with a small window or a big text size; nothing surprising, and nothing to do with
sending.

### More ideas (suggested 2026-11-23, not ranked yet)

- **Ask before sending to a big channel:** a per-macro "ask first" box, so a macro for Map,
  Squad broadcast or Guild shows a small Yes/No before it types anything. Guards against a wrong
  click in the quick menu. Points to settle: whether hotkeys skip it, and where the question
  shows (a Nexus alert can't take a click). Advanced option? No (2026-11-26): it's a safety
  feature.
- **Your own text values:** placeholders you define once on the options page, like
  `{v:guild}` = "[TAG] My Guild" or `{v:raid}` = "Wing 4", used in many macros and changed in one
  place. Text only, never files or addresses (the SEC-013 mask applies, as for `{map}`).
  **Advanced option (owner, 2026-11-25):** behind the **Advanced options** checkbox when built.
- **Send to another channel once:** right-click a macro in the quick menu > "Send to..." with a
  channel list, so a Say macro can go to Party once without editing it. Whisper lines keep their
  recipient. Advanced option? No (2026-11-26).
- **Undo for edits:** Ctrl+Z in the library for the last few changes (rename, move, delete, line
  edits), like Undo import but for everyday edits. Bigger; needs a snapshot or change list.
  Advanced option? No (2026-11-26).
- **Favourites in your own order:** drag favourites into an order of their own in the quick
  menu, instead of library order (the first version uses library order). Advanced option? No
  (2026-11-26).
