# Security review guide

Read this before a security review or a `claude-security` scan of this repository. It says what
to scan, where untrusted data comes in, which bug classes matter here, and how patches must look.
`CLAUDE.md` holds the project rules; they win over any suggested fix.

## Scope

- **Scan:** `src/`, `tests/`, `tools/` (PowerShell, and the C++ in `tools/pack_check/`), `.github/workflows/`.
- **Don't scan:** `vendor/` (pinned third-party submodules: Nexus and Mumble headers, ImGui
  v1.80, nlohmann json; never edited in place, and ImGui is never bumped), `build/`, `docs/`.
  Do report it when *our* code misuses a vendor API.
- **Tools:** clangd and `clang-tidy` (`C:\Program Files\LLVM\bin`) read
  `build\compile_commands.json` (written by `tools\compile_commands.ps1`) and `.clang-tidy`.
  `tools\run_audit.ps1` runs both (`-Changed` for a branch's files); its findings are in
  `build\audit\findings.txt`. Prefer targeted runs on the files below over full rebuilds. The
  unit tests are `tools\run_tests.ps1`. How and when audits run: `docs/security-audit.md`.
- **Build:** C++17 (no C++20: no `std::span`, no `<format>`), x64, MSVC v143 in CI (VS 2022) and
  v145 locally. A patch must build on both.

## Where untrusted data comes in (highest risk first)

1. **Imports from other players** (`src/Exchange.*`): `.json` exports, a whole `macros.json`,
   `.txt` files, folders of them, and pasted clipboard text. Check parsing, nesting depth (6
   folders), names (`kMaxNameLength`), line counts (`kMaxLines`), and the size limits in
   `Exchange.h` (`kMaxJsonBytes`, `kMaxTextBytes`, `kMaxFolderFiles`, `kMaxImportItems`). Link
   file paths and the trash bin must never come in through an import.
   - **A pasted list** (since 2027-01-01, `Exchange::FromList`, `TakeOffMark`, `ListMacroName`, `ReadAs`): raw text with one
     macro for each row, at most `kMaxListMacros`. Check that names are cut between characters, that repeated names stay
     quick, and that a row taken apart never gets a command, control character or channel the preview doesn't show.
   - **Share codes** (since 2026-12-22, `src/ShareCode.*`, `Exchange::FromShareCode`): pasted text
     starting with `CHATMSG` and a digit. Check the size cap before decoding (`kMaxCodeBytes`), the
     version number's parsing, the strict base64 (alphabet, padding, unused bits), that nothing is
     imported from a code refused half-way, that the JSON inside goes through the same checks as an
     export file, and that a hotkey or link file in it is always dropped. Nothing in a code is ever
     unpacked (no compression) or fetched.
   - **Blish HUD's Chat Shorts `macros.db`** (since 2026-11-28): a binary LiteDB 5 file, read by
     our own parser in `src/LiteDb.*` (pages, slot tables, block chains, BSON), then mapped by
     `src/ChatShorts.*`. Check every offset and length against the page and the file, block
     chains that loop or leave the collection, BSON lengths, nesting (`kMaxDepth`) and the caps
     (`kMaxFileBytes`, `kMaxDocBytes`, `kMaxDocuments`); text from the file is repaired to UTF-8
     and its link file is never taken. Only `Documents\...\chat_shorts\macros.db`, `imports\`
     or a path the user types is read.
   - **Schedules** (since 2026-12-24, `src/Schedule.*`, `MacroTree`'s `"scheduled"` section; in
     `macros.json`, exports, share codes and whole libraries): check that `Schedule::FromJson` takes
     only whole numbers within the limits, an exact `HH:MM`, known days without an empty list, and an
     unknown kind only by a short plain name, with everything else "not set" and the macro kept; that
     unknown fields are kept only within `Extra`'s size limits; that a schedule outside Scheduled, a
     chain inside it, and a hotkey, cooldown, favourite, pin or on-screen button on a scheduled macro
     never survive any route in (`FitSection`, `StripForScheduled`); and that a library with anything in Scheduled is
     saved as format 3, so an older build can't save over it. **A schedule never sends anything**: it
     may only lead to a box the player has to click.
   - **Schedule chains** (since 2026-12-28, `src/ScheduleChain.*`, `MacroTree`'s `"schedule_chains"` section; in
     `macros.json`, exports, share codes and whole libraries): check that `StageFromJson` and `StartFromJson` are as strict as
     `Schedule::FromJson`; that a start time that can't be read never turns into "no start time" (it's written as `{"kind": "unset"}`); that at most
     20 stages are read per schedule chain; that nothing but folders, schedule chains and their stages survives any route in
     (`FitSection`, `StripForSeries`, `Tree::Restore`, `Exchange`'s `ApplyItems`), and no stage keeps a hotkey, cooldown, favourite,
     pin or schedule; that a stage with `same_message` has no lines of its own and never comes first, and that whatever needs its message asks
     `MacroTree::MessageOf`, which can't loop or reach outside the chain; and that a library with anything there is saved as
     format 4. The turns (`First`, `Next`, `Join`) are bounded by the limits: check extreme times can't overflow. **Nothing here sends.**
   - **The open boxes** (since 2026-12-24, `"scheduled_boxes"` in `settings.json`,
     `ScheduleBoxes::List::FromJson`): check that at most 50 are read, an id only as 16 hex digits of
     a macro in Scheduled with a valid schedule, each once; that a wrong place, day or turn count is ignored;
     that extreme dates, times and counts can't overflow or loop long (`kMaxDaysAhead`,
     `kMaxTurnCount`); and that nothing in it opens a box as **Due** for a turn that passed, or sends. **Only
     `ApplyBoxAct` in `Ui.cpp` may use `ESendFrom::Box` and `BoxStart`**, for a click that passed
     `OnScreenButtons::PressStartedIn` and `ScheduleBoxes::PressGuard`: report any path from a timer,
     a restart, a map or library change, an import or a setting to `SendMacro`.
   - **The open boxes of schedule chains** (since 2026-12-29, `"schedule_chain_boxes"` in `settings.json`,
     `ScheduleBoxes::List::SeriesFromJson`): the same checks as for `"scheduled_boxes"`, for an id of a schedule chain that can be opened, with the
     50 counted over both kinds. The saved turn (`ReadTurn`: the stage's id, the number, the moment in UTC) counts only as a stage of that
     chain, a number within its count and a bounded moment. A wrong one means the run hasn't begun; none can make a box **Due** for a turn that
     passed, or send. **Go to stage never sends** (`List::GoToStage`): it makes a turn due, and the **Send** after it needs a new press that passes
     `PressGuard`. `ApplyBoxAct` sends the stage the box is at now, and drops a press made while another stage was drawn: report a path to the wrong
     stage's message, or a send counted for a box that didn't start it (`s_BoxSend`).
   - **The boxes' places** (since 2026-12-29, `"scheduled_box_places"` in `settings.json`, `ScheduleBoxes::List::PlacesFromJson`):
     check that at most `kMaxPlaces` are kept, an id only as 16 hex digits and once, a place only with finite, bounded numbers
     and a real screen size; and that a place never opens a box. `"library_headings"` (`EditorLayout`) is three bools.
   - **The button boxes** (since 2026-12-31, `"button_boxes"` in `settings.json`, `ButtonBoxes::List::FromJson`): check that at
     most 10 boxes and 50 squares in all are read, an id only as 16 hex digits, a box's once in the list and an item's once in its box; that a
     name, label, colour key, number or place of the wrong kind or size gets its start value, and a label is cut to 3 characters with
     control and invisible ones left out; that names and labels are drawn as text, never as a format or an ImGui id; and that
     nothing in it opens a window or sends. **A square sends only through `SendMacro` with `ESendFrom::Button`,** for a click that
     passed `OnScreenButtons::PressStartedIn` on a square that still stands for the same item: report any path from a drag, a drop,
     **Add...**, a restart, a map or library change or a setting to `SendMacro`. **A square may name a scheduled macro or a schedule
     chain** (`ButtonRef::Timed`, never `Item`): it only opens that item's box, and the click on **Start** or **Send** in it goes through
     `ApplyBoxAct`, as for any box. Report it if something read from the file opens a box or turns a schedule on; if moving, removing or
     hiding a square or button box turns one off; or if a box that opens by itself takes a press before `PressGuard`'s half second.
   - **The button boxes' symbols** (since 2026-12-31, `"button_box_symbols"` in `settings.json`, `BoxSymbols::Saved::FromJson`): check
     that at most 10 recent symbols are kept, only ones in the list and each once, and a folded group only by a key the list has. A
     private character (U+E000 on) in a saved label is drawn only when it's in the list, else the default label is.
   - **Custom colours** (since 2027-01-01, `src/CustomColour.*`; in every `"colour"` and `"symbol_colour"`, so in `macros.json`, exports,
     share codes, packs and `settings.json`, and `"recent_colours"` in `settings.json`): check that only `rgb-` and exactly six of
     `0-9a-f` is read as a colour (`FromKey`), never part of a longer, shorter or capital one; that `CustomColour::Recent` keeps at
     most 8, each once; that a pasted code (`FromHex`) is only ever three bytes; and that no key is drawn as text. The open picker finds its item
     again by its ids, never by a pointer.
   - **Text boxes and undo** (SEC-092): ImGui keeps the last text box's undo steps and never checks them. A text box whose text
     the addon changes itself must call `ForgetOldUndo` right before it, or have no undo when its callback changes the text.
   - **Sounds** (since 2026-12-27, `src/Sound.*`; `"sound"` in a schedule, so in `macros.json`, exports,
     share codes and packs, and `"scheduled_sound_name"` and `"scheduled_sound_volume"` in `settings.json`):
     check that `Sound::ValidName` takes only a short plain id, or `file:` and a plain `.wav` file name (no
     folder, drive, stream, wildcard or control character); that a wrong one costs only the sound; and that
     **a name never becomes a path**: `src/SoundPlayer.cpp` opens only the fixed files of `WindowsSounds()` in Windows' Media folder,
     and the player's own registry value for Windows' default sound when it's on a drive of this PC. A `file:` name is only
     looked up in the list of the player's `sounds` folder (`ReadFolder`, `LoadOwn`), and the path is made from the listed file's name.
   - **The `sounds` folder** (since 2026-12-27; the player's files, downloaded from anywhere): check that only files right in it
     count, no folders or links, and that a link put there after the listing is refused when it's opened (`FILE_FLAG_OPEN_REPARSE_POINT`); that at most
     20,000 entries are looked at and 200 listed; that a file's name is drawn only as a `%s` argument or through `LabelText::Label`; and that
     the render thread never touches the folder (`Storage::MakeSoundsFolderLater` makes it on the writer thread). Also that a
     folder on a network drive is never opened, given as `\\server\share`, a mapped letter, a `subst` letter or through links (`SoundPlayer::OnNetwork`, SEC-087): `Shutdown`
     waits for the thread, and a call to a drive that's gone can't be ended.
   - **WAV files** (since 2026-12-27, `Sound::ReadFormat` and `ReadWave`): check that every size in the file is compared
     with the bytes there are before it's used, in 64 bits; that the limits (6 MB, 10 seconds, 1,000
     chunks, 8,000 to 96,000 Hz, one or two channels, 16 or 24 bit) hold before anything is reserved for the samples;
     and that nothing is read past the end. `SoundPlayer` runs on its own thread: check that the samples
     outlive the device's use of them, and that `Shutdown` closes the device and joins the thread before the DLL goes.
2. **File paths:**
   - Link files (`src/LinkSync.*`): the user may type an absolute path (allowed), but no path may
     come from an imported file.
   - `exports\`, `imports\`, `links\` and the atomic writes in `src/Storage.*` (temp + rename,
     `.bak`): names built from macro or folder names must stay inside their folder.
3. **The network** (`src/Http.*`, `src/MapNames.*`, `src/PackFetch.*`): only two places, both at addresses
   built into the addon: the GW2 API's map names, and the macro pack library on GitHub (below). `{json}`, which took an
   address from a macro, was removed on 2026-11-23. `https` only, also after a redirect, with a time limit for the
   whole download, and stopped at once at unload. Responses are untrusted: size cap (`kDefaultMaxBytes`), JSON parsing, and what a
   map name becomes once typed into chat. `maps.json` is a cache and may be corrupt. Since
   2026-11-23 it also holds the API's full map list and the visited maps (format 2), parsed by
   `src/MapCatalog.*`: read up to 4 MB, at most 20,000 maps and 200 visited ids, names and regions
   at most 200 bytes and passing `Localization::SafeText`; the map list is fetched in batches of
   200 ids (`/v2/maps?ids=...&lang=` with an `ApiLang` code only).
   - **The macro pack library** (since 2026-12-26: `src/PackFetch.*`, `src/PackLibrary.*`, `src/PackMark.*`,
     `src/Sha256.*`, `src/PackUpdate.*`, `src/PackConnect.*`, the **Get packs** and **Update a pack** windows in `Ui.cpp`; `docs/design.md`, "Macro pack library"). Four untrusted
     inputs:
     - **The list** (`packs.json`), written from what strangers sent in. Check the caps (8 MB, 5,000 packs, and per pack 15
       tags, 300 maps and 64 KB of names, in `PackLibrary.h`), that a bad entry is left out alone, that a newer
       `format` is refused, that every text goes through `PackMark::CleanText` (control, direction-changing and
       invisible characters) and reaches ImGui only as a `%s` argument, unformatted, or through
       `LabelText::Label`, never as an ID or a format.
     - **The ratings** (`ratings.json`): the same cap, numbers only, and a pack without any is still shown. A rating counts whole
       or not at all: votes from 1, an average and a score from 1 to 5, no more comments than votes. No comment's text is
       ever read. The two addresses (`RateUrl`, `CommentsUrl`) are built from a checked id and a number from 1 to 5, and
       open only on a click. The player's own stars (`"my_ratings"`) are read with the same checks, at most 500.
     - **A pack's file:** at most 1 MB, exactly the size and SHA-256 in the list, an export (not a whole library)
       with at most one plain folder at the top of each section, and a mark with the id and version asked for
       (`CheckFile`). Then it's read and previewed as any import, with **Keep hotkeys** off. Only the newest version may be
       imported: an older one has no hash in the list. Report any way to import a file that wasn't checked, to bring a hotkey
       or link file along, to put anything into a folder the player has (but by an update, below), or to add something before
       **Import selected** is clicked.
     - **An update** (`PackUpdate`) changes the player's own macros, so check what may: only rows that are ticked, only in
       folders with this pack's mark, only from the newest version (checked by size and SHA-256), and only after **Update** is
       clicked on the rows that were shown (`SameRows`). An older version is never put into the library: it only decides which rows
       start ticked. A macro the player changed must start unticked and be copied to the trash bin first; without a bin the
       player is asked. A hotkey or link file must never come from the pack, an item the player has never gets another name,
       favourite mark, colour or folder (a chain's macros may get another order), a new folder may not be nested too deep, and a macro
       linked to a text file starts unticked, since the update would change the file.
     - **Connecting** (`PackConnect`) puts only a mark on a folder, only after **Yes** or **Connect**, for an id from the list.
     - **The mark** (`"pack"` on a folder in `macros.json` and exports, and at the top of an export): an id
       (`PackMark::ValidId`: 3 to 60 of `a-z`, `0-9`, `-`), a version and two cleaned names. Anyone can write one into
       a file. A false one may only lead to the approved pack of that id and show a wrong credit.
     - **Addresses** are made only from a checked id and version (`FileUrl`, `ReportUrl`); an address in
       the list is never used. `Storage::OpenPackReport` opens only what `ReportUrl` returns. Report any request the
       player didn't ask for: it goes online only for the first opening of the window in a session, **Try
       again**, **Check for updates**, **Get this pack**, **Update...** (at most 11 files), and **Yes** or **Connect** (at most ten
       addresses). Nothing about the player or the library may be in one.
     - **Threads:** downloads, parsing, hashing and the search index run on `PackFetch`'s own thread, which is joined in
       `AddonUnload`. The render thread only takes finished answers.
4. **Text typed into the game** (`src/ChatLine.*`, `src/SendPlan.*`, `src/Sender.*`): a value
   from a placeholder must not add a newline, an extra Enter, a Tab or a channel
   command it didn't have. Check UTF-8 to UTF-16 conversion and the 199-unit limit.
   **Text pasted into the game** (since 2026-12-12: `src/PasteRules.*`, `src/Clipboard.*`,
   `SendPlan`'s `EStep::Paste`, `Sender.cpp`'s `PasteText`; `docs/design.md`, "Pasting
   characters the code page lacks"): an imported macro's message goes onto the player's
   clipboard and into the game with a real Ctrl+V. Check that only a message whose every
   missing character is on the allow-list is pasted; that pasted text never starts a command
   (`StartsCommand`, after any space-like character), has no control character and fits 199
   units; that the player's clipboard is never lost (anything but text refused, the text put
   back only while the sequence number is ours and our window owns it; the number compared again with
   the clipboard open before every `EmptyClipboard`; the one exception is the player's own setting
   `"clear_clipboard"`, off by default and only with Advanced options on: then a clipboard with no
   text format at all is cleared right before the paste, only while its sequence number is the one
   that was checked; report any other way it could be cleared, a clipboard with text on it above
   all) and never pasted into chat (the sequence number
   and the owner checked right before the press and after it); and the `SendInput` guards below. The
   player's own clipboard text is read only to be put back: never logged, sent or kept after
   the line.
5. **Language files** (`src/Localization.*`, `src/Languages.*`): `.json` files in
   `<addon>\localization\`, likely written by other people and passed around. Their texts are
   drawn in our windows and many are **printf format strings** (`Fmt(T("...%s..."), ...)`), so
   a translation must never change the format codes: check `Placeholders`/`SamePlaceholders`
   (same codes, same order, no `%n`, `%*`, `%1$`). Also check the size and depth limits in
   `Localization.h`, the `Identifier` and `DisplayName` rules, `SafeText` (UTF-8, control
   characters, bidi marks, `##`), that only keys known from English are used, the folder rules
   in `Languages.cpp` (regular files only, no links, at most `kMaxFiles`), and that a text can't
   change an ImGui ID (the `##` part is kept from the English literal). The built-in files go
   through the same checks. The folder is read only after the user ticks "Use language files
   from the localization folder" (`"own_language_files"`, off unless saved as true). A newer
   `Format` or unknown fields never loosen a check: every text still goes through the same
   rules, and fields other than `Identifier`, `DisplayName`, `AddonVersion`, `Format` and
   `Texts` are never read.
6. **Key files** (`src/GameBinds.*`, `src/KeyFiles.*`, since 2026-12-03): the game's saved
   bindings (`Documents\Guild Wars 2\InputBinds\*.xml`), Nexus' `GameBinds.xml` and
   `InputBinds.json` in `<GW2>\addons\Nexus\`, which anyone can edit. Only read (never written,
   moved or copied), and nothing from them is sent or saved. Check the size cap (checked before
   reading), the entry and name caps in `GameBinds.h`, our attribute-only XML parser (no
   DOCTYPE/ENTITY, only the five named entities, values without `<`, numbers at most 6 digits),
   the JSON depth check before nlohmann, and that names reach ImGui only as `%s` arguments.
7. **Another addon's event payload: Pie UI's theme** (`src/PieTheme.*`, `src/PieUi.*`, since
   2026-12-04): Pie UI raises `EV_PIEUI_THEME` with a pointer to its palette; any addon can raise
   that event with any pointer. Nexus doesn't pass a size, so `PieTheme::Copy` reads the version
   (4 bytes) first and the whole fixed-size struct only for version 1, refuses null, another
   version and a count of 0 or above 96, and copies at most our `ImGuiCol_COUNT` colours; the
   pointer is never kept. The handler may run on any thread: it only copies under a mutex, and
   the render thread pushes the copy around our own windows (never into Nexus' shared style).
   Both events are unsubscribed first in `AddonUnload`. A wrong colour can only make our windows
   hard to read; nothing from it is sent or saved.
8. **Our own files** (`macros.json`, `settings.json`, `.bak`, `backups\*.json`): may be hand-edited
   or damaged; an unreadable file is renamed aside, never overwritten. The Get packs window's choices (`"packs"` in
   `settings.json`) are taken only when they're keys it knows, and its `"not_connected"` folders
   (at most 200) only with an item's id and a valid pack id. A folder's `"colour"` is
   only kept as a short key of `a-z`, `0-9`, `_` and `-` (`MacroTree::ValidColourKey`), never
   drawn as text. Backups are read (capped at
   32 MB) only under names `Backups::ParseFileName` accepts, and a restore checks the whole file
   before the library changes. The special character picker's `"recent_characters"`
   (`settings.json`): at most 16 are kept, each a text of exactly one character that's in the
   picker's own table (`CharPicker::Recent::FromJson`); anything else is skipped. The picker's
   font is built into the DLL, never read from a file, and its clicks only change a message's
   text: `SendPlan` still checks every line when it's sent.
9. **The test checklists' lists** (`src/Checklist.*`, since 2026-12-22; **local builds only**, never
   in a release): `in-game-tests.md` and `screenshots.md` in a folder the owner chooses
   (`"checklist_folder"` in `settings.json`, or `src/FolderDialog.*`), which may be synced or
   shared. Only read, only those two names, only a folder `ValidFolder` accepts (a full path, no
   device path). Check the size cap (`kMaxListFile`, kept to while reading, whatever the file
   does), that only a regular file is opened, that a zero byte refuses the file and other control
   characters become spaces (`CleanList`), and that texts reach ImGui only as `%s` arguments or
   unformatted. The buttons per check are capped (`kMaxCommands`), since each is drawn every
   frame. The one way out of the window is a check's **Copy** button: a PowerShell command
   from the file goes on the clipboard, only on a click, with the whole command shown next to it,
   on one line so a paste can't run it by itself. Nothing is ever run from the file.
10. **The screenshot mode's files** (`src/ScreenshotMode.*`, `Storage`'s demo part, since 2026-12-23;
   **local builds only**, never in a release): `<addon>\screenshot_mode.json` and the library and
   settings in `<addon>\demo\`. Our own files, but may be edited or damaged. Check that a switch
   that isn't exactly ours means the player's own library, the size cap (64 KB) and that only our
   own windows' names and numbers in range come out of it; that a demo folder that is a link, or
   with files this build can't read, isn't used or written to; and that nothing in a demo run can
   write the player's own `macros.json` or `settings.json` (`MayWrite`; the renames and deletes in
   `Storage.cpp` only use names inside `AddonDir()`, the demo folder then).
11. **Packs sent to the macro pack library** (`tools/pack_check/`, since 2026-12-25; its own program, never
    in the DLL): a file from a stranger, read by `Exchange` in the packs repository's workflow, in a
    job with a read-only token and no secrets. Check that nothing it refuses leaves a `pack.json`, that
    hotkeys, link files and unknown fields never reach the written pack, that a crash or an exception
    is exit code 2 and not "passed", the caps on errors and points, and that the pack's name never
    becomes a path or a command line.

## Bug classes that matter here

- **Game input safety (top priority):** see "Input safety" in `CLAUDE.md`. Report any path that
  could press or release the user's physical modifiers, leave a key down, use `SendInput`,
  `keybd_event` or the clipboard for typing, type while a text box is focused, or block or
  consume a hotkey. A "fix" that breaks one of these rules is worse than the bug.
  **The one `SendInput` (the paste path's Ctrl+V, owner's exception 2026-12-12):** report any
  way it could run without its guards (a key or button held, the game not in front, our chat
  box not focused, Ctrl+V bound, the clipboard not ours), press anything but left Ctrl and V,
  send an untagged event, leave Ctrl or V down on any path (an early return, an exception, a
  stop at unload, `SendInput` inserting fewer events), hold Ctrl past `PasteRules::kHoldMaxMs`,
  or be reached from any other code. Its known limit (accepted): a left Ctrl the player presses
  during the few-frame hold is let go by our Ctrl up. **The release that ships the paste path
  needs the full audit of the input path** (`docs/security-audit.md`).
- **The report address** (`src/ReportForm.*`, `Storage::OpenReportForm`, since 2026-12-23): the only
  address made from untrusted text (names of macros and folders, error texts, which can quote a
  file), opened with `ShellExecuteW`. Report any way to open something other than one of the two
  built-in `https://github.com/...` form addresses, to add or repeat a field, to get a character
  through that isn't percent-encoded (`IsFormAddress` must refuse what `Build` can't make), or to
  pass the caps. Also **privacy:** anything that goes into the address without being shown on the
  form, that leaves the PC before the player's click, or that gathers a macro's text, a whisper
  name, an account name or a key. Known and accepted: names of macros and folders and hotkeys (shown,
  can be edited or left out), and the address staying in the browser's history.
