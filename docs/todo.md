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

### In-game testing

Work through `docs/in-game-tests.md`. As of 2026-12-03 (build `e9e4f0a`), sessions A, B and D
are done (in its "Done" section), and so are F2 to F9, X8 and X10. F1 waits for a re-test (Ctrl+F1
is another program's Windows shortcut on the owner's PC: use Ctrl+Shift+F1), and F10 is new. The
rest is still to do; its "Progress" table has where each session stands.

The Blish HUD import (Chat Shorts' macros.db) was built on 2026-11-28 ("Import / export" in
`docs/design.md`).

### Read the player's game and Nexus keys for the hotkey warnings (added 2026-12-03, owner: design agreed)

Merged on 2026-12-03 with "Read the player's real keybinds" (section 4, left from the
default-key warning on 2026-11-23). Extended and agreed the same day (owner): where the keys come
from, how the player is asked to save them, the acknowledged warning, the Check my setup line
and a wiki page.

**Why:** the hotkey editor only knows GW2's *default* keys (`src/GameKeys.*`), so a key the
player has rebound in the game gets no warning, or a wrong one, and a key another addon uses
never reaches us. The game itself can't be asked: there's no API, MumbleLink doesn't carry binds,
and Nexus API v6 has `GameBinds_IsBound` but no call that returns a bind's key.

**Where the keys come from, newest wins (looked at on the owner's PC, 2026-12-03).** Nexus has to
be in the game folder, so `Paths_GetGameDirectory` gives the paths.
1. **The game's saved bindings:** `Documents\Guild Wars 2\InputBinds\*.xml` (the newest file),
   written only when the player uses Options > Control Options > **Save Bindings**. Straight
   from the game, but only as fresh as the last save. The owner's folder was empty.
2. **Nexus' copy of the game binds:** `<GW2>\addons\Nexus\GameBinds.xml`, the same XML format
   (`<InputBindings><action name="((MoveForward))" id="0" device="Keyboard" button="87"
   device2="Keyboard" button2="31" />`, about 180 actions, primary and secondary). What the
   player set in Nexus > Options > Game Keybinds, the table Nexus presses our Chat key from, so a
   player whose sending works already has it about right. It only changes when edited in Nexus
   (the owner's was from 2026-02-24). Check whether Nexus can import the game's saved XML: if so,
   one save updates both.
3. **GW2's defaults** (`GameKeys`, today's behaviour), when neither file can be read.
- **Other addons' keys:** `<GW2>\addons\Nexus\InputBinds.json`, a list of `Identifier`, `Code`,
  `Ctrl`, `Alt`, `Shift`, `Type` (keyboard or mouse) and `Passthrough`: every addon's binds
  (ours too, by `Identifier`). A hotkey on one of them never reaches us unless `Passthrough` is
  set. `Code` looks like a scan code: check against Nexus' docs.
- **Never read:** `%AppData%\Guild Wars 2\Local.dat` (the game's live settings: binary,
  undocumented, changes with patches, locked or rewritten while the game runs, and it holds
  account data), and the game's memory (tampering with the client).
- `button` in the XML is the game's own key code, not a Windows virtual key: it needs a map (the
  GW2 wiki and Blish HUD document it), and how modifiers are stored must be checked (a `mod`
  attribute in the game's files). Secondary binds count too, and mouse buttons in the game's
  binds.
- **The owner's files** for reference while building: `private/keybinds/` in the checkout (local
  only, ignored through `.git/info/exclude`, never committed). Tests use small made-up samples
  in `tests/samples/`.
- Later: ask RaidCore for a Nexus API call that returns a bind's key, which would replace the
  game part.

**Asking the player to save them (owner, 2026-12-03):**
- **The first time the player clicks Set...**, a small pop-up: "To warn you about keys the game
  already uses, the addon can read your game keys. Save them in the game: Options > Control
  Options > Save Bindings." With the steps, **Done, read them now** and **Not now**. Shown once
  (a setting); **Not now** doesn't bring it back (the settings section is always there). The
  capture starts after the pop-up closes.
- **Settings, a Game keys section:** where the keys come from now and how old ("From your saved
  bindings, 3 Dec", "From Nexus, 24 Feb", "GW2's defaults"), **How to save them...** (the same
  steps pop-up), **Read them again** and **Open the folder**.
