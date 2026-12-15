# To-do and ideas

A place to collect ideas, brainstorming and possible features before they are designed or built.
Items here are **not decided**. Once an item is agreed, move it into `docs/design.md` (or a PR)
and remove it here.

The sections are in priority order: what comes next after the first release, then requests from
players, quick wins, bigger features, later items, and new ideas still to discuss. Within each
section, items are in priority order too. Items inside a section are lettered (a, b, c ...) so they are easy to point at and reorder; a
letter changes when an item moves. (On 2026-12-14 "Requests from players" became section 2
and the later sections moved up by one; dated "moved from section N" notes written before that
use the old numbers.)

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

### b) Special characters the code page lacks (added 2026-12-09 as "Paste lines the game can't take when typed", from SEC-045; plan agreed 2026-12-10, owner)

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
with the nearest one" was removed on 2026-12-14: see section 7.) The rest of this item is the record of the decision, kept because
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
   (removed 2026-12-14, section 7) and the clearer red line; the picker (section 4) offers only what this PC can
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

### c) Cleanup PR for `Ui.cpp` after the in-game testing (added 2026-11-24)

**Reminder (owner), still held (2026-12-14: the sessions above are still open):** once every session in `docs/in-game-tests.md` has been run and passed,
make one cleanup PR for `src/Ui.cpp` alone (about 8,900 lines at 2026-12-14, no unit tests): run `/simplify`
on it, with no feature changes in the same PR. Rules from `CLAUDE.md` ("`/simplify`"): behaviour
stays the same (texts, popup IDs, JSON keys, the `Action` queue), the input path is left out,
then the build, the tests, `/code-review`, and the in-game checks of every screen it touched,
named in the PR. Not before the in-game testing, so a break can't be mixed up with a feature
bug.

### d) Walk-through videos of the features (added 2026-12-13, owner; a brainstorm)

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

### e) A screenshot mode (local builds only) (added 2026-12-02, brainstorm) (moved from section 5 to section 1, 2026-12-14, owner)

`docs/screenshots.md` asks for 55 pictures in set-ups that take time to arrange. A local-build
switch (like the frame recorder) that loads the sample library, opens the windows at fixed sizes
and positions for a chosen screenshot group, and hides the player's own character and account
names.
- **Developer:** consistent pictures and quicker retakes. **Player:** none, so never shipped.

**Advanced option?** **No** (owner, 2026-12-14; was yes): it is local builds only and never shipped, so the box has nothing to hide.

### f) Sort A-Z by default, manual order as a setting (added 2026-12-13, owner) (moved from section 3 to section 1, 2026-12-14, owner)

**The owner's request (2026-12-13, verbatim):**

```text
feature - enable sorting a-z by default - folders at top, standalone macros after, at every level.  checkbox in the appropriate tab in settings to enable manual sorting (which would enable the drag/drop handles).  if manual sorting is enabled, clicking the Sort A-Z button at the top of the window would display a confirmation warning along the lines of "You have enabled manual sorting. Clicking this button could move folders/macros from where you set them.  Is this what you want to do?" with a Confirm/Cancel selection.  If confirmed, sort as directed (and leave manual sorting enabled in settings).  section 3 of todo
```

What's there today (`docs/design.md`, "Grab handles", "Moving items"): the tree is in the order
the player makes, by dragging (the row or its grab handle), **Move up / Move down** and **Move
to...**. The toolbar's **Sort A-Z** (and the tree-end right-click menu's) runs `EAction::Sort`
once, `Tree::SortChildren`: folders first, then macros, each by name without regard to case, at
every level. That is already exactly the order asked for; the idea is to make it the **rule**
instead of a one-off button.

Proposed (to settle when it's built):
- **Setting:** **Arrange the library by hand** (off by default), in the settings' **Library** tab
  under *How macros look*. Off: the tree is always A-Z, folders first; new, renamed, moved and
  imported items land in their place, and the drag handles, the row drag, **Move up / Move down**
  and the drop lines are greyed out with a tooltip pointing at the setting (dropping a macro **into
  a folder** and **Move to...** stay: the item just takes its sorted place there). On: today's
  behaviour, unchanged.
- **The Sort A-Z button with it on:** a confirmation window (**Confirm** / **Cancel**, not the
  error window) with the owner's wording, "You have enabled manual sorting. Clicking this button
  could move folders and macros from where you set them. Is this what you want to do?". Confirm
  sorts and leaves the setting on. With it off the button isn't needed: hide it (the toolbar
  keeps its place for the others) rather than leave a button that does nothing.
- **Not sorted, because the order is the point:** a macro's lines, the Favourites' **pinned**
  order, a chain's macros (`Chained macros`, section 3), the Trash bin and the **Chains** node's
  place at the bottom. Only the library tree is sorted.
