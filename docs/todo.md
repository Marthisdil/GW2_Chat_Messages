# To-do and ideas

A place to collect ideas, brainstorming and possible features before they are designed or built.
Items here are **not decided** until the owner agrees them. The sections:

- **Sections 1 to 6** hold what is still open. Once an item is agreed and built, its full details
  live in `docs/design.md`; the item here is struck through and moved to **section 7, Completed**
  (a short entry: the struck-through title, the date built, the PR, and where in `docs/design.md`
  the details are).
- **Section 7, Completed:** features and updates we built from this list, struck through.
- **Section 8, Removed:** only items we decided **not** to implement, struck through, with the
  date and "owner". The text stays as the record, so the idea isn't suggested again by accident.

The open sections are in priority order: what comes next after the first release, then requests
from players, quick wins, bigger features, later items, and new ideas still to discuss. Within each
section, items are in priority order too. Items inside a section are lettered (a, b, c ...) so
they are easy to point at and reorder; a letter changes when an item moves or is taken out. (On
2026-12-14 "Requests from players" became section 2 and the later sections moved up by one; on
2026-12-16 "Completed" became section 7 and "Removed" section 8. Dated "moved from section N"
notes written before that use the old numbers.)

## 1. Next, after the first release

Four releases are out (all Rel, numbers-only versions): 2026.12.09.0548 (the first, a regular
GitHub release presented as a beta), 2026.12.09.1951 (the SEC-045 fix and the LGPL licence),
2026.12.10.1514, and 2026.12.13.2018 (2026-12-13: the paste path, the replace-with-a-space
question and the typing fix). The addon was submitted to Raidcore's library on 2026-12-09 and
`docs/nexus-library-listing.md` still lists it as waiting on approval. What's left over from
getting there (refreshed 2026-12-14):

### a) In-game testing