- **Not in the welcome** (owner): no extra step or line there.
- **Stale nudge:** Check my setup gives a Note when the newest source is older than 30 days, or
  only the defaults are known, with the steps.

**How it would work:**
- Read the files on the writer thread: at load, on **Read them again**, when **Set...** or the
  editor needs them and the last read is over a minute old, and on **Check my setup**. Compare
  file times and only re-parse a changed file. The render thread only reads the parsed table.
- **Read only, never written (owner, 2026-12-03):** the addon opens these files for reading
  only and never writes, moves, renames or deletes them (and never copies them anywhere).
- All three files are untrusted input (hand-edited or damaged): size caps (say 1 MB), a cap on
  entries, the XML read with a tiny attribute-only parser of our own (no XML library, no
  entities, no DTD), JSON through our usual checks. Add them to `docs/security-review.md`.
- Map them to `Hotkey::Combo`. **Every warning names its source and date** ("Ctrl+F1 is
  'Profession skill 1' in your game keys (from Nexus, 24 Feb)"), so a stale file never looks
  like the truth.
- **When a hotkey is set (owner, 2026-12-03): a warning, not a refusal, that the player must
  acknowledge.** If the new combo is a game bind, another addon's bind or another program's
  Windows shortcut, a pop-up says what uses it and why that's a problem (the key does both, or
  never reaches the addon), with **Use it anyway** and **Pick another key**. The hotkey is only
  saved after **Use it anyway**. Kept as a warning because the files can be out of date and the
  player may know better. The editor's yellow/red line stays under the hotkey afterwards.
- **Check my setup (owner, 2026-12-03):** a line that compares every macro's hotkey against all
  the other sources: the game's binds (with their source and date), Nexus' and other addons'
  binds, other programs' Windows shortcuts (built in #146), and other macros active in the same
  place (the shared-hotkey rule). Lists each clash as "Ctrl+F1 (Say hello): game key
  'Profession skill 1'", worst first; OK when there's none.

**Wiki (owner, 2026-12-03): a well documented page of its own**, for example `Game-Keys.md`, in
the feature's PR (in `_Sidebar.md` and linked from `Home.md`, and from Sending-Macros' hotkey
part and Safety-and-Troubleshooting's Check my setup). It covers:
- where each file is (the game's saved bindings, Nexus' `GameBinds.xml` and `InputBinds.json`,
  with the full default paths for Steam and the standalone install), and that `Local.dat` and
  the game's memory are never read, and why;
- what each file contains (actions with a primary and a secondary key; addons' binds with
  modifiers and pass-through), in plain words with a short example;
- what the addon uses them for (the warning when setting a hotkey, the editor's line, Check my
  setup) and what it doesn't (nothing is sent, nothing leaves the PC, nothing is kept beyond
  what's needed for the warnings);
- that the addon **never writes to, moves or deletes** these files, only reads them;
- how to save the bindings in the game, step by step (the same steps as the pop-up), how the
  source and date shown are picked (newest wins), and what to do when they're stale;
- what happens when a file is missing or can't be read (the defaults, said so on screen).

**Advanced option (owner, 2026-12-03): no.** It only makes the hotkey warnings right for everyone,
so it works with the box off. This replaces the 2026-11-25 decision to put it behind the box.

### Wait for the player to finish typing in chat (added 2026-12-03, owner: new feature)

Today a macro started while the game's chat box is open (the player is typing) is refused with an
error (`IsTextboxFocused`, "Input safety"). New: a checkbox in the settings, **Wait until I've
finished typing in chat** (off by default), that holds the macro instead and sends it once the
chat box is closed again, after a delay.
- **The delay (owner, 2026-12-03):** a number box next to the checkbox, **2 to 10 seconds**,
  default **2**. The wait starts when the chat box closes (MumbleLink's `IsTextboxFocused` goes
  false). Maximum 10 s because the wait only starts once chat is free: 10 s after the player's own
  message is plenty, and longer means they're back in a fight or a jump and a macro that suddenly
  opens chat is a surprise; the place can change too.
- **Give up (suggested 2026-12-03):** if chat is still open 60 s after the macro was started, it's
  dropped with a short alert ("Say hello wasn't sent: chat was open too long"), so nothing waits
  forever.