- **Existing libraries when this ships** (the one real question): never reshuffle a library on
  update. On the first start of the version that has the setting, the library is looked at once:
  already in A-Z order (or the Examples folder only) -> the setting stays off; any other order is
  a hand-made one -> **Arrange the library by hand is turned on for them** and a one-time line in
  "What's new" says so and where to turn it off (and that turning it off sorts the library, so it
  asks first, like the button). The choice is written to `settings.json` at once, so it's made
  once. A new install starts sorted.
- **Saved files: additive.** Only a new `settings.json` key (`"manual_sorting"`); `macros.json`
  keeps the same format (the order is still the children's order in the file, now simply kept
  sorted by us when the setting is off). An older build ignores the key and shows the order in
  the file. Nothing about the meaning of an old name changes. A test for the first-start
  decision (sorted, hand-made, empty, only Examples) in `tests/MacroTreeTests.cpp` or a small
  module.
- **Frame rate:** sorting happens when the tree changes (the `Action` queue's apply step), never
  per frame; the existing sort is a stable sort of one folder's children, cheap for a few
  thousand items. Import of a big package sorts once at the end.
- **Advanced option?** **No.** Sorting by default is the everyday, expected behaviour, and the
  checkbox that turns it off is itself the switch: hiding "arrange by hand" behind Advanced
  options would hide drag and drop from everyone who has used it. It isn't surprising (the
  default is the common one), and it has nothing to do with ArenaNet's macro policy. It works
  with Advanced options off and on.
- In-game checks and screenshots when it's built: sorted default, the greyed handles with their
  tooltip, the setting, the confirmation window, and an existing hand-ordered library keeping its
  order after the update.



## 2. Requests from players

Ideas and requests from players: GitHub issues (the **Idea or request** form in
`.github/ISSUE_TEMPLATE/`), the Nexus or Raidcore listing, or in-game. Each entry says where it
came from (an issue link, or "player, in-game") and the date, and gets the usual Advanced
options decision (`CLAUDE.md`: whether it goes behind the box, and why). When one is agreed, it
moves into the section where it fits, or into `docs/design.md`.

No player requests yet (the issue log was empty on 2026-12-14).