Work through `docs/in-game-tests.md`. Everything the first release needed has passed, and so
have the special-character sessions AE, AF, AH and AJ, the typing session AK, sessions I (I6
passed at `6baa4ee`) and M (M1 to M5 at `44fe326`), A7 and the J12 re-test. Still to run, all
marked "Can wait" in the Progress table, none of them holding anything up (updated 2026-12-14):
- **AG5** (pasted characters, what a friend sees);
- **AG6** and **V10** (Alt codes: need a keyboard with a number pad, which the owner's lacks);
- **G3** (action camera), **R7** (needs session K), **Z5** (needs session K), **J9** (crafted
  files: re-test with the Copy buttons);
- sessions **H** (filters), **U** (the rest after U7), **K** (text file links) and **S1 to S3**
  (Advanced options);
- priority 4: **Q6, Q7, Q9** (languages), **AA3, AA4** (Pie UI) and **AC4** (a backup and a safety
  copy).

One thing to look into from AJ4 (2026-12-13): the error text for a clipboard that holds a picture
or a file shows on screen but may be cut off at smaller resolutions.

The "Progress" table has where each session stands.

### b) Cleanup PR for `Ui.cpp` after the in-game testing (added 2026-11-24)

**Reminder (owner), still held (2026-12-14: the sessions above are still open):** once every session in `docs/in-game-tests.md` has been run and passed,
make one cleanup PR for `src/Ui.cpp` alone (about 8,900 lines at 2026-12-14, no unit tests): run `/simplify`
on it, with no feature changes in the same PR. Rules from `CLAUDE.md` ("`/simplify`"): behaviour
stays the same (texts, popup IDs, JSON keys, the `Action` queue), the input path is left out,
then the build, the tests, `/code-review`, and the in-game checks of every screen it touched,
named in the PR. Not before the in-game testing, so a break can't be mixed up with a feature
bug.

### c) Walk-through videos of the features (added 2026-12-13, owner; a brainstorm)

**Status (2026-12-14):** not started; nothing decided yet (no `docs/videos.md`, no clips, and many
screenshot rows in `docs/screenshots.md` are still "Needed"). The suggested first step below
awaits the owner's go.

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

**Suggested first step (a recommendation to confirm):** 4-6 short captioned clips made with
approach (b) from the existing screenshots with ffmpeg: *What it is*, *Make a macro*, *Send it
(hotkey and quick menu)*, *Filters*, *Import and export*, and *Backups*. Captions only, English
first, YouTube, linked from the README, Home and the wiki pages. It costs no game time and shows
at once whether the format is worth keeping; in-game recording (a) is a later add-on for the
paste path and the quick menu, where seeing the game react matters. Open: which screenshot set
(many are still "Needed" in `docs/screenshots.md`; the clips wait on them or use placeholders),
and the channel's name and owner.

### d) A screenshot mode (local builds only) (added 2026-12-02, brainstorm) (moved from section 5 to section 1, 2026-12-14, owner)

`docs/screenshots.md` asks for 55 pictures in set-ups that take time to arrange. A local-build
switch (like the frame recorder) that loads a demo library and sets the windows up for a chosen
screenshot group.
- **Developer:** consistent pictures and quicker retakes. **Player:** none, so never shipped.

Decided (owner, 2026-12-22):
- **Purpose:** quick, matching retakes.
- **Names:** the addon never shows the player's character or account name; only the game does, and
  the addon doesn't touch that. So the mode hides no names: made-up macros and whisper recipients
  cover it.
- **Demo folder:** a button makes the addon use `<addon>\demo\` for its library and settings,
  after the addon is reloaded in Nexus. The real `macros.json` and `settings.json` aren't opened
  for writing meanwhile, so a crash can't harm them. The screenshot ticks (`checklist.json`) stay
  in the real folder.
- **Content:** a small demo library of its own with the names `docs/screenshots.md` uses
  (Raids > Wing 3, `Meta trains`, `Meta formups`), not the frame recorder's sample library (about
  1,050 test macros).
- **Set up this group:** one button per group in the **Screenshots needed** window. It sets the
  Advanced options box, the settings that group needs, and the windows' sizes and positions.
  Hovering, opening menus and dragging stay manual.
- **Groups covered:** 1 to 4 and 6 to 9 of `docs/screenshots.md`. Sending in game (5) and Pie UI
  (10) stay manual.
- **How you see it's on:** a line in the Screenshots needed window with **Back to my own
  library**; nothing in the windows being photographed.
- **When:** before the owner's next big screenshot sitting.
- **Not chosen:** a script that swaps a prepared folder in (no window sizes, and swapping back by
  hand); staging every picture by a button (too much code to keep in step with the UI).
- **Saved files:** one new setting, local builds only, additive. `check_no_recorder.ps1` must
  still pass.

**Advanced option?** **No** (owner, 2026-12-14; was yes): it is local builds only and never
shipped, so the box has nothing to hide. Its buttons are in the Screenshots needed window, which
opens only with the box on and stays open when a group's set-up turns the box off.


### e) A note on the chain itself (added 2026-12-19, owner)

The owner: on a chain, allow a notes field on the chain's own entry, not just on its macros.
- **Today:** `Node::Note` is a macro's field only. It's written and read in `MacroTree.cpp`
  inside the macro branch (`"note"`), cleaned by `Tree::CleanNote` (10 lines, 1000 bytes, never
  sent) and drawn by `Ui.cpp`'s `DrawNote` in the macro editor. A chain is a folder-type node,
  so it is saved without a note and `DrawChainDetails` has no box: a `"note"` on a chain in a
  file would be dropped or kept only as a newer version's field (`Extra`). So this is new, not
  a switch to flip. Its steps are ordinary macros and already have notes.
- **Why:** the meta chain packs (item 4n; owner's decision 4 and 8) put each meta's UTC schedule
  and the date it was last updated in the chain's note, and chain packs (4m) need a place for
  "what this chain is for".
- **Open points:**
  1. Shown where: the chain's details pane only, or also the chain window's tooltip and the
     quick menu's Chains entry (hover preview, as a macro's note is)?
  2. Searched like a macro's note ("found in its note")?
  3. Copied by `MakeChainFromFolder` (a folder has no note, so nothing to copy), a chain
     duplicate if there is one, and exports/imports (an exported chain carries it; the import
     preview shows it; `Exchange` and `NoteWithSource`)?
  4. Folders of chains: only chains, or every folder under Chains? (Suggest chains only.)
  5. Saved file: **additive** (`"note"` on a chain node, written only when there is one; the
     format stays 2, `kFormatWithChains`). An older version keeps it as an unknown field
     (`Extra`); a test and an addition to `tests/samples/macros_format2.json` are needed.
- **Size:** small (a field, one save/read path, one editor box reusing `DrawNote`, search, export,
  tests); the chain window's tooltip would add a little.
- **Model:** Opus when built (`Ui.cpp` and the saved format).

**Advanced option?** **No** (owner's call to confirm): it's a note that is never sent, macros
already have one without the box, and it's useful to anyone who writes a chain. Hiding it would
only make chains differ from macros.

### f) No "Send one line at random" in chains (added 2026-12-19, owner)

The owner: "chains do not need the send a line at random box to be present (as we will never want
to do that in a chain). same with any macro in a chain series."
- **Today (checked 2026-12-19 against `8f37fc8`):**
  - The box is drawn only by `Ui.cpp`'s `DrawRandomLine`, called from `DrawMacroEditor`. A
    chain's own pane (`DrawChainDetails`) already has none, so for the chain itself nothing is
    to be done. A chain's step is an ordinary macro opened in `DrawMacroEditor`, so it shows the
    box.
  - `random_line` is a macro field (`Node::RandomLine`, saved when true). `Tree::CopyToChain`
    and `Tree::Duplicate` copy it, `MakeChainFromFolder` and a move into Chains go through
    `StripForChain`, which clears only the hotkey, cooldown and favourite, and
    `Exchange::Apply` copies it. So a macro with it set arrives in a chain with it still set.
  - `design.md` ("Chained macros": a chain's macro "has the ordinary editor (lines, random
    line, ...)"; the chain window's step hover and the quick menu's Chains entry list "One of
    these, at random:") describes it as allowed; those lines change with the build.
- **The change:** hide the box on a chain's steps (`DrawMacroEditor`: skip `DrawRandomLine`
  when `InChains(aMacro)`, as `DrawCooldownRow` already is), and keep a step's `RandomLine` off.
- **Open points:**
  1. A step that already has it set (copied in, or from an older file): clear it on the way in
     (add it to `StripForChain`: copy, make-from-folder, move, import **and** loading a file
     already call it, so one line covers all), or keep the flag and just ignore it? A flag that is kept but hidden would be a
     step that quietly sends one line, which is exactly what a chain must not do, so the send
     must ignore it too (`SendMacro`: random only when not a chain step). Suggest: clear it in
     `StripForChain`, ignore it in the send as a second guard.
  2. Moving a step back out of Chains to the library: its random choice is gone (cleared); fine,
     it was off in the chain anyway. Say so in the changelog.
  3. Remove the "random" paths for chains: `RandomTag`, the hover preview's "One of these, at
     random:" and the quick menu's Chains lines, since a step can no longer have it (only
     reachable through a stale flag, so cheap to leave, but dead).
  4. Saved file: **additive** (no new field; a chain step's `"random_line"` is no longer
     written, and one found in a file is dropped on load). The format stays 2. An older
     version reads the file without it. Needs a test in `tests/ChainTests.cpp` (`StripForChain`,
     copy, make-from-folder, load) and the sample `tests/samples/macros_format2.json` checked
     for a step with it.
- **Size:** small (one UI condition, one line in `StripForChain`, the load clean-up, the send
  guard, tests, `design.md` and wiki lines).
- **Model:** Opus when built (`Ui.cpp` and the tree rules).

**Advanced option?** **No**: this removes an option where it makes no sense, so there is
nothing to hide behind the box and no new feature to gate. It works the same with the box off
and on.

### g) Clear a clipboard the paste can't handle (added 2026-12-20, owner)

The owner: "when sending a macro that needs to be pasted in, an option in settings that the user
can check (unchecked by default) where, if checked, and the contents of the clipboard are
something we can't handle (say, an image), the clipboard will be cleared first, so that the
pasting to send will work."
- **Today (checked 2026-12-20 against `16ec531`):** a pasted line needs a clipboard that is empty
  or holds text. `PasteRules::Check` returns `EClip::Other` for a picture, a file or anything
  without a text format, and `ClipboardRefusal` (`Sender.cpp`) refuses the send, before the macro
  starts and again before each paste: nothing is sent, the clipboard is untouched, and the error
  window says "your clipboard holds something that isn't plain text (a picture or a file, for
  example), which the paste would lose. Copy some text instead, or clear the clipboard, then send
  it again." Text is put back after the paste (`Clipboard::Saved` keeps only the text).
- **The change:** a setting, off by default. When on and the check finds `EClip::Other`, the
  sender thread empties the clipboard (`EmptyClipboard` under our owner window) and goes on with
  the paste; the macro then runs as for an empty clipboard. **The player's picture or file copy
  is destroyed and can't be brought back.**
- **Owner's answers (2026-12-20):**
  1. **Clear it**, don't save every format and restore it (copying handles, delayed formats and
     file lists is fragile and big images could hit memory limits).
  2. **Silent once ticked**: no confirm box. The setting's wording says the contents are lost.
  3. **Only `EClip::Other`** counts (no text format at all). Text with a picture or rich text
     alongside it already works and is left alone.
  4. **Settings**, near the paste and sending options, unchecked by default. Wording, roughly:
     "Clear my clipboard when it holds a picture or a file, so a pasted line can be sent. What's
     on the clipboard is lost and can't be brought back."
  5. **Behind Advanced options: yes** (see below). The refusal error that shows today gets one
     more sentence telling the player where to change this: the setting's name, and that it sits
     under Advanced options (with the box off the sentence says to turn that on first).
  6. **Send log: yes**: one entry, "Clipboard cleared (a picture or a file)", naming the kind of
     formats, never the contents; also one line in the Nexus log.
  7. **All three** ways of sending (hotkey, Send now, quick menu) may clear it.
- **Open points:**
  1. The clear happens at the same two places as the check (before the macro starts, before each
     paste); a macro with several pasted lines is cleared once, since our own text and then the
     player's text are put back after that. Check the "put back" step still does the right thing
     when the original was cleared (nothing to put back: leave the clipboard empty).
  2. Settings key (additive, e.g. `"clear_clipboard"`, off unless saved as true); never a new
     meaning under an old name. A macro is never blocked by it (the Advanced rule is the setting
     itself: with the box off the setting does nothing, its value is kept).
  3. Where exactly the row goes, the translations (`T`/`TR`, de/fr/es), and the error text.
- **Rules change:** this changes the input path and `CLAUDE.md`'s "The clipboard" rules (today:
  refuse when it holds anything but text), and `design.md` ("Pasting characters the code page
  lacks": "No setting, and not behind Advanced options"). It needs the owner's OK to change the
  rule before building, Opus, a **high** code review, and a security audit of the paste path
  (`docs/security-review.md`; log it in `docs/security-findings.md`). Also: tests
  (`tests/PasteRulesTests.cpp`, `tests/AdvancedTests.cpp`), `docs/in-game-tests.md` (a check that
  an image on the clipboard is cleared and the line pasted, and that with the setting off it is
  still refused), the screenshot list, the wiki (Editing-Macros "Pasted lines", Settings) and the
  changelog.
- **Size:** medium (a small change in `Sender.cpp`/`Clipboard.*`/`PasteRules.*`, a settings row,
  texts in four languages, tests, docs and an audit).
- **Model:** Opus when built (input path, saved-file setting, `Ui.cpp` row).

**Advanced option?** **Yes**: it is rare (a player who copies pictures and also sends pasted
lines), surprising (a send empties the clipboard), and it destroys the player's data, so it
stays hidden until they have turned Advanced options on. With the box off (the default) the
setting is hidden and does nothing, a pasted line is refused as today, and the error says how to
turn it on; with the box on, the row shows in Settings. The saved value is kept either way.

### h) An Advanced tab in the settings (added 2026-12-20, owner)

The owner: "create an advanced tab that contains the checkbox to enable advanced options.
include any other advanced options that would have appeared in the general tab in this tab
(after the box is checked). any advanced options in the other tabs, keep in their tabs, but
have an advanced section where they are shown after the box is enabled. have a note in the
advanced tab stating what other tabs that would have advanced options displayed when the box is
checked."
- **Today (checked 2026-12-20 against `25841ec`):** the box (`DrawAdvancedOption`, with its [?]
  link and the "linked macros can't be sent" / "cooldowns ignored" warnings) is the last heading
  of the **General** tab (`Ui.cpp`, around line 11327). Under it, only while the box is on:
  the frame recorder and the two checklist buttons (local builds only), and the character lab
  button (local builds only). The one advanced option in another tab is **Refresh map list**
  (`DrawMapListOptions`, in the **Library** tab). The other advanced features (file links,
  cooldowns, Raw text, Import's "A whole library", Keep hotkeys on import) are in the macro
  editor and the Import window, not in the settings.
- **The change:**
  1. A new tab **Advanced** (`###chatmsg_tab_advanced`, last, after Restore). It holds the box, its [?] link, the description and the warnings (moved out of
     General), and after the box is ticked: the frame recorder, the checklist buttons and the
     character lab button (moved out of General).
  2. The other tabs keep their own advanced options, but each gets one **Advanced** heading,
     at the bottom of the tab, that appears only while the box is on and holds them (today:
     **Refresh map list**, under the Library tab's map list; moved into an Advanced heading).
     A tab with none shows no heading. Any future option goes under its own tab's heading.
  3. A note in the Advanced tab names the tabs that show advanced options once the box is
     ticked (today: "Library: Refresh map list"; and where the macro editor and the Import
     window show theirs, since those aren't tabs). With the box off the note says which tabs
     will gain a section. **Build the list from one table in code** (tab, what it shows), so the
     note can't go stale when an option is added; a test checks every tab with an Advanced
     heading is in it.
- **Owner's answers (2026-12-20):**
  1. **Tab position: last**, after Restore.
  2. **The note names the non-tab places too**: the macro editor's **Advanced** section and
     Import's **A whole library**, next to the tabs' sections.
  3. **A button on the "turn on Advanced options" errors that opens the Advanced tab** (as
     Check my setup does with `s_SetupTabRequest`), so it's one click. Those messages (blocked
     linked macro, hidden Raw text and so on) need the button where they're shown.
- **Still to do when building:** the wiki's `Advanced-Options` and Settings pages, the tour text
  (it names the box once), the "[?] next to Advanced options" link text, the in-game checks that
  say "General tab" and the screenshots of the General tab and the box (ids to re-take): grep
  `docs/` for "General tab". Saved files: **additive**, no new setting (the same
  `"advanced_options"`).
- **Size:** small to medium (one tab, two moves, a table and a test, texts in four languages,
  docs, wiki, screenshots).
- **Model:** Opus when built (new `Ui.cpp` work).

**Advanced option?** **No**: this is the box's own home, so it can't sit behind itself, and
the tab must be there with the box off (the default) so a player can find and tick it. With
the box off the tab shows the box, its explanation, the warnings and the note; with it on, the
same plus the options moved from General. The other tabs show their Advanced heading only
while it's on.

### i) Keep the checklist windows open when Advanced options is turned off (added 2026-12-20, owner)

The owner: "if the screenshots needed window is already open, if a screenshot is needing to be
taken with advanced options off, please KEEP the screenshots window open on the screen for
reference."
- **Today (checked 2026-12-20 against `1e4fdb7`):** `DrawShotsWindow` and `DrawTestsWindow`
  (`Ui.cpp`) close their window on the first frame the box is off (`if (!s_AdvancedOn) {
  s_ShotsOpen = false; return; }`), and the buttons and Quick Access entries that open them are
  drawn only while it's on. So a picture that must be taken with the box off (the default look)
  loses the list. Local builds only (`CHATMSG_PERF_RECORDER`: no published release has them).
- **Owner's answers (2026-12-20):**
  1. **Both windows**, **Screenshots needed** and **In-game tests**: one rule.
  2. **Only an already-open window survives.** With the box off the buttons and menu entries
     stay hidden (the settings and menus look as a player's do, which is what the pictures
     show), so a window closed with the box off is opened again only after turning it on.
  3. **Memory only**: open while the game runs, not saved between runs (no new setting).
- **The change:** drop the two `if (!s_AdvancedOn) ... = false` lines and let the windows draw
  while open; nothing else about them is behind the box. The recorder keeps its own rule.
- **Open points:** the window must not trap the "Advanced options off" look it's there to
  help: it floats over the screenshot, so say in the build report to move it aside or crop; the
  checklist windows' own tests (`tests/ChecklistTests.cpp`) don't cover `Ui.cpp`, so this is an
  in-game check in the session that covers the checklist windows. Wiki: none (local builds are
  not in the wiki); `design.md`, "Test checklists", changes by a line.
- **Size:** tiny (two lines, a `design.md` line and an in-game check). Saved files: no change.
- **Model:** Opus when built (`Ui.cpp`), or Sonnet if the owner says it's a small fix outside
  the input path (the model rule lists small fixes outside the input path under Sonnet).

**Advanced option?** The windows stay **behind** the box (it isn't changed): only how long an
open one lasts changes, and only in local builds. Nothing a player sees changes, with the box
off or on.

### j) Review the in-game tests and screenshots lists for places that moved (added 2026-12-20, owner)

The owner: "review all text in the in-game tests and the screenshots needed and make sure things
point to the right places (to account for changes to settings locations, etc) - it seems that
many refer to earlier version locations and no longer match."
- **Today (counted 2026-12-20 against `0394590`):** `docs/in-game-tests.md` (2,950 lines) and
  `docs/screenshots.md` (249 lines) name the settings and their places by words: "General tab",
  "Look and language", "Library tab", "Nexus > Options", "the options page", "gear >", the
  Advanced options box and so on (the tests name Settings about 50 times and Advanced options
  about 110 times, the screenshots about 15 and 60). The tabs today are General, Look and
  language, Library, Backups and Restore (`Ui.cpp`, around line 11300), and Settings also opens
  as our own window, not only under Nexus > Options. Earlier layouts moved controls between
  tabs and headings, so some texts point at places that no longer exist.
- **Owner's answers (2026-12-20):**
  1. **Timing: after the Advanced tab (1h) is built** (owner, 2026-12-20), and when the owner
     starts it, after their weekly usage reset with usage left. One pass then covers both the
     old stale places and the new Advanced tab (the box, its options and the Advanced headings
     in the other tabs), so there is no second pass. It isn't started before 1h is built.
  2. **Method: read each text against the code, plus a small kept checker** (a tool script
     under `tools/`, run by hand and in CI if cheap): it matches every tab, heading and bold
     control name in the two lists against the tab and heading names in `Ui.cpp` and the texts
     in `localization/en.json`, and lists names that don't exist, so a later UI change can be
     checked in a minute. Its test is a made-up sample, not the real docs.
  3. **Scope: the two lists and also the wiki (`docs/wiki/`) and the README**, in the same pass.
     The wiki needs the publish after the merge (`CLAUDE.md`, "Wiki at every merge cleanup"),
     and the PR says which pages changed.
  4. **A wording-only fix isn't a re-test.** A check is moved back and labelled `*(re-test)*`
     only when its steps or expected result change.
- **How:** per list, go section by section; for each place named, find it in `Ui.cpp` and fix
  the text; keep every check and picture id (`CLAUDE.md`, "Order of both lists"); list in the PR
  what was wrong (count per file, a few examples) and anything that points at a control that no
  longer exists (that one is a real finding: ask before deleting a check).
- **Size:** medium (about 3,200 lines of lists plus the wiki, mostly reading, little editing;
  the checker is small).
- **Model:** Sonnet (docs-only PR and list updates, `CLAUDE.md`, "Which model for which task");
  the checker script is small and needs no input-path change.

**Advanced option?** No: it's documentation and a developer tool, nothing a player sees. Saved
files: no change. Wiki: yes, pages named in the PR. CHANGELOG: no change.

### k) Local builds read the test and screenshot lists from a folder (added 2026-12-21, owner; a brainstorm)

The goal: an update to `docs/in-game-tests.md` or `docs/screenshots.md` shows in the In-game
tests and Screenshots windows without building a new DLL.
- **Today:** the `.rc` builds both files into the DLL (`TESTLIST`, `SHOTLIST`), so the windows show
  the lists as they were at build time (`docs/design.md`, "Test checklists"). The windows are
  only in builds made on the owner's PC.
- **Owner's answers (2026-12-21):**
  1. The files are read from a **folder on this computer**: it can be the repo's `docs` folder,
     but may be anywhere.
  2. A **file-picker box** chooses the location.
  3. **No built-in copy**, if possible, so that a changed list never needs a new DLL.
- **Ideas:** save the folder in `settings.json`; with none chosen, or a file missing or not
  parseable, the window says so and offers the picker; read the files on the writer thread
  (render-thread budget), when a window opens, on a **Reload** button and perhaps when a file's
  time changes. Dropping the built-in copy also removes the two resource types from the `.rc`.
- **Open points:**
  - The picker: the Windows folder dialog (on its own thread, never the render thread; check it
    over the game and under Wine) or a small folder browser drawn by us.
  - A folder (both files by their usual names) or one picker per file.
  - Lists newer than the DLL can name features the build doesn't have, and the copied report
    would give the build's stamp but not which lists were used (add the files' dates?).
  - Marks in `checklist.json` are keyed by id, which never changes, so they should carry over;
    check how a check moved back as *(re-test)* behaves.

**Advanced option?** Already behind it, like the windows themselves; local builds only, never in a
release (`check_no_recorder.ps1` must still pass). Saved files: one setting (additive). Wiki: no
change.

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
Two things were left out of its PR:

1. **"Pasted" tags in the quick menu and the library tree.** A macro with a line that will be
   pasted gets a small tag (like the channel tags), so the player knows before sending that the
   clipboard is used for a moment; its tooltip says why and links nowhere (the editor's red line
   has the **Why?** link). A macro whose line is refused (a character not even pastable) could get
   the error colour instead. Cached per macro with the other per-macro strings (`s_TreeGen`,
   `CLAUDE.md`, "Frame rate"): never `CodePage::Missing` per macro per frame. To decide with the
   UI: the tag's text (`pasted`, a clipboard icon), and whether the quick menu shows it or only
   the tree. **Advanced option?** No: it only says what already happens, like the editor's red
   line.
2. **The special character picker's paste list** (needs the picker itself: section 4, "Special
   character picker"; it can be built with it, or right after). The characters on
   `PasteRules::Allowed` that this PC's code page lacks (★ ♥ ← → ■ ● ① ...) are clickable instead
   of dimmed, in their own group marked "pasted" ("will be pasted", no setting: owner,
   2026-12-10), and the hover says "Pasted into chat (no Alt code)". Characters on neither list
   stay dimmed ("Can't be sent from this PC"). **Advanced option?** No: the same as the picker.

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

### e) A published schema for `macros.json` (added 2026-12-02, brainstorm) (moved from section 5 to section 2, 2026-12-14, owner) (was 3f)

A JSON Schema file for `macros.json` and exports in `docs/`, checked by the tests against
`tests/samples/`, so other tools (a web editor, a converter) can read and write the format, and a
format change shows up as a schema change.
- **Player:** none directly. **Developer:** the saved-file rules ("Saved files") become
  checkable; the YAML/JSON checker is already in use for the workflows.

**Advanced option?** No: documentation and tests, nothing in game.

### f) A compact chain window (added 2026-12-16, owner: left out of chains' second part) (was 3i)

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

### g) Brainstorm: "Show all steps" in a chain window (added 2026-12-17, owner) (was 3l)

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

### a) Preview in the game's chat look (added 2026-11-29, owner: from the UI review)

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

### b) Starter packs for roles (added 2026-12-02, brainstorm)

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
     under "Signed language files" in section 5) would make a changed index fail.
   - Offline or GitHub down: the window says so, and the built-in packs (if any) still show.
   - Translations: one file per pack and language (`commander.de.json`), or a pack with texts
     in several languages; the window shows the player's language first, then English.