- **The form to share a pack** (`src/PackShare.*`, `Storage::OpenPackShare`, `Exchange::LibraryCode` and
  `LibraryFileText`): a third built-in form address, with text the player typed and a folder's name in it. The same
  questions as for the report address. Also **privacy:** anything of the player's that gets into the code or the
  file without the window saying so: a hotkey, a link file's path, an id, a favourite, a note without the tick, an import's
  first line (when and from where), or a whisper to a name that isn't counted (`FactsFor` must agree with what's written).
- **Threads:** the render thread (owns the tree and ImGui), the sender thread, the WndProc hook,
  Nexus keybind callbacks and the HTTP/map-name workers. Look for shared state without a lock or
  atomic, ImGui calls off the render thread, the tree changed while drawn (it must go through a
  queued `Action`), and threads not joined in `AddonUnload`.
- **Nexus lifetime:** a stored `ImFont*`, callbacks left registered after unload, work in
  `GetAddonDef` or `DllMain`.
- **Memory and bounds:** dangling `std::string_view` or `c_str()`, use after move, iterators
  broken by tree changes, unchecked indexes, signed/unsigned size maths, and buffer sizes in
  Win32 calls (`MultiByteToWideChar`, WinHTTP reads).
- **Win32 results:** unchecked `BOOL`/`HRESULT`/handles, handles not closed (WinHTTP),
  `INVALID_HANDLE_VALUE` vs `nullptr`.
