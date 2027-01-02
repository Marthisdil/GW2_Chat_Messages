# GW2 Chat Messages — design

A Nexus addon that sends pre-written chat messages. It is modelled on the Blish HUD module
[bhm-chat-macros](https://github.com/agaertner/bhm-chat-macros) (v0.15.16, the version on its
`main` branch). The main difference is that macros are kept in a folder tree that the user builds.

## Decisions (2026-11-20)

| Topic | Decision |
|---|---|
| Tree depth | At most **6 levels of folders** (root → folder 1 → … → folder 6). Macros can sit at the root or in any folder. |
| Features | Every chat feature from bhm-chat-macros, including raw edit mode and `.txt` import/export. **No voice commands.** |
| Multi-line | A macro is an ordered list of lines. Each line has its own channel and its own message. One trigger sends the lines in order. |
| Hotkeys | Each macro can have a hotkey. CTRL, ALT and SHIFT modifiers are allowed, and so are mouse buttons (Mouse 3/4/5 only with a modifier, since 2026-11-21). Built into the addon, set in the macro editor (not Nexus keybinds). While one is being set, a key Windows saw pressed in the game's window that never reached our hook (Nexus, another addon or another program's global shortcut took it: in-game check F1, Ctrl+F1) ends the wait after a second with an error naming it; skipped: keys held since the capture started or since the game was last in front, Windows-key shortcuts, Alt+Tab/Alt+Esc/Ctrl+Esc, mouse buttons with the cursor outside the game's window; a plain Escape cancels (2026-12-03: `Hotkey::MissedKey`, `Hotkeys::PopMissed`; read-only `GetAsyncKeyState`, only during a capture). Another program's Windows global shortcut (`RegisterHotKey`) is taken before any window or `GetAsyncKeyState` sees the key, so that check can't catch it (F1 again, 2026-12-03: Ctrl+F1 was one on the tester's PC). Instead: **Set...** shows a hint after `Hotkey::kHintAfterSec` (4 s) with no key, and a set hotkey is checked by `Hotkeys::WindowsShortcut`: on its own probe thread, `RegisterHotKey` for the combo and, if Windows gives it, `UnregisterHotKey` at once (`ERROR_HOTKEY_ALREADY_REGISTERED` = taken); answers cached per combo (`Hotkey::ShortcutCache`, rechecked after a minute while shown, mouse buttons never checked). A free combo is ours for that instant, so a press then would be lost: the probe is skipped (`Retry`, after `kShortcutRetrySec`) while the combo's key or one of its modifiers is held. Programs that swallow keys with a low-level keyboard hook can't be detected: only the hint covers them. Taken: a red line under the hotkey, "(another program uses the key)" on the section's title, and a *Hotkeys* line in Check my setup. Not behind Advanced options: it only warns. The player's own game keys and Nexus keybinds come from their files since 2026-12-03 (see "Game keys"). |
| Import/export | Folder structure is carried along. An import **always shows a preview** (folders created, where each macro goes, conflicts) and changes nothing until the user confirms. |
| Game usability | Top priority: the addon must never break normal game input. See "Input safety". |

## Data model

```
Node   = Folder | Macro            (each has a stable id: 64-bit random, hex in JSON)
Folder = { id, name, children: [Node], expanded, colour? }   (a chain, a folder-type node: also note?)
Macro  = { id, title, lines: [Line], gameModes: PvE|WvW|PvP, mapIds: [int], linkFile?, note? }
Line   = { channel, message, whisperTo?, squadBroadcast? }
channel ∈ Current, Emote, Say, Map, Party, Squad, Team, Reply, Whisper,
          Guild, Guild1..Guild6
```

- The library is in A-Z order by default (folders first, then macros, at every level), or the
  order the user arranges by hand when **Arrange the library by hand** is ticked ("Library
  order", built 2026-12-17).
- The 6-folder limit is checked on create, move and import. If moving a folder would push any of
  its descendants past level 6, the move is refused and the UI explains why.
- Storage is `<GW2>\addons\GW2_Chat_Messages\macros.json`, written via a temp file and then renamed.
  A `macros.json.bak` of the previous version is kept, and backups on a schedule (see "Backups").
- Messages are limited to 199 characters each, after placeholders are filled in. This is the same
  limit bhm uses. The editor shows a live character count.
- **Chains** (2026-12-16) are a second tree next to the library: `Chain = Folder with chain: true`,
  only under the top-level `"chains"`, holding only macros (see "Chained macros").
- **Scheduled** (2026-12-24) is a third tree, saved as the top-level `"scheduled"`: folders and
  macros, each macro with a `schedule` (see "Scheduled macros").
- **Schedule Chains** (built 2026-12-28, not in a release yet) is a fourth tree, saved as the top-level
  `"schedule_chains"`: folders and schedule chains, each holding its stages in order (see "Schedule chains").

## Saved files (2026-11-26)

How the addon changes what it saves (`macros.json`, `settings.json`, exports) without ever losing
or garbling a library, in either direction: an update reading an old file, or an old build
reading a newer one (someone going back a version, or importing a friend's export).

- **Additive vs breaking.** A new field, a new channel or a new setting is **additive**: it
  doesn't change the format number, because older builds keep it (below) and simply don't use
  it. Only a **breaking** change raises the number: a field renamed or given another meaning, a
  value stored another way, something moved. A setting is never given a new meaning under the
  same name: a new name is used instead. **Every PR that changes a saved file says in its
  description whether the change is additive or breaking** (and a breaking one raises
  `MacroTree::kFormatVersion`, adds the upgrade step and a sample file, below).
- **Unknown fields are kept.** Fields this build doesn't know are kept as they are, on the top
  level, on every folder and macro and on every line, and written back on save, so an older
  build never strips a newer feature's data (`MacroTree::Extra`). They're kept only while small
  (at most 32 per object, 8 levels deep, 256 values each; the rest are dropped with a warning),
  because the file is an untrusted input.
- **An unknown channel** (a newer version's) keeps its line as written: its channel key, message
  and recipient are kept and saved, the editor shows it as "? key" in red with an error, and the
  line is **never sent** (`SendPlan` refuses it; Raw text, .txt export and link files refuse
  such a macro, so the line can't turn into a current-channel line). Picking a channel in the
  editor replaces it.
- **A newer `macros.json` opens read-only.** A format number above this build's is read (what
  it knows), the library window says it's read-only, and nothing is saved over it: sending
  works, edits aren't saved (backups copy the file as it is). Update the addon to edit it.
- **Upgrades.** An older format is upgraded as it's read, one step per format number (the
  parser branches on `Format`), and before the first save in the new format the old file is
  copied once to `macros.json.v<N>.bak`. Every format has a sample file in `tests/samples/`
  (`macros_format<N>.json`) that the tests read, so an old format can never stop working.
- **Exports** follow the same rules: they carry `format`, `saved_by` and `"kind": "export"`. A
  newer export still imports: what this build knows is used, the rest kept, the import window
  warns, and the preview marks such items **NEWER VERSION**.
- **`settings.json`** has `"format": 1` (`Storage::kSettingsFormat`), added when it's missing;
  a newer number is kept. Unknown settings are always kept (the file is read and written whole).
  Every write keeps the previous file as `settings.json.bak` (2026-12-10). At load, a
  `settings.json` that can't be read (not a JSON object, or over `Storage::kMaxSettingsBytes`) is
  renamed to `settings.json.unreadable-<time>` and the `.bak` is used; if that can't be read
  either, the defaults. The error window says which (`Storage::TakeSettingsLoadNote`, shown by
  `Ui.cpp` at load), and the settings in use are written at once, so a crash before the next
  change can't leave no `settings.json`. A missing `settings.json` is a reset (the defaults; the `.bak` isn't used).
  If the unreadable file can't be renamed, saves don't copy it over the `.bak` until one
  replaces it. The choice is `SettingsFile::Choose`, tested by `tests/SettingsFileTests.cpp`.
- **Format 1** (the first release's) is:
  - top level: `format`, `saved_by` (the addon version that wrote it), `kind` (`"library"` or
    `"export"`), `root`, `trash` (left out when empty);
  - folders and macros: `type`, `id`, `name`, `favourite`, `colour` (folders, since 2026-12-04,
    additive; read and written on macros too, for a newer version), `expanded` (folders), `game_modes`
    and `map_ids` (left out when empty: everywhere), `children` (folders), `lines`,
    `link_file`, `hotkey`, `cooldown_sec` (macros, each only when set);
  - lines: `channel`, `message`, `whisper_to` (whispers), `squad_broadcast` (squad);
  - a field name is known on every kind of item, so an existing name put on another kind isn't
    kept by older builds (they drop it): use a new name, as `chain_note` does for a chain's note;
  - trash items: `item`, `from_ids`, `from_names`, `from_index`, `deleted_at` (UTC,
    `"2026-11-21T14:03:00Z"`, shown in local time);
  - `chains` (since 2026-12-16; left out when there are none): `children` (folders of
    chains and `"type": "chain"` nodes) and `trash` (chain items in the bin). See "Chained
    macros".
- **Format 2** (2026-12-16, `kFormatVersion` 2) is format 1 plus `chains`, and is written only
  while there are chains (else the file stays format 1), so an older build, which could drop
  `chains` and save over it, opens it read-only instead (see "Chained macros", "An older
  build"). No upgrade step; sample `tests/samples/macros_format2.json`.
- **Format 3** (2026-12-24, `kFormatVersion` 3) is format 2 plus `scheduled`, written only while
  there's something in it or its part of the trash bin, for the same reason (see "Scheduled macros",
  "Saved files"). No upgrade step; sample `tests/samples/macros_format3.json`.
- **Format 4** (2026-12-28, `kFormatVersion` 4) is format 3 plus `schedule_chains`, by the same rule (see
  "Schedule chains", "Saved files"). No upgrade step; sample `tests/samples/macros_format4.json`.
- **JSON Schema** (2026-12-22): `docs/macros.schema.json` (draft-07) describes formats 1 to 4,
  libraries and exports, for other tools and for checking files made by hand. It describes what the
  addon writes, so it's stricter than the reader, which repairs what it can; unknown fields are
  allowed everywhere, and an unknown channel too. A file above format 4 fails: a breaking format
  needs a new schema. **A new field, channel, colour or limit goes into the schema in the same
  PR**: `tests/SchemaTests.cpp` compares it with the code (`MacroTree::SavedFields`) and writes a
  library with every field set to `build/tests/schema/`. Then `tools/check_schema.ps1` (run last
  by `run_tests.ps1`) validates that and `tests/samples/` with `check-jsonschema`, and
  checks that every file in `tests/samples/schema/bad/` is refused at the place its
  `must_fail_at` names. Without `check-jsonschema` it says SKIPPED; the Build workflow installs it
  and requires it.
- **Maps visited** are the player's own, so they're in `settings.json` (`visited_maps`), not in
  `maps.json`, which is only a cache that may be thrown away.
- Advanced options: no. This is invisible plumbing, the same with the box off and on.

## Features carried over from bhm-chat-macros

- **Duplicate** (built 2026-11-26 from the todo list; `Tree::Duplicate`, tested in
  `tests/MacroTreeTests.cpp`): right-click a macro > **Duplicate**. The copy goes right below it
  and is selected. It keeps the lines, filters, cooldown, note and a newer version's fields
  (`Extra`); it has no hotkey (a hotkey stays unique), isn't a favourite (at most 10, your choice)
  and isn't linked to a file (one file, one macro). Names: "Hello" > "Hello (2)", and "Hello (2)"
  > "Hello (3)", the next free number. Only a trailing " (n)" with 1 to 6 digits and no leading 0
  counts as a number ("Wing (02)" > "Wing (02) (2)"). Folders can't be duplicated. Not behind
  Advanced options: an everyday edit.
- **Moving items** (built 2026-11-30 from the todo list; not behind Advanced options: everyday
  library use). Besides dragging (by the row or its grab handle, "Grab handles"):
  - **Move up / Move down** (right-click): `Tree::Step` (tested in `tests/MacroTreeTests.cpp`).
    One place among its siblings; already first (last) in its folder, it leaves the folder and
    goes just above (below) it, one level per click, so repeated clicks climb to the top level
    (owner's choice: one folder up at a time, and down mirrors up). First (last) at the top
    level, the item is greyed out. A name taken one level up is refused with the usual error
    (`ShowError`), never renamed; leaving a folder can't break the 6-level limit. Off while
    searching or with "Only active here", as before. The folders above it open so it stays in
    view.
  - **Move to...** (right-click): a window of its own (`###chatmsg_moveto`, not a pop-up), the
    item's name in the text at the top (not the title: ImGui cuts a title at "##"), with **Top level** and the library's folders, indented as a tree
    (no macros, no collapsing), and a search box (`Search::Fold`, a folder's name; while
    searching it's a flat list of paths). A place `Tree::CanMove` refuses (the item itself, its
    own subfolders, too deep, a name taken) and the folder it's in now are greyed out, the
    reason on hover. The text at the top says where the item lands: at the end of the folder, or, while the
    library is sorted A-Z, in its A-Z place (a chain's macros are never sorted, so a macro from a chain
    gets a text for both). **Move** (or a double-click) appends it to the picked folder with
    `EAction::Move` (`Flag`: from this window, for the error text), applied right after the
    window's `End` (not through the library's `ApplyPending`: the library may be closed
    meanwhile); the folders above it open and it's selected. What the macro would lose is said
    between the list and the buttons; its room is kept from the start (`MoveToNotes`), so picking a row
    moves nothing under the mouse, and the window is never lower than what it has to show.
    The window closes by itself if the
    item is deleted. Works while searching the library. The list is cached on `s_TreeGen`, the
    item and the search text, rebuilt at least every `kCacheRefreshSec`, and drawn with
    `ImGuiListClipper` (one line per row).
  - **The empty space under the tree** (`##tree_end`, the top-level drop target) has its own
    right-click menu, like the items' menus: **New folder at the top level**, **New macro at the
    top level** (always the top level, whatever is selected: owner, 2026-11-30), **Expand all**,
    **Collapse all**, **Sort A-Z** (the whole library, as the toolbar's button; only while the
    library is arranged by hand, and it asks first: "Library order"). Every other change goes
    through the `Action` queue.
- **Notes** (built 2026-11-26 from the todo list): a macro's **Note (never sent)**, a box about 3
  lines tall in the editor, under the link file. It's shown in grey above the lines in the quick
  menu's hover preview, found by the search ("(found in its note)"), copied by Duplicate,
  exported and imported. Saved as `"note"` in `macros.json` and exports, only when there is one
  (additive, the format stays 1). `Tree::CleanNote` cleans it, also when it's read from a file:
  "\r\n" and "\r" become "\n", other control characters (tabs, C1) become spaces, at most 10
  lines (later breaks become spaces) and 1000 bytes (cut on a character boundary; a longer one
  from a file is shortened with a warning), no spaces at the end of a line, no blank lines at
  the end. The editor's box keeps what's typed while it's being edited and shows a warning past
  1000 bytes. Folders have no note; a chain has (2026-12-22, "Chained macros"). Not behind
  Advanced options: never sent, useful to anyone.

- Per-line channel dropdown plus message box (the "fancy" editor). It has add, remove and
  reorder buttons.
- **Whisper** lines have a recipient field. **Squad** lines have a "broadcast" checkbox, which
  only takes effect when the player is the commander (`Mumble::Identity.IsCommander`) or says they're a
  lieutenant, and a dropdown for who gets it ("Broadcast targets").
- **Raw edit mode**: one line per row, written as you would type it in game (`/s hi`,
  `/w [Name] hi`, `/d ! broadcast`). Switching between the two editors converts losslessly.
  English commands are accepted, and so are the short and long forms in the German, French and
  Spanish clients (taken from bhm's localized resources).
- **Filters**: game mode (PvE/WvW/PvP) and an optional list of map ids. A macro is *active* when
  it matches the current map. Inactive macros never fire from a hotkey.
  *(Built.)* Rules, in `MacroTree` (unit tested in `tests/FilterTests.cpp`):
  - The game mode comes from Mumble's map type. PvP: PvP, GvG and tournament maps. WvW: the WvW
    maps, Edge of the Mists and Armistice Bastion. PvE: instance, public, tutorial, public-mini and
    big-battle maps. Redirects and character creation are "no mode", where only macros active
    everywhere match.
  - A macro needs at least one game mode (the editor refuses to untick the last one). An empty
    map list means any map; otherwise the current map id must be listed (at most 50 ids).
  - A hotkey only counts for active macros, so two macros can share a hotkey if their filters
    never overlap (for example one WvW and one PvE). The editor warns only about overlapping ones.
  - The quick menu lists only active macros, and hides folders without any (except the
    Favourites at its top, shown everywhere, faded). The library tree
    shows every macro, with inactive ones dimmed. **Send now** in the library always works.
  - **Folder filters** (built 2026-11-24 from the todo list; owner's decisions): a folder has
    game modes and a map list too, and **they add up** with the macros' own: a macro (or
    folder) is active only where its own filter and every folder above it allow. Game modes:
    every one on the way up must allow the mode. Maps: every list that isn't empty must have the
    map (an empty list = any map). `MacroTree::ReachOf` combines them (`Reach`: modes, any map or
    the maps in common), used by `IsActive`, `NeverActive` and `FiltersOverlap` (hotkey clashes,
    in the editor and the import preview), so hotkeys, the quick menu, favourites' fading and
    **Only active here** all follow folders. A macro moved into a filtered folder follows it.
    - Why add up and not replace: a folder can only narrow things, so "WvW only" on a folder
      guarantees nothing inside fires in PvE, and a macro's own filter is never silently
      ignored. The catch, filters with nothing in common (a PvE macro in a WvW folder), is shown:
      the editor says "can't be active anywhere".
    - **Where it's set:** the name pop-up (new folder, rename a folder) has **Active in:** PvE /
      WvW / PvP (at least one stays ticked) and says the maps are in the folder's details. The
      folder's details pane has the same **Where it's active** section as a macro (game modes,
      maps, map search, "Active here"). Both editors list "Also limited by the folders above it:
      Raids (PvE), ..." and warn when the node can't be active anywhere.
    - **In the tree:** a folder with its own filter shows a tag after its name, `[PvE]`,
      `[WvW, PvP]`, `[3 maps]`, `[WvW, 2 maps]` (no tags on macros: they already dim). A folder
      that isn't active here (its filter or one above it) is dimmed like a macro, and so is
      everything inside it.
    - **macros.json:** a folder writes `"game_modes"` and `"map_ids"` only when it has a filter,
      so folders without one look as before; they're read like a macro's. No migration: there's
      no release yet, and the owner starts with a fresh library (planning for future format
      changes is a todo item).
    - **Import / export:** an exported folder carries its filter. An imported new folder, or a
      folder that **Replace**s one, brings its filter; **Merge** keeps the existing folder's. A
      too-deep folder that's left out with its contents moved up (**Move the contents of
      too-deep folders up a level**) loses its filter, so those macros are less limited.
  - Map names (GW2 API) come with phase 6; for now maps are entered by id or with "Add this map".
  - **Map picker** (built 2026-11-23 from the todo list, section 2): under the map buttons, a
    "Find a map by name or id" box lists up to 12 matches from the GW2 API's full map list
    ("Name - Region (id)", case and accents ignored; maps you've been to first, then by name), and
    a "Maps you've been to" dropdown lists the last 30 maps you visited (every map change is
    remembered, at most 200, in `settings.json` as `visited_maps`). Clicking one adds it; one already in the list is
    shown greyed. A map id the full list doesn't have is drawn in yellow with "(!)" and a tooltip:
    removed or replaced in a game update (the filter then never matches) or an instance the API
    doesn't list. Filters keep storing ids, so a rename only changes the label. Rules in
    `src/MapCatalog.*` (tested in `tests/MapCatalogTests.cpp`); network and threads in
    `src/MapNames.*`. Not done: the GW2 wiki as a fallback (the API covers the maps people use;
    the wiki refuses automated requests).
- **Quick menu**: the Quick Access right-click menu shows the tree as nested menus, and a
  hotkey-opened window of ours (see "Quick menu window", since 2026-12-16; a pop-up before) shows
  it with folders that open in place, with only the active macros listed. A macro or folder can
  also have a button of its own on the screen (see "On-screen buttons", since 2026-12-16). *(Built: folders
  without macros are hidden; macros are coloured by channel, show their hotkey, and preview their
  lines on hover. The window is opened by a Nexus InputBind, "Open Chat Messages quick menu",
  registered with `"(null)"`. Menu sends report failures as alerts.)*
- **Placeholders** (decided 2026-11-20: **no `{wp}`, `{poi}` or `{area}`**; GW2 API map data is
  only used as a cache, for map names):
  - Built (`src/Placeholders.*`, unit tested in `tests/PlaceholderTests.cpp`): `{time}` (21:05),
    `{hour}`, `{min}`, `{today}` ("Friday, 20.11.2026", weekday in the Windows language),
    `{random}` (0-100), `{random max}` (0-max), `{random min max}` (inclusive, swapped if
    reversed), and `{nexus}` (bhm's `{blish}`: "Chat Messages 2026.11.21.1412").
  - Also built: `{map}` (the current map's name).
  - **Removed (owner, 2026-11-23): `{txt file}` and `{json path url}`.** A shared or imported macro
    could use them to type out a file from the addon folder or to make the PC fetch an address
    (SEC-012, SEC-013). A line that still has one is refused when sent (`Expand` gives an error;
    nothing is typed, and it's never sent as plain text), the editor shows a red note under it,
    and the import preview marks the macro REMOVED PLACEHOLDER (`Placeholders::UsesRemoved`).
    `Http::GetPublic` and `src/NetAddress.*` went with `{json}`; `Http::Get` stays for map names,
    with an address built into the addon.
  - Map names: `src/MapNames.*` asks `https://api.guildwars2.com/v2/maps?ids=...&lang=<lang>` (no
    API key) and caches the names in `<GW2>\addons\GW2_Chat_Messages\maps.json`. The current map is
    looked up in the background whenever it changes; ids the API doesn't know aren't asked again
    for 5 minutes. A bad cache file is just rebuilt. The filter editor shows names instead of ids.
  - **Names follow the addon's language** (2026-11-23): German, French, Spanish and Chinese where
    the API has them, English otherwise (`MapCatalog::ApiLang`). `{map}` types the name in that
    language. Changing the language throws the names away (the visited maps, in `settings.json`, stay) and fetches
    them again.
  - **The full list** (2026-11-23): `/v2/maps` (every id), then the names 200 ids at a time with a
    short pause between requests, on a background thread: on the first run (10 seconds after
    load, so the language has settled), when the list is a week old, when the language changes,
    and with **Refresh map list** on the options page (which also shows how many maps and from
    when, or why the last refresh failed). The list and names are only replaced when every
    request worked. `maps.json` is format 2: `lang`, `maps` (id, name, region), `listed`,
    `listed_at` (UTC seconds); a file in another format is rebuilt. The maps visited moved to
    `settings.json` (`visited_maps`, 2026-11-26): `maps.json` is only a cache. Names and regions must
    pass `Localization::SafeText` and be at most 200 bytes; the file is read only up to 4 MB.
  - **After a game update** (built 2026-11-26 from the todo list): once a minute the render thread
    passes MumbleLink's `Context.BuildID` to `MapNames::Check`. A new build (`MapCatalog::NoteBuild`)
    fetches the full list again a minute later (past the loading screen), and once more a day
    after (the API may list a new map a little after the patch); the weekly refresh goes on. The
    first build ever seen (a first run, or an older addon's `maps.json`) is only remembered, so a
    first start doesn't fetch twice; 0 (MumbleLink not filled in yet) is ignored. A failed fetch
    is tried again after 30 minutes. `maps.json` gains `build` (the last build seen),
    `build_seen_at` (when it was first seen, UTC seconds) and `listed_build` (the build the list
    was fetched under), written when not 0 and kept on a language change (additive). Not behind
    Advanced options: automatic and invisible.
  - Syntax: `{name arg arg}`, case-insensitive, arguments separated by spaces.
  - Differences from bhm, on purpose: an unknown `{word}` is sent as typed (bhm drops the whole
    line), and a known placeholder that fails stops the whole macro with a message (bhm silently
    drops that line).
  - Filled in on the sender's worker thread (`{map}` may wait on the network), before the plan is
    built, so the 199-unit check uses the real text and nothing is typed if a placeholder fails.
    The status shows "Preparing..." meanwhile. A value isn't expanded again. The editor shows "~" on lengths of lines with placeholders.
  - A value can't add a key or a command (SEC-013). Its control characters (C0, DEL, C1) become
    spaces. `SendPlan::Build` refuses typed text with any control character, and a "/" that came
    from a value where chat reads a command: at the start of a box we type into (after any kind of
    space, even after our own `/s `), or right after a command word and its spaces. The game reads
    commands as the text arrives and a channel command empties the box, so in `/g {map}` a value
    `/w Name` would whisper. Kept after `{txt}`/`{json}` were removed: `{map}` and `{today}`
    still bring in outside text. `Placeholders::Result::FromValue` marks the bytes that came from values.
  - Waypoint and other chat links (`[&BDAEAAA=]`) need no feature: they're typed as text and the
    game turns them into links.
- **Preview** (built 2026-11-23; its look since 2026-12-23: "Preview in the chat look"): a button
  next to **Send now** shows what it would type, line by
  line, without sending anything. It goes through `SendPlan::Prepare` (fill in placeholders, then
  `Build` with their origins), the same function a real send uses, so every check runs (199
  units, control characters, SEC-013 commands, an empty whisper recipient or one over
  `ChatLine::kMaxRecipientLength`, 29 units: SEC-035). `SendPlan::Describe`
  turns the plan's steps into the text per box: `/s hello`; for a whisper `/w Name`, then Tab,
  then the message; for a squad broadcast (when the player can broadcast) just the message. On the render
  thread `{map}` uses only the map name cache (`Sender::Preview`): an unknown name is requested in
  the background and the preview says to try again, so the game never waits on the network. An
  error opens the error window ("Clicked Preview for ... (nothing was sent)"). The preview stays
  under the button until the macro's lines change, another macro is selected, or **Close
  preview**. `{random}` and the time are filled in again on the real send, and the preview says
  so.
- **`.txt` link file**: optional two-way sync of one macro with a text file in raw format.
  *(Built in phase 7 part 2; `src/LinkSync.*`, unit tested in `tests/LinkSyncTests.cpp`.)*
  - Set in the macro editor ("Text file link"). A path without a drive is relative to
    `<addon>\links\`; it must end in `.txt`. Two macros can't link the same file. Never a
    network or device path: anything starting with two of `\` and `/` (`\\host\...`,
    `\\?\...`, `\\.\...`) is refused, typed or loaded (SEC-048, owner 2026-12-15), and so is a
    file named like a Windows device (`COM1.txt`, `nul.txt`: Windows 10 opens the device).
  - A `link_file` loaded from `macros.json` or a backup is checked with the same rule
    (`LinkSync::CheckPath`) before every use. One that fails is kept in the macro and the file
    (no data lost) but never stat'ed, read, written or opened; the editor shows the reason as
    "needs attention" and offers only **Unlink**. **Open file** checks the path and the `.txt`
    extension again right before `ShellExecuteW`, and a failure to open shows in the error
    window (SEC-062).
  - Linking: a file that already has lines replaces the macro's lines; a missing or empty file is
    created from the macro.
  - The render thread checks linked files once a second (a stat each; a file is only read when
    its last-write time changed). A file changed since the last sync wins over the macro (it's
    the newer edit); otherwise a macro edited in the addon is written to the file (CRLF, atomic
    temp + rename). Formatting-only differences never cause a write. At load, the file wins.
  - A deleted file is never recreated behind the user's back: the editor says so and offers
    "Recreate the file". A file that can't be read is never overwritten. Over 50 lines: the first
    50 are used and the file's extra lines are kept until the macro is edited.
  - The sync state is in memory only. Unload does a last sync.
  - An advanced option (see "Advanced options"): hidden, not synced and not sendable while the
    box is off. The sync state is kept meanwhile, so turning it back on in the same session
    resolves as usual (a file changed meanwhile wins, otherwise the macro is written).
- **Advanced options** (2026-11-25): one checkbox in the settings' **Advanced** tab (in General until 2026-12-22),
  settings.json `"advanced_options"`, with **[?]** opening the wiki page `Advanced-Options`.
  Features most players never need sit behind it, so the editor stays short and nothing
  surprising happens unless the user turned it on. *(`src/Advanced.*`, tested in
  `tests/AdvancedTests.cpp`.)*
  - Behind it now, and what "off" means for each:
    - text file links: hidden, not synced, and a linked macro is blocked (below);
    - a macro's hotkey cooldown: the row is hidden (a grey line shows a set value) and the
      cooldown is ignored (`Advanced::CooldownSec`); the 1-second guard still applies;
    - the Raw text tab: hidden; the editor is always on Lines;
    - Import's **A whole library**: hidden, macros only;
    - Import's **Keep hotkeys**: hidden and forced off;
    - **Clear a picture or file from my clipboard to send a pasted line** (2026-12-22): hidden and
      not used, its value kept; the refusal says how to turn it on ("Pasting characters the code
      page lacks");
    - **Refresh map list**: hidden (the automatic refreshes go on), and the map picker's hint no
      longer points at it;
    - the **frame recorder** (2026-11-28), only in builds made on the owner's PC: hidden, and a
      recording stops when the box is turned off. Not per-macro; behind the box because it's a
      developer's tool (`docs/performance.md`, "The frame recorder").
    - the **test checklists** (2026-12-02), in the same local builds only: the buttons on the
      options page and the two Quick Access menu items are hidden, but a window that's already open
      stays open. A tool for testing, not a feature (see "Test checklists").
    - the **character lab** (2026-12-10), in the same local builds only (`CHATMSG_CHAR_LAB`):
      its button is hidden and its window closes. Experiments for `docs/todo.md`, section 7, "Special
      characters the code page lacks" (in-game sessions AF and AH; E6 presses Ctrl+V with
      `SendInput`, the owner's exception for the lab, 2026-12-12), not a feature.
    The options page counts the macros that use one (linked, with a cooldown) while it's off.
  - **The Advanced tab** (owner, 2026-12-20; built 2026-12-22; todo 1h): last, after Restore. The
    box, its [?], the description and the counts, then a note of the other places that show
    advanced options, and, with the box on, the local builds' tools (recorder, checklists,
    character lab). It's shown with the box off too, so the box can be found. A settings tab
    with advanced options of its own (General, clearing the clipboard; Library, **Refresh map
    list**) has one **Advanced**
    heading at its bottom, only while the box is on (`AdvancedHeading`). The note comes from
    `Advanced::Places()`: the tab sections, the macro editor's Advanced section and the Import
    window. A new place gets an `Advanced::EPlace` and a row there; a test checks that every place
    has one, and a tab section without one isn't drawn.
  - **Open the Advanced tab:** where a linked macro is refused (the error window,
    `Report::AdvancedHint`; its editor's yellow note; "Check my setup"'s Advanced options line,
    `Item::Advanced`) a button opens our Settings window at the tab (`ShowAdvancedTab`). Tooltips
    and Nexus alerts can't hold a button: they keep the text.
  - Your own language files were behind it from 2026-11-25 to 2026-11-26; they now have their
    own opt-in next to the Language dropdown ("Languages"), since players who use a language file
    don't need the other advanced features.
  - Planned behind it (owner, 2026-11-25; each in `docs/todo.md`): timed lines, macros
    that repeat by themselves, copy to the clipboard as a fallback, and your own text values
    (`{v:...}`). "Scheduled macros" was on this list; on 2026-12-23 the owner took it off, since
    each send is a click.
    Reading the player's real keybinds was on this list too; on 2026-12-03 the
    owner took it off: it only makes the hotkey warnings right, so it works with the box off
    (`docs/todo.md`, section 1). `{pick a|b|c}` was on it too; on 2026-12-06 the owner took it off
    with "Send one line at random" (neither is behind the box: one press still sends one
    message). A per-macro feature (a placeholder,
    timed lines) goes into `Advanced::Uses`, so a macro using it is blocked while
    the box is off; one that isn't per-macro (the clipboard offer) is simply hidden
    and not used while it's off. A placeholder behind the box is left as typed while it's off,
    so the macro is blocked rather than sending a raw `{v:guild}`.
  - Off: the feature's UI is hidden, and a macro that uses one is blocked: its hotkey never
    fires (one Nexus alert per press when no other macro takes the key), the quick menu shows it
    faded and unclickable (search Enter skips it), Send now shows the error window, and the
    library dims it with a note in its editor. Its settings, hotkey included, are kept; the
    hotkey still counts in the "Also set on" warning.
  - Default: off, for everyone (owner, 2026-11-25: there are no users yet, so no update rule).
    Only a saved `true` turns it on.

## Macro editor layout (decided and built 2026-11-26)

*(Owner's pick from five drawn options, to-do "Look at the layout of the macro settings": layout
B, one column, most-used first. Built in `Ui.cpp` (`DrawDetailsHeader`, `DrawMacroEditor`,
`DrawAdvanced`); the folding state is `src/EditorLayout.*`, saved as `"editor_sections"` in
`settings.json` (`where`, `hotkey`, `note`, `advanced`, and since 2026-12-24 `schedule`; Schedule, Hotkey and Note open by default). A tabbed layout as a choice on the options page is in `docs/todo.md`, section
4.)*

The details pane for a selected macro, top to bottom:

- **Header:** the name, with **Send now**, **Preview** and a **...** menu (Rename, Delete,
  Duplicate) on the same row (they wrap under it when the pane is narrow). Under it one grey
  line: the folder path, the hotkey and where it's active ("Examples > Basics · Ctrl+F1 ·
  Everywhere"). It replaces today's "Macro" / name / "In: ..." / Rename and Delete rows.
- **Lines** first, under a "Lines (n)" header with **Placeholders (?)** on its right. One row per
  line: its number, the channel drop-down (in the channel's colour), the message box, the
  character count, move up/down arrows and a delete **x**. A Whisper line has a narrow
  **Recipient** box in the same row, a Squad line its **Broadcast** tick box. A line over 199
  characters gets a red count and one red sentence under the row. A wide **+ Add line** below.
  A macro made with **New macro** starts with one empty line to Current, its message box focused
  (owner, 2026-12-02; only there: imports, the examples and Duplicate keep their own lines).
  Today each line takes three rows (arrows, channel and Remove; the text; the count).
- **Three folding sections**, each showing a summary in its header when closed:
  **Where it's active:** Everywhere / PvE, 3 maps ...; **Hotkey and favourite:** Ctrl+F1;
  **Note:** its first words. A warning shows in the closed header too (a shared hotkey, "can't
  be active anywhere"), so folding never hides a problem.
- **Advanced**, one folding section at the bottom, only while the Advanced options box is
  ticked: the Lines / Raw text choice, the cooldown and the text file link (later timed lines,
  a schedule ...). With the box off it isn't there at all, with no gap. A macro that uses an
  advanced feature while the box is off keeps its yellow note under the header and a faded
  **Send now**, as today, and a cooldown keeps its grey "kept, ignored" line.

Defaults (owner, 2026-11-26):

- **Folding:** each section's open or closed state is remembered between macros (one state per
  section for the whole library, not per macro), saved in `settings.json`.
- **Send now and Preview** stay in the header only (no second copy under the lines).
- **Moving lines:** the up/down arrows, and a grab handle at the start of each row (built
  2026-12-01, "Grab handles").
- **Folders:** the same header (name, **...** menu, path and summary) plus **Where it's active**
  and the folder's other settings; a folder has no lines, hotkey or note.
- Works at small window sizes and big text sizes: one column, rows wrap (`UiFont::Row`), sizes
  from `Px()` or measured text.
- When built: new screenshots of the pane with the box off, and with it on where it differs;
  the in-game checks for the screens it changes.

## Special character picker (built 2026-12-23)

*(From the to-do items "Special character picker" and "Pasted lines: the follow-ups", part 2;
decided by the owner on 2026-12-12 and 2026-12-23. The research, the tabs and what's left out:
`docs/reference/gw2-chat-characters.md`, "What this means for the picker".)*

- **Opened** by the **Ω** icon between a line's message box and its count (it closes it too). One
  small window, `###chatmsg_charpicker`, with a **Recent** row (the last 16 picked), ten tabs and
  small headed groups. No title bar: its own heading and **X**; it can be dragged by any empty spot.
  It opens under the line's box (one text line lower, so the "In chat:" line stays in view), or
  above it when there's more room there; where neither has room, its grid gets lower and scrolls.
- **Only what works:** a character is typed when it's in the PC's code page (`CodePage::CanType`),
  pasted when it isn't but is on `PasteRules::Allowed` (a yellow dot, explained at the bottom with
  a **Why?** link), and greyed and not clickable otherwise. A tab with nothing this PC can send is
  hidden. The table (`src/CharTable.cpp`, 724 characters) only has characters tested in game, never
  the seven that show blank, never a control or invisible one, and no political or religious
  symbols. Letters nobody has tested in chat (č ř ő ...) aren't in it, though a Central European PC
  can type them.
- **Hovering** shows the character large, its English name and code, the Alt code for this PC's
  code page (`CharPicker::AltCode`: one byte from 128 up, else none), or "Pasted into chat", and
  that it's 1 of the 199. The names are English only for now, outside `T`/`TX` (`docs/todo.md`,
  section 4); tab and group headings are translated.
- **A click** puts the character at the text cursor of that message box, over a selection, and
  into Recent; the box gets the keyboard back with the cursor after it, so typing goes on, and
  Ctrl+Z takes it out. The box's cursor is remembered (`CharPicker::Caret`) for one macro, one line and one exact text:
  when any of them differs (another macro, a moved or removed line, Raw text, a link file), the
  character goes to the end. A UTF-8 character is never split (`Snap`). Over 199 shows the
  usual red count and line.
- **Recent keeps its order** while you click in it; a click in the grid moves things. Saved as
  `"recent_characters"` in `settings.json` (a list of one-character texts, newest first; read as
  untrusted: at most 16, only characters in the table).
- **Closes** when it loses the focus to anything but its own message box, on Escape, on a click on
  the game world, when the library closes, and when its line is gone. Escape is Nexus' own
  close-on-Escape; while the message box has the keyboard, Escape goes to ImGui, and we close the
  picker and keep the text that was typed.
- **Input safety:** it has no text field and takes no message; nothing in the input path changed.
- **Its font:** Nexus' fonts lack most of these, so `resources/fonts/symbols.ttf` (90 KB, made by
  `tools/build_symbol_font.py` from JuliaMono and M PLUS 1p, both SIL OFL 1.1, renamed because
  JuliaMono is a reserved name) is built in and loaded through Nexus (`src/SymbolFont.*`).
  Released Nexus ignores an addon font's glyph ranges and builds every font with Latin plus the
  characters in its localization texts, so `Init` also gives Nexus one text with all the table's
  characters. Side effect: Nexus' own fonts gain those of them they have. The `ImFont*` is taken
  from Nexus' callback, dropped when it sends nullptr (before every rebuild), and released on
  unload. A character the font lacks is hidden and logged; without the font only what the current
  font can draw is offered.
- **"In chat:"** (owner, 2026-12-23): the message box itself still draws `?` for these, so a line with
  such a character shows its text once more below, drawn with both fonts; Raw text's "Will send"
  list draws them too. The library and other texts still show `?` ("Show every letter a player can
  type", `docs/todo.md`, section 4, is for that).
- **Undo:** ImGui keeps one undo memory per box id, and line 1's box has the same id in every
  macro, so Ctrl+Z could bring in another macro's text. The memory is now dropped when the box
  shows another message than the one it was made for. Every other text or number box does the same when its text isn't
  the one ImGui remembers (`ForgetOldUndo`, 2026-12-31, SEC-093): an old step on a shorter text crashed the game.
  Every box, line 1's too, also clears the steps when they're broken (`DropBrokenUndo`, SEC-094, checked before each frame's step): ImGui 1.80
  gets them wrong itself after a too long paste over a selection in a box of a fixed size, and after undoing long pastes (about
  1000 characters in all).
- **Rules** in `src/CharPicker.*`, no Nexus or ImGui, tested by `tests/CharPickerTests.cpp` (the
  whole table on ten code pages, against `SendPlan`, and against the font file).
- **Frame rate:** which characters show and how they're sent is worked out once (again only when
  the font or the code page changes), and only rows in view are drawn. Closed, it costs one check
  per line for characters the font lacks, cached per text.
- **Advanced option:** no: it only inserts text.

## Preview in the chat look (built 2026-12-23)

*(From the to-do item "Preview in the game's chat look", decided by the owner on 2026-12-23. How the
game's chat looks, with a picture and the colours: `docs/reference/gw2-chat-look.md`.)*

- **What it shows:** each line as it reads in chat, `[P] You: I'll wait for you`, with the tag, the
  name and the message in the game's own colours, and under it, smaller and grey, what's typed
  (`/p I'll wait for you`). The player is always **You**, never the character's name (owner): the
  addon doesn't show it. All of it on a dark panel of its own, as the colours are made for the
  game's dark chat box and a theme's window can be light.
- **Only in Preview** for now (owner), not in the editor's rows or the tooltips.
- **Nothing it told before is lost:** placeholders are filled in, a whisper's grey line has the Tab
  step (`/w Name (then Tab, then) message`), a broadcast's says it goes in the broadcast box, a pasted
  message says so, and a random-line macro has its line above the list. Hovering an entry names the
  line's number and channel.
- **Current** has no known channel: white, no tag, and the grey line says it goes to the channel the
  player's chat is on.
- **A channel command written in the message** counts, as in the game: `/g hi` on Current is guild
  chat. The last one in a row wins (`/s /g hi`), the same rule `SendPlan` uses for SEC-013.
- **Emotes:** `/e waves hello` reads "You waves hello" (one grey, no tag, no colon): the text after
  the name exactly as it's typed, where others see the character's name. `/wave` and every other
  command that isn't a channel's shows "(a chat command: the game shows its own text)", never as
  something said; so does a `/w` written by hand.
- **Reply** shows "the last player who whispered you", as the addon can't know who that is.
- **Rules** in `src/ChatLook.*` (`Build`, from `SendPlan::Typed`), no Nexus or ImGui, tested by
  `tests/ChatLookTests.cpp`. Sending is unchanged. The channel colours elsewhere in the addon
  (`ChatLine::ChannelColor`) are unchanged too.
- **Drawing:** `LayOutText` / `DrawTextLayout` in `Ui.cpp`, shared with the "In chat:" line, so ★ shows
  as ★. The texts and their wrapping are worked out once, and again when the width, the text size,
  the fonts or the language change.
- **Advanced option:** no: it's how Preview looks, for everyone.

## Library look (UI review, built 2026-11-30)

From the frontend-design skill's review of the UI (owner, 2026-11-29: build them all; todo
section 2 until 2026-11-30). Looks and wording only: nothing behind Advanced options, and each
works with the box off and on.

- **Kept as they are, on purpose:** Nexus' ImGui theme (every addon shares it, so a palette of
  our own would look foreign; Pie UI's theme is the player's own opt-in, see "Pie UI theme"), Nexus' fonts
  (until a font of our own, `docs/todo.md` section 5), and no animation (it would cost frames).
  The one bold touch is **Preview**, in the game's chat look ("Preview in the chat look").
- **Toolbar** (`DrawToolbar`), in groups with a wider gap between them (`UiFont::Px(10)` more
  than the item spacing, none at the start of a wrapped row): **New** (2026-12-16: replaced
  **New folder** and **New macro**; see "The New button") |
  **Expand all**, **Collapse all**, **Sort A-Z** | **Get packs** (2026-12-28; see "The Get packs
  window") and **Import and export** | **Send log** (2026-12-02) and the gear. **Import and
  export** opens a small menu (`##import_export`, at the library window's level): **Import...**,
  **Export all**, **Export some...**, **Exports folder**, each with its old tooltip. The **Text
  size** dropdown left the toolbar (it's in Settings > Look and language). The tour's toolbar step says
  "Import and export shares macros with other players."
- **Blocked macros** (linked to a file while Advanced options are off) stay dimmed like inactive
  ones, and say why: "(advanced option)" in `ImGuiCol_TextDisabled` after the row's label in the
  tree (drawn on the window's draw list, after the channel tag when that's on; the label's width
  is measured once per row and font size and kept with the cached label), and
  `"%s (advanced option)"` as the quick menu entry's label (built only for blocked entries).
  Not part of the cached row label, so it needs no cache rule for the checkbox.
- **Hover preview in the tree:** a macro row shows `MacroPreviewTooltip` (note, then up to 8
  lines with their channels) after 0.4 s of hovering (`HoveredIdTimer`), not while dragging; a
  blocked macro shows why instead, as in the quick menu. No "not set for this map" line: the
  tree's dimming says so, and clicking a row selects it instead of sending. Only the hovered row
  builds a tooltip.
- **Send progress** ("Preparing...", "Sending line %zu of %zu...") is in the normal text colour;
  `kWarnColor` is for warnings only.
- **Empty states:** library "No macros yet. Click New, then Macro, or add the example macros in
  Settings."; quick menu "No macros yet: open the library to make one." (its **Open macro
  library** item is right under it); details pane "Select a folder or macro, or make one with the
  New button.".
- **Header line** (grey, under the name): whole sentences, no middle dots. `HeaderWhere`: "At the
  top level." or "In %s." (the folders, joined by " > "); "Hotkey %s." for a macro with a hotkey;
  `ActiveSentence`: "Active everywhere.", "Active in %s." (modes), "Active on %s." (maps), "Active
  in %s on %s.". Each is a `T()` sentence; they're joined with a space.

## Library order (built 2026-12-17)

From the todo list (section 7, item i; owner's request 2026-12-13, answers 2026-12-17). Not
behind Advanced options (owner, 2026-12-14): sorting by default is the everyday, expected
behaviour, and the checkbox that turns it off is itself the switch. Works with the box off and on.

- **A-Z is the default** (`src/LibraryOrder.*`, tested by `tests/LibraryOrderTests.cpp`): folders
  first, then chains (only in the Chains node), then macros, at every level, each by name with
  case and accents ignored (`Search::Fold`, as the search box) and numbers in number order
  ("Boss 2" before "Boss 10", leading zeros ignored: `CompareKeys`); equal names keep their order
  (a stable sort). The same rule is used by every Sort A-Z.
- **What's sorted:** the library's folders at every level and the Chains node's folders and
  chains. **Never:** a chain's macros (the sending order), a macro's lines, the pinned
  favourites, Recently sent, the Trash bin, and the Chains node's place at the bottom. The quick
  menu and the on-screen folder windows show the library's order, so they're sorted too.
- **The tree itself is kept sorted** (owner, 2026-12-17: not a sorted view over an unsorted
  file), so `macros.json`, the quick menu, the folder windows and the keys all simply follow it.
  `KeepLibrarySorted` runs once a frame in `Ui::Render`, before anything is drawn, and only after
  a library change (`s_TreeGen`): `LibraryOrder::Keeper` walks the sortable folders with each
  name's key cached by node id (a rename is noticed by the name, so nothing has to say so), sorts
  a folder that's out of order, and calls `MarkDirty` when something moved. New, renamed,
  dropped, moved, restored and imported items take their place at the next frame. A newer
  version's library (read-only) is left as it is. Measured on the frame recorder's sample
  library (about 1,050 macros): about 0.4 ms the first time, about 0.06 ms after a change
  (nothing on frames without one).
- **Arrange the library by hand** (Settings > **Library**, under *How macros look*; saved as
  `"manual_sorting"` in `settings.json`, off by default): one setting for the whole library
  (owner: not per folder). Ticked: today's behaviour, unchanged (drag, **Move up / Move down**,
  the toolbar's **Sort A-Z** and a folder's **Sort contents A-Z**).
- **While the library is sorted:** a row's grab handle is faded, its tooltip saying to drag the
  row onto a folder and where the setting is. The row still drags, but only **into** a folder or a
  chain: a folder or chain row takes the whole row as "into", a macro row refuses the drop with
  the reason in the drag tooltip, and the empty space under the tree moves it to the top level
  ("To the top level"). **Move up / Move down** are greyed out with the same tooltip; **Move
  to...** works (the item takes its sorted place). The toolbar's **Sort A-Z**, the empty space's
  **Sort A-Z** and the folders' (and the Chains node's) **Sort contents A-Z** are hidden: there's
  nothing for them to do. A chain's own macros keep every way of moving them.
- **Sort A-Z while arranged by hand** (the toolbar's or the empty space's): a window,
  **Sort A-Z?** (`###chatmsg_sortask`, not the error window), with the owner's wording ("You have
  chosen to arrange the library by hand. Clicking this button could move folders and macros from
  where you set them. Is this what you want to do?"), **Confirm** and **Cancel**. Confirm sorts
  the whole library and the Chains node's folders, and leaves the setting ticked. A single
  folder's **Sort contents A-Z** doesn't ask (owner: it's picked on that one folder).
- **Unticking the setting** asks in the same window ("Unticking ... sorts the whole library A-Z
  now and keeps it sorted ..."). Confirm makes a backup of the library as it is first (the
  render thread copies the tree at once, a click and not every frame; the writer thread writes
  it as a backup, or a safety copy while backups are off, and it counts as one of the copies
  kept). The setting goes off, and the library is sorted, only once the writer thread says the
  backup is written (`FinishSortBackup`); if it isn't, nothing is sorted, the box stays ticked
  and the error window says so. To get a hand-made order back: tick the
  setting, then restore that backup (restoring it while the library is sorted sorts it again).
- **Existing libraries when this ships** (owner, 2026-12-17): never reshuffled on an update. The
  first start of a version with the setting (the key missing) looks at the library once
  (`LibraryOrder::FirstStartManual`): already in A-Z order, empty, or only the Examples folder
  (its inside doesn't count; its place among the player's folders does) -> sorted from now on;
  any other order was made by hand -> **Arrange the library by hand** is ticked for them, and
  "What's new" starts with a line that says so and where to untick it. The choice is written to
  `settings.json` at once, so it's made once. A new install starts sorted. A library that
  couldn't be read as it is (the load had problems: renamed aside, the `.bak` used) isn't looked
  at: it's kept by hand for that start, nothing is saved, and the next start decides.
- **Saved files: additive.** Only the new `settings.json` key; `macros.json` keeps its format (the
  order is still the children's order in the file, now kept sorted while the setting is off). An
  older build ignores the key and shows the order in the file.

## Grab handles (built 2026-12-01)

From the todo list (section 1, owner: the lines and the library tree together). Not behind
Advanced options: plain editing. Works with the box off and on (Raw text has no rows to drag).

- **One look for both lists** (`GripHandle`, `DrawDropLine`, `DrawDropInto` in `Ui.cpp`): a
  handle of 2 x 3 dots (`GripWidth()`, from the font size), grey, white while hovered (the hand
  cursor), faded when dragging is off. A drop shows a line between rows with a dot at its start,
  or a light fill and a frame on a folder it goes into (`ImGuiCol_DragDropTarget`), sizes from
  the font size.
- **The library tree** (owner, 2026-12-01: the handle at the left, in a column of its own): the
  rows are indented past a handle column at the tree's left edge (`s_TreeGripX`), so the handle
  stays in view at any depth and while the tree scrolls sideways is the only thing in that
  column. Dragging the handle and dragging the row start the same drag (`DragSourceFor`), with
  the same rules (`Tree::CanMove`) and the same `Action` queue. Clicking the handle selects the
  row. While searching or with "Only active..." ticked, the handle is faded and its tooltip says
  what to clear. The drag tooltip's second line says what the drop will do ("Into %s", "Above
  %s", "Below %s", "At the end of the top level", "Into the trash bin") or why it can't
  (`s_DragHint` / `s_DragError`: the targets set the next frame's text while the tree is drawn,
  so it shows whichever row the tooltip is drawn on). The empty space under the tree and the
  trash bin show the same markers.
- **The editor's lines** (owner, 2026-12-01: the handle at the start of the row, the arrows
  kept): a handle before the line number; a macro with one line has it faded. Its drag
  (`kLinePayload`: the macro's id and the line's index) only drops in the same macro: the top
  half of a row puts it above that row, the bottom half below; no marker where it wouldn't
  move. A drag never starts from the message box. The move is applied after the rows are drawn.
  The up/down arrows and **X** stay at the end of the row (they work at big text sizes and in
  small windows, where dragging is fiddly).
- **Frame rate:** one more invisible button per tree row and per line; markers and hints only
  while something is dragged. No new loop over the library.

## Folder colours (built 2026-12-04)

From `docs/todo.md` 2.1 (owner, 2026-12-04: a palette of 8). A folder's name can be drawn in a
colour of its own, so *Raids*, *WvW* or *Guild* stand out in a big tree.
- **Palette, not free colours:** `src/FolderColours.*` has eight entries (red, orange, yellow,
  green, teal, blue, purple, pink), each a saved key, a `TX` label and an RGB light enough to
  read on Nexus' and Pie UI's dark backgrounds. Free RGB was left out: it would allow colours
  that can't be read on a dark theme. (Since 2027-01-01 a player can pick any colour, with a
  warning: "Custom colours" below.)
- **Saved:** `"colour": "<key>"` on the folder in `macros.json` and exports (left out for the
  default). Additive: `kFormatVersion` stays 1. Keys are 1 to 24 of `a-z`, `0-9`, `_`, `-`
  (`MacroTree::ValidColourKey`); anything else is dropped on load with a warning. A key this
  version doesn't know (a newer version's colour) is kept and saved as it is, and drawn in the
  default colour, with a grey line in the folder's details. Read and written on macros too, so
  a later macro colour isn't lost, though this version never sets or draws one. Never rename or
  reuse a key: a new colour gets a new one.
- **Picker:** a **Colour:** row in the folder's details (under **Favourite**): **Default**, then
  the eight swatches (`ColorButton`, the frame height square, a `UiFont::Row` that wraps), each
  with its name as a tooltip; the chosen one has a frame in the text colour. Last comes the wheel
  button ("Custom colours").
- **Where it shows** (`FolderColourVec`): the tree row, favourite folders and folders in the
  quick menu, the Import preview, the Export window and **Move to...** (a folder it can't go into is faded in its own colour). Dimming for "not active here" still
  applies. Not inherited: the folders inside keep their own colour, and macros keep their
  channel's colour. Sort, search and the settings headings are unchanged.
- **Duplicate** copies macros only (a macro's kept colour goes along). Import keeps the colour,
  also on a replaced folder, and a key this version doesn't know marks the item **NEWER
  VERSION** in the preview (`MacroTree::HasUnknownColour`); the Blish HUD import sets none.
- **Advanced options:** no. It only changes how a folder looks, for everyone.
- **Render-thread budget:** per drawn folder row, at most eight string compares; nothing cached
  or written per frame. A change marks the library dirty like any edit.

## Custom colours (built 2027-01-01)

From the owner (2027-01-01): a small colour wheel button to the right of the colour buttons opens a window with a
wheel and boxes for colour codes, so a folder or square can have any colour, not only one of eight. The owner agreed
to: hex, RGB and HSV codes; any colour allowed, with a warning when a name is hard to read; the same for **Symbol
colour**; the last colours remembered.

**Goals:** any colour in a few clicks; an exact colour from a code; the same colour again on another folder.
**Not in it:** CMYK (it describes ink: without a printer's profile the numbers wouldn't match other programs),
Pantone (its data needs a licence; a player can look up the hex code), transparency, picking a colour from the
screen, and colours for things that have none today (single on-screen buttons, macro names: theirs shows the channel).
**It fails if** a colour in someone's files changes or gets lost, the game loses frames while a colour is dragged, or
the eight colours take more clicks than before.

### Approaches to the picker

1. **ImGui's wheel, our own boxes around it (chosen by the owner).** `ColorPicker3` draws the wheel. We draw the
   codes, **New** and **Before**, the recent colours and the buttons, so every text can be translated and we decide
   which codes fit.
2. **ImGui's whole picker.** Least work, but its texts are English only, and the recent colours and the warning
   would still need a place.
3. **A filled colour disc of our own.** Looks more like other programs, for much more drawing code and no new ability.

### What the player sees in the picker

```
Colour: [■][■][■][■][■][■][■][■][■] (o)        (o) = the wheel button, last in the row

┌─────────────────────────────────────┐
│    ring for the hue,     New  Before│
│    triangle inside it    [■]  [■]   │
│                                     │
│ Hex: [#3FA9F5 ]                     │
│ RGB: [ 63] [169] [245]              │
│ HSV: [205] [ 74] [ 96]              │
│ Hard to read on this background.    │
│ Recent: [■][■][■][■]                │
│ [OK] [Cancel]                       │
└─────────────────────────────────────┘
```

- **Where:** the **Colour:** row of a folder, chain and schedule chain, and **Colour:** and **Symbol colour:** in
  **Change look...** of a button box's square. In **Symbol colour:** it comes after **Black**.
- **The wheel button** is as big as a swatch, with a small ring of hues drawn in code (no picture, nothing to
  credit). Tooltip: "Custom colour...". While a custom colour is in use, the ring's middle is filled with it and the
  button has the frame of a chosen swatch. Otherwise its middle is empty.
- **It opens with the colour in use:** the custom one, one of the eight, or what **Default** or **Automatic** gives
  now. Opening and closing it without a change saves nothing, so a folder on **Blue** or **Default** stays on it.
- **The colour shows at once** on that folder or square while it's dragged or typed.
- **Only Cancel puts the old colour back.** **OK**, a click elsewhere, closing the library and a loading screen all
  keep the new one. A click on **Before** goes back to the old colour with the window still open.
- **Hex:** `#3FA9F5` or `3FA9F5`, capitals or not, spaces around it ignored. The short form `#3AF` counts only
  after Enter or on leaving the box, as it's also the start of a long one. Anything else changes nothing, and the box
  shows the colour in use again when it's left. Always shown as `#3FA9F5`. Ctrl+C and Ctrl+V work as in our other
  text boxes.
- **RGB** is 0 to 255; **HSV** is 0 to 360, 0 to 100 and 0 to 100. A number too high becomes the highest. Each box
  has its name as a tooltip (Red, Green, Blue, Hue, Saturation, Brightness).
- **Hard to read:** a yellow line (`kWarnColor`) for a folder's, chain's or schedule chain's colour when it's custom
  and its contrast with the window's background (its transparency ignored) is under 3 to 1. It only warns. Its place
  is always kept free, so the window doesn't jump. Squares don't have it: **Automatic** picks black or white by
  itself, and a faint **White** was already allowed, as the square in the window shows it.
- **Recent:** the last 8 custom colours kept, newest first, shared by every picker. A click uses one. The row isn't
  there until there's one, and it doesn't change while the window is open.
- **Symbol colour:** with a custom one, none of **Automatic**, **White** and **Black** is ticked. A gold or greyed
  square is still always **Automatic**. **Default look** clears custom colours too.
- **Advanced options:** no. It's an optional choice of looks, like the eight colours, which stay the quickest way.

### How custom colours are saved

- **Additive, everywhere.** A custom colour is a key of its own in the fields there already are:
  `"colour": "rgb-3fa9f5"` (`macros.json`, exports, share codes, packs, and a square in `"button_boxes"`) and
  `"symbol_colour": "rgb-3fa9f5"`. Always `rgb-` and exactly six of `0-9a-f`. No key of the palette may ever start
  with `rgb-`. `kFormatVersion` stays as it is.
- **Why in the same field:** every version with folder colours lets such a key through (`MacroTree::ValidColourKey`),
  keeps it, saves it and draws the default colour. Its import preview marks the item **NEWER VERSION**. A second
  field could disagree with the first, and older versions would show an old colour as if it were current.
- **A broken one** (`rgb-12`, `rgb-3fa9fg`) is what it is today: a key this version doesn't know, kept and drawn in
  the default colour.
- **`"recent_colours"`** in `settings.json`, new: `["rgb-3fa9f5", "rgb-112233"]`. Untrusted: anything but a list is
  ignored, and what isn't a valid custom key, repeats one or comes after the 8th is skipped. Never exported.
- **The JSON Schema's** pattern fits already; its description ("never RGB") and examples change.

### Rules for building the picker

- **`src/CustomColour.*`** (new; no Nexus or ImGui; `tests/CustomColourTests.cpp`): the key to and from three bytes,
  reading a typed hex code, RGB to and from HSV, the contrast of two colours, and `Recent` with its JSON.
  `ButtonBoxes::DarkText` uses the same brightness sum, so that moves here and is shared.
- **`FolderColours::ColourOf(key, r, g, b)`** answers for the eight and for a custom key; false means "draw the
  default". Every place that draws from `Find` uses it: `FolderColourVec`, `SquareColour` (twice), the **New** >
  **Button** picker's rows (twice) and the "newer version" line in `DrawFolderColourRow`. So does
  `MacroTree::HasUnknownColour`, so a custom colour isn't marked **NEWER VERSION** and the pack check doesn't take it
  out. `Find` stays for the palette alone.
- **`ButtonBoxes::DarkLabel`** becomes a function that gives the label's colour: the custom one, black or white. The
  countdown and the corner mark follow it, as now.
- **A draft, not edits:** while the picker is open, the new colour is only in the picker's state, with the item's id,
  for a square also its box's id, and which of its two colours it is. `FolderColourVec` and `SquareColour` use the
  draft when the ids match. `SquareColour` has to be told the box for that: an item can be in two boxes with two
  looks. The **Default** swatch is drawn without the draft.
- **One change at the end:** the library or the button box changes once, when the picker closes. Changing it while
  dragging would raise `s_TreeGen` every frame and rebuild every cache of the library. **Cancel** just drops the draft.
- **Closing:** the first frame the picker isn't drawn, for whatever reason, keeps the draft, unless **Cancel** was
  clicked, nothing changed or the item is gone. The item is found again by its id, never by a pointer. This runs
  outside the picker's own drawing, as **Change look...** may have closed with it. On unload an open draft is dropped.
- **The exact bytes count:** a typed code is saved as typed, never through HSV and back. The draft also keeps its own
  hue and saturation, or grey and black would lose them and the ring would jump to red. Changing one HSV box leaves
  the other two as they were, not as their rounded numbers.
- **ImGui's picker:** `ColorPicker3` with the hue wheel, HSV in and out, and without its inputs, previews, alpha,
  label, tooltip, drag and drop and right-click options (English only). Every choice is passed in, as the defaults
  (`ColorEditOptions`) are shared with every other addon.
- **The window** is an ImGui pop-up: inside **Change look...** for a square, at the library window's ID level for a
  folder (never from the details' child window). Sizes with `Px()`; the wheel gets smaller when the screen is too low
  for all of it. **Change look...** counts the wheel button in the width of both rows.
- **Input safety:** the input path isn't touched. The boxes are ordinary text fields of ours, and the wheel only
  follows a press that began on it.
- **As built:** the draft and the recent colours are `CustomColour::Draft` and `Recent`; the open picker is
  `s_ColourPick` in `Ui.cpp`, and `StepColourPicker` makes the one change, once a frame after everything is drawn. A
  hex code that's still being typed counts when the picker closes by a click elsewhere, the short form too. Typing exactly one of
  the eight colours' codes saves the custom key: a later version may retune the palette. The colour the picker opened with is no
  change, however it's reached (Esc, Ctrl+Z, its code typed again): **Default**, **Automatic** or **Blue** stays. A colour whose item is gone
  at the end isn't remembered.
- **Render-thread budget:** reading one short key for each drawn folder row, and the ring's few shapes for each wheel
  button. Nothing is written while dragging. The recent colours go through the writer thread, as the recent symbols do.
- **Texts** in all four languages in the same PR.

### Tests, docs and release for custom colours

- **Unit tests:** keys (good, broken, capitals refused); every form of hex; RGB through HSV and back, with all greys
  and the corner colours; the contrast at both ends, and all eight colours readable on a near-black background;
  `Recent` with bad JSON; a custom colour kept through save, load, export and import and not marked newer; **Symbol
  colour** on own, gold and greyed squares.
- **In game:** dragging a colour in a big library with the frame recorder; each way of closing; typing and pasting
  codes; both colours of a square; an export with a custom colour opened in the released version.
- **Docs:** *The Macro Library* and *Button Boxes* in the wiki, `CHANGELOG.md`, "Folder colours" and "Button boxes"
  here, `docs/macros.schema.json`, `docs/security-review.md`, area A in `docs/security-audit.md` (the new module), and
  the rule files `library.md` and `ui.md`.
- **Pictures:** a new one of the picker, and again every picture that shows one of the colour rows. **Clip:** none
  needed: it's one window, and a picture shows it.
- **Pack check, in this PR:** `PackCheck.exe` is built from the addon's own code, so it learns custom colours from
  `FolderColours::ColourOf`. `tools/pack_check/build.ps1` needs the new file, and `tests/PackCheckTests.cpp` checks that
  a custom colour stays in a pack and that a broken key is still taken out.
- **Pack check, in the packs repository, after the release:** only its usual step after each Rel release, moving
  `scripts/pack_check_pin.json` to that release's commit. Until then a pack sent in loses its custom colours and the
  check says so. It isn't moved earlier, as it follows what the released addon reads. No `min_addon`: an older addon
  reads such a pack and draws the default colour.
- **Release:** it changes what an import takes as a known colour, so the release with it is a **major** one
  (`docs/security-audit.md`): the full audit, changes only.
- **One PR.** The symbol colour row's fix (#476), which changes the same row, is in `main` since 2027-01-01.

## Pie UI theme (built 2026-12-04)

From `docs/todo.md` 2.2 (owner, 2026-11-29, and 2026-12-04: a checkbox to turn it on, always
shown). [Pie UI](https://github.com/PieOrCake/pie_ui) is a Nexus addon with themes of its own; it
publishes its palette for other addons over the Nexus event bus (its `PieUiAPI.h` and
`INTEGRATION.md`, API version 1). Our side is written from that contract, not copied.
- **The setting:** **Use Pie UI's colours in this addon's windows** in Settings > **Look and
  language** > *Colours* (the tab with Text size, the other setting about how our windows look;
  the tab was renamed from "Text and language" for it), with a **(?)**. Saved as
  `"pie_ui_theme"` in `settings.json` (additive; off unless saved as true,
  `PieTheme::FromSettings`). Always shown, so it can be found and ticked before Pie UI is
  installed: a grey line says "Pie UI isn't loaded..." until Pie UI answers, and "...hasn't sent
  its colours yet" while it's ticked and no theme has come.
- **Events** (`src/PieUi.*`): `PieUi::Init` (in `AddonLoad`) subscribes to `EV_PIE_UI_READY` and
  `EV_PIEUI_THEME`, then raises `EV_PIE_UI_PING` and `EV_PIEUI_REQUEST_THEME`; Pie UI answers at
  once if it's loaded, and raises both itself when it loads later. `PieUi::Shutdown`
  unsubscribes, first thing in `AddonUnload`. Subscribing doesn't depend on the checkbox:
  without Pie UI nothing ever arrives.
- **Untrusted payload** (`docs/security-review.md`): `PieTheme::Copy` refuses null, a version other
  than 1 (reading only its 4 bytes first) and a count of 0 or above 96, and copies at most our
  `ImGuiCol_COUNT` (53 in ImGui 1.80) colours. The pointer is never kept. A refused theme logs
  one warning and leaves the last good one.
- **Threads:** the handlers may run on any thread. They copy the checked palette under a mutex
  and bump a generation counter; the render thread (`PushPieTheme`) takes a copy only when the
  generation changed.
- **Where it applies:** pushed with `PushStyleColor` right after `UiFont::Push` in `Ui::Render`
  and popped before `UiFont::Pop`, so it covers every window we draw there (the library, the
  quick menu window, Settings, Import, Export, Move to..., the send log, the welcome and tour,
  What's new, the error window) and nothing else. Never written into Nexus' shared `ImGuiStyle`.
  Not on our page in Nexus > Options and not in the Quick Access right-click menu (both are
  Nexus' windows).
- **Kept:** our own colours (channels, folders, warnings, the tour's yellow, dimming). `accent`
  isn't used yet. Fonts aren't shared, so **Text size** is unchanged.
- **Not handled:** Pie UI has no "unloaded" event, so if it's unloaded while the game runs, our
  windows keep its last colours until the box is unticked or the game restarts.
- **Advanced options:** no (owner, 2026-11-29): its own opt-in, off by default, only colours.
- **Render-thread budget:** per frame while ticked, one atomic read and about 53 pushes and one
  pop; a copy of about 400 bytes only when the theme changes. No disk or network.
- **Credit:** README and wiki Home, "Credits" (owner requirement).

## Starter library

Built 2026-11-23 (todo section 2). On the **first run** (no `macros.json` yet) an **Examples**
folder, with nested folders, is added without asking, so new users see what a macro can do and
the tour has something to show (see "First-run welcome and tour"). From 2026-11-26 to 2026-11-28
the welcome asked first; the owner chose to add them unasked again (2026-11-28), since they have
no hotkeys and are easy to delete:

```
Examples
├── Hello                      Say: "Hello everyone!"
├── Basics
│   ├── Two channels           Say, then Party
│   ├── Whisper a friend       a whisper to "Friend Name"
│   ├── Wave                   an emote
│   └── Welcome (random)       one of three greetings, picked at random
├── Placeholders
│   ├── Roll a die             {random 1 6}
│   ├── Time check             {time}
│   └── Where am I             {map}
└── Filters
    ├── In WvW
    │   └── Stack on tag       squad (broadcast as commander), WvW only
    └── In Lion's Arch
        └── Meet at the bank   map chat, only in Lion's Arch
```

- **In the addon's language** at the moment it's added (names and lines are `TR` texts, so
  de/fr/es get their own; map names in the lines are written per language). No hotkeys and no
  cooldowns: nothing fires until the user sets a key.
- **Once only:** `settings.json` gets `"examples_added": true` when they're added, and the first
  time the addon loads with a library already there, so a `macros.json` removed on purpose later
  starts empty, as before (no welcome either: `"welcome_shown"`). A library restored from the `.bak` doesn't get examples either, and a
  missing `macros.json` with its `.bak` still there isn't a first run (saving the examples
  would soon overwrite that backup).
- **Getting them back:** the options page has **Add the example macros** (decided by the owner
  2026-11-23: ask first, replace, never merge). The button only opens the library; the library
  window asks, at its own ID level:
  - **An Examples folder exists** (`Examples::Find`, by the reserved id, so a renamed or moved
    one counts): "Replace the examples?", with how many folders and macros go and that macros
    the user added or changed there go too. **Replace** puts a fresh copy in the old one's place
    (same folder and position; the top level if its sub-folders wouldn't fit within 6 levels).
    The old folder goes to the trash bin when the bin is on (as an ordinary folder: it gives up
    the reserved id first, so a restore never brings back a second tracked one), otherwise it's
    deleted for good, and the prompt says which. No merge and no "Examples (2)" beside it.
  - **None in the tree, but `"examples_added"` is set** (added at the first run or by the button
    before): "Add the examples again?". An old one in the trash bin gives up the id to the new
    one and stays there as an ordinary folder.
  - **Never added** (a library from before the starter library): added at once, and the setting
    is set.
  The new folder is selected and shown, with a status line. `Examples::AddAgain`, `Replace` and
  `Tree::ReleaseReservedId`, tested in `tests/ExamplesTests.cpp`.
- **The example chain** (2026-12-16, with chains' second part; owner's request, "be sure to use
  proper waypoint link codes so they work in game"): next to the Examples folder, **Example: Battle
  in Tarir**, a chain at the top of **Chains**, is added at the first run and by **Add the example
  macros** (`Examples::AddChain`) when no chain of that name is at the top of Chains. It's the
  walk-through of the wiki's "Chained macros" page: Auric Basin's meta, six steps, each one Squad
  line (not broadcast), its filter limited to Auric Basin (map id 1043), so its window is dimmed
  elsewhere. Steps: **Formup**, **Pylons: split up**, **Trial by Fire**, **Octovines: pick a
  gate**, **Kill timer**, **Thanks**. The formup and the two gate lines carry waypoint chat links
  (`[&...]`: 0x04 plus the waypoint id, little-endian, base64; checked against the GW2 wiki's own
  codes): Forgotten City (id 1990) `[&BMYHAAA=]`, Northwatch (2013) `[&BN0HAAA=]`, Eastwatch (2156)
  `[&BGwIAAA=]`, Southwatch (2050) `[&BAIIAAA=]`, Westwatch (2054) `[&BAYIAAA=]`. In game a link
  shows as the waypoint's name in the reader's language and can be clicked. No times are written
  into the lines. Names and lines are `TR` texts (de, fr and es have their own). Because a new
  player's library has a chain from the start, it's saved as format 2 (an older build opens it
  read-only). The same replace-or-add rules as the Examples folder don't apply: the chain is only
  added when its name isn't at the top of Chains; the reserved id stays on the Examples folder.
- `src/Examples.*` builds it (no Nexus or ImGui), tested by `tests/ExamplesTests.cpp`: the shape,
  every line within 199 units with no removed placeholder, a save and load round trip, and the
  "(2)" names. It's an ordinary folder: edit, move or delete it like any other.
- **A reserved id** (decided by the owner, 2026-11-23), so the addon can always find the
  Examples folder it made, even after a rename or a language change (for the "ask first,
  overwrite" idea in `docs/todo.md`). The top Examples folder gets
  `MacroTree::kReservedExamplesId` (`Examples::kFolderId`, `4558414d504c4531` in
  `macros.json`), and nothing else can ever hold it:
  - `Tree::NewId` never returns it (nor 0), so no folder or macro the user or the addon makes
    gets it. Only `Tree::ClaimReservedId` gives it out, to a folder in the tree, and only while
    no folder in the tree or the bin has it.
  - Loading keeps it only on a folder, and only once (like any id); a macro with it, or a second
    folder, gets a new id with the usual "Gave new ids" warning. A hand-edited or damaged file
    can't move it onto something else.
  - Imports and copies always get new ids, so someone else's exported Examples folder comes in
    as an ordinary folder.
  - In the trash bin it still counts (a new copy gets an ordinary id), and restoring the folder
    keeps it. A folder rebuilt by a restore (for an item whose folder is gone) never takes it.
  - A second copy ("Examples (2)") has an ordinary id.
  Tested in `tests/ExamplesTests.cpp`.

## First-run welcome and tour

Built 2026-11-26 (todo section 1, decided by the owner the same day); reworked 2026-11-28
(owner): the examples are added without asking, and the welcome only offers the tour. Not behind
Advanced options: it's for everyone, and the tour never points at anything behind the box.

- **When:** only on a real first run: no `macros.json`, no `.bak`, nothing loaded, and none of
  `"examples_added"`, `"welcome_shown"` or `"welcome_pending"` saved (`Welcome::Decide`). Then
  `Ui::Init` adds the Examples folder (selected, open; saved on the first frame) and saves
  `"welcome_pending": true`. Anyone updating with a library already gets no welcome and no
  examples; `"examples_added"` and `"welcome_shown"` are saved then, so it never shows later.
  The library window opens by itself once the game is in gameplay (not on the loading screen
  or character select), with the welcome in front of it.
- **The welcome** (a window of its own, `###chatmsg_welcome`, centred, with no close button: it
  stays until it's answered), one page: what the addon keeps, the Examples folder ("Try them,
  change them or delete them. The addon's options page can add them again."), where ready-made macros are
  (**Get packs**, 2026-12-26; the toolbar's button since 2026-12-28), and "Take a short
  tour of the library window?" **Take the tour** or **Not now**. Either answer saves
  `"welcome_shown": true` and `"welcome_pending": false`. Closing the game before answering
  shows it again next time (`"welcome_pending"`), without adding the examples again. It was a
  pop-up until 2026-11-28; in game it never showed, because every addon shares ImGui's pop-up
  stack and another window taking focus closes an open pop-up. The window stays in front of our
  other windows, as the error window does, waits while a tour runs, and has the tour's look (a
  solid background and the yellow border, `PushStandOut`; it blended into the library in game,
  2026-11-30), and closing the library
  leaves it open.
- **The tour** (`Welcome::Steps`, 8 steps; texts are `TX`): the tree, the toolbar ("The New button":
  New makes a macro or a folder, New > Button puts a button on the screen, Get packs has ready-made macros), the search box, the selected macro's header (Send now, Preview, "..."), the lines,
  the folding sections, then two steps in words: the quick bubble icon and the quick menu, and the
  options page (naming the Advanced options box once). Each step:
  - outlines its part of the library window (a yellow frame on the foreground draw list; the
    parts call `TourMark` after drawing, so the frame follows the window, the text size and
    the layout), clipped to the window;
  - puts a small box beside it (below, else above, right, left; else in the middle of the window)
    with the title, the text, "Step n of 8", **Back**, **Next** (**Finish** on the last) and
    **Skip the tour**. The box stays in front of our windows without taking the keyboard, as
    the error window does, and hides while a pop-up is open. It has the outline's yellow as a
    border, as thick, and a solid background (2026-11-30: with Nexus' thin grey border and
    see-through background it looked like part of the library under it).
  - The tree step opens the Examples folder (and the folders above it), so the tree shows it.
  - The editor steps need a macro: with none selected, the tour selects the first example with
    several lines ("Two channels"), else the first example, else the first macro in the
    library; with none, the step explains in words ("Make a macro, or select one...").
  - Closing the library window ends the tour. The same tour runs with Advanced options on or off.
- **Again:** **Take the tour** on the options page (General tab) opens the library and starts it.
- `src/Welcome.*` (no Nexus or ImGui) holds `Decide`, the steps and `NeedsMacro`, tested by
  `tests/WelcomeTests.cpp`.

## Update notes

Built 2026-11-26 (owner): "What's new" once after an update. Not behind Advanced options: it has
its own box.

- **The notes are `CHANGELOG.md`**, built into the DLL (resource type `NOTES`, `IDR_CHANGELOG`),
  since the updater only ships the DLL. They're in English; the window says so in other
  languages. `tools\set_version.ps1` moves the `[Unreleased]` notes under the new version
  (`## [2026.11.21.1412] - 2026-11-21 (Dev)`) with a new empty `[Unreleased]` above, so a
  release's DLL carries its own section.
- **By channel** (owner, 2026-11-27): each heading ends with its release's channel, and a build
  shows the releases its channel follows: a **Rel** build the Rel releases only, a **Beta** build
  Beta and Rel, a **Dev** build all of them. A heading without a channel (written by hand, or any
  other word in the parentheses) shows on every channel (`ReleaseNotes::ParseChannel`,
  `ChannelShows`; the running channel is `CHATMSG_VER_CHANNEL`). Considered and not built: fetching
  the notes from the GitHub releases (they could be edited after a release, but it needs the
  network, a new host and a new untrusted input, with the built-in notes as the fallback).
- **When:** at load, `ReleaseNotes::Decide` compares `"notes_seen"` (in `settings.json`, the
  version tag whose notes were last shown) with the running version:
  - newer than the one seen, with a section to show: the window opens once in gameplay, with
    every version on a channel this build shows that's newer than the one seen (the version that
    was running before, so never the older notes again) up to this one, newest first; only the
    running version's for an update from before this feature, which has no `"notes_seen"`. `"notes_seen"` is saved when it's
    closed;
  - a first run (the welcome shows instead), notes turned off, or no section with notes to show
    (a Dev build between releases; an empty section, or only other channels' releases, counts as
    none): nothing shows and `"notes_seen"` is set now;
  - the same version: nothing; an older DLL: nothing, and its version is set now, so
    `"notes_seen"` is always the version that was running last.
- **The window** (`###chatmsg_notes`, about 540x440, resizable): the notes in a scrolling box
  (each version's title, its `###` headings, bullets with their indent, wrapped; `**`, backticks
  and links shown as plain text), **Show what's new after each update** and **Close**.
- **The setting:** `"show_update_notes"` (on unless saved as false), the same box on the options
  page (General tab).
- `src/ReleaseNotes.*` (no Nexus or ImGui): versions, sections, `Since`, `Decide` and
  `ToBlocks`, tested by `tests/WelcomeTests.cpp`. The changelog is built in, so it isn't an
  untrusted input; `"notes_seen"` is read as a string and anything that isn't a version counts
  as none.

## Licence notices in the DLL

Built 2026-12-24 (owner, for the release after 2026.12.17.1920). The updater and the Nexus library
ship only the DLL, and the MIT licence and the SIL Open Font License ask for their notices to go
with every copy, so the notices are in the DLL itself.

- **Built in** as resource type `LICENCE`: `THIRD-PARTY-NOTICES.txt` (`IDR_NOTICES`) and the two
  fonts' licences, `resources/fonts/LICENSE-JuliaMono.txt` and `LICENSE-MPLUS1p.txt`. A new
  library or font: add it to the notices, and its licence file here if it has its own.
- **Licences**, a link under the version at the end of every settings tab (our window and Nexus'
  page), opens a window of its own (`###chatmsg_licences`, starts at 700 x 520, remembers its
  place, closed at each start) with the three files under their names, as they are: in English,
  not translated (the window's own texts are). Their lines aren't wrapped; a big text size scrolls
  sideways. One of our windows the error window stays in front of.
- **Render-thread budget:** nothing while it's closed. The texts are drawn straight from the
  loaded DLL (`BuiltInText`, looked up on the click), never copied, and unwrapped, so ImGui skips
  the lines out of view.
- **Advanced option:** no: licence notices are for everyone.
- `tests/LicencesTests.cpp`: the files are embedded, plain ASCII, short lines, and name every
  submodule and font.

## Settings window

*(Built 2026-11-28; in `Ui.cpp`: `DrawSettings`, `DrawSettingsWindow`, `GearButton`.)*

Nexus has no "open my options" API (as of API v6), so the addon has a **Settings window** of its
own (`Chat Messages settings###chatmsg_settings`) next to the page in Nexus > Options.
- **One function for both places:** `DrawSettings(bool aOwnWindow)` draws the settings (the
  tabs, each tab's contents scrolling under them and ending with the version and links: see
  "Settings tabs" below). `Ui::RenderOptions` calls it
  for Nexus' page and `DrawSettingsWindow` for ours, so both always show the same settings and
  read and write the same values; a setting added later appears in both, and a change in one
  shows in the other at once (ImGui keeps each window's widgets apart). Nexus' page keeps the
  full settings, since players go there for every addon. The only differences: a grey line on
  Nexus' page ("These settings are also under the gear..."), and the Text size note (ours uses
  the addon's text size, Nexus' page Nexus' font).
- **Pop-ups** opened from the settings (the Restore tab's confirmation) open and draw inside
  the same function, so they're at the calling window's ID level in both places. "Add the
  example macros" and "Take the tour" only set requests that the library window handles.
- **Ways to open it** (each toggles the window): a **gear** at the end of the library's toolbar
  (a button the frame's height with the gear picture `resources/icons/gear.png`, made by
  `tools/draw_gear_icon.ps1`: white, tinted with the text colour, built in as `IDB_GEAR` and
  loaded with `Textures_LoadFromResource` in `AddonLoad`. The toolbar looks it up with
  `Textures_Get` at most twice a second until it's there, and draws a gear from shapes until
  then; that drawn gear alone looked like a sun in game, 2026-11-30; tooltip "Settings: the same as this addon's page in
  Nexus > Options."), **Settings** at the end of the Quick Access right-click menu, and the Nexus
  keybind **Show/hide Chat Messages settings** (`KB_CHATMSG_SETTINGS`, `"(null)"`, no default
  key; the handler only sets an atomic). The welcome has a line pointing to the gear and the
  right-click menu.
- **The window:** resizable, remembers its place (`UiFont::WindowFit`, starts at 620 x 640),
  no collapse, our text size, text wraps at its edge; it's one of our windows the error window
  stays in front of. It's closed at each start.
- **Not done (docs/todo.md had them):** links that open it at the right tab where a setting
  matters (later), a Settings view in the details pane, and a gear in the quick menu (both
  skipped).
- **Advanced options:** not behind the box (everyone needs the settings). It shows the box
  itself, so it works with the box off and on. **Render-thread budget:** the options page's own;
  nothing runs while the window is closed.
- **Settings tabs** (2026-12-01; before, one long General tab held everything but Backups and
  Restore). By what they're about, in this order:
  - **General** (`###chatmsg_tab_general`): *Your library* (where it's saved, **Open macro
    library**, **Take the tour**), *Updates* (**Show what's new after each update**), *Check my
    setup* (see "Check my setup"), *Game keys* (see "Game keys") and *Sending macros* (**Wait until
    I've finished typing in chat**, see "Waiting for chat");
  - **Look and language** (`###chatmsg_tab_text`; "Text and language" until 2026-12-04): *Text
    size*, *Colours* (**Use Pie UI's colours in this addon's windows**, see "Pie UI theme"),
    *Language*, and *Your own language files* (the opt-in and its buttons);
  - **Library** (`###chatmsg_tab_library`): *How macros look* (**Show each macro's channels after
    its name**, see "Channel names after macros"), *Trash bin*, *Example macros* (**Add the example
    macros**), *Quick menu* (how to open it, Recently sent, **Clear the list**), *Map list*,
    and *Advanced* (**Refresh map list**) while Advanced options is on;
  - **Backups** and **Restore**, as before;
  - **Advanced** (`###chatmsg_tab_advanced`, 2026-12-22): the Advanced options box and what's only
    in the settings behind it (see "Advanced options").

  Each group has a title in the folder colour with a line under it (`SettingsHeading`; ImGui
  1.80 has no `SeparatorText`). Long explanations (the trash bin's, Recently sent's, the map
  list's, What's new's) are a grey **(?)** after the setting with the text in a tooltip
  (`HelpMarker`); a one-line summary stays where it helps. The tab bar scrolls when the tabs
  don't fit (`ImGuiTabBarFlags_FittingPolicyScroll`), and ImGui remembers the chosen tab per
  window while the game runs. Only "Check my setup" (General) and **Open the Advanced tab** open a
  tab by name, in our own window.
- **Framed tabs** (owner, 2026-12-04, look "A" of three: framed, underlined, a label; with Nexus'
  style the tabs read as a line of text). `SettingsTabStyle` is pushed around `BeginTabBar` and
  each `BeginTabItem` (`SettingsTab`), never the tabs' contents: tab colours from the style in
  use (`Button` at least 45% opaque, `ButtonHovered` 80%, `ButtonActive` opaque for the selected
  tab), a border in the text colour at 45%, and sizes from the font in use (not `Px()`: Nexus'
  page draws with Nexus' font): `TabRounding` a quarter of the font size, `FramePadding` half and
  a quarter of it, `TabBorderSize` at least 1 px (no style var in ImGui 1.80: saved and put back). After `EndTabBar` a
  2 px line in the selected tab's colour is drawn across the bar's bottom edge, so the selected
  tab joins it. Works with Nexus' style and Pie UI's (both give the button colours), in both
  places the settings are drawn. The library and the other windows have no tab bar.
- **Version and links at the end of every tab** (owner, 2026-12-04; at the end of each tab since
  2026-12-17): the version, the build, the two links and the macro policy line, under a
  `Separator` (`DrawSettingsFooter`); Nexus' page keeps its grey "also under the gear" line at
  the top.
- **The tabs stay at the top** (owner, 2026-12-17, both places): each tab's contents are drawn in
  a child region (`BeginSettingsPage`/`EndSettingsPage`, `##page` inside the tab item's ID) that
  fills the rest of the window and has the scroll bar, so the tab bar and the line under it never
  scroll away. Each tab has its own child, so it keeps its own scroll position while the game
  runs. The child is never shorter than six frame rows (Nexus' page may give little room; that
  page then scrolls a little, as before). A child starts without the parent's wrap position, so
  it pushes `TextWrapPos(0)` itself. The Restore confirmation is still drawn after `EndTabBar`,
  at the window's ID level; "Check my setup" from the error window scrolls the General tab's
  child. **Render-thread budget:** one child window per frame for the shown tab; no change.
- **Advanced options:** neither is behind the box (looks; everyone sees the settings).

## Tooltips and the cursor

*(Built 2026-12-04; `src/CursorSize.*`, `src/GameCursor.*`.)*

ImGui 1.80 keeps a tooltip out of a box of `24 * style.MouseCursorScale` px right of and below
the mouse's hotspot (`FindBestWindowPosForPopup`; it tries right of the box, then below, above,
left). GW2's cursor grows with the interface size and the mouse contrast setting, so at a big
interface size it covered the start of the text (owner's report, 2026-12-04).
- **The real cursor:** GameCursor's own thread (started in `GameCursor::Init`, joined in
  `Shutdown`) calls `GetCursorInfo` every 100 ms. A cursor handle not seen before is measured
  there once (`GetIconInfo` + `GetDIBits` of its bitmaps, at most 512 px) and kept (up to 32 handles, forgotten every 30 s, since a new cursor made after
  an interface size or contrast change could get a freed handle's value); `CursorSize` finds how far its visible pixels
  reach right of and below the hotspot (alpha; for a cursor without alpha the masks, or its
  non-black colour when the mask is all black) and
  turns that into a scale (`ScaleFor`: reach + 6 px over 24, at least 1, reach capped at 256).
  Hidden cursor before any was seen, or a failed read: Windows' cursor size
  (`SM_CXCURSOR`/`SM_CYCURSOR`) instead. The thread hands the scale over in an atomic, which
  `GameCursor::NewFrame` reads once a frame; a changed cursor's size shows within 100 ms.
  **Why a thread** (X6): reading a new cursor's bitmap took up to 42 ms in one frame (`9b2c948`,
  2026-12-06), and with that moved off, `GetCursorInfo` itself still took up to 19 ms while the
  game changed its cursor (`2912e26`, 2026-12-07).
- **Where it applies:** `GameCursor::Push`/`Pop` around our windows in `Ui::Render`, the Quick
  Access menu and Nexus' options page set `style.MouseCursorScale` (never lower than Nexus'
  value) and put it back, so every tooltip of ours clears the cursor with no change where it's
  made; Nexus and other addons keep their own. ImGui's own software cursor isn't used in GW2.
- **Not done:** anchoring the (?) tooltips beside the marker (the pointer sits on the marker, so
  the cursor would still cover it), and a table by MumbleLink's interface size (guessed numbers,
  and it can't see the contrast setting).
- **Render-thread budget:** two atomic reads a frame; no cursor call on the render thread
  (since 2026-12-07).
- **Advanced options:** not behind the box (a look every player needs).

## Text size

*(Built 2026-11-21; `src/TextSize.*` (rules, unit tested in `tests/TextSizeTests.cpp`) and
`src/UiFont.*` (ImGui side).)*

- A **Text size** dropdown in the settings' Look and language tab (the Settings window and the addon's
  Nexus options page; it left the library toolbar on 2026-11-30) lists the
  fonts Nexus gives addons: the default ImGui font as Nexus set it up, and NexusLink's `Font`,
  `FontUI` and `FontBig`. Each entry shows its size in pixels, smallest first; one font offered
  under two names is listed once. The choice is saved as `text_size` in `settings.json`.
- **Start size (owner, 2026-11-29):** with no `text_size` saved, the addon starts with the
  **Nexus font** (`TextSize::kStart`, NexusLink's `Font`, about 20 px with Nexus' default
  settings), so our windows match Nexus' text, not the smaller default ImGui font. While Nexus has
  no such font, the default one is drawn (`Pick`). A saved choice, `"default"` included, is kept;
  nothing is written until the player picks a size. Fixed sizes are still designed for the
  default font and scaled up (`Px`), so the windows start bigger by the same ratio.
- The chosen font is pushed around our own windows, popups, menus and tooltips (the library, the
  Import window, the quick menu window, our part of the Quick Access menu and the Settings
  window). Nexus' options page keeps Nexus' font. Fonts are read from NexusLink every time and never kept; while Nexus rebuilds
  its fonts (null pointers) the default font is drawn and the last scale is kept.
- **Scale** = chosen size / default size. Fixed widths and window sizes were laid out for the
  default font and are multiplied by it (`UiFont::Px`); widths next to text (the length label,
  the Link/Load buttons) are measured from the text instead.
- **Window sizes follow:** when the scale changes, an open window's size is multiplied by the
  new scale over the old one, from its top-left corner, kept within the screen and moved back on
  screen if needed. Minimum sizes scale too. A window that was closed is resized when it's next
  shown.
- **Nothing runs off a window:** text wraps at the window's (or pane's) edge; tooltips wrap at
  about 35 characters' width; rows of buttons continue on the next line when the next button
  doesn't fit (`UiFont::Row`); the tree, the details pane, the Import window and its lists scroll
  sideways for names and rows that can't wrap. In the details pane, text wraps at the visible edge
  (`UiFont::PushPaneWrap`): ImGui's own wrap edge there is as wide as the contents were, so text that was
  once wider kept the sideways scrollbar.
- Later (see `docs/todo.md`): more sizes than Nexus offers, from a font of our own.

## Languages

*(Built 2026-11-21 from the todo item; rules and checks in `src/Localization.*`, tested in
`tests/LocalizationTests.cpp`; loading and the Nexus side in `src/Languages.*`; files in
`localization/`, kept in step with the code by `tools/localization.ps1`.)*

- **The English text is the key** (gettext style). UI code writes `T("Open macro library")`;
  `T` looks the literal up in the active language and caches the result by the literal's
  address. Texts in tables are marked `TX("...")` (an identity macro, so the tool finds them)
  and looked up with `Localization::Lookup`. A `##id` / `###id` suffix is split off before the
  lookup and put back after, so ImGui IDs never change with the language; window and pop-up
  titles use `###stableid`. Lookups are render-thread only. Formatted texts use
  `Fmt(T("Sent %s"), ...)`.
- **Files:** one `.json` per language with `Format` (see "Language file format" below), `Identifier` (`de`, `pt-br`), `DisplayName` (the
  language's own name), `AddonVersion` (what it was translated for), an optional `About`, and
  `Texts` (English → translation). An empty translation shows the English text.
  `localization/en.json` (every text, written from the code) and `template.json` (empty, for
  translators) are generated by `tools/localization.ps1 -Write`, which also adds new texts to
  the other files and moves translated texts the code no longer uses to `Unused` (below);
  without `-Write` it checks, and `run_tests.ps1` runs it.
- **Language file format** (added 2026-11-26, the same care as "Saved files" for `macros.json`):
  - `"Format": 1` (`Localization::kFormat`), written by the tool into every file. It's raised
    only by a breaking change (a field whose meaning changes, or a text that's no longer plain
    text); adding a field never raises it. A file without `Format` is format 1.
  - A newer file (a higher `Format`) is never refused: everything this version understands is
    used, the Nexus log says so, and the options page shows "made for a newer version" while it's
    the active language. A non-number `Format` counts as 1; huge values are clamped, never
    wrapped.
  - Fields this version doesn't know (`About`, `Unused`, or anything a newer version adds) are
    ignored, never an error.
  - A text this version doesn't use (its English was reworded or removed, or it's new in a newer
    version) is left out quietly: counted as `Unused` in the log, not as a problem, and no error
    window. In a newer file, a text stored another way (not a string) counts as `Unused` too;
    in a format-1 file it's a problem (`Skipped`). Everything else in the file is used, text by text; a text without a translation
    shows English.
  - No stable ids: the English text stays the key. When an English text is reworded, `-Write`
    moves the old pair to `"Unused"` (sorted, after `Texts`), so a translator can reuse the old
    translation for the new text; if the exact text comes back, its translation comes back too.
    The built-in files are kept with an empty `Unused` (the new text is translated in the same
    PR). Translators delete entries there when they're done with them.
  - Tested by `tests/LocalizationTests.cpp` (`TestFormats`) with
    `tests/samples/language_format1.json`, every field a format-1 file can have; a breaking
    change adds a sample of the new format.
- **Built in:** `en`, `de`, `fr`, `es`, `pt-br` are embedded in the DLL (resource type `LOCALE`), since the
  updater ships only the DLL. The tests require every built-in language to translate every text.
- **Extra languages:** read only after the "Use language files from the localization folder"
  box under the Language dropdown is ticked (`"own_language_files"` in `settings.json`, off
  unless saved as true; `Localization::OwnFilesFromSettings`). While it's off the folder isn't
  read at all, **Open localization folder**, **Reload language files** and the text about adding
  a language are hidden, a grey line says what the box is for, and a language chosen from a file
  shows English (the dropdown shows its id with "turn on language files below"). Not behind
  Advanced options (2026-11-26): useful to many players, nothing surprising once chosen, and it
  has this small opt-in of its own because the files are an untrusted input. Then: `.json` files in `<addon>\localization\` (only regular files, no links, at
  most 32, read in name order). A file may replace a built-in language with the same id (to test
  a correction), but never English; two folder files with the same id: the second is refused.
  The repository's `localization/` folder is the place to get them; the addon never downloads
  anything. Files from the folder are marked "file from your localization folder" in the list.
- **Choosing:** the Language dropdown (options page) offers "Follow Nexus (language)" (the
  default) and every loaded language, with how much of it is translated. The choice is saved as
  `language` in `settings.json`. Nexus' language is found by giving Nexus a probe text in each of
  its languages and asking for it once a second; Nexus itself follows the game's language only
  with the Unofficial Extras addon. A language without a file shows English. The keybind names
  and the Quick Access tooltip are given to Nexus in every loaded language (`Localization_Set`),
  so Nexus shows them in its language.
- **Checks on every file, built in or not** (a file is untrusted input, see
  `docs/security-review.md`): at most 512 KB (read capped), JSON nesting at most 4 (checked
  before parsing), parsed without exceptions, a UTF-8 BOM allowed. `Identifier` must match
  `^[a-z]{2,3}(-[a-z0-9]{2,8})?$`; `DisplayName` at most 64 bytes, one line. At most 4000 texts of
  at most 2048 bytes; only keys that exist in English are used. Each text must be valid UTF-8
  (no overlong forms, surrogates or values above U+10FFFF) with no control characters except
  `\n`, no DEL or C1 controls, no bidi or invisible marks (U+061C, U+200B, U+200E/F,
  U+202A–202E, U+2066–2069, U+FEFF) and no `##`. Its printf codes must be the English text's,
  in the same order: flags `-+ #0`, width and precision of at most 2 digits, length
  `hh h l ll z`, conversions `s d i u x X f g c`; `%n`, `%p`, `%*` and `%1$` are refused, `%%` is
  ignored. A failing text is skipped (English is shown) and counted; the error window names the
  file and the count, and the Nexus log lists the first 5. A file that fails the file-level
  checks isn't loaded, and the error window says why.
- **Core modules and worker threads** (built 2026-11-23 from the todo list): messages built in
  the modules with no UI dependency or on another thread (tree rules, import, sender status and
  errors, link files, hotkey refusals, placeholders, map lookups, the web request errors, loading
  `macros.json`) use `TR("...")`. `Localization::Translate` is thread-safe: `SetActive` keeps a
  copy of each language's texts that lives until `ClearShared` in `AddonUnload` (after every
  thread has stopped), so a text handed to the sender stays valid if the language changes; going
  back to a language reuses its copy. Messages are whole sentences with `%`-codes (no English
  pieces glued together), and "folder"/"macro" variants are separate texts for languages with
  gender. Code that checked a message's English text now checks a flag (`AddTextMacro`'s
  `aTooBig`) or the translated format (`MacroTree::IsNewIdsWarning`).
- **Key names** are shown translated (`Hotkey::Display`, `DisplayKeyName`: "Maus 4", "Bild auf");
  `Hotkey::ToString` stays English, because that's what `macros.json` and exports store. The
  library search matches both forms. Ctrl, Alt and Shift keep their names in every built-in
  language (the existing texts already write them that way).
- **Not translated:** the Nexus menu names quoted in texts (Nexus > Options > Game Keybinds), and
  the headings of the error report copied to the clipboard ("What I did:", "Error:"), which are
  meant for bug reports.
- **Fonts:** Nexus' fonts cover Latin with accents. Other scripts need fonts of their own
  (todo).

## Brazilian Portuguese (approved 2026-12-24; built in 2026-12-31, not yet tested in game)

`docs/todo.md`, "Brainstorm: more languages that need no new fonts". The pilot for a fifth language:
the addon in Brazilian Portuguese, and the meta chain packs after that. The research behind it: `docs/reference/gw2-languages.md`.

**Why this language:** after English it has the most Steam reviews of the game among the languages we
have counts for, more than Spanish or German; the game itself will not be translated into it; and
every letter it needs already shows in our windows, can be typed on a Western PC and shows in the
game's chat.

**Goals:** a Brazilian player reads the whole addon in their language, in words a Brazilian would use;
a way of adding a language that the next one can follow.
**Not goals:** other languages, European Portuguese, fonts of our own, writing other alphabets in
Latin letters, translating a player's own macros or chat, any change to the sending code.
**It has failed if** the fifth language holds up releases.

### Decisions (owner, 2026-12-24)

1. Brazilian Portuguese first, for the addon; the chain packs later.
2. Claude writes the translation. ~~It's built in only after a native speaker has checked it.~~
   **Replaced (owner, 2026-12-31):** it's built in without that check, marked as machine-translated
   like German, French and Spanish, so that every later text is translated into it too. A native
   speaker's review is still welcome; players may send corrections. Done before the button boxes.
3. No fonts of our own for now ("Fonts on hold" below).

### Approaches (owner, 2026-12-24: A)

- **A. A Brazilian Portuguese pilot (chosen).** Helps the most players we can count, and nothing
  technical stands in the way. Costs a fifth translation of every later text, and needs a reviewer.
- **B. Our own fonts first,** so Polish, Russian and others can read their macros. Players get it
  sooner than by waiting for Nexus, but it makes the DLL bigger and may be needless soon.
- **C. A button that rewrites a message in Latin letters** (`привет` to `privet`). Useful for
  Russian, but no help for reading the addon. Kept as an idea.

### Step 1: a draft anyone can try (not needed since 2026-12-31)

No draft was published: the file was written and built in in one PR. The wording rules below are
the ones it was written by. The plan was: `localization/pt-br.json` goes into the repository but not into the DLL. The addon can already load
it: the player ticks **Use language files from the localization folder** and puts the file there
(wiki, `Languages`). So a reviewer needs only the released addon, not a build from us.
**Claude's call:** the unchecked draft is public, clearly marked, because that's the easiest way to
find and equip a reviewer. Decision 2 is about what's built in.

- `"Identifier": "pt-br"` and `"DisplayName": "Português Brasileiro"`, as Nexus has them, so **Follow
  Nexus** picks it.
- `"About"` and the wiki say it's a machine translation that hasn't been checked. The wiki and
  `CONTRIBUTING.md` ask for a reviewer.
- All 1,842 texts are translated. While it's a draft, `tools\localization.ps1 -Write` keeps its list
  of texts in step, but new texts may stay empty (shown in English) and the tests don't require it to
  be complete.
- Written on Sonnet, then checked on Opus against the English, as for the chain packs.

**Wording (Claude's calls; the reviewer may change any of them):**
- "você", with short instructions ("Clique em", "Escolha").
- **What the player sees on the game's own screen stays as the game writes it:** channel names (Squad,
  Map, Party), game modes and the names of settings. The game has no Portuguese, so a translated name
  couldn't be found there. Our own words (macro, folder, chain, trash bin) are translated.
- One word list at the top of the work, so the same English word is always the same Portuguese one.
- The rules in `CONTRIBUTING.md` (%-codes, line breaks, names) apply as for every language.

### Step 2: the review (welcome, no longer required)

The owner finds the reviewer; Claude writes the text asking for one, and the owner posts it. The
reviewer is a native Brazilian Portuguese speaker who plays the game.

- **What has to be checked (Claude's call):** the library, the macro editor, the quick menu, the
  on-screen buttons, the settings, the welcome and tour, and the send and import messages: used in
  game with the file, and their texts read. The rest is welcome but not required, because 16,500
  words is a lot to ask of a volunteer.
- To make that possible, Claude makes a review sheet (a spreadsheet, sent to the reviewer, not
  committed): English, Portuguese and where the text shows, with the required ones first. The
  changes are carried back into `pt-br.json`, which stays the only source.
- Corrections come in as a pull request or an issue and are treated as untrusted input (`docs/issues.md`):
  read as a diff, and the file must pass the addon's own checks with nothing skipped.
- The reviewer is credited by the name they choose, if they want that.
- **No reviewer found:** the language stays as it is, marked as machine-translated (owner,
  2026-12-31).

### Step 3: built in (done 2026-12-31)

- `pt-br.json` becomes the fifth `LOCALE` resource: `src/resource.h`, the `.rc`, the `.vcxproj` and
  `LoadBuiltIn` in `src/Languages.cpp`. The DLL grows by about 240 KB, like for each other language.
- `tests/LocalizationTests.cpp` then requires it complete, and new tests check that `pt-br` gives
  English map names (`MapCatalog::ApiLang`) and that every letter in the file is one Nexus' font has
  (basic Latin and Latin-1; checked 2026-12-24: it has all of Portuguese).
- Nothing else in the code changes. The chat commands stay as they are, because no client has
  Portuguese ones, and `{map}` types the English name, because the API has no Portuguese ones.
- A file of the player's own with the id `pt-br` still replaces the built-in language (as for the
  others). No draft of ours was released, so the release notes need no step for it.
- **Later texts:** a PR that adds or changes a text translates it into all four languages, as now for
  three. No review is waited for.
- The documents that list the languages: README, `CONTRIBUTING.md`, the wiki's `Languages` and `Home`,
  `docs/nexus-library-listing.md` with its HTML copy, `CLAUDE.md`, and `CHANGELOG.md`. The rows in
  `docs/screenshots.md` that show the language dropdown change with it.

### Step 4: the chain packs (made 2027-01-01, in the library since 2027-01-02)

**As made:** the 12 sources are in `tools/meta_pack/src/pt-br/`, written on Sonnet and checked on Opus against the
English. The words used are in `tools/meta_pack/words_pt-br.md`; the messages speak to the squad in the plural
imperative ("Dividam-se"). The map in a chain's note keeps its English name (`english_map_names` in
`languages.json`); German, French and Spanish still need the official one. **Published** in the macro pack
library on 2027-01-02, after the addon's release and the pin update (its pull request 34).

Its own PR, after "Chain packs in four languages" is merged and after step 3, following that design:
sources in `tools/meta_pack/src/pt-br/`, files ending in `_pt-br`, folders marked **(PT-BR)**. They
go into the macro pack library, whose `import_official.py` learns the language, as `OfficialPacks.cpp`
does. All boss, map and event names stay English, as the game has no Portuguese ones. The packs carry
the same "machine-translated" note unless the reviewer has read them too.

### Fonts on hold

The next Nexus should draw nearly every missing letter by itself, with Windows' own fonts. So "Show
every letter a player can type" and "languages that need other fonts" (`docs/todo.md`) wait for that
release. Then, in game: does `č ł ж 中 한` show in the library, the editor and the quick menu, at every
text size, and what does the frame rate do when new letters appear? If they show, both items are done
or nearly so, and Russian is the next language to look at. If the release drops this or is long in
coming, we decide again.

### Checks

- **In game, step 1:** the draft loads from the folder without a refused text; the library, the editor,
  the quick menu and the settings at the smallest and the largest text size, with **Advanced options**
  off and on: nothing cut off (Portuguese runs longer than English); a macro with `ã ç õ é` is typed
  and shows in chat.
- **In game, step 3:** the same without a file, picked by hand and through **Follow Nexus**; the
  keybind names in Nexus are Portuguese.
- **Saved files:** no change. **Render-thread budget:** no change. **Advanced options:** no; like the
  other languages, it's about reading the addon.

## Trash bin

*(Built 2026-11-21 from the todo item; rules in `MacroTree` (`MoveToTrash`, `Restore`,
`DeleteFromTrash`, `EmptyTrash`), tested in `tests/TrashTests.cpp`; UI in `Ui.cpp`.)*

- **Setting:** "Use a trash bin for deleted folders and macros" on the addon's Nexus options page,
  with a description under it. Saved as `trash_bin` in `settings.json`. **On by default.**
- **On:** Delete (toolbar of the details pane, right-click > "Delete (to trash bin)", or dragging
  an item onto the bin) moves the item to the bin with no question, and says so under the
  toolbar. **Off:** Delete asks first and removes it for good, as before. Items already in the
  bin stay, and the bin stays visible, until it's emptied.
- **Where:** a "Trash bin (F/M)" node at the bottom of the library tree (F folders / M macros,
  counting everything inside deleted folders; the tooltip spells it out), closed by default,
  newest first. Each entry shows its name (folders: "(folder, N inside)") and, on hover, when it was
  deleted and from where. Stored in `macros.json` under `"trash"` (left out when empty), each
  with the item, the ids and names of the folders it was in, its place there and the time.
- **In the bin, an item can't be used:** it's out of the tree, so it can't be sent, edited, found
  by a hotkey or the quick menu, or exported. Selecting it shows a read-only view (its lines, or
  what a folder holds) with **Restore** and **Delete permanently...**.
- **Restore** (button, or right-click the item): back into the folder it came from, at its old
  place. If that folder is gone, a pop-up asks: **Recreate the folders** (by name, reusing any
  that still exist, with their old ids where free) or **Put it at the top level**. A name already
  taken there gets " (2)" etc., and the message says so. If restoring would nest folders more
  than 6 deep, it's refused (error window) and stays in the bin; the top level always works.
- **Delete permanently...** and right-click the bin > **Empty trash bin...** ask first ("can't
  be undone").
- No size or age limit: items stay until restored or deleted.
- Undo import puts the bin back as it was before the import too (the whole library is restored).
- **Chains** (2026-12-16): a deleted chain, folder of chains or chain's macro goes to the same bin
  and is restored into the Chains tree; a chain's macro whose chain is gone offers **Recreate the
  chain** or **Put it at the library's top level** (see "Chained macros").

## Backups

*(Built 2026-11-23 from the todo item "Daily rolling backups", widened by the owner. Rules in
`src/Backups.*` (schedule, file names, which copies go, the setting), tested in
`tests/BackupsTests.cpp`; files in `Storage` (`BackupNames`, `WriteBackup`, `DeleteBackup`,
`ReadBackup`); UI in `Ui.cpp`.)*

- **Options page tabs:** **Backups** and **Restore**, next to the other settings tabs (see
  "Settings window").
- **Setting** (`settings.json` `"backups"`: `enabled`, `unit` `hours|days|weeks|months`,
  `every`, `keep`). Off by default; when turned on: every 1 day, keep 7. `every` is 1-48 hours,
  1-30 days, 1-8 weeks or 1-12 months; `keep` 1-50. Anything out of range is brought into range,
  anything unreadable falls back to the default.
- **Where:** `<addon>\backups\`, created at load. File names carry the time in UTC:
  `macros_backup_YYYY-MM-DD_HH-MM-SS_UTC.json`, and `macros_safety_..._UTC.json` for the safety
  copies. Only names of exactly that form are backups: nothing else in the folder is listed,
  read or deleted, and a name is checked before every read or delete.
- **Content:** the library as `macros.json` would be written (with the trash bin), from memory,
  so unsaved edits are in it too. Written via a temp file and rename; an existing name is never
  overwritten.
- **When:** once a minute the folder is listed in the background (the render thread only looks
  at the result; the copy itself is written in the background too, from a snapshot of the
  library taken on the render thread). Due when there's no copy of that kind yet, or
  the newest is `every` units old (months are calendar months in UTC, clamped to the month's last
  day). A copy dated in the future (clock changed) waits. An empty library, or one identical to
  the newest copy of that kind, isn't copied; it's looked at again after the next change. A
  failed write is retried after an hour (logged).
- **Off:** a safety copy once a week, the last 4 kept, without any message. The two kinds are
  pruned separately: turning backups off or on never deletes the other kind.
- **Keeping:** after each new copy, the oldest of the same kind beyond `keep` are deleted (never
  the one just made).
- **Back up now:** a backup at once, even if unchanged; counts toward `keep`. A second one in the
  same second is refused (error window).
- **Restore tab:** every backup and safety copy, newest first: Date (UTC), Time (UTC), Folders,
  Macros (the tree, not the trash bin), Type, and **Restore...**. Hovering the date shows the file
  name. The files are read in the background, one job each (at most 32 MB each); one that can't be read shows
  "Can't be read" with the reason, and no button. **Refresh** reads the folder again. The last
  column is as wide as its button; spare width widens **Type** until its widest text fits on one
  line, and only then goes after the button. Type's full width is the texts' exact width rounded
  up (`UiFont::OneLineWidth`): `CalcTextSize` rounds with `floor(w + 0.95)`, so 111.03 came back
  as 111 and "Safety copy" wrapped at every window width with some fonts (in-game check AC4,
  `05e35d1`).
- **Restore:** a pop-up asks first (date, time, counts; "the trash bin too"). The file is read
  and checked into a new tree before anything changes; then the whole library is replaced, the
  library window opens or comes in front (2026-12-27), and **Undo restore** (the Undo import bar) puts the old one back until
  the game closes. Link files sync as at a start (the file wins), so a restore never writes old
  lines into a linked `.txt`.

## The headings' open state

*(Owner, 2026-12-29: with everything collapsed at exit, **Chains** was open again at the next start.)*

- **Chains**, **Scheduled**, **Schedule Chains** and the **Trash bin** come back open or closed as they were. A folder's state is in `macros.json`
  (`expanded`), but these four aren't folders of the library, so theirs is in `settings.json`: `"library_headings"`
  (`chains`, `scheduled`, `schedule_chains`, `trash`; **additive**). Missing: Chains, Scheduled and Schedule Chains open, the bin closed, as before. Not in
  `macros.json`: a display choice shouldn't rewrite the library, and it isn't exported.
- Whatever opened or closed one counts: a click, **Expand all** / **Collapse all**, or the addon showing something new in it.
  `KeepHeadings` compares the four once a frame and saves a change. A search holds them open without changing them.
- A library put in place of the old one (a restore, **Undo import**) gets the current state (`ApplyHeadings`).
- **Not remembered, on purpose:** the open folders of the quick menu and of the on-screen folder windows (they start closed at
  every opening: owner, 2026-12-16), and whether the library window was open.
- Advanced options: **no** (nothing to set, and it's what players expect).

## Search

*(Decided and built 2026-11-21 from the todo list; matching in `src/Search.*`, tested in
`tests/SearchTests.cpp`; UI in `Ui.cpp`.)*

- A **Search (Ctrl+F)** box above the tree, in the tree pane's width, with an **x** button while
  it holds text.
- **What matches:** a folder by its name; a chain by its name or its note; a macro by its name, the text of any line, a whisper
  recipient, its hotkey's text (`ctrl+f1`), or its note. The whole trimmed query is looked for as one piece
  of text. Case and accents are ignored (`Search::Fold`: Latin-1 letters and œ lose their accents,
  ß is `ss`). The trash bin isn't searched.
- **Results: a filtered tree.** Only matches, the folders above them and everything inside a
  matching folder are shown. Folders above a match are held open while searching without changing
  their saved open state, so clearing the search brings the tree back as it was. Matched text in
  a name is highlighted; a macro found by its lines, hotkey or note gets "(found in its lines)" /
  "(found in its hotkey)" / "(found in its note)" (a macro also matches by its note, 2026-11-26). A line above the tree counts folder and macro matches, or says nothing
  matches.
- **While searching:** dragging and dropping, Move up and Move down are off (hidden neighbours);
  the trash bin is hidden; a selected item that's no longer shown is unselected. Editing still
  works and the results update every frame.
- **Keys:** Ctrl+F while the library window is focused puts the cursor in the box; Escape in the
  box clears it. It's a text box, so macro hotkeys are ignored while typing in it.
- **Only active here** (added 2026-11-22): a checkbox under the search box, saved as
  `active_only` in `settings.json` (off by default). Its label names where you are: "Only active
  in WvW on Eternal Battlegrounds (38)" (the mode from `GameModeOfMapType`, the map name from the
  map cache), or "Only active here (no game mode right now ...)" on character select or loading,
  where only macros active everywhere count. When ticked, only macros that `IsActive` here are
  shown, with the folders above them opened; folders without one are hidden. With search text
  too, an active macro shows when it matches or sits in a matching folder (`Search::Where`). It
  follows map changes live; dragging and Move up/down are off as when searching. The line above
  the tree says "N macro(s) active here", "No macros are active here.", or the search counts
  with ", active here".
- **Favourites and recently sent** (built 2026-11-23 from the todo list): the quick menu (both
  the window opened by its key and the Quick Access menu) lists, above the folders, **Favourites** (folders and
  macros marked as favourite, in tree order) and **Recently sent** (the last sent, newest first,
  without the favourite macros), each as "Name  (A > B)" like search results. Both are hidden
  while the menu's search box has text. Rules in `src/QuickLists.*` (no Nexus or ImGui, tested
  in `tests/QuickListsTests.cpp`). Since 2027-01-01 chains, schedule chains and scheduled macros can be favourites too, and
  only library macros are recently sent ("Favourite chains and scheduled macros").
  - **Favourites everywhere** (owner, 2026-11-23): favourites are listed on every map, whatever
    their game mode and map filters. One that isn't active here is drawn faded (alpha 0.45,
    like the library's dimmed macros), its preview says so, and clicking still sends it.
    **Hotkeys still follow the filters.** A favourite folder is a sub-menu with everything
    inside it, at any depth, whatever the filters (inactive entries faded, sub-folders with no
    macro left out); the folder is faded when nothing inside is active here. A favourite inside
    a favourite folder is listed on its own too. The quick menu shows its lists whenever a
    favourite exists, even on a map where nothing is active. Recently sent and the menu's search
    still show only what's active here.
  - **At most 10** (`QuickLists::kMaxFavourites`; folders and macros together, trash bin not
    counted). Marking one more is refused through the error window, saying to untick one
    first. A hand-edited `macros.json` with more keeps them all marked; the first 10 in tree
    order are listed.
  - **Favourite:** `"favourite": true` on a folder or macro in `macros.json` (left out when
    false; any other value is dropped with a warning). Set by the **Favourite** box (a macro's
    editor, a folder's details) or the tree's right-click **Favourite** (a check mark; a queued
    action). The tree shows `  *` after the name. Exports leave it out at every level, and
    imports never set it (a replaced macro keeps its own).
  - **Recently sent:** every send that starts (hotkey, quick menu, Send now) moves the macro to
    the front; at most 10 ids are kept, in `settings.json` `"recently_sent"` (16-digit hex ids,
    like `macros.json`). Ids that are gone or in the trash bin are skipped. The Library tab's
    **Recently sent in the quick menu** sets how many show, 0-10 (`"recent_count"`, 5 by
    default), with **Clear the list**.
  - **Pin to Favourites** (built 2026-12-15 from the todo list, owner's decisions of 2026-12-07
    and 2026-12-15; Advanced options: no): pinned favourites sit at the top of **Favourites**,
    in an order you choose, above the others (those keep tree order). The 10 limit covers the
    whole list. **Pinned means favourite:** pinning ticks **Favourite** (refused through the error
    window when that would be an 11th), unticking **Favourite** unpins, and unpinning leaves it
    a favourite. A pinned item inside a pinned or favourite folder is listed on its own too, and
    a pinned row is faded when not active here, like any favourite.
    - **Where:** right-click an entry in the quick menu (the window opened by its key and the Quick Access menu:
      favourites, recently sent, the folders, and the search results): **Pin to Favourites**
      (greyed out, with the reason, when all 10 places are taken), or **Unpin**, **Move up**,
      **Move down** (the moves only while the Favourites list is shown, not in search results).
      Also a **Pin to Favourites** box next to **Favourite** in a macro's editor and a folder's
      details (greyed out when full), and a list of the pinned in the settings' Library tab under
      **Quick menu** (grab handles, arrows, X to unpin). Dragging inside the quick menu itself
      was left out (the todo's fallback): menus close on some clicks, so the order is set with
      Move up / Move down there and by dragging in the settings.
    - **Quick menu rows:** each pinned row has a small pin at its far left (drawn in the indent
      the whole Favourites list leaves while anything is pinned). A right-click only records a
      request (`s_PinRequest`); `ApplyPinRequest` runs it at the end of the menu's draw, so the
      tree isn't changed while its entries are drawn. The settings list is worked out when the
      library changes (`s_TreeGen`), not every frame.
    - **Rules:** `MacroTree::Tree` keeps the order (`Pinned`, `Pin`, `Unpin`, `MovePinned`,
      `MovePinnedTo`, `PrunePinned`; at most `kMaxPinned` = 10, a drag or a move takes the other
      row's place). `QuickLists::Build` lists the pinned favourites first (`Favourite::Pinned`),
      then the others in tree order, 10 at most, never leaving out a pinned one for an unpinned
      one; a pinned id that is gone, in the bin or not a favourite is skipped. `CanPin`: already
      a favourite, or one more fits. Deleting or trashing an item unpins it (and what's inside).
    - **Saved (additive, no `kFormatVersion` change):** a top-level `"pinned"` list of 16-digit
      hex ids in `macros.json` (and its backups), in order, written only for ids that are still
      favourites in the tree, left out when empty. An older version ignores it and lists the
      favourites in tree order. Read: anything but a list is ignored, entries that aren't ids
      and repeats are skipped, at most 10 kept. Exports leave it out and imports never set it
      (like `"favourite"`); Duplicate doesn't copy it (a copy isn't a favourite).
- **Quick menu search** (added 2026-11-22): a search box at the top of the quick menu (the window
  and the Quick Access right-click menu each have their own, cleared whenever the menu closes).
  With text, the nested menus are replaced by a flat list of the matching macros **active here**
  (the same matching as the library, always with the filter), each as "Name  (A > B)" with its
  folders, coloured, hotkey and preview as usual, at most 30 ("...and N more"). **Enter** sends
  the highlighted one and closes the menu. In both you click the box first (the window put the
  cursor in it while it was a pop-up; owner, 2026-12-16: a menu that stays open mustn't keep the
  game's keys). Hotkeys don't fire while typing in it (ImGui text input).
  - **Arrow keys** (built 2026-12-02 from the todo list, 2.3): while the box has the keyboard, the
    highlight (a filled `ImGuiCol_Header` box behind the entry, drawn on a split draw-list
    channel) starts on the first result that can be sent, and **up/down** move it, round the list,
    skipping blocked macros; the highlighted entry scrolls into view. A new text starts again at
    the first. With nothing sendable there's no highlight and Enter does nothing (the menu stays
    open, faded). The box's hint is "Search (arrows pick, Enter sends)". The keys can't reach the
    game: the box holds the keyboard (ImGui wants text input, so Nexus keeps keys from the game),
    and the box claims up/down from ImGui's keyboard navigation (`ActiveIdUsingNavDirMask`) so
    they never move focus out of it. A mouse click still sends the clicked entry. Not behind
    Advanced options: plain menu keys.

## Favourite chains and scheduled macros (designed 2027-01-01)

The owner's two requests of 2027-01-01, for the next release: chain steps shouldn't fill **Recently sent**, and a chain
should be pinned to the quick menu like any other macro or folder. What it's for: a short quick menu, where your
everyday macros stay put and an event's chain is one click away. An *event item* here is a chain, a schedule chain or
a scheduled macro. **Advanced options: no** for both parts: everyday features, and nothing is sent without a click.

It replaces these older decisions: chains, schedule chains and scheduled macros are never favourites or pinned, and
**Recently sent** lists a step as "Chain: macro" ("Chained macros", decision 4; "Scheduled macros"; "Schedule chains").

### Decisions (owner, 2027-01-01)

1. Chain steps and schedule chain stages aren't listed in **Recently sent**.
2. A whole chain or schedule chain can be a favourite and be pinned.
3. Scheduled macros are included in both.
4. Today's favourites are extended (A below).

### Approaches (owner, 2027-01-01: A)

| | Approach | Verdict |
|---|---|---|
| **A** | **The favourite mark and the pinned list that exist, for event items too** | Picked. One list in any order, the same boxes and menus. The 10 places are shared |
| B | Pin only, without a favourite mark | Dropped: breaks "pinned means favourite", so two sets of rules in the menu and the settings |
| C | A "Pinned events" list of its own, with its own limit | Dropped: a longer menu, no mixed order, and a new saved list |

### Recently sent

- Only macros in the library itself are listed. A send of a step, a stage or a scheduled macro isn't remembered, wherever
  it starts: an on-screen window, a box, the quick menu, **Send now**.
- Ids already saved from before are skipped when the list is built, and so is a macro that was moved out of the library since.
- The send log, the cooldown and the 1-second guard don't change: they still know every send.

### Favourites and pinning

```
Favourites
 (pin) Squad greeting
 (pin) Battle in Tarir: 2/6 Pylons: split up       a click sends this step; the chain stays on it
 (pin) WvW rally                       7:30 pm     a click opens its box; nothing is sent
       Guild reminder          every 15 min        the same, for a scheduled macro
```

- **The row is the one the item has lower in the menu** (`DrawMenuChain`, `DrawMenuScheduledItem`), with the same text,
  colour, tooltip and click. It isn't followed by its folders, since the row is long already.
- **Where you set it:** **Favourite** and **Pin to Favourites** in the details of a chain and a schedule chain and in a
  scheduled macro's editor; **Favourite** in the library's right-click menu; **Pin to Favourites**, **Unpin**, **Move up**
  and **Move down** in the quick menu's, on every row of an event item (also in its search results). The library shows ` *`
  after the name, and the settings' list of pinned favourites has them too.
- **Not for** a chain's steps, a schedule chain's stages, or folders in Chains, Scheduled and Schedule Chains.
- **10 places in all**, shared with macros and folders. Pinned ones come first, in your order. The others follow the
  library's order: its macros and folders, then Chains, Schedule Chains and Scheduled.
- **On every map**, as all favourites. A chain with no step active here is faded. Its click follows the chain's own rule:
  nothing happens when the current step isn't set for this map or is blocked. A faded scheduled macro or schedule chain still
  opens its box, as it does lower in the menu.
- **Nothing to click yet:** a chain without macros is listed, greyed, as "Name: No macros yet". A scheduled macro without a
  schedule, or a schedule chain that can't start, is greyed as it is lower in the menu, and its tooltip says why.
- **The menu's search** still hides Favourites, and Enter still never sends a chain or opens a box.

### Moving, deleting, copying

- **Library to Scheduled, or back:** the macro keeps its mark and its pin. In Scheduled a click opens its box instead of
  sending. The question before the move no longer says "It's no longer a favourite." there.
- **Into a chain or a schedule chain,** from the library or from Scheduled: both go, and the question says so. That's new for
  a macro from Scheduled.
- **To the bin:** it's unpinned, as today. Restored, it's a favourite again but not pinned.
- **Copies** (Duplicate, Copy to..., a chain made from a folder), **exports, share codes and imports** never carry the mark.
  A pack's update keeps yours.

### Saved files

**Additive**, so no `kFormatVersion` change. `"favourite": true` may now be on a chain, a schedule chain and a scheduled
macro in `macros.json`, and the top-level `"pinned"` list may hold their ids. An older build that knows these sections
drops the mark without a warning, and leaves the id out when it saves: nothing else is lost. `"recently_sent"` keeps its form.
A mark on a step, a stage or a folder in those sections is still dropped when reading.

### Rules for the build

- **One function decides what can be a favourite** (`MacroTree`, by section and kind). Reading a file, `SetFavourite`,
  `SetPinned`, the boxes and the menus all ask it. `StripForScheduled` stops clearing the mark; `StripForChain` and
  `StripForSeries` keep doing it.
- `QuickLists`: `CountFavourites` and `Build` cover all four trees, and `Build` lists library macros only in `Recent`. For a
  chain, active means that any step is active here.
- **Sending isn't touched.** A chain's row sends only through `SendMacro`; a scheduled item's row only opens its box through
  `OpenBox`. The press must still begin on the row (SEC-071). A right-click on a row never sends.
- **Render-thread budget:** the favourites walk now covers all four trees while the menu is open. It runs every frame
  there today, so its result is cached on `s_TreeGen`, the map and the game mode (at most `kCacheRefreshSec` old); nothing runs
  while the menu is closed.
- **Tests:** `QuickListsTests` (all four trees, order, limit, old ids skipped), `ChainTests`, `ScheduledTests`, `SeriesTests`
  (the mark kept, dropped, moved, binned), `ExchangeTests` (never exported or imported), and `docs/macros.schema.json` with a sample.
- **One PR**, with the texts in all four languages and these wiki pages: Sending macros, Chained macros, Scheduled macros,
  Schedule chains, The macro library and Editing macros. In-game checks that say these are never favourites, or that a step
  is in **Recently sent**, are rewritten, and marked as re-tests where they had passed.
- **Pictures:** a new one of Favourites with a pinned chain and a schedule chain, and the details pages that get the two
  boxes taken again. **Clip: none needed**, since a still picture shows it.

### As built (2027-01-01)

- `MacroTree::CanBeFavourite(section, node)` is the one rule. Reading a file, `Tree::Move`, `SetFavourite`, `SetPinned`, the
  boxes and both right-click menus ask it. A tree's top node and everything inside a chain or schedule chain is never one.
- `Ui.cpp` keeps the two lists in `MenuListsOf` (key: `s_TreeGen`, the map, the game mode, the count; at most `kCacheRefreshSec` old).
- A send from a chain or a schedule isn't remembered at all: `SendMacro` tells `Recent` only about library macros, and `Build`
  skips the others for lists saved before.
- A scheduled macro's editor has the two boxes in one row, under **Where it's active**, with the grey "In Scheduled: no hotkey, cooldown or on-screen
  button." The settings' list of pinned favourites shows an event item's folders in brackets with its section first.

## Quick menu window

Built 2026-12-16 from the todo list (section 7, item d: "Keep the quick menu open until a
macro is sent" and "Open the quick menu where you want it", the owner's requests of 2026-12-13,
revised 2026-12-15, decided 2026-12-16). The quick menu opened by its **key** is a window of ours
instead of an ImGui pop-up. What it lists is unchanged (Favourites with the pinned first, Recently
sent, the search and the folders); only how it opens, stays and closes changed. **The Quick Access
right-click menu stays exactly as it was** (Nexus' pop-up: nested menus, closes on a click).
Advanced options: **no** (the everyday way of sending; every click still sends exactly one macro
the player chose; not rare, not surprising, not near the macro policy). It works the same with
the box off and on.

- **The key toggles it:** the existing Nexus InputBind ("Open Chat Messages quick menu",
  `"(null)"`, no default key; no key picker of ours). Its handler only sets an atomic; the render
  thread opens or closes the window (`Ui::ToggleQuickMenu`, `DrawQuickMenuWindow`).
- **Where it opens:** its top-left at the mouse pointer, pulled left and up as far as needed so
  all of it is on the screen, never past the left or top edge (`QuickWindow::AtPointer`,
  `Clamp`). With the camera turning (the pointer hidden) it's where the game left the pointer;
  the Settings text says so, and **Keep it here** is the answer for a fixed place. The size is
  the last drawn one (a guess the very first time); the window is drawn at alpha 0 for its first
  3 frames while its list's and its own auto size settle, placed again each of those frames, so
  it never shows at a wrong spot. It's brought to the front without taking focus
  (`NoFocusOnAppearing`, `BringWindowToDisplayFront`).
- **The drag strip:** a thin strip at the top (`Px(6)` or 0.4 of the font, whichever is bigger)
  moves it; rows and the background never drag (`NoMove`; rows are clicks). The drag follows
  the pointer from where it was grabbed and is clamped to the screen every frame, so the window
  never leaves it (also when the screen gets smaller). The strip adds no width of its own.
- **Keep it here** (a box at the top, beside the addon's name; `"quick_menu_lock"`, off when
  missing): ticked, the window opens at the **remembered spot** and dragging it moves the spot
  (saved when a drag ends); ticking it remembers where it is at once. Unticked, every opening is
  at the pointer. The spot (`"quick_menu_pos"`: `x`, `y`, `screen_w`, `screen_h`) is the
  window's top-left with the screen size it was saved at, scaled to the screen it opens on and
  clamped (`QuickWindow::AtSpot`): a different resolution or window size keeps it in the same
  relative place and always fully visible. A broken or missing spot falls back to the pointer.
- **Keep the quick menu open until I send a macro** (Library tab, *Quick menu*;
  `"quick_menu_keep_open"`, **on** when missing): on, the window stays open through clicks
  anywhere, folder opens and searches, and **closes after one send**. Off, a click outside it
  closes it too (today's pop-up behaviour). Either way it closes when its key is pressed again,
  on Escape while it has focus (after a click in it), on a map change (the map id at opening
  differs) and when the game isn't in front (MumbleLink's `IsGameFocused`). A click on a folder,
  **Keep it here** or **Open macro library** never counts as a send.
- **Clicks and Escape that ImGui never sees** (fixed 2026-12-18 after in-game check AM4 failed
  with `05e35d1`): Nexus gives ImGui a mouse press only while ImGui wants the mouse (over one of
  its windows, or while a pop-up is open, which is why the old pop-up closed on a game click) and a
  key only while an ImGui text box is active. So a click on the game world and an Escape with no
  text box of ours active only reach the WndProc hooks. `Hotkeys`' hook counts them
  (`Hotkeys::SeenPresses`: left, right and middle presses; Escape, not auto-repeat, not while the
  game's chat box is focused) and never blocks or changes them; the window compares the counts
  with last frame's. A click outside = ImGui's click or the hook's, not over the window or a
  pop-up of ours. **Focus is ours** (`QuickWindow::FocusAfter`): ImGui's focus stays on the window
  after a game click, so the window keeps its own: none on opening, a click in it gives it, a
  click anywhere else takes it. Escape closes it only with that focus (`Decide`); otherwise the
  Escape is the game's alone. The on-screen folder window counts the hook's clicks the same way.
- **A send closes it** when `SendMacro` starts it or holds it for chat ("Wait until I've finished
  typing in chat"); a refused send (the error window explains it) leaves it open (owner,
  2026-12-16), and while a macro is sending the entries are greyed out as before. `SendMacro`
  returns that (its checks and the send path are unchanged; `DrawMenuMacro` and the search's
  Enter set `s_MenuSent`).
- **Close it after N idle seconds** (`"quick_menu_idle_sec"`, 0-120, **0 = never**, the
  default): idle = no click, scroll or typing in the window, and no drag; any of them restarts
  it. It works with keep-open on or off. `QuickWindow::IdleOver`.
- **Folders open in place:** a folder row (`ImGui::TreeNodeEx`, the folder's colour) opens an
  indented list under it, like the library tree, and stays open while you click elsewhere. Open
  folders are kept while the window is open and all start closed at the next opening (owner,
  2026-12-16). A favourite folder under **Favourites** opens in place too, with everything inside
  it whatever the filters (as its sub-menu did). The open state is keyed by the row's ImGui ID, so
  the same folder under Favourites and in the tree opens on its own. **One drawing function for
  later:** `DrawFolderList(folder, here, FolderList&, all)` draws a folder's contents with no
  search and no recent list, returning whether a macro in it started sending; the on-screen
  folder buttons' windows use it too (see "On-screen buttons").
- **Height:** the whole window is at most 60% of the screen's height
  (`QuickWindow::kMaxHeightShare`); the list under the search box scrolls inside it (a child
  window sized to what it held last frame, at least as wide as the search box), so the strip,
  **Keep it here**, the search box and **Open macro library** stay put. The search's arrow keys
  scroll the highlight into view in that list.
- **Input safety:** the window never holds the keyboard except in its own search box, which goes
  through `TextInput` like every text field of ours: it isn't focused on opening (owner,
  2026-12-16: you click it), and it lets go when the window closes (a send closes it). The window
  and its list are `NoNav`, so a click in them doesn't make ImGui want the keyboard. No key or
  mouse message is stopped; macro hotkeys fire while it's open (the box not focused). A click on
  the window doesn't reach the game (ImGui has the mouse over it). Sends go through `SendMacro`
  as before (one at a time, the 1-second guard, every check unchanged). Nothing in `Sender`,
  `SendPlan`, `Hotkeys`, `TextInput` or the paste path changed.
- **Chains** (2026-12-16): after the folders, a light blue **Chains** row opens in place with the
  chains active here; a click on a chain's row sends its current step and closes the window as any
  send does; the search finds chains by name only, and **Enter never sends one** (a click only). See
  "Chained macros", "Sending".
- **Rules** in `src/QuickWindow.*` (placement, the spot, the heights, the idle timer, why it
  closes: `Decide`, and the four settings), no Nexus or ImGui, tested by
  `tests/QuickWindowTests.cpp`. `Ui.cpp` draws it (`DrawQuickMenuWindow`).
- **Saved (additive):** the four `settings.json` keys above; an older build ignores them and uses
  its pop-up. The default (keep-open on) changes how the menu behaves for everyone on update, so
  "What's new" says so and where to untick it.
- **Frame rate:** drawn only while open (one boolean otherwise). While open, the facts it checks
  are a few numbers; the list draws the root's rows and the open folders only, with the
  active-here answers from the cache keyed on `s_TreeGen` (like the right-click menu).

## On-screen buttons

Built 2026-12-16 from the todo list (section 7, item e: "A button on the screen for a macro or a
folder", the owner's request of 2026-12-13, reworked 2026-12-15, every open point decided
2026-12-16). A macro or a folder can have a small button of its own on the screen. Advanced
options: **no** (2026-12-13, as for chains and the icon bar): it's a way to send, like the quick
menu; nothing shows until the player ticks a box; each click sends one macro the player chose. It
works the same with the box off and on; a macro using an advanced feature (linked macros) shows
blocked while the box is off.

- **Turning one on:** **Show a button on the screen**, a box in the macro editor's first section
  (**Hotkey and favourite**) and a folder's details, in the same row as **Favourite** and **Pin
  to Favourites** (`DrawFavouriteRow`). Ticked, the button appears near the middle of the screen
  (each new one a step lower and to the right: `OnScreenButtons::DefaultPos`). At most 50
  buttons (`kMaxButtons`), shown or not; one more is refused through the error window. Unticked,
  the button goes but its entry (and place) is kept for when it's ticked again. Ticking one while
  every button is hidden shows them all again.
- **The look:** one window per button, no title, a small padding. A macro's button: a thin bar in
  its first line's channel colour, then the name. A folder's: a small folder shape (drawn, no
  icon image) in the folder's colour, then the name. The name is cut to fit
  (`OnScreenButtons::FitLabel`, at most `Px(200)`, "..." and never inside a UTF-8 character); the
  tooltip shows it in full. Everything follows the text size setting (`Px()`, the frame height).
  No icons (owner, 2026-12-16).
- **A macro's button** sends it through `SendMacro` (`ESendFrom::Button`): every check, refusal
  and "Wait until I've finished typing in chat" as for Send now; the send log says "On-screen
  button". The hotkey cooldown doesn't apply to a click; the **1-second guard** does (a second
  click within a second of the last send is ignored, in the log). A click while another macro is
  sending or waiting for chat is ignored and logged, like a hotkey press, and the button is faded
  while a macro sends. A random-line macro is allowed (owner, 2026-12-16): the send picks a line
  as usual.
- **A folder's button** opens its **folder window** right beside the button (below).
- **States** (`OnScreenButtons::StateOf`, resolved by id through a cache): **ready**; **dimmed**
  (alpha 0.45, a click does nothing): a macro that isn't active on this map, a folder with
  nothing active here (owner, 2026-12-16: dimmed, no option to hide it instead); **greyed**
  (`ImGuiCol_TextDisabled`, a click does nothing, the reason on hover): the macro or folder is
  gone, in the trash bin, or a macro blocked by Advanced options being off. Restoring it from the
  bin brings the button back to life (the id is the same).
- **The tooltip** (built only while hovered): the full name, the reason when it can't be used,
  the macro's note (grey) and its lines with their channels, as they're typed (at most
  30, then "...and N more"); a random-line macro lists every line with text under "One of these,
  at random:" (owner, 2026-12-16). A folder's says "Click to see what's in it.". The last line
  says how to move it and that right-click has more. One function (`ScreenButtonTooltip`), which
  a chain's review tooltip will reuse.
- **In the library's right-click menu** (owner, 2026-12-28; `DrawScreenButtonItem`): **Show a button on the
  screen**, ticked while it's on, for what has the box: the library's macros and folders, and chains. It goes
  through `SetScreenButton` too, so the limit and its error window are the same. Macros in a chain and the folders under
  Chains and Scheduled have no button and no item. **A scheduled macro's button is its box**, so there the item took
  the place of **Open box**: ticking opens the box, unticking closes it as the box's own **Cancel** does (the schedule goes
  off). A box that's open but hidden (**Hide until due**, or hidden with all the buttons) has no tick, and a click shows it
  again, as **Open box** does: its time goes on, so a click there must never cancel it. It's greyed while the macro has no schedule and, as **Cancel** is, while it's being sent or waits to be. It never sends.
  Advanced options: **no**, an everyday feature in one more place.
- **Moving and locking** (owner, 2026-12-16): while unlocked, a small dotted grip at the
  button's left (the library's `GripHandle`) drags it; a click on the button itself always sends
  (or opens), never drags. The drag follows the pointer from where it was grabbed, clamped to the
  screen every frame; the place is saved when the drag ends, relative to the screen size
  (`QuickWindow::Spot`, scaled by `AtSpot`, so a resolution or window change keeps it in the same
  relative place, fully on the screen). Locked, the grip is hidden.
- **Right-click a button** (or its grip): **Lock** / **Unlock**, **Hide this button** (unticks
  the box; a button whose macro or folder is gone is removed), **Open in the library** (selects
  it and opens its folders and brings the library in front; greyed when it isn't in the library). The choice is applied after
  every button is drawn; "Open in the library" runs before the library window draws, never while
  the tree is.
- **Hidden while not in gameplay** (`IsGameplay`: loading screens, character select,
  cutscenes): nothing is drawn, so nothing can be clicked. **Show/hide all** (owner, 2026-12-16):
  a Nexus InputBind, "Show/hide on-screen buttons" (`KB_CHATMSG_BUTTONS`, registered with
  `"(null)"`: no default key, deregistered in `AddonUnload`; its handler only sets an atomic),
  and **Hide on-screen buttons** / **Show on-screen buttons** in the Quick Access right-click
  menu (only while a button is ticked). Saved as `"screen_buttons_shown"`.
- **The folder window** (owner, 2026-12-15 and 2026-12-16): one at a time, opened by a click on a
  folder's button, right beside the button: on the right when it fits, else on the left, else on
  the side with more room, its top level with the button's, always fully on the screen
  (`OnScreenButtons::FolderWindowPos`). Not draggable. At most 60% of the screen's height
  (`QuickWindow::kMaxHeightShare`), then it scrolls (mouse wheel and scroll bar). It shows the
  folder's name, then the same as the quick menu window's folders: **`DrawFolderList`** with no
  search, no Favourites and no Recently sent: only macros active here, folders without an active
  macro left out, blocked macros greyed with "(advanced option)" and the reason, sub-folders open
  in place (kept while it's open, all closed at the next opening). Right-clicking a row offers
  Pin to Favourites / Unpin, as in the quick menu. It **closes**: after a send from it (always,
  no setting); on a second click on its button; when another folder button opens its window; on
  a click outside it that isn't on its own button (a click on the button toggles it when
  released); on a map change; when the game loses focus or leaves gameplay; and when its button
  goes (hidden, every button hidden, or its folder can't open any more). No idle timer
  (`OnScreenButtons::Decide`).
- **Input safety** (SEC-071's lesson): a button only acts when the **press also started on it**
  (`ImGui::InvisibleButton` needs that already, and `OnScreenButtons::PressStartedIn` checks it
  again); the folder window's rows go through `PressStartedOnItem` (they're drawn with
  `s_MenuInWindow` set). A left-drag that turns the camera and ends over a button or a row never
  sends. A window drawn unseen (its first `kAppearFrames` frames, while its size settles) has
  `NoInputs`. The windows have no text field and are `NoNav`, never take the keyboard
  (`NoFocusOnAppearing`; buttons also `NoBringToFrontOnFocus`, so they stay behind our other
  windows). A click on a button doesn't reach the game (ImGui has the mouse over it). No message
  is stopped. `Sender`, `SendPlan`, `Hotkeys`, `Placeholders`, `ChatLine`, `PasteRules`,
  `Clipboard` and `TextInput` are unchanged.
- **Saved (additive):** `settings.json` `"screen_buttons"`: a list of `{"id": 16-digit hex,
  "locked", "shown", and once moved "x", "y", "screen_w", "screen_h"}`, and
  `"screen_buttons_shown"` (true when missing). Read: anything but a list is ignored; entries
  that aren't objects, have no valid id or repeat one are skipped; at most 50 kept; a broken place
  is dropped (the button goes back near the middle); `"locked"` false and `"shown"` true unless
  booleans. An older build ignores both keys and shows nothing. `macros.json` doesn't change, and
  exports leave the buttons out (a position is the player's).
- **Rules** in `src/OnScreenButtons.*` (the list and its JSON, the show-all setting, placement,
  `PressStartedIn`, the states, why the folder window closes, `FitLabel`), no Nexus or ImGui,
  tested by `tests/OnScreenButtonsTests.cpp`. `Ui.cpp` draws them: `DrawScreenButtons`,
  `DrawScreenButtonWindow`, `DrawScreenButtonFace`, `DrawFolderWindow`.
- **Frame rate:** nothing while no button is ticked or they're hidden (a count and a boolean).
  Per shown button each frame: a lookup by id in a map rebuilt only when the library (`s_TreeGen`)
  or the list (`List::Gen`) changes (one walk of the tree and the bin then, never per frame), the
  active-here answer from the cache the quick menu uses, one window and one invisible button; the
  cut label is kept until the name or the text size changes. The tooltip is built only while
  hovered. The folder window draws the folder's rows and its open sub-folders only, like the
  quick menu window.
- **Chained macros plug in (built 2026-12-16):** a chain is one more `OnScreenButtons::EKind`, its
  entry in `"screen_buttons"` is the chain's id, and its window is `DrawScreenButtonWindow` as it
  is, with `DrawChainFace` drawing the title row, the main button and the Prev / Next row. See
  "Chained macros", "Sending".

## Button boxes (designed 2026-12-30, built 2026-12-31)

*(Brainstormed with the owner 2026-12-29 and 2026-12-30 from the todo list (section 7, item ll, "one button or container for
many things"), after a player said they had six or seven on-screen buttons.)* A **button box** is a small window on
the screen that holds on-screen buttons as coloured **squares**. It does the work of many buttons in one spot. A
player can have several, for example one for WvW and one for raids.

**Success is:** less clutter, with every click doing what it does today.

**Advanced options: no:** a box only arranges things the player chose to show, and each click still sends at most one
macro. Everything works the same with the Advanced options box off and on.

**Words used here:** a *button box* is this window; a *box* alone is a scheduled macro's or schedule chain's own
window, as in "Scheduled macros". A *normal button* is what "On-screen buttons" describes. An *item* is the macro,
folder, chain, scheduled macro or schedule chain a square stands for.

**Built in three pull requests, released together** (owner, 2026-12-31; the first of the two planned here was split):

| | Holds | State |
|---|---|---|
| 1a | Button boxes, squares, dragging, **Add...**, colours and letters, for macros, folders and chains | built 2026-12-31 |
| 1b | The 298 symbols: the icon font, the symbol list, the credits | built 2026-12-31 |
| after 2 | **Messages and announcements** (338 symbols now) and **Symbol colour** | built 2027-01-01 |
| 2 | Scheduled macros and schedule chains, and the clip | built 2026-12-31 |

**Decided for 1a** (owner, 2026-12-31, with its plan):

1. **The 50 places:** only what "Limits" lists counts. A hidden button's saved entry doesn't any more. When all 50 saved
   entries are in use, the oldest hidden one goes to make room, and only its remembered place is lost.
2. **Moving is free:** a button dragged into a box, a square dragged to another box and one taken out use the place they
   had, so they work with every place taken.
3. **A macro moved into a chain, Scheduled or a schedule chain loses its squares,** and the question before the move says so.
   Deleting an item asks nothing new: its square stays, greyed, and works again after a restore.
4. **A drop counts only on a button box the player can see at the pointer.** With another window in front of it there, it
   doesn't light up or take the drop.
5. **The symbols' private characters** (U+E000 on) are read and kept in a label, also ones this version doesn't know: those
   are drawn as the default label.

**Settled while building 1a:**

- A box that's too tall for the screen gets more columns than chosen (as many as fit), and never more than it has squares.
- A window beside a box that the screen's edge pushes over it gets a new place once the box is let go of.
- A chain window comes to the front once, when its square is clicked. The folder window does too, as it always has.
- A folder window that's open beside another box closes on that click, as on any click outside it, and opens beside this one.
- A square let go of over a locked button box stays where it was.
- **Add...** stays open after a pick, and has **Close** in place of **Cancel**.
- Moving works with more than 50 places taken too (a hand-edited file, or an older version that didn't count squares). Only a
  51st button or a 51st square is refused, and then the square or button stays where it was.
- A drag ends without moving anything when ImGui no longer knows where the mouse is, as it may with another program in front.

**Decided for 1b** (owner, 2026-12-31, with its plan):

1. **The list has files of its own,** `src/BoxSymbols.*` and `src/BoxSymbolTable.cpp`, not `src/ButtonBoxes.*`.
2. **One symbol alone is a symbol, however it got there.** With ♥ typed in the letters box, the next opening of **Change
   look...** shows the box empty and ♥ marked in the list. Nothing extra is saved. Together with letters ("A♥") it's letters.
3. **With a corner mark, the symbol is a little smaller** and sits higher, so the two don't run into each other. Letters stay
   as they are.
4. **While a search is typed,** the **Recent** row isn't shown, and a click on a heading does nothing.
5. **A symbol's number in a macro's name** is never drawn as a symbol: default labels leave private characters out.
6. **The icons are 48 px in Nexus' font texture.** The biggest square needs about 44 at the base text size.

**Settled while building 1b:** a shape from the character picker's font (★) that stands alone is drawn as big as an icon, not as
big as a letter, and **Change look...** has a solid background, since the screen behind it showed between the symbols.

**Measured for 1b** (2026-12-31, in `tools/doc_pictures`, a Release build):

| | Before | With the symbols |
|---|---|---|
| The DLL | 4,594,688 bytes | 4,742,656 bytes (the font is 113,780 of them) |
| Nexus' font texture, text at 100% | 1024 x 2048 | 1024 x 2048 |
| Nexus' font texture, text at 150% | 1024 x 2048 | 2048 x 2048 (8 MB more) |
| The addon's part of a frame, usual and slowest 1% | 0.03 and 0.08 ms, no button box | 0.14 and 0.29 ms, 50 squares with icons; 0.24 and 0.47 ms, **Change look...** open over them with every group unfolded |

**Decided for 2** (owner, 2026-12-31, with its plan):

1. **A square is gold** for a due turn, and for **Ready** once its hours or its start time have begun. **Ready** without hours has its
   normal colour, or it would be gold all day with nothing due.
2. **When a square comes onto the screen with its schedule on** (after a restart, a box dragged in, a hidden button box shown
   again), a gold one has its box open, any other starts tucked away.
3. **A scheduled macro that's moved out of Scheduled loses its squares,** and the question before the move says so. Otherwise a
   square that always opened a box would send at the next click.
4. **The map doesn't dim a schedule's square,** since its box works anywhere (**Force**): dimmed only means off. The same for a
   linked macro while Advanced options are off: the box opens, and its button is greyed.
5. **Go to stage** in the square's menu also opens the box. It's greyed while the schedule is off.
6. **Taking out a schedule that's on** shows its box also with **Hide until due**, until it's due the next time.
7. **A box that opens by itself stays behind our other windows,** as the ordinary ones do. Opened by a click it comes to the front
   once.
8. **Places:** an open box whose item has a square takes none, also when that button box is hidden.

**Settled while building 2:**

- **A scheduled item is kept apart in the code** (`ButtonRef::Timed`, not `Item`), so nothing that sends a button's macro can reach
  one. An item written by hand into `"screen_buttons"` shows "Missing macro", as before.
- **Windows beside a button box keep clear of the other button boxes** on the screen too, 1b's chain and folder windows as well: a
  box that opened by itself could end up under one. They don't avoid ordinary boxes and buttons, or they'd end up far from their
  square.
- **A place is found again when the window's width or the text size turns out different** in its first frames: ImGui starts a new
  window at 20 px.
- **Out by itself without a place of its own** (its button box was hidden or removed): the box stays where it was.
- **Turn them into buttons** puts the boxes of schedules that are on beside where the button box was, clear of the new buttons and of
  each other, also at the edge of the screen.
- **A box with Hide until due shows** when its last shown square is removed, or its button box is removed, until it's due the next
  time, as after taking it out (6 above). Else the schedule would look cancelled. Only hiding the button box leaves it hidden.
- **The gold border** is set off by a dark line inside the square's edge and stays until the turn is answered. The guild channel's
  colour is nearly the same gold.

**Measured for 2** (2026-12-31, in `tools/doc_pictures`, a Release build; the addon's part of a frame, usual and slowest 1%): 0.03
and 0.3 ms with no button box; 0.25 and 0.9 ms with 50 squares in 10 button boxes; 0.29 and 1.1 ms when 10 of them are of a running
schedule.

### Decisions (owner, 2026-12-29 and 2026-12-30)

1. A button dragged into a button box becomes a square with a colour and a character or symbol, both changed by
   right-click.
2. Hovering over a square shows what hovering over the button shows.
3. A click on a chain's square opens the chain's usual window beside the button box. It stays open while the player
   steps through.
4. Scheduled macros and schedule chains go in too. When a turn is due, the item's box **opens by itself** beside the
   button box, and tucks itself away once it's answered.
5. A player can have several button boxes, each with a name.
6. The same item can be in more than one button box.
7. Squares have **game symbols** of their own, sorted by game mode, then an **Other** group. Of the character picker's
   symbols only the simple shapes, arrows and numbers are offered ("Game symbols" below).

Everything below that isn't in this list is Claude's proposal: most of it was shown to the owner in the brainstorm,
the smaller rules are new in this text.

**Not wanted:** a click that sends more than one macro; a schedule cancelled by moving or removing a square; a button
box inside another one.

**Not in this version:** showing a button box only on chosen maps; full-colour pictures or emoji (the addon's fonts
draw one colour only); a player's own picture files (a new untrusted input, and only if someone asks for it).

### Approaches (owner, 2026-12-30: A)

| | Way | For and against |
|---|---|---|
| **A** | **A new kind of window with its own list of squares** | Picked. It fits every decision. The windows that exist (chain, folder list, schedule box) open beside it, and the sending code isn't touched |
| B | Normal buttons snapped together into a group | Dropped: an item has one normal button, so it couldn't be in two groups |
| C | A library folder shown as icons | Dropped: chains and schedules can't be in the same folder as macros, and a macro would need a copy per box |

### The look

```
┌─────────────────────┐   ┌───────────────────────┐
│ ⠿ WvW               │   │ ⠿ [WP ] [ ♥ ] [ ★◢]   │   the name row hidden
│ [WP ] [ ♥ ] [ ★◢]   │   └───────────────────────┘
│ [ ♞◢] [WR◢] [GM◢]   │
│       2:14          │   ◢ = a click opens something; no mark = a click sends
└─────────────────────┘
```

- **The window:** a grip and the name, then the squares in rows. With the name row hidden, the grip is at the left of
  the squares. Locked, the grip is hidden, and the name row stays if it's on. It never takes the keyboard and stays
  behind our other windows, as buttons do.
- **Its settings,** in a small pop-up with live effect (right-click > **Look...**): **Columns** (1 to 10, starts at
  4), **Square size** (28 to 56 px at the base text size, starts at 40, follows the text size setting) and **Show the
  name** (on). When the columns don't fit on the screen, fewer are drawn.
- **A square** is filled with its colour, with its label in black or white, whichever reads better on it, or the one picked
  with **Symbol colour**.
  - **Colour:** the eight folder colours, a custom one ("Custom colours"), or **Default**: a folder's or chain's own colour, else the first line's
    channel colour (a schedule chain: its first stage's).
  - **Label:** 1 to 3 characters, or one symbol from **Change look...**. **Default** is
    made from the name: the first letters of its first two words ("WvW Rally": WR), or the first two characters of a
    single word. It follows a rename. Characters that neither font can draw are left out. With none left, a chosen
    label falls back to the default one, and the default one to a dot. A label too wide for its square is drawn
    smaller.
  - **Symbol colour** (owner, 2027-01-01): **Automatic** (the start value: whichever reads better, black on all eight
    colours), **White**, **Black** or a custom one, for each square. It's also the letters', countdown's and corner mark's colour, so a square
    never mixes the two. White is faint on yellow, green and teal; it's allowed, since the square in the window shows it. A gold
    or greyed square is always **Automatic**: a turn that waits must be easy to see (`ButtonBoxes::LabelColour`). Not behind
    **Advanced options**: a plain choice of looks. Saved as `"symbol_colour"`; a key this version doesn't know is drawn as
    **Automatic** and kept.
- **The corner mark** (a small triangle, bottom right) is on every square whose click opens something. A square
  without it sends at once.
- **Changing them:** right-click > **Change look...** opens a pop-up with the colours, a text box for the letters, and
  the symbols (1b; "The symbol list" below). Each square has its own look, also when its item is in two button boxes.

### Game symbols

*(Owner, 2026-12-30: first a group of 30 to 40, then this longer list in place of the character picker's 350.)* A
square's symbol is only drawn on our window, never sent, so it needn't be one the game's chat can show.

- **338 symbols, one colour:** 157 in nine game groups (**Calls**, **Messages and announcements**, **World vs World**,
  **Player vs Player**, **Player vs Environment**, **Raids**, **Fractals**, **Roleplaying**, **Fighting and elements**), 132 in **Other** (animals,
  creatures, nature, food and drink, things, armour, people and signs), and 49 in **Shapes, arrows and numbers**.
- **Messages and announcements** (owner, 2027-01-01) has four parts with a small heading each: announcements, talking, letters and
  notes, signals and signs. Of its 46 icons 40 are new, and 6 moved there from **Other** with their numbers.
- **The list,** with each icon's name and artist: `docs/reference/button-box-symbols.md`.
- **Shapes, arrows and numbers** come from the character picker's font: ■ □ ▲ △ ▼ ▽ ◀ ▶ ◆ ◇ ● ○, ← ↑ → ↓ ↖ ↗ ↘ ↙ ↺ ↻,
  ★ ☆ ♥ ♡ ♠ ♣ ♦ and ① to ⑳. The picker's other symbols aren't offered, but one pasted into the letters box is drawn.
- **Left out, as in the picker:** political and religious symbols. Nothing is copied from the game's own art.
- **Not for chat:** the icons are a list of their own (`src/BoxSymbols.*`), never in `src/CharTable.cpp`. The character
  picker doesn't show them, and a message or name box treats them as before.

**The icons** are from [game-icons.net](https://game-icons.net), under
[CC BY 3.0](https://creativecommons.org/licenses/by/3.0/).
- **A font of their own,** `resources/fonts/game-icons.ttf` ("Chat Game Icons"), made by `tools/build_icon_font.py` (fontTools) from the
  icons' files at the commit in the list, with the black background left out. They can't go into `symbols.ttf`: the SIL
  Open Font License wants a changed font to stay under that licence as a whole.
- **Numbers:** ImGui's characters are 16 bits here, so each icon gets a place in the private range, U+E000 on. That
  number is saved in `"label"`: it's never changed or used again, and a new icon gets the next free one, whatever its group.
- **Loading:** `src/IconFont.*`, as `SymbolFont` does (`src/EmbeddedFont.*` has what they share), and Nexus gets one text with
  all of them, or a released Nexus leaves them out. Icons are drawn at any square size from one size.
- **Adding one later:** the steps, the tools and where they come from are in `docs/reference/button-box-symbols.md`, "Adding an
  icon".
- **An older or newer version** that lacks a symbol draws the default label and keeps the saved one.

**Credits, in the same pull request as the icons** ("Attribution" in `CLAUDE.md`). The licence asks for the artists'
names, the icons' names, the source, the licence, and that they were changed (here: turned into a font, without their
background). Nothing may suggest that the artists endorse the addon.

| Where | What |
|---|---|
| `THIRD-PARTY-NOTICES.txt`, so also **Licences** in the addon | A section of its own: the ten artists, each with their icons' names, both links, what was changed. `LicencesTests` checks that every artist in the list is there |
| **Change look...** in the addon | Under the symbols: "Icons from game-icons.net". Hovering names the artists and the licence; a click opens the site |
| Wiki, **Button boxes**, the part on picking a symbol | "The icons come from [game-icons.net](https://game-icons.net)", with the artists and the licence |
| Wiki, **Button boxes** and **Home**, "Credits" | The same, next to the fonts' credit on Home |
| README, "Credits" and "License" | The same. "License" says that the icon font isn't under the LGPL |
| `docs/nexus-library-listing.md` and its HTML copy, "Thanks" | One line with the link |

### The symbol list

```
┌──────┐
│  WP  │ Waypoint        the square as it will be
└──────┘
Colour:   [■][■][■][■][■][■][■][■][■] (o)
Symbol colour: (•) Automatic ( ) White ( ) Black (o)
Letters:  [WP ]
Symbol:   [Search                                 ]
┌─────────────────────────────────────────────────┐
│ Recent                                          │
│ [ ][ ][ ]                                       │
│ v Calls                                         │
│ [ ][ ][ ][ ][ ][ ][ ][ ][ ][ ]                  │
│ v World vs World ...                            │
│ > Other                                         │
│ > Shapes, arrows and numbers                    │
└─────────────────────────────────────────────────┘
Icons from game-icons.net
[Default look] [Close]
```

- **One scrolling list,** the game groups first and open, **Other** and **Shapes, arrows and numbers** after them and
  folded. **Messages and announcements** and **Other** have a small heading for each of their parts. Which ones are folded is remembered.
- **Hovering** over a symbol shows its name and previews it on the square. A click picks it, and the window stays open
  to try another. Picking a symbol empties the letters box, and typing letters drops the symbol.
- **Search** matches names in every group, folded or not, and shows what fits under its group's heading. Folding isn't
  changed by it. "No symbol with this name." when nothing fits.
- **Recent:** the last 10 picked, newest first. It isn't there until one was picked, and its order stays while the window
  is open.
- **Default look** puts the colour and the label back to **Default**.
- **Texts:** the headings are in every language. The symbols' names are English only at first, as in the character
  picker, so the search is too.

### What a click does

| Item | Click | Mark |
|---|---|---|
| Macro | Sends it, exactly as its normal button does (`ESendFrom::Button`: every check, refusal, the 1-second guard) | none |
| Folder | Opens the folder window beside the button box; the second click closes it | yes |
| Chain | Opens the chain's window beside the button box; the second click tucks it away | yes |
| Scheduled macro, schedule chain | Opens its box beside the button box, which turns the schedule on when it was off; the second click tucks it away | yes |

- **States** are those of "On-screen buttons" (`StateOf`): dimmed when not active here, greyed when gone, in the bin
  or blocked, with the reason on hover. A chain's window still opens when its step can't be sent here, as Prev and
  Next work then too.
- **The tooltip** is the button's own (`ScreenButtonTooltip`; a chain's or box's as its window has it) with the item's
  full name first. Its last line says what a click does and, while unlocked, that the square can be dragged.
- **Right-click a square:** what its button's or box's menu has that still makes sense (**Start over** for a chain,
  **Go to stage** for a schedule chain, **Open in the library**), then **Change look...**, **Take out of the box** and
  **Remove from the box**. Below them, the button box's own menu.

**Windows opened from a square:**
- They're the windows that exist, without their grip, **Lock** and **Hide until due**: their place follows the button
  box.
- **Where:** beside the button box, on the right when there's room, else on the left, else on the side with more room.
  The top is level with the square's row, or below the windows already open there. When that side is full, the next
  column out. Always fully on the screen.
- **An open window never moves** because another one opens, closes or grows: room is kept for its tallest state. They
  only follow the button box while it's dragged, or stay on the screen when its size changes.
- Several chains and boxes can be open at once. The folder window stays one at a time, and closes as it does today.
- **One window per item.** When its normal button is on the screen, or its window is open beside another button box, a
  click points that one out (its border pulses) and opens nothing.
- **When its square or button box goes:** hidden or removed, a chain's window is tucked away with it, the folder
  window closes, and a schedule's box becomes an ordinary one ("Schedules"). After **Take out of the box** a chain's
  window is its normal one.
- Which chain windows are open isn't saved: after a restart they're tucked away.
- The **Chained macros: previous/next step** keybinds move only chains whose window is open, as now.

### Schedules

An item in Scheduled behaves as if **Hide until due** was on. Its box itself, the turns, the sounds, the send log and
what a click on **Send** does are unchanged.

- **Schedule off** (no open box): the square is dimmed but its corner mark stays bright, since a click still works.
  The tooltip says "Off. A click opens its box, which turns the schedule on." An item that has no schedule set is
  greyed, with the reason.
- **Schedule on:** normal colour. While it waits, the countdown ("2:14", from an hour on "1 h") is under the label,
  from a square size of 36 up; the tooltip always has it. Before its time and at **Ready** there's no countdown.
- **Ready or due** (Ready: only once its hours or start time have begun): the square is gold with a gold border, pulsing for 5
  seconds and then steady until it's answered,
  and the box opens by itself. That is when a box hidden until due shows today: hours begin or a turn comes, not when
  a run ends into **Ready**.
- **It tucks itself away** once the turn was really sent, skipped or missed. A refused or failed send leaves it open.
  A box the player opened by a click tucks itself away after its Start or Send too; **Skip** on a coming turn leaves
  it open.
- **Tucking a due box away** with a click on its square answers nothing: the square stays gold, and the next turn
  opens the box again.
- **Only Cancel (and Cancel all) turns a schedule off.** The square stays, dimmed. The same after a **Once** is over.
- **In two button boxes:** every square turns gold, and the box opens beside the first button box that's shown, in the
  order they were made.
- **When no button box with it is shown,** because it's hidden or removed, the box is an ordinary one again: on the
  screen, in its own place, with its own **Hide until due** setting. So a due turn is never lost behind a hidden
  button box. **Show/hide on-screen buttons** still hides everything, and turns then pass as missed. Its item in the
  Quick Access menu is there while there's a button box, too.
- **Open box**, the quick menu and **New** > **Button** on an item with a shown square open its box beside the button
  box, as a click on the square does.

### Making and filling one

- **New** > **Button box...** opens a small window: a name (1 to 40 characters) with **Create**, and below it the list
  of button boxes, each with **Shown** and **Remove...**. That's also where a hidden one is brought back. A new one
  appears near the middle of the screen, empty, with "Drag a button here, or right-click > Add...".
- **Dragging a button in:** drag a normal button by its grip, or a chain's window or a schedule's box also by its
  title. When the pointer is over a button box, that one lights up and a line shows where the square will go. Letting
  go makes the square, and the normal button goes (its place is kept, as when **Show a button on the screen** is
  unticked). A schedule's box goes on as it was. An item that's already in that button box isn't added twice: its
  square pulses, and the button goes back to where it was.
- **Add...** (right-click a button box) opens the list of **New** > **Button**. A pick adds a square and leaves a
  normal button alone. It never turns a schedule on.
- **Order:** drag a square within its button box, or onto another one, which moves it there.
- **Taking one out:** drag the square off the button box, and it's a normal button where it's let go, or right-click >
  **Take out of the box**, which puts it beside the button box. If it has a normal button already, only the square
  goes. For a schedule that's on, its box is on the screen again; for one that's off, only the square goes, since
  taking it out must not turn it on.
- **Remove from the box** only takes the square away. A schedule that's on goes on, in its own box or in another
  button box.
- **Right-click a button box** (an empty spot, its name or its grip): **Add...**, **Rename...**, **Look...**, **Lock**
  / **Unlock**, **Hide this button box**, **Remove this button box...**.
- **Removing one** asks what happens to its squares: **Turn them into buttons** (each beside the next, near where the
  button box was) or **Take them off the screen**. Schedules that are on go on either way.
- **Locked:** nothing can be dragged in, out or around, and **Add...**, **Take out** and **Remove from the box** are
  greyed. Clicks work as always.
- **Limits:** 10 button boxes. All 50 places (`kMaxButtons`) are shared: shown normal buttons, squares (also hidden
  ones), and open schedule boxes without a square. One more is refused through the error window. Turning a schedule on
  whose item has a square never needs a place of its own.
- **An item that's gone** keeps its square, greyed. One restored from the bin works again. Its right-click menu has
  **Remove from the box**.

### Input safety

- **A click counts only when the press began on the same square** (`PressStartedIn`, SEC-071), and the square still
  stands for the same item at the release.
- **A drag never sends.** While unlocked, a press that moves past ImGui's drag threshold is a drag until it's let go,
  also when it ends on the square it began on. Locked, there are no drags, and a release off the square does nothing.
- **A drag on the game** (turning the camera) that ends over a button box never clicks, drags or opens a menu there
  (`RightClickedHere` for the right button).
- **A box that opens by itself** has `PressGuard`'s half second from the moment it can be seen, so a click meant for
  the game can't land on a **Send** that just appeared. A window drawn unseen takes no clicks.
- Sending goes only through `SendMacro`: `ESendFrom::Button` from a macro's square, and what the chain windows, the
  folder window and `ApplyBoxAct` do today. Opening, tucking away, adding and moving never send.
- `Sender`, `SendPlan`, `Hotkeys`, `Placeholders`, `ChatLine`, `PasteRules`, `Clipboard` and `TextInput` aren't
  touched. No message is stopped. The name and label boxes are ordinary text fields of ours, in pop-ups that only open
  on a click.
- **Not in gameplay:** nothing is drawn, as for the buttons.

### Saved files

- **`settings.json`, additive:** `"button_boxes"`, a list in the order they were made:

  ```json
  {"id": "<16 hex digits>", "name": "WvW", "shown": true, "locked": false, "show_name": true,
   "columns": 4, "square": 40, "x": 1200, "y": 300, "screen_w": 2560, "screen_h": 1440,
   "squares": [{"id": "<16 hex digits>", "label": "WP", "colour": "blue", "symbol_colour": "white"}, {"id": "<16 hex digits>"}]}
  ```

  `label` and `colour` are left out for **Default**. `x` to `screen_h` are written once it was moved, as for a button.
  `"screen_buttons"`, `"scheduled_boxes"` and `"schedule_chain_boxes"` keep their meaning.
- **`"button_box_symbols"`,** additive too: `{"recent": ["★"], "folded": ["other", "shapes"]}`, the last symbols picked
  and the folded groups, by fixed keys. Read as untrusted: at most 10 symbols, only ones in the list, and unknown keys
  are skipped.
- **Reading it (untrusted input):** anything but a list is ignored. Entries that aren't objects, have no valid id or
  repeat one, or come after the 10th are skipped. Squares are read as strictly, and those past the 50 places are
  skipped. A wrong name becomes "Button box", numbers outside their limits go to the start value, and a broken place
  is dropped. A label is cut to 3 characters, without control or invisible ones (the game symbols'
  private numbers are allowed). A colour key this version doesn't know is kept and drawn as **Default**. Nothing read
  from it can open a box, turn a schedule on or send.
- **An older version** ignores the key and keeps it. It shows no buttons for items that are only in a button box, and
  open schedule boxes as ordinary ones.
- `macros.json` doesn't change. Exports, share codes and packs leave button boxes out, as they do buttons.

### Rules for the build

- **`src/BoxSymbols.*`** (no Nexus or ImGui; `tests/BoxSymbolsTests.cpp`): the symbols, the search, the recent ones, the
  folded groups and their JSON.
- **`src/ButtonBoxes.*`** (no Nexus or ImGui; `tests/ButtonBoxesTests.cpp`): the list and its JSON, the limits,
  adding, moving and taking out, the default label, black or white on a colour, the grid (which square or gap a point
  is on), where windows beside a button box go, and which button box shows an item's window. It can't send.
- **`OnScreenButtons`, `ScheduleBoxes`, `ChainSteps`** keep their rules. `ScheduleBoxes::List` learns nothing about
  squares: `Ui.cpp` decides whether and where a box is drawn. The places taken by others (`aOthers`) come in from
  outside, as now.
- **`Ui.cpp`:** `DrawScreenButtonWindow` and `DrawBox` take a place from outside, and leave out the grip then. The
  folder window is told its anchor instead of only a button's id. If `Ui.cpp` has been split by then, this gets a file
  of its own.
- **Frame rate:** nothing while there's no button box (one boolean). Per shown square each frame: the lookup by id in
  the buttons' map (rebuilt only when `s_TreeGen` or a list changes), the active-here answer from the cache, one
  invisible button, and a label kept until the name, look or text size changes. The countdown is rebuilt once a
  second. The tooltip and the pop-ups' lists are built only while they're open, and the symbol
  list again only when the search, a folded group or the text size changes. Saving goes through the writer thread,
  on changes, and for a drag when it ends.
- **Test at least:** the JSON with every wrong field; each limit; an item in two button boxes; adding one that's
  there; every icon in its font under its own number, none of them in the character picker, and a label no font has; every
  way in and out for each kind of item, with the schedule on and off; the default label for one word,
  two words, no letters and other scripts; the grid's edges and gaps; the side and stacking of windows near every screen
  edge; a due turn with the button box shown, hidden and removed, and in two; tucking a due box away and the next
  turn; a failed send.
- **In game:** camera drags over a button box, left and right; a drag that ends on its own square; a due box appearing
  under the pointer; at least two text sizes, a resolution change, and Advanced options off and on.
- **Three pull requests, released together** (owner, 2026-12-31): see the table at the top of this section. All on Opus.
- **When:** after the next release (sharing, ratings and schedule chains), so its audit and checks don't grow.
- **Security:** `"button_boxes"` is a new untrusted input, so the release with it needs the **full audit**.
  `ButtonBoxes` joins the areas in `docs/security-audit.md` and the inputs in `docs/security-review.md`.
- **With them:** a wiki page **Button boxes**, linked from Home and the sidebar in the same order, texts in every
  language, in-game checks, pictures (a button box, **Change look...**, a due schedule beside one) and a clip of
  dragging buttons in, if the owner agrees.

## The New button

Built 2026-12-16 from the todo list (section 7, item f, "One New button in the library", the owner's
request of 2026-12-16). The library's toolbar has one **New** button (a down arrow after the word,
drawn with `ImGui::RenderArrow`: the fonts may not have a "v" glyph) in place of **New folder** and
**New macro**. Advanced options: **no** (owner, 2026-12-16): it's how every player makes things;
nothing in it is rare, surprising or near ArenaNet's macro policy. It works the same with the box
off and on. (**Chained macro** was greyed here until 2026-12-16; it's on since chains' second part.)

- **The menu** (`##new_menu`, a `BeginPopup` like **Import and export**, opened at the library
  window's level), each item with a tooltip:
  - **Macro** and **Folder** do exactly what the old buttons did: the name pop-up
    (`OpenNamePopup`, `ENameMode::NewMacro` / `NewFolder`) for the folder `InsertFolder` gives
    (the selected folder, the selected macro's folder, or the top level). A folder that can't
    nest deeper is refused through the error window, as before ("Clicked New > Folder with "%s"
    selected"). The picks are acted on after the menu's `EndPopup`, so the name pop-up and the
    picker open at the library window's ID level, never from inside the menu.
  - **Button** opens the picker (below).
  - **Chained macro** (2026-12-16, chains' second part): opens the name pop-up ("New chain name:",
    default "New chain") for the folder of chains that's selected (or the one holding the selected
    chain or chain macro), else the top of Chains; the new chain is selected afterwards. A folder of
    chains at level 6 is refused through the error window ("Clicked New > Chained macro with "%s"
    selected"). See "Chained macros", "Sending". It was greyed before.
- **The picker** (`##button_picker`, a pop-up; since 2026-12-16 it also lists **Chains** after the
  library: see "Chained macros", "Sending"): "Put a button on the screen for:", a search box
  (focused when it opens: `FocusNextBox`, below), and a list of the library's folders and macros in the library's
  order, every folder open, indented by level, folders in their colour; the trash bin is left
  out (it isn't in the tree). The search uses the library's rules (`Search::Run` with the shared
  fold cache: name, line text, whisper recipient, hotkey, note; a match shows the folders above
  it, a matched folder shows what's inside it), matches are highlighted. An item whose **Show a
  button on the screen** box is ticked says "(has a button)". **Cancel**, Escape or a click
  outside closes it. While every button is hidden (the "Show/hide on-screen buttons" switch), a
  grey line says picking one shows them again.
- **The keyboard in a pop-up's box** (`FocusNextBox`, 2026-12-26; the name pop-up and the picker): Dear
  ImGui only measures a pop-up in its first frame, with no room for the box yet, and drops a
  `SetKeyboardFocusHere` made then. The name pop-up lost it at its first opening after a load, the picker
  at every one (a plain pop-up is measured again each time). So it's asked each frame until the box has the
  keyboard, for 5 frames at most, and only while the pop-up is drawn: it never takes the keyboard back
  later, or while the pop-up is closed.
- **A pick** (`ButtonPicker::Decide`), applied after the list is drawn:
  - no button yet: ticks its box through `SetScreenButton`, the box's own code (the same default
    place, `OnScreenButtons::DefaultPos`, or the place an unticked entry kept; the 50-button
    limit refused through the error window; every button shown again);
  - it has a button, but every button is hidden: shows them again (`SetScreenButtonsShown`);
    never a second button, since there's one per macro or folder;
  - it has a shown button: nothing more.
  Either way the library then selects it and opens its folders (`s_OpenInLibraryId`, applied
  before the library draws, as a button's **Open in the library**), so its ticked box is in the
  details pane. The picker closes.
- **Rules** in `src/ButtonPicker.*` (`Build`: the rows for a search; `Decide`), no Nexus or ImGui,
  tested by `tests/ButtonPickerTests.cpp`. The rows are copies (id, name, folder, level, match,
  colour key), never pointers into the library.
- **Saved files:** no change (the box's `"screen_buttons"` entry, as ticking it in the library).
- **Frame rate:** one button per frame. The menu draws only while open. The picker's rows are
  built when it opens, when the search text, the library (`s_TreeGen`) or the language changes,
  and every `kCacheRefreshSec`: one search and one walk then, never per frame; it draws with
  `ImGuiListClipper`, and per drawn row looks up "has a button" in the button list (at most 50
  entries). The rows are let go when it closes.

## Chained macros

The library side was built 2026-12-16 (PR 1 of 2) from the todo list (section 7, item g, "Chained macros:
one button that steps through a list"); the sending side (the step, the on-screen chain window,
the quick menu's Chains entry, **New** > **Chained macro** and the example chain) was built the
same day (PR 2 of 2, below, "Sending"). A **chain** is a named, ordered list
of macros: one button sends the current macro and **Next** moves on. **Advanced options: no**
(owner, 2026-12-04 and 2026-12-16): each click sends one macro the player started, nothing sends
by itself, and leading a meta train isn't a rare need. Everything here works the same with the
box off and on (a chain's macros follow the same rules as any macro: a linked one is blocked
while the box is off).

**Decisions (owner, 2026-12-16, the five points left open on 2026-12-04):**
1. **Depth:** the **Chains** node counts like the library's top (it isn't a level); the folders
   inside it and the chain itself share the 6 levels (a chain is a folder-type node: a chain at
   the top of Chains is level 1, in five folders level 6).
2. **Moving:** drag a macro onto or into a chain, or right-click it > **Move to chain...** /
   **Copy to chain...**. Going into a chain removes its hotkey and cooldown (and its favourite
   mark, pin, on-screen button and, since 2026-12-22, **Send one line at random**) after a confirmation that says so; coming out gives nothing
   back. Right-click a library folder > **Make a chain from this folder** makes a *copy* as a new
   chain at the top of Chains; the folder isn't touched.
3. **Trash:** a deleted chain goes to the bin with its macros, and restoring it brings it back
   whole. A macro deleted from a chain is restored into its chain at its old place, or at the end
   if that place is gone; if the chain is gone, the pop-up offers **Recreate the chain** (by name,
   with the folders it was in) or **Put it at the library's top level**. If the current macro is
   deleted, the step moves to the next one (the new last one if it was the last), and restoring a
   chain brings back its saved step (built, "Sending").
4. **Search, favourites, Recently sent:** the library's search finds chain macros, shown under
   Chains. The quick menu's search shows chains by name; a click sends the current macro (built, "Sending").
   Favourites and pinning aren't offered on chains, their folders or their macros. **Recently
   sent** shows a chain's macro as "Chain name: macro", and a click sends it without moving the
   chain (built: chain macros sent from the library land there). (Changed 2027-01-01: "Favourite chains and scheduled macros".)
5. **A chain whose macros are all inactive here:** the quick menu hides it, and its window is
   dimmed (both built, "Sending").
6. Not behind Advanced options (above). The chain packs repository isn't part of this.
7. Unchanged from 2026-12-04: only Next moves the chain; it stops on the last; the step is kept
   across maps and restarts; no hotkeys in chains; the tooltip shows the lines and "you are here"
   (built, "Sending"; Prev, Next and Start over changed on 2026-12-16, below).

**In the library (built):**
- **The Chains node** is drawn just above the Trash bin, always (even empty, so its right-click
  menu can make the first chain), in its own light blue, as "Chains (N)" with N chains. It isn't
  a library folder: it can't be renamed, moved, deleted or dragged, and its open state is saved
  apart from the folders' ("The headings' open state"; open by default). Its right-click menu: **New chain**, **New folder for chains**, **Sort
  contents A-Z**, **Expand/Collapse all inside**. Selecting it shows what chains are, with **New
  chain** and **New folder for chains**. The empty space's menu below the tree has **New chain**
  too. **New ▾ > Chained macro** was greyed in PR 1 and is on since PR 2 ("Sending");
  **New ▾ > Macro** and **Folder** go into the selected chain or folder of chains when one
  (or a chain's macro) is selected.
- **Inside it:** folders (to group chains), chains inside those or at its top, and each chain's
  macros in order. A chain is shown as "Name  (chain, N)" in its folder colour (chains can have
  one), dimmed like a folder when its filter is off here. A chain holds only macros; a folder in
  Chains holds only chains and folders; a macro in Chains is always in a chain. Chains and
  folders share their siblings' names (both are folder-type nodes).
- **Order:** drag a chain's macros, or **Move up** / **Move down** (they stop at the chain's ends:
  a macro never steps out of its chain). **Sort contents A-Z** isn't offered on a chain (its order
  is the sending order); the toolbar's and the empty space's **Sort A-Z** sort the folders of
  chains but never inside a chain. While the library is sorted A-Z ("Library order"), the Chains
  node's folders and chains are kept in order; a chain's macros never are.
- **A chain's details:** its macros numbered in order, its colour and filter (game modes and
  maps, like a folder's), its **Note** (below), and **New macro inside**. A folder of chains: its level, the chains in
  it, colour and filter, **New folder inside** and **New chain inside**. No favourite or on-screen
  button box on either. (A chain has both now: the button since 2026-12-16, the favourite since 2027-01-01.)
- **A chain's macro** has the ordinary editor (lines, filters, note, Raw text and link file with
  Advanced options on) but **no Hotkey and favourite section, no cooldown row and no Send one line
  at random box**: a grey line says why. **Send now** and **Preview** work as for any macro and never move
  the chain. **Duplicate** puts the copy right below it in the chain.
- **Moving across:** a library macro dragged onto a chain (or before/after a chain's macro), or
  moved with **Move to chain...** (the Move to window listing only the Chains tree), loses its
  hotkey, cooldown, favourite mark, pin, on-screen button (the button's entry is hidden, never
  removed) and **Send one line at random**. When it has any of those, a drag asks first: "Move it into the chain?" lists what goes
  and says moving it out later doesn't bring it back, and points at **Copy to chain...**; the Move
  to window shows the same lines above its **Move** button, which is the confirmation. A chain's
  macro can be dragged or moved back into the library (it comes as it is). **Copy to chain...**
  (library macros and chain macros) puts a copy at the end of the picked chain: a new id, the
  lines, filter, note, colour and unknown fields; no hotkey, cooldown, favourite, link file or
  random-line choice (the window says so when the macro has it ticked); a taken name gets " (2)" and the info line says so. Folders never cross:
  a library folder can't be moved into Chains (the error says to use **Make a chain from this
  folder**), and a folder of chains can't be moved into the library. **Move to...** on a chain or
  a folder of chains lists only the Chains tree.
- **Make a chain from this folder** (library folders): a new chain at the top of Chains named
  after the folder (" (2)" if taken), with the folder's own filter and colour, and a copy of every
  macro inside it and its folders, depth first in the library's order (`Tree::MakeChainFromFolder`).
  A sub-folder's filter is folded into the copies' own (`ReachBelow`), so each copy is active
  where it was. The copies are made as by **Copy to chain...**. An empty folder makes an empty chain.
- **A chain's note** (built 2026-12-22, owner's request of 2026-12-19): the same folding **Note**
  section as a macro's (`DrawNoteSection`, one shared open/closed setting), under the filter: what
  the chain is for, its schedule. The same rules (`Tree::CleanNote`: 10 lines, 1000 bytes, never
  sent). Shown in grey at the top of the chain tooltip, for the current step only (the chain
  window's title row and main button, the quick menu's row): **Prev**, **Next** and **Start over**
  show another step and stay short. Found by the library's search and the **New** > **Button**
  picker's ("(found in its note)" in the tree); the quick menu's search still goes by the chain's
  name only. Exported with the chain and imported as it is, also when it replaces one: **Note where
  it came from** adds its line to the macros' notes only, so the chain tooltip doesn't say it twice.
  Only chains have one, not folders of chains. **Advanced options: no** (owner): never sent, and
  useful to anyone who writes a chain. Saved as `"chain_note"`, not `"note"`: the builds with chains
  but without this (up to 2026.12.17.1920) know `"note"` as a macro's field and would drop it from a
  chain when they save; a name they don't know is kept. **Additive.**
- **No random line in a chain** (built 2026-12-22, owner's request of 2026-12-19): a chain is sent
  step by step as written, so a step always sends every line. `StripForChain` clears `RandomLine`
  on every way in (a move, an import, a file being read) and `ChainCopy` doesn't take it along; as
  a second guard `SendMacro` asks `SendsRandomLine`, which is never true in Chains. A step that had
  it from before now sends all its lines (said in the changelog). No new field: **additive**.
  Advanced options: doesn't apply (it only takes an option away).
- **Delete** a chain (to the bin, or for good with the bin off, which says its macros go too).
  The bin shows a chain as "Name (chain, N inside)" and a chain's macro as "Name  (from a chain)".
- **Import into this folder...** isn't offered on Chains items, and the import's target list only
  has library folders.

**Model and saved format (`MacroTree`, tested by `tests/ChainTests.cpp`):**
- A chain is a folder-type `Node` with `Node::Chain` set (`IsChain()`); it only lives in the
  Chains tree, `Tree::Chains()`, a second tree next to `Root()` whose top node has the fixed id
  `MacroTree::kChainsNodeId` ("CHAINS01"; never kept from a file, never handed out). `Find`
  covers both trees, so selection, Recently sent, the chat wait and the send log work for chain
  macros unchanged; `InChains`, `ChainOf` and `StripForChain` are free functions. Hotkeys, the
  quick menu, favourites and the on-screen buttons walk `Root()` only, so a chain's macros never
  reach them (favourites walk all four trees since 2027-01-01, and take whole chains only); the quick menu, the button picker and the on-screen windows have their own entry
  for chains (PR 2, "Sending").
- **`macros.json`:** a top-level `"chains"` object, `{"children": [...], "trash": [...]}`, written
  only while there's a chain, a folder of chains or a chain item in the bin. A chain is
  `"type": "chain"` with a folder's fields (`id`, `name`, `colour`, `expanded`, `game_modes`,
  `map_ids`, `children`) and `chain_note` (since 2026-12-22, only when there is one); its macros are
  ordinary macros without `hotkey`, `cooldown_sec`, `favourite` and `random_line`. A chain item in the bin is saved in `"chains"."trash"` (same fields as `"trash"`),
  so an older build never meets `"type": "chain"` in its own bin; both lists are merged newest
  first when read. **Format 2** (owner, 2026-12-16, below): the file is written as
  `"format": 2` while it has chains, else as format 1. Sample: `tests/samples/macros_format2.json`.
- **Reading it (untrusted input):** a `"chain"` outside `"chains"`, a chain inside a chain, a
  folder inside a chain and a macro in Chains that isn't in a chain are skipped with a warning; a
  macro in a chain loses a hotkey, cooldown or favourite it carries (one warning) and, without a
  warning, a `random_line` (builds before 2026-12-22 wrote it); a chain's note is cleaned and cut like a
  macro's; duplicate
  names get " (2)" as in the library; ids are made unique across both trees and the bin. The
  usual limits apply (names, lines, depth, the `Extra` limits on unknown fields).
- **An older build** (2026.12.13.2018 and before) keeps `"chains"` as an unknown top-level field
  only while it's within the `Extra` limits (8 levels deep, 256 values): a chain at the top of
  Chains is 8 deep, so a few short chains fit, but a folder of chains (10 deep) or more than about
  20 macros don't, and it would drop the whole section and save over it. So (owner, 2026-12-16,
  of three options: this, accepting the loss, or a `chains.json` of their own) **a library with
  chains is saved as format 2** (`kFormatWithChains`; 3 with scheduled macros), and one without as format 1
  (`kFormatWithoutChains`; `Tree::Format`, `HasChains`: chains, folders of chains or a chain
  item in the bin). An older build opens a format 2 file **read-only** (sending works, edits
  aren't saved) and never saves over it, so nothing is lost; deleting every chain and emptying
  them from the bin makes it format 1 again. Format 2 needs no upgrade step: it's format 1 plus
  `"chains"`, and a format 1 file with `"chains"` (saved by `main` before this) reads the same.
  The one-time `macros.json.v<N>.bak` is made only when the format written is newer than the
  one read (`Storage`'s `WriteLibrary`), so a format 1 library saved again as format 1 gets none.
  **Exports** follow the same rule: format 2 only when they hold chains (`Exchange::ExportJson`);
  an older build imports such an export's library part with its "saved by a newer version"
  warning and leaves the chains out.
- **Exports** carry chains and folders of chains in a top-level `"chains": {"children": [...]}` (a chain's macro
  exported on its own goes as an ordinary macro). **Imports** read them through the import
  preview, which lists them under a **Chains** heading: they always go to the top of Chains,
  whatever library folder is picked; a chain is never merged into an existing one (a taken name
  is renamed, " (2)"), and a macro imported into a chain loses its hotkey and cooldown. "A whole
  library" wraps the chains in a folder of the same name at the top of Chains, renamed with the
  library's folder. **Duplicate**, the Blish HUD import and the Chat Shorts import make no
  chains. Undo import covers chains (the whole library is restored).
- **Search** (`Search::Run` with a second root): the library's search covers the Chains tree; the
  Chains node shows (and opens) when something below it matches. The fold cache is warmed for
  both trees.

**Frame rate:** the Chains node's count is cached on `s_TreeGen` (rebuilt at least every
`kCacheRefreshSec`); the tree draws chains like folders (rows out of view only reserve their
height). "Only active here" and the dimming use the same `s_TreeGen`/map cache, filled for both
trees. The Move to window's rows are cached as before (also keyed on its mode). No new per-frame
walk of the library.

### Sending (built 2026-12-16, PR 2 of 2)

*(Rules in `src/ChainSteps.*`, no Nexus or ImGui dependency, tested by
`tests/ChainStepsTests.cpp`; `Ui.cpp` draws it: `DrawScreenButtonWindow` with `DrawChainFace`,
the quick menu's Chains rows, the library's step marks.)* Advanced options: **no**, as above.
Everything works the same with the box off and on.

**Owner's decisions of 2026-12-16 for this part:**
- **Buttons:** labelled **Prev** and **Next** (not arrows or titles). Each is greyed when there's
  no step that way (Prev on the first, Next on the last). Hovering one shows the macro it would
  move to, with its contents, like hovering a macro in the quick menu.
- **Start over** sits beside **Next**, but only on the last step (and only for a chain of 2 or more
  steps); it's also in the window's right-click menu and in the chain's details.
- **No compact mode for now** (arrows without titles): added to the todo list (section 3, "A compact
  chain window").
- **Prev and Next don't skip inactive steps:** a step that isn't set for this map is still a step.
  A commander sets the step before arriving, so they work while the current step can't be sent here.
- **Enter never sends a chain from the quick menu's search** (too easy to hit Enter out of habit
  at the end of a search): only a click does. The search matches a chain's **name only**.
- **The example chain** is part of the starter library (below, and "Starter library").

**The step** (`ChainSteps`; the saved position):
- `settings.json` `"chain_positions"`: an object, key = the chain's id (16-digit hex), value =
  `{"macro": 16-digit hex id, "step": index from 0}`. **Additive**: an older build ignores it. At
  most 2000 entries; a bad entry is skipped. No entry: step 1. **The macro id wins**, so a reorder
  keeps the place; the index is what's used when the macro is gone.
- Kept across maps and restarts. **Only Prev, Next, Start over and Make this the current step move
  it.** A send never does: not the main button, the quick menu, Send now, Preview or Recently sent.
- **The current macro deleted or moved out of the chain:** the step goes to the macro now in its
  place (the next one), or to the new last one if it was the last. Checked once after every library
  change (`SyncChainPositions`).
- **A chain in the trash bin** keeps its entry, so restoring it brings its step back. An entry is
  dropped only for a chain deleted for good (in neither the library nor the bin) during this
  session: a library that couldn't be read never loses the steps.

**In the library:**
- **The tree:** the current step's row ends with "(current step)".
- **A chain's details:** the numbered macro list with "(current step)" after the current one;
  under it **Start over** (greyed on step 1; tooltip "Goes back to the chain's first macro.
  Nothing is sent.") and a grey "Step 2/4"; then the **Show a button on the screen** box (tooltip:
  what the window does, that the grip on its left drags it and the right-click menu), then the
  colour and the filter as before.
- **A chain's macro:** the editor's header has **Make this the current step** beside **Send now**
  and **Preview** (faded when it already is; its tooltip says nothing is sent), and the same item
  is in the macro's right-click menu in the tree (ticked and greyed when it's current).
- **New ▾ > Chained macro** is on: a name pop-up ("New chain name:", default "New chain"); the chain
  goes into the selected folder of chains (or the folder that holds the selected chain or chain
  macro), else at the top of Chains, and is selected; its on-screen box isn't ticked. A folder of
  chains at level 6 is refused through the error window ("Clicked New > Chained macro with "%s"
  selected").
- **New ▾ > Button** picker: after the library's items, a light blue **Chains** heading, then the
  folders of chains (faded, not pickable: they only group) and the chains ("(chain)" after the
  name). Picking a chain ticks its box, so its window appears. The search finds a chain by its name
  or its macros' text (the library's rules); a chain's macros aren't listed.

**The on-screen chain window:** turned on by the chain's **Show a button on the screen** box or
**New** > **Button**. A chain is one more `OnScreenButtons::EKind` in `"screen_buttons"` (its entry
is the chain's id), and its window is `DrawScreenButtonWindow` with `DrawChainFace`: the same rules
as a button's window (the dotted grip on the left drags it while unlocked, placement relative to
the screen size, hidden on loading screens, character select and cutscenes, the "Show/hide
on-screen buttons" keybind and the Quick Access menu's Hide/Show hide it, near the middle the first
time, counted in the limit of 50).
```
 ⋮ Example: Battle in Tarir  2/6      title row: the chain's name (cut to fit) and the step counter
 ┃     Pylons: split up       ┃       the main button across the window, its label centred (bar in its
 [< Prev]              [Next >]       first line's channel colour); on the last step: [< Prev] [Start over] [Next >]
```
**Keys and the title row (owner, 2026-12-17, after testing PR 257):**
- **A little space between the name and the counter:** `font * 0.75` (it follows the text size),
  in place of the item spacing.
- **The title row drags the window** while it's unlocked, as the grip does (the grip stays, so the
  window looks like the other on-screen buttons). It's an invisible button over the row, up to
  the window's right edge, with the name and counter drawn under it: it's active only when the
  press began on it (SEC-071's rule), so a camera drag that ends over it moves nothing; a click
  alone does nothing (the drag starts past ImGui's drag threshold, from where the press began, so
  a click never changes the saved place). The main button's tooltip says "Drag the grip on its left or its title to
  move it." Locked, the title row doesn't drag.
- **Keybinds for Prev and Next:** two Nexus InputBinds, **Chained macros: previous step**
  (`KB_CHATMSG_CHAIN_PREV`) and **Chained macros: next step** (`KB_CHATMSG_CHAIN_NEXT`), registered
  with `"(null)"` (no default key), deregistered in `AddonUnload`; the handler only sets an atomic,
  and the render thread applies it (`Ui::ChainKey`, in `DrawScreenButtons`). Nexus' API v6 has no
  sections for an addon's keybinds, so the names start alike. They do exactly what **< Prev** and
  **Next >** do (one step, nothing sent; nothing on the first or the last step; no Start over key).
  **Which chain** (owner's choice of two: this, or a pair of keybinds per chain, rejected because
  Nexus would keep a deleted chain's binds and the list would grow): the chain window **last used**
  (its main button, Prev, Next or Start over clicked, dragged, or turned on by its box or **New** >
  **Button**), else the only chain window shown, else none: with several windows and none used,
  a press moves nothing (`ChainSteps::KeyTarget`, tested). Only a chain whose window is on the
  screen now (not hidden by its box, the show/hide keybind, loading screens, character select or
  cutscenes; not in the trash bin; not in its first unseen frames), and never while the game's chat
  box is open (MumbleLink's `IsTextboxFocused`: a key typed into a message moves nothing).
  Remembered for the session only (nothing saved). With two or
  more chain windows shown, the target's name is underlined in the Chains node's light blue, and
  its title tooltip says "The Prev and Next keybinds move this chain." The 2026-12-04 decision "no
  hotkeys in chains" still holds: a chain's macros have no hotkey, and these keys never send.
  Advanced options: **no** (they only move the step, like the buttons; no default key).

**Layout (owner, 2026-12-17, after testing PR 255):** the title row is drawn in the normal text
colour (`ImGuiCol_Text`), not the disabled grey, so it reads on dark and light themes and under
Pie UI's. The main button spans the window with its label centred. **< Prev** sits at the bottom
left and **Next >** at the bottom right; on the last step **Start over** sits between them,
centred but never over either (`OnScreenButtons::ChainLayout`, tested), so a quick second click on
Next can't hit it. The width fits the widest of the title row (grip, name and the counter at its
widest), the chain's longest step label (cut at the usual label limit) and the bottom row with
Start over's room, so it stays the same while the chain steps and Prev and Next never move. The
widest step and counter are cached per window (`ButtonWin`, keyed on `s_TreeGen` and the text
size, rebuilt at least every `kCacheRefreshSec`). Not behind Advanced options: only the layout
changed.
- **Main button:** sends the current step's macro through `SendMacro` (every check, refusal,
  "Wait until I've finished typing in chat", the 1-second guard, one macro at a time, the send
  log). It **never moves the chain**: to send the next step, click Next first. **Dimmed** (does
  nothing) when the current macro isn't set for this map or game mode (the chain's filter adds to
  the macro's), **greyed** when Advanced options block it, faded while a macro is sending. An empty
  chain shows "No macros yet". Its tooltip: "Chain: <name>", the chain's note (grey), "Step 2 of 6: <macro name>", the reason
  when it can't send, the macro's note (grey) and every line with its channel (up to 30), then the chain's titles (up to 20 around the
  current one, "..." when there are more) numbered, the current one marked "(you are here)", then
  "Click to send this step. It stays on this step: Next moves on." and "Drag the grip on its left
  to move it. Right-click for more." (locked: "Right-click for more.").
- **Prev:** one step back; greyed on the first (tooltip "This is the chain's first step."). Hover:
  the previous step's macro with its lines (a note if it isn't set for this map or is blocked), the
  titles, "Click to go back to this step. Nothing is sent."
- **Next:** one step on; greyed on the last (tooltip "This is the chain's last step: Start over
  goes back to the first."). Hover: the next step's macro and lines, the titles, "Click to move on
  to this step. Nothing is sent."
- **Start over:** only on the last step; back to step 1. Hover: step 1's macro, "Click to go back
  to the first step. Nothing is sent."
- **The title row's tooltip** is the current step's, with "The chain's name and its step.
  Right-click for Start over." (with "The Prev and Next keybinds move this chain." when it's the
  keys' chain and another chain window is shown). Dragging it moves the window (above).
- **Right-click** anywhere on the window (title, main button, Prev, Next, grip): **Start over**
  (greyed on step 1), **Lock** / **Unlock**, **Hide this button**, **Open in the library**.
- **A chain in the trash bin:** its window is greyed ("It's in the trash bin: restore it to use
  this button."); one deleted for good is greyed as missing; **Hide this button** removes it.
- **Send log and Recently sent:** a send from the window is logged "On-screen button", and the log
  names every chain macro "Chain name: macro", from anywhere. Recently sent shows "Chain: macro";
  a click there sends it without moving the chain. (Changed 2027-01-01: "Favourite chains and scheduled macros".)

**The quick menu** (the hotkey window and the Quick Access right-click menu): after the library's
folders, a light blue **Chains** row (opens in place in the window, a sub-menu in the Quick Access
menu), with folders of chains and the chains inside. Only chains with a macro active here are
listed (a chain whose every macro is inactive here is hidden, and so are a folder of chains with
none and the **Chains** row). A chain's row reads "Meta formups: 2/4 Formup: Tangled Depths" (chain
name: counter, current macro) in the current macro's first channel colour. **A click sends the
current step** (never moving the chain) and the window closes as after any send. When the current
step isn't set for this map (other steps are) or is blocked, the row is faded and does nothing.
A right-click pins it (since 2027-01-01). Hover: the chain tooltip (the chain's note, step, the macro's lines, the
titles with "(you are here)") and "Click to send this step. It doesn't move the chain: use its
on-screen window's Next." Prev and Next aren't in the menu.
- **Search:** finds chains by **name only** (case and accents ignored), active here; they're listed
  under a "Chains" heading after the matching macros (up to 30). **Enter never sends a chain** and
  the arrow keys skip them: only a click sends. Enter still sends the highlighted ordinary macro.

**The example chain** ("Starter library"): added at the first run and by **Add the example macros**
(`Examples::AddChain`), see below.

**Input safety:** every button of the window acts only when the **press also started on it**
(SEC-071's rule, `OnScreenButtons::PressStartedIn`): a camera drag that ends over Prev, Next, the
main button or Start over does nothing, and a right-click menu also needs the press there. Prev,
Next and Start over never send; the main button, the quick menu's rows and nothing else send,
always through `SendMacro`. `Sender`, `SendPlan`, `Hotkeys`, `Placeholders`, `ChatLine`,
`PasteRules`, `Clipboard` and `TextInput` are unchanged; no key or message is stopped; the windows
never take the keyboard.

**Saved files:** additive. (The Prev and Next keybinds and the title drag save nothing new: the
keys are Nexus', in its `InputBinds.json`, and a dragged window's place is the button entry's.)
`settings.json` gets `"chain_positions"`; `macros.json` has no new field
(an example chain makes a new player's library format 2, which is how chains are saved anyway: an
older build would open it read-only); exports are unchanged (the step is the player's, never
exported).

**Frame rate:** nothing while no chain is shown or listed. Per shown chain window and frame: the
button lookup (cached on `s_TreeGen` and the button list), the current step from a per-chain id
list cached on `s_TreeGen`, one window and up to four buttons; labels are cut once until the name
or the text size changes; tooltips are built only while hovered. The quick menu's Chains row uses
the active-here cache (`s_TreeGen` and the map); its name search is cached on the query, the map
and `s_TreeGen` (refreshed every `kCacheRefreshSec`). `SyncChainPositions` runs once per library
change (one walk of the Chains tree and the bin), never per frame.

## Scheduled macros

*(Designed with the owner 2026-12-23, from the todo list (section 7, item x, then "Reminder box for a macro",
first added 2026-11-24 as "Scheduled and repeating macros"). **Built 2026-12-24** in two PRs, the
library side (PR #331) and the boxes: "As built" at the end says what each settled.)*

A **scheduled macro** has times. When one comes, a small box on the screen offers a big **Send**
button, and the player clicks it. **Nothing is ever sent without a click**: ArenaNet's macro policy
(read again 2026-12-23) asks that a macro needs the user's input before it repeats, and our policy
page promises that nothing is sent on a timer. The addon only reminds.

For whom: a guild rally at 7:15 pm, a squad advert every 15 minutes between 7:30 and 10:00 pm.

**Advanced options: no** (owner, 2026-12-23, replacing the yes of 2026-11-25, which was about
macros that send by themselves). Everything works the same with the box off and on.

**Words used here:** a *turn* is one time the macro is due. A *run* is the turns from **Start** to
the last one: one evening's, for a schedule with hours. A box is *open* from the moment the player
opens it until it's cancelled or closes itself, also while it's hidden.

### Decisions (owner, 2026-12-23)

1. Scheduled macros live in their own section of the library, **Scheduled**, like **Chains**.
2. **Opening the box turns the schedule on; Cancel turns it off** and closes the box, for every day.
   Opening only opens it, wherever it's opened from: it never sends.
3. **Start sends the macro** and is turn 1. The editor's Schedule section, the button's tooltip and
   the wiki page say so.
4. With hours, **Start** is greyed until they begin, and each day needs its own click on Start.
5. Set times are the player's local time; each is for **Once**, **Every day** or **chosen days**.
6. Each scheduled macro has its own box, independent of the others.
7. While it waits the box is small; when it's due it grows, its border pulses, and a sound can be
   turned on (off by default). **Hide until due** hides it while it waits.
8. An unanswered turn is replaced by the next one and counts as missed. With no next one it stays
   for 30 minutes.
9. On a map the filters don't allow, the box still works, with a note: **Force Start**, **Force Send**.
10. **Skip** drops one turn. Before Start it means "not today".
11. A due box behaves the same in combat.
12. Sends, skips, cancels and missed turns are in the send log.
13. "Send one line at random" is allowed (unlike in chains). No hotkeys.
14. Exports and share codes carry the schedule. An import never opens or starts anything.
15. An older build opens the library read-only while there are scheduled macros, as for chains.
16. **Cancel all** on the Scheduled section, after a question.
17. Chains can't be scheduled in this version. (Since 2026-12-28 there's a design for events made of stages:
    "Schedule chains".)

**Not chosen:** sending by itself (the policy); a reminder set on ordinary library macros (its
own section keeps older builds and the library's rules simple, and the owner wanted it like
chains); a Start that sends nothing (a schedule with hours would lose its first turn); keeping
scheduled macros in a file of their own (backups, exports and the trash bin would need a second path).

### The schedule

Two kinds, chosen in the macro's **Schedule** section:

- **At a set time:** a time (7:15 pm) and its days.
- **Every X minutes or hours:** 1 minute to 24 hours, whole minutes (the game suppresses messages
  sent too often). Optional, and they can be combined (whichever ends first):
  - **Only between** two times, with days. The end may be earlier than the start (10 pm to 1 am):
    such a run belongs to the day it began. The same time twice is refused.
  - **At most N times** (1 to 99) in a run. Turn 1 is Start's send; skipped and missed turns count.

One schedule per macro (Duplicate it for a second one). A new scheduled macro starts as "every 15
minutes". Times are shown in Windows' 12 or 24 hour form.

**When the turns are:**
- **With hours:** on the marks counted from the start time (7:30, 7:45, 8:00 ... and 10:00 itself).
  Start can be clicked at any time within the hours. After it, a mark less than half an interval
  away is left out: Start at 7:44 is followed by 8:00, not 7:45.
- **Without hours:** counted from the click on Start (7:34, 7:49 ...).
- A late answer never shifts the next turn.

### The box

```
Opened 7:13              7:30                     After Start              7:45
┌────────────────────┐   ┌────────────────────┐   ┌────────────────────┐   ┌────────────────────┐
│ Guild rally        │   │ Guild rally        │   │ Guild rally        │   │ Guild rally        │
│ Starts 7:30 pm,    │   │ Until 10:00 pm,    │   │ next in 14:58      │   │ due 7:45 pm        │
│ every 15 min       │   │ every 15 min       │   │ [Skip]    [Cancel] │   │ ┌────────────────┐ │
│ ┌────────────────┐ │   │ ┌────────────────┐ │   └────────────────────┘   │ │      SEND      │ │
│ │ Start (greyed) │ │   │ │     START      │ │                            │ └────────────────┘ │
│ └────────────────┘ │   │ └────────────────┘ │                            │ [Skip]    [Cancel] │
│ [Skip]    [Cancel] │   │ [Skip]    [Cancel] │                            └────────────────────┘
└────────────────────┘   └────────────────────┘
```

(An every-day schedule. For Once, **Skip** isn't there before Start.) **Opening it** within the hours
gives **Ready** at once; after the hours or the set time, the next day the schedule allows ("Starts
tomorrow 7:30 pm"). Once means the first such time after opening. With **At most N times** the title row also shows the turn ("3/10"). The states and what leads out
of each:

| State | Shown | Goes to |
|---|---|---|
| **Before its time** (hours or a set time) | "Starts 7:30 pm, every 15 min" with a greyed **Start**, or "At 7:15 pm" with a greyed **Send**; "tomorrow" or the day's name when it isn't today | **Ready** when the hours begin; **Due** at the set time |
| **Ready** (hours, or no hours at all) | **Start** | **Waiting** once Start's send went out; at the end of the hours: one missed entry, then the run is over |
| **Waiting** | the small box, "next in 14:58" | **Due** at the next turn |
| **Due** | **Send** | **Waiting**, or the run is over, once it was sent or skipped; missed when the next turn comes (**Due** again, for that one) or, with no next turn, after 30 minutes |

**When a run is over:** every day or chosen days: **Before its time**, for the next day. Once: the
box closes itself. No hours: **Ready**, with "Done: 10 of 10".

- **A turn is only used up when the macro was really sent.** Refused, ignored (another macro was
  being sent), failed part-way or dropped while waiting for chat: the box stays as it was (**Ready**
  or **Due**) and can be clicked again. While it's being sent, or held by "Wait until I've
  finished typing in chat", its buttons are faded and no turn is counted as missed.
- **Skip:** on **Due**, that turn; on **Waiting**, the coming one; before Start, today's (the box
  goes to the next day). Not shown where there's nothing to skip to: before Start for Once, and
  without hours.
- **Cancel:** closes the box and turns the schedule off.
- **Force:** when the macro isn't active here (its own and its folders' filters), the box says "Not
  set for this map" and the button reads **Force Start** or **Force Send**. It overrides the filter
  only: every other check still applies. The label follows the map.
- **Blocked** (a linked macro while Advanced options are off): the button is greyed with the reason
  on hover. Turns pass as missed.
- **Moving and locking**, the grip and the title that drag it, staying on the screen, the text size
  and Pie UI's colours: as for a chain's window. First opened near the middle.
- **Right-click:** **Hide until due** (ticked or not), **Lock** / **Unlock**, **Open in the library**.
- **Tooltip** of the main button: the macro's note and lines as for an on-screen button, what a
  click does ("Click to start: this sends the first message."), and the schedule in words.
- **Attention:** when the box becomes **Ready** or **Due** (not when it's just been opened) its
  border pulses for 5 seconds. **Play a sound when a scheduled macro is due** (General tab, off by
  default) plays a sound; each macro can have its own ("Sounds for scheduled macros" below).
- **Not in gameplay** (loading, character select, cutscenes): not drawn; the time goes on, and a
  due box is there when the player is back. "Show/hide on-screen buttons" hides these boxes too,
  and turns then pass as missed; opening a box shows them all again.
- **Limit:** open boxes count toward the 50 on-screen buttons.

**After the game or the addon restarts:** open boxes with a set time or hours are open again. A run
that had begun goes on with its count, without a new Start. Turns that passed while the game was
closed are skipped without an entry; a **Once** whose time passed is closed with one missed entry.
A box without hours comes back as **Ready**.

**While it's open:** an edited line, name or note counts at once. A changed schedule ends the run (one
cancelled entry if it had begun), and the box starts again with the new times. Deleting the macro, or
moving it out of Scheduled, closes the box; restoring it from the bin doesn't open it.

### In the library

- **The Scheduled node** sits between **Chains** and the trash bin, always drawn, with a colour of its
  own and "Scheduled (N)". Like the Chains node it can't be renamed, moved, deleted or dragged. Its
  menu: **New scheduled macro**, **New folder**, **Sort contents A-Z**, **Expand/Collapse all
  inside**, **Cancel all** (greyed when no box is open; asks first; one log entry per box).
- **Inside it:** folders and macros, both allowed at its top, with the library's 6 folder levels, sibling
  names, filters, folder colours and A-Z order. A macro's row ends with its schedule ("7:30 pm to
  10:00 pm, every 15 min").
- **Making one:** **New** > **Scheduled macro** (into the selected folder of Scheduled, else its top);
  right-click a macro > **Move to Scheduled...** / **Copy to Scheduled...**; or dragging it there. Moving one
  in takes away its hotkey, cooldown and on-screen button (until 2027-01-01 also its favourite mark and pin), after the question
  chains ask; copying leaves the original alone. Moving one out drops its schedule, after a question
  (into a chain, also its random-line choice). Folders don't cross, as for chains.
- **Its editor:** the ordinary one with a **Schedule** section first and no hotkey, favourite or
  cooldown rows. The section has the kind, times, days and count, one line saying the whole schedule in words, and
  "Start sends the first message, then each turn waits for your click. Nothing is sent by itself."
  The header has **Open box** beside **Send now** and **Preview**. The tree's right-click menu had it too, until
  **Show a button on the screen** took its place (2026-12-28; "On-screen buttons").
- **Send now**, Preview and Recently sent work as for any macro and never touch the schedule: that's
  how to send one early.
- **Search** finds scheduled macros like others. **Duplicate** copies the schedule; its box is closed.

### Quick menu and the New > Button list

- **Scheduled**, below **Chains**: folders and macros, all of them, also those not set for this map.
  A row shows its schedule, or its state while open ("next in 4:12"). **A click only opens the box**
  and closes the menu; on an open one it makes the box pulse and shows it if it was hidden until due.
- The menu's search finds them by name, under a "Scheduled" heading. As for chains, Enter and the
  arrow keys skip them.
- **New** > **Button** lists them after the chains; picking one opens its box.
- Hotkeys and on-screen buttons never list them. Favourites do since 2027-01-01 ("Favourite chains and scheduled macros").

### Send log

A send from the box is logged like any other, started by "Scheduled box" ("Scheduled box, Start" for
the first). New results: **Skipped**, **Missed** and **Cancelled**, each with the turn's time or the
reason. The same macro's missed turns in a row count up in one entry, so a forgotten box can't push the rest out.

### Saved files

- **`macros.json`: breaking, format 3**, written only while there's something in Scheduled or its part
  of the bin (else 2 with chains, 1 without: `Tree::Format`). An older build could drop the
  section and save over it; with format 3 it opens the library read-only instead, and loses nothing.
  No upgrade step: format 3 is format 2 plus `"scheduled"`. Sample: `tests/samples/macros_format3.json`.
- A top-level `"scheduled"` object, `{"children": [...], "trash": [...]}`, like `"chains"`. Its macros
  are ordinary ones without `hotkey`, `cooldown_sec` and `favourite`, plus:

  ```json
  "schedule": {"kind": "every", "every_min": 15, "times": 10,
               "from": "19:30", "to": "22:00", "days": "daily"}
  "schedule": {"kind": "at", "at": "19:15", "days": ["mon", "thu"]}
  ```

  `days` is `"once"`, `"daily"` or a list of `mon` to `sun`. `times`, and `from` + `to` + `days`, are
  left out when not used. Times are local, 24-hour, with no time zone.
- **Reading it (untrusted input):** strict `HH:MM`; numbers outside their limits, half a pair of hours,
  or an empty or unknown day list make the schedule **not set**, with a warning: the macro is kept, and
  its box can't be opened until the schedule is set. An unknown `kind` (a newer version's) is kept as
  written, like an unknown channel, and can't be opened either. Unknown fields inside `schedule` are kept
  (`Extra`). A `schedule` outside Scheduled and a chain inside it are dropped with a warning.
- **Exports and share codes** carry `"scheduled"` (format 3 then) with the schedule. The preview lists
  them under a **Scheduled** heading, each with its schedule and "your local time"; they go to the top
  of Scheduled, never merged, a taken name gets " (2)". "A whole library" wraps them in a folder, as chains.
- **`settings.json`, additive** (2026-12-29): `"scheduled_box_places"`: where each box was last left, an object of a macro's
  id (16 hex digits) -> `x`, `y`, `screen_w`, `screen_h`. A box that opens again, after **Cancel**, its last turn or a restart,
  opens there; only its place is kept, not **Lock** or **Hide until due**. Only a box that was dragged has one
  (`SetPlace`): a free place picked for it (`SetFirstPlace`) is kept only while it's open, or it could open on top of a box
  that took that place meanwhile. An open box's place (below) doesn't say which it was, so one dragged in an older build is
  remembered from its next drag. At most 500 (`kMaxPlaces`): past
  that the first one goes. A macro deleted for good leaves its entry behind, so restoring a backup brings
  the place back too (ids are random 64-bit numbers, so no other macro takes it). Never exported.
- **`settings.json`, additive:** `"scheduled_boxes"`: per open box its id, place, locked, hide until
  due, the day it's for, and for a run that has begun its turn count. (Not in `"screen_buttons"`:
  an older build would draw a "missing" button for each.) `"scheduled_sound"` (bool). Never exported.
- `docs/macros.schema.json`, `SavedFields` and the schema samples get the new section.

### Rules for the build

- **`src/Schedule.*`** (no Nexus or ImGui; `tests/ScheduleTests.cpp`): the schedule and its JSON, its
  words, the turns, the states and what each action does, and `"scheduled_boxes"`. The time and the
  local-time conversion come in from outside, so tests can set any date. Test at least: midnight,
  both clock changes, Start just before a mark, a late answer, the last turn's 30 minutes, a failed
  send, a restart within a run and after a Once has passed, and the PC's clock set back.
- **Clock:** turns with hours or a set time are worked out as moments from the PC's local time, and
  again when the clock jumps or the time zone changes. A time that doesn't exist on the day
  the clocks go forward moves on by an hour; one that comes twice counts once. Without hours: a steady clock, which
  the PC's clock doesn't affect.
- **The tree:** a third one, `Tree::Scheduled()`, its top node with a fixed id that is never handed out or
  kept from a file, as `kChainsNodeId`. `Find` covers it. Every place that treats Chains specially has to be
  looked at (`InChains`, `Chains()`: `MacroTree`, `Exchange`, `ButtonPicker`, `LibraryOrder`,
  `SetupCheck`, `Advanced`, `Ui.cpp`).
- **Sending:** only through `SendMacro`, with a source of its own (`ESendFrom`, `SendLog::EFrom`,
  `ChatWait::ESource`) that follows an on-screen button's rules: ignored while another macro is
  sending or waiting, and within a second of its last send. `SendMacro` returning true only means it
  was started or held: the turn is used up when the sender reports it done.
- **Input safety:** SEC-071's rule for every button (the press must start on it). Since a box changes by
  itself, a press also counts only when its buttons haven't changed or moved for 0.5 seconds, so a click meant for the
  game or for Skip can't land on a Send that just appeared. The boxes never take the keyboard and stop no
  message. `Sender`, `SendPlan`, `Hotkeys`, `Placeholders`, `ChatLine`, `PasteRules`, `Clipboard` and
  `TextInput` are unchanged.
- **Frame rate:** nothing while no box is open. Each open box's state is checked once a second (and on a
  click or a library change), its texts are rebuilt only when they change, and the countdown once a second. No
  walk of the library per frame: ids are looked up as for on-screen buttons. Settings are saved on
  events, never per tick.

### Building it

Both built 2026-12-24.

1. **PR 1, the library side:** the tree, format 3, the schema, the Schedule section, moving and copying, the trash
   bin, search, order, import, export and share codes. **Open box** isn't there yet, so no
   release between the two PRs.
2. **PR 2, the boxes:** the turns and states, the boxes, the quick menu, **New** > **Button**, the send
   log, **Cancel all** and the sound.

With them: a wiki page **Scheduled macros** (with examples: the starter library gets none, as it would
make every new library format 3), and changes to the wiki's ArenaNet's policies page (a box reminds,
only a click sends), Advanced options (scheduled lines are no longer planned behind the box), Send log,
quick menu, import and share code pages; `docs/security-review.md`; in-game checks and screenshots. The
new section is an untrusted input, so the release that has it needs the full audit.

**Later ideas** (`docs/todo.md`, section 6): a Snooze choice, schedules in UTC, event presets, and macros
that repeat by themselves. A sound per macro and the player's own sound files are designed in "Sounds for
scheduled macros", below, and events made of stages in "Schedule chains".

### As built: the library side (2026-12-24)

What the build settled beyond the design above. The wiki pages and the changelog entry come with PR 2
(owner, 2026-12-24).

- **The tree** (`MacroTree`): `Tree::Scheduled()`, top node id `kScheduledNodeId`. `SectionOf(node)`
  says which of the three trees a node is in (`ESection`), `Tree::Top(section)` gives its top node, and
  `FitSection` fits a macro to where it lands (move, drag, restore, import; reading a file and copying
  drop the same with `StripForScheduled`), so nothing in Scheduled can have a hotkey or cooldown
  (a macro's favourite mark and pin stay since 2027-01-01), and nothing outside it a schedule. `CopyToScheduled` keeps a schedule the macro
  already has. The on-screen button goes in `Ui.cpp`, as for chains.
- **The editor's Schedule section** (owner's pick of the drawn look, 2026-12-24): times are **typed**
  (`Schedule::ParseTyped`: "7:30 pm", "7pm", "19:30", "19.30", "19h30", "1930"; a lone "7" is refused,
  since it could be either half of the day). A time that can't be read is red, with a line saying which
  one stays; nothing is saved until it can be. The 12 or 24 hour form is read from Windows once, at load.
- **A schedule is always whole:** `from`, `to` and `days` come together or the schedule is not set. A
  macro in Scheduled without a `schedule` is "not set" silently; one that can't be read gives a warning.
  An unknown kind's name must be 1 to 32 of `a-z`, `0-9`, `_`, `-`.
- **Changing the kind in the editor loses nothing** until the game closes: every value stays in
  memory, and only the ones the kind uses are saved.
- **Moving out asks** only when there's a schedule to lose, and moving in only when something else is.
  **Move to Scheduled...** starts with the top of Scheduled picked and shows the losses above its button.
- **Import:** a folder of scheduled macros can be skipped or replaced but never merged (Merge isn't
  offered, nor for chains any more, where it did the same as Keep both). One exported scheduled macro
  is under `"scheduled"` too, so it keeps its schedule.
- **The trash bin:** a scheduled item is marked "(scheduled)", and one put back at the top goes to the top of
  Scheduled. It counts for format 3 until the bin is emptied, since its schedule is in the file.
- **Recently sent** can hold a scheduled or a chain's macro; neither can be pinned from there. (Changed 2027-01-01: "Favourite chains and scheduled macros".)
- **Frame rate:** the tree is searched, sorted and counted with the other two, by the same caches
  (keyed on `s_TreeGen`); the row's schedule text is only built for rows that are drawn.
### As built: the boxes (2026-12-24)

What the second PR settled beyond the design above.

- **Where it is:** the turns, runs, states, `"scheduled_boxes"`, the texts and the press rule are in a module of
  their own, `src/ScheduleBoxes.*` (`List`, `PressGuard`; no Nexus, ImGui or windows.h), so `Schedule.*` stays
  the schedule itself. `Ui.cpp` draws the boxes (`DrawBox`), checks them once a second (`StepBoxes`)
  and does what was clicked after drawing (`ApplyBoxAct`). **`ApplyBoxAct` is the only place that starts a send
  from a box**, and only for a click; the module itself can't send.
- **The look (owner, 2026-12-24, from drawn examples):** a due box has a gold border, pulsing for 5
  seconds and then steady until it's answered, and a taller **Send** filled gold with dark text; the thin bar in its first
  line's channel colour stays. A box that isn't due has a plain border and a button in the theme's
  colour. Name and turn count on top, then one line saying when, "Not set for this map" in yellow under
  it, the button, **Skip** at the left and **Cancel** at the right. A waiting box has no big button and
  doesn't show the map line.
- **A click** needs all of: the press began on the button (SEC-071); the box's buttons (`BoxLook`: state,
  turn, day, Force, blocked, being sent), place and size were the same for 0.5 s before the press and still are
  at the release (`PressGuard`); and nothing moved on in the last second (the clock is looked at again
  first, and a click meant for what's gone does nothing). The half second counts from when the box can be seen.
- **Used up only when sent:** `SendStarted` marks the box busy, `PollSender` reports the end
  (`SendEnded`), and `StepBoxes` frees a busy box whose send ended without a report (a held macro that was dropped or
  refused): the turn stays. A schedule edited meanwhile makes that send count for nothing. A click held while chat
  is open is dropped ("You cancelled it.") when its box is closed (**Cancel all...**) or its schedule
  changes before chat closes (`TickChatWait`, `s_ChatWaitBox`).
- **Width:** a box stays as wide as its widest text so far, so its buttons don't move from state to state; a
  line longer than 240 px (at the default text size) wraps. It grows downwards from its top left corner. Its first place
  is near the middle where no other box is, then it's kept.
- **The turn count** is the turn the box is on: Due that turn, Waiting the coming one, before Start 1.
- **Pulse and sound** come when hours begin or a turn is due, not on opening nor when a run ends into
  **Ready**, and wait until the box can be seen (a loading screen, hidden boxes). The sound is played on the
  writer thread.
- **Hide until due:** opening a hidden box (**Open box**, the quick menu) shows it until it next becomes ready
  or due; after that it hides again by itself.
- **After a restart:** turns that passed while the game was closed aren't in the count toward "at most N
  times". A Once that had begun and whose hours passed also gives the one missed entry.
- **Clocks:** marks are local times, so on the day the clocks go back a mark that comes twice counts
  once, and hours whose start is skipped keep their length. The PC's clock set back by 5 seconds or more
  makes an unanswered turn wait for its moment again; answered turns stay answered. After several
  missed days (the PC asleep) each run gives one missed entry. **Skip** before Start goes at most 366 days ahead.
- **Send log:** missed turns count up in that macro's newest entry, wherever it is in the list, so two boxes
  can't push the rest out by turns.
- **Quick menu:** rows of scheduled macros without a schedule are greyed, ones not set for this map faded (a click still opens
  the box), and open ones have a tick.
- **`"scheduled_boxes"`:** `[{"id": "<16 hex digits>", "locked": bool, "hide_until_due": bool, "x", "y",
  "screen_w", "screen_h", "day": "YYYY-MM-DD", "turns": 3}]`; `turns` only once Start was sent. Read
  strictly: at most 50, ids of macros in Scheduled with a schedule, each once; a wrong field is as if it
  weren't there; nothing read from it can start a run or send.

## Sounds for scheduled macros (designed 2026-12-26, built 2026-12-27)

**This is one piece of work: todo 3h and 3i are built together, at the same time (owner, 2026-12-26).** They
are the entries "A sound checkbox per scheduled macro" (then 3h) and "Custom sound choices for the per-macro sound"
(then 3i), now `docs/todo.md`, section 7, items z and aa; both point here. When work on either starts, start from this design and do
both. **Built (2026-12-27):** PR 1, the choice (#370, #371), and PR 2, the player's own files (the `sounds` folder).
The plan for both is `docs/superpowers/plans/2026-12-27-scheduled-sounds.md`.

**Why:** today one setting covers every scheduled macro, and it plays one sound. The owner looked for
the sound on the macro and didn't find it there. With a sound per macro, a player can tell by ear
which macro is due, and keep the others quiet.

**Goals:** a sound choice on each macro; one default for all in General; real choices without
downloading anything; the player's own files.
**Not goals:** sounds shipped in the DLL; MP3 or other formats; sounds anywhere but the scheduled
macros' boxes; a sound that repeats until it's answered.
**Would make it a failure:** a frame lost to a sound; a shared macro that makes the PC open a path or an
address; a sound picked on a macro that then doesn't play and doesn't say why.

### Decisions (owner, 2026-12-26)

1. Todo 3h and 3i are built together, at the same time: two PRs, one right after the other, for the same
   release.
2. The setting in General becomes **the default**. A macro's own choice wins over it.
3. General also has the **default sound**. A macro whose box is ticked starts on it; a sound picked on
   the macro stays with that macro.
4. No sounds are shipped in the DLL. The choices are Windows' own sounds and the player's files.
5. The player's files are **WAV only**, within the limits below.
6. The wiki links sites with sounds that are WAV and public domain (CC0), and only those.
7. The sounds ship in the same release as **Get packs** (owner, 2026-12-27). That release's full audit runs
   once, after both sounds PRs are merged.

### Approaches

| Question | Considered | Picked |
|---|---|---|
| What General's setting means | The default; a master switch; removed | **The default.** A master switch is off for most players, so a sound picked on a macro wouldn't play until they also found it. Removing it means setting every macro by hand |
| Where the sounds come from | Windows' own and the player's files; open-source sounds in the DLL | **Windows' own and the player's files.** No licences, no bigger download. More can be added later without changing anything saved |
| How they're played | `MessageBeep`; `PlaySound`; `waveOut` on a thread of our own | **`waveOut`** (Claude's call). `MessageBeep` can't play a file. `PlaySound` has one sound for the whole game process, so another addon's would cut ours off and ours theirs. `waveOut` is ours alone, and can be stopped for certain before the addon unloads |

### What the player sees

```
Settings > General > Scheduled macros
  [x] Play a sound when a scheduled macro is due  (?)
      Default sound  [ Chimes                 v ] [Play]
      Volume         [-----------|----] 70%

A macro's Schedule section, below the schedule in words
  [x] Play a sound when it's due  [ Default (Chimes)  v ] [Play]   as in General
  [x] Play a sound when it's due  [ Tada              v ] [Play]   [Use General's]
```

**A macro is in one of three states:**

| State | Its box | Its sound | Beside it |
|---|---|---|---|
| **As in General** (every macro until it's touched, and every new one) | General's tick | General's | a grey "as in General" |
| **On** | ticked | **Default** (General's sound, also when that changes later) or one of its own | **Use General's** |
| **Off** | not ticked | none | **Use General's** |

- Ticking or unticking the box, or picking a sound, makes the choice the macro's own. **Use
  General's** gives it back. Picking **Default** only makes the *sound* follow General again.
- The macro's list is greyed while its box isn't ticked. General's list and slider never are: a macro
  with its own tick uses them also when General's box is off.
- Unticking keeps the picked sound in memory until the game closes, as the other schedule fields do.
- The row is only there once the macro has a schedule. **Duplicate** and copying within Scheduled keep
  its choice; moving it out of Scheduled drops it with the schedule.
- **Play** plays the chosen sound at the set volume and reads **Stop** while it plays. At volume 0 it's
  greyed, with the reason on hover.
- **Volume** goes from 0 to 100% and starts at 100%. It counts for every sound. At 0 nothing plays: that's
  how to silence everything at once. The help text says so.

**The list**, the same in both places (a macro's starts with **Default (...)**):

1. **Windows' default sound** (the one set in Windows)
2. **Windows' sounds**, from `C:\Windows\Media`:

   | Name | File | Seconds |
   |---|---|---|
   | Chimes | `chimes.wav` | 1.2 |
   | Ding | `ding.wav` | 0.4 |
   | Tada | `tada.wav` | 1.6 |
   | Notify | `notify.wav` | 1.3 |
   | Calendar | `Windows Notify Calendar.wav` | 2.0 |
   | Message | `Windows Notify Messaging.wav` | 1.9 |
   | Alarm | `Alarm01.wav` | 5.6 |
   | Ring | `Ring06.wav` | 3.5 |

   One that isn't on this PC (Linux, for example) isn't listed.
3. **Your sounds:** the files in the `sounds` folder, A to Z. One that can't be used is greyed, with the
   reason on hover.
4. **Open sounds folder**, which makes the folder if it isn't there.

A chosen sound that's missing or can't be used stays chosen and is shown in yellow: "horn.wav (not
found)", "horn.wav (can't be used)". The tooltip gives the reason and says that Windows' default sound plays instead.

### When a sound plays

- As now: once, when the box becomes ready or due and can be seen, together with the pulse. Not on
  opening it. It also plays while the game is in the background.
- **One at a time.** A box that becomes due within a second of another's sound adds none (the first
  box in the list is heard). Later than that, the new sound replaces one that's still playing.
- **A sound that can't be played** (not found, not usable, a newer version's) is replaced by Windows'
  default sound, with one line in the log for each sound and game session.
- **Windows' default sound** is the file set for it in Windows, read from the registry and
  played like the others, so the volume counts. If that can't be read, `MessageBeep` plays it at
  Windows' loudness, as today. When the player has turned that sound off in Windows, nothing plays.
- **Changed for players:** the sound now belongs to the game in Windows' volume mixer, not to "System
  Sounds". The game's own volume sliders still don't change it, but muting the game in the mixer does. The help text,
  the wiki and the changelog say so.

### As built (PR 1, 2026-12-27)

What the design left open, decided with the plan (approved by the owner, 2026-12-27) or while building:

- **A pack's update keeps the player's sound.** It's compared on its own (`PackUpdate::Row::TakeSound`): the pack's new
  sound goes in only when the player hadn't picked another, and new times never replace the player's sound. A pack
  where only the sound changed is an update too. An open box isn't started again for it.
- **`pack_check`** refuses a newer version's id as well as `file:`.
- **Play** on a macro is greyed with its list while the box isn't ticked, and unticking it ends a sound it was playing. **Use General's** also forgets the picked sound;
  unticking keeps it until the game closes.
- **The volume** counts from the next sound on, and is saved when the slider is let go. It can't be typed.
- **The import preview** says "no sound" for a macro that's off, and nothing for one that's as in General.
- **A sound is over** at the latest 2 seconds after its length, whatever the sound device says.
- **Windows' default sound** is only read from a file on a drive of this PC. For anything else in the registry `MessageBeep`
  plays it; a network drive too, also through a link, since one that's gone could keep the unload waiting.
- **The WAV reader** stops after 1,000 chunks and calls the file damaged.
- **The settings' names** are in `Sound` now (`kOnSetting` was `ScheduleBoxes::kSoundSetting`); the keys are the same.

### As built (PR 2, 2026-12-27)

- **The folder** isn't made when the addon loads, only by **Open sounds folder**: the writer thread makes it, and the next frame
  opens it. `SoundPlayer` gets its path from outside (`SetFolder`).
- **Looking a name up:** as it's written first, then without regard to case, by the rules of Windows' file names (`LCMapStringEx`), so
  `É.wav` is `é.wav` but never `e.wav`. The folder is listed again for each sound that's played, and the path that's opened is made
  from the listed file's own name. A file beyond the first 200 isn't found either; the list then says that it isn't complete.
- **Left out of the list:** folders, links (also refused when a file is opened, should one take its place), other endings, and names with
  a control character. At most 20,000 entries of the folder are looked at. The `sounds` folder itself may be a link: only the
  player can make it one.
- **A to Z** as in the library: accents ignored, and "Bell 2" before "Bell 10".
- **Reading the list gives way** to a new sound and to **Stop**, and is done again after it. Unloading ends it between two files.
- **The rows' texts** are made when another list arrives, or the language or text size changes, and only the rows in view are drawn.
  The list is as wide as its longest name, up to a limit; pointing at a cut name shows all of it.
- **The list is read again** when a dropdown or the Import window opens, and after **Play** on a sound that's missing or can't be used.

### A sounds folder on a network drive (todo 1j, SEC-087; designed and built 2026-12-28)

**Why:** unloading or updating the addon joins the sound thread. A Windows file call on a network drive that stopped answering
keeps that thread waiting, and the game looks frozen meanwhile. **Goal:** the sound thread never waits for a network drive.
**Not a goal:** the rest of the addon's files. With the whole game on a drive that died, saving the macros can wait too. Making the folder
with **Open sounds folder** also stays as it is (the writer thread, and only on a click).

**Measured** (outside the game, Windows 11, 2026-12-28):

| | Left alone | With `CancelSynchronousIo` |
|---|---|---|
| A server that can't be reached when the call starts | 21 s (`FindFirstFileExW`, `CreateFileW`) | ended within a few ms |
| A connection that worked and then died | about 61 s, or not over after 65 s (`CreateFileW`, `CloseHandle`, `FindClose`) | no better, also with 60 cancelling threads |

`CancelSynchronousIo` can also hang itself: in 93 of 3,305 rounds where it came while the thread went from one file call to
the next, and for 61 s on the connection that died.

**Approaches:**

| | For | Against |
|---|---|---|
| **A. Don't use a `sounds` folder on a network drive (picked by the owner, 2026-12-28)** | The thread never touches the network, so there's nothing to wait for or to cancel. | A player with the game or that folder on a network drive loses their own sounds. |
| B. Cancel the waiting call | Nobody loses anything. | Helps only when the server is gone from the start, and the cancel can hang. |
| Let the thread outlive the unload | | The DLL goes away under it. Ruled out. |

**How it works:**

- **Is it on the network?** `SoundPlayer::OnNetwork(path)`, asked on the sound thread each time before the folder is listed. It only looks at
  what's on this PC: a path that starts with `\\` counts as network by its text (asking Windows about one takes 21 s too); a letter that stands for a folder
  (`subst`) is followed like a link (`QueryDosDeviceW`; `GetDriveTypeW` would wait for the server behind it); any other letter is asked
  with `GetDriveTypeW`; then each folder of the path is looked at in turn, and a link is followed by reading where it leads, which starts
  the check again from there. More than 32 links, or a link that can't be read, counts as network. A folder that
  can't be read doesn't: Windows lets a program pass through it. `\\?\C:\` is `C:\`.
- **Windows' default sound** goes through the same check, so a link to the network is caught there too.
- **What the player sees:** a new reason, `EProblem::Network`: "The sounds folder is on a network drive. The addon only plays your own sounds from a
  drive of this PC." A macro or General with such a sound shows "horn.wav (can't be used)" with that reason, and Windows' default sound plays
  instead. The import preview says "not on this PC", as for a missing file. The Nexus log says it once.
- **Stopping sooner:** `s_Stop` (and a sound that's been replaced) is looked at for each entry while the folder is listed, before a file
  is opened, and before Windows' default sound is tried instead. A stopped sound isn't logged as one that can't be played.
- **`Shutdown` stays as it is:** it sets `s_Stop` and joins. The thread is never detached or ended by force.

**Limits:** `Ui.cpp` doesn't change, so a list on a network drive still says "No WAV files in the sounds folder yet". A USB drive
that's slow to answer holds up the unload for the one call it's in.

**Saved files:** no change. A saved `file:` name is kept and plays again once the folder is on this PC. **Advanced option:** no (it fixes a
wait and adds no setting).

**Tests** (`tests/SoundPlayerTests.cpp`, `tests/SoundTests.cpp`): a folder on a server that can't be reached, given as a path and through a link: the list
arrives within two seconds and `Shutdown` returns within one (it failed before the fix); the forms of a path; links to links, junctions and one that goes round in circles; a letter from `subst`; a folder that can't be read; a link to a
folder of this PC still works; a sound that's stopped while its file is looked for. In the game: L5 (a server that doesn't answer) and AV30 (one that does), both through a link.
Not tested: a mapped drive letter in the unit tests (the kind Windows gives for one was checked by hand), the stop between two entries of a long folder, and a real NAS that dies while it's in use.

### The player's own files

| | Limit |
|---|---|
| Format | `.wav`, uncompressed (PCM), 16 or 24 bit, mono or stereo |
| Sample rate | 8,000 to 96,000 Hz |
| Length | 10 seconds |
| Size | 6 MB (10 seconds at the highest quality fits) |
| Where | `<addon folder>\sounds\`, not its subfolders; at most 200 files are listed |

Bitrate isn't a limit of its own: for WAV it follows from the others. A file outside the limits is
refused with the reason ("It's 14 seconds long. The limit is 10."), never cut.

The reasons, each its own text: not a WAV file; compressed or a bit depth we don't play; more than two
channels; the sample rate; too long; too big; empty or damaged; the name is too long; it can't be opened.

### Saved files

**Additive**, both PRs; `MacroTree::kFormatVersion` stays. The released version (2026.12.26.0130) keeps
a schedule's fields it doesn't know and writes them back.

- **`macros.json`, exports and share codes:** one more field in `schedule`, for both kinds, left out
  for "as in General":

  ```json
  "sound": "off"                "sound": "chimes"
  "sound": "default"            "sound": "file:horn.wav"
  ```

  `default` is General's sound. `windows` is Windows' default sound. The eight are `chimes`, `ding`, `tada`,
  `notify`, `calendar`, `message`, `alarm` and `ring`. These ids never change.
- **Reading it (untrusted input):**
  - An unknown id of 1 to 32 of `a-z`, `0-9`, `_`, `-` is a newer version's: kept as written, shown as
    "from a newer version", played as Windows' default sound.
  - `file:` needs a plain file name: valid UTF-8, at most 120 bytes, ending in `.wav`, without control
    characters or any of `\ / : * ? " < > |`.
  - Anything else is dropped with a warning, **and only the sound**: the schedule stays. (Every other
    wrong field makes the schedule "not set", so this one needs its own check.)
  - PR 1 already reads and keeps `file:` names. It can't play them yet, so it shows them as not found.
- **`settings.json`:** `"scheduled_sound"` (bool) keeps its name and meaning. New: `"scheduled_sound_name"`
  (an id or `file:` name as above, never `off` or `default`; `windows` when missing or wrong) and
  `"scheduled_sound_volume"` (0 to 100; 100 when missing or wrong). Never exported.
- **After the update nothing changes by itself:** General's tick stays, its sound is Windows' default,
  and every macro is "as in General".
- **Sharing:** a macro's own choice goes along, and for a file its **name**, never the file. The import
  preview shows a macro's own sound beside its schedule ("sound: Chimes"), and "not on this PC" for a file that isn't
  there. The wiki says that the file's name is shared.
- **Packs** (`tools/pack_check/`): the ids are fine; a `file:` sound is refused, since nobody else has it.

### Rules for the build

- **A name from a macro never becomes a path.** The `sounds` folder is listed first, and a `file:` name
  is only looked up in that list (upper and lower case alike). So no saved or shared text can open a
  file elsewhere, a network address or a device. Only ordinary files count, no links or folders.
- **`src/Sound.*`** (no Nexus, ImGui or windows.h; `tests/SoundTests.cpp`): the ids and their names,
  the three states, reading and writing `"sound"`, which sound plays for a macro (`Resolve`), the
  one-second rule, the WAV reader and the volume. The reader takes bytes and gives 16-bit samples or a
  reason. It checks every size against the bytes there are, before using it.
  - Accepted: `RIFF`/`WAVE`; `fmt ` with tag 1, or the extensible form with the PCM subtype; a frame size that
    matches channels and bits (the byte rate isn't used); the first `data` chunk; other chunks skipped, before and after it. A `data`
    size past the end of the file counts up to the end (some programs write it that way).
  - The volume is squared (50% is a quarter of the samples' size), which sounds close to half as loud.
  - Test at least: every limit on both sides, cut-off files at every length of the header, sizes near 2^32, an odd-sized chunk,
    no `fmt `, no `data`, 24-bit rounding, silence, and Windows' own eight when they're there.
- **`src/SoundPlayer.*`**: one thread, started by the first sound or list, that does all the slow work:
  listing the folder, reading files, the registry and `waveOut` (links `winmm.lib`). The render thread only posts "play this", "stop" or
  "list again", and reads a finished list and a "playing" flag. A new "play" replaces a waiting one.
  The device is closed when the sound ends.
- **The list** is read when a dropdown is opened, and when a chosen file is first shown or played.
  Each file's header is checked then; its samples are read only to play it.
- **Unload:** `SoundPlayer::Shutdown` stops the sound at once, closes the device and joins the thread. The thread never opens
  anything on a network drive, so that wait is short.
  It runs right after `Ui::Shutdown` and before `Storage::Shutdown`. The thread isn't a `WorkQueue`: that
  one finishes every waiting job, and here they must be dropped.
- **Frame rate:** nothing per frame but reading the flag while a **Play** button is drawn. The list's
  texts are made when the list arrives, not while drawing.
- **A changed sound never ends a run:** `ScheduleBoxes`' `SameTimes` compares only the times and must
  stay that way (a test). The boxes take the sound from the macro when they play it.
- **Input safety:** nothing here sends, takes a key or touches the chat. A sound never starts, sends or skips
  a turn.
- **Not an Advanced option** (Claude's proposal, for both parts): it's a plain choice, off unless ticked,
  and it sends nothing. It looks and works the same with the box off and on.
- **Security:** the `sounds` folder and `"sound"` are new untrusted inputs, so the release needs the full
  audit. The release after 2026.12.26.0130 needs it anyway, for **Get packs**. `docs/security-review.md` gets
  the WAV files (downloaded from anywhere) and the names; `Sound` and `SoundPlayer` go to area A (owner, 2026-12-27).

### Building it

Todo 3h and 3i together: PR 2 follows straight after PR 1, and there's no release between them. Both on Opus
(`Ui.cpp`, a saved format, a file reader).

1. **PR 1, the choice:** `Sound` with the WAV reader, `SoundPlayer`, the settings and the macro's row, Windows'
   sounds, **Play**, the volume, `"sound"` with the schema, the samples and `SavedFields`, the import
   preview and `pack_check`.
2. **PR 2, your own files:** the `sounds` folder, its list with the reasons, **Open sounds folder**, and the
   wiki's part about getting more sounds.

Once both are merged, both todo entries move to section 7, Completed.

With each: the wiki's **Scheduled macros** page (and **Files and data** for the settings and the folder), the
changelog, texts in all four languages, in-game checks and screenshots. The General tab's picture row
(`scheduled-sound-setting.png`) is rewritten.

### Where to get more sounds (for the wiki)

Read at the source on 2026-12-26. Each is WAV and CC0: no permission, payment or credit is needed.

| Site | What to know |
|---|---|
| [BigSoundBank](https://bigsoundbank.com/) | Real bells and alarms. [CC0](https://bigsoundbank.com/droit.html) for sounds marked "Free and royalty-free". No account. Pick WAV on the sound's page |
| [Freesound, CC0 only](https://freesound.org/search/?q=chime&f=license:%22Creative+Commons+0%22) | The biggest choice. A free account is needed to download. Other sounds there have other licences, so the link has the CC0 filter on. Not every sound is a WAV file |
| [Kenney Interface Sounds, as WAV](https://github.com/Calinou/kenney-interface-sounds) | 100 short clicks and tones, all CC0. No account: **Code** > **Download ZIP** |

The page also says: check that the sound's own page still says CC0, since sites change; the addon has nothing to do
with these sites; and how to turn an MP3 into a WAV with a free program (Audacity: export as WAV, 16-bit).

**Checked again for PR 2 (2026-12-27):** all three open and still say CC0, and one file of each fits the limits by its page or
header (44,100 Hz, 16 bit, up to 10 seconds). Freesound's results also have FLAC files, and Kenney's set has 99 or 100 files,
so the wiki says "about 100".

**Not linked:** SoundBible (the licence differs per sound, and some are MP3 only), ObsydianX's Interface SFX Pack 2
(paid, needs credit), and Zapsplat, Mixkit and Wyzowl (terms not confirmed). **Open:** OpenGameArt and
ObsydianX's Interface SFX Pack 1. They look right, but OpenGameArt refuses automated reading, and the pack is "name
your own price" with nothing said about 0. They're added only if the owner opens the page and confirms it.

## Schedule chains (designed 2026-12-28, built 2026-12-29)

*(Built in three pull requests, `docs/superpowers/plans/2026-12-28-schedule-chains.md`: 1. the rules, the tree, the
saved format, exports (PR #427); 2. the library (PR #433); 3. the box, the quick menu, the log, the wiki ("As built: the box", below).
The next release ships all three, after the full audit and the checks named in `docs/in-game-tests.md`.)*

*(Brainstormed with the owner 2026-12-28 from the todo list (section 7, item hh, "chained, scheduled
macros").)* A **schedule chain** is one event made of **stages**. Each stage has a message, a timer and
a count, and takes over when the one before it is done. One box on the screen follows the whole event.
**Nothing is ever sent without a click**, as for scheduled macros.

**The owner's evening it's made for,** a WvW event that starts at 8:00 pm:

```
Stage 1  Form Up    every  3 min, 6 times    7:45 (Start) 7:48 7:51 7:54 7:57 8:00
Stage 2  1st Hour   every 10 min, 6 times    8:10 8:20 8:30 8:40 8:50 9:00
Stage 3  2nd Hour   every 15 min, 2 times    9:15 9:30, then it's done
```

With scheduled macros alone this takes three macros, three boxes, three clicks on **Start** and three schedules to
edit when the time moves. Success is: one of each.

**Advanced options: no** (owner, 2026-12-28): nothing is sent without a click, and anyone who runs events
may need it. Everything works the same with the box off and on.

**Words used here:** *turn*, *run* and *open* mean what they do in "Scheduled macros". A turn is one
post; it belongs to a stage and has a number in it ("3/6").

### Decisions (owner, 2026-12-28)

1. Schedule chains live in a **Schedule Chains** folder inside **Scheduled**, which can hold nothing else.
2. A stage is a message, a timer and a count. It has the lines of any macro, so one click can post to several
   guilds and channels.
3. **Same message as the stage before:** a checkbox on every stage but the first. Ticked, the text fields are
   greyed and show that stage's message.
4. One box all evening, with a label for the stage. After a stage's last turn the next stage's timer
   begins by itself; after the last stage no turn comes any more.
5. An optional **start time** with days. A late click on **Start** keeps the original times. Without a
   start time everything counts from the click.
6. **Go to stage** in the box's right-click menu, for an event that starts late or early.
7. Each stage is a macro inside the schedule chain ("Approaches" below).
8. A stage's message never changes silently because another stage was moved or deleted.
9. Snooze, times in UTC and event presets aren't part of this version. Nor are schedule chains in **Get
   packs**, but the design **leaves room for them** ("Saved files", "Packs, later").

**Not wanted:** anything that sends by itself; a second box or a second Start for a later stage; a click that moves the times.

### Approaches (owner, 2026-12-28: A)

| | Way | For and against |
|---|---|---|
| **A** | **Each stage is a macro inside the schedule chain** | Picked. It's edited, searched, copied, dragged and deleted like a chain's macros. One stage is edited at a time, so the chain's own page shows all the times |
| B | One macro with its stages inside | Everything is on one page, but the page is long, and it needs a new editor and new rules for search, copies and the bin |
| C | A chain that links to scheduled macros elsewhere | Dropped: editing or deleting one of those would quietly change the event |

Two other shapes from the todo item were dropped once the owner's evening was known: a chain with one
clock time per step (the owner thinks in timers and counts), and a group of separate schedules started together (the
stages follow each other).

### When the turns are

- **The first turn of stage 1 is at the start:** the start time, or the click on Start without one.
- **Every other turn is one interval after the turn before it**, with the interval of the stage it belongs to. So a stage's first
  turn comes one of its own intervals after the last turn of the stage before (8:00, then 8:10).
- **The times never depend on when a click came.** Sent, skipped and missed turns all count toward
  the stage's count.
- The intervals are elapsed time. When the clocks change during an event, the turns stay the same number of
  minutes apart; only the start is a local time.
- **What a run remembers:** the current turn's stage, its number and its moment. Every later turn follows from
  those and the stages as they are now. Go to stage, a restart of the game and an edit all use this one rule.

**Start with a start time.** It can be clicked from the start time until 30 minutes after the last turn.
- **It stands in for the turn nearest to the click** (exactly halfway: the later one): it sends that turn's stage's message, and the
  next turn is the one after it. So the 5 seconds it takes to click never change the message, also when a stage has only one turn.
- Examples: at 7:46, Form Up, then 7:48. At 7:47, Form Up in place of 7:48, then 7:51. At 7:59, Form Up in place of 8:00, then
  8:10. At 8:02, Form Up's last post, late, then 8:10. From 8:05 on, 1st Hour in place of 8:10, then 8:20. At 9:29, 2nd Hour, and the event is done.

**Start without a start time** is turn 1 of stage 1.

**An unanswered turn** is missed when the next one comes, also when that belongs to the next stage. The
very last one waits 30 minutes.

**When a run is over:** with every day or chosen days, **Before its time** for the first start that comes after the run's
end. With once, the box closes, unless the event's own start is still to come (a try-out with Go to stage in the
morning): then it waits for that. Without a start time, **Ready** with "Done: 14 of 14".

### The box

```
┌───────────────────────┐ ┌───────────────────────┐ ┌───────────────────────┐ ┌───────────────────────┐
│ WvW Rally             │ │ WvW Rally             │ │ WvW Rally        3/6  │ │ WvW Rally        1/6  │
│ Stage 1 of 3: Form Up │ │ Stage 1 of 3: Form Up │ │ Stage 1 of 3: Form Up │ │ Stage 2 of 3: 1st Hour│
│ Starts 7:45 pm        │ │ Until 9:30 pm         │ │ next in 2:14          │ │ due 8:10 pm           │
│ [   Start (greyed)  ] │ │ [       START       ] │ │ [Skip]       [Cancel] │ │ [       SEND        ] │
│ [Skip]       [Cancel] │ │ [Skip]       [Cancel] │ └───────────────────────┘ │ [Skip]       [Cancel] │
└───────────────────────┘ └───────────────────────┘                           └───────────────────────┘
```

It's the box of "Scheduled macros": the same states, look, width rule, grip, lock, hide until due, pulse, sound,
press rules and limit of 50, with one more line for the stage. What differs:

- **The stage line** names the stage the main button sends, or while waiting, the coming turn's. So
  right after the 8:00 post it reads "Stage 2 of 3: 1st Hour", "1/6", "next in 9:58".
- **The number** is the coming or due turn's in its stage. Before Start there's none, since a late Start may join anywhere.
- **Skip** drops the due or the coming turn. Before Start, with days, it skips that day's event. It never skips a whole stage.
- **Right-click** has **Go to stage** as its first item: a sub-menu with every stage, numbered, "(now)" after the current one.
- **The main button's tooltip** adds the list of stages with their times for this run and "(you are here)".

**Go to stage:**
- It **never sends**. Turn 1 of that stage becomes due at once, so the box offers **Send**, and the later turns follow from that
  moment.
- Any stage can be picked, also the current one, which starts it again.
- It works in every state. Before Start, picking a stage begins the run, so the first click is **Send**, not Start.
- A turn that was due and unanswered is logged as skipped. Turns jumped over aren't logged.
- It's greyed while a stage is being sent or waits for chat to close.
- **It changes this run only** ("When a run is over"). An event begun early at 7:30 replaces that evening's 7:45, and a try-out in
  the morning doesn't, for a once event too. A start that passes while a run goes on is left out without an entry.

**After the game or the addon restarts:** a run that had begun, of a chain **with a start time**, goes on: turns that
passed are left out without an entry, also when the player had used Go to stage. If its last turn has passed, the run is over.
A chain without a start time comes back as **Ready**. An event that wasn't begun does as a scheduled macro with hours.

**Edits while the box is open:**
- Names, notes and messages count at once.
- Stages after the current one count at once when they're changed, added, moved or deleted; so do changes to stages that are over.
- Changing the current stage's timer or count, deleting it or taking it out of the chain, and changing the start time or the days, end the run
  (one cancelled entry if it had begun), and the box begins again.
- Deleting the chain, or its last stage, closes the box.

### In the library

```
Scheduled (2)
 ├─ Schedule Chains (1)
 │   └─ WvW Rally  (3 stages)       7:45 pm, Tue, Thu
 │       ├─ 1  Form Up              every 3 min, 6 times
 │       ├─ 2  1st Hour             every 10 min, 6 times
 │       └─ 3  2nd Hour             every 15 min, 2 times  (same message)
 └─ Guild meeting                   7:15 pm, every day
```

- **The Schedule Chains node** is always drawn, first inside Scheduled, in Scheduled's colour. Like the Chains node it can't be
  renamed, moved, deleted or dragged. Its menu: **New schedule chain**, **New folder**, **Sort contents A-Z**,
  **Expand/Collapse all inside**. Scheduled's **Cancel all** covers these boxes too.
- **Inside it:** schedule chains, and folders to group them, with the 6 levels counted as in Chains. A schedule chain holds
  only stages, in order. Sorting never touches their order.
- **Making one:** **New** > **Schedule chain** asks for a name, and makes it with one stage ("Stage 1").
- **The chain's page:** **Open box**; the start time box with its time and days; the sound row ("Sounds for
  scheduled macros"), one for the whole chain; the numbered stages with timer, count, times and "same
  message", and when it all ends; **Add a stage**; note, colour and filter as for a chain. Without a start time the
  stages' times read "0:15 to 1:15 after Start".
- **A stage's page:** the ordinary editor with "stage 2 of 3" and a **Stage** section first: every X minutes or hours, N
  times, and the sentence that says it in words. Below it **Same message as the stage before**, then the lines. No hotkey,
  favourite or cooldown rows, no schedule, no sound. **Send now** and **Preview** work, and never touch the run.
  "Send one line at random" is allowed, as in Scheduled.
- **Stages are moved** by dragging them, or with **Move up** and **Move down**, within the chain. **Duplicate** puts the copy right below.
- **Macros can be copied or moved in** from the library, Chains and Scheduled (**Copy to schedule chain...**, **Move to schedule
  chain...**, or a drag), after the question chains ask when something is lost. A scheduled macro's "every" minutes and count become the
  stage's; the rest of its schedule and its sound go. Moving a stage out drops its timer, after a question; one that had the
  same message leaves with the text. Folders and whole chains don't cross.
- **The bin** treats a schedule chain and its stages as it does a chain and its macros. Restoring never opens a box.
- **Search** finds chains and stages by name, text and note. Hotkeys and on-screen buttons never list them. A whole schedule chain can be a favourite since 2027-01-01.
- **The quick menu** lists schedule chains under **Scheduled**, in a **Schedule Chains** folder; stages aren't
  listed. A row shows the start time, or the state while open. **A click only opens the box.** Its search and **New** >
  **Button** find them by name, as they do scheduled macros.

**Same message as the stage before:**
- It takes over the lines and "Send one line at random", nothing else. The name, timer, note and filter stay the stage's own.
- Several in a row all show the nearest earlier stage that has a message of its own, and follow its edits.
- **Unticking it** keeps the text that was shown, to be changed from there. Ticking it replaces the stage's own text, after a question when there is
  any.
- **When stages are moved, added, copied in or deleted:** a ticked stage whose text would become another one keeps the text it had, and its tick goes. The
  first stage never has the tick.
- A stage has no link file of its own while it's ticked. If the message comes from a linked stage, the ticked one is linked too: it's
  blocked while Advanced options are off, and counted with the ones that use them.

**Limits:** 20 stages in a chain. A stage has 1 minute to 24 hours and 1 to 99 times. With a start time, the last turn
must come at most 23 hours and 30 minutes after the first, so that with its 30 minutes an event can't run into the next day's. Beyond that the chain's page says
so in red, and the box can't be opened. It can't be opened either without stages or while one has no valid timer.

**Send log and Recently sent:** as for scheduled macros, under "WvW Rally: Form Up". Missed turns in a row
count up in one entry per stage. Recently sent doesn't list stages since 2027-01-01.

### Saved files

- **`macros.json`: breaking, format 4**, written only while there's something in Schedule Chains or its part
  of the bin (else 3, 2 or 1 as now). Nothing older is changed: format 4 is format 3 plus `"schedule_chains"`, so there's no upgrade
  step. Sample: `tests/samples/macros_format4.json`. The number goes up for the same reason as with chains and scheduled
  macros: **an older version opens such a library read-only** (sending works, edits aren't saved) and loses
  nothing, instead of dropping the section and saving over it.
- A top-level `"schedule_chains"` object, `{"children": [...], "trash": [...]}`:

  ```json
  {"type": "schedule_chain", "id": "...", "name": "WvW Rally", "chain_note": "...",
   "start": {"kind": "at", "at": "19:45", "days": ["tue", "thu"]},
   "sound": "chimes",
   "children": [
     {"type": "macro", "name": "Form Up",  "stage": {"every_min": 3,  "times": 6}, "lines": [...]},
     {"type": "macro", "name": "1st Hour", "stage": {"every_min": 10, "times": 6}, "lines": [...]},
     {"type": "macro", "name": "2nd Hour", "stage": {"every_min": 15, "times": 2}, "same_message": true}]}
  ```

  - `start` is left out when there's no start time. `at` and `days` are written as in `schedule`. A folder's other fields work as for a chain.
  - A stage with `same_message` is saved without `lines`, `random_line` and `link_file`. They're filled in when the file is read.
- **Reading it (untrusted input),** as strictly as `schedule`:
  - A wrong `start` or `stage` is kept as **not set**, with a warning, and the box can't be opened until it's set. It never becomes "no start time".
  - An **unknown kind of `start`** is a newer version's: kept as written, shown as "from a newer version", and it can't be opened.
  - `same_message` on the first stage is dropped with a warning. Lines beside it are ignored.
  - Stages after the 20th, a schedule chain anywhere else, and anything else in its place are skipped with a warning.
    `stage` and `same_message` outside a schedule chain are dropped, and so are a stage's hotkey, cooldown, favourite and `schedule`.
- **Exports and share codes** carry schedule chains, whole, as format 4. The import preview lists them under **Schedule Chains**, with
  the start time and "your local time" and every stage's timer. They go to the top of Schedule Chains, are never merged, and a taken
  name gets " (2)". **An import never opens or starts anything.** A stage exported on its own goes as an ordinary macro with
  its text. An older version imports the rest of such an export, with its "saved by a newer version" warning, and leaves the chains out.
- **`settings.json`, additive:** `"schedule_chain_boxes"`, a list like `"scheduled_boxes"`. For a run that has begun it also
  holds the current turn: the stage's id, the number and the moment (UTC). A name of its own, because an older version drops
  entries it can't find from `"scheduled_boxes"`, but keeps settings it doesn't know. Untrusted: a wrong entry is skipped, a wrong turn means the
  run hasn't begun, and nothing read from it can send.
- `docs/macros.schema.json`, `SavedFields` and the schema samples get the new section.

### Small decisions of the build (Claude's calls, 2026-12-28)

- **A start time that can't be read** is written back as `"start": {"kind": "unset"}`, because leaving it out would mean "no
  start time" the next time. A stage's timer that can't be read is left out, which means "not set".
- **A new stage** starts with the timer and count of the stage before it, and a first one with every 15 minutes, 4 times. Its tick is off.
- **A scheduled macro with a limit** ("every 10 minutes, at most 6 times") brings both numbers when it's moved or copied in. One without
  a limit brings the minutes, with 4 times. One at a set time, or not set, gets the timer of the stage before.
- **The tick follows the text:** after a move, a delete, a restore or an import, a ticked stage keeps its tick as long as the stage it now follows
  shows the same text (lines and random line). So when the first stage is deleted, the next one gets the text and those after it follow that one.
- **Ticking a stage** changes what the ticked stages below it show too, as an edit of its text would.
- **New stages** are called "Stage 2", "Stage 3" and so on; the name box has it filled in.
- **No question** when a macro moved in loses nothing: only then does it go in at once.
- **A timer that isn't set** has the button **Use this timer** under the greyed numbers, so nothing is set before the player says so.
- **A ticked stage's lines** are drawn as plain grey text, with **Go to that stage**, instead of greyed boxes.
- **The count behind Scheduled** includes the schedule chains.
- **An export of some stages** gives a ticked stage the text as its own when the stage it came from isn't in the export, and so does an
  import that leaves that stage out.
- **In the code** a schedule chain is a *series* (`Node::Series`, `ESection::ScheduleChains`), so it can't be mixed up with `Node::Chain`.
  Players never see that word.

### As built: the box (2026-12-29)

- **Where it is:** `ScheduleBoxes::List` holds both kinds of box, in the order they were opened. `Box::Series` tells them apart, and the states, `PressGuard`,
  events, places and the limit of 50 are shared. A schedule chain's box has a copy of the chain's times (`ScheduleChain::Plan`), which `SyncSeries` compares
  with the library after every change. In `Ui.cpp` one drawing function does both.
- **Which message a click sends** is decided once, in `ApplyBoxAct`: it brings the box up to date, asks `StageNow`, and sends nothing when
  that isn't the stage that was drawn at the press.
- **`s_BoxSend`** remembers which box started the send under way, with the macro. Only `ApplyBoxAct` sets it, so a **Send now** or a hotkey sending the same stage's
  message never uses up a turn.
- **Go to stage** counts only when the press began on its item, as the box's buttons do, and is greyed while the box is busy.
- **After a restart** the saved turn may lie before the day the box is for: Go to stage can begin a run the day before. Such a turn is taken, moves on
  by the ordinary rule, and is over when its last turn has passed.
- **A chain that an edit makes too long** (over 23 hours and 30 minutes) while a run goes on doesn't end the run. The box closes when it's over, with one
  cancelled entry. After a restart of the game in between, it's closed at once.
- **"Done: N of N"** counts the turns this run really had, so after Go to stage it can be more or less than the chain's.
- **The list of stages** is in the tooltips of the main button and of the title, since a waiting box has no main button. Stages before the current one have no
  times there: after Go to stage they'd be made up.
- **What each stage sends** (owner, 2026-12-30): pointing at a stage in **Go to stage** shows its name, times, note and lines beside the menu
  (`StagePreview`; right of it, or left when there's no room, and wrapped to fit the wider side, so it never covers the stages). At most 30 lines, as in the other tooltips. It only
  shows: nothing is sent or changed. Not in the box's own tooltip, which has the current stage's message only: 20 stages of up to 50 lines
  would cover the screen and hide the message that's about to be sent. The tooltip's last line says where to look. Not behind Advanced options: it's only
  a preview.
- **The chain's right-click menu** has **Open box**, which points the box out when it's open, not the tick that scheduled macros have.
- **The quick menu's list** leaves out schedule chains without stages. Its search finds them, greyed.
- **The box's width** is that of its widest stage, so it doesn't jump when the stage changes.
- **The picture tool** can set the time of the day (`clock`), and `due` and `started` know schedule chains. The sample library has one, `WvW rally`.

### Packs, later

Schedule chains aren't accepted in **Get packs** in this version. What's done now so that they can be later:

- **Only `start` is tied to a clock**, and it has a `kind`. A later kind, such as "every 2 hours, in UTC", is
  additive: a version that doesn't know it keeps it and can't open that box. Stages are saved the same way whatever the start is. Our
  48 packs have their event times in UTC in the chain's note, so that kind has to come before they can carry times.
- **The list of packs already says which addon version a pack needs** (`MinAddon` in `PackLibrary`). So the first pack with a schedule
  chain names the release that can install and update them, and players on this version are told to update instead of
  getting half a pack. How an update treats a stage's timer, the start time and the tick is designed then.
- **In this version the pack code leaves the fourth part alone:** its lists of parts (`PackLibrary`, `PackConnect`, `PackUpdate`) stay library,
  Chains and Scheduled, and a pack's mark is never put on or kept on a folder in Schedule Chains.
- **`tools/pack_check/` learns the section, and still refuses it** in practice: it refuses a pack above the
  `max_format` it's given: 2 in the packs repository's pin today, and 3 once it's moved to a release with scheduled macros. A `file:` sound is refused here as well.
  Accepting schedule chains is then a decision and a raised pin there, after a release that reads format 4 is out.

### Rules for the build

- **`src/ScheduleChain.*`** (no Nexus, ImGui or windows.h; `tests/ScheduleChainTests.cpp`): the stage and the start with their strict
  JSON, the limits, the walk from a turn to the next, where a Start at a given moment joins, the times for the chain's page,
  and the words.
- **`src/ScheduleBoxes.*`** gets the chain's boxes beside the single ones, with the same states, `PressGuard`, events and
  `SendStarted`/`SendEnded`. Its present tests must pass unchanged. It still can't send.
- **The tree:** a fourth one, `Tree::ScheduleChains()`, its top node with a fixed id, drawn inside the Scheduled node. So the rule of what
  it can hold is the section's, and nothing changes for scheduled macros. Every place that switches on `ESection` or treats Chains or
  Scheduled specially has to be looked at (`MacroTree`, `Exchange`, `ShareCode`, `ButtonPicker`, `LibraryOrder`, `Search`, `SetupCheck`,
  `Advanced`, `tools/pack_check/`, `Ui.cpp`). Every way in goes through `FitSection` or a strip function.
- **Same message:** a ticked stage has no lines in memory either. Whatever needs its message (sending, Preview, tooltips, search, the
  send log, exports of one stage, `Advanced::Blocks` and its count) asks one function, `MacroTree::MessageOf(node)`, which gives the stage the
  message comes from, or the macro itself. A copy could go stale, because link files change `Lines` without the tree knowing, and a stale copy
  would be sent. A place that forgets to ask shows and sends nothing, which is the safe mistake. The operations that move, copy and delete write the
  text into the stage first where the tick has to go.
- **Sending:** only through `SendMacro` from `ApplyBoxAct`, with the current stage's macro. Go to stage changes what the box offers, so its
  Send counts only after the half second `PressGuard` asks for.
- **Input safety:** unchanged. `Sender`, `SendPlan`, `Hotkeys`, `Placeholders`, `ChatLine`, `PasteRules`, `Clipboard` and
  `TextInput` aren't touched. The boxes never take the keyboard and stop no message.
- **Frame rate:** as for scheduled boxes: nothing while none is open, each box once a second, texts rebuilt only when they
  change. The chain page's times are worked out only when the chain changes. No walk of the library per frame.
- **Test at least:** the owner's evening turn by turn; every late Start above; a first stage, and a whole chain, with a count of 1; a late answer; the last turn's 30
  minutes; Go to stage from every state, to the same stage, back and forward; an event begun early; a restart in each stage and after
  Go to stage; both clock changes and the clock set back; every edit in the list above; the tick through every move, copy and delete; the limits on both sides.
- **Security:** `"schedule_chains"` and `"schedule_chain_boxes"` are new untrusted inputs, so the release with them needs the **full audit**.
  `ScheduleChain` joins area A in `docs/security-audit.md`.
- **No example in the starter library,** as it would make every new library format 4. The wiki page has the owner's evening instead.

## Character counter

*(Built 2026-11-21 from the todo item; levels in `ChatLine::LengthLevel`, tested in
`tests/ChatLineTests.cpp`.)*

- In the Lines editor the counter sits **under** each message box (the box now uses the full
  width): `23/199 characters`. In Raw text it's next to each row of the "Will send" list.
- It counts what's typed into chat, including the channel command (`/s `), as the game does.
- Colours: grey; **yellow from 150**; **bright red from 180** ("nearly at the limit"); over 199
  stays bright red with "too long, this line won't be sent". With placeholders it starts with "~".

## Split a long line

*(Built 2026-11-28 from the todo item; the rule is `ChatLine::SplitLong`, tested in
`tests/ChatLineTests.cpp`; the button is in `Ui.cpp`'s Lines editor.)*

- A line over 199 characters shows **Split into two lines** under its red "Over 199
  characters" message. A click replaces it with two lines: the first keeps as much of the
  message as fits with its channel command, and the new line under it gets the rest, on the same
  channel with the same whisper recipient and **Broadcast** box. If the rest is still too long,
  it gets the button too.
- **Where it breaks:** at the last space that fits; the spaces at the break are dropped. Never
  inside `{ }` (a placeholder, even one with spaces like `{random 1 100}`) or `[ ]` (a chat
  link), and never so the new line starts with `/`, which would type a command (a channel
  command empties the box, so the next `/` starts a new one), even after invisible or other
  spaces (`ChatLine::IsSpaceLike`, SEC-038). With no such space it cuts after the last whole
  character that fits, never before an accent or other combining mark, next to a zero-width
  joiner (emoji sequences) or inside a flag. Only what could be a placeholder or a link is kept
  whole: a `{ }` of at most 64 bytes, a `[ ]` with no space in it; an unclosed `{` or `[` and
  longer text in brackets are ordinary text. No place to break (one long chat link): no button.
- **Emotes on Current:** a Current line that starts with a command such as `/e` keeps it on the
  first line only; the new line is plain text in the active chat tab. The editor shows it, so
  you can add the command to it yourself.
- **Placeholders:** the length is counted on the raw text, as the counter does; what they're
  filled in with is only known when sending.
- A macro already at its line limit shows "To split it, make room..." instead of the button.
  A newer version's channel (`Line::UnknownChannel`) is never split. The second line doesn't
  take the first one's `Extra` fields from a newer version.
- Only in the Lines editor: in Raw text, a row is split by typing a new row.
- **Advanced option?** No (2026-11-26): it only fixes a line that can't be sent as it is.

## Send one line at random

*(Built 2026-12-06 from the todo item, owner's decisions of 2026-12-06; the rule is
`src/RandomLine.*`, tested in `tests/RandomLineTests.cpp`; the pick is in `Ui.cpp`'s `SendMacro`.)*

A macro with **Send one line at random** ticked sends **one** of its lines each time it's sent,
for greetings, thank-yous and the like with some variety.

- **The tick box** is directly above the lines (the Lines and the Raw text tab), with a grey hint:
  "Each send picks one of these lines", or "Add more lines: each send picks one" while fewer than
  two lines have text (no error: one line is simply sent each time). The lines themselves are the
  choices; each keeps its own channel. Not behind Advanced options (one press still sends one
  message, as any macro does, and it's useful to every player).
- **Not in chains** (2026-12-22): a chain's step always sends every line ("Chained macros", "No
  random line in a chain").
- **Every way of sending:** a hotkey, Send now, the quick menu and a favourite all go through
  `SendMacro`, which picks there, once. A macro held by "Wait until I've finished typing in chat"
  picks when it's really sent. The cooldown and the 1-second guard work as for any macro.
- **The pick** (`RandomLine::Pick`): one line with text, never the one picked last time while
  another can be picked, so two lines take turns. Empty lines are never picked. The last pick is
  kept per macro in memory only (`s_LastPick`): never saved, so after a restart any line can come
  first.
- **How it's sent:** `RandomLine::Only` empties every other line, and the sender gets the macro's
  lines like that. `Sender` and `SendPlan` are unchanged (they already skip empty lines), and
  "Line 3" in an error is still line 3 in the editor. Placeholders are filled in for the picked
  line only.
- **Every line is checked first:** before the pick, `SendPlan::Build` checks all the lines as
  written (too long, a whisper with no recipient, a control character, a newer version's
  channel), so a broken line stops the macro every time and the error names it, instead of only
  when it happens to be picked. A line that only goes over 199 characters once a placeholder is
  filled in (`{map}`) can only be caught when it's picked.
- **What it shows:** the status line after a send and the send log say "Sent line 3 of 5 (picked
  at random)." (the line's number in the editor). Preview lists every line under "One of these
  lines is sent, picked at random."; the tree's and the quick menu's hover previews say "Sends
  one of these lines, picked at random." The library and the quick menu show `random (5)` (the
  lines with text) after the name, before the channel tags, and also with the channel tags off.
- **Split a long line** is hidden in random mode (the halves would be two choices, so a press
  could send half a message): the red message says "Shorten it" instead.
- **Exporting as text:** a `.txt` file and "Copy the lines as text" keep only the lines, so the
  macro would come back sending every line. Both menu items say so when hovered, and so does the
  status line after the export, pointing to the `.json` export. JSON exports, imports (Replace
  too), Duplicate and link files keep the tick (it's saved in `macros.json`, not in a link file).
- **Saved files:** `"random_line": true` on the macro, left out when off; anything but true or
  false is dropped with a warning (the macro sends every line). **Additive.** Built before the
  first release, so no released version reads the field and ignores it (which would send every
  line at once); after a release the same kind of change would need a format bump.
- **Starter library:** Examples > Basics > **Welcome (random)**, three greetings to Say.

## Error window

*(Built 2026-11-21, from in-game testing; `src/ErrorReport.*` (queue and clipboard text, unit
tested in `tests/ErrorReportTests.cpp`), window in `Ui.cpp`.)*

- Every error the addon shows opens the **error window**: the error in red, "What you did: ..."
  (written at the place the error happens, e.g. `Created a folder named "test" in "Raids"`), an
  **OK** button and **Copy to clipboard**.
- The copied text has the addon name and version (with the build stamp and the Nexus version),
  a "System:" line (Windows or Wine, Nexus' and the addon's language; 2026-12-03), the local
  time, what was done, the error and where in game (mode and map), one per line. Unknown parts
  are left out, and an account name in a path (`C:\Users\Name`) is written as `...`
  (`ReportForm::HideUserNames`, 2026-12-23). `src/HostInfo.*` finds the Nexus version (the file version of the DLL that holds
  Nexus' API functions, read once on the writer thread: Nexus has no version call) and the
  system (ntdll's `RtlGetVersion`, and Wine's `wine_get_version` / `wine_get_host_version`
  exports, at load, no disk). The game's own language isn't known to addons.
- Errors queue (oldest first, at most 20; the same action and error twice in a row is kept once).
  OK removes the one shown; "Error 1 of N" shows when more wait.
- It's a normal window, not an ImGui pop-up: an open pop-up takes every mouse click, which would
  block the game after a hotkey error. Errors from our own windows bring it to the front; errors
  from hotkeys, the quick menu and failed saves don't (they also keep their Nexus alert).
- Inside the Name pop-up (a modal, which blocks other windows) the error is a pop-up inside it;
  OK goes back to the name box.
- **Check my setup** (2026-12-02): on a send failure the window adds a line and a **Check my
  setup** button, and Copy to clipboard adds the setup list (see "Check my setup").
- **Send log** (2026-12-02): on a send failure the window also has a **Send log** button, and
  Copy to clipboard adds the log's last 10 entries after the setup list (see "Send log").
- **Report it on GitHub?** (built 2026-11-30 from the todo list): every **Copy to clipboard**
  opens a small window of its own (`###chatmsg_report`, centred, not a pop-up), asked every time
  (owner: no "Don't ask again", Copy already means they want to report it). **Open the bug report
  form** opens the addon's own form with the copied error in it (since 2026-12-23: "Reports from
  the game"; before, it opened an empty GitHub form to paste into) and closes the question;
  **Not now** and the x close it. It's drawn after the error window and kept
  in front of it (not over an open pop-up); while the error is a pop-up inside the Name pop-up
  (a modal), it waits until that closes. The text says a GitHub account is needed and that nothing
  is sent before **Submit**. Not behind Advanced options: errors
  are for everyone, and it only opens a form after a click. The issue forms and how reports
  are handled: `docs/issues.md`.
- Not errors, so they stay where they are: good news (exported, sent), warnings next to what they
  are about (line length, whisper recipient, hotkey conflicts, link state, import notes), and the
  "couldn't be saved, retrying" line, which stays until a save works.

## Alerts on the screen

*(Built 2026-12-28 from the todo list (1i). Owner: wrapped, and at most three lines. In-game checks N6 and N7.)*

The yellow messages in the game are Nexus alerts (`Alert()` in `Ui.cpp`, `GUI_SendAlert`). Nexus takes
only the text and draws it on one line, centred, without wrapping (read in the source of Nexus
2026.12.8, `Alerts.cpp`; its unreleased `main` lays it out the same way). A text wider than the game is
cut on both sides, and about twice as much on the right, because ImGui also limits the alert's box to
the screen's width. The clipboard message (AJ4) is 415 characters, 3825 px at Interface Size Normal.

- **Our own line breaks.** The text is broken at spaces before it goes to Nexus, measured with the font
  Nexus draws alerts in (`NexusLink->FontBig`, read fresh each time). Its size follows the game's
  Interface Size and Windows' display scaling, not Nexus' text size or ours. A word wider than a line is
  broken inside, never in the middle of a character.
- **The width** is 80% of the game window, at most 40 times the font's height, so lines stay readable
  on a wide screen.
- **At most three lines** when the error window opens with the alert, since that has the whole text and
  stays until it's closed: a longer text shows its first two lines, ending in "...", then "The rest is
  in the error window."
- **In full, however many lines,** when no error window opens (a cooldown, a dropped waiting macro, a
  blocked macro's hotkey): these are short, and there's nowhere else to read them.
- **When it's worked out:** once, when an alert is sent. Nothing runs per frame.
- **Where:** `src/AlertText.*` has the rules and gets the measuring as a function (no Nexus or ImGui
  dependency, `tests/AlertTextTests.cpp`); `Ui.cpp` measures and sends.
- **Advanced options:** no, everyone sees these alerts.
- **Known limits:** Nexus aligns the lines left inside a centred block, and shows an alert for about
  7.5 seconds. A window resized while an alert is up doesn't break it again. With a very long macro name
  and the largest text in a small window, the name can fill most of the two lines.

**Approaches:** wrap and stop after three lines (picked: an alert is gone before 415 characters can be
read); wrap and always show it all (5 or 6 lines at common sizes, and past the bottom of a 1280x720
window at the largest text); our own message window (more code, and it could overlap other addons'
alerts). Shorter texts alone don't fix it: names and translations can still be long.

## Check my setup

*(Built 2026-12-02 from the todo list (2.2); `src/SetupCheck.*` (the list, unit tested in
`tests/SetupCheckTests.cpp`), `Storage::CheckFolderLater` (the test write), the section and the
error window's button in `Ui.cpp`.)*

"Why doesn't it type?" answered in the addon, without the wiki: a list of what sending and saving
need, each with a plain-word state and what to do.
- **Where:** a *Check my setup* section in the settings' **General** tab (between *Updates* and
  *Game keys*): a grey line, a **Check now** button, then the last check's list and "Checked
  at <time>". Nothing runs until it's clicked. When a **send fails** (the sender refused to start,
  or failed on the way), the error window adds a line and a **Check my setup** button: it opens
  our Settings window in front at the General tab, scrolled to the section, and runs the check.
  On Nexus' page the section works the same, without the jump.
- **The checks, in order** (`SetupCheck::Build`, what sending needs first):
  1. the **Chat key** set in Nexus (`GameBinds_IsBound(GB_UiChatFocus)`): Problem when not;
  2. the **Squad Broadcast key**: a Note when not set and some macros have a squad broadcast line
     (`CountBroadcastMacros`, the trash bin not counted, with how many), OK otherwise (with a
     word that it's only for broadcast lines). While **I'm a lieutenant: broadcast too** is ticked, an OK
     line under it says so;
  3. **game data (MumbleLink)**: Problem when Nexus doesn't share it, Later on a loading screen or
     at character select, Problem when its tick hasn't moved for 3 seconds in gameplay (tracked
     each frame: one compare), OK with "You're in <map>";
  4. the **addon folder**: a test file (`setup_check.tmp`) written, its size read back and
     deleted on the writer thread; "checking..." (Later) until it's back, then OK or Problem with
     a translated reason (the system's own text goes to the Nexus log only, since it's in the
     system's code page);
  5. **your library**: a Note when it's read-only (from a newer version), a Problem when the
     last save failed, OK otherwise;
  6. **hotkeys** (2026-12-03): the library's keyboard hotkeys that fire
     (`KeyboardHotkeyMacros`, the trash bin not counted, at most `Hotkey::kShortcutListMax`
     distinct ones) checked with `Hotkeys::WindowsShortcut`, and (since "Game keys") every one
     against the game keys, the Nexus keybinds and the other macros active in the same place
     (`Facts::HotkeyClashes`). A Note "Hotkeys: N clash(es)" lists each as "Ctrl+F1 (macro): ...",
     the ones that never fire first (another program's Windows shortcut, a Nexus keybind that
     keeps the key, a shared hotkey), then the ones that do both (a game key with its source and
     date, a Nexus keybind that lets the key through). Later while Windows answers are out and
     there's no clash yet (rebuilt when one comes back: `Hotkeys::ShortcutGen`, or when new key
     files arrive: `KeyFiles::Gen`), OK otherwise; not listed without any keyboard hotkey;
  6b. **game keys** (2026-12-03): where they come from ("from your saved bindings (date)", "from
     Nexus (date)") and a Note when only GW2's defaults are known, when the file is older than
     30 days (`GameBinds::Stale`), or when a key file can't be used (named, with why), with the
     steps to save the bindings;
  7. **Advanced options off**: a Note with how many linked macros can't be sent (only listed
     then);
  8. the **map list**: OK with how many maps, a Note when it isn't loaded (with the last error).
- **States:** OK (green), Note (yellow), Problem (red), Later (grey). `Worst` gives the list's
  worst, which the Nexus log gets one line of ("Check my setup: Problem").
- **In the error report:** **Copy to clipboard** on a send failure adds "Setup check:" and the
  list, one item per line ("Problem: Chat key: not set in Nexus - Set ..."), gathered at that
  moment (no disk work; the folder line is the newest test write's result).
- **Read-only:** it never presses a key, opens chat or changes a setting. (The test write
  creates the addon folder when it's missing, as the first save would.)
- **Advanced options:** not behind the box. It's for everyone, most of all new players whose
  first send fails, and it only reads. It works the same with the box off and on (with the box
  off it adds the linked-macros line when there are any).
- **Render-thread budget:** nothing per frame but the MumbleLink tick compare and, while a test
  write is out, one look at its result (`LastFolderCheck`: a mutex the writer only
  holds to store the result, never during file work). Gathering the facts on click walks the tree
  twice (broadcast macros, linked macros): only on a click or a Copy. **Saved files:** no change
  (the test file is deleted at once).

## Game keys

*(Built 2026-12-03 from the todo list (1.3, design agreed with the owner the same day);
`src/GameBinds.*` (the parsers and the table, unit tested in `tests/GameBindsTests.cpp` with
made-up samples), `src/KeyFiles.*` (the reads on the writer thread), the warnings, pop-ups,
settings section and Check my setup lines in `Ui.cpp` and `src/SetupCheck.*`. Wiki: Game-Keys.)*

The hotkey warnings used to know only GW2's default keys (`GameKeys`), so a key the player had
rebound got no warning (or a wrong one), and a key that a Nexus keybind keeps never reached us.
The game can't be asked (no API, MumbleLink has no binds, Nexus API v6 has `GameBinds_IsBound`
but no getter), so the keys are read from files:
- **Sources, newest wins** (`GameBinds::Pick`, by the file's last change; a tie goes to the
  game's file; a file that can't be used never wins):
  1. the game's **saved bindings**, the newest `*.xml` in `Documents\Guild Wars 2\InputBinds`
     (the Known Folder, so a moved Documents folder is followed; at most `kMaxSavedFiles` names
     looked at), written by Options > Control Options > **Save Bindings**. It lists only the
     actions changed from the defaults, each slot (primary, secondary) only when changed, names
     in the game's language: applied by id on top of `GameBinds::Defaults` (`FromSaved`);
  2. **Nexus' copy**, `<GW2>\addons\Nexus\GameBinds.xml` (`Paths_GetGameDirectory`): every
     action, Nexus' internal names (`FromFull`);
  3. **GW2's defaults** (`GameKeys::DefaultUse`, as before) when neither can be used.
  - **Other addons' keys:** `<GW2>\addons\Nexus\InputBinds.json`, each keybind's `Identifier`,
    `Code` (a keyboard scan code: `MapVirtualKeyW(..., MAPVK_VSC_TO_VK_EX)`, a code above 0xFF
    taken as an extended key), Ctrl/Alt/Shift, `Type` (1 = keyboard; others skipped) and
    `Passthrough`. One that doesn't let the key through keeps it from us: the hotkey never fires.
  - **Never read:** `%AppData%\Guild Wars 2\Local.dat` (binary, undocumented, changes with
    patches, open while the game runs, holds account data) and the game's memory.
- **The XML format:** `<action name=".." id="N" device="Keyboard|Mouse|None" button="N"
  mod="N" device2=".." button2=".." mod2=".."/>`. `mod` is Shift 1, Ctrl 2, Alt 4 (checked
  against the defaults: Shift+T Alert target is 84 mod 1, Ctrl+Shift+H 72 mod 3, Alt+Shift+1 49
  mod 5). `button` is the game's own key code: letters and digits are ASCII, F1-F12 32-43, and a
  table of the others each checked against a real GameBinds.xml (`KeyToVk`). An unknown code is
  left out, never guessed; mouse buttons aren't mapped until checked (`MouseToVk`).
- **Names:** ours (TX, translated) by action id where `Defaults` has one, else the file's: the
  game's name from the saved bindings, Nexus' internal name made readable from its copy
  (`((UiFoo))` -> "Ui Foo", the mounts named). Spectator-mode actions (ids 102-113, 121-127) and
  keys a hotkey can't be (`Hotkey::Fires`) are left out.
- **Untrusted input** (`docs/security-review.md`): each file at most `kMaxFileBytes` (1 MB, the
  size checked before reading), at most `kMaxActions` / `kMaxAddonBinds` entries, names cut at
  `kMaxNameBytes` with control characters dropped. The XML is read by our own attribute-only
  parser: only `<action>` elements inside `<InputBindings>`, comments and `<?...?>` skipped, any
  other `<!` (DOCTYPE, ENTITY, CDATA) refuses the file, only the five named entities decoded,
  numbers at most 6 digits. The JSON is depth-checked (`kMaxJsonDepth`) before nlohmann parses it
  without exceptions.
- **Read only (owner):** opened with `std::ifstream` for reading, never written, moved, renamed,
  deleted or copied; nothing from them is saved or sent.
- **When they're read** (on the writer thread, `Storage::Post` keyed "game_keys"): at load, on
  **Read them again** and **Done, read them now**, on **Check now**, and when **Set...** is
  clicked or a hotkey is on screen and the last read started over `KeyFiles::kMaxAgeSec` (60 s)
  ago, and at every send (the paste path's Ctrl+V check waits for that read). A file whose time and size didn't change isn't read again, and a new table (with
  `KeyFiles::Gen`) only comes when something changed. A request made while a read runs makes it
  read once more (a just-saved file is never missed). The Documents folder is looked up once at
  load, never per frame. The render thread only swaps a
  `shared_ptr` to the finished table (a mutex never held during file work) and reads it.
- **Every warning names its source and date:** `Ctrl+F1 is "Profession skill 1" in your game
  keys (from Nexus, 2026-02-24)`; with only the defaults, the old "In GW2's default keys..." text.
  Dates are local, `YYYY-MM-DD`.
- **Setting a hotkey (owner): a warning the player must acknowledge, never a refusal.** When the
  captured combo is a game key or a Nexus keybind (`OtherUses`), the pop-up "This key is already
  used" lists what uses it, with **Use it anyway** (saves it) and **Pick another key** (starts the
  capture again). Nothing is saved before **Use it anyway**. Another program's Windows shortcut
  can't be in it: such a key never reaches **Set...** (the hint covers it), and neither does a
  Nexus keybind that keeps the key: that one ends in the missed-key error, which now names the
  keybind. The editor's line stays under the hotkey afterwards (yellow; red when it never
  fires), and the section title says "(it's a game key)", "(a Nexus keybind keeps the key)" or
  "(it's a Nexus keybind too)".
- **The first Set... (owner):** a pop-up "Your game keys" with the steps to save the bindings,
  **Done, read them now** and **Not now**; shown once (`settings.json` `"game_keys_asked"`,
  additive), then that capture starts (if the macro is still on screen). Not in the welcome
  (owner).
- **Settings > General > Game keys** (after Check my setup): the source and date (or "Only GW2's
  default keys are known"), a yellow line when over 30 days old, how many Nexus keybinds were
  read, each file that can't be used and why, **How to save them...** (the same steps pop-up),
  **Read them again** and **Open the folder** (the InputBinds folder once a file is in it, else
  `Documents\Guild Wars 2`: the folder is never created).
- **Advanced options (owner, 2026-12-03): no.** It only makes the hotkey warnings right for
  everyone; the same with the box off and on.
- **Render-thread budget:** per frame, only while a hotkey is on screen: one `shared_ptr` copy
  under a mutex, a look at the time for `Refresh`, and a linear search of about 200 game keys and
  the Nexus keybinds for that one combo. Check my setup's clash list groups the hotkeys once per
  build (no tree walk per macro). **Saved files:** `"game_keys_asked"` in `settings.json`
  (additive).
- **Later:** ask RaidCore for a Nexus API call that returns a game bind's key; check the
  remaining key codes (number pad, Insert/Delete/Home/End, punctuation) and the mouse buttons
  against a saved file, and add them to `KeyToVk`/`MouseToVk`.

## Channel names after macros

*(Built 2026-12-02 from the todo list (2.1); `SendLog::ChannelSummary` (unit tested in
`tests/SendLogTests.cpp`), the setting and the drawing in `Ui.cpp`.)*

A macro's channel was shown by colour alone (its first line's), with the hover preview for the
rest. **Show each macro's channels after its name** (Settings > Library > *How macros look*,
`"channel_tags"` in `settings.json`, off by default) adds them in words, for colour-blind
players and for macros whose first line isn't the whole story.
- **Text** (`ChannelSummary`): the channels in line order, each once, joined with " + ":
  `[Squad]`, `[Party + Say]`, `[Squad broadcast]` (a broadcast line counts apart from a plain
  squad line), `[W: Name]` (each recipient once; "Whisper" when it has none yet), an unknown
  channel (from a newer version) as it was written; past three, "+ N more". Translated (`TR`),
  including the `W: %s` abbreviation (German `F:`, French `M :`, Spanish `S:`).
- **Library tree:** in `ImGuiCol_TextDisabled` after the row's label (name, hotkey, search note,
  favourite mark), before "(advanced option)" on a blocked row. Built once with the cached row
  label (`RowLabel::Tag`, so it follows the library's changes, the language and the search like
  the label); the label's and the tag's widths are measured once per font size and kept with it.
  Drawn on the window's draw list, so the row stays the item for the click, drag and menu, and
  the sideways scrollbar reaches the end of the tag. Folders have none. Ticking the box clears
  the row labels.
- **Quick menu:** after the entry's name, in its colour (a `MenuItem` has one text colour), e.g.
  "Pull  [Squad broadcast]", in the folders, Favourites, Recently sent and the search results.
  Kept per macro (`s_MenuTags`) until the library (`s_TreeGen`) or the language changes.
- **Advanced options:** not behind the box: a display preference for everyone. **Saved files:**
  additive (one new boolean in `settings.json`; an older version ignores it). **Render-thread
  budget:** nothing new per frame while it's off; while on, the tree draws one more text per
  visible macro row (no measuring after the first frame) and the quick menu one string per entry
  drawn (as before for its labels).

## Send log

*(Built 2026-12-02 from the todo list (2.4); `src/SendLog.*` (the entries, the text and the
channel summary, unit tested in `tests/SendLogTests.cpp`), the window and the entries in
`Ui.cpp`.)*

"Did my hotkey fire?" and "why didn't it send?" in one place, instead of a toast that's gone:
- **Where:** the **Send log** window (`###chatmsg_sendlog`), opened by the **Send log** button in
  the library's toolbar (before the gear), **Send log** in the Quick Access right-click menu, and
  the error window's **Send log** button after a send failure. A normal window (size kept like the
  others, `UiFont::WindowFit`); the error window stays in front of it.
- **What's listed** (newest first, at most 50 (`kMaxEntries`), the oldest dropped): the local time
  (`14:03:22`), the macro's name when sent, how it was started (**Send now**, **Hotkey** with its
  key, **Quick menu**), its channels (`ChannelSummary` without whisper names, since the log can
  be copied into a bug report) and the result with its detail:
  - **Sent** (green) with the sender's message ("Sent 2 lines.");
  - **Failed** (red): the sender stopped, with its reason ("Line 2: chat didn't open. ...");
    either ends with "Clipboard cleared (a picture)." when a pasted line did that (an advanced
    option, "Pasting characters the code page lacks");
  - **Refused** (yellow): it never started (the game wasn't ready, a text box was open, an
    advanced option is off), with the reason;
  - **Ignored** (grey): a hotkey press that started nothing: another macro was still sending,
    its cooldown wasn't over, or it was pressed again within a second of its last send. The same
    ignored press repeated (same macro, start and reason, in a row) counts up ("Ignored x3") with
    the newest time instead of filling the log;
  - **Sending** while it runs.
  A hotkey pressed while a text box is open never reaches the addon's matching (`Hotkeys.cpp`
  ignores it), so it can't be listed; the empty log says so.
- **How it's built:** on the render thread only, from what `SendMacro` knows when a send starts
  or is refused or ignored, and from the sender's status when it ends (`PollSender`:
  `SendLog::Log::Finish` gives the newest *Sending* entry of that macro the result). The sender
  (`Sender.*`, the input path) is unchanged: it already reported every end through its status.
- **Never the text:** the message text, placeholders' values and whisper names are never kept,
  and nothing is written to a file. The log lives in memory until the game closes (cleared on load
  and unload). **Clear** empties it.
- **Copy to clipboard** copies the whole log as text, one line per entry
  (`14:03:22  Sent  "Pull" (Hotkey Ctrl+1, Squad broadcast): Sent 1 line.`), and a send
  failure's copied error ends with "Last sends (newest first):" and the last 10
  (`ErrorReport::ToText`'s new `aSendLog`).
- **Advanced options:** not behind the box: a read-only list for everyone, with nothing behind
  it that sends. **Saved files:** no change. **Render-thread budget:** an entry is added or
  finished only when a send starts, is refused or ignored, or ends (a few short strings); the
  window draws at most 50 table rows, only while it's open.

## Help menu

*(Built 2026-12-12 from the todo list (section 7, item a, "Help (?) button in the library's toolbar",
added by the owner the same day); all in `Ui.cpp`'s `DrawToolbar`.)*

- **Where:** a **?** button at the end of the library window's toolbar, just before the settings
  gear (the gear stays last). A square button a frame high, like the gear, in the same wrapping
  row (`UiFont::Row`), so it moves to the next line with the gear when the window is narrow.
  Its tooltip: "Help: report a problem, suggest a feature, read the FAQ and the wiki, or open the
  Discord post."
- **The menu** (`##help_menu`, the pop-up style of **Import and export**: `BeginPopup` and
  `MenuItem`, opened at the main window's ID level) has five entries:
  1. **Report a problem** and
  2. **Suggest a feature** open the addon's own form (since 2026-12-23: "Reports from the game",
     below);
  3. **FAQ**: the wiki's FAQ page (`kFaqUrl`);
  4. **Wiki**: the wiki's Home page (`kWikiUrl`);
  5. **Discord Post** (owner, 2026-12-28): the addon's Community Addons post on the Raidcore Discord
     (`kDiscordPostUrl`). A `discord.com/channels` address only opens for someone signed in and in
     that server, and the tooltip says so. No invite link.
  The last three are built-in addresses, opened by `Storage::OpenWebPage` (`https://` only), with a
  tooltip showing the address; nothing from the library, the settings or the game goes into them.
- **Advanced options (owner, 2026-12-12):** **not** behind the box. It's help for everyone and
  touches no input. The same five entries show with the box off (the default) and on. **Discord
  Post** (owner, 2026-12-28) is not behind it either.
- **Saved files:** no change. **Render-thread budget:** one more button per frame (and its
  tooltip while hovered); the menu's five items are drawn only while it's open.

## Reports from the game

*(Decided by the owner and built 2026-12-23 from the todo list (section 7, item u, "Send a bug report or
feature request from the game"); `src/ReportForm.*` (the rules, unit tested in
`tests/ReportFormTests.cpp`), `Storage::OpenReportForm`, and the window in `Ui.cpp`.)*

**Report a problem** and **Suggest a feature** (Help menu), and the question after an error's
**Copy to clipboard**, open a form in the addon. Its button opens GitHub's issue form in the
browser, filled in. **The addon submits nothing:** no token, no server; the player checks the
page, signs in if needed, adds pictures and submits it there.

- **What the player types** (bug): a title (an error's own text to start with), what happened,
  the steps, how often. For an idea: a title, the idea, why. All of it can be left empty and filled
  in on GitHub, which insists on the required fields.
- **What the addon fills in** (bug): the version, build, Nexus version and time (with the offset
  from UTC) always; and, each with a tick, its whole text shown and an **Edit** button: the error
  (the same text as **Copy to clipboard**), the settings the form asks for (text size, languages,
  Advanced options, the system), the setup check and the last 10 sends. After a failed send all
  are ticked; after another error the setup check and the sends are offered but not ticked; without
  an error they're ticked. An idea only carries the version.
- **Privacy:** what's on the form is exactly what goes along, and nothing leaves the PC before the
  click. No text of a macro's lines, whisper names, character or account names, or API keys are
  gathered. Names of macros and folders, and hotkeys, can be in the error, the setup check and the
  sends, and an error can quote the placeholder it's about: that's why they're shown and can be
  edited. An account name in a path is replaced by `...`. The form says everyone can read a report.
- **The fields** are the `id`s in `.github/ISSUE_TEMPLATE/`. GitHub fills in text fields only
  (its docs: "custom text fields"; players report that dropdowns and checkboxes stay empty), so
  **How often** became a text field there. The macro's lines and the pictures are never filled in.
- **The limits** (measured 2026-12-23, not signed in):

  | Step | Worked | Failed |
  |---|---|---|
  | GitHub's form address | 6,789 characters | 6,889 (error 500; 414 from about 8,200) |
  | Its sign-in page: `login?return_to=` + the address encoded again | 6,446 | 6,586 (error 500) |
  | Windows (`ShellExecuteW`, Chrome) | 6,598 | not reached |

  Encoding twice makes a line break 5 characters and a `★` 15, so the sign-in page is often the
  first to fail. The caps are **5,000** for the address and **5,500** for the sign-in address, both
  checked, with room for what a signed-in browser adds.
- **Too long:** parts go in whole, the most important first: what happened, the steps, the error,
  the settings, the setup check, the last sends. One that doesn't fit is left out and a smaller one
  after it may still go in. The form names what's missing, the button puts the **whole** report on
  the clipboard, and the error field says to paste it there. When everything fits, the clipboard
  isn't touched. **Copy it all** is there for a page that comes up empty (after signing in).
- **The address is built from untrusted text,** so: two built-in form addresses; every value
  percent-encoded, all but letters, digits and `-_.~`; control, direction-changing and invisible
  characters taken out first; no ``` in what the addon gathered (GitHub shows it as a code block).
  `Storage::OpenReportForm` opens it only if `ReportForm::IsFormAddress` accepts every character:
  one of the two addresses, known fields, each once, valid escapes, within the cap.
- **If Windows can't open it,** the report goes on the clipboard and the error window gives the
  form's plain address.
- **What the player did is kept** (in memory only) when the window is closed, until the page was
  opened: the words, the edits, the ticks and the error. Opened again from the menu, only the
  gathered texts the player didn't change are brought up to date (`ReportForm::Renew`), so nothing
  taken out comes back. A report nobody touched is gathered from scratch. A new error replaces the
  gathered parts, and the title and time unless the player changed them.
- **The setup check is run** when the form opens (as **Check now** does; its folder test is on the
  writer thread). The list in the form is taken again when the answers are back, unless the player
  changed it, is editing it, or has opened the page.
- **Advanced options (owner, 2026-12-23):** no. **Saved files:** no change. **Render-thread
  budget:** the window is drawn only while it's open; the address is made again only after a
  change; the sends are gathered once, on the click, from memory, and the setup check's text
  again only when its list was built again. No disk or network on the render thread; `ShellExecuteW` runs on the click, as for every link.

## Waiting for chat

*(Agreed with the owner 2026-12-03, from the todo list (1.3, "Wait for the player to finish
typing in chat"); `src/ChatWait.*` (the rules, unit tested in `tests/ChatWaitTests.cpp`), the
box, the setting and the log entries in `Ui.cpp`.)*

Today a macro started while the game's chat box is open (MumbleLink `IsTextboxFocused`: the player
is typing) is refused ("A text box is open in game..."). With this setting on, it's held instead
and sent once the player has finished typing.

- **The setting:** settings window, **General** tab, a **Sending macros** heading, the
  last one there: the checkbox **Wait until I've finished typing in chat**
  (off by default) and, next to it, a number box **2 to 10 seconds** (default **2**), the delay.
  Saved in `settings.json` as `"wait_for_chat"` (bool) and `"wait_for_chat_sec"` (int, clamped
  to 2-10 on load): additive. The delay box is greyed out while the checkbox is off.
- **What's held:** a macro started by **Send now** (button or the tree's right-click), a click
  in the quick menu or its search, when the setting is on and the game's chat box is open at that
  moment. **Hotkeys are never held**: while chat is open their keys are letters being typed
  (`Hotkeys.cpp` ignores them, as before). A macro linked to a text file while Advanced options
  are off is refused at once, as today, never held.
- **One at a time:** one macro may wait. Starting another (Send now, the quick menu) while one
  waits is refused with the reason ("Say hello is waiting for chat. Cancel it first."); the same
  macro again: "It's already waiting for chat." A hotkey pressed while a macro waits (chat
  closed, the delay running) is ignored and logged ("A macro is waiting for chat."), like a press
  while sending.
- **When it's sent:** the delay starts when the chat box closes and the game is in front and in
  gameplay; when the delay is over and all of that still holds, it's sent through the normal path
  (`SendMacro`, then `Sender::Start`, which checks everything again; `Sender` and `SendPlan` are
  unchanged). If chat opens again, the game goes to the background or a loading screen comes up
  during the delay, the delay **starts over** once things are back (the player always gets the
  full delay after coming back). It's sent with the rules of the place it was started from: Send
  now ignores filters, as today. What's sent is what the macro holds when it goes out (an edit
  during the wait counts). MumbleLink only says that *a* game text box is focused, not which, so
  typing in another one (the Trading Post's search) counts as chat too; the help text and the
  wiki say so. Not held while a macro is being sent (the chat box is then ours: `Sender::Start`
  refuses as before).
- **When it's dropped** (never sent, with a Nexus alert "Say hello wasn't sent: ..."):
  - **the map changed** (MumbleLink's map id differs from the one it was started on);
  - **60 s** after it was started, if it's still waiting for anything (chat still open, game in
    the background, loading). A delay already running when the 60 s pass still finishes, so a
    macro is never dropped a second before it would have gone out;
  - **Cancel** in the box;
  - the macro was deleted (or moved to the trash bin) meanwhile;
  - the setting was turned off.
  Unloading the addon drops it silently.
- **The box** (`###chatmsg_chatwait`): a small window with no title bar, sized to its text, shown
  only while a macro waits: "Say hello: waiting for chat to close..." and, once the delay runs,
  "Say hello: sends in 2 s", with a **Cancel** button. It starts at the top centre of the screen
  the first time; the player can drag it and ImGui remembers where (like our other windows). It
  uses the addon's text size and colours, and shows whether the library is open or not.
- **Send log:** one row per held macro (`SendLog::EResult::Waiting`, "Waiting for chat"), which
  becomes **Sending** when it goes out and then **Sent** or **Failed** as today, with the wait
  added to the detail ("Sent 2 lines. (Waited 7 s for chat.)"), or **Not sent** with the reason
  (cancelled, map changed, chat open 60 s, the macro deleted, the setting turned off).
- **Recently sent** (quick menu) and the cooldown count the macro only once it actually goes
  out.
- **The rules** (`ChatWait`, no Nexus or ImGui): `Hold` (the macro id, where it was started from,
  the start time and map), `Cancel`, and `Tick(facts, now)`, given whether chat is open, the game
  is in front and in gameplay, the map id and whether the macro still exists, and answering
  **wait** (with the seconds left once the delay runs), **send** or **drop** with the reason. Times
  are `ImGui::GetTime()`.
- **Advanced options:** no. It only makes sending safer and is its own opt-in, off by default.
  **Saved files:** `settings.json` gains two fields (additive). **Render-thread budget:** nothing
  while no macro waits; while one does, one `Tick` per frame (a few comparisons) and the small box.
  **Input path:** the wait is on the render thread; no new thread; `Sender`/`SendPlan` unchanged.

## Test checklists

Owner, 2026-12-02 (todo 3.1). Two windows for working through `docs/in-game-tests.md` and
`docs/screenshots.md` without tabbing out of the game. *(`src/Checklist.*`, the rules, tested
by `tests/ChecklistTests.cpp`; the windows are in `Ui.cpp`.)*

- **Only in builds made on the owner's PC,** like the frame recorder: the same
  `CHATMSG_PERF_RECORDER` define, so no published release has them. `tools\check_no_recorder.ps1`
  also looks for `Checklist::kMarker` and `FolderDialog::kMarker` in every DLL CI builds.
- **The lists come from a folder** (owner, 2026-12-21; built 2026-12-22; todo 1k), so a changed
  list needs no new DLL: `in-game-tests.md` and `screenshots.md`, by those names, in one folder.
  It can be the repository's `docs` folder or any other. **No copy is built in**: until a folder
  is chosen the windows only ask for one.
  - **Choosing it:** **Choose folder...** in either window opens Windows' own folder dialog
    (`src/FolderDialog.*`), on a thread of its own and with no owner window, so the game is never
    disabled or tied to the dialog's input: to the game it's another window in front. While
    it's open the button is **Show the folder window** (it may be behind the game). It doesn't
    change the game's current folder. Unloading the addon closes it; if it doesn't close in 5
    seconds, the DLL stays loaded until the game closes, since its thread runs our code. Windows
    loads other programs' Explorer extensions into the game for it: fine for a local test tool,
    one more reason players' features don't use it ("Import / export").
  - **Saved** as `"checklist_folder"` in `settings.json` (additive; local builds only write it).
    Only a full path on a drive or network share counts (`Checklist::ValidFolder`).
  - **Read** on the writer thread, parsing included (`Checklist::ReadLists`): each time a window
    opens, on **Reload**, and after a folder was chosen. Files aren't watched. The window shows the
    folder and when the file last changed (UTC).
  - **A file that's missing, over 1 MB, unreadable or not a whole list** (no sessions, template or
    Done section: half saved, say) is named in red with the reason. The list read before, if
    there is one, stays in use. The two files are judged apart.
  - **The list can be newer than the DLL** and name things the build doesn't have, so the reports
    say which list was used: a "List: in-game-tests.md, last changed ..." line under "Build:".
  - **Marks carry over:** they're kept by id with a hash of the text, however it was read. A check
    moved back as *(re-test)* has a new text, so an old Pass shows as changed and not as passed.
  - **The priority label** in front of a check's name (`**AV1. [P1] Opening a box.**`, owner,
    2026-12-28) shows as part of the title but is left out of the hash, so giving a check a label
    or changing it keeps its mark. It's after the id so that a build without this rule still reads
    the list.
- **What's read from them.** Tests: the sessions under
  the "Priority" headings up to "Report template", each check's id, title and text, a session's
  "needs" from the Progress table, and the template. Screenshots: the rows not yet "Captured",
  plus the retakes with their reason, in their groups. The unit tests parse the real files, so
  a change that breaks the format fails `run_tests.ps1`.
- **Behind Advanced options:** buttons under the frame recorder (Advanced tab) and two items in
  the Quick Access right-click menu, only while the box is on. A window that's already open stays
  open when the box is turned off (owner, 2026-12-20; built 2026-12-22; todo 1i), for the checks
  and pictures that need it off; once closed, it opens again only with the box on. Not saved: both
  are closed at each start.
- **In-game tests:** one folding header per session; per check Pass / Fail / Skip, Clear (the
  note too) and an optional note (500 bytes). A check marked **Pass** is hidden at once (and a session whose
  checks all passed): it moves to Done in the doc with the next update. **Show passed checks**
  shows them again (to clear a mistaken Pass); **Hide marked checks** also hides Fail and Skip
  (owner, 2026-12-02). A check moved back from Done, or one that failed and
  was fixed, starts with `*(re-test, date: why)*` after its title (`Check::Retest`) and shows a yellow **Re-test** tag. **Copy report** fills in the report template:
  the Build line gets this build's stamp, the Nexus version, the system and Nexus' and the
  addon's language (only "Game language:" is left for the tester), each id gets " ok", " FAIL", " skip" or " changed",
  and the notes follow as `[id: note]`.
- **Old notes** (owner, 2026-12-24): a note belongs to the text it was written against. Once a
  check's text changed (`Checklist::Old`), its note field is empty and the old mark is a grey line
  over the choices: `Last time: Fail (with 05e35d1): "sent twice"`. Picking a result or typing a
  note starts a new mark without it (`SetResult`, `SetNote`), so a fail's note never ends up on
  the Pass after the fix. The report leaves an old note out; it keeps `changed (was FAIL with
  05e35d1)`. A note on an unchanged check stays when its result changes. The label is what changes
  the text, so **every fixed check gets one**, with a new date or reason each time. Considered:
  dropping the old note without the grey line (the tester loses what to look for), and clearing
  it by hand in `checklist.json` (the running game would write it back).
- **Commands to run** (owner, 2026-12-13; under their step since 2026-12-23): a PowerShell command in
  a check or a session's intro is shown with a **Copy** button right under the list item or
  paragraph it's in, not at the bottom of the check (`Checklist::SplitSteps`, `Check::Steps`,
  `Session::IntroSteps`). A command that two steps need is under both. Nothing special is written
  in the list: a `` `...` `` span that is a script call or a line on the addon folder
  (`Checklist::Commands`) is enough, so put a command in the step that needs it. At most 8 per step
  and 32 per check or intro; the text of any beyond that still shows, without a button.
- **Screenshots needed:** a "taken" tick per picture, and a copy of the taken pictures' list.
- **Saved in `<addon>\checklist.json`** (`"format"` 1, local builds only, never in a release):
  per check id its result, note, the build stamp it was marked with and a hash of the check's
  text; per picture file name the same for its row. A mark whose hash no longer matches the
  list's text shows as changed (check it again); marks for ids that are gone are kept. In the
  report a mark made with another build names it (`ok (with 05e35d1)`), and a changed check keeps
  its old result (`changed (was FAIL with 05e35d1)`): neither is a result of the report's build
  (`MarkText`; AC4's old fail was once recorded as a new one, 2026-12-19). Read and
  written on the writer thread (`Storage::ReadAddonFile`, `Storage::Post` with a key), never on
  the render thread; a change is saved a second later, and on unload. A file that can't be read
  is never overwritten: the window says so and nothing is saved until it's fixed or deleted.
- **`<addon>\checklist_report.txt`** (owner, 2026-12-02): written by the same save job, after
  checklist.json: a line with when it was written (UTC), the report as **Copy report** gives it,
  a blank line and the pictures taken. A copy to read or paste after a crash, never read back
  (`Checklist::ReportFile`). Built on the render thread once per save (a second after a mark),
  not per frame. Also written while checklist.json couldn't be read (which is then never
  written): its first line says it only has the marks made since the game started. A list that
  wasn't read gets a line saying so in place of its part.
- **Stale places** (todo 1j, 2026-12-22): after moving or renaming a control, run
  `tools\check_doc_places.ps1`. It lists bold names, tabs and headings in the two lists, the wiki
  and the README that match no text in `localization/en.json` or no tab or settings heading in
  `Ui.cpp`. A hit is something to read, not always a mistake (a check's own macro names are bold
  too). `run_tests.ps1` runs its self-test, not the real docs.
- **The Screenshots needed window also runs the screenshot mode:** see the next section. In a demo
  run both lists' files (`checklist.json`, `checklist_report.txt`) stay in the real addon folder.

## Screenshot mode

Owner, 2026-12-02, decided 2026-12-22 and 2026-12-23; built 2026-12-23 (todo 1d). A demo library
and one set-up button per group of `docs/screenshots.md`, for quick retakes that look alike.
*(`src/ScreenshotMode.*`, the rules, the demo library and the set-ups, tested by
`tests/ScreenshotModeTests.cpp`; the files are in `Storage`, the windows in `Ui.cpp`.)*

- **Only in builds made on the owner's PC** (`CHATMSG_PERF_RECORDER`), English only, never in a
  release: `check_no_recorder.ps1` looks for `ScreenshotMode::kMarker`. Without the define nothing
  of it is compiled, in `Storage` either.
- **Two folders.** A **demo run** is a start that uses `<addon>\demo\` as the addon folder:
  `Storage::Init` picks it before anything is read, so every file (library, settings, backups,
  exports, imports, link files, `maps.json`, recordings) is the demo's, without the code that uses
  them knowing. It changes only at a load, never while the addon runs.
- **The player's files can't be written in a demo run.** All writes go through
  `Storage::WriteText`, `WriteJson` and `AppendText`, or use names inside `AddonDir()`; those three
  also ask `ScreenshotMode::MayWrite`, which refuses everything in the real addon folder except
  `demo\`, `checklist.json`, `checklist_report.txt` and the switch. A file outside the addon folder
  is allowed: only a link file picked by hand can be there. After the unload save `AddonDir()` is
  empty, never the real folder.
- **The switch is a file of its own,** `<addon>\screenshot_mode.json` (`"format"` 1), not a setting:
  going back has to be recorded during a demo run, when `settings.json` mustn't be written. It holds
  the mode and the window places from before.
  - **On:** the next start is a demo run, if the switch can be written and the demo folder is a
    real folder (not a link) with a library and settings that this build reads. If not: the
    player's own library, and the window says why.
  - **Running:** written before the demo folder is used. A start that finds it knows the last demo
    run never ended (a crash, or a game closed without unloading addons): own library.
  - A clean unload in a demo run writes **On** again, so the mode survives reloads until **Back to
    my own library** is clicked. That writes **Back**, at once and again at unload.
  - **Back:** own library, and the windows are put back; then the file is deleted.
  - A file that can't be read, is over 64 KB or has another format counts as no switch.
- **Window places** are ImGui's, in Nexus' own ini file, which the addon never writes. **Use the
  demo library** reads where each of our windows is (the open window, or what ImGui read from the
  ini). Back in the own library, the places are given back to ImGui, which is told its settings
  changed and saves them itself; the switch goes only after that, so a crash in between puts them
  back again. A window that had no place gets its first size.
- **Set up this group** (demo runs only; groups 1 to 4 and 6 to 9): a new demo library, the full
  set of settings a set-up decides (the same keys for every group, so nothing is left from the one
  before), the language, then the windows, over three frames. Changes made in the demo library are
  gone. A set-up is found by the group's whole heading, so a renumbered list never gets the wrong
  one; the unit tests fail when a group in the real list has none and isn't one of the two done by
  hand (5, sending in game, and 10, Pie UI). What a set-up can't do is in a line under its button.
- **The demo library** has the names `docs/screenshots.md` uses (Raids > Wing 3, `Meta trains`,
  `Meta formups`), made-up macros and a whisper recipient with a digit in the name, which no
  character can have. Its hotkeys send for real. It hides no names: the addon never shows
  the player's character or account name, only the game does (owner, 2026-12-22).
- **The Screenshots needed window opens by itself** once per demo run: with Advanced options off
  there'd be no other way to reach **Back to my own library**.
- **Advanced options:** no (owner, 2026-12-14). **Saved files:** a new file, additive, local builds
  only. **Render-thread budget:** a few compares per frame; the files are read at load and written
  on the writer thread.

## Import / export

*(Built in phase 7 part 1; `src/Exchange.*`, unit tested in `tests/ExchangeTests.cpp`.
Decisions 2026-11-20: no Windows file dialog (a modal dialog over the game is risky; the test
checklists' folder dialog, local builds only, is the one exception); exports
go to `<addon>\exports\` (never overwritten: `Name (2).json`), and the Import window lists
`<addon>\imports\`, takes a typed path, or pastes from the clipboard. Undo is an in-memory
copy of the library from just before the import, kept until dismissed, the next import, or
unload. Hotkeys are kept only if "Keep hotkeys" is ticked; it starts unticked for every
import, each time a source is loaded (changed 2026-11-22, security review: a shared file's
hotkey would send its macro on an ordinary key press). While it's ticked, the preview shows
each macro's hotkey as `Name  [key]`. Link files are never exported or imported. A Replace
keeps the existing item's id and place.

**Note where it came from** (owner, 2026-12-06): an import option, ticked again each time a source
is loaded, that puts one line at the top of every imported macro's note:
`Imported 2026-12-05 23:41 UTC from Blish HUD (Chat Shorts).` (`Exchange::SourceNoteLine`: one
whole sentence per kind of source, `Package::Kind`: an export file, a text file, the clipboard,
someone's library, Blish HUD, a share code; in the language active at the import; the time in UTC, as the
import is applied). Only the kind of source, never a file name or path. A first line that
is one of these sentences, in English or the active language, with a ` YYYY-MM-DD HH:MM UTC` time
in it (`IsSourceLine`, at most 200 bytes) is replaced, not stacked, so re-importing your own exports
keeps one line; a line of the user's own that only has a time in it is kept (review, 2026-12-06:
matching the time alone would have deleted it). A line in another language is kept below the new
one. The note is then cleaned as always (10 lines, 1,000 bytes): past the size limit its end is
cut, and a note already at 10 lines gets its last two lines joined; either way the preview marks
the macro **NOTE SHORTENED** with a count above it. Folders have no
note, and a chain's own note is imported as it is (its macros say where they came from). Not behind Advanced options: it's harmless (never sent, the line can be deleted), useful to
every player, and can be unticked for your own backups. No saved-file change: it only writes the
existing note field. Since 2026-11-23 the addon creates `imports\` and
`exports\` when it loads (`Ui::Init`), the toolbar has **Exports folder** (in its **Import and
export** menu since 2026-11-30), and the "Exported to
..." message has **Open exports folder**; the Import window already had **Open imports
folder**.)*

- **Export**: the whole tree, one folder, one macro, or a selection. The format is
  `ChatMessages.export.json` (`{ "format": 1, "saved_by": ..., "kind": "export", "root": Node }`;
  see "Saved files"). A single macro can also be
  exported as raw `.txt`.
  - **A selection** (built 2026-11-24 from the todo list): **Export some...** in the toolbar's
    **Import and export** menu, or
    right-click > Export > **Choose more to export...**, opens the **Export** window (it starts
    with the selected or right-clicked item ticked). It shows the library as a tree with a tick
    box per folder and macro, **Select all** / **Deselect all**, "N folder(s) and M macro(s)
    ticked", a file name (`Chat Messages selection` by default; `.json` is added, a taken name
    gets " (2)") and **Save as a .json file** / **Copy to the clipboard** / **Exports folder** /
    **Close**. The ticks follow the import preview's rules: a folder's tick ticks or unticks
    everything inside; ticking an item ticks the folders above it; a folder whose contents are
    all unticked is unticked (an empty folder keeps its own tick). The file holds the ticked
    items in library order, in their folders: a part-ticked folder holds only its ticked
    contents. Link files, favourites and the trash bin stay out, as in every export. No `.txt`
    here (that's right-click > Export on one macro). The ticks are ids
    (`Exchange::Pick`), so editing the library while the window is open is safe; items that are
    gone are ignored. Rules in `src/Exchange.*` (`SetPicked`, `ExportPickedJson`), tested in
    `tests/ExchangeTests.cpp`.
- **Share codes** (owner, 2026-12-22, todo 1g; `src/ShareCode.*`, `Exchange::ShareCodeText` and
  `FromShareCode`, tested in `tests/ShareCodeTests.cpp`): right-click a macro, folder or chain >
  Export > **Copy share code** copies `CHATMSG1:` and the base64 of its compact export JSON, one
  line to paste into Discord. **Paste from clipboard** in the Import window recognises it (in the
  **Macros** choice; pasted under **A whole library** it switches to **Macros**) and goes through
  the usual preview. The wiki's `Share-Codes` page describes the encoding step by step.
  - **Text only:** no link and no network. No compression in version 1, so untrusted data is never
    unpacked. The number after `CHATMSG` is the version of the *encoding*: another way to make the
    part after the `:` raises `ShareCode::kVersion`, and new addons keep reading the old ones. A
    change to the JSON inside is the saved files' `"format"` instead.
  - **Left out:** hotkeys, link files, ids, favourites, `saved_by`, `kind`, and fields at their
    default. A hotkey put in by hand is dropped on import (`ClearHotkeys`), also with Keep hotkeys
    ticked.
  - **The pack library's code** (`Exchange::LibraryCode`, part 3 of "Macro pack library") is the same with the
    pack's mark, and with the notes when the player ticks them.
  - **Notes are left out:** they're the player's own and never sent, so passing them on could
    surprise, and they cost too much room. Measured on the packs: the Heart of Thorns chains are
    1,657 to 2,485 characters without notes (three of four fit in a Discord message) and 2,377 to
    3,133 with them (none does). The message says so when there was a note. A note in a code is
    still read. A .json export keeps notes.
  - **Too long:** over 2,000 characters (`kDiscordLimit`, one Discord message) it's still copied, and
    the message says to send a file. Over 256 KB (`kMaxCodeBytes`) there's no code. No code fits
    the game's 199-unit chat line.
  - **Damaged codes** are refused as a whole: strict standard base64 (white space skipped), then
    complete JSON, so a cut-off code never imports as something shorter. There's no checksum: a
    changed character that still gives good JSON isn't noticed, but the preview shows the result.
  - Not behind Advanced options: every player can use it, nothing is sent, and it reads no more than
    the paste that was already there.
- **Import sources**: our JSON format, a share code, a raw `.txt` (becomes one macro), or a folder of `.txt`
  files (sub-folders become folders).
  - Raw text (`.txt` imports, pasted text and link files) is read as UTF-8. Bytes that aren't
    UTF-8 (an ANSI file, say) become U+FFFD, with a warning (`ChatLine::RepairUtf8`); they're
    not guessed from the ANSI code page. So the library always saves as valid JSON. For a link
    file the repair alone never writes the file back. Text over its limit once repaired (each
    byte becomes three) is refused: a `.txt` import is left out, a link file isn't read, and a
    macro whose file text would be over 256 KB isn't written to its link (a warning) (SEC-023).
  - A folder import reads at most 2000 `.txt` files and 16 MB of text (`kMaxFolderBytes`,
    SEC-025). Anything that throws while reading becomes the package's error; if `Apply` throws
    (out of memory), the library is put back from the copy made for Undo import and the error
    window says nothing was imported.
  - At most 200 warnings (`kMaxWarnings`) are kept from one file, then "...and N more problem(s)
    like these." (SEC-022). File names and typed paths go through `PathText`, which never
    throws (SEC-020, SEC-024).
- **Preview step** (always shown):
  - A tree showing the result, with the new folders, new macros and merged folders marked.
  - The user picks the target folder.
  - For name conflicts the user can choose Rename (`Name (2)`), Skip or Replace. This can be set
    per item or for all items.
  - Depth violations are flagged. Those items are blocked, or flattened to the deepest allowed
    level if the user chooses that.
  - **Flags** (added 2026-11-23, `PlanItem` and `Plan` counts): imported macros that still use
    the removed `{txt}` or `{json}` (`Placeholders::UsesRemoved`, the same name parsing as
    `Expand`) in a message or whisper recipient, marked REMOVED PLACEHOLDER (they won't send); with Keep hotkeys ticked, hotkeys with no Ctrl/Alt/Shift
    (`EHotkeyRisk::NoModifier`) or equal to one of the user's library hotkeys where both can be
    active (`Clash`, `FiltersOverlap` as in the editor, since such a key sends nothing; not the
    macro being replaced, nor anything inside a folder being replaced). **Replace never brings
    a risky hotkey** (`HotkeyCleared`, owner 2026-11-23: only on a clash, not always); a replaced
    macro losing its own hotkey is shown too (`LosesOwnHotkey`). New macros keep a flagged
    hotkey (only marked). Each flag has a row mark with a tooltip and a counting line above the
    preview; after Import, the undo line counts the replaced macros whose hotkey changed.
  - Nothing is written until the user clicks **Import**. Import can be undone once (the `.bak`
    file).
  - **Choosing items** (added 2026-11-21): every row has a checkbox, all ticked at first.
    Ticking or unticking a folder does the same to everything inside it; ticking a macro also
    ticks the folders above it. A folder whose contents are all unticked is unticked too, and a
    folder with only some contents ticked shows "[some]" and imports just those. **Select all**
    and **Deselect all** above the preview. Unticked items stay listed as "not selected" and
    aren't counted as name conflicts. The button is **Import selected**. Rules in
    `Exchange::SetSelected`/`SelectAll` (`Options::Unselected`), tested.
  - Taken names are marked **NAME TAKEN** (yellow) next to the item, with what will happen and a
    choice box.
- **A whole library** (decided 2026-11-21, from the todo list): someone else's `macros.json`
  (or `.bak`), imported as a copy. Rules in `Exchange::FromLibraryFile`, `LibraryFolderName`
  and `WrapInFolder`, tested.
  - The Import window's step 1 has two choices: **Macros** (as before) and **A whole library**.
    In library mode the imports list shows only `.json` and `.bak` files, the path box reads one
    file, and Paste reads JSON only.
  - Everything at the file's top level is put into **one new folder at the top level** (never
    the Import window's target folder), so it can't mix into the user's folders. Its name is
    editable in step 2: `From <file name>` (`From Alex` for `Alex.json`), or `Imported library`
    for a file still called `macros.json`, pasted text, or an empty name. A taken name gets
    " (2)" (folder conflicts default to Keep both, not Merge; the per-item choice box still
    offers the others).
  - **Keep hotkeys** starts unticked. Their trash bin and link files are left out, as for any
    import. Their folders are one level deeper, so the usual too-deep rules apply.
  - Not taken: their `settings.json` (text size and the trash bin setting are personal).
  - Switching modes, or closing the window, clears what was loaded; the window opens on Macros.
- **From Blish HUD** (built 2026-11-28 from the todo list; owner's choices that day): the macros
  someone made in Blish HUD's Chat Shorts module (`bhm-chat-macros`), so moving to Nexus doesn't
  mean typing them again. Rules in `src/LiteDb.*` (the file), `src/ChatShorts.*` (the mapping)
  and `Exchange::FromChatShorts`, tested in `tests/LiteDbTests.cpp` and
  `tests/ChatShortsTests.cpp` (with `tests/samples/chatshorts_macros.db`: a real file, its text
  replaced by filler).
  - **The file:** Chat Shorts keeps everything in `macros.db`, a LiteDB 5 database, in Blish HUD's
    module folder (`Documents\Guild Wars 2\addons\blishhud\chat_shorts\` unless Blish HUD's
    settings were moved). `src/LiteDb.*` is a small read-only reader of our own (no .NET
    library): page by page, slot by slot, following each document's blocks, every offset and
    length checked, at most 16 MB, 1 MB a document and 20,000 documents. Only the documents are
    read: not the indexes and not LiteDB's `macros-log.db`; a non-empty `macros-log.db` next to
    it adds a warning (Blish HUD still running or not closed cleanly: the newest changes may be
    missing). A password-protected file or another LiteDB version is refused.
  - **Where it's read from:** step 1's **From Blish HUD** choice has a **Load from Blish HUD**
    button (the usual folder, from Windows' Documents folder), and the imports list shows `.db`
    files (not `*-log.db`), for a copy from a moved Blish HUD folder; the path box takes the file
    or its `chat_shorts` folder. No **Paste from clipboard** (it isn't text).
  - **The mapping:** a flat list of macros (`chat_macros`), each pointing at its lines
    (`chat_lines`) by id. Title -> name (empty: "Imported macro"; a repeated title gets " (2)"),
    lines in the macro's order, the same 16 channels (by name or number), whisper recipient (only
    on Whisper lines), squad broadcast (only on Squad lines). Game modes from its flags ("PvE,
    WvW"; none = all). Maps: when a macro has maps, Chat Shorts ignores its game modes, so it
    becomes all modes + those maps (at most `kMaxMapIds`). Hotkey from its `key_binding`
    (`PrimaryKey` = Windows key code, `ModifierKeys` Ctrl 1 / Alt 2 / Shift 4), kept only with
    **Keep hotkeys** as for every import. `{blish}` becomes `{nexus}`; `{wp}`, `{poi}` and
    `{area}`, which this addon doesn't have, stay as typed with a warning; `{txt}`/`{json}` are
    marked REMOVED PLACEHOLDER as usual. Lines no macro points at (Chat Shorts leaves them
    behind) are ignored; a missing line, an unknown channel or more than 50 lines is a warning;
    a macro with no lines is left out. Voice commands and linked text files aren't taken
    (counted in a warning). Text that isn't UTF-8 is repaired. Each line is read once, however
    many macros take it, and one import takes at most 16 MB of line text in all, a line counting
    each time a macro takes it (`ChatShorts::kMaxLineTextBytes`, the biggest file read): past that,
    the rest of the macros are left out, with a warning.
  - **Where they go:** one new folder at the top level, **Imported** (editable in step 2, like a
    whole library; a taken name gets " (2)"), the macros in it sorted A to Z by title, no
    sub-folders (owner: flat, sort them afterwards).
  - **Advanced option?** No (owner, 2026-11-26): players moving from Blish HUD are new users, with
    the box off. **A whole library** stays behind it.
- **The trash bin is never exported or imported** (2026-11-21): exports are built from tree nodes,
  so the bin isn't in them, and while the bin holds anything, export messages, the Export submenu
  and the Export all tooltip say "Items in the trash bin (F/M) aren't exported". Importing a
  whole `macros.json` drops its bin, with a warning in the Import window.
- **Chains** (2026-12-16): exports carry chains and folders of chains under `"chains"`; the
  preview lists them under a **Chains** heading and they always go to the top of Chains, never
  merged (see "Chained macros").

## Chain packs in four languages (PR 1, the move and the scripts, built 2026-12-24)

`docs/todo.md`, section 7, item y. The meta chain packs (12 packs, 117 chains, 535 macros, 538
messages) in German, French and Spanish too, for commanders who lead in those languages. Files to
download and import: nothing changes in the addon. How the packs are made:
`tools/meta_pack/README.md`.

**Since 2026-12-25 the packs are in the macro pack library** ("Macro pack library", "Our 48 packs"),
and `packs/` is gone from this repository. Where this section says `packs/`, it's how it was before.

**Goals:** a folder per language that holds only files a player imports; game names that are the
game's own; the same steps, channels and waypoints in every language.
**Not goals:** choosing a pack from inside the addon (todo section 7, item gg), more languages, any change
to the sending code, waiting for the review of the English packs.

### Decisions (owner, 2026-12-24)

1. All three languages in one go. A later English fix is made in all four languages
   (five since 2027-01-01, with Brazilian Portuguese).
2. `packs/en/`, `packs/de/`, `packs/fr/`, `packs/es/`. The translations' files end in the language
   (`packs/de/heart-of-thorns_de.json`); English keeps `heart-of-thorns.json`.
3. The facts files move to `private/meta_pack_facts/` (the owner's PC only, never committed).
4. Boss, map and event names are the game's official ones, never translated by us. **A name with no
   official translation to be found stays English**, and is listed for the owner to check in game.
5. The imported folder says its language: **Heart of Thorns (DE)**, `(FR)`, `(ES)`. Expansion names
   are the same in every language, so without it an import would merge two languages into one
   folder. English stays **Heart of Thorns**.
6. The messages speak to the whole squad: "ihr" in German, "vous" in French, and **neutral Spanish**
   that uses neither "vosotros" nor "ustedes" ("Hay que dividirse en cuatro grupos").
7. Real accented letters. Published as machine-translated, after a second model's check; the wiki
   says so and asks for corrections.
8. Not behind Advanced options.

### Approaches (owner, 2026-12-24: A)

- **A. A full copy of the source per language (chosen).** Simplest: the builder treats a language
  as one more pack. What it costs: an English text changed later isn't noticed in the copies, so
  decision 1 is a rule to follow, not something a check enforces.
- **B. A translation file with the English beside each text.** The build would stop on an outdated
  translation. More work in the script, and every English text is written again per language.
- **C. All four languages in one source file.** One place to look, but files four times as long,
  and an outdated text isn't noticed either.

### Files

| What | Now | Then |
|---|---|---|
| Packs to import | `packs/<pack>.json` | `packs/en/<pack>.json`, `packs/<lang>/<pack>_<lang>.json` |
| Sources | `packs/src/<pack>.json` | `tools/meta_pack/src/<lang>/<pack>.json` |
| Facts | `packs/<pack>.facts.json` | `private/meta_pack_facts/<pack>.facts.json` |

The English packs are moved, not rebuilt: same bytes, same ids. A translated source has a
`"language"` and everything the English one has except `"maps"`, which only the facts script
reads. `<<wp:...>>` keeps the English waypoint name: the chat code is the same everywhere, and the
game shows each reader the name in their own language.

### The scripts (extended in place, never rewritten)

**`Get-MetaFacts.ps1`**
- **Official names** per language, added to the stored facts without reading the rest again (so the
  English facts and wiki revisions stay as they are): maps, areas and waypoints from the GW2 API
  (`?lang=`); events from its `v1/event_details.json`, matched by event id; what's left from the
  wiki's language links.
- **What was found (2026-12-24):** of the 3328 names in the eight packs up to The Icebrood Saga,
  96% have an official German, 95% a French and 96% a Spanish name. Of the 591 in End of Dragons,
  Secrets of the Obscure, Janthir Wilds and Visions of Eternity it's 54%, 51% and 74%, because the
  event list has nothing after The Icebrood Saga. Every map has its name in all three.
- The wiki refuses addresses over about 2000 characters (403), so many titles are split over several
  requests, one at a time with a pause. If it refuses one, the script stops, says so and writes
  nothing; nothing tries to get around it.
- **Compare:** a check after a game update writes to a temporary file and lists what differs from
  the stored facts (pages, waypoints, start times). The stored copy changes only when asked.
- A facts path may be a full path, so a worktree can use the main checkout's `private/`.

**`Build-MetaPack.ps1`**
- The language decides the letters allowed: plain ASCII, plus the letters in `languages.json`:
  the language's own and those the game's official names use (é and ñ in German, ö and ñ in French). All are in code page 1252. Plain quotes,
  apostrophes and spaces only.
- The chain's note is in the pack's language, with the map's official name.
- The limits stay: 199 characters a message, 100 bytes a name, 1000 bytes and 10 lines a note. A
  translation that's too long is reworded or split into another line of the same step.
- **Claude's call:** a translated pack must match the English source in its chains and steps (number
  and order), maps, pages, schedule segments, channels and each step's waypoints, or it isn't
  written. This catches a forgotten step or a wrong waypoint. It doesn't notice a reworded text.

### Accented letters on other PCs

A message is typed in the PC's code page. German, French and Spanish letters are in 1252, which
Western European Windows uses. On a PC without a letter (for example ñ on a Polish one) the line
isn't pasted, as the todo item assumed: accented letters aren't on `PasteRules`' list. It's
refused, with the offer to replace the letter with a space. That stays; the wiki mentions it.

### Checks

- `tests/PackTests.cpp`: every file in the four folders, and nothing else in `packs/`; each file's
  name and folder name fit its language; the same number of chains and steps as the English pack;
  every message typed on 1252 (English on 1251 too); all four languages imported into one library
  without a conflict. `tests/ShareCodeTests.cpp` and `tools/check_schema.ps1` get the new paths,
  and the schema check must find files in each language folder.
- A second model reads every translation against the English for meaning, names and form of address.
- In game: AS1, AS3 and AS5 get the new paths (same files, so no re-test). A new AS7 imports one
  pack per language and sends one message with accents.

### Building it: two PRs

1. **The move and the scripts** (Opus): the folders, the facts out of the repository, both scripts,
   the tests, and the wiki's `Chain-Packs` without its "don't import" table. Old links to
   `packs/<name>.json` stop working, so the wiki is published right after the merge.
2. **The translations** (written on Sonnet, checked on Opus): 36 packs, a table per language on the
   wiki with the machine-translated note and credits for the language wikis, README and CHANGELOG.
   The PR lists the names that stayed English.

The packs are downloads, so players get them at the merge, without a new release.

## Macro pack library (designed 2026-12-25; built, with ratings and sharing from the game since 2026-12-29)

`docs/todo.md`, section 7, item gg. Players share chain packs and macro packs with each other: a
separate public repository holds them, each one checked and approved before it's published, and the
addon's **Get packs** window finds, imports, updates and rates them. No server of our own: GitHub
does all of it.

**Why:** players lead with each other's callouts, not only the 12 packs made here, and get a pack
for an event, a raid or a guild without leaving the game or learning how imports work.

**Goals:** a pack is found by one word (a zone, an event, a boss, a macro's name); two clicks and the
import preview to have it; submitting needs no git; the owner can run it alone, and helpers can join
without access to the addon.
**Not goals:** a server or accounts of our own; rating or submitting without a GitHub account;
judging which of two good packs is better; sending anything to chat by itself.
**It has failed if:** something nobody approved reaches players; an update loses a player's own
changes; it costs the game frames; looking after it needs daily work.

### Decisions (owner, 2026-12-25)

1. A **separate repository**, set up so helpers can approve packs, even if none ever comes.
2. **Every pack that passes is listed**, also several for the same event. Ours are marked
   **Official**.
3. Packs for leading groups **and** for everything else (guild, roleplay, jokes, greetings), told
   apart by a type.
4. **Ratings go through GitHub:** stars clicked in the addon open a filled-in GitHub form; the
   numbers are kept in a small JSON file the addon reads, with a **Refresh** button
   (now **Check for updates**, 9). The owner asked
   for issues titled `[RATING] <pack name>`; a script counts them, not Claude (below).
5. Submitted packs are under **CC BY 4.0**.
6. Order: **the library first, then the window, then ratings and sharing from the game.**

Added 2026-12-26 (owner), before building the window:

7. **An update changes the player's folder in place**, macro by macro, with a tick for each one. What
   the player changed starts unticked and stays theirs ("Updates" below has the table). This replaces
   moving the whole old folder to the trash bin.
8. **Trash bin off:** when an update would lose something of the player's, a pop-up offers to turn the
   bin on first.
9. **Check for updates**, for all packs from the library at once and for one pack. Folders that didn't
   come from the library are never checked. There's no "Get another copy".
10. **Packs downloaded from the website count as from the library**: the published files carry the
    pack's id and version (live since 2026-12-26).
11. Each pack is updated on its own, with its own preview: **no "Update all"**.
12. **Two releases:** scheduled macros go out first, with their own audit. Nothing of the window is
    merged before that release is out.
13. The window is built in **three pull requests** ("Building it").
14. **Folders without a mark can be connected** to a pack: the window asks, the player decides
    ("Connecting a folder without a mark").

Added 2026-12-28 (owner), before building part 3 ("Rating and sharing from the game" has the details):

15. **One addon release** for ratings and sharing. The packs repository's side goes live first, and
    sharing is built before ratings.
16. A pack is submitted as a **share code** that the player pastes into GitHub's form. Attaching the file
    stays, for packs that are too big and for players who like it better.
17. **Notes** go along only with a tick that's **off at first**. The window shows how many there are, and
    lets the player read them.
18. The player types the pack's **name, description, tags and name to credit in the addon**, and the link
    fills them in.
19. The **stars can be clicked only for a pack in the player's library.** Every pack shows its average.
20. **Advanced options: no**, for both.

### Approaches (owner, 2026-12-25: A)

- **A. Library, then window, then ratings (chosen).** Every part is useful by itself, the first
  needs no addon release, and real submissions test the pack list before the addon depends on it.
  Costs: players wait longer for the window.
- **B. Window first with only our packs, submissions later.** The 48 packs reach everyone soonest,
  but no player packs until later, and the list may have to change under a released addon.
- **C. Everything at once.** One launch; the longest wait and the largest security review.

**How ratings and sharing are released (owner, 2026-12-28: A):**

- **A. One addon release (chosen).** One full audit instead of two. The form that takes a code and the
  website's rating link are live before it, and **Copy share code** is in the released addon already, so
  real submissions and the first votes come early. Costs: the share window waits for the stars.
- **B. Two releases, sharing first.** The share window reaches players sooner. Costs: two full audits.

**How a pack gets from the game to GitHub (owner, 2026-12-28: A):**

- **A. A share code, pasted into the form (chosen).** No file to find and drag. The addon does everything
  but the last click. Costs: a limit on the size, and a second way in for the check to read.
- **B. Only the file, dragged in** (the first design). Nothing to change in the packs repository, but the
  most work for the player.
- **C. The addon submits by itself.** Ruled out: it needs a server of ours, a token in the DLL that anyone
  could take out, or a GitHub sign-in in the addon with a token to keep safe for each player.

**How an update is done (owner, 2026-12-26: B):**

- **A. The whole old folder goes to the trash bin** and the new version takes its place (the first
  design). Simple to explain, but the player's reworded macros go with it, and hotkeys, favourites
  and on-screen buttons have to be carried over to new items, also by **Undo import**.
- **B. In place, with ticks (chosen).** Only what's ticked changes. A macro that's updated is still
  the same item, so its hotkey, favourite mark and button simply stay. Costs: the version the player
  has must be downloaded again, to tell their changes from the pack's.

Where the packs live: this repository was left out because write access covers a whole repository,
and here that includes the tag that publishes a DLL. GitHub Discussions was left out because nothing
there is checked before others download it.

### The repository

`Marthisdil/GW2_Chat_Messages_Macro_Packs`, public. (Claude's call: the name.)

| Path | What it is |
|---|---|
| `packs/<id>/pack.json` | The pack: a cleaned export ("Import / export" above) |
| `packs/<id>/info.json` | What the submitter wrote, and what the check worked out |
| `packs/<id>/contents.md` | Every message in plain text, written by the check, for reviewers and the website |
| `packs/retired.json` | Ids of packs taken down, with the date. An id is never used again: old votes and installed copies point at it |
| `site/` | The website: one page, no outside scripts, fonts or trackers |
| `scripts/`, `.github/` | The check, publishing, rating and form files |
| `README.md`, `REVIEWING.md`, `CLAUDE.md` | For players, for helpers, for Claude sessions |
| `LICENSE` (CC BY 4.0, `packs/`), `LICENSE-CODE` (LGPL-3.0-only, everything else) | |

- **A pack's id** is made from its name when it's first accepted (`dragons-end-fast-run`; a taken
  one gets `-2`): 3 to 60 of `a-z 0-9 -`, never ending in `-v` and a number. It never changes; the
  name can.
- **`info.json`:** `id`, `name`, `description` (at most 300 characters), `type`, `language`, `tags`
  (at most 15, 30 characters each), `author` (the name to credit), `submitter` (the GitHub account's
  number and name), `version` (1, 2, 3...), `added`, `updated` (UTC), `official`,
  `machine_translated`.
- **Types:** Metas and world bosses, Raids and strikes, Fractals, Dungeons, WvW, PvP, Squad leading,
  Guild, Roleplay, Fun and greetings, Other. One per pack. Saved as fixed keys; the addon translates
  the names and shows a key it doesn't know as Other.
- **A pack is one folder** named like the pack (one in the library, one under Chains, one under
  Scheduled, only those it needs). The check renames a single top folder to the pack's name and wraps
  anything else into a new one. It may be at
  most 5 folder levels deep inside, so it still fits the 6 levels.

- **The mark in a published file (live since 2026-12-26):** every `pack.json` says at its top level
  which pack it is:

  ```json
  "pack": { "author": "Chat Messages", "id": "end-of-dragons", "name": "End of Dragons", "version": 2 }
  ```

  The packs repository's scripts write it from `info.json`, after PackCheck (`marked` in its
  `scripts/packlib.py`), never the submitter and not `tools/pack_check/`. Its design is there, in
  `docs/superpowers/specs/2026-12-25-pack-mark-design.md`. A file downloaded from the website is then
  known as this pack when it's imported. It's at the top level, not on the folders, because released
  addons ignore a field they don't know there; on a folder they'd mark it **NEWER VERSION**. Our 48
  packs are version 2 because of it, with the texts of version 1. Checked 2026-12-26: all 48 published
  files have the right mark and the list's size and SHA-256.
- **The id is what identifies a pack:** it never changes and is never used again; the name can change.
  **The mark is no proof** that a file is real: it's untrusted text, and the id and version are checked.

### From submission to published

1. **Share a pack** is an issue form: name, description, type, language, tags, name to credit, "is
   this a new version of a pack? its id", machine-translated or not, the file
   (GitHub's `upload` field, `.json` only) or a share code (part 3: "The form takes a code" below), and
   required ticks: I made this or may share it; CC BY 4.0; it follows ArenaNet's policies and holds
   no other player's name. The form says that the upload is public at once.
2. **The check** runs when the issue is opened or edited, and answers in one comment that it keeps
   up to date: what's wrong, what was cleaned, what a reviewer will look at. The submitter fixes a
   problem by editing the issue.
3. When it passes, a **pull request** by the bot adds `packs/<id>/`. The description has the
   contents (cut to fit, `contents.md` has all) and the reviewer's points. A later edit updates it,
   and an approval already given no longer counts.
4. A reviewer **approves and merges it**, or asks for changes on the issue.
5. **Publishing** runs by itself: a release `<id>-v<version>` with the file `<id>.json`, then the
   list and the website. The issue gets a comment with the link and is closed.

**A new version** must come from the same GitHub account (by its number, so a renamed account still
counts) or the owner. **Taking down:** the author or the owner asks; the folder and the pack's
releases are deleted, and the id goes into `packs/retired.json`. Copies already imported stay with
the players; the window shows them as **No longer in the library**.

**What the check does.** Scripts in the packs repository read the form and look for what a reviewer
should see. What needs the addon's own rules is done by a small program, `PackCheck.exe`, built from
this repository
(`tools/pack_check/`) with the addon's own `Exchange`, `MacroTree`, `ChatLine`, `SendPlan`,
`Placeholders` and `Advanced`. The packs repository builds it from a **fixed commit** of `main`: at
first the one that adds the tool (the last release doesn't have it), then the newest Rel release's,
changed by a pull request after each Rel release. A setting next to it holds the newest export format
the released addon reads (3 from release 2026.12.26.0130 on, for scheduled macros; 2 before), so a pack that
passes imports in the addon players have.

| Refused | Cleaned | Shown to the reviewer |
|---|---|---|
| Not an export of ours; over 1 MB; a format newer than the released addon's | Hotkeys, link files, favourites, unknown fields | Notes (they're published) |
| Anything the import would warn about, or an empty pack | Item ids (left out: the import gives new ones) | Web addresses, and words like `Name.1234` (an account name) |
| Over 1,000 macros, too deep, or over 32 KB of names in the list (our biggest pack has 6 KB) | `saved_by`, open folders | Messages that start with `/` (a chat command) |
| A message over the chat limit, an unknown channel, `{txt}` or `{json}` | | Squad broadcasts |
| A whisper to a written-out name (a placeholder is fine) | | Characters some PCs can't type; what needs Advanced options |

Insults, selling or real-money ads, other players' names and anything against ArenaNet's policies
are refused by the reviewer; `REVIEWING.md` has the list and says to refuse when in doubt.

**Safe workflows.** A submission is untrusted text:
- The job that reads it has a read-only token. A second job, which may write, gets only its result
  file, checked again (id, lengths, types).
- Nothing from an issue is ever put into a script line: it's passed as data.
- The file is downloaded only from `https://github.com/user-attachments/files/`, one per issue, with
  a size cap.
- No secrets are stored, and actions are pinned to a commit.
- A pull request made with the workflow's own token doesn't start other workflows by itself (they
  wait for a click), so the check reports its result on the commit as a status.

### Who can do what

| | Owner | Helper (collaborator) | Player |
|---|---|---|---|
| Submit, rate, report | yes | yes | yes |
| Approve and merge a pack | yes, also their own | yes, not their own | no |
| Change scripts, forms, rules | yes | only with the owner's approval | by pull request |
| Settings, helpers | yes | no | no |
| The addon's repository | yes | no | no |

- `main` takes only pull requests with one approval, the pack check and the **reviewer check**
  passed. The reviewer check is a small workflow that runs on a review: it wants the approval of
  the owner, or of a helper who isn't the submitter. A bot's approval never counts.
- **Publishing checks again**, with the scripts on `main`: the pack check on the merged files, and
  that such a person approved the pull request. If not, nothing is published and an issue tells the
  owner. This matters because a helper can run a workflow of their own from another branch, which
  could post a passed check or approve as the bot.
- `CODEOWNERS` names the owner for everything except `packs/`, and for `packs/retired.json`, so only the
  owner takes a pack down.
- The owner may bypass the rules, on pull requests only: GitHub doesn't let anyone approve a pull
  request they opened, and the owner's own script changes are such.
- **What a helper could still do:** on a personal repository, a collaborator can edit releases, so
  they could swap a published file. The list therefore carries each file's SHA-256, made from the
  approved copy on `main`, and the addon refuses a file that doesn't match. The website is deployed
  only from `main`. A helper can also approve a bad pack: that's the trust given to them, and the
  addon still treats every pack as untrusted.

### The list and the numbers

The website's workflow writes two files next to the page, on GitHub Pages
(`https://marthisdil.github.io/GW2_Chat_Messages_Macro_Packs/`). Neither is committed: each run makes
them again from the packs, the releases and the rating issues, so there's no tally to get out of step.

- **`packs.json`:** `format` (1), `updated`, `packs`: each with `info.json`'s fields (no account
  number), `size`, `sha256`, `export_format`, `needs_advanced`, `min_addon` (only on packs with
  scheduled macros, since 2026-12-26: the first addon version that knows them), game modes, map
  ids with their English names, counts, and the tree of folder, chain and macro names (at most 32 KB
  a pack). No message text. Publishing stops with an error at 4 MB, before the addon's own limit. Measured on
  our 48 packs: 44 KB, under 1 KB a pack. With every word of the messages it would be 175 KB, so
  messages aren't searched.
- **`ratings.json`:** `format` (1), `updated`, and per id: `votes`, `average` (one decimal), `score`
  (for sorting), `comments` (how many, never their text), `downloads` (all versions of the pack
  together). It's there from part 1, with only the downloads until part 3.
- **When:** after a pack is published, after a rating, and once a day for the download counts.
  GitHub stops a daily run after 60 days with no activity in the repository; it's switched on again
  under Actions (in `README.md`).

**Website:** the same search, filters and sorting as the window, a pack's contents with all its
messages, and a download button (the release file, so it counts). Text from packs is only ever set
as text, never as HTML.

### Ratings

- The **Rate a pack** form has text fields `pack` (the id) and `rating` (a whole number from 1 to 5; GitHub
  can't fill in a dropdown from a link), and an optional comment. Title: `[RATING] <pack name>`. The link
  fills in only the id and the number; the script writes the title, so no pack's name goes into a link
  (Claude's call, 2026-12-28).
- A script reads all rating issues again each time. It counts one when the id exists and the number
  is 1 to 5, one per GitHub account and pack, the newest. The submitter's vote on their own pack
  doesn't count. The issue is then labelled and closed; a bad one gets a comment saying why, and is read
  again when its writer edits it.
- **Which issues count:** those with the label `rating`, which the form sets and a stranger can't. Whether
  one is open or closed doesn't matter. Taking the label off, or deleting the issue, takes the vote out.
- **The numbers in `ratings.json`:** `votes`, `average`, `score` and `comments` are there only for a pack
  with at least one counted vote. `score` is (the sum of its votes + 5 x the average of all counted votes)
  / (its votes + 5).
- **Finding a pack's comments:** a counted rating with a comment gets the label `rated:<id>`, cut to
  GitHub's 50 characters. **Read comments** opens the issues with that label. A search for the id would also
  find `end-of-dragons-de` for `end-of-dragons`. (Claude's call, 2026-12-28.)
- **On the website** a pack's details get the average and **Rate this pack**, and the sorting gets **Best
  rated**.
- **Not by Claude (Claude's call):** a script counts within minutes and uses no Claude usage, and
  strangers' text never reaches an AI as something to act on.
- **Best rated** uses `score`: the average pulled towards the average of all packs, as if everyone
  started with 5 such votes, so a single 5 doesn't beat a 4.6 from 40 players.
- **Comments are read on GitHub only:** the addon and the website show their number, and **Read
  comments** opens the pack's rating issues in the browser. So nobody's unchecked text gets into the
  addon. The owner and helpers can hide or delete a bad one there.
- Ratings stay with a pack over its versions. No dislikes, no votes for comments.

### The Get packs window

**Built 2026-12-26**, in three pull requests, the last one with "Updates" and "Connecting a folder without a
mark" below. What came out differently is under "As built" in each part.

Where players find it (owner, 2026-12-26):
- the **Get packs** button in the library's toolbar, just before **Import and export** (owner, 2026-12-28; the
  ways below stay: players, the overview video and the wiki know them);
- **Import and export > Get packs...**, the first item in that menu;
- right-click **Chains > Get packs...**;
- a line in the first-run welcome. ("Also in an empty library", the first idea, would almost never
  show: a first run adds the examples.)

```
Search: [soo-won            x]  Type [All v]  Language [English v]
[ ] Only for the map I'm on   [ ] Only my packs   [ ] Only packs I don't have   Sort [Most downloaded v]
[Check for updates]  2 of your 5 packs have a newer version.
+-------------------------------+------------------------------------+
| End of Dragons       OFFICIAL | End of Dragons    by Chat Messages |
|   142 downloads               | 7 chains, 37 macros    Version 1   |
|   macro "Soo-Won"             | Maps: Dragon's End, Arborstone ... |
|                               | Tags: meta, cantha, jade sea       |
|                               | > Dragon's End: The Battle for ... |
|                               |     Formup                         |
|                               |     Soo-Won                        |
|                               | [Get this pack] [Report a problem] |
+-------------------------------+------------------------------------+
 1 of 48 packs. List from 2026-12-25 14:10.
```

- **Search** as you type: name, description, author, tags, type, map names (English, and the
  addon's language from its own map list) and folder, chain and macro names. Every word must be
  found, in any order and anywhere; case and accents don't matter (`Search::Fold`). A row says what
  matched when it isn't the name.
- **Only for the map I'm on:** packs with an item for this map. **Only my packs:** those in the
  library, the ones with a newer version first.
- **Only packs I don't have** (owner, 2026-12-28): leaves out the packs **Only my packs** shows. Ticking one of the
  two unticks the other, since both together would leave nothing. Advanced options: **no**, an everyday choice.
- **Language** starts on the addon's language. When it hides everything, the window says so with a
  **Show all languages** button. The languages are the library's (`scripts/packlib.py`): en, de, fr,
  es, pt-br (2027-01-02), zh and other. The addon's language counts with its region when the library
  has that (`pt-br`), else without it (`zh-tw` is `zh`), else English.
- **Sort:** Most downloaded (at first: votes will be few), Newest, A-Z. The choice is remembered. **New**
  marks packs added in the last 30 days.
- **Marks:** Official, New, **Machine-translated**, **Uses Advanced options**, **Needs a newer
  addon** (can't be fetched), **Added**, **Newer version**.
- **Get this pack** downloads it, checks its size, SHA-256 and contents, and opens the import
  preview. Nothing is added before **Import**. It always goes into **new folders** at the top level
  (of the library, Chains and Scheduled, as needed): never merged into a folder that's there, and no
  target to pick, unlike an ordinary import. A taken name gets " (2)", and the window says so. For a
  folder without a mark it offers to connect that one first ("Connecting a folder without a mark").
- **A pack the player has** shows **Show in library** instead, with **Check for updates**, or
  **Update...** when there's a newer version. To get it afresh, delete its folder first. **Show in
  library** brings the library in front of the window, which stays open (2026-12-27).
- **The import preview shows a macro's lines** when you point at it, for every import (Claude's call):
  until now it showed only the names, so a stranger's messages couldn't be read before importing.
- **Best rated**, **Read comments** and the stars came with part 3 ("Ratings in the Get packs window"). **Report a
  problem** opens the packs repository's own form (part 1) with the pack's id filled in.
- **When it goes online:** the first time the window is opened in a session, on **Check for updates**,
  on **Get this pack** and **Update...**, and on **Yes** to connecting a folder. Never at start, never by itself. GitHub Pages lets copies
  be kept for 10 minutes (checked 2026-12-25), so a new vote or pack can take that long to show. Without
  internet the window says why and offers **Try again**.

**As built (2026-12-26, Claude's calls):**
- **The buttons are at the top of the details,** under the name and marks, not below the contents: a long pack
  would push them out of view.
- **A row's marks are on its second line** with the downloads ("Downloads: 142"), and pointing at the row
  explains them all. In the details each mark has its own tooltip.
- **The type, language and sorting are remembered, the ticks aren't:** otherwise the window could open nearly
  empty weeks later. (The third tick too: owner, 2026-12-28.)
- **"Having" a pack** (2026-12-28) is the same for both ticks: its marked folder is in the library, wherever it was
  moved. One in the trash bin, or a folder without a mark, isn't had. A pack imported while **Only packs I don't
  have** is ticked leaves the list, and its details stay with **Show in library**. When the list is empty only
  because the player has them all, it says "You already have every pack that fits." **Show in Get packs** and a
  folder's **Check for updates** clear all three ticks.
- **A pack of the player's that left the list** shows as "No longer in the library" with **Only my packs** ticked and no
  type or map chosen: only its mark is known.
- **Closing the window cancels** a pack that's being fetched, so no preview pops up later. The list still finishes.
- **The preview for a pack is the Import window** without its first two steps: no source, no target, no rules for
  taken names, no **Keep hotkeys** (always off). **Import...** while it's open starts on the sources again.
- **Only the newest version is ever imported.** The mark put on its folders comes from the list, so a file
  without one (version 1 of our own packs) gets it too.
- **The credit** in a folder's details has **Show in Get packs** below it.
- Too narrow for two columns (under 640 at the usual text size), the details go below the list.

### Updates

**Which packs are checked.** A top folder that came from the library carries a mark: the pack's id and
version. Only marked folders are checked, wherever the player moved them and whatever they're called
now. Folders the player made, and files from a friend, have no mark, unless the friend exported a
library pack: the mark goes along with it.

**Check for updates** loads the list again, so it brings in new packs too (there's no separate
**Refresh**), and says "2 of your 5 packs have a newer version". It's in the window for all packs, on
the details of a pack the player has, and on right-clicking a marked folder in the library, which opens
the window at that pack. For one pack it answers "You have the newest version (1)" or shows
**Update...**. The addon never updates by itself.

**When there's an update:** only when the list's version is **higher** than the folder's. The list can be
older than what the player has (copies are kept for 10 minutes, and a pack whose new version is still
being published stays listed with its earlier one), and an older version is never offered. Version
numbers can have gaps: 3 can follow 1.

**Update...** opens the preview: only what's ticked changes, everything else stays as it is.

| Macro | Tick at first | What happens |
|---|---|---|
| The pack changed it, you didn't | On | Updated |
| **You changed it, and the pack's is different** | **Off** | **Yours stays; tick it to take the pack's version** |
| New in this version | On | Added |
| You deleted it | Off | Stays gone |
| Taken out of the pack, you hadn't changed it | On | Goes to the trash bin |
| Taken out of the pack, but you changed it | Off | Yours stays |
| You added it, or only you changed it | Not listed | Never touched |

The wiki's **Get packs** page gets this table (owner, 2026-12-26).

- **How it knows what the player changed:** it downloads the version the player has again (old
  releases stay up) and compares three: that one, the new one and the folder. This adds one to the
  pack's download count. When that version can't be had, every macro that differs starts unticked and
  the preview says why.
- **Changed by the player** means its lines, filters, **Send one line at random** or note (without the
  line saying where it came from). A folder's or chain's own filters and note follow the same rule.
- **Always the player's, never touched:** hotkeys, favourites, on-screen buttons, folder names, colours
  and places, and a cooldown or schedule the player changed.
- Items are matched by their names inside the pack's folder. A macro the player renamed or moved away
  counts as deleted there and added by them: the pack's isn't brought back, and theirs stays. A macro
  linked to a text file starts unticked, because an update would write to the file.
- **Order in a chain** (it's the order it's sent in): the new version's. The player's own steps stay
  behind the step they followed. The new order is a row of its own with a tick, on at first. If the player put the steps in another order, theirs stays, and a new
  step goes behind the one it follows in the new version.
- **A box on the screen** whose scheduled macro is updated stays where it is, but begins again as if
  just opened. As always, nothing is sent without a click.
- **Each marked folder of the pack is a top row** in the preview (one each in the library, Chains and
  Scheduled, and any copy), compared with its own version. After **Update** they all carry the new
  version, also with rows left unticked, so the same update isn't offered again. With nothing ticked the
  button still does that.

**Nothing is lost by surprise:**
- A ticked macro the player had changed: a copy of theirs goes to the trash bin first.
- **With the trash bin off**, macros taken out of the pack start unticked too. When something ticked would
  lose a macro of the player's, **Update** asks first (owner, 2026-12-26):

  > *Your trash bin is off. 2 item(s) will be replaced or deleted for good: Formup, Soo-Won.*
  > **[Turn on the trash bin and update]** **[Update without it]** **[Cancel]**
- **Undo import** puts the library back as it was. Hotkeys, favourites and on-screen buttons need
  nothing extra: they belong to items that are still there, or are back.
- While the library is read-only (saved by a newer addon), **Get this pack** and **Update...** aren't
  offered. The search still works.

**As built (2026-12-26, Claude's calls):** the rules are in `src/PackUpdate.*`, the window in `Ui.cpp`.
- **A window of its own,** "Update a pack", not the Import window, and its button is **Update**. Pointing at a row
  shows the player's macro and the pack's, one below the other.
- **Check for updates** is a third row under the window's choices, with the count next to it. When the
  search or a choice hides a pack with a newer version (an English pack while the list shows Spanish ones, say),
  **Show them** next to the count clears them and ticks **Only my packs**.
- **The library may change while the preview is open.** The rows are made again (at most every half a second)
  and keep their ticks. If they said something else at the moment **Update** is clicked, nothing is applied: the window
  says so, and the player clicks again.
- **All or nothing:** if one ticked row can't be done, the library is put back as it was, with an error.
- **At most ten old versions** are downloaded to compare with, the newest ones: each is a download. A folder with an older one
  than that counts as "couldn't be fetched".
- **A mark inside a marked folder** is another pack or another copy: it's left alone with everything in it.
- **A chain or folder whose whole contents go** is one item in the trash bin, so it can be restored as one. A copy
  put there has no hotkey, favourite mark or link file, so restoring it can't clash.
- **A folder too deep** (the pack's folder was moved down, and a new folder would be a seventh level): its rows
  can't be ticked and say why. The rest updates.
- **A note's first line saying where it came from** is recognised by its time, in whatever language: after a change of
  the addon's language nothing looks changed by the player.
- **A cooldown or schedule** is taken from the pack with the macro's row when the player still had the old
  version's. The tooltip says so.

### Connecting a folder without a mark

Today's addon ignores the mark, so a pack imported before the window's release has none, even from a
marked file. For such a folder the window offers to connect it (owner, 2026-12-26). **Yes** puts the
mark on the folder and nothing else: from then on it's checked and updated like the others. It's a line
in the pack's details while the window is open, never a pop-up and never at start. Nothing is connected
without a **Yes**.

The details (owner, 2026-12-26):

- **When it's offered:** the folder has at least half of the pack's macros, compared by chain and macro
  name together ("Gang War > Outposts"), or folder and macro name. The folder's own name and place don't
  matter, so a renamed or moved one is found too. Measured on our 48 packs: no two share more than 4%
  this way, but up to 35% by the macro's name alone ("Formup" and "Thanks" are in nearly every chain).
- Each part of a pack (library, Chains, Scheduled) is compared with the folders in the same tree. Of
  folders inside each other one is taken: the one with more macros at the very place they have in the pack,
  then with more macros, then the innermost. (The innermost alone would take a folder of the pack that
  holds half of its macros.) A folder that fits several packs is offered for the one it fits best (Claude's call).
- **No is remembered** for that folder and that pack, in `settings.json`. The pack's details keep a small
  **Connect** button for it. There's no other way to connect by hand: a renamed folder is found anyway.
- **The version in the mark:** on **Yes** the addon downloads the newest version and up to five earlier
  ones, and takes the one that **most** of the folder's macros match, the newest if several do. It stops
  early when one matches exactly. A number without a release is a gap, not an error; at most ten numbers
  are tried (Claude's call). "Matches" is what "Changed by the player" means under "Updates".
- **Why most, not all:** with one reworded macro no version matches exactly. A wrong guess is safe: a
  macro that differs from the guessed version counts as changed by the player and starts unticked. At
  worst an update isn't offered for a macro the player had changed.
- Without internet nothing is connected, and the window says why, also when it fails halfway: the versions it
  couldn't see may fit better. In a read-only library it isn't offered, nor for a pack that needs a newer addon.
- **Get this pack** doesn't download anything while such a folder is there: **Get a new copy** appears next to
  **Yes** and **No**. After a **No** it gets the pack as usual.
- The No's are in `settings.json`, `"packs"`, `"not_connected"`: at most 200, the last ones. Those of folders that are
  gone are dropped at the next **No**.
- Which folders fit is worked out when the list or the library changes, not every frame, and only
  folders without a mark are looked at.

### Rules for the window

- The addresses are built in: the website's two files, and
  `https://github.com/Marthisdil/GW2_Chat_Messages_Macro_Packs/releases/download/<id>-v<version>/<id>.json`
  from an id and a version that were checked. An address in the list is never used.
- `packs.json` and `ratings.json`: at most 8 MB each, at most 5,000 packs; every text's length is
  capped and control, direction-changing and invisible characters are dropped; a bad entry is left
  out, not the whole list. A list with a newer `format` is refused with "update the addon".
- A pack goes through the same reading, preview and rules as a file from a stranger, whatever the
  library's check said. So does an old version downloaded to compare; the list has no SHA-256 for it,
  so it only decides which rows start ticked and is never imported.
- **What a pack's file must be** (2026-12-26): an export, not a whole library, with at most one item at
  the top of each section, a plain folder (the library's check already makes them so); its mark must be
  the id and version asked for. A file without a mark is taken: version 1 of our own packs has none.
  Anything else, and a file of a newer format, is refused.
- **Needs a newer addon** (2026-12-26) shows when a pack's `export_format` is above
  `MacroTree::kFormatVersion`, or its `min_addon` is above this version. A `min_addon` that isn't a
  version is ignored.
- **A download has a time limit as a whole** (built 2026-12-26): 60 seconds, 10 for each step, and
  stops at once when the game closes or the addon is unloaded. The GW2 API's map names get 30 seconds,
  3 for each step. All downloads run on one thread, `PackFetch`'s, which starts with the first ask.
- **Render-thread budget:** downloads and parsing on a worker thread; the search runs again only
  when the text, a filter or the list changes; closed, it costs nothing.
- **Saved files, additive:** `"pack": { "id", "version", "name", "author" }` on each imported top
  folder: an import reads it from the file's top level, or from a folder in someone's export. A folder
  of the player's that something was merged into doesn't get it. A mark whose id or version isn't valid
  is dropped, and the rest is imported as usual. **The packs repository reads this field too:** changing
  its name or place means changing the scripts there. And in `settings.json` the filters, the sorting,
  the folders the player said No to and the player's own ratings.
  `docs/macros.schema.json` gets the field.
- **Credit, as CC BY asks:** the folder's details show "From the macro pack library: End of Dragons by
  Chat Messages, version 1 (CC BY 4.0)". Exports keep the field, so the credit goes along when a
  folder is passed on (share codes leave it out, for room, but not the one made to share a pack with
  the library); PackCheck takes it out of a
  submission, the packs repository's scripts show the reviewer whose pack it came from (they look at the
  file's top level and on its top folders) and write the pack's own. It's untrusted text like any other, and a false one
  can only lead to the approved pack of that id. The note line of an import (`SourceNoteLine`) gets a
  fixed sentence for the library, without the names, because it's recognised by its exact words.
- **Advanced options:** no. It goes online only when the player opens it, everything is previewed,
  and nothing is sent. A macro in a pack that needs Advanced options stays blocked while the box is
  off, as always. The window works the same with the box off and on.

### Rating and sharing from the game

*(Settled with the owner on 2026-12-28, built 2026-12-29. "Claude's call" marks what the owner saw as a proposal,
or what was filled in while writing this down.)*

**In both cases the addon sends nothing.** It opens GitHub's form in the browser, filled in, and the player
submits it there. No token in the DLL, no server, no sign-in in the addon. The addresses are built in, and
follow the rules of "Reports from the game".

#### Ratings in the Get packs window

```
Sort [Most downloaded v]      <- "Best rated" is a new choice

LIST                              DETAILS
End of Dragons                    End of Dragons     by Chat Messages
* 4.6 (12)  Downloads: 142        Official
Heart of Thorns                   [Show in library] [Report a problem]
Downloads: 98                     Rated 4.6 by 12 players  [Read comments (5)]
                                  Your rating: * * * * -
```

- **The list** shows a star, the average and the number of votes on a row's second line, only for a pack
  with votes. The details say **Not rated yet** for the others.
- **Best rated** sorts by `score`; packs without votes come last, A-Z. **Most downloaded** stays the choice
  at first.
- **Built 2026-12-29** (`PackLibrary`: `Pack::Votes`, `ESort::Best`, `RateUrl`, `CommentsUrl`, `SetMyRating`; `DrawPackRating` and
  `DrawStar` in `Ui.cpp`). The player's stars are in `settings.json`, in `"packs"` as `"my_ratings"` (id to 1 to 5, at most 500), and
  stay when the pack is deleted.
- **Your rating** is there only for a pack in the player's library. Clicking a star opens the rating form
  with the pack's id and the number. The addon keeps the player's stars on this PC and shows them again. It
  can't know whether the form was sent, so it never says "counted". Another click changes them, and opens
  the form again: the newest vote counts.
- **Read comments** is there when the list says the pack has some.
- Nothing is added to the window's filter row or to the library's toolbar.
- **The stars are drawn as shapes,** not as a character, so they look the same in every font and text size
  (Claude's call).
- **The numbers are untrusted:** votes from 1, an average and a score from 1 to 5, whole numbers where they
  must be. Anything else counts as "no votes", for that pack alone.

#### Sharing a pack

Right-click a folder, chain or macro > **Export** > **Share to the pack library...**:

```
Share to the pack library
Pack name       [Dragon's End: fast run      ]
What is it for? [Callouts for a fast run ... ]
Tags            [meta, jade sea, soo-won     ]
Name to credit  [                            ]
[ ] Include the notes (44). Everyone can read them.   [Show the notes]
Hotkeys left out: 3. Link files left out: 1.

[Copy the pack and open GitHub's form]
```

- **The button** puts the pack on the clipboard as a share code and opens the form. The window stays open
  and says what's left to do: paste the code, choose type and language, tick the boxes, submit. Type,
  language and the ticks can't be filled in from a link.
- **What's typed** follows the library's limits (name 3 to 60 characters, description 300, 15 tags of 30,
  credit 60). A field that breaks one says so, and the button is grey until it's right. An empty field is
  fine: GitHub asks for the ones it needs. The name starts as the folder's. The name to credit is
  remembered.
- **Built 2026-12-29** (`PackShare`, `Exchange::LibraryCode`, `DrawPackShare` in `Ui.cpp`). The fields have the form's own names.
  The menu item isn't there for schedule chains: the library's check can't read their format yet.
- **The code** is an ordinary share code (`CHATMSG1:`) with two differences: the notes when ticked, and the
  mark of a library pack, so a reviewer sees that it was made from another pack. Hotkeys, link files,
  favourites and ids are left out. The line an import put at the top of a note is left out too: it's about
  the player's PC.
- **Its size:** at most **60,000 characters**. GitHub allows 65,536 for an issue, and the form's other texts
  need up to 2,500. Measured 2026-12-28 on our 48 packs with the addon's own code: at most 40,481 characters
  (`core-tyria-fr`) without notes. With notes three are over it, Core Tyria in German, French and Spanish
  (65,301 to 67,221); it has 58,349 in English, and the next biggest pack 27,389. **Tried 2026-12-28** with a
  real submission: a code of 59,981 characters arrived whole and passed the check. Longer ones weren't tried.
- **Too big for a code:** the window says so. With the notes ticked, it says whether the pack fits without
  them. The button is then **Save the file and open GitHub's form**: it saves the same contents as a
  .json file in `exports\`, opens that folder and the form, and the player drags the file in.
- **Too long for the link:** the caps are those of "Reports from the game" (5,000 characters, 5,500 for the
  sign-in page's address). Every field at its limit needs about 2,600 in German or French; Chinese has room
  for about 350 characters in all. What doesn't fit is left out whole, and the window names it with a **Copy**
  button. The order: the pack's id, the name, the credit, the description, the tags.
- **A new version:** when the folder has a library pack's mark, a tick says **This is a new version of
  "<name>"**, off at first. Ticked, the pack's id goes into the form. Not ticked, a line says that a
  changed copy of somebody else's pack has to name its author in the description. The library takes a new
  version only from the account that shared the pack.
- **A whisper to a written-out name** is refused by the library, so the window says how many there are
  before the browser opens. It doesn't block the button: the library decides.
  The same for a sound that's the player's own file (`ShareFacts::OwnSounds`).
- **One folder, chain or macro** at a time. A pack with parts in the library, in Chains and in Scheduled is
  still sent as a file from the **Export** window.
- When Windows can't open the page, the error window gives the form's plain address. The code stays on the
  clipboard.

#### The form takes a code

In the packs repository:
- **One form.** A text field **Share code** stands before the file, and neither is marked as required.
  Exactly one must be filled in; the check says so otherwise. (A second form for codes would let GitHub
  insist on the field, but two forms would have to be kept in step.)
- The field is shown as a code block (`render: text`), so GitHub changes nothing in it.
- **Strict reading, never a guess:** `CHATMSG1:`, then standard base64 with only white space skipped, at most
  65,536 characters, decoded to at most 1 MB. A cut-off or changed code is refused as damaged, and a
  higher number after `CHATMSG` as made by a newer addon. There's no compression, so nothing is unpacked.
- What comes out is a file like any other: `PackCheck`, the reviewer's points, the pull request and the approval
  are the same. Checked 2026-12-28: `PackCheck` takes the JSON out of a share code as it is.
- **A code from the released addon works too** (right-click > **Export** > **Copy share code**). It never
  holds notes or a mark.

### Our 48 packs

They moved to the packs repository (2026-12-25) as **Official**, under CC BY 4.0, ids like `end-of-dragons` and
`end-of-dragons-de`; the German, French and Spanish ones are marked machine-translated. The sources
and scripts (`tools/meta_pack/`) stay here; `Build-MetaPack.ps1` writes to a folder given to it, and
the packs repository's `scripts/import_official.py` takes the packs over from there. The rules for them
(`tools/pack_check/OfficialPacks.*`) run there on every change to a pack; here `tests/PackTests.cpp`
tests the rules on two samples (`tests/samples/official/`). `packs/` was removed here once the website
was up. The wiki's `Chain-Packs` points there and is published right after that merge, because old
links stop working.

### Building it

The plans for part 1: `docs/superpowers/plans/2026-12-25-pack-check.md` (this repository) and
`docs/superpowers/plans/2026-12-25-macro-pack-library-repo.md` (the packs repository, with the start
message for its session).

1. **The library.** (Opus: the check and workflows; Sonnet: the texts.) In this repository, one PR:
   `tools/pack_check/` and its tests (built 2026-12-25). In the new one: everything above but the rating form and its
   script; the forms to share a pack and to report one are both in it (built 2026-12-25). Then our packs
   move (a second PR here, 2026-12-25). Tried with a good, a broken and a hostile submission before it's
   announced. No addon release.
2. **The window.** (Opus.) Starts **after the scheduled macros release** (owner, 2026-12-26). In three
   pull requests, each with its tests:
   1. The list, search, sorting and downloads: `src/PackLibrary.*` (no Nexus or ImGui, unit tested) and
      the time limit in `Http`. Nothing to see yet.
   2. The window in `Ui.cpp` with **Get this pack**, the marks on folders, the credit, and the lines in
      the import preview. A new wiki page **Get packs**, in-game checks and screenshots.
      `docs/security-review.md` gets the list and the packs as untrusted inputs.
   3. **Check for updates** and **Update...**, with the table on the wiki page.

   The mark in the published files is out already, from the packs repository alone. PackCheck uses the
   addon's import and export code, so once that code knows `"pack"` (the second pull request), PackCheck
   must still leave it out of its output, at the top level and on folders, without a warning, with a
   test: otherwise the packs repository's checks fail when its pin moves. The **full audit is required**
   before that Rel release.
3. **Ratings and sharing.** (Opus.) The packs repository first, then the addon, in one release (owner,
   2026-12-28). The plans: `docs/superpowers/plans/2026-12-28-pack-library-codes-and-ratings.md` (the packs
   repository, with the start message for its session) and
   `docs/superpowers/plans/2026-12-28-rate-and-share-from-the-game.md` (the addon). The **full audit is
   required** before the release: a new address is built from untrusted text, and the list has new numbers.

### Setting it up, step by step

For the owner. Menu names as of 2026-12-25; GitHub moves them now and then. Steps 1 to 4 come first,
5 to 7 when the session asks for them.

1. **Create the repository.** github.com > **+** (top right) > **New repository**. Name
   `GW2_Chat_Messages_Macro_Packs`, description "Chain and macro packs for the Guild Wars 2 addon
   Chat Messages", **Public**, tick **Add a README file**, no licence (the session adds both).
   **Create repository**.
2. **Let the bot open pull requests.** In the new repository: **Settings > Actions > General**, at
   the bottom **Workflow permissions**: leave **Read repository contents** chosen, tick **Allow
   GitHub Actions to create and approve pull requests**, **Save**.
3. **Turn on the website.** **Settings > Pages > Build and deployment > Source: GitHub Actions**.
4. **Start its session.** Clone it next to this one, then open that folder in the app's Code tab,
   start a new session on Opus, and paste the start message Claude gives you with these steps.

   ```powershell
   gh repo clone Marthisdil/GW2_Chat_Messages_Macro_Packs "C:\Dropbox\~ Github\GW2_Chat_Messages_Macro_Packs"
   ```

   It builds part 1, makes the labels, and opens pull requests for you to merge.
5. **Protect `main`**, after the first test submission has run (so GitHub knows the checks).
   **Settings > Rules > Rulesets > New ruleset > New branch ruleset**:
   - Name `Protect main`; **Enforcement status: Active**.
   - **Bypass list > Add bypass > Repository admin**, then **For pull requests only**.
   - **Target branches > Add target > Include default branch**.
   - Tick **Restrict deletions** and **Block force pushes**.
   - Tick **Require a pull request before merging**: 1 approval, **Dismiss stale pull request
     approvals when new commits are pushed**, **Require review from Code Owners**, **Require
     approval of the most recent reviewable push** (who changed a submission can't approve it).
   - Tick **Require status checks to pass** and add the two checks the session names.
   - **Create**.
6. **Test it.** Submit a small pack with the form and follow it to the website. The session has a
   list of what to try.
7. **Quiet the mail.** In your mail program, a filter for `[RATING]` in the subject from
   `notifications@github.com`.

**When a helper comes:** **Settings > Collaborators > Add people**, their GitHub name. Send them
`REVIEWING.md`. To end it, remove them there.

### Checks

- `tests/`: `PackCheck` on good, broken and hostile files; the list reader with bad entries, wrong
  sizes and hashes, newer formats; search and sorting; every row of the updates table, also with the bin
  off and without the old version; the order of a chain's steps; that an updated macro keeps its id;
  that only marked folders are checked; that a list older than the folder offers nothing; versions with
  gaps; a mark with a wrong id or version; which folders can be connected (renamed,
  moved, a second language's pack) and with which version; that share codes and
  PackCheck's output leave `pack` out.
- In the packs repository: the scripts on made-up issues (a wrong id, `5; rm`, a second vote, the
  submitter's own vote, an attachment from another address, HTML in a name, a retired id), and that
  publishing refuses a pack approved only by its submitter or by the bot.
- Part 3, in `tests/`: the ratings' numbers out of range, the sorting, the player's own stars in
  `settings.json`; the code for the library with and without notes, that no hotkey, link file or import
  line is in it or in the file; the share address (only known fields, both caps, what's left out).
- Part 3, in the packs repository: codes that are cut off, changed, too new, too long, or next to a file; the
  label and the numbers for ratings; that a comment's text never gets into a list, a log or a command.
- In game (part 2 on): search and filters, get, import and undo, update with changed macros and the
  bin on and off (with its pop-up), a pack downloaded from the website, no internet, closing the game
  during a download, and the frame rate with the window open.

## Saving off the render thread (2026-11-27)

*(From the frame-rate review. `src/WorkQueue.*`, tested by `tests/WorkQueueTests.cpp`; used by
`Storage`, `Ui.cpp` and `MapNames`. The render-thread rules for future changes are in
`docs/performance.md`.)*

Nothing the game's frame waits for touches the disk, except reading a link file that changed.

- **One writer thread** (`Storage::Init` starts it, `Storage::Shutdown` drains it and joins it,
  last in `AddonUnload`). Jobs run in order. A job with a key replaces the waiting job with the
  same key, keeping its place in the line, so ten quick saves are one write. A job's exception is
  caught and counted (logged at unload), never fatal. Before `Init` and after `Shutdown` a job
  runs at once on the caller's thread.
- **Jobs only use `Storage`/`Backups` and what they were given:** never the tree, ImGui or
  another module's state. The render thread hands them a copy (`shared_ptr<const json>`, or for
  the library `shared_ptr<const Tree>`).
- **`macros.json`:** the render thread copies the tree a slice a frame (`MacroTree::TreeCopier`,
  about 0.25 ms of copying a frame; 2026-12-05, after X6: building the JSON there took 6 ms with
  1,000 macros), and the writer turns the finished copy into JSON and writes it (key `macros`).
  A change to the library while it's copying drops the copy, and the save is asked for again
  once the change has settled. A backup takes the same copy. Each save has a number; the render thread checks the
  result once a frame (`Storage::LastMacrosSave`). A failed save shows the error once and is
  tried again 5 seconds later. A newer-version library is still never saved.
  `Storage::SaveMacros` (unload, restore, import) copies the whole tree at once and waits for
  its write.
- **`settings.json`:** kept in memory. `LoadSettings` returns the copy (the file is read once);
  `SaveSetting` changes the copy and asks for one write (key `settings`), which copies it under
  a lock and writes it.
- **Backups:** the due check, the copy and the pruning, the folder listing and the Restore tab's
  reads are writer jobs; their results come back to the render thread under a lock.
- **`maps.json`:** written by MapNames' own lookup thread, outside its lock (a copy is taken
  under the lock), so the render thread never waits on a lock held during a write.
- **Per-frame work is cached:** what's active here (per map, mode and library change), the
  library search and the quick menu search (per text, filter, map and change), the tree's row
  labels, and the editor's shared-hotkey check. Every cache is also rebuilt at least twice a
  second, so a missed change only lasts half a second. Link files are checked a couple per frame,
  a round each second.

## Input safety (highest priority)

bhm-chat-macros sometimes leaves Tab (Target Nearest Enemy) not working. These are the likely
causes in its code (`Blish_HUD.Extended.ChatUtil` / `KeyboardUtil`):

1. It sends keys with **`SendInput`**, which goes into the *system-wide* input stream. That
   changes the OS keyboard state, and the user's real key presses can mix with the injected ones.
2. It presses **LCtrl** for Ctrl+V and Ctrl+A, then releases it after a `Thread.Sleep`. If a step
   fails, or a real key press happens in between, the game can believe a modifier is still held.
3. For whispers it presses **Tab** inside the chat box. If the game keeps focus in the whisper
   box (the code has a workaround for exactly this), later Tab presses go to the chat box instead
   of targeting.
4. Before opening chat it force-releases the user's physical Shift keys.

Rules this addon follows:

- **Never use `SendInput` / `keybd_event`.** Keys and text go only to the game window, through
  `WndProc_SendToGameOnly` (or `PostMessage` to the game HWND). The OS keyboard state is never
  touched. **One exception** (owner, 2026-12-12): the Ctrl+V of a pasted line, under the guards in
  "Pasting characters the code page lacks" below.
- **Type text with `WM_CHAR`**, not the clipboard. This leaves the user's clipboard alone and
  needs no Ctrl presses. If testing shows the game ignores `WM_CHAR`, the fallback is
  clipboard + paste with the clipboard restored afterwards. Any modifier we press is released in
  a scope guard, whatever happens.
- **Typed as code page bytes (SEC-045, 2026-12-09).** GW2's window isn't a Unicode window: a
  keyboard's characters reach it as the PC's code page bytes (Windows converts them), and Nexus'
  `WndProc_SendToGameOnly` passes our `WM_CHAR` on unconverted, so the game read a UTF-16 unit's
  low byte (č U+010D was typed as Enter). So the sender types `CodePage::ToBytes` of the text:
  the bytes a keyboard would give (East Asian code pages: two per character). A character the
  PC's code page doesn't have (★, ♥, emoji on a Western PC) can't be typed at all:
  `SendPlan::Build` refuses the line and names the characters, the editor marks them under the
  line, and the sender refuses again before typing. Only pasting with `SendInput` can send
  them (Blish HUD does): in-game session AF (2026-12-11) found no message that types them
  (`WM_UNICHAR`, `WM_IME_CHAR`) and no paste without `SendInput`, so those on the allow-list are
  pasted (below) and the rest stay refused. **Not checked yet** (code review of
  SEC-045, 2026-12-09; only a Western PC with code page 1252 was tested):
  - Windows converts an ANSI window's `WM_CHAR` with the code page of the active keyboard
    layout, and we use the PC's ANSI code page (`GetACP`). A player whose layout's code page
    differs (Western Windows with a Polish or Russian layout) may see other letters, or have a
    letter they can type refused. Never a control byte either way.
  - Windows' "Use Unicode UTF-8" option (code page 65001): every character passes and goes as
    UTF-8 bytes, one `WM_CHAR` each; how the game reads them isn't known.
  - East Asian code pages: a character's second byte can be in the ASCII range (`\`, `[`, `|`),
    sent as its own `WM_CHAR`; the game must pair the bytes, as it does for a keyboard.
  If a player reports wrong letters, these are the places to look (and the keyboard layout's
  code page the likely fix).
- **Pasting characters the code page lacks (owner, 2026-12-12; `docs/todo.md`, section 7, "Special
  characters the code page lacks", step 4's B and step 5).** No setting, and not behind Advanced
  options: it only acts on lines that can't be sent otherwise. (The one setting it has, clearing a
  picture or a file off the clipboard, is behind Advanced options: see below.)
  - **Which lines:** a message with characters `CodePage::Missing` flags, every one of them on
    `PasteRules::Allowed` (the 1,132 characters of `docs/reference/gw2-chat-characters.md`,
    "Pasted, every character": shown at the largest chat font size in session AG, none blank at
    the smallest in AG2). Anything off the list refuses the line, as before. The channel command
    (`/s `) and a whisper's recipient are still typed (a recipient with such a character is
    refused); only the message is pasted (`SendPlan`'s `EStep::Paste`, after one drawn frame).
    A pasted message may not start with `/` (`PasteRules::StartsCommand`; the game reads a
    pasted command, AG). The 199-unit limit, control characters and SEC-013's placeholder rule
    apply as for typed text (a pasted line break becomes a space, AH's E4a; a paste stops at
    199, E4b).
  - **The editor:** a red line under each such line ("This line will be pasted into chat, not
    typed: it has ★ (U+2605) ...") with a **Why?** link to the wiki (Editing-Macros, "Pasted
    lines"); characters off the list get their own red line ("... can't show in chat, not even
    pasted ..."). Preview marks a pasted message.
  - **Replacing them (owner, 2026-12-13):** that last red line ends with "Replace characters that
    can't be sent with a space?" and **Yes** / **No**, on the Lines tab and in Raw text's "Will
    send" list, for every macro (imported ones too). **Yes** turns each character it lists (not
    typable and not on the allow-list, broken UTF-8 included; never a typed or pasted one) into
    one space, then trims the spaces at the start and end; spaces inside stay
    (`PasteRules::SpacesForRefused`). Applied after the lines loop, saved like any edit (a
    linked macro's file too); Raw text is rebuilt from the lines. **No** changes nothing and
    hides the question for that macro's line until its text changes (memory only, not saved).
    A whisper's recipient isn't changed. Never when the result would start with "/" (after
    space-like characters) and the original didn't (SEC-046: `▀/w Name hi` would become a
    whisper): nothing is replaced, and the status line says why. **Advanced options:** not behind the box: it only edits
    the player's own text when they click. **Saved files:** no change.
  - **The clipboard** (`src/Clipboard.*`, sender thread): checked before the macro starts and
    again before each paste. Refused when it holds anything that isn't text
    (`PasteRules::Check`: text formats, the history and cloud marks, and what Windows 11 Notepad
    and Chromium add: "DataObject", "Ole Private Data", "EnterpriseDataProtectionId", "HTML
    Format"; only the plain text is put back; HTML with no plain text beside it is refused, SEC-081) or text over 4 M units (one exception, the
    setting below). Our text goes on owned by a
    message-only window of ours, with `ExcludeClipboardContentFromMonitorProcessing`,
    `CanIncludeInClipboardHistory` = 0 and `CanUploadToCloudClipboard` = 0; the thread handles
    that window's messages while it waits. Whenever the clipboard is emptied (our text on, the
    player's back, the clearing below), its sequence number is compared, with the clipboard open,
    with the one of what we know is on it: something copied in between is never lost (SEC-079).
    The sequence number and the owner (our window: SEC-080) are checked right before the
    press and once the paste is done: anything else changing it stops the macro (Escape, nothing
    sent). **The player's text goes back right after the paste, before Enter** (one drawn frame
    after Ctrl up): AH's E3 showed the game reads the clipboard during the Ctrl+V itself, so
    this holds the player's clipboard for a few frames instead of the whole line, and it's
    already back if a later step fails. Only if the clipboard is still ours; if it can't be put
    back, the line isn't sent. Never before the game has drawn a frame after Ctrl up, on every
    path (a stall, a stop at unload): a stalled game could otherwise still handle the queued
    Ctrl+V and paste the player's own text into the box. If no frame comes within 1.5 s, our
    line is left on the clipboard (the player's copy is lost, never pasted) and the error says
    so. While the addon unloads no frame is drawn at all, so Ctrl+V isn't pressed any more then
    (SEC-082: `AddonUnload` calls `Sender::Stop` before it stops the drawing). The Ctrl+V check uses a fresh read of the key files: every send asks for one
    (`KeyFiles::Refresh(now, 0)` in `Ui.cpp`'s `SendMacro`, right before `Sender::Start`), and the
    sender thread waits for it (`CtrlVNow` in `Sender.cpp`, up to 2 s, else refused as "still being
    read") before anything is sent, then checks Ctrl+V in that table (`GameBinds::CtrlVTaken`).
    In-game check AJ9 found that the table from an earlier read let a Ctrl+V saved just before
    the send through (2026-12-13). A read lists the InputBinds folder, looks at the files' dates
    and sizes, and parses a file again only when one changed. The game writes its keys only on **Save Bindings**, so a
    key changed without saving can't be seen. It logs once when Nexus' `InputBinds.json` can't be
    read (an addon key on Ctrl+V can't be ruled out then).
  - **Clearing a picture or a file** (owner, 2026-12-20; built 2026-12-22; todo 1g): the setting
    **Clear a picture or file from my clipboard to send a pasted line**, `settings.json`
    `"clear_clipboard"`, off by default, in the **General** tab's **Advanced** section. **Behind
    Advanced options:** rare, surprising (a send empties the clipboard) and it destroys the
    player's copy. With the box off it's hidden and does nothing, and its value is kept
    (`Advanced::ClearClipboard`). The value counts as it is when the send starts
    (`Sender::Start`'s `aClear`), for every way of sending; there's no question asked.
    - **What it clears:** only a clipboard with no text on it (`PasteRules::Clearable`,
      `Decide`): a picture, copied files, anything else. Rich text, CSV, HTML without a picture or
      a file, and a format whose name can't be read count as text (names compared without case). Text with more beside it (Excel cells,
      text from Word) is still refused, setting or not, and the error says so.
    - **When:** right before the paste, with chat open (`PasteText`), not at the check before the
      macro starts, and only once the press' own checks passed (no key held, the game in front, our
      chat box focused; made again before the press): a send that fails before that (chat didn't
      open, Ctrl+V taken, a key held) loses nothing.
      One that fails after it has still lost it.
    - **How:** `Clipboard::Clear` compares the sequence number with the one from the check while it
      has the clipboard open, so something copied in between is never lost: then nothing is
      pasted. The clipboard is read again after it, and the paste goes on as for an empty one
      (put back as empty). Later pasted lines of the macro find it empty.
    - **Told:** the send's entry in the send log ends with "Clipboard cleared (a picture)."
      ("a file", "something that isn't text"), sent or failed (`Sender::Status::Cleared`), and the
      Nexus log has one line: the kind, never the contents or the formats' names. With the setting
      off, the refusal names it and says where it is (and to turn on Advanced options first).
    - **Saved files:** additive. **Render-thread budget:** no change (the checkbox only while the
      settings are open).
  - **The Ctrl+V** (`Sender.cpp`, `PasteText`, sender thread): `SendInput` with left Ctrl down,
    V down, V up, each tagged `PasteRules::kInputTag` in `dwExtraInfo` (`Hotkeys.cpp` ignores
    tagged messages), then left Ctrl up. Right before: no key or mouse button physically down
    (`GetAsyncKeyState`, read only; up to 2 s, else abort), the game the foreground window,
    `IsGameplay`, `IsGameFocused`, `IsTextboxFocused`. Ctrl+V must be unbound in the game's and
    Nexus' key files (`Sender::CtrlV`, from a fresh `KeyFiles` read on the sender thread before
    anything is sent; refused while they're still being read). **Ctrl is held for 2 drawn frames and at least
    30 ms, at most 500 ms** (`PasteRules::Hold`): AH's E6a (Ctrl up in the same call, 1-2 ms)
    pasted nothing, E6b (2 frames, 33 ms) and E6c (50 ms) pasted; a fixed time would fail at a
    low frame rate, and the cap keeps the time short in which a key the player presses reaches
    the chat box as Ctrl+key. A game that draws no frames by then: Ctrl up, Escape, nothing
    sent. A `KeysUp` scope guard sends every key-up `SendInput` didn't take. Known limit: if the
    player presses and holds left Ctrl during the hold, our Ctrl up lets it go (Windows keeps
    one key state); the hold is a few frames.
  - **Compared with Chat Shorts** (`docs/todo.md`): only these lines, only the message, chat
    opened with the game bind, no Shift released, the game in front checked, keys checked up,
    Ctrl never left down, no image or file lost (unless the player ticked the setting above), no
    history entry, the clipboard checked before
    and after.
- **Open chat through Nexus game binds** (`GameBinds_Press/Release` with `GB_UiChatFocus` /
  `GB_UiSquadBroadcastChatFocus`), using the user's real game keys. If a bind is not set, show an
  alert telling the user to set it in Nexus. Never guess a key.
- **Never touch the user's physical modifiers.** If any modifier is physically held when a macro
  fires (for example the macro's own CTRL+… hotkey), wait up to 500 ms for it to be released.
  If it is still held, abort.
- **Don't fire** when a text box is already focused (`Mumble IsTextboxFocused`, meaning the user
  is typing), when the game is not focused, or when not in gameplay (`NexusLink.IsGameplay`).
  With **Wait until I've finished typing in chat** on, a macro started from Send now or the
  quick menu while chat is open is held on the render thread and sent later through the same
  checks (see "Waiting for chat"); hotkeys are never held.
- **Every step is verified.** After opening chat, wait (bounded) for `IsTextboxFocused`. After
  each Enter, wait for it to clear. If anything fails, close chat with a single Escape (only if
  the box is still focused, and only if we opened it: a chat box the user opened is never
  touched) and abort the rest of the macro.
- **Tab only for whispers, only inside chat.** The game needs Tab for whispers (in-game check C2,
  2026-11-25): it doesn't split `/w Name message` on a space, typed or pasted, so there's no way
  around it. Tab is only sent while a chat box is focused, and focus is verified as released
  afterwards (the Enter's wait).
- **Whispers wait for the game's boxes.** `/w ` opens the recipient box and Tab moves to the
  message box, and each takes the game a few frames: text typed sooner is lost (C1 failed on
  2026-11-25 this way: the name went in, the message didn't, and Enter sent nothing). The plan
  pauses 100 ms and 2 drawn frames after `/w `, and 200 ms and 3 drawn frames after Tab
  (`SendPlan`, `kPauseAfterWhisperCommandMs`, `kPauseAfterTabMs` and their `kFrames...`), so a
  low frame rate still gets enough time. The sender counts frames from the render callback
  (`Sender::FrameRendered`); if none are drawn for 1.5 s it closes chat and stops with an error.
  To be tuned in game.
- **Leftover text is cleared first.** The game keeps what was typed in a chat box closed with
  Escape, and our text went after it: `/s test 1` was no longer at the start, so it wasn't a
  command, and `leftover/s test 1` went to the channel the box was on (in-game check B4,
  2026-12-03). A whisper would have gone out in the open. So the first time a macro opens each
  box (chat, squad broadcast), the plan presses **End** and then **Backspace** 200 times (more
  than a line's 199), in 4 chunks of 50, each followed by a drawn frame (`kClearBackspaces`,
  `kClearChunk`, `EStep::KeyEnd`, `EStep::ClearBox`). Only while the box is focused; no Ctrl, no
  clipboard (Ctrl+A was ruled out: a posted Ctrl doesn't reach the game's key state, and we
  never press modifiers). After our own Enter the box is empty, so later lines skip it.
- **One macro at a time** runs on a dedicated sender thread. Triggers that arrive while a macro
  is sending are ignored. A 50 ms gap is left between lines (bhm uses 20 ms; to be tuned in game).
  Unload waits for the thread to finish.
- **Keys reach the game on its own window thread.** The sender thread posts a private message
  (`RegisterWindowMessageW`) to the game window. Our WndProc hook runs the queued step there,
  calls `WndProc_SendToGameOnly`, and consumes the message; every other message passes through
  untouched. Key presses are sent as `WM_KEYDOWN`, `WM_CHAR`, `WM_KEYUP`. At most one Escape is
  sent per macro, because Mumble lags a frame and a second Escape would open the game menu.
- The step sequence is built by `src/SendPlan.cpp` (no Nexus code, unit tested) and executed by
  `src/Sender.cpp`. In-game checks: `docs/in-game-tests.md`.
- **Hotkeys are built in (decided 2026-11-20), not Nexus InputBinds.** Each macro's hotkey is
  set in the macro editor ("Set...", then press the key) and saved in `macros.json` as text
  (`"hotkey": "Ctrl+Shift+F1"`), so it travels with import/export. A macro has no hotkey until the
  user sets one. Rules (`src/Hotkey.*`, unit tested; `src/Hotkeys.*` reads the presses):
  - Presses are read in a WndProc hook and **never blocked or changed**: the key still reaches the
    game. The user picks keys they don't use in game; plain letters and numbers get a warning.
  - **GW2's default keys** (built 2026-11-23 from the todo list, the "fallback" option): when a
    hotkey is one of the game's default binds (`src/GameKeys.*`, tested in
    `tests/GameKeysTests.cpp`: about 90 combos from the GW2 wiki's Options page, PC with a US
    keyboard, checked 2026-11-23), the editor says so in yellow ("In GW2's default keys, F1 is
    \"Profession skill 1\"...") and that the user's own keys may differ. Exact matches only
    (Ctrl+1 isn't Weapon skill 1). Plain Tab, Enter, Space and Backspace aren't listed: they're
    refused anyway. It replaces the plain-letters warning for those keys; other plain letters and
    numbers still get it. Since 2026-12-03 it's only the fallback: the player's own keys come
    from their files when they can be read (see "Game keys").
  - Keyboard keys plus Mouse 3, 4 and 5, with Ctrl, Alt and Shift. Refused: left/right mouse,
    Escape, modifier keys alone, and plain Tab, Enter, Space and Backspace.
  - **Mouse 3/4/5 need Ctrl, Alt or Shift** (decided 2026-11-21, from the todo list): plain mouse
    buttons are often dodge or a skill, so they'd send a macro by accident. A plain mouse hotkey
    saved by an older build is kept in `macros.json` (`Hotkey::KeepOnLoad`, no load warning) but
    never fires (`Hotkey::Fires`); the tree shows `[Mouse 4: off, needs Ctrl/Alt/Shift]`, the
    editor shows it in red with a note to change it, and the quick menu doesn't show the key.
    Ctrl/Alt/Shift + left/right click stay refused (they do things in GW2). Decided for good by
    the owner on 2026-11-23 (todo list): never left or right mouse, with or without a modifier,
    as a safety measure; the README and the wiki say why.
  - Ignored: auto-repeat, a focused game text box (Mumble), ImGui text input in any addon
    (`WantTextInput`), and outside gameplay.
  - The window thread only queues the press. The render thread matches it against the tree and
    starts the sender. A hotkey set on more than one macro sends nothing and shows an alert.
  - **Cooldown** (built 2026-11-23 from the todo list): each macro has a cooldown, 0 to 600
    whole seconds, **off (0) by default**, saved as `"cooldown_sec"` in `macros.json` only when it's
    on (exported and imported with the macro). Longer values are cut to 600 and anything else is
    dropped on load, each with a warning. It counts from the **start** of the macro's last send,
    from anywhere, but **only the hotkey waits**: Send now and the quick menu always send (the
    user chose them on purpose). On top of that, a **1 second guard** after any send of the macro
    ends stops a bounce or a second press from sending it twice, cooldown or not. A press that's
    ignored by the cooldown shows **one** Nexus alert per cooldown ("Say: cooldown, wait 3 s."),
    later presses are silent; the guard alone is always silent. A failed send starts no cooldown,
    only the guard. The editor has a **Cooldown:** box under the hotkey row and shows "(N s left)"
    while it runs. Rules in `src/Cooldown.*` (no Nexus or ImGui, tested by
    `tests/CooldownTests.cpp`); times are `ImGui::GetTime()` and aren't saved (a reload clears
    them).
  - A hotkey send that fails shows a Nexus alert, since the library window may be closed.
  - Only the addon's own window keybinds (show/hide the library, open the quick menu) stay Nexus
    InputBinds (`"(null)"`).

## Typing in our text fields (2026-12-12)

The owner found that our ImGui text fields (a new macro's title, a note in the In-game tests
window) sometimes lost a key typed fast, while the game's chat and other programs didn't. The
cause is in Nexus (v2026.12.8.1165, the release at the time): its WndProc hands each `WM_CHAR` to
ImGui (`io.AddInputCharacterUTF16`) on the game's window thread, without a lock, while the render
thread draws the frame from the Present hook. ImGui 1.80's `EndFrame` empties the character
queue (`InputQueueCharacters.resize(0)`), so a character that came after our text field read
the queue, but before the frame ended (other addons and Nexus' own windows draw in between), was
thrown away. Nexus' own source already queues them for the render thread (`PushInput` and
`FlushInput` before `NewFrame`, 2026-11/12), not yet released. So every addon's text fields can
lose characters; ours lose more the more is drawn after them.

The workaround (owner, 2026-12-12; not behind Advanced options: a fix nobody sees):

- **Only `WM_CHAR`, only for our fields.** `src/TextInput.*` registers a WndProc hook (after
  `Hotkeys`, so our other hooks still see every message). While the gate is open it takes
  `WM_CHAR` (a UTF-16 unit, 1 to 0xFFFF, as Nexus takes) into a single-producer queue and
  returns 0. Nexus stops `WM_CHAR` while any ImGui text field has the keyboard, so the game
  never got these. An addon whose hook comes after ours no longer sees them either, only while
  our field is typed in. A full queue (256) passes the message on, the way it went before.
- **The gate.** The render thread opens it once a frame (`TextInput::BeginFrame`, the start of
  `AddonRender`) when the last frame saw one of our fields with the keyboard (`Watch` around the
  render callback, the options page and the Quick Access menu: the active item was drawn during
  our draw and is a text field) and that field is still active. The window thread closes it at
  once on any mouse button press and when the game loses focus; a frame that looked before such
  a stop can't open it again. Enter, Escape and Tab don't close it (code review, 2026-12-12):
  Enter keeps a multiline field active, and the characters after it, sent the other way, would
  overtake the queued ones; Nexus eats `WM_CHAR` for a frame after a field ends anyway, and the
  next frame closes the gate when the field is gone.
- **One feeder, and never stale.** While characters still wait in the queue, `WM_CHAR` keeps
  being taken even with the gate closed (`TextQueue::Taking`), so they keep their order and
  only the render thread hands characters to ImGui (Nexus does it from the window thread
  without a lock; two threads at once could break ImGui's queue). Nothing is taken when our
  render callback hasn't run for 250 ms (`kFreshMs`: Nexus' UI hidden, the game minimised), so
  typing can't vanish into a queue nobody empties.
- **Handing over.** `BeginFrame` pops the queue into `io.AddInputCharacterUTF16` (render thread,
  after `NewFrame`, before any of our fields is drawn), so the characters wait in our queue, not
  in ImGui's, until a field reads them. A field on the options page or in the Quick Access menu
  reads them later in the same frame.
- **Not covered.** Backspace, the arrows and other keys go to ImGui as key states, set by Nexus
  on the window thread: a press and release inside one frame can still be missed. The addon
  doesn't touch those.
- Once a Nexus release queues characters itself, this changes nothing (we take them before it
  sees them) and can be removed. In-game session AK checks it.

## Policy note

Raidcore's guide quotes ArenaNet's macro policy ("one user action may lead to one game action"),
and Raidcore has a "Macro Usage" label. Sending several lines from one key press is how bhm
works and is what the user wants. When registering with Raidcore, mention the multi-line
sending.

**Checked 2026-11-23** ([Policy: Macros and Macro Use](https://help.guildwars2.com/hc/en-us/articles/360013762153-Policy-Macros-and-Macro-Use)):
attended macros are allowed if they give no unfair advantage; unattended ones never are. The
examples of what isn't allowed are all gameplay (skills, skill chains, farming, events, several
accounts, bots), and each macro should be a single action that needs the user to start it
again. The addon fits that: the user starts every send, one press sends the macro once, and it
only types chat. So that users know, the policy is linked:
- on the options page, under the version and build (`kMacroPolicyUrl` in `Globals.h`, opened by
  `Storage::OpenWebPage`, which only opens `https://` addresses built into the addon), with a
  line saying the addon only sends messages the user starts and mustn't automate gameplay;
- in the README ("Macro use and ArenaNet's policy") and the wiki's
  [ArenaNet's policies](https://github.com/Marthisdil/GW2_Chat_Messages/wiki/ArenaNet-Policies)
  page (the macro and third-party program policies, what the addon is and isn't for, and the
  disclaimer).
The options page also links the repository (`kRepositoryUrl`).

## Versioning

*(Decided 2026-11-21.)*

- Format: **`YYYY.MM.DD.HHMM`**, numbers only, the date and time the version was set, **both in UTC** (24-hour; the date is the UTC date too,
  so late-evening US releases carry the next day's date). Example: `2026.11.21.1412`.
- **Numbers only (owner, 2026-12-09):** until 2026.12.09.0548 the text form ended in the channel
  (`2026.12.09.0548.Rel`). From the next release on, the channel (`Dev`, `Beta` or `Rel`) is kept
  apart in `src/Version.h` (`CHATMSG_VER_CHANNEL`): it decides what "What's new" shows, ends the
  changelog heading (`(Rel)`) and makes Dev and Beta releases GitHub pre-releases, but it's never
  in the version text. Older texts with a suffix (in `saved_by`, language files, `notes_seen`)
  are still read: `ReleaseNotes::ParseVersion` takes any suffix.
- `tools\set_version.ps1 [-Channel Dev|Beta|Rel]` sets it to now and writes `src/Version.h`
  (plain `#define`s), used by `Globals.h` and by the `.rc` file. Run it once per release and
  commit the header.
- Nexus gets the four numbers (`AddonVersion_t`: 2026, 11, 21, 1412; each fits 16 bits). The
  text form is shown in the Nexus log, the library window, `{nexus}` and error reports.
- The DLL's version resource (Properties > Details): File version and Product version are the
  text form, the fixed file version is the four numbers.
- **Build stamp** (added 2026-11-21): the version is set per release, so test builds in between
  share it. Every build therefore also carries a stamp, written fresh before each build by
  `tools\build_stamp.ps1` (a pre-build step; the header lives under `build\`, never committed):
  git's short SHA, `+changes` if tracked files had uncommitted edits (untracked files don't
  count), and the UTC build time, e.g. `db84a1e+changes, 2026-11-21 19:20 UTC`. Shown in the Nexus
  log (`Loaded 2026.11.21.1412 (build ...).`), under the version on the options page, in the
  error report's first line, and as **Comments** in the DLL's Properties > Details. `{nexus}`
  stays the version only (it goes into chat). Without git the commit is `unknown`.
- **GitHub release tags** are the numbers only (`2026.11.21.1412`): Nexus' updater ignores tags
  with a suffix, and the tag must match the DLL's version or Nexus keeps re-downloading it. `Dev`
  and `Beta` builds are published as GitHub pre-releases (Nexus offers those only to users who
  allow pre-release updates for the addon); `Rel` builds as normal releases.
- **Which channel (owner, 2026-12-07):** releases for players are `Rel`, starting with the first
  public release. Test
  builds between them are `Dev` pre-releases, with a higher version than the last `Rel` (the
  date does that). `Beta` isn't used for now: under `docs/security-audit.md` every Beta needs
  the full audit, which is too much for test builds.
- **Releases are built by CI** (owner, 2026-11-27): pushing the tag on a merged commit runs
  `.github/workflows/release.yml`, which builds, tests, uploads the DLL to VirusTotal and
  publishes the release with the changelog section, the DLL's SHA-256, the scan's result and
  link, and the build stamp. More than `VT_MAX_FLAGS` engines (default 3) flagging it, or a scan
  that doesn't finish in 20 minutes, saves it as a draft for the owner to check and publish.
  Setup, the false-positive steps and reuse in other projects: `docs/virustotal.md`.

## Broadcast targets, hotkey overview and pasted lists (designed 2027-01-01)

Four items from `docs/todo.md`: 1a a and b (one PR), 1a c and 3 g (a PR each). All are built (2027-01-01). None
of them goes behind **Advanced options**: the first two are choices on a line that already
broadcasts, the overview only reads what's set, and a pasted list is an ordinary import with a
preview. **Saved files:** no change in any of them.

### Broadcast to a subgroup (todo 1a a, built 2027-01-01)

**Why:** a commander can put a message on the screen of one subgroup only.

**What the game does** (owner, in game, 2027-01-01, as commander and as lieutenant, alone in the
squad), typed into the squad broadcast box:

| Typed | Result |
|---|---|
| `/1 test` | "Incoming Broadcast", then `Subgroup: test`. The `/1` isn't shown |
| `/sg test` | An ordinary `[P]` message to the player's own party, not a broadcast (owner) |
| `/squad test` | An ordinary `[Squad]` chat message, not a broadcast |

So the targets are the whole squad (nothing in front, as today) and `/1` to `/15`. "My subgroup"
(`/sg`) is left out, because it isn't a broadcast. Only `/1` was
tried; the other numbers, other game languages and who sees it in a full squad are in-game checks.

**Approaches:** the target is written in the message, `/3 Move to B` (chosen). The sender already
types a broadcast line's message as it is, so older versions, exports, share codes, Raw text
(`/d ! /3 Move to B`) and link files work without a change. A saved field of its own was turned
down: it costs more, and an older version would ignore it and broadcast to the whole squad.

**Rules** (one parser in `ChatLine`, tested):
- A target counts only on a Squad line with **Broadcast** ticked. It's `/` and 1 to 15 at the very
  start of the message, without a leading zero, followed by a space or the end of the message.
- It's read from what the player wrote, before placeholders are filled in. A value never makes one.
- A line with only a target counts as empty and isn't sent.
- **When the player can't broadcast**, the target and its space are taken out, and the line goes out
  as an ordinary squad message, as today. The whole squad sees it.
- **A pasted line** (characters the code page lacks): the target is typed, then the rest is pasted
  after a drawn frame, like a channel command today. The rest still can't start with `/`.
- **Split a long line** repeats the target on the second line and counts it in both.
- The 199 character count stays on the whole text, target included.

**Editor:** a dropdown next to **Broadcast**: **Whole squad**, **Subgroup 1** to **Subgroup 15**. It
writes, changes or removes the `/3 ` in the message, which stays visible there, and it follows what's
typed by hand. Unticking **Broadcast** or picking another channel takes the target out. "Will send"
says `(broadcast to subgroup 3)`.

**As built:** `ChatLine::TargetIn` is the parser, `BroadcastTarget` asks it for a line, and `SetSubgroup`, `SetBroadcast` and
`SetChannel` are the editor's choices. `SendPlan::Build` works out each line's parts (what's typed first, and the message) once.
- **A value that would make a target is refused**, as one that starts a command is (SEC-013): in `/{random 1 5} hi` the `/` is the
  player's, but the game would still read the number. `ValueMakesTarget` looks at the whole first word and the character that
  ends it. The macro isn't sent, whether or not the player can broadcast, and the error says to pick the subgroup.
- "Only a target" includes spaces after it: `/3   ` is empty. **Whole squad** takes out a second target behind the first too.
- Everything else that starts with `/` is sent as it's written: `/0`, `/16`, `/01`, `/3rd`, or a space in front of `/3`.
- Preview writes `[Squad] Subgroup: test`, as the owner saw it in game. The `[Squad]` tag in front is a guess (check E2).
- **Replace characters that can't be sent with a space?** keeps the target, and never brings a `/` right behind it or makes a target
  (`/3`, a character that can't be sent, then text: the line stays as it is).
- A macro that sends one line at random never picks a line with only a target.

### Broadcast as a lieutenant (todo 1a b, built 2027-01-01)

**Why:** lieutenants can broadcast (owner, in game, 2027-01-01: the same results as a commander),
but MumbleLink only says who is the commander, so their Broadcast lines go out as squad messages.

**Approaches:** a tick box the player sets (chosen). Pressing the broadcast key and looking at what
opens was turned down: a box that opens late could take text meant for another one, and every plain
member would wait for the 750 ms limit on each broadcast line.

- **Settings**, with the sending settings: **I'm a lieutenant: broadcast too**. Off at every start
  of the game: it's never saved, so it can't be forgotten. The **Broadcast** tooltip names it, and
  Check my setup says when it's on.
- While it's on, `SendPlan` gets "can broadcast" where it gets "is commander" today, in the sender
  and in Preview. Nothing else about opening the box changes.
- If the box doesn't open, the macro stops as today, and the error also says to untick the setting
  when you're no longer a lieutenant.
- **Not known:** what the key does for a plain member (not tested; the owner decided on 2027-01-01
  not to wait for it). If it opens ordinary chat, a member with the box ticked would send the line
  to the channel chat is on. The tooltip therefore says to tick it only while you're a lieutenant,
  and an in-game check covers it.

**As built:** `Sender::SetLieutenant` holds it in memory, and `Sender::Init` turns it off. The tooltip of the setting says it in
other words: tick it only while you're a lieutenant. Ticking or unticking it closes an open Preview, which showed the lines as they went
out before. Check my setup's line is OK, not a Note: it's a choice, not a fault.

**PR for both:** the input path, so Opus high, with `/code-review` high.

### Hotkey overview (todo 1a c, built 2027-01-01)

**Why:** a hotkey is only seen on its own macro, or by searching for its key.

```
Hotkeys                     [ ] Only problems   [Copy as text]
Key      Macro         Folder     Sends to         Works in
Ctrl+1   Stack on tag  WvW        Squad broadcast  WvW
Ctrl+2   Thanks        General    Say              Everywhere
   ! Also on "Regroup", active in the same place
```

- A window like the send log, opened from the same place. Every macro outside the trash bin that has
  a hotkey, mouse buttons included. Click a column to sort by it, and a row to open its macro.
- **Problems** under a row, in the words the editor uses: a mouse button without a modifier, another
  macro active in the same place, a Nexus keybind, a game key, another program's Windows shortcut.
  The checks are shared with the editor and Check my setup, not written a third time.
- **Copy as text:** one row per hotkey, for a guild note or to print:
  `Ctrl+1  Stack on tag  [Squad broadcast]  WvW`. It follows the sort order and **Only problems**.
- An empty library says how to set a hotkey.
- **Render-thread budget:** the rows are cached on `s_TreeGen`, the key files and the language, and
  worked out again when something changes, and every 2 s while the window is open. Nothing runs while
  it's closed.
- **Left out:** showing it on the screen while playing (stays an idea in the todo list).

**Approaches:** a window of its own (chosen), not a tab in Check my setup (that one is for problems,
this one is for daily use) and not a column in the library (no room, and no sorting by key).

**As built:** `HotkeyList.*` has the rows, the sorting, the text and all the checks (`Problems`, `Words`); the editor and
Check my setup use them too. **Hotkeys** is in the library's toolbar and the icon's menu, each after **Send log**.
- The problems use the editor's sentences, in red when the hotkey sends nothing (there or everywhere), else yellow. The
  editor's hint that plain letters are usually game keys isn't listed: it's a guess, not a clash.
- **Works in** counts the folders' filters too, and says **Nowhere** when they never meet.
- A whisper's name is never shown or copied. One line names at most 10 other macros.
- The rows are worked out again at once when something they depend on changes, and every 2 s (`kHotkeysRefreshSec`),
  so Windows is asked about its shortcuts again. Macros on one hotkey are never compared in pairs: `SameKey` sorts them by
  game modes and map first (SEC-098: thousands on one key made the game stand still).

### Paste a list, get macros (todo 3 g, built 2027-01-01)

**Why:** a new player who keeps callouts in Notepad or Discord has them as macros at once. Today
pasted text or a `.txt` file becomes one macro with many lines, 50 at most.

- **Where:** the Import window, under **Macros**. When the text that was pasted, or the one `.txt`
  file that was loaded, has two or more lines that aren't blank, a choice shows above the preview:
  **One macro with all lines** (the default, as today) or **One macro per line**. **New** >
  **Paste a list...** opens the window with the second one chosen. Changing the choice rebuilds the
  preview from the text already read.
- Share codes, `.json` files and folders of `.txt` files don't get the choice.
- **Each row:** blank rows are skipped. **Take off bullets and numbers** (on) removes one `-`, `*`,
  `•` or `–`, or a number with `.` or `)`, when a space follows; so "3 adds left" stays whole. Then
  the row is read as in Raw text (`/d ! Stack`), and a row with no message is skipped.
- **Names:** the first words of the message, up to 40 characters, cut at a space where there is one,
  then `CleanName`. A name that's already in the list gets ` (2)`, ` (3)`. Names that clash with the
  library are handled as in any import.
- **Limits:** the 256 KB of one pasted text, and 500 macros. The preview says how many rows were
  left out. A row too long for chat is imported and marked, as everywhere else.
- No hotkeys. The note says where it came from, and **Undo import** takes all of it back.

**Approaches:** a choice in the Import window (chosen: paste, preview, target folder and undo are
there already), not a window of its own with a text box, which would need all four again.

**As built:** `Exchange::FromList` splits and names (`TakeOffMark`, `ListMacroName`). A package read from one text keeps that
text (`ListText`), and `ReadAs` reads it again the other way; the Import window calls it only when a choice changes.
- The mark is taken off after spaces in front of it too, and the spaces after it go along. Only one mark goes: `1. - a` is `- a`.
- Spaces at the start of a row are left out, ticked or not, so an indented `/d ! Stack` is a squad broadcast too.
- A pasted text that starts with `{` is JSON only when a name in quotes or `}` comes next: a list can start with `{time}`.
- A list with only one line that isn't blank gets no choice, and becomes one macro as always.
- The choice stays while the window is open, and is back on **One macro with all lines** the next time. **Paste a list...** starts the
  window again: a preview that was open closes (nothing of it was added).
- The import preview now marks a macro with a line over 199 characters, **TOO LONG**, for every kind of import: until now
  only the editor did. A line with placeholders is marked only when it's too long whatever they're filled in with
  (`Placeholders::LeastLength`).

## Implementation phases (one small PR each)

1. Scaffolding: submodules, VS project, CI, an addon that loads and shows an empty window. *(done)*
2. Data model, JSON storage, tree editor (create, rename, delete, drag-drop, depth limit). *(done)*
3. Macro editor: fancy and raw modes, parser and serializer, character count. *(done)*
4. Sender: the safe input pipeline (focus, `WM_CHAR`, verification), test button. *(done; not yet
   tested in game)*
5. Per-macro hotkeys, Quick Access and pop-up nested menus, game-mode and map filters. *(done;
   not yet tested in game)*
6. Placeholders, with a cached GW2 API map-name lookup. *(done; not yet tested in game)*
7. Import/export with preview, `.txt` import/export and link-file sync. *(done; not yet tested
   in game)*
8. Text size setting for the addon's windows (Nexus' fonts). *(done; not yet tested in game)*
9. Error window: every error in its own window with OK and Copy to clipboard. *(done; not yet
   tested in game)*
10. Trash bin (with its setting) and the character counter under the message box. *(done; not
    yet tested in game)*
11. Search box, importing a whole library, and mouse hotkeys needing a modifier. *(done; not yet
    tested in game)*
12. "Only active here" filter in the library and a search in the quick menu. *(done; not yet
    tested in game)*
13. Languages: English, German, French, Spanish and Brazilian Portuguese built in, Nexus' language followed, extra
    language files from the localization folder. *(done; not yet tested in game; the German,
    French, Spanish and Portuguese texts need a native speaker's review)*
