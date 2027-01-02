# To-do and ideas

A place to collect ideas, brainstorming and possible features before they are designed or built.
Items here are **not decided** until the owner agrees them. The sections:

- **Sections 1, 1a and 2 to 6** hold what is still open. Once an item is agreed and built, its
  full details live in `docs/design.md`; the item here is struck through and moved to **section 7, Completed**
  (a short entry: the struck-through title, the date built, the PR, and where in `docs/design.md`
  the details are).
- **Section 7, Completed:** features and updates we built from this list, struck through.
- **Section 8, Removed:** only items we decided **not** to implement, struck through, with the
  date and "owner". The text stays as the record, so the idea isn't suggested again by accident.

The open sections are in priority order: what comes next after the first release, then the
owner's list (1a), requests from players, quick wins, bigger features, later items, and new ideas
still to discuss. Within each section, items are in priority order too. Items inside a section are lettered (a, b, c ...) so
they are easy to point at and reorder; a letter changes when an item moves or is taken out. (On
2026-12-14 "Requests from players" became section 2 and the later sections moved up by one; on
2026-12-16 "Completed" became section 7 and "Removed" section 8. Dated "moved from section N"
notes written before that use the old numbers.)

## 1. Next, after the first release

Eleven releases are out (all Rel, numbers-only versions): 2026.12.09.0548 (the first, a regular
GitHub release presented as a beta), 2026.12.09.1951 (the SEC-045 fix and the LGPL licence),
2026.12.10.1514, 2026.12.13.2018 (the paste path, the replace-with-a-space question and the typing
fix), 2026.12.17.1920, 2026.12.24.1435, 2026.12.26.0130 (scheduled macros), 2026.12.28.2303
(Get packs and sounds for scheduled macros), 2026.12.31.0551 (schedule chains, and sharing and
rating packs), 2027.01.01.0000 (the Ctrl+Z crash fix) and 2027.01.02.1817 (button boxes and
Brazilian Portuguese, among others). **The current version is 2027.01.02.1817** (published
2027-01-02 UTC). The addon has been listed in Raidcore's library since about 2026-12-09:
https://raidcore.gg/gw2/addons/chat-messages (confirmed 2026-12-23, owner).

**Now (2027-01-02):** 2027.01.02.1817 is out. It released:
- **Button boxes** (section 7, item ll).
- **Broadcasts** to one subgroup and as a lieutenant (items mm and nn).
- **All your hotkeys in one window** (item oo).
- **Paste a list, get macros** (item pp).
- **Brazilian Portuguese** (item e below).
- Also: any colour from a colour picker, chains and scheduled macros as favourites, and a fix for a
  slow Import window.

**What's next:**
- Microsoft's answer on the VirusTotal flag.
- The macro pack library's pin (`scripts/pack_check_pin.json` in its repository) moving to `655b58e`,
  then the import of the Portuguese meta packs.
- The 197 open in-game checks (`docs/in-game-tests.md`, "What to run next"). The release didn't wait
  for the new ones (owner, 2027-01-02).

What's left over from getting there (refreshed 2026-12-23):

### a) In-game testing

Work through `docs/in-game-tests.md`. What is still to run, and where each session stands, is in
its "Progress" table (not repeated here, so it can't go stale).

### b) Cleanup of `Ui.cpp`, in two passes (added 2026-11-24; split in two 2026-12-24, owner)

**Pass 1: done 2026-12-24, PR #334** (`src/Ui.cpp` only, behaviour unchanged). It covered the
screens that were still to test in game, so those tests run once, on the cleaned code: on-screen
buttons and the folder window (session AN), chains (AP, AQ), scheduled macros (AU, AV), filters (H),
favourites (AL) and text file links (K). Languages (Q6, Q7, Q9), folder colours and Pie UI's colours
(AA3, AA4) were looked at and needed nothing.

**Pass 2: open. Reminder (owner), held** until every session in `docs/in-game-tests.md` has been run
and passed. One PR for `src/Ui.cpp` alone, with no feature changes in it. Its areas are the screens
pass 1 left out: the library tree and toolbar, the macro editor, the quick menu, import and export,
backups and restore, the trash bin, the settings, the character picker, Preview, the tour and the
report form. Rules from `CLAUDE.md` ("`/simplify`"): behaviour stays the same (texts, popup IDs, JSON
keys, the `Action` queue), the input path is left out, then the build, the tests, `/code-review`, and
the in-game checks of every screen it touched, named in the PR.

What pass 1 found and left for pass 2:
- `AskNewName` and `AskExpandAll` can replace the same lines in the tree's right-click menu
  (`DrawContextMenu`) and the toolbar.
- `DrawContextMenu` (159 lines) could be split: the items for chains and for Scheduled on their own.
- `DrawQuickMenuItems` and `DrawFavouriteFolderItems` do nearly the same, and so do `FolderRow` and
  `ChainsFolderRow`.
- `DrawQuickLists` walks the library every frame while a quick menu is open (`QuickLists::Build`):
  look at a cache.
- The quick menu window and the on-screen folder window repeat the same "clicked outside" test, and
  some comments by the quick menu window still call the on-screen buttons a later feature.
- Moving a `T("...")` text above its first use reorders every language file. Put a new function after
  the code it came from, with a forward declaration.

**Ultracode (added 2026-12-22, settled 2026-12-24, owner):** left off. Pass 1 used one workflow
instead: 4 agents that only read, one per group of areas, and the session made every edit itself. It
took about 4 minutes and 900,000 tokens. It suggested 27 cleanups, of which about 20 were used. The
same shape would do for pass 2, asked for by name.

### c) Split `Ui.cpp` into several files (added 2026-12-24, owner; a reminder, not decided)

**Reminder (owner):** decide on this at pass 2 of the cleanup (item b), after the in-game testing.

**Why:** `src/Ui.cpp` holds nearly every window: 15,243 lines after pass 1 (2026-12-24), against
8,923 on 2026-12-14. Any two features that touch the UI conflict, so they have to be built one at a
time, and a review or a search has to work through one very large file. It has about 490 functions,
22 of them over 100 lines (24 before pass 1).

**Advice so far:** worth doing, as a change of its own: moves only, with no clean-up or feature in
the same PR, so the diff can be checked as "the same code in another place".

**What makes it hard:**
- The windows share a lot of state in one anonymous namespace (about 350 `s_...` variables). Each has
  to stay private to one file or move to a shared internal header.
- The order in which things start, are drawn and shut down matters (`Ui::Init`, `Ui::Render`,
  `Ui::Shutdown`). Each frame it's `KeepLibrarySorted`, `SyncChainPositions`, `StepBoxes`,
  `DrawScreenButtons`, `DrawBoxes`, `ApplyOpenInLibrary`, then the library window. `Ui::Shutdown`
  resets the state by name, so each new file needs a reset function of its own.
- Popups open at the main window's ID level, and tree changes go through one `Action` queue
  (`s_Pending`), which the tree, the menus, the details, the trash bin and Move to all write. Both
  must work the same across files.
- `tools\localization.ps1` lists the texts in the order they're first used, `entry.cpp` and `Ui.cpp`
  first. Moving a text to another file reorders every language file, unless the new files are added
  to the script's `$first` list.
- `Ui.cpp` has no unit tests, so a mistake only shows in game.

**What belongs together** (from pass 1):
- On-screen buttons, chain windows and the scheduled macros' boxes share their window code
  (`ButtonWin`, `DragButtonWindow`, `ScreenFaceWidth`, `FitTitle`, `ButtonTipLines`): move them
  together.
- The on-screen folder window draws its list with the quick menu's code and variables (`FolderList`,
  `s_MenuInWindow`, `s_MenuFrom`, `s_MenuSent`, `s_ShownPinned`), and the SEC-071 press rule reads
  `s_MenuInWindow`: give them one shared context first.
- For the shared header: where the player is (`Here`, `WhereAmI`, `ActiveHere`), `TreeValue` and
  `kCacheRefreshSec`, the colours, `s_12Hours`, and `Action` with `AskNewName` and `AskExpandAll`.
- Easy first moves: a chain's current step, the Schedule section, text file links, the filter editor,
  Pie UI's colours, the languages part of the settings.

**Before starting:**
- Pass 1 and pass 2 of item b are merged, and every session in `docs/in-game-tests.md` has passed.
- No other branch or session is changing `Ui.cpp`: a split conflicts with all of them.
- A "before" DLL is kept, to compare with.

**To decide:**
- Split at all, or only take out the parts that stand alone?
- One PR, or one per file? (Advice: one per file or small group, the most separate parts first.)
- Which files? A first idea: the settings with backups and languages, the test checklists and the
  screenshot mode (local builds only), import and export, the report form, the character picker,
  the quick menu, on-screen buttons with chains and boxes, Scheduled, the macro editor, the library
  tree. Sending and hotkeys last, or left where they are.
- Shared state: one internal header (`UiInternal.h`), a state struct per window, or both?
- File names, and a `src/ui/` folder or not?
- How much in-game testing after each PR: a short round of every window, or only the moved ones?
- Which release it goes into, and what security scan it needs: moved code shows up as changed in
  a changes-only scan.

**When it's built:** new files go into the `.vcxproj`, `CLAUDE.md`'s Layout section names them, and
the scripts that read `Ui.cpp` by name follow (`tools\localization.ps1`,
`tools\check_doc_places.ps1`). Advanced options: doesn't apply, nothing the player sees changes.
Model: Opus, effort high.

### d) Brainstorm: a reset button for scheduled macros (added 2026-12-30, owner)

**The owner's words:** "brainstorm a reset button (using the word reset or a small, square, icon
with the reset symbol (something like attached), that would take a scheduled macro back to the
start of it's schedule". The picture attached was a plain black line icon on white: a circular
arrow, open at the top, with its arrowhead at the top left (not committed: its licence is unknown).

**What it would be:** one click puts a run back to the start of its schedule, with the box staying
open. The reset itself sends nothing. Today the nearest thing is **Cancel** (which closes the box
and turns the schedule off) and then opening it again (`docs/design.md`, "Scheduled macros"). A
schedule chain has **Go to stage** > stage 1, which starts that stage now, not the event at its
start time ("Schedule chains").

**Where it would go:** on the box, and perhaps on the macro's page in the library. To discuss: the
word **Reset**, a small square icon button, or a right-click item (the box is narrow and already
has **Skip** and **Cancel**), and its tooltip. An icon would be drawn by the addon or taken from a
set with a known licence, and credited.

**To decide:**
- What "the start" means: the run as it was right after **Start** (the count back to 1, times from
  now), or the schedule's own start time today, as if nothing had happened yet.
- What it does to a turn that is due right now, and to one being sent or waiting for chat to close
  (suggest greyed, as **Cancel** is).
- Whether it asks first when turns were already sent in this run.
- What the send log says (the turns already logged stay).
- Whether schedule chains get it too, and whether it resets the whole event or only the stage.