3. **Shared by players, outside the addon:** packs as plain export files posted anywhere (a
   forum, Discord), imported with the Import window as today, or as a share code (see section 4, item o). No code beyond what's there, but nothing reviewed either.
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

### c) On-screen icon bar for macros (added 2026-11-20) (was 4d)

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

### d) A tabbed macro editor, chosen in the settings (added 2026-11-26) (was 4e)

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

### e) Emote list, and which emotes the player has (added 2026-11-21) (was 4f)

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

### f) Special character picker (added 2026-11-20) (was 4g)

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
- **Only what this PC can send (2026-12-10, owner, after SEC-045):** the game only takes typed
  characters from the PC's code page, so the picker must not offer what the sender then refuses.
  It shows its whole hand-picked list, but only characters with `CodePage::CanType` are
  clickable; the rest are dimmed with a tooltip ("Can't be typed into chat on this PC"). A
  Western PC (1252) gets – — • … “ ” « » € £ © ® ™ ° ± × ÷ ½ and the accented letters; a
  Central European one (1250) also č ř ž ł ő. The wiki's chart (`docs/wiki/Editing-Macros.md`,
  "Special characters") is the list for 1252, tested in game (session AE, 2026-12-10). Never
  offer `ˆ ˜ ¤ · ¸ ƒ ÿ`: they can be typed, but the chat font draws them as blanks
  (`docs/reference/gw2-chat-characters.md`, "Tested in game: Windows-1252").