- **`tools/*.ps1` and CI:** paths with spaces (the repo is under `C:\Dropbox\~ Github`), and
  nothing that runs untrusted input. The release workflow: the tag is checked before use and
  passed through the environment, never pasted into a script; the `VT_API_KEY` secret only
  reaches the scan step and is never printed; VirusTotal's answers are only read as data.

## Not worth reporting

- `std::mt19937_64` for macro IDs (`MacroTree.cpp`) and `{random}` (`Sender.cpp`): neither needs
  to be unpredictable.
- `ShellExecuteW` in `Storage::OpenFolder`: opens our own addon folder. (`Storage::OpenReportForm`
  is worth reporting: see "The report address" under "Bug classes that matter here"; `Storage::OpenPackReport` too, see
  "The macro pack library" above.)
- No sockets, named pipes, registry, `CreateProcess` or `LoadLibrary` are used; there are no
  secrets or API keys in the code.

## Patch rules

- Fix the root cause with the standard library and RAII (`std::unique_ptr`, small scope guards,
  checked `.at()` or explicit size checks). Don't add a library: a new dependency is the
  owner's decision, and would be a submodule under `vendor/`.
- One finding per patch, small, with a test when the code has one (`tests/*Tests.cpp`; tree rule
  changes always need a test).
- Follow `CLAUDE.md`: work on a `feature/` branch, never push to `main`, don't change the addon
  `Signature`, `imconfig.h` or anything under `vendor/`, and update `CHANGELOG.md` for
  user-visible changes.