**Difficulty:** small to medium. **Model:** Opus, effort medium (`Ui.cpp` and the run's state; high
if what's saved changes).

**Advanced option?** No (proposed): it sends nothing and only moves a run back, on the player's
click; scheduled macros already work with the box off.

### e) Brainstorm: more languages that need no new fonts (added 2026-11-23) (moved from section 4 to section 3, 2026-12-14, owner) (moved from section 4 to section 1, 2026-12-31, owner) (was 4e; was 4f; was 4g; was 4k; was 4j)

Brainstorm a list of languages we could add easily because Nexus' fonts already cover their
letters (Latin with accents), for example which ones GW2 players are likely to want, and what
each needs (a translator, or AI with a native speaker to check).

**Brainstormed and designed (2026-12-24, owner):** Brazilian Portuguese is the pilot. The design is
in `docs/design.md`, "Brazilian Portuguese".

- **Built in (2026-12-31):** `localization/pt-br.json`, the fifth built-in language, marked as
  machine-translated. The owner dropped the rule that a native speaker checks it first. No draft
  file was published. Released in 2027.01.02.1817.
- **Chain packs made (2027-01-01, [PR #471](https://github.com/Marthisdil/GW2_Chat_Messages/pull/471)):**
  the 12 official packs in Portuguese (the design's step 4), as sources only
  (`tools/meta_pack/src/pt-br/`), machine-translated.
- **Left:** importing them into the macro pack library, which waits for the pin update (the Rel release
  it also waited for is out), and a native speaker's corrections, when someone sends them.

**Idea left over, not decided:** a button that rewrites a message in Latin letters (Russian
`привет` to `privet`). **Advanced options:** suggested **yes**, a rare need that changes what's
sent.

### f) Translator mode (added 2026-12-02, brainstorm) (moved from section 4 to section 5, 2026-12-19, owner; was 4c) (moved from section 5 to section 1, 2026-12-31, owner; was 5f; was 1g)

**Difficulty (2026-12-02):** **medium**. Knowing which texts are untranslated is easy (`Localization`), but marking them where they're drawn isn't: `T()` returns plain text used by many kinds of widgets. A simpler first version: a window listing this language's missing and unused texts, with a search, and the key copied on click.

With **Use language files from the localization folder** on, a second box shows untranslated
texts in a marked colour and each text's English key on hover, so a translator sees in game what
is missing and where. `CONTRIBUTING.md` points to it.
- **Player:** none directly. **Developer/translators:** much quicker checks of a new language.

**Advanced option?** No: it sits under the language files' own opt-in.

To be brainstormed with the owner later; nothing decided.

### g) Schedule chains in Get packs and the pack library (added 2027-01-02, owner)

**Where it stands:** the addon reads schedule chains from a file and a share code, but **Get packs**
refuses a pack that has one in every release so far (2027.01.02.1817 too): "The file isn't a pack this
version can read." So the pack library doesn't let them in yet: its pin stays at `max_format` 3 (owner,
2027-01-02). The library itself is ready to list and show them ([packs PR
35](https://github.com/Marthisdil/GW2_Chat_Messages_Macro_Packs/pull/35)). In its `packs.json` a pack
has a `schedule_chains` count, and `tree.schedule_chains` names them with the kind `s`.

**Design first** (`docs/design.md`, "Schedule chains", "Packs, later"):
- What an update does with a stage's timer, the start time and its days, the sound and the **Same
  message** tick, above all where the player changed them.
- What happens to an open box of a chain that an update changes.
- Start times are the player's PC's time, so a pack's times are right in one time zone only. A kind of
  start in UTC could come later; our meta packs would need it to carry times.

**Then the addon:**
- `PackLibrary.cpp`: `HasPackShape` takes one plain folder in Schedule Chains, and the list's tree is
  read with `schedule_chains` and the kind `s` (`ReadTree`, `ReadNames`).
- `kSections` in `PackLibrary.cpp`, `PackConnect.cpp` and `PackUpdate.cpp` gets the fourth tree, and
  `PackUpdate`'s copying and `Fit` take a stage's fields.
- A pack's mark: `MacroTree` drops `"pack"` in Schedule Chains now; keep it on the pack's folder.
- The Get packs window shows schedule chains and their stages, and counts them.
- **Share to the pack library...** shows for schedule chains too (`Ui.cpp` leaves it out now).
- Tests, the wiki, translations of new texts, the changelog, in-game checks and pictures.
- Downloaded packs can then bring more, an untrusted input: the release likely needs the full audit.

**Then the packs repository,** after that release:
- Move the pin to it and set `max_format` to 4.
- Set `SERIES_SINCE` in `scripts/build_site.py` to it, so older versions say to update.
- Bring back the sample pack of commit `3c52f20`.
- Take "Get packs in the game can't add them yet" out of `site/app.js`.

**Difficulty:** medium to large. **Model:** Opus, effort high (imports, downloads and saved files).

**Advanced option?** No (proposed): schedule chains aren't behind it, and getting a pack sends nothing.

## 1a. Next, from the owner's list (added 2026-12-23)

What the owner listed to be built next after section 1. The chain pack library and the meta
chain packs that fill it are built (section 7, items gg and kk).

### d) Your own text values (suggested 2026-11-23) (was 6b) (moved from section 6 to section 1a, 2026-12-31, owner)

Placeholders you define once on the options page, like
`{v:guild}` = "[TAG] My Guild" or `{v:raid}` = "Wing 4", used in many macros and changed in one
place. Text only, never files or addresses (the SEC-013 mask applies, as for `{map}`).
(suggested 2026-12-31) A value could be changed from a small on-screen box (for example
`{v:boss}`), set before sending. That covers much of the removed "Fill-in values when sending"
(section 8, item i) without a pop-up during a send. It stays behind **Advanced options**, as the
owner decided 2026-11-25.

**Advanced option (owner, 2026-11-25):** behind the **Advanced options** checkbox when built.

### e) Find and replace across the library (added 2026-12-14, suggested) (was 6g) (moved from section 6 to section 1a, 2026-12-31, owner)

A window with "find" and "replace with" for line text (and optionally names and notes), a preview
list of every change, and a button that applies them. For a guild tag, a boss name or a
wing number that changes in fifty macros. It is the no-placeholder way to get what "Your own text values" is for: the text is changed once, where it stands.
- **Player:** one change instead of fifty edits. **Developer:** medium; run through the tree
  off the frame (a cached walk, a few nodes a frame), build the preview, then apply as one
  action with the usual line checks (199 units, the code page) and a backup copy first.
- Points to settle: case and whole-word options, whether it can touch whisper recipients
  (suggest no), and a warning when a result would fail a line check.

**Advanced option?** Yes (suggested): it can change many macros at once, which surprises
anyone who didn't expect it; the preview and the safety backup are the guards.

## 2. Requests from players

Ideas and requests from players: GitHub issues (the **Idea or request** form in
`.github/ISSUE_TEMPLATE/`), the Nexus or Raidcore listing, or in-game. Each entry says where it
came from (an issue link, or "player, in-game") and the date, and gets the usual Advanced
options decision (`CLAUDE.md`: whether it goes behind the box, and why). When one is agreed, it
moves into the section where it fits, or into `docs/design.md`.

No player requests yet (the issue log was empty on 2026-12-14).

Everything the owner moved here to be built next (the quick menu window and the on-screen
buttons) is built: see section 7, Completed.

## 3. Quick wins

Small, low-risk items, smallest and safest first. Everything built from this section so far is
in `docs/design.md` (and listed in section 7, Completed, from 2026-12-12 on).

Dropped 2026-12-03 (owner): "Brainstorm: catch keys that Windows gives to other programs" (find
which key another program's Windows shortcut took during **Set...**). Not worth it: Windows never
passes such a key on, so a sweep of about 500 combos could only list the taken keys, not the one
pressed, and still miss programs that use keyboard hooks; a system-wide hook looks like a
keylogger to anti-virus tools, and raw input would replace the game's own. The **Set...** hint
already tells the player to pick a different key, and a set hotkey that's taken still gets the
editor's red line and the Check my setup line.

### a) Pasted lines: the follow-ups (added 2026-12-12, owner: left out of the paste path's PR)

The paste path (section 7, item b, "Special characters the code page lacks"; `docs/design.md`, "Pasting
characters the code page lacks") sends a line with symbols the code page lacks by pasting it.
Two things were left out of its PR (the second is built):

1. **"Pasted" tags in the quick menu and the library tree.** A macro with a line that will be
   pasted gets a small tag (like the channel tags), so the player knows before sending that the
   clipboard is used for a moment; its tooltip says why and links nowhere (the editor's red line
   has the **Why?** link). A macro whose line is refused (a character not even pastable) could get
   the error colour instead. Cached per macro with the other per-macro strings (`s_TreeGen`,
   `CLAUDE.md`, "Frame rate"): never `CodePage::Missing` per macro per frame. To decide with the
   UI: the tag's text (`pasted`, a clipboard icon), and whether the quick menu shows it or only
   the tree. **Advanced option?** No: it only says what already happens, like the editor's red
   line.
2. ~~The special character picker's paste list~~: built with the picker (2026-12-23; section 7).

### b) Frame rate A: the library window's cost while it's open (moved from section 1, 2026-12-09)

The library window costs about 0.55 ms a frame while it's open (0.04 ms while you play with it
closed): X6 with `b01dbfd`, 0.96% of the frame. The numbers are on the wiki page `Frame-Rate.md`
and the rules in `docs/performance.md`. **Model:** Opus (a bigger change in `Ui.cpp`, per
`CLAUDE.md`'s model rule).

Process:
1. Read `docs/performance.md` (the render-thread rules and "The frame recorder").
2. Find which parts of the library window cost the time: add or use the recorder's timed parts
   (`src/PerfRecorder.*`, `src/Perf.*`) around the window's pieces (toolbar, tree, details pane
   or editor, status line) on a local build (the recorder only exists in builds made on the
   owner's PC).
3. The owner records with the sample library (X7), Advanced options on: the library window open
   and idle, then while scrolling and selecting, then closed. `tools\perf_report.ps1` sums each
   recording up.
4. Look for per-frame work that can be cached (key on what it depends on: `s_TreeGen`, the
   selection, the text size; rebuild at least every `kCacheRefreshSec`), or skipped when nothing
   changed. Behaviour and texts stay the same.
5. Build, `tools\run_tests.ps1`, re-record X6 the same way and compare with the 0.55 ms. The PR
   body has the before/after numbers and the "Render-thread budget:" line; `/code-review`
   medium; update `Frame-Rate.md` with the new numbers; X6 goes back as a re-test in
   `docs/in-game-tests.md` in that PR.

**Advanced option:** no. It's how the addon works for everyone.

### c) Frame rate B: numbers for an everyday library (moved from section 1, 2026-12-09)

A recording with a small library (a few dozen macros), whose numbers go on `Frame-Rate.md` next
to the ~1,050-macro sample library's. **Model:** Sonnet (the owner records; the PR is docs only).
Best done after A, so both libraries are measured on the build with A's fix.

Process:
1. Use a small library: the examples plus about 30 to 50 of the owner's own macros (or a saved
   copy of their real `macros.json`), not the sample library.
2. The owner records it exactly as X6 (same steps and length, Advanced options on, a local
   build), on the same build as the sample-library numbers so they compare.
3. `tools\perf_report.ps1` on the CSV; put the numbers in `docs/wiki/Frame-Rate.md`'s table next
   to the sample library's, with the build and the library's size.
4. A docs-only PR.

**Advanced option:** no. It's how the addon works for everyone.

### d) How often each macro is used (added 2026-12-02, brainstorm) (moved from section 5 to section 2, 2026-12-14, owner) (was 3e)

Count sends and the last send per macro (in `settings.json`, by id, like Recently sent), show
them in the editor's header ("Sent 34 times, last 3 days ago"), and add "Not sent in 30 days" to
the search's filters, to tidy a library that has grown.
- **Player:** find what's worth a hotkey and what to delete. **Developer:** small; one write
  per send through the writer thread.

**Advanced option?** No: read-only numbers. (Off switch in the settings for those who'd rather
not keep them.)

**Open questions (2026-12-17, recommendations by Claude; not answered yet, the owner will come
back to this item later).** Nothing is built. **Model:** Opus (a `Ui.cpp` feature and a
saved-data decision). Each point is a recommendation, to be confirmed or changed:

1. **Which sends count:** only sends that finished (the sender reported Done, seen in
   `PollSender`; the moment the send log says **Sent**). Not counted: ignored presses (busy,
   cooldown, the 1 s guard), refused sends, a macro held for chat until it really goes out, and
   failed sends (even when line 1 went out before line 2 failed). `Sender` and `SendPlan` stay
   unchanged. A "Send one line at random" macro counts once per send.
2. **Where the send started:** Send now, a hotkey, the quick menu and an on-screen button count
   the same, as one total; no split by source (more data and UI for little gain).
3. **Chains:** each chain step is its own macro with its own id, so it gets its own count; no
   separate total for the chain itself.
4. **Where it's saved:** `settings.json`, a new key `"send_counts"` keyed by the 16-digit hex id:
   `{"<id>": {"count": 34, "last": "2026-12-17T14:03:00Z"}}`. Not in `macros.json`, so exports,
   backups and shared libraries never carry it. Keyed by id, a count survives a move, a rename,
   the trash bin and a restore (from the bin or a backup); a Duplicate or an imported copy gets a
   new id and starts at 0. Entries for ids that exist nowhere (library, chains, bin) are pruned
   at load, never during a frame. At most 10,000 entries; bad values are skipped.
5. **Additive or breaking:** additive (one new `settings.json` key; no format change to
   `macros.json` or exports; an older build ignores it).
6. **How it's written:** counts kept in memory on the render thread and changed only when a send
   finishes; written debounced, one `SaveSetting` at most every 10 s after a finished send and at
   unload, through the writer thread's existing keyed `settings` job (a burst of sends is one
   write). Nothing new runs per frame.
7. **Last-sent time:** yes, kept in UTC like `deleted_at`, shown as "today", "yesterday", "3 days
   ago", and a date after 60 days, with the exact local time in a tooltip.
8. **Where it's shown:**
   - the editor header's grey line under the name: "Sent 34 times · last 3 days ago" or "Never
     sent" (macros and chain steps only; folders show nothing);
   - a search filter: a box under **Only active here**, "Only macros not sent in 30 days"
     (never-sent included, chain steps too; saved as `"unsent_only"`; 30 days fixed);
   - not shown: no tree column or tooltip (clutter), no "Most used" list in the quick menu
     (Favourites and Recently sent cover it; could become its own todo item if wanted).
9. **When counting began:** save the start date (`"send_counts_since"`) and show "Counted since
   17 Dec 2026" in the settings, so "Never sent" right after the update isn't misleading.
10. **Reset:** one macro: "Reset send count" in the editor's **...** menu, no confirmation. All:
    "Clear all send counts" in the settings' Library tab next to Recently sent's **Clear the
    list**, with a confirmation; it also resets the "since" date.
11. **Off switch:** a Library tab box "Count how often each macro is sent", on by default. While
    off: nothing recorded, the header line and the filter box hidden, saved counts kept until
    cleared (as Advanced options keeps settings).
12. **Advanced options:** not behind the box (read-only numbers that change nothing about
    sending).

**How it would be built:** the rules in a new tested module (`src/SendCounts.*`,
`tests/SendCountsTests.cpp`), small `Ui.cpp` changes (the count added in `PollSender` on Done,
the header line, the filter, the reset entries), plus `CHANGELOG.md`, the wiki pages,
`docs/in-game-tests.md` and `docs/screenshots.md`.

### e) A compact chain window (added 2026-12-16, owner: left out of chains' second part) (was 3i; was 3f)

A smaller layout for a chain's on-screen window: the arrows only (**◀** and **▶**), without the
chain's title row and the Prev and Next labels, for a commander who wants as little on the screen
as possible. Saved per button (a chain's entry in `"screen_buttons"`), switched from the window's
right-click menu. Prev and Next would keep their mouse-over (the macro they'd move to, with its
contents), so nothing is lost by the labels going.

Since [PR #257](https://github.com/Marthisdil/GW2_Chat_Messages/pull/257) (2026-12-17) the full
window has the step button across its width, **< Prev** at the bottom left, **Next >** at the
bottom right and **Start over** between them on the last step (`OnScreenButtons::ChainLayout`):
a compact layout would start from that.

**Advanced option?** No, for the same reasons as chains: it only changes how the window looks, and
each click still moves the chain or sends one macro the player chose.

### f) Brainstorm: "Show all steps" in a chain window (added 2026-12-17, owner) (was 3l; was 3g)

The owner's words: "checkbox in the library, option when right-clicking chained macro button/box
title - show all steps". A chain's on-screen window would list every step, not only the current
one. On hold for more brainstorming (owner, 2026-12-17; asked with the keybinds and title drag
that [PR #261](https://github.com/Marthisdil/GW2_Chat_Messages/pull/261) built).
- **Turning it on:** a **Show all steps** box in the chain's details (beside **Show a button on the
  screen**) and the same item in the window's right-click menu (the title row's included). Saved
  per window, likely as a field of the chain's entry in `"screen_buttons"` (additive), like
  `"locked"`.
- **Where the list goes (decided, owner, 2026-12-17):** between the main button and the **< Prev**
  / **Next >** row: the title row, the main button (the current step), the numbered list with the
  current step marked, then Prev and Next at the bottom as now. A long chain scrolls past 60% of
  the screen's height, like the folder window (`QuickWindow::kMaxHeightShare`).
- **What a click on a listed step does (open):**
  1. **Makes it the current step**, nothing sent; the main button still sends. Keeps the rule that
     only the main button sends from the window (recommended when asked).
  2. **Sends that step** through `SendMacro`, without moving the chain, like the quick menu's rows.
  3. **Display only:** the list shows the steps and marks the current one; clicks do nothing.
  Whatever is picked: a press must start on the row (SEC-071), and each row's tooltip is the
  chain tooltip for that step.
- **Width:** the window already fits the longest step (`ButtonWin::StepsTextW`), so the list fits
  without changing the width.

**Advanced option?** Proposed **no**: it only changes what the window shows; with option 2 each
click still sends one macro the player chose, as the quick menu does.

## 4. Bigger features

Medium and large items. Order (owner, 2026-12-04): what most players see or use, then the
bigger pickers, then the items that need more brainstorming and sit closest to ArenaNet's
macro policy. (Chained macros moved to section 2 on 2026-12-13, to be built with the
on-screen button.)

### a) Starter packs for roles (added 2026-12-02, brainstorm) (was 4b)

**Difficulty (2026-12-02):** **medium**, mostly content: each pack's macros written, filters set, and every name and line translated into German, French and Spanish; the code reuses `Examples` (one reserved id per pack, or plain copies with none).

Next to **Add the example macros**: optional packs a player picks from, for example *Commander
(WvW and squads)*, *Raids and strikes*, *Fractals*, *Trading and LFG*, each a folder of ready
lines with filters set (squad broadcasts for commanders, map-filtered callouts). Built in and
translated like the examples.
- **Player:** useful macros on day one. **Developer:** content work and translations; reuses
  `Examples` (each pack needs its own reserved id, or none and a plain copy).

See also section 6, item p ("What do you play?" in the welcome, added 2026-12-31).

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
     under "Signed language files" in section 5) would make a changed index fail.
   - Offline or GitHub down: the window says so, and the built-in packs (if any) still show.
   - Translations: one file per pack and language (`commander.de.json`), or a pack with texts
     in several languages; the window shows the player's language first, then English.
3. **Shared by players, outside the addon:** packs as plain export files posted anywhere (a
   forum, Discord), imported with the Import window as today, or as a share code (built, see section 7, item r). No code beyond what's there, but nothing reviewed either.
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

### b) A tabbed macro editor, chosen in the settings (added 2026-11-26) (was 4e; was 4d)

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

**Decided (owner, 2026-12-23):** not now: it would double every editor check and screenshot.

**Advanced option?** No (2026-11-26): a display preference on the options page, useful to
anyone with a small window or a big text size; nothing surprising, and nothing to do with
sending.

### c) A chat link picker (items, skills, waypoints) (added 2026-12-02, brainstorm) (was 4d; was 4h; was 4g)

**Difficulty (2026-12-02):** **large**. Skills are a manageable list, but the GW2 API has no search by name for items: it lists about 70,000 ids, fetched in pages of 200 per language, so the item list means a big download and cache (or only items the player looks up by id). Waypoint codes need the continent and floor data (the location placeholders, section 8, item j, would have needed the same data).

Waypoint and item links are typed as text today (`[&BDAEAAA=]`), which means finding the code
somewhere else first. A **Link...** button next to the message box: search the GW2 API's items,
skills or waypoints by name (in the player's language), and it inserts the chat code at the
cursor. Cached like `maps.json`, fetched on a worker thread.
- **Player:** trading, LFG and guild missions ("meet at [waypoint]") in seconds. **Developer:**
  medium; reuses `Http` and the map cache pattern. Waypoint codes need the map data.
- Points to settle: how big the item list is (download on demand by search, not all of it), and
  that only the API's own codes are inserted (no free-form decoding).

**Advanced option?** No: it inserts ordinary chat text, like typing it.

### d) Timed lines ("Pull in 5... 4... 3...") (moved from section 5, 2026-11-23, for more discussion) (was 4e; was 4i; was 4h)

**Advanced option (owner, 2026-11-25):** when it's built, it goes behind the **Advanced options**
checkbox (`src/Advanced.*`; `docs/design.md`, "Advanced options"): hidden, and not working, while
the box is off.

A delay per line (e.g. one second between lines) for countdowns. Raid leaders would like it, but
it's the idea closest to ArenaNet's macro policy. The policy was read on 2026-11-23 (see the
wiki's ArenaNet's policies page): it's about gameplay (skills, farming, bots, playing while
away) and asks that each macro is a single action you start again. A countdown is still one
press sending chat lines once, but it runs on its own for several seconds, so decide with
care (and say so when registering with Raidcore).

### e) Show every letter a player can type, in our own windows (added 2026-12-09, from B6; with "Fonts for other scripts", added 2026-11-21) (moved from section 3 to section 4, 2026-12-19, owner; was 3d; was 4f; was 4g; was 4h; was 4k)

Nexus' fonts cover Latin with accents, so other letters show as `?`. This item also holds the
older "Fonts for other scripts" idea (2026-11-21: load a font of our own with the missing glyph
ranges). **Model:** Opus for the code (font loading in `UiFont`/`entry.cpp`, a resource in the
`.rc`, `Ui.cpp`); the measuring step is small and comes first.

**On hold (2026-12-24, owner):** until the next Nexus release, whose code (not released yet) finds
missing letters in Windows' own fonts. Then, before any font work, do the in-game check in
`docs/design.md`, "Fonts on hold": do `č ł ж 中 한` show in the library, the editor and the quick
menu at every text size, and what does the frame rate do when new letters appear? If they show,
this item is done or nearly so. Also, before any work on Polish, Czech, Hungarian or Turkish: paste
lines P40 to P47 of `docs/reference/paste-test.txt` in game chat at the smallest text size (they
were only tried at the largest).

Found in in-game check B6: `č` shows as `?` in the macro editor, so Nexus' font has Western
accents (Latin-1) but not the Central European letters (Latin Extended-A: č ě ł ő ś ž ...).
A Czech or Polish player, whose code page (1250) can type those letters, can't read their own
line in the addon, though it's sent correctly (SEC-045). Same for Cyrillic (1251), Greek (1253),
Turkish (1254) and the East Asian code pages. **Cyrillic and Greek are covered by the same
merge** (they show `?` today too), so Russian and Greek players are served as well.

- **First, measure:** with `ImFont::FindGlyphNoFallback`, log which ranges each Nexus font
  really has (Latin Extended-A, Cyrillic, Greek, ...), once at load. Maybe only some sizes lack
  them.
- **The ranges to cover:** at least the letters of the PC's own code page (`GetACP`), since only
  those can be typed (`CodePage::CanType`); Latin Extended-A covers 1250 and 1254 and most of the
  Baltic page (1257).
- **Fonts, if Nexus' lack them:** a font with an open licence (Noto Sans, OFL), embedded as a
  resource (the updater ships only the DLL), loaded with `Fonts_AddFromMemory` and merged into the
  font we use (`MergeMode`, glyph ranges limited to what's needed to keep the atlas small); the
  `ImFont*` arrives through a callback and is never kept (`CLAUDE.md`). Latin Extended-A, Greek
  and Cyrillic together add maybe 100-200 KB; Chinese, Japanese and Korean stay a later, separate
  decision (fonts of several MB; see "Brainstorm: languages that need other fonts").
- **Checks:** the font atlas size and the frame time (`docs/performance.md`), the Text size
  dropdown (each size), and that the game's own windows look the same (Nexus' atlas is shared).
- The special character picker has a built-in font since 2026-12-23 (`docs/design.md`, "Special
  character picker"): `src/SymbolFont.*` loads one through Nexus, and what it found about released
  Nexus' font building applies here too. "More text sizes from a font of our own"
  (section 5) stays separate: merging glyphs into Nexus' fonts needs no font of our own for sizes.
- **Advanced options:** suggested **no**: it's about reading your own text, for every player on
  such a PC, and changes no behaviour.

### f) Brainstorm: themes for the library, windows and buttons (added 2026-12-16, owner) (moved from section 3 to section 4, 2026-12-19, owner; was 3g; was 4g; was 4h; was 4i; was 4l)

**The owner's request (2026-12-16, verbatim):**

```text
Brainstorm the idea of themes for the look/feel of the library, windows, buttons, etc. We need to determine IF it's possible with the Nexus framework, and, if so, coming up with how to implement, etc. If it IS possible, we need to also create a wiki page on creating themes for users, as well as brainstorm the idea of a new repo for themes and user submissions in a library they can select from
```

**Who it's for (owner, 2026-12-16):** players who don't use Pie UI, or who use it but have the
**Use Pie UI's theme** box unticked. When that box is ticked, Pie UI's theme is followed, as now
(`src/PieTheme.*`, `docs/design.md`, "Pie UI theme"), and it **wins over our own themes**.

Points for the brainstorm (nothing is decided; the first job is to answer "is it possible"):
- **Feasibility with Nexus:** very likely yes, in the way the Pie UI theme already works: ImGui
  1.80 style colours (`ImGuiCol_*`) and sizes (rounding, padding, borders) pushed around **our own
  windows only** and popped after, never changed on Nexus' shared ImGui context, which the game's
  other addons and Nexus' own windows use. To check: which parts are drawn outside our push
  (popups, tooltips, the on-screen buttons, the quick menu window, Nexus' options page), fonts
  (a theme can't add fonts; the Text size setting stays separate) and anything an ImGui 1.80
  style can't express (gradients, images, per-widget shapes).
- **Settings:** whether the setting becomes one **Theme** choice (Default, our built-in themes,
  and **Pie UI** as one of its options, which keeps "Use Pie UI's theme" as that option and wins
  as it does now), or stays a separate box next to a theme dropdown. A single choice is simpler to
  explain; a saved `"pie_ui_theme"` setting must keep its meaning (`CLAUDE.md`: never give a
  setting a new meaning under the same name), so a new key (for example `"theme"`) and an
  additive migration.
- **A theme file format:** a small JSON file (a name, an author, a format number, colours as
  hex values per style slot, a few sizes), versioned like the language files. It is an
  **untrusted input** (a player or a download can supply one): size and depth caps, only known
  keys, colour and number ranges checked, unknown fields ignored (`FromNewer`), never code or
  paths. When it's built: `docs/security-review.md` gets it, and a changes-only scan covers it.
  The rules live in a pure module with tests (like `PieTheme` and `Localization`), no Nexus or
  ImGui dependency.
- **A wiki page on making themes** (only if feasible): the file format, each colour slot with a
  screenshot, where to put the file, and how to share one. It goes into `_Sidebar.md` and
  `Home.md`; the Quick Start Guide (section 7, item h) links to it.
- **A themes repository with user submissions:** a separate GitHub repository where players
  submit a theme (an issue or PR form), each reviewed and checked before it's published
  (validated against the format, size limits, readable contrast), with a preview picture. It is
  like the macro pack library (section 7, item gg): the addon lists the themes
  from an **address built into the addon** (never one from a file or a macro), fetched through
  `Http` on a worker thread and shown in a picker; a download goes through the same checks as a
  theme file. Open: who reviews, the licence for submitted themes, versioning and updates.
- **Frame rate:** a theme is a handful of style pushes per window per frame, the same cost as the
  Pie UI theme today; nothing per macro. The picker's list is cached.
- **Advanced options (to decide in the brainstorm):** proposed **no** for picking a built-in
  theme (a look, nothing surprising, off means the default look). A downloaded or hand-made theme
  file, or the repository browser, could sit behind the box or behind its own opt-in, like the
  own language files (`"own_language_files"`); to decide with the format.
- **Whole-UI changes:** in-game checks and screenshots for every window in each built-in theme,
  with the box off and on; the welcome tour and error window must stay readable in all of them.

### g) Keep `macros.json` somewhere else, shared between computers (added 2026-12-21, owner; designed 2026-12-22, not scheduled) (moved from section 1 to section 4, 2026-12-22, owner; was 1l; was 4h; was 4i; was 4j; was 4q)

The goal: put the library in, for example, a Dropbox folder, so several computers use the same
macros at the same time, with **only one able to change them**. Designed, but the owner set no
build date and no release for it.
- **Owner's answers (2026-12-21):**
  1. For **players**, behind **Advanced options**.
  2. **First in gets write access**, with a lock file; a computer that finds the lock is
     **read-only**. Brainstorm a **Take over editing** button.
  3. A read-only computer can **send but not edit**: macros and hotkeys work and pick up the
     writer's changes while the game runs.
- **The catch with Dropbox:** a Windows file lock is not passed on by Dropbox (or OneDrive and the
  like); it only works on a real network share. So the lock has to be a small file beside the
  library, and sync delay means two computers started close together, or one that is offline, can
  both think they are the writer. "Only one writer" can be made very likely, not guaranteed.
- **Decided (owner, 2026-12-22):**
  1. **Folder missing or unreachable:** each computer keeps its last good copy locally, starts from
     it read-only and keeps trying. It never counts as a first run and never writes an empty
     library.
  2. **Advanced options turned off:** syncing stops; the last copy stays, read-only but sendable,
     so hotkeys don't change meaning. A bar offers **Open the Advanced tab** and **Go back to my
     own library**.
  3. **Starting and going back:** the player's own local `macros.json` is never touched. A folder
     that has a library: use it after showing its folder and macro counts. An empty one: offer to
     copy the player's library there. Going back offers the old library or a copy of the shared one.
  4. **What's shared:** everything in `macros.json` (macros, chains, hotkeys, favourites, pins,
     trash bin). Per computer: settings, backups, chain steps, on-screen buttons. Hotkeys that
     differ per computer: maybe later.
  5. **Order:** the library's order (A-Z or by hand) is saved with the shared library and every
     computer follows it, so one set to A-Z can't re-sort a library arranged by hand.
  6. **Lock:** `macros.lock` beside the library, with a random computer id, a name the player can
     change (it starts as the Windows computer name) and a counter. The counter goes up every 2
     minutes; unchanged for 10 minutes means the lock is left over (a crash, a closed laptop); the
     computers' clocks are never compared. Before each save the writer checks that the lock is
     still its own and the file hasn't changed since it read it; if either changed, its version is
     saved locally under another name and it goes read-only with a message. Never overwrite.
  7. **Take over editing:** the writer saves and lets go by itself, with a notice, unless someone
     edited there in the last 2 minutes. With no answer after 2 minutes the player can force it
     after a warning.
  8. **Text file links** sync only on the computer where the link was made; the others send the
     saved lines (else a link in the shared file could make another computer write a `.txt` at a
     path it never chose).
  9. **Choosing the folder:** a box to paste the path into, with a **Check** button. Not the
     Windows folder dialog: it loads other programs' Explorer extensions into the game, so it stays
     out of players' builds. Network shares are allowed only when typed there.
- **Also:**
  - Say in the library window who is editing ("Read-only: being edited on <computer>").
  - Read-only computers watch the file and reload it, like the newer-format read-only state
    (`FromNewerVersion`, which also covers computers on different addon versions) plus text file
    links' once-a-second poll.
- **Threading:** an online-only file or a dead network drive can block for a long time, so
  shared-folder work gets its own thread, apart from the writer thread that saves the settings. The
  render thread never waits on it, and unloading must not hang on it.
- **Security:** anyone who can write to that folder can change what a hotkey sends, and the file
  changes while the game runs. It's an untrusted input: same checks and size limit as other
  libraries, never swapped in during a send or an edit. `docs/security-review.md` gets an update
  when it's built, and that release needs the full audit.
- **Saved files:** additive: new settings, one new field for the order, and the lock file with its
  own format number. The `macros.json` format number stays.
- **Size:** large. **Model:** Opus (saved files, `Storage`, `Ui.cpp`). Suggested split: two PRs
  that ship together (first the shared folder and read-only use, then the lock, editing and take
  over).

**Advanced option?** Yes (owner): a rare need with surprising behaviour. Wiki: yes, when built.
CHANGELOG: when built.

### h) Brainstorm: translate the special character picker's names (added 2026-12-23, owner) (was 4i; was 4j)

The picker is built (section 7, "Special character picker"); its names are English only at
first. That's about 700 short names in German, French and Spanish. The tests require those languages
to be complete for every `TX` text, so the names must stay outside that check until this is
decided.

**Advanced option?** No: the same as the picker.

## 5. Later, or when someone asks

### a) More text sizes from a font of our own (added 2026-11-21)

Separate from "Show every letter a player can type, in our own windows" (section 4): merging
glyphs into Nexus' fonts doesn't need a font of our own for sizes, though this could reuse the
font that item embeds. The Text size dropdown (built, see
`docs/design.md`, "Text size") offers only the fonts Nexus provides, so there are usually just
2-4 sizes. If that's not enough:

- Add a font of our own with `Fonts_AddFromFile`/`FromMemory` and change its size with
  `Fonts_Resize` (it arrives through a callback; never keep the `ImFont*`), offering for example
  12-28 px, or a slider.
- Whether to follow the game's own interface size (MumbleLink's identity `uisz`) as the default.

### b) Brainstorm: languages that need other fonts (added 2026-11-23)

Brainstorm a list of languages that would need fonts of their own (for example Chinese, Korean,
Japanese, Russian and other Cyrillic, Greek, Arabic or Hebrew), and for each: where to get a font
with a licence that allows shipping it (Noto, for example), how big it is, how the addon would
store it (embedded as a resource, since the updater ships only the DLL, or downloaded into the
addon folder), and how it's loaded (`Fonts_AddFromMemory`, glyph ranges; see "Show every letter a
player can type, in our own windows" in section 4, which covers Latin Extended-A, Greek and
Cyrillic).

**On hold (2026-12-24, owner):** like that item, until the next Nexus release. Which languages show
where (our windows now and with the next Nexus, and game chat) is in
`docs/reference/gw2-languages.md`, "Which letters show".

### c) Signed language files (added 2026-11-21)

Security signatures on translation files where the checksum is checked to make sure the file
comes from our repository and not some random 3rd party (where the file is rejected if it
doesn't pass the test).

- Points to settle: a real signature (a private key kept by the maintainer, the public key in
  the DLL) versus a list of checksums built into each release (which only covers files that
  existed at release time); what happens to a translator's own file while they test it (an
  "unsigned, use anyway" switch?); and how the release workflow signs the files.

### d) The GW2 wiki as a map fallback (left from the map picker, 2026-11-23)

Old or removed maps the API doesn't list. The wiki refused automated requests when this was
tried (HTTP 403), so this needs another way in, or a list built into the addon.

### e) More mouse buttons as hotkeys (added 2026-11-20)

Mouse 3/4/5 now need Ctrl, Alt or Shift (built 2026-11-21, see `docs/design.md`, "Hotkeys").
The left and right mouse buttons stay refused, with or without Ctrl, Alt or Shift (decided by the
owner 2026-11-23, documented in the README and the wiki's Sending Macros page). Still to look at:

- Extra mouse buttons beyond 5 (gaming mice usually send them as keyboard keys, which already
  work).
- Depends on in-game check F2: whether mouse buttons reach our hook at all while the pointer is
  over the addon window.

### f) Emote list, and which emotes the player has (added 2026-11-21) (moved from section 4 to section 5, 2026-12-23, owner; was 4c; was 4f; was 4e) (was 5g)

**Decided (owner, 2026-12-23):** not now. Which emotes an account has can't be reliably detected
through the API. Look again if the API's list becomes complete.

**Findings (2026-12-23):**
- The API's `/v2/emotes` lists only 14 emotes. The GW2 wiki's Emote page lists 71, 46 of them with
  an unlock item (25 are available to every account).
- `/v2/account/emotes` wasn't tried (it needs a key); it could be expected to cover no more than
  the same 14.
- The API gives each of its emotes' commands in English, French, German and Spanish, though some
  are missing. The wiki has them for all but 3 (`/clap`, `/fingerguns`, `/lean`).
- In game, `/emotelist` lists all emotes, and trying a locked one says what unlocks it.
- `@` after an emote aims it at the target; `*` syncs it with others.

Start with a built-in list (no API key needed); the "which emotes the player has" part can come
later. Investigate pulling the list of emotes (from the wiki, or from the game/API directly), so
a line can pick an emote instead of typing `/wave` by hand. Also find out whether we can see
which emotes the player has: many have to be earned or unlocked. Then decide what to do about the
ones they don't have.

To look into (written before the findings above; corrected where they settle it):
- **Where the list could come from:**
  - The GW2 API's `/v2/emotes` (no key needed) is incomplete (14 emotes, see the findings). It
    could be cached like `maps.json`.
  - The wiki's emote page as a fallback. Scraping a wiki page is fragile, so it's only for
    whatever the API lacks.
  - A built-in list, updated with addon releases.
  - Whether the game client itself exposes the list. Probably not, since MumbleLink has no emote
    data.
- **Emotes in the player's language:** the commands differ per language (`/wave`, `/winken` ...).
  The API doesn't have them all; the wiki has nearly all (see the findings).
- **Which emotes the player has:** the GW2 API's `/v2/account/emotes` may list the unlocked
  ones (at most the 14 above, see the findings). It needs the player's API key with the `unlocks` permission. Nexus has no shared API key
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

## 6. New ideas to discuss

Re-ranked 2026-12-02 (brainstorm after #128-#132), most worth doing first. Each idea is weighed
for players (how many need it, how often) and for development (size, risk to game input, and
whether it helps finish section 1). In short: small things that
help new players and the in-game testing first (setup check, send log, test checklist, lock),
then sharing and everyday comfort, then looks, then the Advanced-only and big items, and last
what touches the input path the most. Earlier history: ranked 2026-11-23 and 2026-11-24;
Duplicate, the map refresh, own language files, notes, split a long line and the quick menu
keyboard moved to section 2, and the Blish HUD import to section 1 (2026-11-26); filters by
character or profession were dropped (not needed), and timed lines moved to section 3. On
2026-12-02 (owner) ten ideas were rated for difficulty and moved: the channel tags, the setup
check, folder colours and the send log to section 2; the test checklist, sharing as text, the
chat link picker, starter packs, the tabbed editor and translator mode to section 3.
On 2026-12-14 (owner) five ideas were removed (see section 8) and five new ones added at the end
(suggested by Claude from what is built, removed and still open; the owner rates them).
On 2026-12-31 nine ideas (k to s) were added at the end (suggested by Claude, listed by the owner,
not rated yet; no player request is behind them, ArenaNet's policy page couldn't be re-read that
day, and each keeps to one press or click sending one macro). The same day the owner reordered the
older ideas and moved three of them to section 1a. On 2027-01-02 (owner) item t, left over from the
built hotkey overview, was added at the end.

### a) Pause all hotkeys with one switch (added 2026-12-14, suggested) (was 6f)

A toggle in the toolbar and the quick menu: while paused, no macro hotkey fires (the library, the
quick menu and Send now still work). For a raid leader on voice, a screen share, or a
fight where a stray key must not send. Never blocks or consumes a key (the hook only ignores
the press, as it does while a text box is open); the state shows clearly so nobody wonders why
a hotkey is dead.
- **Player:** one safe off switch instead of clearing hotkeys. **Developer:** small; a flag
  checked where the render thread matches presses (`Ui.cpp`), plus the toggle and its text.
- Points to settle: saved across sessions or reset on load (suggest reset, so it can't be
  forgotten), and whether the in-game check needs a banner while paused.

**Advanced option?** No: a visible safety switch, off by default (like "Lock the library").

### b) Lock the library (added 2026-12-02, brainstorm) (was 6a)

A padlock button in the toolbar: while locked, the tree and the editor can't be changed (no
drag, rename, delete, line edits; the grab handles are greyed), but everything can still be
sent, searched and previewed. With grab handles on every row, a stray drag in the middle of a
fight is now easy.
- **Player:** a library set up once stays as it is. **Developer:** small; one flag checked where
  actions are queued (`s_Pending`), plus greyed controls.
- Points to settle: saved in `settings.json` or only for the session; whether the quick menu's
  right-click Favourite still works while locked.

**Advanced option?** No: a simple, visible safety switch, off by default.

### c) Select several macros at once (added 2026-12-14, suggested) (was 6e)

Ctrl+click and Shift+click in the library tree to pick several macros and folders, then move,
delete (to the trash bin), set a favourite, set the same filter, or export them in one go. Today
every action is one node at a time, which is slow for a library of hundreds (after an import,
say).
- **Player:** tidying a big or freshly imported library. **Developer:** medium; the tree's
  selection is a single id today, the `Action` queue works on one node, and the move rules
  (6 levels, unique names) must be checked for the whole set before any of it is applied.
- Points to settle: what the details pane shows for a selection, and drag and drop of a set.

**Advanced option?** No: standard list selection, and a single click behaves as before.

### d) Undo for edits (suggested 2026-11-23) (was 6c)

Ctrl+Z in the library for the last few changes (rename, move, delete, line
edits), like Undo import but for everyday edits. Bigger; needs a snapshot or change list.
Advanced option? No (2026-11-26).

### e) A radial quick menu (added 2026-12-02, brainstorm) (was 6d)

Hold the quick menu key and flick the mouse towards one of up to eight favourites, release to
send. Fast for a few callouts in combat.
- **Player:** the quickest way to send. **Developer:** bigger, and close to the input path: the
  hold-and-release reading must never block or swallow game input (Nexus InputBind events only),
  and a release outside a slice must send nothing.

(suggested 2026-12-31) Best left until button boxes (section 7, item ll) and "A quick menu that's
ready to type" (item o) are out, as they may cover the same need.

**Advanced option?** Yes: rare need and surprising behaviour for anyone who presses the key
expecting the normal menu.

### f) Mark newly imported macros until they are seen (added 2026-12-14, suggested) (was 6i)

After an import or "Add the example macros", the new macros show a small dot in the tree until
the player opens them (or clicks **Clear marks**), and a "New" filter in the search box lists
only those. A big import (a whole library, Chat Shorts) is otherwise hard to review: the new
macros sit among the old ones.
- **Player:** knowing what an import added. **Developer:** small; a set of node ids in
  `settings.json` (not in `macros.json`, so the library's format is unchanged), dropped when a
  node is deleted.
- Points to settle: whether duplicates and restored-from-trash macros count as new (suggest no).

**Advanced option?** No: a marker only, no behaviour change.

### g) Snooze a due box (added 2026-12-23, owner) (was 6j)

A **Snooze** choice on a scheduled macro's due box ("remind me in 5 minutes"), for a player who's
in the middle of something and doesn't want to skip the turn. Scheduled macros are built (section 7,
item x).
- Points to settle: fixed or chosen delays, and what happens when the next turn comes first.

**Advanced option?** No (proposed): one more button on the box, and nothing is sent without a
click.

### h) Schedules in UTC (added 2026-12-23, owner) (was 6k; was 6o)

A schedule's times given in UTC, so an event time doesn't shift when the player's clocks change
(summer time, a change of time zone). Scheduled macros are built (section 7, item x).
- Points to settle: a choice per schedule or one for all, and how the box and the library show a
  UTC time beside the local one. It changes what's saved.

**Advanced option?** Yes (proposed): a rare need, and a time that isn't the player's own clock is
easy to get wrong.

### i) Event presets for a schedule (added 2026-12-23, owner) (was 6l; was 6p)

Pick a meta event from a list and its times are filled in. Scheduled macros are built (section 7,
item x).
- Points to settle: where the times come from and who keeps them up to date (built into the addon,
  so no new download), and whether it needs "Schedules in UTC" first, as event times are set in
  UTC.

**Advanced option?** No (proposed): it only fills in a schedule, which helps new players most.

### j) Re-explore repeating macros that send by themselves (added 2026-11-24, split 2026-12-23, owner; was part of 4f) (was 6m; was 6q; was 6m)

**Lowest priority (owner, 2026-12-23).** The notes below are the automatic sends taken out of
"Scheduled and repeating macros"; the version that sends only on a click is built (section 7,
item x, "Scheduled macros").

**Findings (2026-12-23):** ArenaNet's macro policy (read again 2026-12-23; page last updated
2025-03-27) prohibits unattended macros and asks that each macro be a single action needing the
user's input before it repeats, so a macro that repeats by itself conflicts with it. Our wiki's
ArenaNet's policies page and the README promise that nothing is sent on a timer.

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
  - Whether it shares the per-line delay with timed lines (section 4): both are "wait, then
    send".

**Advanced option?** Yes, if it's ever built.

### k) A chain moves on after sending (added 2026-12-31, suggested)

A tick box per chain, off by default: after the current step was really sent, the chain moves to
the next step. A failed or refused send doesn't move it, and it stops on the last step. A six-step
chain takes 6 clicks instead of 11 (6 sends and 5 **Next**). **This reopens the owner's decision
of 2026-12-04 that only Next moves the chain** (`docs/design.md`, "Chained macros", decision 7).
- **Player:** about half the clicks during a meta. **Developer:** small; a saved setting.
- Points to settle: whether it also applies to a send from the quick menu, which never moves the
  chain today; the 1-second guard against a double click sending two steps; where the setting is
  saved and whether exports carry it.

**Advanced option?** No (proposed): it is off by default, and each click still sends one macro.

### l) A key that sends the current chain step (added 2026-12-31, suggested)

One press sends the current step of the chain window used last (the one the Prev and Next keys
move). With item k, a whole meta event runs without the mouse; one press still sends one macro.
**This reopens the owner's decisions "no hotkeys in chains" (`docs/design.md`, "Chained macros",
decision 7) and the `CLAUDE.md` input safety rule that the chain keys never send, so the owner
must agree both.**
- **Player:** lead a meta from the keyboard. **Developer:** medium; a built-in hotkey
  (`src/Hotkeys.*`: it only listens, never blocks a key, ignored while a text box is focused), not
  a Nexus InputBind. It touches the input path: Opus, high effort, and the full security audit
  before its release.
- Points to settle: what happens with several chain windows or a hidden one; clash warnings.

**Advanced option?** No (proposed): leading a meta isn't a rare need.

### m) Hide on-screen buttons that aren't active here (added 2026-12-31, suggested)

A setting, off by default: buttons and chain windows whose macro, folder or chain isn't active on
this map or game mode are hidden instead of dimmed, and come back where they are active (the
**Example: Battle in Tarir** window appears in Auric Basin). **This reopens the owner's decision of
2026-12-16, "dimmed, no option to hide it instead"** (`docs/design.md`, "On-screen buttons").
- **Player:** less clutter on the screen. **Developer:** small.
- Points to settle: one setting for all or per button; how to reach a hidden button to unlock or
  untick it; a button appearing under the pointer (the half-second guard the schedule boxes use);
  scheduled boxes (suggest never hidden by this, so a due turn isn't lost); and how it fits with
  button boxes, whose first version leaves out showing only on chosen maps.

**Advanced option?** No: a look setting, off by default.

### n) Hotkey sets (added 2026-12-31, suggested)

Mark folders as sets ("Raid", "Fractals", "Meta train") and switch the active set from the toolbar
or the quick menu. Only the active set's hotkeys, plus those in no set, work.
- **Player:** the same few keys do different jobs, also where map and game mode filters can't tell
  activities apart. **Developer:** medium to large; additive saved data, and it changes which
  hotkeys fire (input path: Opus, high effort).
- Points to settle: how the active set is shown on the screen; how the shared-hotkey check treats
  sets; whether the active set is kept after a restart; whether a key may switch sets.
- Related: item a, "Pause all hotkeys with one switch".

**Advanced option?** Yes (proposed): a rarer need, and a key that does nothing because another set
is active would surprise anyone who didn't set it up.

### o) A quick menu that's ready to type (added 2026-12-31, suggested)

A setting, off by default: the quick menu window opened by its key starts with the cursor in its
search box, so key, a few letters, Enter sends. Today the box must be clicked first. **This reopens
the owner's decision of 2026-12-16 that the box isn't focused on opening, because a menu that stays
open mustn't keep the game's keys** (`docs/design.md`, "Quick menu window"). The catch, to be said
in the setting's tooltip: while the box has the keyboard, movement and skill keys type into it
instead of reaching the game, until a macro is sent or Escape.
- **Player:** sending by name without the mouse. **Developer:** small, with input path care
  (`src/TextInput.*`).
- Points to settle: closing on Escape (today it needs a click in the window first); letting go of
  the keyboard on a click in the game; a movement key held down when the menu opens (it must not
  get stuck); the key that opened the menu not landing in the box.

**Advanced option?** No (proposed): a setting that is off by default.

### p) "What do you play?" in the welcome (added 2026-12-31, suggested)

The first-run welcome asks what the player does (commander, raids and strikes, fractals, guild and
social) and suggests matching packs. A new way to do "Starter packs for roles" (section 4, item a):
the packs go in the macro pack library, so a new or fixed pack doesn't need a release.
- **Player:** useful macros on day one. **Developer:** medium, mostly content.
- Points to settle: who writes and translates the packs; how a pack is marked for a role; nothing
  downloaded until the player clicks; what shows without internet; the tour.

**Advanced option?** No: it is for new players.

### q) Check the Chat key on the first run (added 2026-12-31, suggested)

The welcome warns when Nexus has no Chat key set, and says what to do, before a first send fails.
Today **Check my setup** only runs on a click (in the settings, or from the error window after a
failed send), or when the report form opens.
- **Player:** a new player fixes it before it matters. **Developer:** small; it reuses the check
  (`GameBinds_IsBound(GB_UiChatFocus)`, `src/SetupCheck.*`), which only reads and presses nothing.
- Points to settle: only the Chat key or the other lines too; whether it shows again until it's
  fixed; whether players who updated see it (the welcome shows only on a first run).

**Advanced option?** No: it's for new players.

### r) A Tidy up window (added 2026-12-31, suggested)

One list of what may need attention: macros with the same text, empty macros, lines over the
limit, clashing hotkeys, each with a click that opens it in the library; never-sent macros too once
"How often each macro is used" (section 3, item d) is built. It changes nothing by itself.
- **Player:** keeping a library of hundreds of macros in order. **Developer:** medium; the checks
  mostly exist. The list is built when the window opens and cached, never walking the library
  every frame.
- Points to settle: which checks; whether chains and scheduled macros count; deleting from the
  list (to the trash bin).

**Advanced option?** No: it only reads and shows.

### s) Squad message templates (added 2026-12-31, suggested)

Keep several squad messages (the text a commander sets for the squad, which players see on
joining), with a counter for its limit and a **Copy** button; the player pastes it into the game's
squad window. A search excerpt of the GW2 wiki puts the limit at 250 characters; to check in game,
with line breaks and symbols. Old WvW forum posts recommend having one ready and refreshing it
often. A new angle on "Copy to clipboard as a fallback" (section 8, item e, removed 2026-12-14):
this text can't be sent through chat, so copying is the only way.
- **Player:** the squad message is ready when a squad forms. **Developer:** medium.
- Points to settle: where they live in the library; never sendable as a macro; exports and packs;
  the clipboard is only written on the player's click.

**Advanced option?** No (proposed): it only copies text on a click.

### t) Show your hotkeys on the screen while you play (added 2026-12-31, suggested) (was part of 1a c; was part of 6h)

(suggested 2026-12-31) It could also show on the screen while you play, with only the keys
active on this map.

Not decided. The **Hotkeys** window it grew from is built
([PR #481](https://github.com/Marthisdil/GW2_Chat_Messages/pull/481); section 7, item oo), and its design
(`docs/design.md`, "Hotkey overview") left the on-screen version out of that PR.

**Advanced option?** To be decided with the idea.

## 7. Completed

Features and updates we built from this list (from 2026-12-12 on; earlier ones were taken out of
this file as they were built, and `docs/design.md` marks them "built ... from the todo list"). The
title is struck through; the full details, with the owner's decisions, are in the `docs/design.md`
section named. Only items we decided **not** to implement go to section 8, Removed.

### a) ~~Help (?) button in the library's toolbar~~ (added 2026-12-12, owner; built 2026-12-12, [PR #212](https://github.com/Marthisdil/GW2_Chat_Messages/pull/212))

Details: `docs/design.md`, "Help menu". Advanced options: no.

### b) ~~Special characters the code page lacks: the paste path~~ (added 2026-12-09, plan agreed 2026-12-10, owner; built 2026-12-12, [PR #213](https://github.com/Marthisdil/GW2_Chat_Messages/pull/213), released 2026-12-13)

Details: `docs/design.md`, "Pasting characters the code page lacks". Advanced options: no.

The full decision record follows (moved here whole from section 1, item b, on 2026-12-16, owner).
`CLAUDE.md` and the lab docs cite its steps by number ("steps 2 and 4", "step 5"): the step
numbering below is unchanged.

#### ~~Special characters the code page lacks (added 2026-12-09 as "Paste lines the game can't take when typed", from SEC-045; plan agreed 2026-12-10, owner)~~


**Status (2026-12-14): shipped.** The plan was decided in step 5 (the automatic paste, B, not
behind Advanced options, the allow-list settled by AG and AG2). The paste path was built
2026-12-12 and released in **2026.12.13.2018** (Rel, 2026-12-13), together with the
replace-with-a-space question (PR #214, SEC-046) and the typing fix (PR #216). What it does is in
`docs/design.md`, "Pasting characters the code page lacks": `src/PasteRules.*`, `src/Clipboard.*`,
`SendPlan`'s `Paste` step, `Sender.cpp`'s `PasteText`, the editor's red lines with **Why?**; the
in-game checks are session AJ (all passed). The full audit of the input path is done: areas A, B
and D were scanned clean (PRs #220 to #222), and area C was skipped by the owner (its only
change is the licence line). **Still open, kept in section 3:** the "pasted" tags and the
picker's paste list ("Pasted lines: the follow-ups"). ("Replace a character the game can't take
with the nearest one" was removed on 2026-12-14: see section 8.) The rest of this item is the record of the decision, kept because
`CLAUDE.md`, `docs/design.md` and the lab docs refer to its steps by number.

*(History from here: how the decision was reached.)* The game only takes typed characters from the PC's code page, so a line with ★, ♥ or an emoji
(on a Western PC) is refused (`docs/design.md`, "Typed as code page bytes"). The game's chat box
itself holds Unicode: pasted text arrives whole. The game still drops some characters even when
pasted (☀ in the owner's test), so no way makes every line work; only what the chat font draws
(`docs/reference/gw2-chat-characters.md`) is worth sending. **Model:** Opus (input path).

**How Chat Shorts does it** (read 2026-12-10; source read again line by line 2026-12-12:
`agaertner/bhud-extended`, `Utils/ChatUtil.cs` and `Utils/KeyboardUtil.cs`): every line is
pasted, its chat command included (`/p text`; a whisper pastes `/w text`, then the recipient,
then Tab and Enter), so the game reads a command from pasted text. `Send` saves only the
clipboard's text (`CF_UNICODETEXT`: an image or a copied file is lost; with no text, the line
stays on the clipboard), puts the line there, and opens chat with **`SendInput`** after
releasing both Shift keys with `SendInput`. `Paste` is separate `SendInput` calls: left Ctrl
down, V down, V up, a 50 ms sleep, Ctrl up (each retried for up to 500 ms); a failed V returns
early and leaves Ctrl down. Enter follows at once, and the text is put back in a `finally`
straight after Enter, without checking that the game has read the clipboard or that nothing
else changed it. It never checks that the game is the foreground window (only MumbleLink's
text focus) or that the player's keys are up, and it marks nothing to keep out of clipboard
history. Both `SendInput` and releasing the player's Shift break our input rules, so its way is
not an option as it is; step 4's B below takes its working core (a real Ctrl+V through
`SendInput`) and closes each gap.

**The plan, in order:**

1. **No new sending path:** "Replace a character the game can't take with the nearest one"
   (removed 2026-12-14, section 8) and the clearer red line; the picker (section 3) offers only what this PC can
   type. Done in the wiki 2026-12-10: the chart of usable characters with Alt codes, and the FAQ's
   why.
2. **Experiments, no clipboard code of ours.** A local-only lab (a compile-time switch like the
   frame recorder's, never in a published release, checked by CI like `check_no_recorder.ps1`)
   with one button per try. Each opens chat, types or pastes, and **never presses Enter**: the
   owner reads the chat box and presses Escape, so nothing reaches anyone.
   - **E1, messages:** `WM_UNICHAR` with ★; `WM_IME_CHAR` with ★ (expected: back to code page
     bytes); `PostMessageW` `WM_CHAR` ★ through the normal queue (expected `?`).
   - **E2, Ctrl+V without `SendInput`** (the owner copies `★♥č test` from Notepad first, so the
     addon never writes the clipboard): (a) `WM_PASTE`; (b) `WM_CHAR` 0x16; (c) on the window
     thread, Ctrl down in that thread's own key state only (`GetKeyboardState`/`SetKeyboardState`,
     never the physical or async state), V down and up, the state put back in a scope guard;
     (d) Ctrl down, V, Ctrl up as messages, Ctrl up guaranteed by a scope guard.
   - **E3, only if one of E2 works:** does the game read the clipboard at once? The lab pastes,
     then changes the clipboard straight away; which text shows says when the game reads it.
   - **E4:** a pasted line break and a long text: `/p abc⏎def` while not in a party (an early
     send only gets "not in a party"), and 250 characters (cut at 199?).
   - **E5:** which pasted characters show (fills in the reference doc for the picker).
   - Optional, knowledge only: whether the game reads UTF-8 bytes when Windows' "Use Unicode
     UTF-8" beta setting is on (never asked of players).
   - **Built 2026-12-10** (`feature/char-lab`): `src/CharLab*.*` (`CHATMSG_CHAR_LAB`, local
     builds only), run as in-game session AF (`docs/in-game-tests.md`). E4 and E5's texts are put
     on the clipboard by the owner's click on a Copy button, as Copy report does; E3 is the only
     try that writes it.
3. **Decide from the results:**
   - `WM_UNICHAR` (or another message) works: that's plain typing, no clipboard. Type the
     characters the code page lacks with it; **not** behind Advanced options.
   - Only E2 (c) or (d) works: build the paste path below.
   - Only `SendInput` works: don't build it. Pasting stays out unless the owner makes an
     exception to the input rules.
   - **Result (in-game session AF, `625d6dc`, 2026-12-11): the last case.** No message put ★
     in the box (`WM_UNICHAR` and `WM_IME_CHAR` nothing, `PostMessageW` `WM_CHAR` a `?`), and
     none of E2's four ways pasted anything. Only `SendInput`'s Ctrl+V is left (Chat Shorts
     shows it works), and it breaks the input rules, so **the paste path isn't built**:
     characters the PC's code page lacks stay refused, and step 1 (the nearest character) is
     the answer. E3 to E5 never ran (they need a working way). Reopen this only if the owner
     makes an exception to the input rules, or Nexus adds a way to send Unicode text to the
     game. The lab (`src/CharLab*.*`, `Sender::StartLab`) stays in local builds for now: remove
     it in a later cleanup, or keep it to retry after a Nexus or game update.
4. **Reopened (owner, 2026-12-12): pasting by hand works, so is a safe `SendInput` paste
   possible?** The owner pasted four batches into chat with a real Ctrl+V
   (`docs/reference/gw2-chat-characters.md`, "Pasted by hand"): about 32 useful symbols show
   (★ ☆ ♥ ♠ ♣ ♦ ♪ ☠ ☮ ☯, arrows, ∞ √ ≈ ≠ ≤ ≥, circled numbers and letters, shapes); ☀ ☺, music
   signs from ♫ on, ⚔ ⚡ ⚠ ⛔, Dingbats, Greek, Hangul, Hebrew, Thai and Arabic don't; box drawing
   shows small and doesn't join. The game's font is patchy within a block (☠ shows, ☀ doesn't),
   so only characters tested one by one can be allowed. Typing them is closed for good: E1c showed
   that a Unicode `WM_CHAR` arrives as `?` (the window isn't a Unicode window), and `SendInput`'s
   own Unicode typing (`KEYEVENTF_UNICODE`) ends in the same `WM_CHAR`. Only the clipboard and a
   real Ctrl+V get them in, so the clipboard is now proven necessary.
   - **Fuller results first:** in-game session AG pastes `docs/reference/paste-test.txt` by hand
     (every character of the promising blocks, labelled so a blank still shows which it was, at
     the largest and smallest chat font size). It also tells whether a pasted `/s` works.
     **Result at the largest size (2026-12-12):** a pasted `/s` works, and about 1,130
     characters outside Windows-1252 show: nearly all geometric shapes, arrows, circled and
     bracketed numbers and letters, maths operators and technical symbols, ★ ☆ ♥ ♠ ♣ ♦ ♪ ☠ ☯,
     subscripts, CJK brackets and the CJK ideographs tried. Blank: Dingbats, ☀ ☺ ☎, the zodiac,
     fractions, Roman numerals, currency but €, Greek, Cyrillic, Hangul, kana, fullwidth letters,
     emoji, and the box and block characters that reach the top of the line. Latin Extended-A
     adds only ı Ł ł, so other languages' letters gain almost nothing: the paste path is for
     symbols. The list and the details: `docs/reference/gw2-chat-characters.md`, "Pasted, every
     character". Still open: AG2 (22 lines at the smallest size), AG5 (what a friend sees) and
     AG6 (Alt codes in the game's chat).
   - **Both ways below need an allow-list:** a small table (a new pure module with tests) of
     exactly the characters AG finds showing at every font size. A line's character is typed (on
     the code page, as now), pasted (on the list) or refused (anything else: sending a blank is
     pointless). The special character picker offers the list as its own group, marked
     "pasted"; the wiki chart gets a "Pasted symbols" section.
   - **A. Assisted paste, no `SendInput`** (recorded 2026-12-12; the owner finds it unfriendly:
     extra key presses just for some characters): the sender opens chat and types the channel
     command as now, puts the message on the clipboard (the rules below), and a small box says
     "Press Ctrl+V, then Enter". The player presses both (real keys, nothing injected); when the
     chat box closes, the clipboard is put back and the next line goes. Escape or 30 s: clipboard
     back, macro stopped. **Advanced option?** No: the player presses the keys.
   - **B. Automatic paste with `SendInput`** (**chosen**, owner, 2026-12-12, step 5). Only lines with
     a character on the allow-list; the channel command and a whisper's recipient still typed,
     only the message pasted. The rules below, plus:
     - **Only Ctrl+V uses `SendInput`.** Chat still opens with `GameBinds_Press`, text is still
       typed with `WM_CHAR`, Enter and Escape are still messages. Each event carries our tag in
       `dwExtraInfo`; our hotkey hook ignores tagged events.
     - **Nothing held down:** right before, no key or mouse button is physically down
       (`GetAsyncKeyState`, read only, as `PopMissed` does). Wait up to 2 s for a hotkey's keys
       to be let go, else abort. Never release a key of the player's.
     - **Only into our chat box:** the game window is the foreground window and focused,
       `IsGameplay`, and our chat box is focused (`IsTextboxFocused`), all checked right before
       the call.
     - **Ctrl+V must be free:** refuse if Ctrl+V is bound in the game's or Nexus' key files
       (`GameBinds`, `InputBinds.json`), so the paste can't also fire something.
     - **Ctrl never left down:** if `SendInput` inserts fewer events than asked, the missing
       key-ups go at once, in a scope guard.
     - **One call if the game allows it.** Microsoft documents that one `SendInput` call's events
       are never interleaved with the player's own keys. But AF's E2c (Ctrl in the thread's key
       state) and E2d (Ctrl as messages) failed, so the game reads Ctrl from the async key state
       or raw input: if it asks `GetAsyncKeyState` when it handles V, a single call may already
       have put Ctrl back up (likely why Chat Shorts holds Ctrl 50 ms). So the lab tries both:
       **E6a** one call (Ctrl down, V down, V up, Ctrl up); **E6b** Ctrl down, V down and up,
       then Ctrl up after the game's next frame. If only E6b works, the hold is the shortest that
       works; our chat box is focused throughout, so a key the player presses in it goes into the
       chat box as Ctrl+key.
     - **Clipboard back only after the box closes** (Enter handled, `IsTextboxFocused` false), and
       only if it's still ours, never straight after Enter (the game may not have read it yet,
       and the player's own text would be sent).
     - **The lab first** (local builds, never Enter): E6a, E6b, then E3 (when the game reads the
       clipboard), E4 (a line break, a long text) and a whisper (recipient typed, message pasted).
       **Built 2026-12-12** (`feature/char-lab-e6`, owner's exception for the lab only): E6a, E6b
       and E6c (Ctrl held 50 ms, as Chat Shorts), with the guards above (no key held for up to
       2 s, game in front, chat open, Ctrl+V unbound, key-ups in a scope guard, events tagged).
       E3 to E5 can paste with them. In-game session AH runs it. The whisper isn't in the lab:
       it waits for the paste path itself.
       **AH results** (`643d72d`, 2026-12-12): E6a pasted nothing (Ctrl down 1 to 2 ms); E6b
       (33 ms) and E6c (50 ms) pasted, and Ctrl was up again every time. So one call isn't
       enough: the game reads the keys once a frame. The game reads the clipboard during the
       Ctrl+V itself (E3), a pasted line break becomes a space and nothing is sent (E4a), and a
       paste stops at 199 characters, as typing does (E4b). For step 5: hold Ctrl for a number
       of frames (as E6b does) and at least a minimum time, not a fixed 50 ms (that fails below
       about 40 fps); the player's clipboard could go back right after the paste instead of
       after the box closes (to decide at step 5). E3's clipboard check (`CharLab::OnlyText`)
       refuses text copied from Windows 11 Notepad or a Chromium browser (their extra formats);
       the paste path needs a check that accepts them.
     - **Rules change:** `CLAUDE.md`'s "Never use `SendInput`" gets one written exception: Ctrl+V
       for a pasted line, under these rules. `docs/security-review.md` and a full audit of the
       input path before the release that ships it. **Model:** Opus.
     - **Compared with Chat Shorts:**

       | | Chat Shorts | B |
       |---|---|---|
       | Opening chat | `SendInput` chat key, releases both Shifts first | `GameBinds_Press`; the player's keys never touched |
       | What's pasted | every line, command included | only lines that need it, message only |
       | Ctrl+V | separate calls, Ctrl held 50 ms | Ctrl held past the game's next frame plus a minimum time (E6a's one call didn't paste) |
       | Player holding keys | not checked | must be up, else wait, then abort |
       | Game in front | not checked | checked right before |
       | Failure halfway | can leave Ctrl down | key-ups guaranteed |
       | Clipboard holding an image or file | lost | refused, with an error |
       | Clipboard history and cloud | recorded | kept out |
       | Clipboard put back | straight after Enter | after the box closes, only if still ours |
       | Clipboard changed by something else | not checked | aborts before Enter |

     - **Advanced option?** **No** (owner, 2026-12-12, step 5). Suggested yes (it presses keys
       through Windows' input, which other programs' keyboard hooks see, and it takes over the
       clipboard); the owner kept the 2026-12-10 rule for the paste path: no on/off, it only acts
       on lines that can't be sent otherwise, and the red warning with its **Why?** link says so
       under each one.
5. **Decide after AG and E6** (owner, 2026-12-12): worth it, yes (AG at the largest size:
   about 1,130 characters outside the code page show); **B**, the automatic paste with
   `SendInput` (AH: it works with Ctrl held past the next frame); **not** behind Advanced
   options. The allow-list: the list in the reference doc as drafted (AG2, 2026-12-12: the
   smallest size draws everything the largest does, and more; only what shows at both is
   allowed). The chat input box draws like the largest size, so a pasted character can look
   blank there and still show once sent: the paste path's help text could say so.

**The paste path's rules** (written 2026-12-10 for a paste without `SendInput`; they hold for
step 4's A and B, except where B says otherwise):

- **No setting (owner, 2026-12-10):** no checkbox to turn pasting on or off, and not behind
  Advanced options. A line that needs it is pasted; the red warning below tells the player.
  Only lines `CodePage::Missing` flags are pasted; the channel command is still typed, only the
  message pasted. Whisper recipients are still typed.
- **Only where it's needed, and said so (owner, 2026-12-10):** pasting is limited to the macros
  with a character that *requires* it (one the PC's code page lacks), and within such a macro to
  the lines that have one; every other macro and line is typed as today.
  Under each line that will be pasted, the editor shows a **red** warning: "This line will be
  pasted into chat, not typed: it has ★ (U+2605) ..., which can't be typed on this PC." with a
  link, **Why?**, to the wiki (Editing macros, "Special characters", and the FAQ entry; a new
  section there on pasting once it's built). The link uses `Storage::OpenWebPage` (built-in
  `https://` addresses only, as the error window's report link). This replaces today's red
  "won't be sent" text for those lines; a character the game can't show even pasted (outside the
  tested groups) could get its own warning, to decide when it's built. The quick menu's and the
  library tree's "pasted" tags: section 3, "Pasted lines: the follow-ups".
- **The player's clipboard is never lost:** paste only when the clipboard is empty or holds text
  only; otherwise refuse with an error ("Your clipboard holds an image or a file..."). No copying
  every format (delay-rendered formats, as Excel's, can hang or be huge).
- **No ghost copies:** our text goes on with `ExcludeClipboardContentFromMonitorProcessing`,
  `CanIncludeInClipboardHistory` = 0 and `CanUploadToCloudClipboard` = 0 (Windows' history and
  cloud sync respect them, many clipboard managers do too).
- **Never paste the player's own text into chat:** put the clipboard back only after Enter, once
  `IsTextboxFocused` is false; check `GetClipboardSequenceNumber` right before the paste, and if
  anything else changed the clipboard, Escape (our box only) and abort.
- **Text checks before pasting:** no control characters (a pasted line break may send early), no
  leading `/` (SEC-013's rule), the 199-unit limit; the same `SendPlan` validation.
- **Threads:** clipboard work on the sender thread, the paste on the window thread
  (`OnWindowThread`), `AnyModifierHeld` still checked first. A failure halfway: Escape if our box
  is open, clipboard back, error report. Never on the render thread.
- **Security:** a new path for untrusted text into the game: tests, `docs/security-review.md`,
  and a full audit of the input path before the release that ships it (done, see the status).
- **Policy:** the same one line per key press as typing; no change for ArenaNet's macro policy.
  Hooking the game's `GetClipboardData` instead (no real clipboard change) was ruled out: it
  changes the game's memory.

**Advanced option?** The paste path: **no** (owner, 2026-12-10, replacing that day's earlier
"yes"): no on/off at all; it only acts on lines that can't be sent otherwise, and the red warning
with its **Why?** link says so under each one. A `WM_UNICHAR`-style typing path, if E1 finds one:
**no** (it's ordinary typing). Step 4's assisted paste (A): **no**. Step 4's automatic paste
with `SendInput` (B): **no** (owner, 2026-12-12, step 5; it was suggested yes).

### c) ~~Pin to Favourites~~ (added 2026-12-07, owner; built 2026-12-15, [PR #243](https://github.com/Marthisdil/GW2_Chat_Messages/pull/243))

Details: `docs/design.md`, "Favourites and recently sent" (the **Pin to Favourites** point). In-game
session AL; screenshots #70 to #72. Advanced options: no.

### d) ~~Keep the quick menu open until a macro is sent, and open it where you want it~~ (added 2026-12-13, owner; revised 2026-12-15, owner; built 2026-12-16, [PR #245](https://github.com/Marthisdil/GW2_Chat_Messages/pull/245))

Two todo items (2a and 2b), built together as the hotkey quick menu window. Details:
`docs/design.md`, "Quick menu window". In-game session AM; screenshots #73 and #74. Advanced
options: no.

### e) ~~A button on the screen for a macro or a folder~~ (added 2026-12-13, owner; reworked 2026-12-15, owner; built 2026-12-16, [PR #247](https://github.com/Marthisdil/GW2_Chat_Messages/pull/247))

Details: `docs/design.md`, "On-screen buttons" (its last point says how chained macros will plug
in). In-game session AN; screenshots #75 and #76. Advanced options: no.

### f) ~~One New button in the library~~ (added 2026-12-16, owner; built 2026-12-16, [PR #251](https://github.com/Marthisdil/GW2_Chat_Messages/pull/251))

Details: `docs/design.md`, "The New button" (**New** > **Macro**, **Folder**, **Button** with its
picker, and a **Chained macro** entry that was greyed until section 7, item g). In-game session AO (V7, V9 and W2
re-tests); screenshots #77 and #78. Advanced options: no.

### g) ~~Chained macros: one button that steps through a list~~ (added 2026-12-04, owner; built 2026-12-16 in two parts: the library side, [PR #252](https://github.com/Marthisdil/GW2_Chat_Messages/pull/252) and [PR #253](https://github.com/Marthisdil/GW2_Chat_Messages/pull/253), then sending, [PR #255](https://github.com/Marthisdil/GW2_Chat_Messages/pull/255); the chain window's layout changed after the owner's test, [PR #257](https://github.com/Marthisdil/GW2_Chat_Messages/pull/257), 2026-12-17; keybinds for Prev and Next and dragging by the title row, [PR #261](https://github.com/Marthisdil/GW2_Chat_Messages/pull/261), 2026-12-17)

Details and the owner's decisions of 2026-12-04 and 2026-12-16: `docs/design.md`, "Chained macros"
(the library side, saved format 2) and its part "Sending" (the step, the on-screen chain window with
**Prev**, **Next** and **Start over**, the quick menu's Chains entry, **New** > **Chained macro**,
the example chain). In-game sessions AP and AQ; wiki page "Chained macros". Advanced options: no.
Left out and added to section 3: "A compact chain window" (section 3, item e); the chain packs repository
stayed an idea then (built since: section 7, item gg). The owner's request, kept as the record:

**The owner's request (2026-12-04, verbatim):**

```text
chained macros (it's own section in the library, down towards the bottom, above the trash bin) - used for having a number of macros in a re-orderable list but only 1 button to push.  smaller NEXT button below the main button showing the title of the next macro (that when clicked, changes the main button's macro to the next one) along with a PREV button (to take back to the previous).  useful for things like meta trains where you have a series of instructions you wish to send to your group/squad/guild.  each macro in the chained macro list would have the same features/functions as any other standalone macro EXCEPT that they cannot have hotkeys assigned to them (to prevent sending out of order).

allow the possibility to have multiple chained macro buttons displaying on the screen (perhaps each with a title bar stating the name of the chained macro series with the macro button and PREV and NEXT buttons under OR a chained macro window where you can assign the macros used for that window and the window shows all buttons as appropriate?  need to brainstorm this one) - again, use case example:

community with multiple guilds in it needs the following for a 4 event meta event train community event:

  guild spams to all 3 guilds (its own chained macro window/button):
    macro 1 - initial formup message with event name, starting waypoint/info for 1st sub-event, etc.
    macro 2 - formup message with event name (possibly different from macro 1), waypoint/infi for 2nd sub-event
    macro 3 - formup message with event name (possibly different from macro 1/2), waypoint/info for 3rd sub-event
    macro 4 - formup message with event name (possibly different from macro 1/2/3), waypoint/info for 4th sub-event
  - each macro is setup with sending a message to /g1, /g2, and /g3 with the contents of each macro above

  instruction messages (in its own/separate chained macro window/button):
    macro 1a - instructions for 1st event phase 1a
    macro 1b - instructions for 1st event phase 1b
    macro 1c - instructions for 1st event phase 1c
    macro 2 - instructions for 2nd event
    macro 3a - instructions for 3rd event phase 3a
    macro 3b - instructions for 3rd event phase 3b
    macro 4a - instructions for 4th event phase 4a
    macro 4b - instructions for 4th event phase 4b
    macro 4c - instructions for 4th event phase 4c
    macro 4d - instructions for 4th event phase 4d
    macro 4e - instructions for 4th event phase 4e
  - each macro is setup with sending a message to /g1, /g2, /g3, /squad (or broadcast), and /map with the contents of each macro above

the commander would see the buttons for each chained macro setup, each with their own PREV/NEXT buttons underneath, would use them as appropriate, and when ready, click NEXT to move to the next macro in the chain - clicking the chained macro button would send messages as configured.

mousing over the buttons will show their respective messages that would be sent in a tooltip window as a review (in case someone mistakenly clicks prev/next and gets themselves "off script"

review the above feature request, analyze its feasibility, ask me as many clarifying questions that you need to get full understanding, present options for the display and use of this feature on the screen - it shouldn't go against ArenaNets macro policy because it's only sending messages when you click the button (like clicking any other macro)
```

### h) ~~Quick Start Guide (a wiki page)~~ (added 2026-12-16, owner; built 2026-12-17, moved from section 1, item f)

Details: the wiki page `docs/wiki/Quick-Start-Guide.md`, linked from the top of `README.md`, from
`Home.md` and as the first page after Home in `_Sidebar.md`. Decided by the owner (2026-12-16 and
2026-12-17): the default setup only (**Advanced options** off); eight short steps (install and the
Chat key, the examples, a folder and a macro, Preview and Send now, a hotkey, the quick menu, a
favourite and an on-screen button, a chain) and a closing list of where the rest is; existing
pictures reused where they fit, with new rows #94 and #95 in `docs/screenshots.md`. The library's
sort order isn't mentioned. **Kept up to date:** every PR that adds a main feature updates the
guide in the same PR (the wiki rule in `CLAUDE.md`). Advanced options: n/a (documentation).

**The owner's request (2026-12-16, verbatim):**

```text
Quick Start Guide - generate a new wiki page with a quick start guide - quick step by step, with some screenshots, creating a macro, folder, marking a favorite, creating a new button on screen, etc. keep it updated as we add new, main, features. at the top of the readme, have a link to the quick start guide wiki entry
```

### i) ~~Sort A-Z by default, manual order as a setting~~ (added 2026-12-13, owner; built 2026-12-17, PR #268)

Details: `docs/design.md`, "Library order" (the setting **Arrange the library by hand**, the
**Sort A-Z?** window, how an existing library is treated on the first start). In-game session AR
(with A2, U4 to U7, V7, AP1 and AP5 updated); screenshots #96 to #98. Advanced options: no. The
owner's request, kept as the record:

**The owner's request (2026-12-13, verbatim):**

```text
feature - enable sorting a-z by default - folders at top, standalone macros after, at every level.  checkbox in the appropriate tab in settings to enable manual sorting (which would enable the drag/drop handles).  if manual sorting is enabled, clicking the Sort A-Z button at the top of the window would display a confirmation warning along the lines of "You have enabled manual sorting. Clicking this button could move folders/macros from where you set them.  Is this what you want to do?" with a Confirm/Cancel selection.  If confirmed, sort as directed (and leave manual sorting enabled in settings).  section 3 of todo
```

### j) ~~A note on the chain itself~~ (added 2026-12-19, owner; built 2026-12-22, [PR #289](https://github.com/Marthisdil/GW2_Chat_Messages/pull/289))

Details: `docs/design.md`, "Chained macros". It's saved as `"chain_note"`, not the `"note"` this
item first proposed: builds that already have chains would drop a `"note"` on a chain. In-game
AP15, AP16 (AP5 and AQ5 changed); screenshot #99. Advanced options: no.

### k) ~~No "Send one line at random" in chains~~ (added 2026-12-19, owner; built 2026-12-22, [PR #289](https://github.com/Marthisdil/GW2_Chat_Messages/pull/289))

Details: `docs/design.md`, "Chained macros" and "Send one line at random". Advanced options: no.

### l) ~~Clear a clipboard the paste can't handle~~ (added 2026-12-20, owner; built 2026-12-22, [PR #290](https://github.com/Marthisdil/GW2_Chat_Messages/pull/290))

Details: `docs/design.md`, "Input safety" (**Clearing a picture or a file**). A correction to this
item's answer 3: text with a picture or rich text beside it did not "already work". It is still
refused, as before, and is never cleared. The clear happens only right before the paste, not
before the macro starts. In-game AJ13 to AJ15; screenshot #100. Advanced options: yes.

### m) ~~An Advanced tab in the settings~~ (added 2026-12-20, owner; built 2026-12-22, [PR #288](https://github.com/Marthisdil/GW2_Chat_Messages/pull/288))

Details: `docs/design.md`, "Advanced options" (**The Advanced tab**). In-game Y5, Y7 and Y10.
Advanced options: no (it's the box's own home).

### n) ~~Keep the checklist windows open when Advanced options is turned off~~ (added 2026-12-20, owner; built 2026-12-22, [PR #288](https://github.com/Marthisdil/GW2_Chat_Messages/pull/288))

Details: `docs/design.md`, "Test checklists". In-game X9. Local builds only.

### o) ~~Local builds read the test and screenshot lists from a folder~~ (added 2026-12-21, owner; built 2026-12-22, [PR #291](https://github.com/Marthisdil/GW2_Chat_Messages/pull/291))

Details: `docs/design.md`, "Test checklists". In-game X15. Local builds only.

### p) ~~Review the in-game tests and screenshots lists for places that moved~~ (added 2026-12-20, owner; done 2026-12-22, [PR #293](https://github.com/Marthisdil/GW2_Chat_Messages/pull/293))

Both lists, the wiki and the README reviewed; `tools\check_doc_places.ps1` is the kept checker
(`docs/design.md`, "Test checklists", **Stale places**). Advanced options: n/a (documentation and
a developer tool).

### q) ~~A published schema for `macros.json`~~ (added 2026-12-02; built 2026-12-22, [PR #296](https://github.com/Marthisdil/GW2_Chat_Messages/pull/296))

Details: `docs/design.md`, "Saved files" (`docs/macros.schema.json`, checked by the tests and
`tools\check_schema.ps1`). Advanced options: no (documentation and tests, nothing in game).

### r) ~~Share a macro or chain with a share code~~ (added 2026-12-17, owner, with "Share a macro as a short text", added 2026-12-02; built 2026-12-22, merged 2026-12-23 UTC, [PR #299](https://github.com/Marthisdil/GW2_Chat_Messages/pull/299))

Details: `docs/design.md`, "Import / export" (**Share codes**); how a code is made and read is on
the wiki's `Share-Codes` page. Works for a macro, a folder and a chain. Decided on the way: a text
code only, without a link and so without any network; no compression in this version; notes and
hotkeys stay out; **Paste from clipboard** reads a code, so there's no second paste button.
In-game J14 and J15; screenshots #101 and #13 (retake). Advanced options: no.

### s) ~~Addon text bugs found by the wiki audit, A1-A5~~ (added 2026-12-23, owner; built 2026-12-23, [PR #307](https://github.com/Marthisdil/GW2_Chat_Messages/pull/307))

Details: texts only, so no `docs/design.md` section. Help texts now name on-screen buttons
(waiting for chat, the Send log, and the same omission in the cooldown, filter and **Only
active** texts), notes (both search boxes), the map list's refresh after a game update, and no
"Lines tab" or "Raw text tab". The Send log doesn't name chain windows: their sends are logged as
on-screen button sends. In-game check AC6. Advanced options: no.

### t) ~~A screenshot mode (local builds only)~~ (added 2026-12-02; decided 2026-12-22 and 2026-12-23, owner; built 2026-12-23, [PR #309](https://github.com/Marthisdil/GW2_Chat_Messages/pull/309); was 1d)

Details: `docs/design.md`, "Screenshot mode"; how to use it: `docs/screenshots.md`. The switch is a
file of its own (`screenshot_mode.json`), not a setting: `settings.json` mustn't be written while the
demo library is in use. In-game checks X16 to X18. Advanced options: no.

### u) ~~Send a bug report or feature request from the game~~ (added 2026-12-17, decided 2026-12-23, owner; built 2026-12-23, [PR #311](https://github.com/Marthisdil/GW2_Chat_Messages/pull/311); was 1d)

Details: `docs/design.md`, "Reports from the game". The addon opens GitHub's form pre-filled and the
player submits it: a web service of our own, or a token in the DLL, were decided against (owner).
Found on the way: GitHub can't pre-fill a dropdown, and its sign-in page has the tightest limit.
In-game checks AI3 to AI7 and N4; screenshots #102 and #103. Advanced options: no.

### v) ~~Special character picker, with the paste list~~ (added 2026-11-20, owner; decided 2026-12-12 and 2026-12-23, owner; built 2026-12-23, [PR #312](https://github.com/Marthisdil/GW2_Chat_Messages/pull/312); was 3i, and part 2 of 3a)

Details: `docs/design.md`, "Special character picker"; what's in it and what's left out:
`docs/reference/gw2-chat-characters.md`. Names are English only for now (section 4, item h,
"Brainstorm: translate the special character picker's names"). In-game session AT; screenshot #104. Advanced
options: no.

### w) ~~Preview in the game's chat look~~ (added 2026-11-29, owner: from the UI review; decided and built 2026-12-23, [PR #315](https://github.com/Marthisdil/GW2_Chat_Messages/pull/315); was 3g)

Details: `docs/design.md`, "Preview in the chat look"; the colours: `docs/reference/gw2-chat-look.md`.
The player is always "You", and only Preview has the look for now (owner), not the editor's line rows
or the tooltips. In-game checks B3b and B7; screenshot #29. Advanced options: no.

### x) ~~Scheduled macros~~ (added 2026-11-24 as "Scheduled and repeating macros", split 2026-12-23, owner; built 2026-12-24, [PR #331](https://github.com/Marthisdil/GW2_Chat_Messages/pull/331) and [PR #333](https://github.com/Marthisdil/GW2_Chat_Messages/pull/333); was 4e)

Details: `docs/design.md`, "Scheduled macros". PR #331 is the library side (the Scheduled section, saving,
import and export), PR #333 the boxes (timing, the quick menu, the send log). Nothing is sent without the
player's click. In-game sessions AU and AV; screenshots #106 to #113. Advanced options: no.

### y) ~~Chain packs in German, French and Spanish; a folder per language; facts files out of the repo~~ (added 2026-12-24, owner; built 2026-12-25 UTC, [PR #339](https://github.com/Marthisdil/GW2_Chat_Messages/pull/339) and [PR #341](https://github.com/Marthisdil/GW2_Chat_Messages/pull/341); was 1e)

Details: `docs/design.md`, "Chain packs in four languages". PR #339 is the move and the scripts, PR
#341 the 36 translated packs. **Still owed:** in-game check AS7 hasn't been run, no native speaker has
read the texts, and the names that stayed English are listed in PR #341's description. Advanced
options: no (files to download and import).

### z) ~~A sound checkbox per scheduled macro~~ (added 2026-12-26, owner; built 2026-12-27, [PR #370](https://github.com/Marthisdil/GW2_Chat_Messages/pull/370), [PR #371](https://github.com/Marthisdil/GW2_Chat_Messages/pull/371) and [PR #376](https://github.com/Marthisdil/GW2_Chat_Messages/pull/376); was 3h)

Details: `docs/design.md`, "Sounds for scheduled macros". Built together with item aa. Advanced options: no.

### aa) ~~Custom sound choices for the per-macro sound~~ (added 2026-12-26, owner; built 2026-12-27, [PR #370](https://github.com/Marthisdil/GW2_Chat_Messages/pull/370), [PR #371](https://github.com/Marthisdil/GW2_Chat_Messages/pull/371) and [PR #376](https://github.com/Marthisdil/GW2_Chat_Messages/pull/376); was 3i)

Details: `docs/design.md`, "Sounds for scheduled macros". PR #370 is the choice and the volume, PR #371 fixes two
problems found in review, PR #376 the player's own WAV files. Advanced options: no.

### bb) ~~Get packs: show only the packs you don't have~~ (added 2026-12-28, owner; built 2026-12-28, merged 2026-12-29 UTC, [PR #425](https://github.com/Marthisdil/GW2_Chat_Messages/pull/425); was 1e)

Details: `docs/design.md`, "The Get packs window": the **Only packs I don't have** tick. In-game check AW22, passed with `71e8bd9`. Released in 2026.12.31.0551.
Advanced options: no.

### cc) ~~A Get packs button in the library's toolbar~~ (added 2026-12-28, owner; built 2026-12-28, merged 2026-12-29 UTC, [PR #425](https://github.com/Marthisdil/GW2_Chat_Messages/pull/425); was 1f)

Details: `docs/design.md`, "The Get packs window". The button sits just before **Import and export**, and the two
older ways to open the window stay. Released in 2026.12.31.0551. Advanced options: no.

### dd) ~~Show a button on the screen from the library's right-click menu~~ (added 2026-12-28, owner; built 2026-12-28, merged 2026-12-29 UTC, [PR #425](https://github.com/Marthisdil/GW2_Chat_Messages/pull/425); was 1h)

Details: `docs/design.md`, "On-screen buttons". Chains have the item too; for a scheduled macro it takes the place
of **Open box**. In-game checks AN13, AN14 and AW21, passed with `71e8bd9`. Released in 2026.12.31.0551. Advanced options: no.

### ee) ~~Error alerts get cut off on the right side of the screen~~ (added 2026-12-28, owner, a bug; built 2026-12-28, merged 2026-12-29 UTC, [PR #424](https://github.com/Marthisdil/GW2_Chat_Messages/pull/424); was 1i)

Details: `docs/design.md`, "Alerts on the screen": Nexus draws an alert on one line, so the addon puts the line
breaks in. In-game check N6 passed with `71e8bd9`. **Still owed:** check N7. Not done: asking Nexus' author to wrap
alerts, which the item also suggested. Released in 2026.12.31.0551. Advanced options: no.

### ff) ~~Unloading the addon can wait for a slow sound file~~ (added 2026-12-28, owner, a bug; built 2026-12-28, merged 2026-12-29 UTC, [PR #423](https://github.com/Marthisdil/GW2_Chat_Messages/pull/423); was 1j)

Details: `docs/design.md`, "A sounds folder on a network drive" (SEC-087): the addon no longer uses a `sounds`
folder on a network drive. In-game checks L5 and AV30 passed with `71e8bd9`. Released in 2026.12.31.0551, after the
full security audit. **Still owed:** a network drive that dies while in use wasn't tried. Advanced options: no.

### gg) ~~A macro pack library: a separate repository to share chain packs and macro packs, with Get packs, ratings and sharing from the game~~ (added 2026-12-13 as "Chain packs: a separate repository to share chained macros", owner; built 2026-12-25 to 2026-12-29, merged by 2026-12-30 UTC, [PR #345](https://github.com/Marthisdil/GW2_Chat_Messages/pull/345), [PR #346](https://github.com/Marthisdil/GW2_Chat_Messages/pull/346), [PR #348](https://github.com/Marthisdil/GW2_Chat_Messages/pull/348), [PR #359](https://github.com/Marthisdil/GW2_Chat_Messages/pull/359), [PR #362](https://github.com/Marthisdil/GW2_Chat_Messages/pull/362), [PR #365](https://github.com/Marthisdil/GW2_Chat_Messages/pull/365), [PR #432](https://github.com/Marthisdil/GW2_Chat_Messages/pull/432), [PR #434](https://github.com/Marthisdil/GW2_Chat_Messages/pull/434); was 1a a; was 3h; was 4m; was 1e)

(Split from "Chained macros", item g.) The owner's words: "setting up a separate repo for chained macro
packs - where users can submit them, they get reviewed/checked/scanned, then posted - where users can open
the macro library and grab a macro pack for an event, raid, whatever."

Details: `docs/design.md`, "Macro pack library". The library is its own repository,
https://github.com/Marthisdil/GW2_Chat_Messages_Macro_Packs. Advanced options: no.
1. **The library:** PackCheck (`tools/pack_check/`) and our 48 packs moved there, 2026-12-25 (PRs #346
   and #348).
2. **The Get packs window:** search, downloads, updates and connecting folders (PRs #359, #362 and #365),
   released in 2026.12.28.2303.
3. **Ratings and sharing from the game:** PRs #432 (sharing) and #434 (ratings), merged 2026-12-30 UTC
   ("Rating and sharing from the game"). It includes the idea of submitting a pack from the addon with a
   share code (added 2026-12-28; the owner asked "is it possible to have a feature in the addon where a
   user can submit a chain macro pack directly?"): the addon copies the pack and opens GitHub's form, and
   the player pastes and submits it. Ruled out: a server of our own, a GitHub token in the DLL and signing
   in from the addon.

Part 3 was released in **2026.12.31.0551**; in-game session AX passed. **Still owed:** a vote that counts and
its `rated:<id>` label haven't been seen (they need another player's rating).

### hh) ~~Schedule chains: events made of stages, each message sent by your click~~ (added 2026-12-26, owner, as "Brainstorm: chained, scheduled macros"; with "Scheduled chains", added 2026-12-23, owner; moved from sections 3 and 6 to section 1, 2026-12-28, owner; built and merged 2026-12-29 and 2026-12-30 UTC, [PR #427](https://github.com/Marthisdil/GW2_Chat_Messages/pull/427), [PR #433](https://github.com/Marthisdil/GW2_Chat_Messages/pull/433), [PR #436](https://github.com/Marthisdil/GW2_Chat_Messages/pull/436); was 1e; was 3h; was 3j; was 6n; was 1g)

Details: `docs/design.md`, "Schedule chains". A schedule chain is one event made of **stages**, each with a
message, a timer and a count, and one box follows it. Nothing is sent without a click. Brainstormed and
designed with the owner on 2026-12-28, and built in three pull requests
(`docs/superpowers/plans/2026-12-28-schedule-chains.md`):
1. **PR #427:** the rules, the tree, the saved format and exports.
2. **PR #433:** the library: a **Schedule Chains** folder inside **Scheduled**, its pages, moving macros in,
   the trash bin, search and import.
3. **PR #436** (merged 2026-12-30 UTC): the box on the screen that sends the messages, with the quick menu,
   the send log, the wiki, pictures #170 to #177 and `clip-schedule-chain.gif`.

`macros.json` changes in a **breaking** way (format 4, written only while there's something in it); the open
boxes are an additive key in `settings.json`. Advanced options: no.

**The owner's decision (2026-12-30 UTC):** the next release waits for part 3 (since merged): it has rating and
sharing packs and schedule chains together, instead of going out sooner with schedule chains hidden. The
full security audit comes before it (two new untrusted inputs).

**Released in 2026.12.31.0551**, after the full security audit; session AY's release checks, and AV1 to AV4 and AV16
again, passed. **Still owed:** checks AY14 and AY17.

**The owner's words:** "brainstorm the idea of chained, scheduled, macros" (2026-12-26), and
"scheduled macros that can be chained? basically a series of chained macros with different
repeating/timers" (2026-12-28).

**The notes from before the brainstorm** are kept below as the record. Where they differ from the design,
the design counts.

What it would be: a chain whose steps come due at set times, so a meta train follows the clock, for
example a chain in the Scheduled section where each turn's **Send** sends the chain's next step.
Chains and scheduled macros are both built (scheduled macros: section 7, item x). Every step is still
sent only by the player's click (ArenaNet's macro policy). The times are also touched by section 6,
items h (schedules in UTC) and i (event presets), and item g there covers snoozing a due box.

**Starting point for the brainstorm** (Claude's suggestion, included at the owner's request; not
decided): treat them as two features, and design the timed chain first, as it fits meta trains best.
- A **timed chain:** steps in order, each with a clock time or a delay after the step before.
- A **scheduled group:** scheduled macros with separate repeats, started and stopped together.

**Points to consider:**
- **When the steps come due:**
  - One schedule for the whole chain (each turn is the next step), or a time on each step (step 1 at
    7:30, step 2 at 7:45). A meta train may need its own times.
  - A different repeat for each step, for example step 1 every 2 hours and step 2 every 30 minutes.
    If the steps repeat independently, there is no clear "next step" any more.
  - A timer that starts from the step before, for example step 2 comes due 5 minutes after step 1 was
    sent. It keeps the order and suits events that don't start at a fixed time.
- **The box and the current step:**
  - The box shows the step before **Send** is clicked: its title and where it sits ("Next: step 3 of
    7").
  - What happens after the last step.
  - Going back a step from the box.
  - One saved step: the chain's on-screen window (**Next**) and a scheduled box must move the same
    step, so they can't disagree.
- **Missed, skipped and stopped:**
  - Whether a skipped or missed turn moves the chain on.
  - A missed turn on a step with its own time: sent late with a click, skipped, or shown as missed.
  - A closed chain: one whose window is closed, or whose schedule is cancelled in the middle of a run,
    keeps its saved step, so reopening resumes there, not at step 1. A chain deleted during a run
    closes its box, and its schedule goes to the bin with it.
- **Imports:** a chain from another expansion or a pack: an imported scheduled chain arrives not
  started (an import never starts anything), and its times, which someone else wrote, are shown before
  the player starts it.
- **Sending:** a step for a map that isn't active here uses **Force Send**, as a scheduled macro does
  today.
- **The send log:** each step's send is logged with the chain's name, as "Recently sent" shows it.

**Difficulty:** large. **Model:** Opus (`Ui.cpp`, and a new saved setting for the boxes).

**Advanced option?** No (owner, 2026-12-28): nothing is sent without a click, and anyone who runs events
may need it.

### ii) ~~Walk-through videos: the nine wiki clips~~ (added 2026-12-13, owner; built 2026-12-27, merged 2026-12-27 and 2026-12-28 UTC, [PR #390](https://github.com/Marthisdil/GW2_Chat_Messages/pull/390), [PR #392](https://github.com/Marthisdil/GW2_Chat_Messages/pull/392), [PR #394](https://github.com/Marthisdil/GW2_Chat_Messages/pull/394), [PR #395](https://github.com/Marthisdil/GW2_Chat_Messages/pull/395), [PR #396](https://github.com/Marthisdil/GW2_Chat_Messages/pull/396), [PR #398](https://github.com/Marthisdil/GW2_Chat_Messages/pull/398), [PR #400](https://github.com/Marthisdil/GW2_Chat_Messages/pull/400); was part of section 1, item c)

Details: `docs/videos.md`. GIFs made by `tools/doc_pictures/`, each on the wiki page it explains. The
overview video (PRs #391 and #401) is item jj.

### jj) ~~Walk-through videos: the overview~~ (added 2026-12-13, owner, as "Walk-through videos of the features"; posted and linked 2026-12-31, [PR #458](https://github.com/Marthisdil/GW2_Chat_Messages/pull/458); was 1c)

Details: `docs/videos.md`. The owner uploaded the overview after release 2026.12.31.0551:
https://youtu.be/K3zqrQsyKfw, linked from the README, the wiki's Home page and the Raidcore listing. The nine
wiki clips are item ii; two more followed, `clip-schedule-chain.gif` (PR #436) and `clip-share-pack.gif`
(PR #437).

The brainstorm below is kept as the record; what was decided is in `docs/videos.md`.

**The owner's words:** "add to the todo in section 1 - if possible, create an video (or
videos), walking through all features/usage - even if it's just generated and not recorded in
game. brainstorm possibilities"

**Format**
- **One long overview** (8-12 min). Pro: one thing to make and link. Con: goes stale as soon as
  one screen changes, and the whole video has to be redone; few people watch to the end. Effort:
  medium to make, high to keep current.
- **Short clips per feature** (1-3 min, one per wiki page: The macro library, Editing macros,
  Sending macros, the quick menu, hotkeys, Filters, Import and Export, Backups, the paste path),
  plus a 60-second "what is this" first. Pro: a change redoes one clip; each links from its own
  wiki page. Con: more files to track. Effort: a few hours each at first, minutes to redo.
- **Where they live:** hosted on YouTube (free, captions, no repo weight; never committed to the
  repo), linked from the README, the wiki Home page, the matching wiki page and the Help (?)
  menu. The addon never fetches or plays one itself (it only opens the link, as the other Help
  links do). Recommended: short clips, with the overview as a playlist of them.

**Ways to make them**
- **(a) Recorded in game with OBS**, with captions or voice-over. Pro: the real thing, and
  shows the chat box and the sending. Con: needs the game and a quiet instance, takes retakes,
  shows other players' names and chat (must be a private instance, names hidden or blurred), and
  every UI change means re-recording. Effort: high per clip.
- **(b) Generated without the game**: a mock-up of the addon's windows, animated as a slideshow
  (pan, zoom, highlight boxes, captions). Sources: the existing screenshots in `docs/images/`
  (no new work), or screens rendered from the real UI by a small test harness (the ImGui code
  draws to an image; more work, never out of date). Tools: a scripted HTML/CSS page recorded
  headless (Playwright or similar; easy to script and re-run), **Manim** (good for diagrams, heavy
  for screenshots), or **ffmpeg** from stills and a text file of captions (simplest, no extra
  tools, repeatable from a script in `tools\`). Pro: re-run on a changed screenshot; no game, no
  other players. Con: it shows pictures, not the game reacting, so the sending itself is shown by
  a diagram. Effort: a script once (a day), then minutes per clip.
- **(c) Animated GIFs or WebM loops** embedded in the wiki pages (a 5-10 s loop per action:
  open the quick menu, drag a macro, pick a hotkey). Pro: no hosting, plays inline, no
  sound to make. Con: wiki images are linked from `docs/images/` (size limits for the repo; keep
  each loop small, WebM or an optimised GIF, or host it elsewhere); no narration. Effort: low per
  loop, from (a) or (b).
- **(d) Narration:** **captions only** (recommended: no sound to make, works in any language,
  a clip can ship with captions in English, German, French and Spanish like the addon), or
  **text-to-speech** (a free local or cloud voice; pro: spoken, cheap to redo; con: sounds
  synthetic, and one voice per language). Voice-over by the owner: best sound, hard to keep
  current.

**Keeping them current:** tie each clip to its screenshot rows in `docs/screenshots.md` (a column
or a list of the screens it uses). When a screen's row goes back to "Needed", every clip using
it is marked **out of date** in that file, the same way a picture is today, and the clip is
re-run (for (b) that is just the script on the new screenshot). Add the clips as a short section
at the bottom of `docs/screenshots.md` (or its own `docs/videos.md`) with the script that builds
each one and its source rows; the wiki links are changed with the clip.

**Constraints**
- **ArenaNet's assets:** nothing beyond what their content terms allow for fan videos; check
  the current terms before using anything from the game (game footage, the logo, the UI art,
  music). The addon's own screens and the owner's own artwork are fine. Music: none, or music
  with a licence that allows it (never a track from the game).
- **No real player names or chat** in the footage; the game's own names only through made-up
  ones (the example macros' names and the sample library).
- **Advanced options:** a feature behind the box is shown in a clip of its own or labelled
  "Advanced options on" in the caption; the clips for everyday features are shot with the box off
  (the default), then the same screens again with it on where they differ (the project's rule
  that UI designs work both ways).
- No account, key or personal path on screen (the screenshots list's usual rule).

**Advanced option?** **No:** it's documentation, not a feature of the addon.

**Suggested first step** (from before the trial; `docs/videos.md` replaced it): 4-6 short captioned clips made with
approach (b) from the existing screenshots with ffmpeg: *What it is*, *Make a macro*, *Send it
(hotkey and quick menu)*, *Filters*, *Import and export*, and *Backups*. Captions only, English
first, YouTube, linked from the README, Home and the wiki pages. It costs no game time and shows
at once whether the format is worth keeping; in-game recording (a) is a later add-on for the
paste path and the quick menu, where seeing the game react matters. Open: which screenshot set
(many are still "Needed" in `docs/screenshots.md`; the clips wait on them or use placeholders),
and the channel's name and owner.

### kk) ~~Meta chain packs from the GW2 wiki~~ (added 2026-12-19, owner; pilot built 2026-12-19, the rest by 2026-12-23, moved to the pack library 2026-12-25, [PR #348](https://github.com/Marthisdil/GW2_Chat_Messages/pull/348); released with Get packs in 2026.12.28.2303; was 1a a)

Details: `docs/design.md`, "Chain packs in four languages", and `tools/meta_pack/README.md` (the scripts,
which are kept and updated, never rewritten). The packs are in the macro pack library (item gg). Advanced
options: no.

**Still owed:** the in-game checks left in session AS. **Upkeep:** after a game update, run the script
again to flag changed wiki pages.

### ll) ~~Button boxes: one button or container for many things~~ (added 2026-12-28, owner; designed 2026-12-30, [PR #439](https://github.com/Marthisdil/GW2_Chat_Messages/pull/439); built 2026-12-31, merged by 2027-01-01 UTC, [PR #464](https://github.com/Marthisdil/GW2_Chat_Messages/pull/464), [PR #468](https://github.com/Marthisdil/GW2_Chat_Messages/pull/468), [PR #469](https://github.com/Marthisdil/GW2_Chat_Messages/pull/469); was 1a a; was 1f; was item c; was b)

Details: `docs/design.md`, "Button boxes". A small window of coloured squares that does the work of many
on-screen buttons: macros, folders, chains, scheduled macros and schedule chains. Advanced options: no.

**Released in 2027.01.02.1817**, after the security audit. **Still owed:** the open in-game checks of session BA, and
AV1 and AV3 again
(`docs/in-game-tests.md`, "What to run next").

**The owner's words:** "brainstorm the idea of a single button/container that can hold a variety of
things - folders, macros, chains, etc. not sure how it would work, but a user suggested it to me as
they were using 6-7 different buttons on their screen for things. so i told them i'd brainstorm about
it."

### mm) ~~Broadcast to a subgroup~~ (added 2026-12-31, suggested; built 2027-01-01, [PR #484](https://github.com/Marthisdil/GW2_Chat_Messages/pull/484), merged 2027-01-02, released in 2027.01.02.1817; was 1a a)

Details: `docs/design.md`, "Broadcast targets, hotkey overview and pasted lists". A Broadcast line can go to one
subgroup, 1 to 15. "My subgroup" was left out: in game it isn't a broadcast. Advanced options: no.

### nn) ~~Broadcast as a lieutenant~~ (added 2026-12-31, suggested; built 2027-01-01, [PR #484](https://github.com/Marthisdil/GW2_Chat_Messages/pull/484), merged 2027-01-02, released in 2027.01.02.1817; was 1a b)

Details: `docs/design.md`, "Broadcast targets, hotkey overview and pasted lists". A setting the player ticks,
**I'm a lieutenant: broadcast too**, off at every start of the game. Advanced options: no.

### oo) ~~A hotkey overview and printable cheat sheet~~ (added 2026-12-14, suggested; built 2027-01-01, [PR #481](https://github.com/Marthisdil/GW2_Chat_Messages/pull/481), merged 2027-01-02, released in 2027.01.02.1817; was 1a c; was 6h)

Details: `docs/design.md`, "Broadcast targets, hotkey overview and pasted lists". The **Hotkeys** window, with
the problems marked and **Copy as text**. Advanced options: no.

The idea of showing it on the screen while you play is still open: section 6, item t.

### pp) ~~Paste a list, get macros~~ (added 2026-12-31, suggested; built 2027-01-01, [PR #482](https://github.com/Marthisdil/GW2_Chat_Messages/pull/482) and [PR #483](https://github.com/Marthisdil/GW2_Chat_Messages/pull/483), merged 2027-01-02, released in 2027.01.02.1817; was 3g)

Details: `docs/design.md`, "Broadcast targets, hotkey overview and pasted lists". The Import window offers
**One macro per line**, and **New** > **Paste a list...** opens it that way. Advanced options: no.

## 8. Removed

Items the owner decided **not** to implement (first batch 2026-12-14). The title is struck through; the text stays as the record, so the idea is not suggested again by accident. Removed items are never deleted outright. Built items go to section 7, Completed, not here.

### a) ~~Replace a character the game can't take with the nearest one (added 2026-12-10, owner: step 1 of "Special characters the code page lacks")~~

*Removed 2026-12-14 (owner). The text below is kept as the record.*


When a line has characters the PC's code page lacks (the red line from SEC-045), the editor's red
line gets a **Use the nearest characters** button: č → c, ★ → *, ♥ → <3, ← → <-, … only where a
character has no code page form of its own (a Polish PC keeps č). A table of hand-picked stand-ins
plus "drop the accent" (Windows' `NormalizeString`, NFD, then the base letter), never a guess that
changes the meaning; a character with no stand-in stays and stays named. It's an edit the player
sees and can undo by typing, never a silent change at send time. The red line's text also says
*why* ("This PC can only type ... ; see the wiki's Special characters") instead of only listing
the characters.

- No Nexus or ImGui dependency for the table and the rule (a small module or `CodePage`), with
  tests; the button in `Ui.cpp`; new `T("...")` texts translated.
- **Model:** Sonnet for the table and tests is fine; the button is a small `Ui.cpp` change.
- **Advanced options:** **no** (2026-12-10): it only edits the macro's text, which the player sees.

### b) ~~Ask before sending to a big channel (suggested 2026-11-23)~~

*Removed 2026-12-14 (owner). The text below is kept as the record.*


A per-macro "ask first" box, so a macro for Map,
Squad broadcast or Guild shows a small Yes/No before it types anything. Guards against a wrong
click in the quick menu. Points to settle: whether hotkeys skip it, and where the question
shows (a Nexus alert can't take a click). Advanced option? No (2026-11-26): it's a safety
feature.

### c) ~~Character placeholders: `{name}`, `{profession}`, `{spec}`~~

*Removed 2026-12-14 (owner). The text below is kept as the record.*


From MumbleLink's identity (already read for the map), e.g. "LF2M, {spec} here".

- Points to settle: profession and specialization names in the user's language (the GW2 API
  gives them; ids alone come from MumbleLink), and what to send when the identity isn't there
  yet (an error, like an unknown map).

**Advanced option?** No (2026-11-26): like `{map}`, it fills in text from MumbleLink.

### d) ~~Send to another channel once (suggested 2026-11-23)~~

*Removed 2026-12-14 (owner). The text below is kept as the record.*


Right-click a macro in the quick menu > "Send to..." with a
channel list, so a Say macro can go to Party once without editing it. Whisper lines keep their
recipient. Advanced option? No (2026-11-26).

### e) ~~Copy to clipboard as a fallback~~

*Removed 2026-12-14 (owner). The text below is kept as the record.*


**Advanced option (owner, 2026-11-25):** when it's built, it goes behind the **Advanced options**
checkbox (`src/Advanced.*`; `docs/design.md`, "Advanced options"): hidden, and not working, while
the box is off.

When a send is refused (game not focused, a text box already open...), offer "Copy the text"
so the user can paste it themselves. The sender itself still never uses the clipboard; this is
only a user action, and only for one line at a time (or all lines joined).

### f) ~~A random pick inside the macro: `{pick a|b|c}`~~

*Removed 2026-12-14 (owner). The text below is kept as the record.*


**Advanced options:** not behind them (owner, 2026-12-06, with "Send one line at random", built
the same day; it was planned behind them on 2026-11-25). A random choice inside one line sends no
more than the line itself.

Sends one of the choices at random, e.g. `/s {pick hi|hello|o/}`. It brings back the most-used
part of `{txt}` (a random line) with no file reading: every choice is written in the macro.

- Points to settle: the separator (`|`), how to write a literal `|`, whether empty choices are
  allowed, and a limit on the number of choices. The chosen text is a value, so the SEC-013
  mask applies (it can't start a command), and the length check uses the longest choice.

### g) ~~On-screen icon bar for macros (added 2026-11-20)~~

*Removed 2026-12-30 (owner): button boxes (section 7, item ll) take care of it. Their first version
has no full-colour icons (`docs/design.md`, "Button boxes"). The text below is kept as the record.*

**Related (2026-12-13):** "A button on the screen for a macro or a folder" in section 2 is the few-buttons
version of this; its window code is the base for the bar (one window per button, or one window
with many).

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

### h) ~~Keyboard shortcuts in the library (added 2026-12-02, brainstorm)~~

*Removed 2026-12-31 (owner). The text below is kept as the record.*

While the library window has focus (never while a text box is open, never reaching the game):
up/down to move the selection, left/right to fold folders, F2 to rename, Delete to delete (or to
the trash bin), Ctrl+D to duplicate, Ctrl+F to the search box. Not Enter to send.
- **Player:** big libraries without the mouse. **Developer:** small; the actions exist, only
  the keys are new. ImGui's own focus rules keep them out of the game.

**Advanced option?** No: standard list keys, only in our window.

### i) ~~Fill-in values when sending: `{ask:Boss}` (added 2026-12-02, brainstorm)~~

*Removed 2026-12-31 (owner). The text below is kept as the record.*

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

### j) ~~Location placeholders: `{wp}`, `{poi}`, `{area}` (added 2026-11-28)~~

*Removed 2026-12-31 (owner). The text below is kept as the record.*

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