- **Layout and tooltip (owner, 2026-12-12):** a Recent row, then tabs by family (Punctuation,
  Money and signs, Maths, Arrows, Shapes, Symbols, Numbers, Letters, Lines, CJK), each split into
  small headed groups. Hovering a character shows it large with its name and code, and how it
  gets into chat: the Alt code worked out for this PC's code page ("Alt + 0 1 6 9", typed on the
  number pad), "Pasted into chat (no Alt code)", or "Can't be sent from this PC". The full design
  and how Alt codes work: `docs/reference/gw2-chat-characters.md`, "How a player can type them"
  and "What this means for the picker". **Advanced option?** No (the same as the picker).
- **The paste list** (the paste path is built, 2026-12-12): section 3, "Pasted lines: the
  follow-ups", part 2.
- The wiki already says a picker is planned (FAQ, Editing macros).

**Advanced option?** No (2026-11-26, kept 2026-12-10): it only inserts text, and the dimming
keeps it from offering what can't be sent.

### g) A chat link picker (items, skills, waypoints) (added 2026-12-02, brainstorm) (was 4h)

**Difficulty (2026-12-02):** **large**. Skills are a manageable list, but the GW2 API has no search by name for items: it lists about 70,000 ids, fetched in pages of 200 per language, so the item list means a big download and cache (or only items the player looks up by id). Waypoint codes need the continent and floor data (shared with the location placeholders in section 6).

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