On 2026-12-14 the owner moved two of their own quick wins up here, to be built next (on
2026-12-15 the quick menu's pointer item joined the first one, and both were revised):

### a) Keep the quick menu open until a macro is sent (added 2026-12-13, owner; revised 2026-12-15, owner)

**The owner's request (2026-12-13, verbatim):**

```text
feature - checkbox in the settings to keep the quick menu (right click on icon) open after sending a macro (default to yes).  when unchecked, after clicking a quick menu macro, the quick menu closes.  perhaps have a timer box associated to it if unchecked?
```

**The owner's revision (2026-12-15, verbatim):**

```text
in settings, an option (enabled by default) to keep the quick menu open (via click or keybind) and keep it open until a macro is sent (or the same keybind used to open it is hit again).  clicking a folder would not count as clicking a message (add an option in settings for users to have it close after X number of seconds as well for those wanting such)

in the quick menu, keep folders open in the list when clicking them (as well as following the rule above)
```

**Answers (owner, 2026-12-15):** with the option on, the menu **closes after the first send**
(it stays open while you browse folders and search); the hotkey stays the **Nexus InputBind**
(no key picker of our own); the new window behaviour and the position settings apply to the
**hotkey menu only**, the Quick Access right-click menu stays as it is; the timer counts **idle
time** (seconds since the last click, scroll or typing in the menu).

**Built together with "Open the quick menu where you want it" (next item):** both need the hotkey
menu to be a window of ours instead of an ImGui pop-up, so it's planned and built as one change.

**Why it was a quick win (section 3 until 2026-12-14), and why it's bigger now:** the first
request was one setting and a change in how entries close the menu. Staying open until a send,
folders that open in place and a menu you can drag turn the pop-up into a small movable window
(`Ui.cpp`, the quick menu; `docs/design.md`, "Quick menu", "Favourites and recently sent", "Quick
menu search"). No new input path: no change to `Sender`, `SendPlan` or the hotkey hook.

Proposed:
- **Setting:** **Keep the quick menu open until I send a macro** in the Library tab's *Quick menu*
  group, **on by default** (owner). **On:** the hotkey menu stays open however you got into it
  (the key, or a click on its entry) and through any clicks, folder opens and searches, and
  **closes after the first macro is sent**, or when the same key is pressed again (it toggles),
  or on the idle timer below. A click on a folder or on **Open the library** never counts as a
  send. **Off:** today's behaviour: the menu closes when you click outside it, on Escape and
  after a click on a macro.
- **Close after N idle seconds (the owner's timer):** **Close it after [ 0 ] idle seconds**,
  whole seconds, **0 = never** (default). Idle = no click, scroll or typing in the menu; any use
  restarts it. It works with the box on or off, so a forgotten open menu doesn't stay over the
  game. Range to settle: 0-120.
- **Folders stay open in the list:** in the hotkey menu a folder opens **in place** (an indented
  list under it, like the library tree) and stays open when clicked again or when you click
  elsewhere in the menu, instead of a submenu that closes. Points to settle: whether the open
  folders are remembered between openings (suggest: kept while the menu is open, reset when it
  opens again), the indent depth at six levels, and the list's height (scroll inside the menu).
- **The right-click menu (Quick Access)** is Nexus' own pop-up with our entries in it; it can't be
  dragged and, as before, closes on a click (whether our entries can keep it open is still
  unknown; ImGui's `MenuItem` closes the open menus, a `Selectable` with `DontClosePopups`
  doesn't). The settings' text says the new behaviour is for the hotkey menu. Try keeping it open
  in the game only if it costs nothing.
- **Input safety (checks first):** a menu that stays open over the game must never hold the
  keyboard: the search box takes `WM_CHAR` only while it has the keyboard (`TextInput`), the
  search box loses focus when a send starts, and the send's own checks (`IsTextboxFocused`,
  `IsGameplay`, game in front) are unchanged. One macro at a time, the 1-second guard and the
  cooldown apply as now; a click while busy is ignored with the usual note and the menu stays
  open. We never stop a key or mouse message for it: the hotkey toggle is Nexus' InputBind, and
  Escape keeps reaching the game, so the menu closes on Escape only while it has focus (to check
  in the game). It also closes on a map change and when the game loses focus.
- **Saved files: additive.** `"quick_menu_keep_open"` (true when missing) and
  `"quick_menu_idle_sec"` (0 = never) in `settings.json`; an older build ignores them and uses
  its pop-up as before. The default **changes how the menu behaves for everyone** on update, so a
  line in "What's new" says so and where to untick it.
- **Frame rate:** the window is drawn only while it's open; one boolean and a timestamp are
  checked then, and the folder list is cached like the library's (`s_TreeGen`).
- **Advanced option?** **No.** It's a convenience setting for the everyday way of sending, not a
  rare need, and every click still sends exactly one macro the player chose. It works with
  Advanced options off and on.
- **In-game checks and screenshots (when built):** a new session for the quick menu (open, toggle,
  folders in place, closes after one send, the idle timer, the right-click menu unchanged, with
  Advanced options off and on); screenshots of the menu open with a folder expanded and of its
  settings.

### b) Open the quick menu where you want it (added 2026-12-13, owner; revised 2026-12-15, owner)

**The owner's request (2026-12-13, verbatim):**

```text
feature - hotkey to display the quick menu at the mouse pointer position - section 2 of todo
```

**The owner's revision (2026-12-15, verbatim):**

```text
move "open the quick menu at the mouse pointer" in section 3 to section 2 and associate with the feature above - having the user set a hotkey in settings for opening/closing the quick menu (if we don't have one already) - once opened, allow the user to drag the quick menu shown on the screen into position where they like it.  have a check box at the top to allow the user to lock the opened quick menu at that spot (if unchecked when hotkey is hit, opens at the mouse pointer again) remember the location and open at that same spot the next time the hotkey is used to open.  if the lock option is unchecked, be smart about the mouse pointer location on the screen when hotkey is checked to make sure the quick window opens to be visible on the screen completely
```

**Answers (owner, 2026-12-15):** the hotkey stays the existing **Nexus InputBind** ("Open Chat
Messages quick menu", `"(null)"`, no default key; `docs/design.md`, "Quick menu"), set in Nexus'
own keybind list: we don't build a key picker, so the answer to "if we don't have one already" is
that we have one, and the Settings text says where to set it. The window behaviour is for the
**hotkey menu only**; the Quick Access right-click menu is Nexus' and keeps opening at the icon.

**Built together with "Keep the quick menu open until a macro is sent" (the item above):** the
same change turns the hotkey pop-up into a window of ours that stays open, that you can drag, and
that remembers where it was.

Proposed:
- **Opens at the mouse pointer** (what ImGui's pop-up already does, so this part may already work:
  bind a key and look), **moved so the whole window is on the screen**: the window's top-left is
  the pointer, pulled left and up as far as needed so none of it is cut off at the right or bottom
  edge, never past the top or left edge. The size is the last drawn size (a first-open guess, then
  corrected on the next frame without a visible jump, by opening at an alpha of 0 for one frame).
- **Drag it anywhere:** the menu has a thin title strip to drag by (it can't be dragged by its
  rows, which are clicks). It never leaves the screen.
- **A check box at the top: "Keep it here"** (the lock). **Unticked** (the default): every time
  the key opens the menu it appears at the pointer again, as above. **Ticked:** it opens at the
  **remembered spot**, and dragging it moves the remembered spot. Ticking it remembers the menu's
  current spot at once. The box's state is remembered.
- **The remembered spot** is saved as the window's top-left in screen pixels with the screen size
  it was saved at, so a different game resolution or window size keeps it in the same relative place
  and always inside the screen (pulled back in if the screen got smaller).
- **The toggle:** the same key opens and closes it (the other item's rule); a drag never counts as
  a click on a macro.
- **Saved files: additive.** `"quick_menu_lock"` (false when missing), `"quick_menu_pos"` (x, y and
  the screen size); an older build ignores them.
- **Input safety:** nothing new: the key is Nexus' InputBind, never read, blocked or consumed by
  us; the window is ImGui's, so a click on it doesn't reach the game while the pointer is over it.
  The mouse look is the one thing to watch: with the camera turning, the pointer is hidden and the
  game keeps it at one spot, so "the pointer" is wherever the game left it. A line in the
  Settings says so; the lock is the answer for players who want a fixed place.
- **Frame rate:** no per-frame work beyond the open window.
- **Advanced option?** **No:** a placement choice for a menu that already exists, not rare, not
  surprising, not near the macro policy. It works with Advanced options off and on.
- **In-game checks and screenshots (when built):** open near each screen edge and corner (always
  fully visible), drag, tick the box and reopen (same spot), untick and reopen (at the pointer), a
  changed game window size, the key bound in Nexus' list; the settings screenshot shows the box.

### c) A button on the screen for a macro or a folder (added 2026-12-13, owner; reworked 2026-12-15, owner; planned together with chained macros)

**The owner's request (2026-12-13, verbatim):**

```text
feature - create an on-screen button associated to a macro (put in section 2 - and let's be sure to code it where it's code can be re-used for the chained macro feature we have in section 3 - if you think doing both of these together would be beneficial, let's plan that and move the chained macro feature to section 2 and link to this one)
```

**The owner's rework (2026-12-15, verbatim):**

```text
Allow the user to create a button on the screen that is associated to a macro or folder.  If it's for a macro, when clicked, send the macro.  If it's for a folder, open a screen showing the folder contents that allows the user to click on the items in it same as if on the quick menu or library screen (i.e. clicking the button that opens the folder, if they click a macro, it sends, if they click a sub-folder, it expands that sub-folder, etc).
```

**Answers (owner, 2026-12-15):**
- **Creating:** a **Show a button on the screen** box in the macro's or folder's editor (the
  box also goes with a folder's settings).
- **After a send:** the folder window **always closes after a macro in it is sent** (no
  setting; a folder or sub-folder click never closes it).
- **Where it appears:** **always right next to its button**, not draggable (no lock box, no
  remembered spot); the button itself is moved and locked as before.
- **What it shows:** **the same as the quick menu**: only macros active on this map, folders
  without any hidden, blocked ones shown with the reason.

A small window on the screen with one button for a **macro or a folder**; the player turns it on
in the editor, moves it where they want, and can have several.
- **A macro's button:** a click sends the macro, like **Send now**.
- **A folder's button:** a click opens a window right beside the button showing the folder's
  contents as in the quick menu and the library: a sub-folder opens in place when clicked (and
  stays open, the same way as the quick menu's folders: see "Keep the quick menu open until a
  macro is sent"), a macro sends when clicked, and the window then closes. A second click on the
  button, a map change or the game losing focus also closes it.

It is the few-buttons version of "On-screen icon bar for macros" (section 4, which stays as the
many-buttons idea) and the base for chained macros (below). The folder window is the quick menu's
window kind (the quick menu's list of folders and macros, without its search box and Recently
sent lists), so the two share one list drawing and the same folder-in-place behaviour.

**Doing both together: yes, recommended (2026-12-13).** The two are the same thing at different
sizes, and building the chain's window on a one-off would mean writing the window twice. What
they share:
- **One window kind** (`OnScreenButton`: a small ImGui window with a title or none, a button, its
  position saved, **Lock** and **Hide while not in gameplay** (loading screens, cutscenes,
  `IsGameplay`), and a click that never reaches the game). The chain adds two small buttons and a
  position counter to it; nothing else.
- **A macro or folder reference by id** (the 16-digit hex id, so a rename, a move or a reorder
  keeps it), resolved each frame through a cached lookup keyed on `s_TreeGen`, never a walk of
  the library. A reference to a macro or folder that is gone or in the trash bin shows the button
  greyed with the reason on hover; a macro that is **blocked** (linked macros while Advanced
  options is off) shows the same, as the quick menu does; a macro that isn't **active here**
  (filters) shows dimmed and doesn't send; a folder with nothing active here shows dimmed and
  opens nothing (its window would be empty).
- **One send path:** a click calls `SendMacro`, like **Send now** and the quick menu, so
  `Sender`/`SendPlan` don't change, and the send log, "Wait until I've finished typing in chat"
  and the refusal rules (every line checked first, a line the code page can't type, the
  blocked-macro rule) apply with no new code.
- **One saved list of windows** in `settings.json` (`"screen_buttons"`: id of the macro or
  chain, position, locked, shown), additive: an older build ignores it and shows nothing. The
  macro's own entry in `macros.json` doesn't change. Exports leave it out (a position is the
  player's).
- **The tooltip on hover** (the exact lines with their channels, as **Preview** shows them) is the
  chain's "review against going off script" too: one function.
- **Cooldown and the guard:** the hotkey cooldown doesn't apply to a click (as with Send now); the
  1-second guard after a send does, and a click while the sender is busy is ignored with the
  usual note. Nothing sends on its own.

Where they differ, so it isn't forced into one: a chain keeps a **position** (`settings.json`,
`"chain_positions"`), has Prev/Next/Start over, and lives under a **Chains** node in the library;
the single button has none of that. Hotkeys: a macro with a button keeps its hotkey (it's an
ordinary macro); a macro inside a chain has none, as decided for chains.

**Order of building:** the single button first (the window, the saved list, the tooltip, the
on/off box, the in-game checks), then chains as buttons plus a position on the same window. The
single button ships alone if the chain plan needs more settling (its "Still to settle" list is
still open). Chained macros, with everything decided about them, are the next item, moved here
from section 4.

**Input safety and ArenaNet's macro policy:** a click sends one macro once, started by the
player, the same as the quick menu or Send now: nothing sends by itself, on a timer or on a
condition, and there is no hotkey for a chain. One macro at a time on the sender thread (a click
while busy is ignored), never while the game's text box is focused (`IsTextboxFocused`), the game
isn't in front or `!IsGameplay` (the send's own checks, unchanged), and the button never takes
keyboard input (our window uses no text field; a click must not move the camera or steal a game
click: the same window rules as the chains item, tested in game). A button that sits near the
game's own buttons must not hide a game control the player needs: the position is the player's
and the window can be hidden by a Nexus-style toggle. Mention both with the multi-line sending
when registering with Raidcore.

**Frame rate:** per button one lookup and one `Button` per frame; the tooltip lines are built only
while hovered; the macro lookup is cached on `s_TreeGen`. No walk of the library.

**Advanced option?** **No** (consistent with the chains and icon bar decisions, 2026-11-26 and
2026-12-04): it's a way to send, like the quick menu; it's off until the player turns a button on;
it isn't rare or surprising, and each click is one macro the player started, so it's no closer to
ArenaNet's policy than the quick menu. It works with Advanced options off and on; a macro using an
Advanced feature (linked macros) shows blocked while the box is off, as in the quick menu.

**Points to settle when it's built (folder buttons, 2026-12-15):** the folder window's height
(scroll inside it) and width, what the window does when the button sits at a screen edge (it
opens on the side with room, always fully visible), whether a click outside it closes it (suggest
yes, unless the click is on its own button), whether the quick menu's idle timer applies to it
(suggest no), and what a button's label is for a folder (its name, with a folder symbol).
**Points to settle when it's built:** the button's look (macro name, channel colour, optional
icon from the icon bar's set, size from the text size setting), whether a button can send a
**random line** macro and how its tooltip shows that (the lines it *could* send), the window's
name for Nexus' window list, and where the **Show a button** box goes in the editor's folding
sections. In-game checks and screenshots: a new session for on-screen buttons (move, lock,
hide while loading, click-through, blocked and dimmed states).


## 3. Quick wins

Small, low-risk items, smallest and safest first. Everything built from this section so far is
in `docs/design.md`, under the names the items had here.

Dropped 2026-12-03 (owner): "Brainstorm: catch keys that Windows gives to other programs" (find
which key another program's Windows shortcut took during **Set...**). Not worth it: Windows never
passes such a key on, so a sweep of about 500 combos could only list the taken keys, not the one
pressed, and still miss programs that use keyboard hooks; a system-wide hook looks like a
keylogger to anti-virus tools, and raw input would replace the game's own. The **Set...** hint
already tells the player to pick a different key, and a set hotkey that's taken still gets the
editor's red line and the Check my setup line.

### a) Pin to Favourites (added 2026-12-07, owner)

**Not built yet:** decided, next to build. It also covers "Favourites in your own order"
(suggested 2026-11-23, removed from section 5 on 2026-12-09): pinned items keep an order you
choose.

Pin folders and macros to the top of the quick menu's **Favourites**, in an order you choose, and
pin or unpin them straight from the menu instead of only from the library.

What's there today (`docs/design.md`, "Favourites and recently sent"): the quick menu (the pop-up
and the Quick Access right-click menu) lists **Favourites** (at most 10 folders and macros, in tree
order, on every map), then **Recently sent** (its own 0-10 setting; favourite macros are left out
of it, so the two limits are separate). Favourites are set only in the library (the **Favourite**
box, or the tree's right-click menu).

Decided (owner, 2026-12-07):
- **Part of Favourites, not a new list.** Pinned items sit at the top of **Favourites**, above the
  favourites that aren't pinned (those keep tree order). The list keeps its name.
- **A small pin icon** at the far left of each pinned row.
- **Where you pin or unpin:**
  - right-click an entry in the quick menu (the pop-up and the Quick Access right-click menu): **Pin
    to Favourites** / **Unpin**;
  - right-click a result of the quick menu's search (pin something deep in a folder without
    opening the library);
  - a **Pin to Favourites** box in a macro's editor and a folder's details, next to **Favourite**.
- **Your own order:** pinned items are in the order you pinned them, changed with **Move up** /
  **Move down** (right-click) and grab handles (dragging). Pinned items always stay above the
  ones that aren't pinned.
- **The limit stays at 10** for the whole Favourites list, pinned and not together.
  **Recently sent** keeps its own limit, as now.
- **When the 10 are full**, **Pin to Favourites** is greyed out, with a tooltip saying to unpin or
  untick a favourite first (not the error window).
- **Advanced options: no.** Favourites aren't behind it, it isn't a rare need or surprising, and
  it's nowhere near ArenaNet's macro policy.

Proposed, to confirm when it's built (my calls):
- **Pinned means favourite.** Pinning ticks **Favourite** too, and unticking **Favourite** unpins
  it, so nothing can be pinned without being in the list. Unpinning leaves it a favourite (in tree
  order); untick **Favourite** to take it out of the list.
- **Where the order is saved:** a top-level `"pinned"` list of ids in `macros.json` (16-digit hex,
  like `"recently_sent"`), in order. Additive: an older version ignores it and shows the favourites
  in tree order. Ids that are gone, in the trash bin or not favourites are skipped. Exports leave
  it out and imports never set it, like `"favourite"`. Duplicate doesn't copy it.
- **Dragging in the quick menu:** grab handles only on pinned rows, and only while the menu's
  search box is empty; dropping above or below another pinned row. If dragging inside an ImGui
  menu proves unreliable (menus close on some clicks), the order is set with Move up/down there and
  by dragging in a short **Pinned** list on the library's Favourites setting instead.
- **A favourite folder that's pinned** opens as a sub-menu, as now; a pinned item inside a pinned
  or favourite folder is listed on its own too.
- **Faded when not active here**, as favourites are now; pinning doesn't change the filters, and
  hotkeys still follow them.
- In-game checks: a new session for pinning (the menus, the boxes, the order, the 10 limit, with
  Advanced options off and on); screenshots of the pinned rows with their icon.

### b) Pasted lines: the follow-ups (added 2026-12-12, owner: left out of the paste path's PR)

The paste path (section 1, "Special characters the code page lacks"; `docs/design.md`, "Pasting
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

### c) Frame rate A: the library window's cost while it's open (moved from section 1, 2026-12-09)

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
5. Build, `tools
un_tests.ps1`, re-record X6 the same way and compare with the 0.55 ms. The PR
   body has the before/after numbers and the "Render-thread budget:" line; `/code-review`
   medium; update `Frame-Rate.md` with the new numbers; X6 goes back as a re-test in
   `docs/in-game-tests.md` in that PR.

**Advanced option:** no. It's how the addon works for everyone.

### d) Frame rate B: numbers for an everyday library (moved from section 1, 2026-12-09)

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

### e) Show every letter a player can type, in our own windows (added 2026-12-09, from B6; with "Fonts for other scripts", added 2026-11-21)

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

### f) Chained macros: one button that steps through a list (added 2026-12-04, owner; moved to section 2 on 2026-12-13)

**Moved here from section 3 (owner, 2026-12-13) to be planned and built together with "A button on
the screen for one macro" (just above)**: the two share one window kind, one way to point at a
macro and one send path (see "Doing both together" there). Build the single button first; a
chain's window is then that button plus Prev/Next and a position.

A **chain** is a named, re-orderable list of macros with one button to send the current one,
and smaller **Prev** / **Next** buttons that move along the list. For meta trains and other
community events: a series of messages sent to the group, squad or guilds in order, each when
the commander is ready. It **replaces the step-by-step macros item** (owner, 2026-12-04: that
item's open points are answered below, so it was removed).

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

**Decisions (owner, 2026-12-04, from the brainstorm's questions):**
- **Step-by-step macros:** chains replace that item (merged here).
- **In the library:** a **Chains** node at the bottom of the tree, just above the Trash bin.
  Folders are allowed inside it, to group chains (for example per community or per meta).
  Under each chain its macros are listed in order and can be dragged into a new order.
- **Position** (which macro is current): **kept always**, across map changes and restarts (a
  meta train crosses maps). A **Start over** button goes back to the first.
- **End of the chain:** it **stops on the last** macro: the main button keeps it, Next is greyed
  out, and **Start over** shows.
- **Moving on:** **only Next moves** the chain. The main button sends the current macro and stays
  on it, so it can be sent again; Prev goes back one.
- **Quick menu:** yes, **the current macro only**: a Chains submenu lists each active chain as
  "Meta formups: 2/4 Formup: Tangled Depths"; a click sends the current macro (and doesn't
  move). Prev/Next aren't in the menu: they're on screen.
- **Filters:** a chain, and a folder inside Chains, has a filter like a folder, and each macro's
  own filter **adds to it** (the folder rules in `docs/design.md`, "Folder filters"). A current
  macro that isn't active here shows dimmed, and its button doesn't send.
- **Cooldown:** none in chains (there are no hotkeys); the 1-second guard after a send still
  applies.
- **Hotkeys:** **none**, neither on the macros inside a chain nor on the chain itself: chains are
  click-only (their window, the quick menu, the library).
- **On screen: one window per chain.** Each chain that's turned on gets its own small window,
  titled with the chain's name, moved and placed on its own:

  ```text
  ┌ Meta formups ───────────────────┐
  │ ┌─────────────────────────────┐ │
  │ │ 2/4  Formup: Tangled Depths │ │   <- sends this macro
  │ └─────────────────────────────┘ │
  │ [◀ Formup: Auric]  [Formup: C…▶]│   <- only move; titles cut to fit
  └─────────────────────────────────┘
  ```
  The other layouts offered were one shared Chains window (every chain stacked, one thing to
  move) and a compact strip (one row per chain, Prev/Next titles only on hover).
- **Hover, the review against going off script:** the main button shows the exact lines it would
  send (with channels, as **Preview** shows them); Prev and Next show their macro's lines. All
  three also show the chain's list of titles with "► you are here".
- **Send now / Preview in the library** on a macro inside a chain: they work and **don't move**
  the chain. A separate **Make this the current step** button moves it there.

**Feasibility (checked 2026-12-04):** it fits the current design.
- **Saved files:** an older build skips a tree node of a type it doesn't know (`ParseNode`:
  "Skipped an entry of unknown type"), so a chain stored inside `root` would be lost when that
  build saves. Stored as a top-level `"chains"` (a folder tree of its own, like `"trash"` sits
  next to `"root"`), it's **additive**: an older build keeps it as an unknown field
  (`MacroTree::Extra`; within its size limits). The macros in it are ordinary macros (same
  fields, no `hotkey`/`cooldown_sec`). The position is the player's, so it goes in
  `settings.json` (`"chain_positions"`: chain id -> macro id; a macro id, so a reorder keeps the
  place). Exports carry chains (and folders of chains) the same way; the Blish HUD import has
  no chains.
- **Sending:** the main button sends the current macro through `SendMacro`, like **Send now**.
  `Sender` and `SendPlan` don't change; one macro at a time, the send log, "Wait until I've
  finished typing in chat" and the 1-second guard all apply. Prev/Next/Start over only change
  the position, and never send.
- **Frame rate:** a chain window draws one button and two titles: constant work per chain,
  whatever its length. The tooltips (lines and the list of titles) are built only while hovered.
  Which chains are active (filters) is cached on `s_TreeGen` and the map, like the quick menu.
- **ArenaNet's macro policy:** each click sends one macro once, started by the player, the same
  as the quick menu or Send now. Nothing sends on its own or moves by itself, and there are no
  hotkeys. Mention chains with the multi-line sending when registering with Raidcore.
- **Related:** "A button on the screen for a macro or a folder" (section 2) and the on-screen icon bar (section
  4) are also small windows with a button per macro; build them with the same window rules
  (move, lock, hide during loading screens and cutscenes, a click never reaches the game).

**Still to settle when we build it:**
- The folder depth inside Chains: does the 6-level limit count the Chains node and the chain?
- Moving and copying a macro between the tree and a chain (it loses its hotkey and cooldown
  going in), and turning a folder of macros into a chain.
- Where a chain's window is turned on (a checkbox in the chain's details, the quick menu, or
  both), whether it can be locked or made smaller, and whether it hides while the macro isn't
  active here.
- What the Trash bin does with a deleted chain or a macro deleted from a chain (restore into the
  chain at its old place), and with the saved position.
- Search, favourites and Recently sent: whether a chain's macros show there, and how.

**Advanced option?** No (owner, 2026-12-04): each click sends one macro the player started, like
the quick menu; nothing sends by itself, and a chain's window is off until the user turns it on.
Leading a meta train isn't a rare need.

**Chain packs: a separate repository to share them (added 2026-12-13, owner).** The owner's words:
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

### g) How often each macro is used (added 2026-12-02, brainstorm) (moved from section 5 to section 2, 2026-12-14, owner)

Count sends and the last send per macro (in `settings.json`, by id, like Recently sent), show
them in the editor's header ("Sent 34 times, last 3 days ago"), and add "Not sent in 30 days" to
the search's filters, to tidy a library that has grown.
- **Player:** find what's worth a hotkey and what to delete. **Developer:** small; one write
  per send through the writer thread.

**Advanced option?** No: read-only numbers. (Off switch in the settings for those who'd rather
not keep them.)

### h) A published schema for `macros.json` (added 2026-12-02, brainstorm) (moved from section 5 to section 2, 2026-12-14, owner)

A JSON Schema file for `macros.json` and exports in `docs/`, checked by the tests against
`tests/samples/`, so other tools (a web editor, a converter) can read and write the format, and a
format change shows up as a schema change.
- **Player:** none directly. **Developer:** the saved-file rules ("Saved files") become
  checkable; the YAML/JSON checker is already in use for the workflows.

**Advanced option?** No: documentation and tests, nothing in game.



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

### b) Share a macro as a short text (added 2026-12-02, brainstorm)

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

### c) Starter packs for roles (added 2026-12-02, brainstorm)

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

### d) Translator mode (added 2026-12-02, brainstorm)

**Difficulty (2026-12-02):** **medium**. Knowing which texts are untranslated is easy (`Localization`), but marking them where they're drawn isn't: `T()` returns plain text used by many kinds of widgets. A simpler first version: a window listing this language's missing and unused texts, with a search, and the key copied on click.

With **Use language files from the localization folder** on, a second box shows untranslated
texts in a marked colour and each text's English key on hover, so a translator sees in game what
is missing and where. `CONTRIBUTING.md` points to it.
- **Player:** none directly. **Developer/translators:** much quicker checks of a new language.

**Advanced option?** No: it sits under the language files' own opt-in.

### e) On-screen icon bar for macros (added 2026-11-20)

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

### f) A tabbed macro editor, chosen in the settings (added 2026-11-26)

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

### g) Emote list, and which emotes the player has (added 2026-11-21)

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

### h) Special character picker (added 2026-11-20)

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

### i) A chat link picker (items, skills, waypoints) (added 2026-12-02, brainstorm)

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

### j) Timed lines ("Pull in 5... 4... 3...") (moved from section 5, 2026-11-23, for more discussion)

**Advanced option (owner, 2026-11-25):** when it's built, it goes behind the **Advanced options**
checkbox (`src/Advanced.*`; `docs/design.md`, "Advanced options"): hidden, and not working, while
the box is off.

A delay per line (e.g. one second between lines) for countdowns. Raid leaders would like it, but
it's the idea closest to ArenaNet's macro policy. The policy was read on 2026-11-23 (see the
wiki's ArenaNet's policies page): it's about gameplay (skills, farming, bots, playing while
away) and asks that each macro is a single action you start again. A countdown is still one
press sending chat lines once, but it runs on its own for several seconds, so decide with
care (and say so when registering with Raidcore).

### k) Scheduled and repeating macros (added 2026-11-24)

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

### l) Brainstorm: more languages that need no new fonts (added 2026-11-23) (moved from section 4 to section 3, 2026-12-14, owner)

Brainstorm a list of languages we could add easily because Nexus' fonts already cover their
letters (Latin with accents), for example which ones GW2 players are likely to want, and what
each needs (a translator, or AI with a native speaker to check).


## 5. Later, or when someone asks

### a) More text sizes from a font of our own (added 2026-11-21)

Separate from "Show every letter a player can type, in our own windows" (section 3): merging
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
player can type, in our own windows" in section 3, which covers Latin Extended-A, Greek and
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
On 2026-12-14 (owner) five ideas were removed (see section 7) and five new ones added at the end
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


## 7. Removed

Items the owner took off the list (2026-12-14). The title is struck through; the text stays as the record, so the idea is not suggested again by accident. Removed items are never deleted outright.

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