- **What waits:** a macro started by **Send now**, the quick menu or a click, and a macro already
  waiting to send when chat opens. Hotkeys are still ignored while typing in chat (their keys are
  letters being typed, by design), so a hotkey is never queued.
- **One at a time:** one macro may wait; starting another while one waits is refused with the
  reason, like a press while a macro is sending. The library shows that one is waiting (with a
  Cancel), and the send log gets a "waiting for chat" entry.
- **Before it sends:** everything the sender checks today is checked again at that moment (the
  game in front, gameplay, the macro still active where the player is, the chat box still
  closed). If the player opens chat again during the delay, the wait starts over.
- **Input path:** the wait lives on the render thread (no new thread); the sender is only started
  when it's due, so `Sender`/`SendPlan` don't change. A `settings.json` setting (additive).
  Opus, and a code review at high.

**Advanced option:** no. It only makes sending safer and is its own opt-in.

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

Moved up 2026-12-02 (owner): four ideas from section 5, rated small or tiny (each says why). The
section is re-ranked smallest and safest first: the channel tags, the setup check, folder
colours, the quick menu keys, the send log (it touches the sender), then the Pie UI theme (an
untrusted input from another addon). The setup check was built on 2026-12-02 ("Check my setup",
in `docs/design.md`).
Dropped 2026-12-03 (owner): "Brainstorm: catch keys that Windows gives to other programs" (find
which key another program's Windows shortcut took during **Set...**). Not worth it: Windows never
passes such a key on, so a sweep of about 500 combos could only list the taken keys, not the one
pressed, and still miss programs that use keyboard hooks; a system-wide hook looks like a
keylogger to anti-virus tools, and raw input would replace the game's own. The **Set...** hint
(#146, reworded the same day) already tells the player to pick a different key, and a set hotkey
that's taken still gets the editor's red line and the Check my setup line.
The channel tags, the quick menu keys and the send log were built on 2026-12-02, before the beta
("Channel names after macros", "Quick menu search" under "Features", and "Send log", in
`docs/design.md`). The send log didn't need the sender after all: it's built on the render
thread from what the UI already learns when a send starts and ends.

### Folder colours (added 2026-12-02, brainstorm)

**Difficulty (2026-12-02):** **small**. One optional field on folders (`macros.json`, additive, so `kFormatVersion` stays), kept in exports and imports, a palette in the folder's editor, and the tree row drawn in it. Needs format tests and a sample.

Pick a colour for a folder (a small palette, not free RGB) so *Raids*, *WvW* and *Guild* stand
out; macros keep their channel colour. Saved in `macros.json` (additive) and kept in exports.
- **Player:** a large tree reads faster. **Developer:** small; one field, one picker in the
  folder's editor.

**Advanced option?** No: looks only.

### Use Pie UI's theme for our windows (added 2026-11-29, owner)

[Pie UI](https://github.com/PieOrCake/pie_ui) is a Nexus addon that replaces the game's HUD and
has themes of its own. When it's installed and loaded, show a checkbox in the settings (Text
and language tab, next to **Text size**), for example **Use Pie UI's colours in this addon's windows**, so our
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
- Ties in with the UI review (`docs/design.md`, "Library look"): that keeps Nexus' theme by
  default, and this is the player's own opt-in exception.

**Advanced option?** No (owner, 2026-11-29): the checkbox only shows when Pie UI is loaded, is its
own opt-in (off by default), and only changes colours, nothing about what's sent. Like
**Use language files from the localization folder**, it has its own checkbox instead.

## 3. Bigger features

Re-ranked 2026-12-02 (owner): six ideas came up from section 5, rated medium or large (each says
why), and the step-by-step macros are new. Order: what helps the first release (the test
checklist), then what most players see or use, then the bigger pickers, then the items that
need more brainstorming and sit closest to ArenaNet's macro policy. The test checklist was
built on 2026-12-02 ("Test checklists" in `docs/design.md`).

### Preview in the game's chat look (added 2026-11-29, owner: from the UI review)

From the frontend-design review (the rest of it is built: `docs/design.md`, "Library look"):
spend the UI's one bold touch on the thing at the heart of the addon, the chat line in GW2's own
channel colours. Today **Preview** shows the command that gets typed (`/p I'll wait for you...`,
`DrawLinePreview`). Show each line the way it will appear in the game's chat, in its channel's
colour, with the typed command small and grey under it, so players see the result rather than
the mechanics. The line rows in the editor could use the same look. Needs an in-game look at the
chat first: how each channel's lines read (tags, name, whisper "To"), with a screenshot for
reference in `docs/reference/`, and what to show for the player's own name (the character name
from MumbleLink, or "You"). A new screenshot row and in-game check when built.
**Advanced option?** No: it's how Preview looks, for everyone.

### Share a macro as a short text (added 2026-12-02, brainstorm)

**Difficulty (2026-12-02):** **medium**. The export JSON and `Exchange::BuildPlan` exist; new are the compact text (a prefix, a version, base64, a size cap), a paste box in the Import window and its checks. The pasted text is a new untrusted input: tests, `docs/security-review.md`, and a quick audit.

**Copy share text** on a macro (or a folder) puts a compact, versioned text on the clipboard
(for example `CHATMSG1:` plus base64 of the export JSON), to paste into Discord or a guild
note. The Import window gets **Paste shared text**: a box to paste it into, then the usual
preview. Today sharing means files in the exports folder.
- **Player:** guilds and raid groups hand out their callouts in a message. **Developer:** reuses
  the export format and `Exchange::BuildPlan`; the pasted text is an untrusted input (size cap,
  same checks as an import file; add it to `docs/security-review.md`).
- Points to settle: a length limit that fits a Discord message, and no hotkeys in shared text
  (as with an export).

**Advanced option?** No: the same as export and import, in a handier form. (Clipboard use here is
the player's own copy and paste, never the sender.)

### Starter packs for roles (added 2026-12-02, brainstorm)

**Difficulty (2026-12-02):** **medium**, mostly content: each pack's macros written, filters set, and every name and line translated into German, French and Spanish; the code reuses `Examples` (one reserved id per pack, or plain copies with none).

Next to **Add the example macros**: optional packs a player picks from, for example *Commander
(WvW and squads)*, *Raids and strikes*, *Fractals*, *Trading and LFG*, each a folder of ready
lines with filters set (squad broadcasts for commanders, map-filtered callouts). Built in and
translated like the examples.
- **Player:** useful macros on day one. **Developer:** content work and translations; reuses
  `Examples` (each pack needs its own reserved id, or none and a plain copy).

**Brainstorm: a pack library to pick from (owner, 2026-12-02).** How players find and get packs,
and whether they must be built in. Three ways, which can be combined:
1. **Built in** (like the examples): the packs are resources in the DLL.
   - Works offline, nothing new to trust: the packs went through the same release, VirusTotal
     scan and review as the code. Translated with the rest (`TR`/`TX` texts, the tests require
     de/fr/es).
   - But every new or fixed pack needs a release, and the DLL grows with each (small: a pack is
     a few KB of JSON). A good fit for a handful of packs the project maintains.
2. **A list in a repository, downloaded on demand:** a `packs/` folder in this repository (or a
   repository of its own, `GW2_Chat_Messages_Packs`) with an `index.json` (each pack's id, name,
   description, language(s), version, size, SHA-256) and one export file per pack. A **Get packs**
   window fetches the index from a built-in address (`raw.githubusercontent.com/...`, the
   `Http` module, worker thread, as for the map list), lists the packs, and imports the one
   picked through the import preview (`Exchange::BuildPlan`).
   - Packs can change between releases, and players could send in packs as pull requests,
     reviewed before they're merged.
   - New: a network input and downloaded content, both untrusted (`docs/security-review.md`):
     the index and each pack get size caps, the pack's hash must match the index, the address is
     built in (never from the index), and a pack goes through the same checks as any import
     (what's refused, unknown channels, `{txt}`/`{json}`, control characters). A quick audit
     and a new area in the security scan.
   - Trust: anyone with write access to the repository can change what players download. Branch
     protection and review on `packs/` help; signing the index (a key built into the DLL, as
     under "Signed language files" in section 4) would make a changed index fail.
   - Offline or GitHub down: the window says so, and the built-in packs (if any) still show.
   - Translations: one file per pack and language (`commander.de.json`), or a pack with texts
     in several languages; the window shows the player's language first, then English.
3. **Shared by players, outside the addon:** packs as plain export files posted anywhere (a
   forum, Discord), imported with the Import window as today, or as a short text (see "Share a
   macro as a short text" above). No code beyond what's there, but nothing reviewed either.
- **Versions and updates:** a pack has a version; an import remembers which pack and version a
  folder came from (an optional field, additive), so the window can say "a newer version of
  Commander is available" and offer the import preview again (changed lines shown, the player's
  own edits kept or replaced: their choice).
- **Size and frame rate:** the index is fetched only when the window opens (and at most once an
  hour), never at start; the list is cached in memory; nothing runs per frame but drawing.
- **ArenaNet's macro policy:** packs hold ordinary macros, each line sent by the player; the
  list's rules would refuse packs that try to automate anything (timed or repeating lines).
- A start: built-in packs first (1), then the downloaded list (2) once there are more than a
  few, with the same index format so built-in packs can move there later.

**Advanced option?** No for built-in packs: they're ordinary macros. For the downloaded list,
to settle in the brainstorm (it fetches from the internet on the player's click, like the map
list, which isn't behind the box).

### Translator mode (added 2026-12-02, brainstorm)

**Difficulty (2026-12-02):** **medium**. Knowing which texts are untranslated is easy (`Localization`), but marking them where they're drawn isn't: `T()` returns plain text used by many kinds of widgets. A simpler first version: a window listing this language's missing and unused texts, with a search, and the key copied on click.

With **Use language files from the localization folder** on, a second box shows untranslated
texts in a marked colour and each text's English key on hover, so a translator sees in game what
is missing and where. `CONTRIBUTING.md` points to it.
- **Player:** none directly. **Developer/translators:** much quicker checks of a new language.

**Advanced option?** No: it sits under the language files' own opt-in.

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

### A tabbed macro editor, chosen in the settings (added 2026-11-26)

**Difficulty (2026-12-02):** **medium to large**. Layout B's pieces can be shared, but every check and screenshot of the editor then needs both layouts, with Advanced options off and on; the warning marks on tabs and the folder view add design work.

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

### A chat link picker (items, skills, waypoints) (added 2026-12-02, brainstorm)

**Difficulty (2026-12-02):** **large**. Skills are a manageable list, but the GW2 API has no search by name for items: it lists about 70,000 ids, fetched in pages of 200 per language, so the item list means a big download and cache (or only items the player looks up by id). Waypoint codes need the continent and floor data (shared with the location placeholders in section 5).

Waypoint and item links are typed as text today (`[&BDAEAAA=]`), which means finding the code
somewhere else first. A **Link...** button next to the message box: search the GW2 API's items,
skills or waypoints by name (in the player's language), and it inserts the chat code at the
cursor. Cached like `maps.json`, fetched on a worker thread.
- **Player:** trading, LFG and guild missions ("meet at [waypoint]") in seconds. **Developer:**
  medium; reuses `Http` and the map cache pattern. Waypoint codes need the map data (shared with
  the location placeholders below).
- Points to settle: how big the item list is (download on demand by search, not all of it), and
  that only the API's own codes are inserted (no free-form decoding).

**Advanced option?** No: it inserts ordinary chat text, like typing it.

### Step-by-step macros: the next message each time (added 2026-12-02, owner)

**Needs more brainstorming (owner, 2026-12-02):** if we look at building it, brainstorm it
further first; the points below are a start, not a design.

A macro type with a list of steps (step 1, step 2, step 3...). The first time it's sent (click,
quick menu or hotkey) it sends step 1, the next time step 2, and so on: one message per press,
for raid mechanics called in order, a guided event, or a run of trade or LFG lines.
- **Player:** one hotkey for a whole sequence instead of one per step. **Developer:** the sender
  stays the same (each press is a normal one-message send); new are the macro type and where
  it remembers its next step.
- Points to settle:
  - after the last step: start again at step 1, stop until reset, or stay on the last;
  - a reset: a second hotkey, a right-click **Start over**, after some minutes without a send,
    on a map change, or at the game's start;
  - whether the next step is saved (`macros.json` or `settings.json`), so a restart keeps it;
  - what the editor, the tree, the quick menu and the hover preview show ("next: step 3 of 5"),
    and whether a step can have several lines;
  - how it fits the Raw text tab, exports, imports and the Blish HUD import;
  - ArenaNet's macro policy: each press is still one action the player starts, which keeps it
    far from timed lines and repeating macros, but say so when registering with Raidcore.

**Advanced option?** Suggested no (each press sends one message the player started), to settle
in the brainstorm.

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

**Needs more brainstorming (owner, 2026-12-02):** if we look at building it, brainstorm it
further first; the points below are a start, not a design.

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

## 5. New ideas to discuss

Re-ranked 2026-12-02 (brainstorm after #128-#132), most worth doing first. Each idea is weighed
for players (how many need it, how often) and for development (size, risk to game input, and
whether it helps finish section 1: testing and the first release). In short: small things that
help new players and the in-game testing first (setup check, send log, test checklist, lock),
then sharing and everyday comfort, then looks, then the Advanced-only and big items, and last
what touches the input path the most. Earlier history: ranked 2026-11-23 and 2026-11-24;
Duplicate, the map refresh, own language files, notes, split a long line and the quick menu
keyboard moved to section 2, and the Blish HUD import to section 1 (2026-11-26); filters by
character or profession were dropped (not needed), and timed lines moved to section 3. On
2026-12-02 (owner) ten ideas were rated for difficulty and moved: the channel tags, the setup
check, folder colours and the send log to section 2; the test checklist, sharing as text, the
chat link picker, starter packs, the tabbed editor and translator mode to section 3.

### Lock the library (added 2026-12-02, brainstorm)

A padlock button in the toolbar: while locked, the tree and the editor can't be changed (no
drag, rename, delete, line edits; the grab handles are greyed), but everything can still be
sent, searched and previewed. With grab handles on every row, a stray drag in the middle of a
fight is now easy.
- **Player:** a library set up once stays as it is. **Developer:** small; one flag checked where
  actions are queued (`s_Pending`), plus greyed controls.
- Points to settle: saved in `settings.json` or only for the session; whether the quick menu's
  right-click Favourite still works while locked.

**Advanced option?** No: a simple, visible safety switch, off by default.

### Ask before sending to a big channel (suggested 2026-11-23)

A per-macro "ask first" box, so a macro for Map,
Squad broadcast or Guild shows a small Yes/No before it types anything. Guards against a wrong
click in the quick menu. Points to settle: whether hotkeys skip it, and where the question
shows (a Nexus alert can't take a click). Advanced option? No (2026-11-26): it's a safety
feature.

### Character placeholders: `{name}`, `{profession}`, `{spec}`

From MumbleLink's identity (already read for the map), e.g. "LF2M, {spec} here".

- Points to settle: profession and specialization names in the user's language (the GW2 API
  gives them; ids alone come from MumbleLink), and what to send when the identity isn't there
  yet (an error, like an unknown map).

**Advanced option?** No (2026-11-26): like `{map}`, it fills in text from MumbleLink.

### Keyboard shortcuts in the library (added 2026-12-02, brainstorm)

While the library window has focus (never while a text box is open, never reaching the game):
up/down to move the selection, left/right to fold folders, F2 to rename, Delete to delete (or to
the trash bin), Ctrl+D to duplicate, Ctrl+F to the search box. Not Enter to send.
- **Player:** big libraries without the mouse. **Developer:** small; the actions exist, only
  the keys are new. ImGui's own focus rules keep them out of the game.

**Advanced option?** No: standard list keys, only in our window.

### How often each macro is used (added 2026-12-02, brainstorm)

Count sends and the last send per macro (in `settings.json`, by id, like Recently sent), show
them in the editor's header ("Sent 34 times, last 3 days ago"), and add "Not sent in 30 days" to
the search's filters, to tidy a library that has grown.
- **Player:** find what's worth a hotkey and what to delete. **Developer:** small; one write
  per send through the writer thread.

**Advanced option?** No: read-only numbers. (Off switch in the settings for those who'd rather
not keep them.)

### Send to another channel once (suggested 2026-11-23)

Right-click a macro in the quick menu > "Send to..." with a
channel list, so a Say macro can go to Party once without editing it. Whisper lines keep their
recipient. Advanced option? No (2026-11-26).

### Favourites in your own order (suggested 2026-11-23)

Drag favourites into an order of their own in the quick
menu, instead of library order (the first version uses library order). Advanced option? No
(2026-11-26).

### Copy to clipboard as a fallback

**Advanced option (owner, 2026-11-25):** when it's built, it goes behind the **Advanced options**
checkbox (`src/Advanced.*`; `docs/design.md`, "Advanced options"): hidden, and not working, while
the box is off.

When a send is refused (game not focused, a text box already open...), offer "Copy the text"
so the user can paste it themselves. The sender itself still never uses the clipboard; this is
only a user action, and only for one line at a time (or all lines joined).

### A random pick inside the macro: `{pick a|b|c}`

**Advanced option (owner, 2026-11-25):** when it's built, it goes behind the **Advanced options**
checkbox (`src/Advanced.*`; `docs/design.md`, "Advanced options"): hidden, and not working, while
the box is off.

Sends one of the choices at random, e.g. `/s {pick hi|hello|o/}`. It brings back the most-used
part of `{txt}` (a random line) with no file reading: every choice is written in the macro.

- Points to settle: the separator (`|`), how to write a literal `|`, whether empty choices are
  allowed, and a limit on the number of choices. The chosen text is a value, so the SEC-013
  mask applies (it can't start a command), and the length check uses the longest choice.

### Your own text values (suggested 2026-11-23)

Placeholders you define once on the options page, like
`{v:guild}` = "[TAG] My Guild" or `{v:raid}` = "Wing 4", used in many macros and changed in one
place. Text only, never files or addresses (the SEC-013 mask applies, as for `{map}`).
**Advanced option (owner, 2026-11-25):** behind the **Advanced options** checkbox when built.

### Fill-in values when sending: `{ask:Boss}` (added 2026-12-02, brainstorm)

A placeholder that asks for its value at send time: a small box over the game ("Boss:") with
the last value filled in; Enter sends, Escape cancels. For LFG and callouts that change each
time ("LFM {ask:Fractal level} T4").
- **Player:** one macro instead of ten. **Developer:** touches the input path (the prompt is on
  the render thread before the plan is built; the value gets the SEC-013 mask), so an Opus task
  with a high review.
- Points to settle: what a hotkey does (open the box, which takes the keyboard from the game
  until it's closed), and never more than one box.

**Advanced option?** Yes: it opens a text box from a hotkey, which surprises anyone who doesn't
expect it, and few players need it.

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

### Undo for edits (suggested 2026-11-23)

Ctrl+Z in the library for the last few changes (rename, move, delete, line
edits), like Undo import but for everyday edits. Bigger; needs a snapshot or change list.
Advanced option? No (2026-11-26).

### A published schema for `macros.json` (added 2026-12-02, brainstorm)

A JSON Schema file for `macros.json` and exports in `docs/`, checked by the tests against
`tests/samples/`, so other tools (a web editor, a converter) can read and write the format, and a
format change shows up as a schema change.
- **Player:** none directly. **Developer:** the saved-file rules ("Saved files") become
  checkable; the YAML/JSON checker is already in use for the workflows.

**Advanced option?** No: documentation and tests, nothing in game.

### A screenshot mode (local builds only) (added 2026-12-02, brainstorm)

`docs/screenshots.md` asks for 55 pictures in set-ups that take time to arrange. A local-build
switch (like the frame recorder) that loads the sample library, opens the windows at fixed sizes
and positions for a chosen screenshot group, and hides the player's own character and account
names.
- **Developer:** consistent pictures and quicker retakes. **Player:** none, so never shipped.

**Advanced option?** Yes, as the frame recorder is: local builds only, behind the box.

### A radial quick menu (added 2026-12-02, brainstorm)

Hold the quick menu key and flick the mouse towards one of up to eight favourites, release to
send. Fast for a few callouts in combat.
- **Player:** the quickest way to send. **Developer:** bigger, and close to the input path: the
  hold-and-release reading must never block or swallow game input (Nexus InputBind events only),
  and a release outside a slice must send nothing.

**Advanced option?** Yes: rare need and surprising behaviour for anyone who presses the key
expecting the normal menu.