### h) Timed lines ("Pull in 5... 4... 3...") (moved from section 5, 2026-11-23, for more discussion) (was 4i)

**Advanced option (owner, 2026-11-25):** when it's built, it goes behind the **Advanced options**
checkbox (`src/Advanced.*`; `docs/design.md`, "Advanced options"): hidden, and not working, while
the box is off.

A delay per line (e.g. one second between lines) for countdowns. Raid leaders would like it, but
it's the idea closest to ArenaNet's macro policy. The policy was read on 2026-11-23 (see the
wiki's ArenaNet's policies page): it's about gameplay (skills, farming, bots, playing while
away) and asks that each macro is a single action you start again. A countdown is still one
press sending chat lines once, but it runs on its own for several seconds, so decide with
care (and say so when registering with Raidcore).

### i) Scheduled and repeating macros (added 2026-11-24) (was 4j)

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

### j) Brainstorm: more languages that need no new fonts (added 2026-11-23) (moved from section 4 to section 3, 2026-12-14, owner) (was 4k)

Brainstorm a list of languages we could add easily because Nexus' fonts already cover their
letters (Latin with accents), for example which ones GW2 players are likely to want, and what
each needs (a translator, or AI with a native speaker to check).

### k) Show every letter a player can type, in our own windows (added 2026-12-09, from B6; with "Fonts for other scripts", added 2026-11-21) (moved from section 3 to section 4, 2026-12-19, owner; was 3d)

Nexus' fonts cover Latin with accents, so other letters show as `?`. This item also holds the
older "Fonts for other scripts" idea (2026-11-21: load a font of our own with the missing glyph
ranges). **Model:** Opus for the code (font loading in `UiFont`/`entry.cpp`, a resource in the
`.rc`, `Ui.cpp`); the measuring step is small and comes first.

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
- Together with the picker's font plan in section 4. "More text sizes from a font of our own"
  (section 5) stays separate: merging glyphs into Nexus' fonts needs no font of our own for sizes.
- **Advanced options:** suggested **no**: it's about reading your own text, for every player on
  such a PC, and changes no behaviour.

### l) Brainstorm: themes for the library, windows and buttons (added 2026-12-16, owner) (moved from section 3 to section 4, 2026-12-19, owner; was 3g)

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
  like the chain packs repository idea (section 4, item m): the addon lists the themes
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

### m) Chain packs: a separate repository to share chained macros (added 2026-12-13, owner) (moved from section 3 to section 4, 2026-12-19, owner; was 3h)

(Split from "Chained macros" when that was built, 2026-12-16: the rest of that item is in section 7, item g, and `docs/design.md`, "Chained macros".) **Chain packs: a separate repository to share them (added 2026-12-13, owner).** The owner's words:
"setting up a separate repo for chained macro packs - where users can submit them, they get
reviewed/checked/scanned, then posted - where users can open the macro library and grab a macro
pack for an event, raid, whatever."
- **The pack repository:** a separate GitHub repository. Players submit a pack through an issue or
  PR form. Each pack is reviewed and checked before it's published: validated against the export
  format, channel and placeholder checks, size limits, and no text that breaks ArenaNet's macro
  policy.
- **Browsing in the addon:** the player opens a list of packs (an event, a raid, ...) from the
  library and picks one.
  - It's fetched only from an address built into the addon, never one written in a macro
    (CLAUDE.md's rule), through `Http` on a worker thread, never the render thread.
  - It goes through the existing import preview (`Exchange::BuildPlan`), so nothing is added
    unseen.
  - A downloaded pack is an untrusted input: `docs/security-review.md` gets it added when it's
    built, with an area C/A scan.
- **Advanced option?** Proposed **no** for picking a reviewed pack through the import preview: the
  player sees everything before it's added, and nothing sends by itself. The chained parts inside
  a pack follow whatever chained macros decide (also no); a pack with a feature that is behind
  Advanced options is blocked while the box is off, like any macro.
- **To settle before a release:** who reviews packs; the licence for submitted packs; how packs
  are versioned and updated (and what happens to a pack the player already imported).

### n) Meta chain packs from the GW2 wiki: pilot (HoT) (added 2026-12-19, owner)

Claude generates importable chain packs for GW2 meta events and world bosses; first a **pilot with
Heart of Thorns** (Verdant Brink, Auric Basin, Tangled Depths, Dragon's Stand), measured with
`/usage`, before the rest. The goal is item m's pack library; the pilot is an importable export file.
- **Findings (2026-12-19):** the wiki's Meta_event page has 134 entries on 61 maps (about 90
  separate trains); world bosses are on the separate "World boss" page. Waypoint chat codes are
  computed from the wiki's waypoint ids (`id=2013` -> `[&BN0HAAA=]`, matches `src/Examples.cpp`).
  Wiki text is GNU FDL 1.3 and game content is ArenaNet's, so messages are written from scratch
  using facts only, crediting the wiki as a source. ArenaNet's fan content terms are still to be
  read before publishing.
- **Method:** a script pulls the facts (wikitext through the wiki's `api.php`, events, waypoint ids
  to chat codes, page revision). Sonnet writes the messages in batches by expansion, one subagent
  per meta; Opus designs the message template and reviews a sample. **The script is kept in the
  repo and updated as things change, never rewritten from scratch.** The wiki refuses plain
  fetches: the owner allows the script's API reads (permission rule), or the built-in browser is used.
- **Usage estimate:** whole pack (about 90 chains) 3-6M tokens in batches; the agreed scope (about
  50 chains) 1.5-3M; Sonnet is about 40-50% of Opus in limit terms. One big session is the worst choice.
- **Owner's decisions (2026-12-19):**
  1. Scope: world bosses + HoT and later; HoT is the pilot.
  2. English first. After a successful pilot each other language (de, fr, es) becomes its own todo item, one per language.
  3. Map chat for the formup step, squad for the calls, no broadcast by default.
  4. Short lines written from scratch; more or longer messages per step are fine when needed; no `{time}` countdowns; the UTC schedule goes in the chain's note.
  5. Waypoint chat links in the messages.
  6. One file per expansion: a chain folder named for the expansion at the top, one chain per meta.
  7. A script validates the format, the owner reviews each expansion's file, and each pack gets one import check and one real meta run before release.
  8. Record the wiki page revision each chain was built from; re-run the script after game updates to flag changed pages; the chain's note carries the date/time it was last updated.
  9. Shipped as a download, not in the addon (only the Tarir example stays built in).
  10. Advanced options: **no** (import goes through the preview, nothing sends by itself, chains already decided no).
- **Pilot built (2026-12-19):** the scripts are `tools/meta_pack/Get-MetaFacts.ps1` (the facts)
  and `tools/meta_pack/Build-MetaPack.ps1` (the pack); how to run them: `tools/meta_pack/README.md`.
  The HoT pack is `packs/heart-of-thorns.json` (messages in `packs/src/heart-of-thorns.json`,
  facts in `packs/heart-of-thorns.facts.json`), checked by `tests/PackTests.cpp`. The note sits
  on each chain's Formup step until chains get a note of their own (section 1). In-game check:
  session AS.

### o) Brainstorm: share a macro or chain with a share code or link (added 2026-12-17, owner; absorbs "Share a macro as a short text", added 2026-12-02, moved here from section 4) (moved from section 3 to section 4, 2026-12-19, owner; was 3j; was 4n)

The owner's words: "ability to share a macro or chain macro with a share code/link of some sort
where users can share more easily (similar to how you can generate and share build links in game
with others)". Today sharing means files in the exports folder.

**Difficulty:** **medium**. The export JSON and `Exchange::BuildPlan` exist; new are the compact
text (a prefix, a version, base64, a size cap), a **Copy share code** command and a paste box in
the Import window, and their checks. The pasted code is a new untrusted input: tests,
`docs/security-review.md`, and a quick audit.

**Copy share code** on a macro, a folder or a chain puts a compact, versioned text on the
clipboard (for example `CHATMSG1:` plus base64 of the export JSON), to paste into Discord, a guild
note or the game's chat, like a build template link. The Import window gets **Paste share code**:
a box to paste it into, then the usual import preview, so nothing is added unseen.
- **Player:** guilds and raid groups hand out their callouts in one message. **Developer:** reuses
  the export format (a chain is exported as format 2) and `Exchange::BuildPlan`.
- **Points to settle:**
  - A length limit that fits a Discord message and GW2's 199-unit chat line; a big macro or chain
    won't fit, so a code may need to be split, compressed, or replaced by a link.
  - A **link** instead of a code: it needs somewhere to host the text (a paste service or our own
    repository) and so a network call to an address built into the addon only (CLAUDE.md's rule,
    `Http` on a worker thread). That is a bigger step than a code and could share the host with
    the chain packs (item m).
  - No hotkeys in shared text (as with an export); the source line (`Exchange::SourceNoteLine`)
    says it came from a code.
  - Whether a code the addon reads out of the game's own chat (a player pastes it into chat and
    another copies it) is wanted: reading chat is not possible for us, so it stays a copy and paste.
- Pasted text is an untrusted input (size cap, same checks as an import file; add it to
  `docs/security-review.md`). Clipboard use is the player's own copy and paste, never the sender.

**Advanced option?** Proposed **no**: it's the same as export and import in a handier form, the
player sees everything in the import preview, and nothing sends by itself. A shared macro that
uses a feature behind Advanced options is blocked while the box is off, like any macro. A link
(network host) would need a second look.

### p) Brainstorm: send a bug report or feature request from the game (added 2026-12-17, owner) (moved from section 3 to section 4, 2026-12-19, owner; was 3k; was 4o)

The owner's words: a form opened in the game for a bug report or feature request, submitted to the
repository automatically instead of opening GitHub in a browser.
- **What exists:** the error window's clipboard text (`ErrorReport`), the setup check, the send log
  and the **Bug report** and **Idea or request** issue forms in `.github/ISSUE_TEMPLATE/`.
- **The hard part is the sending, not the form:** creating an issue needs a GitHub token. A token
  built into the DLL would be found and abused (anyone could post as the repository), and the
  player's own GitHub login can't be reached from the game. Options to weigh:
  1. **A small web service we host** that takes the form and creates the issue with its own token
     (rate limits, spam filtering and a server to run and pay for; the addon sends to one address
     built into the addon).
  2. **Open a pre-filled issue page** in the player's browser (`ShellExecute` on
     `issues/new?template=...&body=...`): no token, no server, the text comes from the form and
     the error report, and the player only presses **Submit** on GitHub. Limited by URL length, and
     it needs a GitHub account.
  3. **Stay as it is:** the error window already copies the report for pasting into an issue.
- **Privacy:** the report would send the player's data off the PC (versions, the setup check, the
  log, maybe character or map names). Never without the player seeing exactly what's sent and
  pressing **Send**; no account names, API keys or macro text by default; no automatic sending.
  Needs a clear note in the README and wiki, and a mention in `docs/security-review.md`.
- **Network and rules:** only to an address built into the addon, on a worker thread (`Http`), never
  the render thread; the response is untrusted data.
- Leaning (not decided): option 2 first, as it needs no secret and no server; option 1 only if
  players report that a GitHub account is the obstacle.

**Advanced option?** Proposed **no** for option 2 (it only opens a page the player submits
themselves). Option 1 sends data off the PC by itself, so it would sit behind Advanced options, or
at least behind an explicit opt-in on each report, until the privacy side is settled.

### q) Keep `macros.json` somewhere else, shared between computers (added 2026-12-21, owner; designed 2026-12-22, not scheduled) (moved from section 1 to section 4, 2026-12-22, owner; was 1l)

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

### f) Translator mode (added 2026-12-02, brainstorm) (moved from section 4 to section 5, 2026-12-19, owner; was 4c)

**Difficulty (2026-12-02):** **medium**. Knowing which texts are untranslated is easy (`Localization`), but marking them where they're drawn isn't: `T()` returns plain text used by many kinds of widgets. A simpler first version: a window listing this language's missing and unused texts, with a search, and the key copied on click.

With **Use language files from the localization folder** on, a second box shows untranslated
texts in a marked colour and each text's English key on hover, so a translator sees in game what
is missing and where. `CONTRIBUTING.md` points to it.
- **Player:** none directly. **Developer/translators:** much quicker checks of a new language.

**Advanced option?** No: it sits under the language files' own opt-in.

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

### a) Lock the library (added 2026-12-02, brainstorm)

A padlock button in the toolbar: while locked, the tree and the editor can't be changed (no
drag, rename, delete, line edits; the grab handles are greyed), but everything can still be
sent, searched and previewed. With grab handles on every row, a stray drag in the middle of a
fight is now easy.
- **Player:** a library set up once stays as it is. **Developer:** small; one flag checked where
  actions are queued (`s_Pending`), plus greyed controls.
- Points to settle: saved in `settings.json` or only for the session; whether the quick menu's
  right-click Favourite still works while locked.

**Advanced option?** No: a simple, visible safety switch, off by default.

### b) Keyboard shortcuts in the library (added 2026-12-02, brainstorm)

While the library window has focus (never while a text box is open, never reaching the game):
up/down to move the selection, left/right to fold folders, F2 to rename, Delete to delete (or to
the trash bin), Ctrl+D to duplicate, Ctrl+F to the search box. Not Enter to send.
- **Player:** big libraries without the mouse. **Developer:** small; the actions exist, only
  the keys are new. ImGui's own focus rules keep them out of the game.

**Advanced option?** No: standard list keys, only in our window.

### c) Your own text values (suggested 2026-11-23)

Placeholders you define once on the options page, like
`{v:guild}` = "[TAG] My Guild" or `{v:raid}` = "Wing 4", used in many macros and changed in one
place. Text only, never files or addresses (the SEC-013 mask applies, as for `{map}`).
**Advanced option (owner, 2026-11-25):** behind the **Advanced options** checkbox when built.

### d) Fill-in values when sending: `{ask:Boss}` (added 2026-12-02, brainstorm)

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

### e) Location placeholders: `{wp}`, `{poi}`, `{area}` (added 2026-11-28)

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

### f) Undo for edits (suggested 2026-11-23)

Ctrl+Z in the library for the last few changes (rename, move, delete, line
edits), like Undo import but for everyday edits. Bigger; needs a snapshot or change list.
Advanced option? No (2026-11-26).

### g) A radial quick menu (added 2026-12-02, brainstorm)

Hold the quick menu key and flick the mouse towards one of up to eight favourites, release to
send. Fast for a few callouts in combat.
- **Player:** the quickest way to send. **Developer:** bigger, and close to the input path: the
  hold-and-release reading must never block or swallow game input (Nexus InputBind events only),
  and a release outside a slice must send nothing.

**Advanced option?** Yes: rare need and surprising behaviour for anyone who presses the key
expecting the normal menu.

### h) Select several macros at once (added 2026-12-14, suggested)

Ctrl+click and Shift+click in the library tree to pick several macros and folders, then move,
delete (to the trash bin), set a favourite, set the same filter, or export them in one go. Today
every action is one node at a time, which is slow for a library of hundreds (after an import,
say).
- **Player:** tidying a big or freshly imported library. **Developer:** medium; the tree's
  selection is a single id today, the `Action` queue works on one node, and the move rules
  (6 levels, unique names) must be checked for the whole set before any of it is applied.
- Points to settle: what the details pane shows for a selection, and drag and drop of a set.

**Advanced option?** No: standard list selection, and a single click behaves as before.

### i) Pause all hotkeys with one switch (added 2026-12-14, suggested)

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

### j) Find and replace across the library (added 2026-12-14, suggested)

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

### k) A hotkey overview and printable cheat sheet (added 2026-12-14, suggested)

A window listing every macro that has a hotkey (key, name, folder, channel summary), with the
shared and clashing ones marked (the editor's shared-hotkey check, plus the game's own keys), and
a **Copy as text** button for a cheat sheet to paste into a guild note or print. Today a hotkey
is only seen on its macro or by searching its key.
- **Player:** see all keys and their clashes at once. **Developer:** small; the data and the
  clash rules exist (`Hotkey`, `GameKeys`, the shared-hotkey check), so it's a cached list and a
  window, like the send log.

**Advanced option?** No: it only reads and shows what is already set.

### l) Mark newly imported macros until they are seen (added 2026-12-14, suggested)

After an import or "Add the example macros", the new macros show a small dot in the tree until
the player opens them (or clicks **Clear marks**), and a "New" filter in the search box lists
only those. A big import (a whole library, Chat Shorts) is otherwise hard to review: the new
macros sit among the old ones.
- **Player:** knowing what an import added. **Developer:** small; a set of node ids in
  `settings.json` (not in `macros.json`, so the library's format is unchanged), dropped when a
  node is deleted.
- Points to settle: whether duplicates and restored-from-trash macros count as new (suggest no).

**Advanced option?** No: a marker only, no behaviour change.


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
   (removed 2026-12-14, section 8) and the clearer red line; the picker (section 4) offers only what this PC can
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
Left out and added to section 3: "A compact chain window" (section 3, item f); the chain packs repository
stayed an idea (section 4, item m). The owner's request, kept as the record:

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
