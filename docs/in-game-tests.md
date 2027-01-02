# In-game tests

The unit tests cover the rules (tree, raw text, send plan, hotkeys, filters, placeholders,
import, link sync). These checks cover what only the game can tell us: whether GW2 takes our keys
and text, and whether normal game input is ever disturbed.

**[What to run next](#what-to-run-next) has the order to run them in.** The sessions themselves are in
**priority order**: most important first. When time is short, stop wherever you are: what's left
matters less. A whole pass takes a few hours, so spread it over several play sessions, and finish each
play session with L1. If the text is hard to read, do M1 first and pick a bigger size.

## How this list is ordered (keep it this way)

Owner, 2026-11-27. Every change that adds or changes a check follows these rules:

- **Four priority tiers**, the sessions in each in run order:
  1. **Game input and sending:** anything that could disturb normal game input (keys, Tab,
     modifiers, the mouse, typing reaching the game), stop a macro from sending, or send one you
     didn't click: on-screen buttons, chain windows, scheduled boxes and the search boxes too
     (2026-12-28).
  2. **Your macros' safety, and what every player sees:** losing or damaging the library
     (saving, older and newer files, imports and packs, backups, the trash bin), the first run, the
     editor and the quick menu.
  3. **Everyday features**, and the Advanced options box with it off (the default).
  4. **Looks, languages and rare cases**, with tools only in local builds and what can't be run here.
- **Within a tier,** sessions with checks left come before the ones that are done; a session that sets
  something up for others comes before them, then the rest by how many players it touches.
- **[What to run next](#what-to-run-next)** orders the checks themselves, across the sessions. Every open check is in it
  once: keep it that way with each check added, moved back or passed.
- **Every open check has its own priority (owner, 2026-12-28),** labelled after its id:
  `**AV1. [P1] Opening a box.**`. A session's checks are in that order, P1 first.
  - **P1:** a fault would disturb keys or mouse, stop a send, or send something you didn't click.
  - **P2:** lose or damage macros, expose private details, or break what every player sees (the
    first run, the editor, the quick menu).
  - **P3:** break an everyday feature that you'd notice and could work around.
  - **P4:** only looks, languages, rare cases or tools only in local builds.

  A check takes the most urgent of what it sets out to test: a whole step about keys, mouse or
  sending counts, a passing "and nothing is sent" doesn't. Checks that set up, or delete, what
  others need stay in run order, so a check can sit above a more urgent one. The label isn't part
  of the check's text to the In-game tests window: changing it keeps your mark.
- **A session keeps its letter** (A to W, then X, Y, Z, AA...): reports, the Done table and
  `docs\testing results.txt` use the letters, so they never change. A new session takes the next
  letter and goes into its tier; a new check goes into the session of its feature, numbered
  after the last one (B6, F10, ...), labelled and placed by its priority.
- **Its row in the Progress table** says its tier and what it needs from other sessions, and
  the report template lists its checks in the same order.
- A check that passes moves to [Done](#done-passed-checks), without its priority label (the ones
  moved before 2026-12-28 never had one); one a change makes due again moves back to its session,
  labelled, and to the Progress table.
- **Passed, then due again (owner, 2026-12-02):** a check that moves back from Done is labelled
  right after its title: `**A1. Loading.** *(re-test, YYYY-MM-DD: what changed)* ...`. The
  In-game tests window shows it with a yellow **Re-test** tag, and its old Pass shows as changed.
  Its Done table row goes, and its Progress row says what to re-test. When it passes again, the
  label goes with it back into Done.
- **Failed, then fixed (owner, 2026-12-24):** the check stays in its session and gets the same
  label, saying what was fixed, even when its steps didn't change. That empties its old choice and
  note in the In-game tests window, which shows them as a grey **Last time** line instead.
- **Before a release (owner, 2026-12-05; renamed 2026-12-07):** every session has a **First
  release** cell in the Progress table: **Before** (it must pass before the first public
  release), **Can wait** (it can be tested after the release), or **Done**. A session that must
  pass first also says `(before release)` at the end of its heading, which the In-game tests
  window shows; when only some of its checks must, it names them: `(before release: A8)`. A new session or
  check gets its label when it's added, by the rule in [What the first release needs](#what-the-first-release-needs).
- **The In-game tests window** (local builds) hides a check as soon as it's marked **Pass**: it
  moves to Done here with the next update, from the pasted report. **Show passed checks** brings
  them back, to clear a Pass made by mistake.

## What to run next

Owner, 2026-12-28. The sessions below keep their letters and their own text. This section says in which
order to run the 197 checks that are left, across the sessions: rounds, the
most important first. No release waits for the rounds. Stop after any round: what's left matters less.

### Before the next release: nothing waits

The owner decided on 2027-01-02 that release 2027.01.02.1817 does not wait for the new checks: they can be run after it. It was
published that day. The ones about sending and input are at the top of round 1, because their code was released untested in the game.

All 24 checks release 2026.12.31.0551 waited for (sharing, ratings and schedule chains) passed with `2802f3b` on
2026-12-30: AX1 to AX7, AY1 to AY6, AY8 to AY12, AV1 to AV4 and AV16. AY7, AY13, AY15, AY16 and AX8 passed too. It was
published on 2026-12-31, after the full security audit. Session AZ (Brazilian Portuguese) is in round 9.

### The rounds: 198 checks

Re-ordered on 2026-12-28 by what a fault would cost a player, then by how many players meet it, then by
setup, so each awkward setup is done once. The checks of a round are in run order.

| Round | Checks | Why here | Setup |
|---|---|---|---|
| **1. Nothing is sent, and no key or click goes astray, unless you clicked** | AK6, E2, E4, E6, AU1, AP1, AP2, AU2, AU3, BA1 to BA4, AV1, AV3, BA14 to BA16, AL10, AL11, AQ12, E5, E3, AP3, AQ20, AU6, AU10, AV6 to AV8, AV10 | The worst that can go wrong: a message you didn't ask for, a stuck or lost key, a click the game never gets. The first ones are new code the next release ships untested in the game. | A3's `Test` folder, F1's `Say` on Ctrl+F1. AK6 and E2, E4 and E6 need only that and a commander tag (E4: as a lieutenant). E5 and E3: a squad of someone else's, once you're in one. Then the setup: AU1 is the backup, AP1 and AU2 look at an empty **Chains** and an empty **Scheduled**, so each comes right before the check that fills it. AP2 makes the chain `Meta` (give it four steps and a second chain), AU3 makes `Advert` and `Rally`: most later rounds use them, so keep them. BA1: on-screen buttons and button boxes as in session BA's setup. AL11: session AY's `Short`. |
| **2. Your library and your private details** | R5, AI3, AP9 to AP11, AU12, AU15, AU13, AU14, AR5, AR6, J14, J15, J19, J9 | Losing or damaging macros can't be undone by an update, and AI3 checks that a report has nothing private in it. | A copy of the addon's folder. AU14 needs release 2026.12.24.1435's DLL. Leave AU13's last part (emptying **Scheduled**) until round 9 is done. |
| **3. The rest of this release's new things, and the first run** | BA5 to BA8, AR11, AV31, AV22 to AV25, AV28, AV29, J16, J18, E7, BB1, BB2, AA5, AA6, I5, AP17, V11, AW23, W1, AR8 | The newest code, which players have used the least. W1 and AR8 are what a new player sees. | BA5 to BA8: round 1's button boxes. W1 and AR8 together: one fresh addon folder does both. AA6: a build made on your own PC. |
| **4. Filters and on-screen buttons** | H1 to H3, H5 to H7, H9, H10, AP7, AU11, AV13, BA11, BA12, BA21 | Everyday features. Session H has never been run, and AP7, AU11 and AV13 are the same rules in chains and scheduled macros. | Two or three maps to visit, and WvW or Armistice Bastion. |
| **5. Chains** | AP4 to AP6, AP8, AP15, AP16 | What's left of chains once rounds 1 and 2 have checked the sending and the saving. | Round 1's `Meta`. |
| **6. Scheduled macros** | AU4, AU5, AU7 to AU9, AU16, AV5, AV9, AV11, AV14, AV15, AV17, AV18, AV21, AY14, AY17, BA17 to BA20 | The same for scheduled macros, and a schedule chain's edits, menus and what each stage sends. | Round 1's `Advert` and `Rally`. Start AV5's 35 minute wait first and do the others meanwhile. AY14, AY17 and BA19: the `Short` chain from session AY. |
| **7. Order, moving, favourites and reports** | AR2 to AR4, AR9, U1, U2, U4 to U7, AL1 to AL7, AL9, AL12, AL13, G7, AI4 to AI6, N4, Y11, AC6 | Things a player notices at once and can work around. | **Arrange the library by hand** off for AR2 to AR4, on for U4 to U7. A GitHub account for AI4, AI5 and N4. |
| **8. Linked files and Advanced options** | K1 to K9, R7, AM14, AN11, AP12, AU17, AV19, BA9, S1 to S3, Y5, Y7, Y10, H8, AL8 | Off by default, so few players meet it. Every check that needs a linked macro is here, so session K's links are made once. | **Advanced options** on. K1's `test.txt` linked to `Two`. P10 and AQ17 passed without a linked macro: do their linked macro parts here too (texts in [Done](#done-passed-checks)). |
| **9. Text sizes, languages and colours** | AO5, BB3, AP13, AU18, AV20, BA10, BA13, AR10, AI7, AC4, AC5, N7, Q6, Q7, Q9, AZ1, AZ2, AZ3, AA3, AA4, J17, AW24 | Looks only. The documentation's pictures show most of these screens already, at the normal size and in English. | Pick a text size once and go through all the screens, then the next size, then German. Pie UI for AA3 and AA4. J17: release 2027.01.01.0000's DLL and a copy of the addon's folder. |

Outside the rounds:

| | Checks | Why |
|---|---|---|
| **Any time it fits** | AS4, AS6, AS7, H4, U3 | At a world boss or a meta (AS4, AS6), on a map you happen to visit (H4), on a patch day (U3). **AS4 and AS6 matter more now:** with **Get packs** every player is one click from these packs. A wrong step is fixed in the pack library, without an addon release. |
| **Last, or drop them** | AP14, AR7, AS1, AS3, AS5, X19, G3 | AP14: AU14 checks the same read-only library with a newer release. AR7: about updating from 2026.12.17.1920, which players have done since. AS1, AS3, AS5: the pack library checks every file with the addon's own code, and AW5 and AW15 import one. X19: only in local builds. G3: a question, not a fault. |
| **Can't be run here** | AG6, V10 | They need a keyboard with a number pad. |

A new check, or one that's due again, goes into the round it fits, or into **Before the next release** when
the next release waits for it. One that passes leaves this section when it moves to Done.

## What the first release needs

The first public release is a regular release on the **Rel** channel (owner, 2026-12-07), so
Nexus offers it to everyone. What had to pass first is what could hurt a player who just uses
the addon:

- **all of priority 1** (game input and sending): E only if you can tag up as a commander, and
  in X only X6, X12, X13 and X14, the frame rate with a big library (the recorder and the test
  windows themselves are never in a published build);
- **all of priority 2** (your macros' safety, the first run, the editor, the quick menu and the
  search boxes);
- from priority 3, the sessions that every player meets or that could send the wrong text or
  damage the library: **Y** (the Settings window), **N** (the error window: players report
  problems with it), **I** (placeholders: their text goes out in chat) and **J** (import and
  export: they read other people's files and add to the library).

All of that passed with `2ca43dd` except five checks, which the owner moved to **Can wait** on
2026-12-07 (still to run, not needed for the release): W4 (What's new, needs a test build with a
changelog section), G3 (action camera), R7 (a linked macro, needs session K), I6 (offline; rewritten, passed with `6baa4ee`) and
J9 (crafted files). One check came back after that: **J12** (the Blish HUD import), a re-test
because PR #178 rewrote that import for SEC-041, SEC-043 and SEC-044. The owner decided on
2026-12-09 that it doesn't hold up the release either (Can wait); it passed with `24b8ded` (2026-12-12).

**Since the first release:** **AJ** (pasted lines, new 2026-12-12) is **Before**: the release that
ships the paste path waits until it passes (it's the one place the addon presses a key through
Windows), as does the full audit of the input path. **AK** (typing in the addon's text
fields, new 2026-12-12) is **Before** too: it's the one place the addon stops a game message. It
passed with `44fe326` (2026-12-13). **AT** (the special character window, new 2026-12-23) is
**Before** as well: it changes the message box every player types in and adds a font to Nexus'.
It passed with `81c6e37` (2026-12-24). **AU** (scheduled macros in the library, new 2026-12-24) is
**Before** for the release that ships scheduled macros: it changes how the library is saved. So is **AV**
(their boxes, new 2026-12-24): a box must never send without a click.

**The release with button boxes** (new 2026-12-31): **BA** is **Before**, for BA1 to BA8 and BA14 to BA16, and so
are **AV1** and **AV3** again. A click on a square sends, and dragging one never may. A box that opens by itself must never take a click that wasn't meant for it.

**Release 2026.12.24.1435:** the owner decided on 2026-12-24 that the checks still open don't hold it up.
The last two sessions marked **Before** moved to **Can wait**: **Y** (Y5, Y7, Y10, Y11) and **AR**
(AR2 to AR10; AR1 passed). They, and the report form's checks (N4, AI3 to AI7), are still to run.

**Release 2026.12.26.0130** (scheduled macros): the owner decided on 2026-12-26 that a short check is
enough before it: a backup of the addon's folder (AU1), one scheduled macro, its box, **Start**, the
**Send** when it's due (and nothing sent before the click), and a restart of the game. The owner made a
scheduled macro and used its box the same day, and it worked as expected. **AU** and **AV** moved to
**Can wait** and are still to run in full.

**AW** (Get packs, new 2026-12-26) is **Before** for the release that ships it: it goes online and puts
other people's macros into your library. **A8** (typing as soon as the name box opens, new 2026-12-26) is
**Before** for the release that ships its fix: it's about where typed letters go. The scheduled macros' sounds ship in the same release (owner,
2026-12-27), so their checks, **AV12** and **AV22 to AV29**, are **Before** too: a new thread has to stop when the
addon or the game does.

**E2**, **E4** and **E6** (broadcasts to a subgroup and as a lieutenant, new 2027-01-01) are **Before** for the release that ships them: they
change what's typed into the squad broadcast box. E3 and E5 need other players (the owner decided on 2027-01-01 not to wait for E5).

**AK6** (Ctrl+Z in a text box, new 2026-12-31) is **Before** for the release that ships its fix: the fault could crash the game.

**N6** (an alert's line breaks, new 2026-12-28) is **Before** for the release that ships them: every player sees these
alerts, and whether Nexus draws the lines can only be seen in the game. It passed with `71e8bd9` (2026-12-29).

**AY** (schedule chains, new 2026-12-29) is **Before** for the release that ships them, which is the next one (owner, 2026-12-29):
they change how the library is saved, and their box must never send without a click. Only AY13 to AY17 can wait: a real evening, edits, two boxes at once, what each stage sends and
looks. The scheduled macros' boxes share that code, so AV1 to AV4 and AV16 are **Before** too. All of them passed with
`2802f3b` (2026-12-30), and so did AX1 to AX8.

**The owner's decision (2026-12-28):** a shorter round is enough before that release: A8, L2, AV12, AV26, AV27, AW1,
AW5, AW8, AW9, AW13 to AW16 and AW19. The other 17 (AV22 to AV25, AV28, AV29, AW2 to AW4, AW6, AW7, AW10 to AW12,
AW17, AW18 and AW20) moved to **Can wait**: [What to run next](#what-to-run-next). The first round the same day
(`233e5e4`) passed A8, AV12, AV26, AV27, AW1 and AW5; the second one (`cd8f408`) passed the other 8, and
AW17, AW18, AW20 and AI8.

**Release 2027.01.02.1817** (button boxes, custom colours, pinned chains, the Hotkeys window, Paste a list,
broadcast targets and Brazilian Portuguese): the owner decided on 2027-01-02 that it does not wait for the new checks. BA (BA1 to
BA8, BA14 to BA16), AV1, AV3, AL10, AL11, E2, E4, E6 and AK6, marked **Before** above, moved to **Can wait**. They're still to run,
the ones about sending and input first: [What to run next](#what-to-run-next).

The rest (**Can wait** in the Progress table) can be tested after the release: those six, Z, H,
U, K, S, and all of priority 4 (M, Q, AA, AC). Most of it is behind Advanced options or only
about looks. A failed check that comes up after the release is fixed in the next release like
any other.

Also before the release, outside this list: the security audit (`docs/security-audit.md`:
changes-only scans of areas A to D since their 2026-11-24 full scans) and the release steps in
`CLAUDE.md`.

## Progress

Results so far (keep your notes in `docs\testing results.txt`; it isn't committed). This table
and the sessions below only hold what is still to test, in run order. A check that passed, or
that failed and passed its re-check after the fix, moves to [Done](#done-passed-checks) at the
bottom. If a later change means a done check must be run again, it moves back here and into its
session. Everything after A2 is new since the PR #15 build that was tested: run it all with the
current build.

| # | Session | Priority | Needs | State | First release |
|---|---|---|---|---|---|
| 1 | AK. Typing in the addon's text fields | 1 | Nothing from other sessions: a build with the typing fix (`feature/text-input-queue` or newer), your home instance. AK4: `Say` on Ctrl+Shift+F1 (F1). AK1: a local build for the In-game tests window's note (or skip that field), Advanced options off, then on. AK3: another addon with a text field, if you have one. AK5: Notepad. All new (2026-12-12). | AK1 to AK5 passed (`44fe326`, 2026-12-13, in Done). AK6 new (2026-12-31). | Can wait |
| 2 | AV. Scheduled macros: the boxes | 1 | Session AU's `Advert` and `Rally`, a party or squad (or your own guild chat), a key for **Show/hide on-screen buttons** and one for the quick menu. AV5: a 35 minute wait beside other checks. AV7: AB's setting. AV10: the game restarted once. AV13: session H's filters. AV18: an on-screen button (AN) and a chain window (AQ). AV19: Advanced options on, and session K's text file link (or skip that part). AV20: session M's text sizes, Pie UI if you have it. AV24: Windows' volume mixer. AV25: session J's import window, Notepad and a restart. All new (2026-12-24); AV22 to AV25, AV28 and AV29 new (2026-12-27). AV31: the game restarted once, new (2026-12-29). AV1 to AV4 and AV16 with a build that has the schedule chains' box (2026-12-29). | AV2, AV4 and AV16 passed (`2802f3b`, 2026-12-30), AV12, AV26 and AV27 (`233e5e4`), AV30 (`71e8bd9`), all in Done. AV1 and AV3 to run again (2026-12-31: button boxes). The rest not run yet | Can wait |
| 3 | AY. Schedule chains | 1 | AY14 and AY17: a party or squad (or your own guild chat), the `Short` chain from the session's setup, `Advert` and the trash bin on. | AY1 to AY13, AY15 and AY16 passed (`2802f3b`, 2026-12-30, in Done). AY14 skipped, not run yet. AY17 new (2026-12-30) | Can wait |
| 4 | AN. On-screen buttons | 1 | AN11: `Say` with its on-screen button, a folder with one, Advanced options on, and session K's linked macro. New (2026-12-16). | AN1 to AN10 and AN12 passed (`233e5e4`, 2026-12-28), AN13 and AN14 (`71e8bd9`, 2026-12-29), all in Done. AN11 skipped (no macro linked to a text file). | Can wait |
| 5 | BA. Button boxes | 1 | A3 (`Say`, `Two`, `Test`), AP2's chain `Meta` and one more chain, a key for **Show/hide on-screen buttons**, the trash bin on. BA4 and BA5: a waypoint to another map. BA9: Advanced options on, and session K's linked macro (or skip that part). BA10 and BA13: session M's text sizes. BA10: the game in a window. BA12, BA18, BA20 and BA21: the game restarted once. BA14 to BA18, BA20 and BA21: session AU's `Advert`. BA19: session AY's `Short`. All new (2026-12-31). | Not run yet | Can wait |
| 6 | AQ. Chained macros: sending | 1 | AP2's chain `Meta` with four macros (`Step 1` to `Step 4`), a key for **Show/hide on-screen buttons** and one for the quick menu. AQ12: a map one of your chains is set for. AQ20: two free keys for the chain keybinds and a second chain. All new (2026-12-16); AQ20 new (2026-12-17). | AQ1 to AQ11 and AQ13 to AQ19 passed (`233e5e4`, 2026-12-28, in Done). AQ12 to run again: no chain was active on that map, so the quick menu rightly had no **Chains** row. AQ20 skipped: later (owner). | Can wait |
| 7 | E. Commander | 1 | A3, and a commander tag. E3, E4 and E5: a squad of someone else's (E4: as a lieutenant; E3: players in two subgroups). E6: a Western PC (Windows-1252), Notepad. | E1 passed (`9b2c948`, in Done). E2 to E7 new (2027-01-01) | Can wait |
| 8 | L. Final checks | 1 | A3 (`Long`). L1 again at the end of every play session. | Done: L1 and L3 passed (`2ca43dd`), L2 again (`cd8f408`, 2026-12-28), L5 (`71e8bd9`, 2026-12-29). | Done |
| 9 | AE. Characters the game shows | 1 | Nothing from other sessions: any build since `1a03e90`, `docs/reference/charset-test-1252.json`, your home instance, a Western PC (Windows-1252). All new (2026-12-10); the owner put it first. | Done: AE1 to AE3 passed (`a8017f3`, 2026-12-10: 7 characters don't show, see Done), AE4 and AE5 passed (`625d6dc`). | Done |
| 10 | AF. Character lab (local builds only) | 1 | A build made on your own PC (not a GitHub download), Advanced options on, Notepad, your home instance, not in a party (AF5). All new (2026-12-10): experiments for `docs/todo.md`, section 7, "Special characters the code page lacks", step 2. | Done (`625d6dc`, 2026-12-11): AF1 to AF3 and AF8 answered (no message types ★, no paste way works); AF4 to AF7 not needed. | Done |
| 11 | AH. Character lab: Ctrl+V with SendInput (local builds only) | 1 | A build made on your own PC (not a GitHub download) from `feature/char-lab-e6` or newer, Advanced options on, Notepad, your home instance, not in a party (AH7). All new (2026-12-12): lab tries E6a to E6c for `docs/todo.md`, section 7, "Special characters the code page lacks", step 4's B. | Done (`643d72d`, 2026-12-12): AH1 to AH8 passed or answered (E6b and E6c paste, E6a doesn't), see Done. | Done |
| 12 | AJ. Pasted lines | 1 | A build with the paste path (`feature/paste-path` or newer), a Western PC (Windows-1252), Notepad, your home instance. AJ2: a hotkey free (Ctrl+Shift+F2). AJ6: Windows 11 Notepad and a Chromium browser (Edge or Chrome). AJ7: clipboard history on (Win+V). AJ8: someone to whisper (or yourself on an alt). AJ9: a free action in Control Options to bind Ctrl+V to for a moment. AJ11: the game's frame limiter. Advanced options off, then on (AJ1, AJ12, AJ13). All new (2026-12-12); AJ12 new (2026-12-13). AJ13 to AJ15 (new, 2026-12-22): Paint, a hotkey on `Paste`, Excel or Word (or skip that part). AJ16: a PowerShell window. | Done: AJ13 to AJ16 passed (`11a9624`, 2026-12-24; AJ15's step with the Chat key unbound skipped), AJ2, AJ5 and AJ6 passed their re-test (`11a9624`, 2026-12-24), AJ1, AJ4, AJ7, AJ10 and AJ11 passed (`107273f`, 2026-12-13), AJ3 and AJ8 (`a5a22d0`), AJ9 (after its fix) and AJ12 (`6baa4ee`, 2026-12-13). | Done |
| 13 | A. Loading and the library | 1 | Nothing. A2 needs the setting **Arrange the library by hand** ticked. A2 and A3 make the `Test` folder and macros the other sessions use. | Done: A1 and A1b passed (`fe94522`), A3 to A6 (`95b3a16`), A7 (`24b8ded`), A2 its re-test (`05e35d1`, 2026-12-18), A8 (`233e5e4`, 2026-12-28). | Done |
| 14 | B. Sending: does the game take our keys? | 1 | A3. B7: a friend to whisper, a commander tag for its last part (or skip it). | Done: B1, B3, B5 passed (`95b3a16`), B4 after its fix (`757aa8a`), B2 again and B6 (`c474e28`, after SEC-045), B3b again and B7 (`81c6e37`, 2026-12-24). | Done |
| 15 | C. Whispers and Tab | 1 | A3 | All done (see [Done](#done-passed-checks)) | Done |
| 16 | D. Refusals and recovery | 1 | A3. | Done: D1 passed (PR #83), D2 to D6 passed (`757aa8a`). | Done |
| 17 | F. Hotkeys | 1 | A3 (`Fill` for F8). F9: Advanced options on. | Done: F2 to F9 passed (`bd31bfc`); F1 (with Ctrl+Shift+F1) and F10 to F15 passed (`dd81092`). | Done |
| 18 | AB. Waiting for chat | 1 | A3 (`Say`, `Two`), F1 (`Say` on Ctrl+Shift+F1). AB7: a waypoint to another map, and the trash bin on. Advanced options off, then on (AB8). | Done: AB1 to AB8 passed (`dd81092`). | Done |
| 19 | P. Search box | 1 | A3, F1. | Done: P1 to P6, P8 and P9 passed (`2ca43dd`), P7 and P10 again (`233e5e4`, 2026-12-28). | Done |
| 20 | AD. Send one line at random | 1 | A3, F1 (`Say` on Ctrl+Shift+F1, a free key for AD3). Advanced options off, then on (AD1). All new (2026-12-06). | Done: AD1 to AD8 passed (`9b2c948`). | Done |
| 21 | AU. Scheduled macros: the library | 2 | A backup of the addon's folder first (AU1). A3's `Test` folder with `Test > Inner`, `Say` on Ctrl+F1 (F1) as a favourite with an on-screen button, `Two`, AP2's chain `Meta`, the trash bin on. AU10: AD's three-line macro with **Send one line at random**. AU11: session H's filters. AU13: a text editor for `macros.json` with the game closed. AU14: release 2026.12.24.1435's DLL. AU15: session J's import window, Notepad. AU17: Advanced options on, and session K's text file link (or skip that part). AU18: session M's text sizes, Windows' region settings. All new (2026-12-24). | Not run yet | Can wait |
| 22 | AP. Chained macros: the library | 2 | A3's `Test` folder with `Test > Inner`, `Say` on Ctrl+F1 (F1) as a favourite with an on-screen button, `Two`, the trash bin on. AP7: session H's filters. AP10: a text editor for `macros.json` with the game closed. AP11: session J's import window. AP12: Advanced options on, and session K's text file link (or skip that part). AP13: session M's text sizes. AP14: release 2026.12.13.2018's DLL. AP15: AQ2's chain window. AP16: AD's three-line macro with **Send one line at random**. All new (2026-12-16); AP15 and AP16 new (2026-12-22). AP17 new (2026-12-26). AO1 changed with it (the greyed **Chained macro**'s tooltip). 2026-12-16: AP1 and AP5 changed (**Chained macro** is on, the quick menu's Chains row). | Not run yet | Can wait |
| 23 | R. Backups and restore | 2 | A library with a few macros. R7: K (or skip it). | R1 to R4, R6 and R8 passed (`2ca43dd`, in Done). R5 is due again (2026-12-27): an open library comes in front after a restore. R7 skipped again with `8f37fc8` (2026-12-19; needs session K's link, the report said "skip"). | Can wait |
| 24 | J. Import and export | 2 | A3, F1. J2, J7, J10: Advanced options on. J12: Blish HUD with Chat Shorts macros (or a copy of its `macros.db`). J9: a local build for the Copy buttons (or type the commands). J14, J15: Discord or Notepad, a chain (the example one), J15's last part Advanced options on. J17: release 2027.01.01.0000's DLL and a copy of the addon's folder. J18, J19: Notepad. | J1 to J8, J10, J11 and J13 passed (`2ca43dd`, in Done). J12 passed its re-test (`24b8ded`). J9 (crafted files): the owner asked for a Copy button for each command (2026-12-13); they're in (the In-game tests window shows a **Copy** button for each command, since 2026-12-13; X11 passed). The owner's 2026-12-18 report (with `05e35d1`) asked for them again, so they weren't seen: to find out why. **J9 failed again with `8f37fc8`** (2026-12-19): the owner asked for each **Copy** button under the step it belongs to instead of all at the bottom, in every check with commands. Built 2026-12-23: J9 needs running again with a build that has it. J14 and J15 (share codes, new 2026-12-22) not run yet. J16 (lines in the preview) is new (2026-12-26), and so are J18 (a pasted list, 2027-01-01) and J19 (a broadcast in the preview, 2027-01-02). | Can wait |
| 25 | W. First-run welcome, tour and What's new | 2 | A copy of the addon folder (W renames it). W4: a test build with a changelog section. | W2 to W5 passed (`b07d110`, `2ca43dd`, `8f37fc8`), in Done. W1 to re-test (2026-12-28): the welcome has a new line about the **Get packs** button. | Can wait |
| 26 | V. The macro editor layout | 2 | A3, F1 (`Say` on Ctrl+F1). V5: Advanced options on. V6: nothing more. V7 (new, 2026-11-30): the trash bin on. V8 (new, 2026-12-01): a macro with 3 lines. V9 (new, 2026-12-02): nothing more. V10 (new, 2026-12-10): a keyboard with a number pad, the wiki's Editing macros page open; Advanced options off, then on. V11 (new, 2026-12-26): a macro with a `★`. V7's toolbar has a **Send log** button now (2026-12-02). | V1 to V6 and V8 passed (`2ca43dd`, in Done). V7 and V9 passed their re-test (`05e35d1`, 2026-12-18, in Done). V11 not run yet. V10 (Alt codes and pasting in the editor) needs a keyboard with a number pad: the owner's has none (2026-12-13, 2026-12-18, again 2026-12-19), so it stays open for someone who has one. | Can wait |
| 27 | G. Quick menu | 2 | A3, F1. G2: a key for the quick menu. | G1, G4 to G6 passed (`2ca43dd`, in Done). G2 passed its re-test (`05e35d1`, 2026-12-18, in Done). G3 (action camera) skipped with `05e35d1` (2026-12-18). G7 (names with `##`) is new, not run yet. | Can wait |
| 28 | AM. Quick menu window | 2 | A3's `Test` folder with a sub-folder, F1 (`Say` on Ctrl+F1), a key for the quick menu. AM3: AB's setting and a long macro. AM8: a waypoint to another map. AM10: many folders or session X's sample library, session M's text sizes. AM12: Advanced options on. AM14: session K's linked macro, Advanced options off. AM13: a text editor for `settings.json` with the game closed. All new (2026-12-16). | AM1 to AM3 and AM5 to AM13 passed (`05e35d1`, 2026-12-18, in Done; AM9: no key reached the game that shouldn't have; AM12 passed without its linked-macro part, kept open as **AM14**, not run yet). AM4 passed (`8f37fc8`, 2026-12-19, in Done; the first report's failure was a note box left focused). AM14 not run yet. | Can wait |
| 29 | AO. The New button | 2 | A3's `Test` folder with `Test > Inner`, `Say` and `Two`, the trash bin on, a key for **Show/hide on-screen buttons**. AO2: A2's folders 6 deep. AO5: session M's text sizes. AO6: Advanced options on, and session K's linked macro (or skip that part). All new (2026-12-16). | AO1 and AO2 passed (`05e35d1`, 2026-12-18), AO3, AO4 and AO6 (`8f37fc8`, 2026-12-19), all in Done. AO5 (text sizes and the tour) not run yet. | Can wait |
| 30 | AW. Get packs | 2 | A backup of the addon's folder first. Internet. AW8, AW18: administrator rights (they edit the Windows `hosts` file for a while). AW20: session M's text sizes, and session X's frame recorder (a local build) or Nexus' own counter. AW13, AW14: the web browser and a text editor. AW15 to AW17: version 3 of Living World Season 2 in the library (2026-12-27); AW17 also Advanced options on. AW23: a pack in the library. All new (2026-12-26); AW23 new (2026-12-28). AW24: new 2027-01-02. | AW23 and AW24 not run yet. AW1 to AW7 and AW10 to AW12 passed (`233e5e4`), AW8, AW9 and AW13 to AW20 (`cd8f408`), all 2026-12-28, AW21 and AW22 (`71e8bd9`, 2026-12-29), all in Done. Two parts of AW17 can't be run yet (no pack has them). | Can wait |
| 31 | T. Saved files: older and newer versions | 2 | A3. T3's link parts: K1 and Advanced options on (or skip them). | Done: T1 to T6 passed (`2ca43dd`). | Done |
| 32 | O. Trash bin | 2 | Nothing. | Done: O1 to O5 passed (`2ca43dd`). | Done |
| 33 | AX. Rating and sharing packs | 2 | A GitHub account and a web browser. AX1: a folder with macros that have notes, a hotkey and, for one part, a macro you imported with **Note where it came from**. AX3: a very big folder. AX5 to AX7: a pack from **Get packs**. AX8: German and the biggest Text size. No check submits a form. All new (2026-12-29). | Done: AX1 to AX8 passed (`2802f3b`, 2026-12-30). | Done |
| 34 | AI. Help menu | 3 | Nothing from other sessions: a web browser. Advanced options off, then on (AI1). AI2: the smallest and the biggest text size (session M's dropdown). AI3 to AI7 (new, 2026-12-23): your GitHub account; AI5 signed out first. | AI1 and AI2 passed (`107273f`), AI8 (`cd8f408`, 2026-12-28), all in Done. AI3 to AI7 to run (the forms in the game). | Can wait |
| 35 | H. Filters (where a macro is active) | 3 | A3, F2 (`Emote` on Ctrl+Mouse 4). H8: Advanced options on, and administrator rights (it edits the Windows `hosts` file for a while). | Not run yet | Can wait |
| 36 | AR. The library's order | 3 | A library with folders and macros out of order (`Test`, `Boss 10`, `Boss 2`, `Zeta`, `alpha`, `Émile`, `Emma`). Advanced options off, then on (AR1, AR2, AR9). AR6: backups on (or off, for the safety copy). AR7: the previous release (2026.12.17.1920) to update from, with a hand-arranged library. AR8: a fresh addon folder (W1). AR11: a chain, a scheduled macro, something in the trash bin, and the game restarted twice. All new (2026-12-17); AR11 new (2026-12-29). | AR1 passed (`11a9624`, 2026-12-24). The rest not run yet | Can wait |
| 37 | U. Duplicate, notes, and the map list after a game update | 3 | A3. U4 to U7 (moving items, new 2026-11-30; U7 2026-12-01): the `Test` folder, **Arrange the library by hand** ticked (2026-12-17); U7 also the trash bin on. | U7 to re-test (2026-12-17: library sorted A-Z by default; it passed with `757aa8a`). The rest not run yet | Can wait |
| 38 | AL. Pin to Favourites | 3 | A3's `Test` folder (`Say`, `Two`, `Whisper`, `Fill`), room for 10 favourites. AL5: ten favourites in all. AL6: the trash bin on. AL8: Advanced options on. AL9: a text editor for `macros.json` with the game closed. AL10 to AL13: AP2's chain `Meta`, `Advert` and `Rally` from session AU and a schedule chain (session AY's `Short`). All new (2026-12-15); AL10 to AL13 new (2027-01-01). | Not run yet | Can wait |
| 39 | N. The error window | 3 | A3. N4: a web browser, and a GitHub account to see the form. N5 (new; its Send log button added 2026-12-02): your Chat key noted (it's cleared and put back). N7: a macro with a `★` and a hotkey, a picture to copy; also a windowed game, the game's Interface Size and the addon's language, and Advanced options on for its last part. N7 new (2026-12-28). | N1 to N3 and N5 passed (`2ca43dd`), N6 (`71e8bd9`, 2026-12-29), in Done. N4 re-test (2026-12-23: the form in the game). N7 not run yet. | Can wait |
| 40 | I. Placeholders | 3 | A3 (`Fill`). I9: German (Q2 explains it). I6: administrator rights (it edits the Windows `hosts` file for a while). | I1 to I4 and I7 to I9 passed (`2ca43dd`), I6 after its rewrite (`6baa4ee`, 2026-12-13), all in Done. I5 to re-test (2026-12-26): downloads work differently inside. | Can wait |
| 41 | Y. The Settings window | 3 | A library with a few macros. Y4: a backup (R1, or **Back up now**). Y5, Y7: Advanced options off, then on. Y8 (new): your Chat and Squad Broadcast keys noted (they're cleared and put back), a macro linked to a text file (session K; Y10 too). Y9 (new, 2026-12-02): A3's macros (a whisper, `Two`), a squad broadcast line. | Y5 and Y7 to re-test and Y10 new (2026-12-22: the Advanced tab); Y11 new (2026-12-24: the Licences link). Y1 to Y4, Y6, Y8 and Y9 passed (`2ca43dd`, in Done). | Can wait |
| 42 | BB. Hotkeys window | 3 | A3 (`Say`, `Two`), F1 (`Say` on Ctrl+Shift+F1), two macros without a hotkey to borrow. BB2: another program with a Windows shortcut (an overlay or a voice chat), or skip that part. BB3: session M's text sizes. All new (2027-01-01). | Not run yet | Can wait |
| 43 | K. Text file links | 3 | A3, Advanced options on. K8: a text editor for `macros.json` with the game closed. | Not run yet. K8 and K9 new (2026-12-15, SEC-048 and SEC-062). | Can wait |
| 44 | S. Advanced options | 3 | K1 (`test.txt` linked to `Two`), F9 (`Say`'s cooldown). | S4 passed (`44fe326`, in Done). S1 to S3 not run yet. | Can wait |
| 45 | AS. Meta chain packs (Heart of Thorns, world bosses) | 3 | Nothing from other sessions: `heart-of-thorns.json` and `world-bosses.json` from the [macro pack library](https://marthisdil.github.io/GW2_Chat_Messages_Macro_Packs/), Advanced options off. AS4: a world boss at its time (the start times are in each chain's note; one comes every 15 minutes) and a squad (as commander, or a friend who checks what arrives). AS3 and AS4 new (2026-12-22); AS5 and AS6 (the other ten packs) new (2026-12-23). AS7: the German, French and Spanish Heart of Thorns packs, map chat only, a Western European PC (new, 2026-12-24). | AS1 to re-test (2026-12-22: the note moved to the chain). AS2 passed (`8f37fc8`). AS3 to AS7 not run yet. | Can wait |
| 46 | Z. Send log | 3 | A3, F1 (`Say` on Ctrl+F1), a macro with a whisper line (`Whisper` from A3). Z5: a macro linked to a text file (session K) and Advanced options off. All new (2026-12-02). | Z1 to Z4 and Z6 passed (`107273f`, in Done). Z5 passed (`8f37fc8`, 2026-12-19, in Done; skipped with `05e35d1`). | Done |
| 47 | Q. Languages | 4 | Nothing (Q6 to Q9 build on each other). | Q1 to Q5 and Q8 passed (`44fe326`, in Done). Q6, Q7 and Q9 not run yet. | Can wait |
| 48 | AZ. Brazilian Portuguese | 4 | Nexus' language set to Portuguese (Brazil) for AZ3, your home instance, a Western PC (Windows-1252). AZ1: a new library (a copy of the addon's folder first). AZ2: session M's text sizes; Advanced options off, then on. All new (2026-12-31). | Not run yet | Can wait |
| 49 | AA. Folder colours and Pie UI's colours | 4 | A3's `Test` folder and a second folder. AA3 and AA4: [Pie UI](https://github.com/PieOrCake/pie_ui) installed (AA2 runs without it first). Advanced options off, then on. AA5: a chain. AA6: a local build, the sample library (X7). All new (2026-12-04; AA5 and AA6 2027-01-01). | AA1 and AA2 passed (`44fe326`, in Done). AA3 and AA4 (with Pie UI) not run yet. AA5 and AA6 (new, 2027-01-01: colours of your own) not run yet. | Can wait |
| 50 | AC. Settings tabs and tooltips | 4 | Nothing. AC1: Pie UI for one point (or skip it), Advanced options off, then on. AC3: the game's Interface Size and mouse contrast changed (put back at the end). AC4: a backup and a safety copy. AC5: the biggest Text size, a short window, a backup and a pinned favourite. AC6: a macro; Advanced options off, then on. AC1 to AC4 new 2026-12-04, AC5 new 2026-12-17, AC6 new 2026-12-23. | AC1 to AC3 passed (`44fe326`, in Done). **AC4 needs a re-test** with any build from `e88c452` on (failed with `05e35d1`: "Safety copy" always on two lines; fixed 2026-12-18). The fail noted with `8f37fc8` was that same `05e35d1` mark, repeated in the later report: AC4 hasn't been run since the fix. It must also show the dates on one line on Nexus' options page (fixed 2026-12-27). AC5 and AC6 not run yet. | Can wait |
| 51 | X. Frame recorder and test checklists | 4 | A build made on your own PC (not a GitHub download), Advanced options on, A3 (`Long`), the sample library (X7). | Done: X9 (again) and X15 to X18 passed (reported 2026-12-24, build not noted). X1 to X5, X7, X8 and X10 to X14 passed; X6 passed with `b01dbfd` after failing with `53ef2ff`, `864a8bf`, `aa8bd12`, `9b2c948` and `2912e26` (the library, saves, the search, the game's cursor). To do: X19 (new, 2026-12-24: old notes in the In-game tests window). | Can wait |
| 52 | AG. Pasted characters (by hand) | 4 | Nothing from other sessions, no addon build needed: `docs/reference/paste-test.txt` open in Notepad, your home instance. AG5: a friend in a party or squad. All new (2026-12-12): for `docs/todo.md`, section 7, "Special characters the code page lacks", step 4. | AG1 to AG4 answered (2026-12-12: about 1,130 characters outside the code page show at the largest font, and all of them at the smallest too, see Done). AG5 passed (`8f37fc8`, 2026-12-19, in Done). AG6 (Alt codes in chat) needs a keyboard with a number pad: the owner's has none (2026-12-13, 2026-12-18, again 2026-12-19), so it stays open for someone who has one. | Can wait |
| 53 | M. Text size | 4 | Nothing. | Done: M1 to M5 passed (`44fe326`, 2026-12-13). | Done |
| 54 | AT. Special character window | 4 | A3's `Say` and `Two`, your home instance, not in a party. AT3: the smallest and the biggest Text size. AT5: a second addon with text in Nexus' font, or Nexus' own options. AT6: Advanced options on. All new (2026-12-23). | Done: AT1 to AT6 passed (`81c6e37`, 2026-12-24). | Done |

## How to report

For every check, write **pass**, **fail** or **skipped**, and for a fail (or anything odd):

- what you did and what happened, in your own words;
- the **exact error text**: click **Copy to clipboard** in the error window and paste it (for
  a hotkey error, the Nexus alert's text too);
- the Nexus log lines mentioning `Chat Messages` (Nexus > Log; filter by "Chat Messages");
- for anything visual, a screenshot (save it anywhere, not in `docs\images\`, which is for the
  README and wiki pictures).

Every refusal and error the checks expect ("refused", "says why", "a message") opens the
**error window**. Click **OK** to close it before the next step. Errors from a hotkey or the quick
menu also show a Nexus alert.

Checks marked **(question)** have no right answer yet: they decide how a feature will work, so
describe what you saw even if nothing went wrong. A copy-paste template is at the end.

## Before you start

1. Build Release and copy `build\Release\GW2_Chat_Messages.dll` into `<GW2>\addons\`. If you had
   an earlier build in game, back up `<GW2>\addons\GW2_Chat_Messages\` first.
2. In **Nexus > Options > Game Keybinds**, check that **Chat** matches your in-game chat key, and
   (for session E) **Squad Broadcast**. The addon uses these; it never guesses a key.
3. In **Nexus > Options > Keybinds**, set keys for **Show/hide Chat Messages library** and **Open
   Chat Messages quick menu** (any free keys, e.g. Ctrl+Shift+M and Ctrl+Shift+Q).
4. Stand somewhere quiet in the open world (PvE), near an enemy you can target with Tab, but not
   in combat.
5. On the addon's page in **Nexus > Options** (Advanced tab), tick **Advanced options** (it's off
   on a new install). Several checks use a feature behind it: they're marked *(advanced
   option)*. Sessions that need it off say so (W, V and S check it off).
6. Run A2 and A3 first, whatever else you skip: the `Test` folder and its macros are used all
   through the list.

## Priority 1: game input and sending

If these fail, the addon can't be trusted in game: it might disturb normal input, not send, or send
what you didn't ask for. The sessions with something left to run come first, then the ones that are
done.

### AK. Typing in the addon's text fields

*(new, 2026-12-12: the addon now takes the characters typed into its own text fields itself,
because released Nexus could lose one when typing fast: `docs/design.md`, "Typing in our text
fields".)* It's the one place the addon stops a game message (only WM_CHAR, only while one of
its own text fields has the keyboard), so these checks make sure every typed character arrives
and nothing goes missing in the game afterwards. Use your home instance. A typing test: type
`the quick brown fox jumps over the lazy dog 1234567890` as fast as you can.

**AK6. [P1] Ctrl+Z after a box was emptied.** In the library's search box type `stack`, press Backspace, click the **x**, click the
box again and press Ctrl+Z: the box stays empty and the game goes on (it crashed before). Then type `abc` and press Ctrl+Z: a letter goes, as
usual. Copy a text of more than 200 characters, type `abc` in the search box, press Ctrl+A, Ctrl+V and then Ctrl+Z a few times: the box stays
empty, and what you type next shows as usual. In a macro's message box paste a text of about 600 characters twice, press Ctrl+Z twice and Ctrl+Y
twice: the game goes on (the text may not come back). In **New** > **Folder** type `Fractals`, press Backspace, click **Cancel**, open it again and press Ctrl+Z: it still says `New folder`. In
the settings, tick **Wait until I've finished typing in chat**, type `12345` in the box for the seconds, click next to it, click the box again and press
Ctrl+Z: the number stays.

AK1 to AK5 passed with `44fe326` (2026-12-13): their text is in [Done](#done-passed-checks).

### AV. Scheduled macros: the boxes

All new (2026-12-24). The boxes on the screen (`docs/design.md`, "Scheduled macros"; the wiki's
Scheduled macros page). The rule to watch in every check: **nothing is ever sent without your click on
Start or Send**. If anything goes out by itself, stop and report it: that's a fail of the worst kind.
Start with **Advanced options** off; AV19 runs it on.

**Waiting time:** use short schedules. AV2 to AV9 and AV13 need 1 to 3 minutes each with **Every 1
minute** (AV22 to AV24 too); AV10 about 5 minutes; AV5 one 35 minute wait, in the background while you do other checks. A turn
over midnight or a clock change isn't needed in game: the unit tests cover them.

**Setup:** in **Scheduled**, `Advert`: one line to `/party` (or `/squad`), **Repeating**, **Every** 1
minute, nothing else ticked. `Rally`: a line to `/party` and a note, **At a set time**.

**AV1. [P1] Opening a box.** *(re-test, 2026-12-31: the boxes can be dragged into a button box now, and open beside one)* Select `Advert`: its editor's header has **Open box** (its
right-click menu has **Show a button on the screen** instead: AN14). Click it: a small box appears near the middle of the screen, a plain border, `Advert`,
"Every 1 min", **Start** and **Cancel**. **Nothing was sent.** Click **Open box** again: no second box, its border
pulses. A macro whose schedule is "not set" (copy one in from the library) has **Open box** greyed, with the reason in its
tooltip. Drag the box by its grip and by its title: it moves, and can't leave the screen.

**AV3. [P1] Clicks that must not send.** *(re-test, 2026-12-31: the boxes can be dragged into a button box now, and open beside one)* With `Advert` due:
- hold the left (then the right) mouse button on the game world, turn the camera so the pointer is over
  **Send**, and let go: nothing is sent;
- press on **Send**, move off it, let go: nothing is sent;
- put the pointer where the button will be while the box is still counting down, and click fast and
  without stopping as it turns due: a click in the first half second does nothing;
- walk, use skills and press Enter, Space and Tab with the pointer over the box: the game gets
  every key as usual, and the box does nothing.

**AV5. [P1] A turn you don't answer.** Leave `Advert` due for 3 minutes: it stays due with the newest time,
nothing is sent, and the send log has one entry `Advert`, "Missed x2" or so, counting up. Set `Rally` to a
time 2 minutes away, **Once**, open its box and don't answer (go on with other checks): 30 minutes after its time the box closes by itself, with one
**Missed** entry and nothing sent.

**AV6. [P1] A send that doesn't go out uses nothing up.** With **Stop after** 3 times on `Advert`, click
**Start** ("1/3"). When it's due ("2/3"): open the game's chat, type a letter and click **Send**: refused as for an on-screen
button (an alert), and the box is still due with "2/3". Close chat, click **Send**: sent, and
"3/3" next. After the third: "Done: 3 of 3" and **Start** again, which starts at 1/3.

**AV7. [P1] Waiting for chat.** Tick **Wait until I've finished typing in chat**. With `Advert` due and
chat open, click **Send**: the waiting box shows and the scheduled box's buttons are faded. Close chat:
it's sent, and only then the box counts down. Again, and click **Cancel** in the waiting box: nothing is
sent and the box is still due. Once more, and with chat still open use **Cancel all...** (AV14): the waiting box
goes too, and nothing is sent when chat closes.

**AV8. [P1] Hours.** Set `Advert` to **Only between**, from 2 minutes from now for an hour, **Every day**. Open its box:
"Starts ..." with a greyed **Start**. When the hours begin: it pulses and **Start** can be clicked;
nothing is sent. Click **Start**: sent, then turns come on whole minutes. Set the hours to have ended an hour ago: "tomorrow".

**AV9. [P1] A set time.** `Rally` 2 minutes from now, **Every day**: its box says "At ..." with a greyed
**Send**. At the time: gold, **Send**; click it: sent, and the box says "tomorrow".

**AV10. [P1] Restart.** `Advert` with the hours of AV8 and started, `Rally` waiting, and a third macro due
or waiting without hours. Close the game and start it again: the three boxes are where they were;
`Advert` goes on counting (no **Start** needed), the one without hours is back at **Start**, and **nothing is
sent** at the start, on the character select or after a map change. A **Once** whose time passed while the game was closed is
gone, with one **Missed** entry.

**AV18. [P1] On-screen buttons and chains as before.** A button and a chain window still drag by the grip, lock,
send on a click and don't send after a camera drag that ends over them (AN and AQ in short: their
window code is now shared with the boxes).

**AV11. [P3] The right-click menu and hiding.** Right-click a box: **Hide until due**, **Lock**, **Open in the library**.
**Lock**: the grip is gone and it can't be dragged; **Unlock**. **Hide until due** on a started `Advert`: it
goes, comes back gold when it's due, and goes again after **Send**. While it's hidden, **Open box**
shows it. **Show/hide on-screen buttons** (its key): all boxes go with the buttons; wait past a turn, show
them again: it's due, and nothing was sent. During a loading screen no box shows.

**AV13. [P3] Not set for this map.** Give `Advert` a filter for a mode you're not in. Its box says **Not
set for this map** in yellow, with **Force Start**, then **Force Send**: both send here, once each. **Send now** in the library works as before. Clear the filter: the box
says **Start** or **Send** again.

**AV14. [P3] Cancel and Cancel all.** **Cancel** on a box: it's gone at once, with one **Cancelled** entry in the send log. With
two boxes open, right-click **Scheduled** in the library > **Cancel all...**: it asks, **Cancel** keeps
them, and the other button closes both. With none open it's greyed.

**AV15. [P3] Changing the macro.** With `Advert` started: change its name, its line and its note: the box
and its tooltip follow, and it goes on counting. Change its schedule: the box is back at **Start** with the new times, and the log
says **Cancelled**. Delete it: the box closes; **Restore**: no box. Move `Rally` out of Scheduled with its box
open: the box closes, and nothing is sent.

**AV17. [P3] The send log.** After the checks above: **Scheduled box, Start** and **Scheduled box** as the
source of what you sent, and **Skipped**, **Missed** and **Cancelled** entries with the time they were due.

**AV19. [P3] Advanced options on.** Tick **Advanced options**: AV1 and AV2 work the same. Link `Advert` to a text file
(session K) with its box open and untick the box: a click is refused with the reason, and the turn isn't used
up. Tick it again and unlink it.

**AV21. [P3] Frame rate.** Three open boxes over the game, one due: no stutter each second, and the frame
rate is the same as with the boxes closed.

**AV22. [P3] A macro's own sound.** `Advert`'s **Schedule** section has **Play a sound when it's due**, "as in General", with
**Default (Chimes)**. General unticked: tick it on `Advert` and pick **Tada**: it's **Tada** when it's due, and `Rally` is silent.
Untick `Advert` while its **Play** plays **Alarm**: it's silent at once.
General ticked and `Advert` unticked: `Advert` is silent (its list is faded), and `Rally` plays **Chimes**. **Use General's**: "as in General" again. Change
`Advert`'s sound while its box counts down: **the box goes on counting**, and nothing is sent.

**AV23. [P3] Two at once.** `Advert` and `Rally` with different sounds, due in the same minute: one sound, not both. With **Alarm** on the
first and the second due a few seconds later: the second one takes its place.

**AV24. [P3] The volume.** Drag **Volume** to 30% and click **Play**: quieter. At 0: **Play** is faded ("The volume is 0."), and a due box pulses
without a sound. Set it back. The game's own volume sliders change nothing; the game's volume in Windows' volume mixer does.

**AV25. [P3] Kept and shared.** Restart the game: General's sound and volume and `Advert`'s **Tada** are as you left them. Export `Advert`
and import it: the preview says "sound: Tada" beside its schedule, and the new macro has it. Then a missing one: with the game closed, change `"tada"` to `"file:horn.wav"` in
that export (Notepad) and import it: the preview says "horn.wav, not on this PC" in yellow, the macro shows "horn.wav (not found)" in yellow
with the reason on hover, and **Play** plays Windows' default sound. (Have no `horn.wav` in the `sounds` folder yet.)

**AV31. [P3] A closed box comes back where it was.** *(new, 2026-12-29)* Open `Advert`'s box, drag it to a corner and click **Cancel**. **Open
box** again: it's in that corner, at **Start**, and nothing was sent. Cancel it, restart the game and open it: the same corner. `Rally`'s
box, never dragged, still opens near the middle.

**AV20. [P4] Looks.** Boxes in all states (Ready, waiting, due, not set for this map, done, a long name) at the smallest and the biggest
text size, in German and French, with a 24-hour clock, and with Pie UI's colours if you have it: every text
and button fits, **Send** is easy to read on gold, and the box doesn't jump sideways when its state changes.

**AV28. [P4] A file that goes and comes back.** *(new, 2026-12-27)* With `horn.wav` picked, rename the file to `horn2.wav` and open the list: "horn.wav (not found)" in yellow, and
**Play** plays Windows' default sound. Rename it to `HORN.WAV` and open the list: found again, the row is marked, and **Play** plays it.

**AV29. [P4] Many files.** *(new, 2026-12-27)* Copy `horn.wav` until the folder has more than 200 files (select all, copy, paste). Opening the list and
scrolling it costs no stutter, it ends with "Only the first 200 files are listed.", and with one from the middle picked it opens at that one. Click
**Play** right after opening it: no wait you can notice. Then disable the addon in Nexus while the list is open: the game doesn't hang. Delete the copies.

### AY. Schedule chains

All new (2026-12-29). Schedule chains (`docs/design.md`, "Schedule chains"): one event made of stages, each with a message, a
timer and a count. They're in a **Schedule Chains** folder inside **Scheduled**, and one box on the screen follows the whole event (the
wiki's Schedule chains page).
**Nothing is ever sent without your click on Start or Send**: if anything is, that's a fail of the worst kind.
Start with **Advanced options** off.

**Setup for the box:** in **Schedule Chains**, `Short`: no start time (**When I click Start**), stages `One`, `Two` and `Three`, each every 1 minute, 2 times,
each with a line to `/party` (or `/squad`) that says its own name. The whole event takes 5 minutes.

**AY14. [P3] Edits, the log and the menus.** *(new, 2026-12-29)* With `Short` started, at stage `One`: change `Two`'s text and timer, add a stage and delete `Three`: the box goes on, and the
new text is what `Two` sends. Change `One`'s timer: the box is back at **Start**, and the log says **Cancelled**. Delete the chain: the box closes; **Restore**: no box. The send log
names the stages ("Short: One") with **Scheduled box, Start** and **Scheduled box**. **Send now** on a stage changes nothing in the box. The quick menu's **Scheduled** has a **Schedule Chains** folder: a click opens the
box and sends nothing. Its search finds `Short`, and Enter does nothing there. **New** > **Button** lists it: a pick opens the box. **Cancel all...** on **Scheduled** closes it with the others.

**AY17. [P3] What each stage sends.** *(new, 2026-12-30)* Right-click `Short`'s box > **Go to stage**, and point at each stage without clicking: beside the menu its name, its
times and its own line in its channel's colour. It never covers the stages below, and moving down the list changes it at once. Nothing is sent and the box stays as it was. Drag the box to the
right edge of the screen, then to the bottom: the whole message is on the screen. Give `Two` a note and three more lines, and tick **Same message as the stage before** on `Three`: `Two` shows
all of it, and `Three` shows `Two`'s message. The box's own tooltip ends with "Right-click for more, and to see each stage's message."; the box of `Advert` still says "Right-click for more.". Then click
`Three` in the menu: the box is due at `Three`, and nothing is sent until you click **Send**.

### AN. On-screen buttons

All new (2026-12-16). A macro or a folder can have a small button on the screen: a macro's
button sends it, a folder's opens a window beside it with what's inside (`docs/design.md`,
"On-screen buttons"). Every check but AN11 passed (AN13 and AN14 with `71e8bd9`, the rest with `233e5e4`): their text is in
[Done](#done-passed-checks). AN11 needs A3's `Test`
folder (with `Test > Inner` and a macro in it, as for AM), `Say`, `Two` and a long macro, and a
key for **Show/hide on-screen buttons** in Nexus > Options > Keybinds (no key by default).

**AN11. [P3] Advanced options on, and a blocked macro.** Tick **Advanced options**: AN1 to AN3 and
AN6 look and work the same (the buttons aren't behind the box). With a macro linked to a text
file (session K), show its button, then untick **Advanced options**: the button is greyed, the
tooltip says why, and a click sends nothing; in a folder window the macro is greyed with
"(advanced option)".

### BA. Button boxes

All new (2026-12-31). A small window on the screen that holds macros, folders, chains, scheduled macros and schedule chains as coloured squares
(`docs/design.md`, "Button boxes"; the wiki's Button boxes page). The rule to watch in every check: **nothing is ever sent
unless you click a macro's square** (or a button in a window that a square opened). If anything goes out by itself or after a
drag, stop and report it: that's a fail of the worst kind. Start with **Advanced options** off.

**Setup:** on-screen buttons for `Say`, `Two`, the folder `Test` and the chain `Meta`. **New** > **Button box...**, name it
`WvW`, **Create**. Drag `Say`, `Test` and `Meta` into it by their grips, and add `Two` with a right-click on the box >
**Add...**. Make a second box, `Raids`, and leave it empty. For BA14 to BA18: `Advert` from session AU, every 1 minute. Open its
box and drag it into `WvW` by its title.

**BA1. [P1] A click on each kind of square.** Stand where people can hear you, with chat closed. Click `Say`'s square: its line is sent
once. Click `Test`'s square: the list of what's in it opens beside the box, and nothing is sent. Click a macro in the list: it's
sent once and the list closes. Click `Meta`'s square: its window opens beside the box, and nothing is sent. Click its main button:
one step is sent, and the window stays open. Click `Meta`'s square again: the window goes. Only the squares of `Test` and `Meta`
have a small mark in the corner. After each click your movement keys work at once, and the camera turns as usual.

**BA2. [P1] Camera drags.** Hold the **right** mouse button in the game world, turn the camera and let go with the pointer over a
square: nothing is sent, nothing opens and no menu appears. The same with the **left** button. The same over a square of a chain
or folder, and over the name of the box. Then press on `Say`'s square, move off the box and let go over the game world with the box **locked**:
nothing is sent, and the camera doesn't turn by itself afterwards.

**BA3. [P1] Dragging never sends.** Drag `Say`'s square a little and back, and let go on the square itself: nothing is sent. Drag it
to another place in the box (a line shows where it goes), onto `Raids`, and from `Raids` to an empty spot on the screen, where it becomes a
normal button. Drag that button back into `WvW`. Then move `WvW` to the top left corner of the screen, change the order of two squares there, and drag a
button into it: both work as before. Drag `Test`'s and `Meta`'s squares too: no list or window opens. Nothing is
sent in any of these, and at the end each click works as in BA1.

**BA4. [P1] Everything is hidden during a drag.** Hold `Say`'s square in the air and press your key for **Show/hide on-screen
buttons**: the boxes go. Let go, press the key again: the square is where it was, and nothing was sent. Do the same while a map
loads: click a waypoint, close the map, pick the square up before the loading screen starts and keep holding it until the new map is there, then let go. The
square is where it was, nothing was sent, and the mouse and the camera work as usual.

**BA14. [P1] A schedule from its square.** `Advert`'s square counts down or has its own colour. Click it: its box opens beside the
button box, and nothing is sent. Click **Start**: the line is in chat once, the box goes, and the square counts down. Wait: when
it's due the square turns gold, and the box opens by itself with **Send**. Wait 10 more seconds: nothing is sent. Click **Send**: sent once,
and the box goes. The next time click **Skip**: nothing is sent, and the box goes. Then click the square and **Cancel** in the box: the
box goes, the square stays, dimmed with a bright mark, and it never turns gold again until you click it.

**BA15. [P1] The box opens under your mouse.** Note where `Advert`'s box opens beside the button box. Before it's due, put the pointer
where its **Send** will be and click fast without stopping as it turns due: a click in the first half second does nothing. The next
time hold the right mouse button there and turn the camera while it's due: the camera goes on turning, and letting go sends
nothing. The same with the left button. Walk and use skills as the box opens: the game gets every key.

**BA16. [P1] A send that's refused, and a box that's tucked away.** With `Advert` due, open the game's chat, type a letter and click
**Send**: refused, the box stays open and the square stays gold. Close chat. Click the gold square: the box goes, nothing is sent,
and the square stays gold. Click it again: the box is back. Tuck it away once more and wait: it opens by itself for the next message.
Click **Send**: sent once.

**BA17. [P2] In, out, hidden and removed with the schedule on.** With `Advert` started: drag its square off the box. Its own box is there
with a grip, and goes on counting. Drag it back in by its title: the square counts on, and nothing was sent. **Hide this button
box**: `Advert`'s box is on the screen by itself and goes on counting. Show the button box again: the box is beside it. Right-click
the square > **Remove from the box**: the box is on the screen by itself. Put it back with **Add...**, remove the button box with **Take them
off the screen**: `Advert`'s box is still there and on. Make a button box at the bottom of the screen with `Advert`, `Rally` (click its
square, so it's on) and `Say`, and remove it with **Turn them into buttons**: both boxes and the button are on the screen, none on top of
another. In the send log, none of this has an entry. Only **Cancel** turns it off.

**BA5. [P3] Windows beside a box.** Open `Meta`'s and another chain's window from their squares: they're below each other beside the
box. Drag the box by its name: they move with it. Drag it to the right edge of the screen and let go: they change to its
left side. Hide the box (right-click > **Hide this button box**): its windows go too. Bring it back with **New** > **Button box...** >
**Shown**. With `Meta` also shown as a normal window, a click on its square opens no second one: the normal one's border
shines. Open `Test`'s list and use a waypoint to another map: the list is closed there.

**BA6. [P3] Look, names and locks.** Right-click a square > **Change look...**: pick a colour, type three letters, click a symbol in the list, pick
**White** and **Black** at **Symbol colour**, then **Default look**. Each shows on the square at once. The symbol empties the letters box,
and the window stays open. In the letters box
and the symbols' search box, your movement keys type letters and don't move your character, and the mouse wheel over the list
scrolls it and doesn't zoom the camera. In the letters box, type `abc` there, press Backspace, click **Default look**, click the letters box again and press Ctrl+Z: nothing happens (this
crashed the game before a fix). Right-click the box > **Look...**: change the number next to each other, the size, and untick the name. **Lock** it: the
grip goes, squares can't be dragged, and clicks still work. **Rename...** it, open **Rename...** again and press Ctrl+Z in the name: no crash.

**BA7. [P3] Moving, deleting and removing.** In the library, move `Two` into a chain: the question says its squares in
button boxes are removed, and after **Move** the square is gone. Delete a macro that has a square: the square turns grey, says why, and a click
sends nothing. Restore it: the square works again. Move a scheduled macro that has a square out of **Scheduled**: the question says its
squares are removed too, and after **Move** the square is gone. Right-click a square > **Take out of the box**: it's a normal button beside
the box. Remove a box with **Turn them into buttons**, and another with **Take them off the screen**. No macro is lost.

**BA8. [P3] After a restart.** With two boxes set up, moved, one of them locked, close the game and start it again: both are where
they were, with the same squares, colours and letters. No chain window is open beside them, and nothing is sent.

**BA18. [P3] Two button boxes, and a restart.** Add `Advert` to `Raids` too (**Add...**). When it's due, both squares are gold and one box
opens. Send it: both count down. Click the square in `Raids`: the box opens there. Click the one in `WvW` while it's open there: the open
box's border shines, and no second one opens. Close the game with `Advert` on and start it again: the square is there, nothing is sent, and
nothing opens that isn't due.

**BA19. [P3] A schedule chain.** Add session AY's `Short` to a button box. Right-click its square: **Go to stage** is grey while it's off.
Click the square and **Start**: one message is sent. Right-click the square > **Go to stage**, and point at a stage: its message shows. Click
it: the box opens with that stage, and nothing is sent until you click **Send**. At the end of each stage the square goes on with the next.

**BA9. [P3] Advanced options on.** Tick **Advanced options**: BA1 and BA3 work the same. With a macro linked to a text file
(session K), add its square, then untick **Advanced options**: the square is grey, the tooltip says why, and a click sends
nothing.

**BA11. [P3] Find and pick a symbol.** In **Change look...**, type `sword` in the search box: only symbols with that name are left,
under their groups' headings. Point at one: its name shows, and the square at the top of the window shows it. Move away without a click: the
square is as before. Click one: it's on the square in the box too. Press Ctrl+Z a few times in the search box, pick another symbol, click
the letters box and press Ctrl+Z there: no crash, and the symbol stays. Empty the search box, fold **Calls** and unfold **Other**. Type
a letter: it takes the symbol's place. Click the square in the box: it does what it did before. Point at **Icons from
game-icons.net**: it names the artists, and a click opens the site in your web browser.

**BA12. [P3] Symbols after a restart.** Give a macro's, a folder's and a chain's square a symbol each, with one from **Shapes, arrows and
numbers** among them. Close the game and start it again: the squares have their symbols, and the small marks of the folder and the
chain can be seen next to them. In **Change look...**, **Recent** has the ones you picked, the newest first, and the groups are
folded as you left them.

**BA20. [P3] Messages and announcements, and the symbol colour.** In **Change look...**, **Messages and announcements** is under
**Calls**, with four small headings: every picture is clear, none is an empty box. Pick one for a macro's square, and **White** at **Symbol
colour**: the symbol in the box is white at once. Do the same with **Black** for a folder's square: its corner mark is black too. With BA14's
`Advert` on **White**: the countdown is white, and when it's due the symbol on the gold square is black. Close the game and start it again: the
colours are as you left them.

**BA21. [P3] Any colour on a square.** *(new, 2027-01-01)* Put `Test` in two button boxes. In one, right-click its square > **Change look...**, and click the
colour wheel at the end of **Colour:**. Drag on the ring: the square changes at once, and the one in the other box doesn't. Click **Cancel**: the
old colour is back. Pick one again and click **OK**. Click the wheel at the end of **Symbol colour:** and pick another: the letters and the corner mark have it. Click
outside both windows: both close, and the colours stay. Give BA14's `Advert` a symbol colour of your own too: its countdown has it, and when it's due
the symbol on the gold square is black. Restart the game: the colours are as you left them. **Default look** puts everything back. Nothing is sent.

**BA10. [P4] Text sizes and a smaller screen.** At the smallest and the biggest text size: letters stay inside their squares, and
**Look...**, **Change look...** and the right-click menus aren't cut off. Give a box ten squares next to each other at the
biggest size, and put it at the right edge. Change the game to a window and make it small: the whole box is still on the screen. Back at full
size it's where it was, with ten next to each other.

**BA13. [P4] The text size changes while the list is open.** With **Change look...** open, change the addon's **Text size** on its options
page, then Nexus' own font or font size. The squares may show letters for a moment. Then the symbols are back, sharp, in the list and on
the squares, and nothing crashes. At the biggest text size, **Default look** and **Close** are still on the screen.

### AQ. Chained macros: sending

All new (2026-12-16). The sending side of chained macros (`docs/design.md`, "Chained macros",
"Sending"): a chain's current step, its on-screen window with **Prev**, **Next** and **Start
over**, the quick menu's Chains entry, **New** > **Chained macro** and the example chain. It's in
tier 1 with AN (on-screen buttons) and AV: every send goes through the normal send path, and
only a click sends. Every check but AQ12 and AQ20 passed (`233e5e4`): their text is in
[Done](#done-passed-checks). Needs AP2's chain `Meta` with four macros, `Step 1` to `Step 4`, each one Say line
with its own text (`Step 1` ...), the first line of `Step 3` a **Say** and its map filter set to
another map (AP7's way), the trash bin on, a key for **Show/hide on-screen buttons** and one for
**Open Chat Messages quick menu**, and a spare character's chat to read the lines (they go to
Say).

**AQ20. [P1] Keys for Prev and Next.** *(new, 2026-12-17)* In Nexus > Options > Keybinds, this addon's
list has **Chained macros: previous step** and **Chained macros: next step**, next to each other,
with no key. Set free keys for both (e.g. Ctrl+Shift+F3 and Ctrl+Shift+F4). With only `Meta`'s
window shown, on `1/4`: press the next-step key: `2/4`, nothing is sent (no line in Say, nothing
in the send log); again to `4/4`; once more: it stays `4/4`. The previous-step key goes back to
`3/4`; on `1/4` it does nothing. The library's "(current step)" mark follows. Tick a second chain's
box (it's the one the keys move now, since you just turned it on): both names show, the second
one's name is underlined in light blue, and hovering its title says "The Prev and Next keybinds
move this chain."; press next-step: only the second chain moves. Click **Next >** on `Meta`'s
window: the underline moves to `Meta`, and the keys now move `Meta`. Drag the second window by its
grip: the keys move it. Hide `Meta`'s window (right-click > **Hide this button**): the keys move
the second one, and with one window left nothing is underlined. Press your **Show/hide on-screen
buttons** key to hide them all: the step keys do nothing; show them again. Restart the game with
two chain windows shown and press next-step before clicking either: neither moves; click one,
then it does. Open the game's chat and type a message, pressing the step keys in it: the chain
doesn't move (whatever the keys type in the message is Nexus' and the game's business).
Set the keys back to none afterwards if you like.

**AQ12. [P1] The quick menu's Chains row.** *(re-test, 2026-12-28: the row is only there where one of your chains
is active)* First stand on a map that one of your chains is set for, or use `Meta`, whose other steps are active
everywhere: with no chain active where you are, there's no **Chains** row. Open the quick menu with its key: after the folders a light
blue **Chains** row; click it: it opens in place with `Trains` (a folder of chains, opens in
place) and the chain row `Meta: 3/4 Step 3` in `Step 3`'s channel colour. Hover it: the chain
tooltip with the line, the titles with "(you are here)" and "Click to send this step. It doesn't
move the chain: use its on-screen window's Next." Click it: the line goes to Say, the menu
closes, the step is still `3/4`. Do the same from the chat bubble's right-click menu: **Chains** is a
sub-menu, and a click sends and closes it. With the current step set for another map (AQ8) but
`Step 2` still active: the row is faded and a click does nothing. With every macro of `Meta` set
for another map: `Meta` is gone from the menu, and with nothing else in Chains so is the **Chains**
row. Right-click its row: **Pin to Favourites** (AL10), and nothing is sent. There
is no **Prev** or **Next** in the menu.

### E. Commander

E2 to E7 are new (2027-01-01): broadcasts to one subgroup, and broadcasting as a lieutenant (`docs/design.md`, "Broadcast
targets"). Only the game can show who gets one. E1 passed (`9b2c948`): its text is in [Done](#done-passed-checks). It's the same with
**Advanced options** off and on. Make a macro `Cast` in `Test` with one Squad line, **Broadcast** ticked, `test {time}`.

**E2. [P1] Each subgroup, as commander.** *(new, 2027-01-01)* Alone in a squad with your tag up. Send `Cast` with **Whole squad**: a
broadcast, as before. Click **Preview** too. Put yourself in subgroup 2 and pick **Subgroup 2**: the message starts with `/2 `, and sending it
shows "Incoming Broadcast" and the message without the `/2`. Say what chat shows in front of it, and whether Preview has the same.
Do 9, 10 and 15 as well, and the other numbers up to 15 if you have the time. With **Subgroup 3** picked while you're in 2: say whether you see
anything. Drop the tag: `Cast` goes to squad chat without the number.

**E4. [P1] As a lieutenant.** *(new, 2027-01-01)* In a squad where someone else has the tag and made you a lieutenant. Send `Cast`: an ordinary
squad message, without a number in front. In the settings' **General** tab tick **I'm a lieutenant: broadcast too**, and send it again with **Whole
squad** and with your own subgroup: both are broadcasts. **Check now** under Check my setup lists "Broadcast as a lieutenant: on". Untick it: a
squad message again. Tick it, close the game and start it: it's unticked.

**E6. [P1] A pasted line to a subgroup.** *(new, 2027-01-01)* As commander, change `Cast`'s message to `★ stack here ★` and pick your own subgroup. The
red line under it says it will be pasted, not that it can't start with `/`. Copy a word in Notepad and send `Cast`: the whole message is
broadcast with both stars, without the number, and Ctrl+V in Notepad still gives your word. Do it once with **Whole squad**.

**E3. [P1] Who gets it.** *(new, 2027-01-01)* In a squad with other players in at least two subgroups. Broadcast to one you're not in, then
to your own, then to the whole squad. Ask in each subgroup who saw what: only the picked one may get it. Say whether you see your own
broadcast to another subgroup.

**E5. [P1] The setting without being a lieutenant.** *(new, 2027-01-01)* As a plain member of a squad, with your chat on **Say** and nobody near. Tick **I'm a
lieutenant: broadcast too** and send `Cast`. Most likely nothing opens: after a moment the error window says chat didn't open and to untick the
setting. If it's sent anyway, say in which channel the message shows: that's a fault to report. Do it with chat on **Map** only if it went
nowhere the first time. Untick the setting.

**E7. [P3] The dropdown.** *(new, 2027-01-01)* No squad needed. In `Cast`, pick **Subgroup 12**: `/12 ` is at the start of the message. Change it to `/4 ` by hand:
the dropdown says **Subgroup 4**. Type `/16 ` or `/04 `: it says **Whole squad**. With a subgroup picked, untick **Broadcast**: the number is gone
from the message. Tick it, pick a subgroup, and change the channel to **Say**: gone too. Empty the message with a subgroup picked: "Empty
message." With a line over 199 characters, **Split into two lines** puts the same number on both. Write `/{random 1 5} go`: it isn't sent, and the
error says a placeholder would pick the subgroup.

### L. Final checks

L1 to L3 and L5 passed (L1 and L3 with `2ca43dd`, L2 again with `cd8f408`, L5 with `71e8bd9`): their text is in
[Done](#done-passed-checks). L1 is still
worth a quick look at the end of any play session with a new build: game input works as
normal and no key feels stuck.

### AE. Characters the game shows

*(owner, 2026-12-10: the highest priority, run it first.)* Which characters of your PC's code
page the game's chat shows. The addon can type every one of them (SEC-045); this finds the ones
the game's font shows as a box, a blank or another character, at the smallest and the largest
chat font size. The results fill in `docs/reference/gw2-chat-characters.md`, the wiki's chart
(Editing macros, "Special characters") and the special character picker's list. The test set,
`docs/reference/charset-test-1252.json`, has every printable Windows-1252 character above
ASCII (121), ten to a line, each line starting with an id (`S1:` to `S5:` signs, `C1:` to `C4:`
capitals, `L1:` to `L4:` small letters), in four Say macros. Advanced options can be off or on.
Everything is sent in **Say** in your home instance, so nobody else sees it.

Every AE check passed (AE1 to AE3 with `a8017f3`, AE4 and AE5 with `625d6dc`): their text is in
[Done](#done-passed-checks).

### AF. Character lab (local builds only)

Done (`625d6dc`, 2026-12-11): the experiments for `docs/todo.md`, "Special characters the code
page lacks", step 2. No message put ★ in the chat box (E1a and E1b nothing, E1c `?`) and none of
the four ways to paste without `SendInput` pasted anything, so AF4 to AF6 (they need a way that
works) weren't needed. Results in [Done](#done-passed-checks); the decision is in `docs/todo.md`.

### AH. Character lab: Ctrl+V with SendInput (local builds only)

Done (`643d72d`, 2026-12-12): the lab tries for `docs/todo.md`, "Special characters the code page
lacks", step 4's B. A real Ctrl+V through `SendInput` pastes, but only when Ctrl stays down past
the game's next frame: E6a (one call, Ctrl down 1 to 2 ms) pasted nothing, E6b (Ctrl up after two
frames, 33 ms) and E6c (50 ms) pasted. The game reads the clipboard during the Ctrl+V itself, a
pasted line break becomes a space (nothing is sent), and a paste stops at 199 characters, like
typing. Results in [Done](#done-passed-checks); what they mean for step 5 is in `docs/todo.md`.

### AJ. Pasted lines

*(new, 2026-12-12: the paste path, `docs/todo.md`, section 7, "Special characters the code page lacks",
step 5's B.)* A message with characters your code page lacks, all on the allow-list, is pasted
with a Ctrl+V the addon presses through Windows: the one place it does. These checks make sure
it never disturbs your keys or loses your clipboard. Everything goes to **Say** in your home
instance. Make a macro `Paste` (Say) with the line `★ paste test ♥ →`. Before each send, copy
`my own text` in Notepad, unless the check says otherwise; after it, press Ctrl+V in Notepad to
see what's on the clipboard. **Send `Paste` itself:** a macro without `★` or another such character is
typed, never looks at the clipboard, and is sent whatever is on it.

Every AJ check passed (AJ1, AJ4, AJ7, AJ10 and AJ11 with `107273f`, AJ3 and AJ8 with
`a5a22d0`, AJ9 and AJ12 with `6baa4ee`, 2026-12-13; AJ2, AJ5 and AJ6 again, and AJ13
to AJ16, with `11a9624`, 2026-12-24; one step of AJ15 skipped): their text is in
[Done](#done-passed-checks).

### A. Loading and the library

Every A check passed (A1 and A1b with `fe94522`, A3 to A6 with `95b3a16`, A7 with `24b8ded`, A2's re-test with
`05e35d1`, A8 with `233e5e4`): their text is in [Done](#done-passed-checks). A2 and A3 make the `Test` folder and
macros the other sessions use.

### B. Sending: does the game take our keys?

Every B check passed (B4 after the leftover-text fix in PR #142; B2 again and B6 after the code
page fix, SEC-045; B3b again and B7 with `81c6e37`): their text is in [Done](#done-passed-checks).

### C. Whispers and Tab

*C1, C2 and C3 are done (see [Done](#done-passed-checks)).*

### D. Refusals and recovery

Every D check passed (D2 to D6 with `757aa8a`): their text is in [Done](#done-passed-checks).

### F. Hotkeys

Every F check passed (F2 to F9 with `bd31bfc`; F1, with Ctrl+Shift+F1, and F10 to F15 with
`dd81092`): their text is in [Done](#done-passed-checks). `Say` is on Ctrl+Shift+F1.

### AB. Waiting for chat

Every AB check passed (`dd81092`): their text is in [Done](#done-passed-checks).

### P. Search box

Every P check passed (P7 and P10 again with `233e5e4`, the rest with `2ca43dd`): their text is in
[Done](#done-passed-checks).

### AD. Send one line at random

Every AD check passed (`9b2c948`): their text is in [Done](#done-passed-checks).

## Priority 2: your macros' safety, and what every player sees

Losing or damaging macros (saving, packs, imports, backups), and the screens every player meets: the
first run, the editor and the quick menu.

### AU. Scheduled macros: the library

All new (2026-12-24). The library side of scheduled macros (`docs/design.md`, "Scheduled macros"): a
**Scheduled** node between **Chains** and the Trash bin, and a **Schedule** section in the editor.
The boxes on the screen, the quick menu's Scheduled row and the sound are in session AV: leave the boxes
closed here. **Nothing is ever sent by itself**: if anything is, that's a fail of the worst kind.
Start with **Advanced options** off; AU17 runs it on.

**AU1. [P2] A backup first.** With the game closed, copy the whole
`<GW2>\addons\GW2_Chat_Messages` folder somewhere safe (or, in the game, gear > Backups > **Back up
now**). Do this before anything else: as soon as something is in **Scheduled**, the release before
scheduled macros (2026.12.24.1435) opens this library **read-only**. AU13 says how to go back.

**AU2. [P3] The Scheduled node.** Under **Chains**, just above **Trash bin**: **Scheduled (0)** in light
green. Hover it: a tooltip says what it is. Click it: the details pane explains scheduled macros,
says "Contains 0 scheduled macro(s) and 0 schedule chain(s)" and has **New scheduled macro**, **New schedule chain** and **New folder**, but no
Rename or Delete. The only thing in it is **Schedule Chains (0)** (session AY). It can't be dragged. Right-click it: **New scheduled macro**, **New folder**,
**Expand all inside**, **Collapse all inside** and a greyed **Cancel all...** only (and **Sort contents
A-Z** with **Arrange the library by hand** ticked).

**AU3. [P3] Making them.** **New** > **Scheduled macro** with nothing selected: the pop-up says "New
scheduled macro title:"; name it `Advert`: it's in **Scheduled**, which is now **Scheduled (1)**, open,
and its row ends with "every 15 min" in grey. Make a folder `Guild` in **Scheduled**, select it, and
**New** > **Scheduled macro** `Rally`: it's inside `Guild`. With `Guild` selected **New** > **Macro**
and **New** > **Folder** go into it too, and the grey "New items go into:" line says `Guild`
(`Scheduled` with the node selected). Right-click the empty space under the tree > **New scheduled
macro**: at the top of **Scheduled**. A second `Advert` there is refused. Give each a line to
`/party`; delete the extra ones.

**AU6. [P1] Moving in and out.** Drag `Say` (hotkey, favourite, on-screen button) onto **Scheduled**: a
pop-up "Move it to Scheduled?" lists what it loses (its hotkey Ctrl+F1 and its
on-screen button; it stays a favourite). **Cancel**: nothing changes. Drag it again, **Move**: it's in **Scheduled** with
"every 15 min", no hotkey, still a `*`, its on-screen button is gone, and **Ctrl+F1 in the game sends
nothing**. Drag it back to `Test`: a pop-up "Move it out of Scheduled?" says its schedule is removed.
**Move**: no schedule in its row, and no hotkey (give it Ctrl+F1 and its button again).
Then the same with the right-click menu: **Move to Scheduled...** opens a window with **Scheduled**
already picked and the same loss lines above **Move**, with no second question. **Move to...** on a
scheduled macro lists the library and **Scheduled**. **Move to chain...** on `Rally` says its schedule
goes; **Cancel**.

**AU10. [P1] Sending and preview.** **Send now** on `Rally` sends its line and **Preview** shows it, as for
any macro; its schedule doesn't change. The quick menu's **Recently sent** doesn't list it. Move AD's macro with **Send one line at random** into
**Scheduled**: it keeps the box, and one line goes each time. Leave the game running for 20 minutes
with `Advert` on every 15 minutes and its box closed: **nothing is sent and nothing opens**.

**AU4. [P3] A repeating schedule.** Select `Rally`. The first section, above its lines, is **Schedule:
every 15 minutes**. **Repeating** is picked. Then:
- type 20 in **Every**: the header, the line in words and the row in the tree follow at once;
- pick **hours**: it becomes 1; type 30: it stops at 24; pick **minutes** and set 15 again;
- tick **Only between**: two times and **Days** show. Type `7:30 pm` and `10 pm`, pick **Chosen
  days** and leave only Mon and Thu ticked: the line says "Mon, Thu, 7:30 pm to 10:00 pm: every 15
  minutes" and "Your local time."; the last ticked day can't be unticked;
- tick **Stop after** and type 5: "At most 5 times." is added; 0 becomes 1, 200 becomes 99;
- the grey line says **Start** sends the first message and nothing is sent by itself;
- fold the section, select `Advert` and come back: it's still folded, and the header still says
  the schedule. Open it again.

**AU5. [P3] A set time, and wrong times.** On `Advert` pick **At a set time**: a time and **Days** show.
Type `19:15`, then click elsewhere: it's shown as Windows shows times (`7:15 pm` or `19:15`). Try
`7pm`, `1930` and `19.30`: taken. Type `7:75 pm`, then `abc`, then empty the box: the text is red,
and a red line says it isn't a time and which time stays. Click elsewhere: it's still red. Select
`Rally` and come back: the last good time is there. On `Rally`, make both times of **Only between**
the same: red, "The two times can't be the same."; change the other one, and both are used. Pick **Repeating** on `Advert` and then **At a set
time** again: its time is still there.

**AU15. [P2] Export, import and share codes.** **Export some...**: a **Scheduled** heading with `Guild` and
`Advert`; tick only `Guild`, save it, and import that file: the preview has a **Scheduled** heading,
each macro with its schedule and "your local time" where it has times. Import it: `Guild (2)` is in
**Scheduled**, whatever folder was picked; a taken name's list has no **Merge**. **Undo import**.
Right-click `Rally` > **Export** > **Copy share code**, then **Import...** > **Paste from clipboard**: the
same. Open the exported file in Notepad, change `"every"` in one schedule to `"every_moon"`, and
import it: the macro comes in, its **Schedule** section says in yellow that this version doesn't know
that kind. Change it to `"every_min": 0` with the kind `"every"` instead: a warning, and the macro
comes in "not set". Undo both.

**AU12. [P2] The trash bin.** Delete `Rally`: the bin shows `Rally  (scheduled)`, and its details say
"Scheduled macro in the trash bin", its lines and its schedule. **Restore**: it's back in `Guild` with
the same schedule. Delete `Rally`, then `Guild`; restore `Rally`: a pop-up offers **Recreate the
folders** and **Put it at the top of Scheduled**; try the second. Restore `Guild`.

**AU14. [P2] The release before.** With something in **Scheduled**, close the game and put release
2026.12.24.1435's DLL in place: the library window says the macros are **read-only** (saved by a newer
version), they still send, and an edit isn't saved: `macros.json` still has its `"scheduled"` section
after closing the game. **Back up now** makes a copy as it is, and **Restore...** is refused. Put this
build back: everything is there and editable.

**AU7. [P3] Copies.** Right-click `Two` > **Copy to Scheduled...** > **Copy**: `Two` stays where it is and
the copy is in **Scheduled**, every 15 minutes. **Duplicate** on `Rally`: `Rally (2)` has the same
schedule. **Copy to Scheduled...** on `Rally`, into the top: that copy has it too. **Copy to
chain...** on `Rally` into `Meta`: a yellow line says the copy has no schedule. Delete the copies.

**AU8. [P3] Refused moves.** Drag `Test > Inner` onto **Scheduled**, `Meta` (a chain) onto **Scheduled**, and
the folder `Guild` from Scheduled into the library: each is refused with a reason in the drag
tooltip, and nothing moves. Folders in **Scheduled** go at most 6 deep.

**AU9. [P3] Never a hotkey, cooldown or button.** `Rally`'s editor has a grey line "In Scheduled: no
hotkey, cooldown or on-screen button.", no **Hotkey and favourite** section, and the **Favourite** and **Pin to
Favourites** boxes (AL11); `Guild`'s right-click menu has no **Favourite**, and its details have no **Favourite**,
**Pin to Favourites** or **Show a button on the screen**. In the quick menu they're in its own
**Scheduled** row (AV16) and, as a favourite, under **Favourites**, never among the library's folders.

**AU11. [P3] Search and filters.** Type `Rally` in the library's search box: **Scheduled** and `Guild` open
with it marked; a word from its line or note finds it too. Give `Guild` a filter (WvW only): in PvE
it and `Rally` are dimmed, and with **Only active in...** ticked they're hidden. Clear both.

**AU16. [P3] The order.** Sorted A-Z (the default), scheduled folders come first, then macros, A-Z. With
**Arrange the library by hand** ticked they can be dragged into another order and moved up and down,
and **Sort contents A-Z** sorts them.

**AU17. [P3] Advanced options on.** Tick **Advanced options**: AU4 to AU6 work the same; `Rally`'s
**Advanced** section has no cooldown row. Link `Rally` to a text file (session K) and edit the file:
the lines follow, the schedule stays. Untick **Advanced options**: `Rally` is dimmed with "(advanced
option)". Tick it again and unlink it.

**AU18. [P4] Text size, 24 hours and languages.** At the smallest and the biggest text size: the Schedule
section's rows wrap and nothing is cut off, also in German; the pop-ups and the Move to Scheduled
window fit. Set Windows to a 24-hour clock (Settings > Time & language > Language & region > Regional
format) and reload the addon: times show as `19:30` in the section, the tree and the import preview.
Set it back.

**AU13. [P2] Saved, and read again.** Restart the game: **Scheduled**, its folder, macros and schedules are
all back. With the game closed, `macros.json` says `"format": 3` and has a `"scheduled"` section; there's
a `macros.json.v1.bak` or `macros.json.v2.bak` from before. Then, at the very end of this session (after
AU14): delete everything in **Scheduled** and empty the trash bin: `macros.json` says `"format": 2`
(or 1 without chains) and has no `"scheduled"`, and release 2026.12.24.1435 can edit it again.

### AP. Chained macros: the library

All new (2026-12-16). The library side of chained macros (`docs/design.md`, "Chained macros"): a
**Chains** node above the Trash bin, folders of chains, chains and their macros in order. The
on-screen chain window, Prev/Next, the quick menu's Chains entry and **New** > **Chained macro**
are session AQ (2026-12-16), so nothing here steps through a chain. Start with **Advanced options** off; AP12 runs it on. Needs A3's `Test`
folder (with `Test > Inner`), `Say` on Ctrl+F1 (F1), ticked as a favourite and with **Show a
button on the screen** ticked, `Two`, and the trash bin on.

**AP1. [P3] The Chains node.** Under the library's last row, just above **Scheduled** and **Trash bin**:
**Chains (0)** in light blue. Hover it: a tooltip says what chains are. Click it: the details pane explains
chains and has **New chain** and **New folder for chains**, but no Rename or Delete. It can't be
dragged, and right-clicking it gives **New chain**, **New folder for chains**, **Expand all inside** and **Collapse all inside** only (and **Sort contents
A-Z** with **Arrange the library by hand** ticked). **New** > **Chained macro** in the
toolbar makes a chain too (session AQ1).

**AP2. [P3] Making chains and folders.** Right-click **Chains** > **New chain**, name it `Meta`: it's
under **Chains**, shown as `Meta  (chain, 0)`, and selected. Its details: "Chain with 0
macro(s)...", a colour row, **Favourite**, **Pin to Favourites** and **Show a button on the screen**, the filters
and **New macro inside**. Click **New macro inside**, name it `Step 1`, give it a line to `/party`, and make
`Step 2` the same way. **New folder for chains**, name it `Trains`; right-click it: **New folder
inside** and **New chain inside** (no **New macro inside**). Make a chain `Night` in it. Try a
second chain `Meta` at the top of Chains, then a folder `Meta`: both refused ("There is already
a chain called..." or a folder message). With `Meta` selected, **New** > **Macro** puts the macro
in `Meta`; with `Trains` selected, **New** > **Folder** puts the folder in `Trains`. Make folders
of chains 6 deep: a chain fits in the 5th (level 6), but the 6th's right-click menu has **New
chain inside** greyed. Delete the extra ones.

**AP3. [P1] Moving a macro in (it loses its hotkey).** Drag `Say` onto `Meta`: a pop-up "Move it into
the chain?" lists what it loses (its hotkey Ctrl+F1, its favourite mark, its on-screen button)
and says moving it out doesn't bring them back. **Cancel**: nothing changes. Drag it again and
click **Move**: `Say` is last in `Meta`, with no hotkey in its row, no `*`, its on-screen button
gone, and Ctrl+F1 in the game sends nothing. Drag `Say` back to `Test`: no pop-up, and it comes
back without a hotkey (give it Ctrl+F1 again, tick Favourite and its button). Right-click `Say` >
**Move to chain...**: the window lists only **Chains**, its folders and chains (`Meta  (chain)`);
pick `Meta`: the same loss lines show above **Move**, and **Move** moves it with no second
question. Move it back to `Test` with **Move to...** (the window lists the library and Chains).

**AP15. [P2] A chain's note.** *(new, 2026-12-22)* Run it with **Advanced options** off, then on: it's
the same. Select `Meta`: under **Where it's active** is **Note: none**, open unless you
folded it before: a grey text says what it's for, with a box about 3 lines tall. Type `Starts at 01:00 UTC`, Enter, `Bring a tag`;
close the section: its header says "Note: Starts at 01:00 UTC...". Select another chain and come
back: each keeps its own. Then:
- tick `Meta`'s **Show a button on the screen** and hover the window's title and its main button:
  the note is in grey under "Chain: Meta", with a line under it, above "Step 1 of ..."; hover
  **Next** (and **Prev**, **Start over**): no chain note there;
- hover `Meta`'s row in the quick menu (**Chains**): the same note at the top;
- type `bring a tag` in the library's search box: `Meta` shows with "(found in its note)", with its
  macros under it; the quick menu's search doesn't find it (names only);
- click the main button: only the step's lines are sent, never the note;
- export `Meta` and import it: `Meta (2)` has the same note, without an "Imported ..." line, and its
  macros' notes have that line. **Undo import**;
- restart the game: the note is still there. A folder of chains has no **Note** section.

**AP5. [P3] The order and the editor.** *(2026-12-17: the chain's own macros can be reordered whichever way the setting is; the Sort A-Z buttons need **Arrange the library by hand** ticked)* In `Meta`, drag `Step 2` above `Step 1`: the order changes,
and the chain's details number them in the new order. **Move up** on the first macro and **Move
down** on the last are greyed (a macro never leaves its chain that way). A chain's right-click
menu has **Favourite** and no **Sort contents A-Z**; with **Arrange the library by hand** ticked, the toolbar's **Sort A-Z** (after its **Confirm**) sorts the
library and the folders of chains, never inside `Meta`. Select `Step 1`: the editor has the
lines, filters and note, a grey line "In a chain: no hotkey...", no **Hotkey and favourite**
section and no **Send one line at random** box. **Send now** and **Preview** work. Open the quick menu: its macros aren't listed
in the folders or found by its search (the **Chains** row, AQ12, shows the chain itself), and
**Recently sent** doesn't list them.

**AP7. [P3] Filters.** Give `Meta` a filter (WvW only) in its details: in PvE, `Meta` and its macros
are dimmed, and with **Only active here** ticked they're hidden (and **Chains** with them when
nothing else shows). Give `Trains` PvE only: `Night` follows it. Clear both filters.

**AP9. [P2] The trash bin.** Delete `Step 2`: the bin shows `Step 2  (from a chain)`; select it:
"Macro from a chain, in the trash bin", from `Chains > Meta`. **Restore**: it's back in `Meta`
at its old place. Delete `Step 2` again, then delete `Meta`: the bin shows `Meta (chain, N
inside)`. Restore `Step 2` first: a pop-up offers **Recreate the chain** and **Put it at the
library's top level**; pick **Recreate the chain**: a chain `Meta` holding only `Step 2` is back
under **Chains**. Delete it, and restore the other `Meta` from the bin: it comes back whole.
Turn the trash bin off in the options page, delete `Night`: the pop-up says "Delete the chain"
and that its macros go too. Turn the bin on again.

**AP10. [P2] Saved, and read again.** Close the game (or reload the addon in Nexus) and start again:
**Chains**, its folders, chains, their order, colours and filters are all back, **Chains** open.
With the game closed, open `macros.json` in a text editor: `"format": 2` at the top, a
`"chains"` section next to `"root"`, and `Say`'s hotkey only in the library. Close it without
saving.

**AP11. [P2] Export and import.** **Import and export** > **Export...**: the window lists the library,
then a **Chains** heading with `Trains` and `Meta`; tick only `Meta` and save it as a .json file.
Import it (**Import...**, the file from `exports`, after copying it to `imports`, or paste it):
the preview lists it under **Chains**, as `Meta (2)` (a chain is never merged), whatever folder
is picked under "Import into"; import it: `Meta (2)` is at the top of Chains. **Undo import**
takes it away. Import your own `macros.json` as **A whole library**: the chains come in a folder
of the library's name under **Chains**, and renaming the new folder in step 2 renames both.
Undo it.

**AP8. [P3] Search.** Type `Step` in the library's search box: **Chains** opens, showing `Meta` with
`Step 1` and `Step 2` marked; the library's folders without a match are hidden. A word only in a
chain macro's line or note finds it too. Clear the search: the tree is as it was.

**AP4. [P3] Copy to chain and Make a chain from this folder.** Right-click `Two` > **Copy to
chain...**, pick `Meta`, **Copy**: `Two` stays in `Test`, a copy is last in `Meta` (selected),
and a line says so. Do it again: the copy is `Two (2)` and the line says why. Right-click `Test`
> **Make a chain from this folder**: a chain `Test` appears at the top of Chains with a copy of
every macro in `Test` and `Test > Inner`, in the library's order, none with a hotkey; the folder
`Test` is unchanged. With no chains at all, **Move to chain...** and **Copy to chain...** are
greyed with a tooltip saying how to make one.

**AP6. [P3] Refused moves.** Drag `Test > Inner` onto **Chains** or a chain: the drag tooltip says why
it can't go there ("Make a chain from this folder" instead), and nothing moves. Drag `Trains` (a
folder of chains) into the library, and `Meta` onto `Test`: refused, with the reason in the
tooltip. Drag a library macro onto **Chains** itself: refused ("a macro has to be inside a
chain").

**AP12. [P3] Advanced options on.** Tick **Advanced options**: AP3 to AP5 work the same; a chain
macro's **Advanced** section has **Edit the lines as** and the link file, but no cooldown row.
Link `Step 1` to a text file (session K), then untick **Advanced options**: `Step 1` is dimmed
with "(advanced option)" and **Send now** says why; tick it again and unlink it.

**AP16. [P3] No random line in a chain.** *(new, 2026-12-22)* In `Test`, make `Greet` with three Say
lines and **Send one line at random** ticked, nothing else (no hotkey, not a favourite). Drag it
onto `Meta`: the pop-up says "It no longer sends one line at random: in a chain, all its lines are
sent." **Cancel**: it's still `[random (3)]` in `Test`. Right-click it > **Copy to chain...** and
pick `Meta`: a yellow line above **Copy** says the copy doesn't send one line at random; **Copy**:
the copy in `Meta` has no `random (3)` tag and no **Send one line at random** box, and `Greet` in
`Test` still has both. **Send now** on the copy, and its step in the chain window: all three lines
go each time. Now move `Greet` itself into `Meta` (delete the copy first) and back to `Test`: the
box is there again, unticked. **Make a chain from this folder** on a folder with a random macro: the
copy sends every line.

**AP17. [P3] The move windows' buttons.** *(new, 2026-12-26)* Give a macro in `Test` a hotkey, tick
**Favourite** and give it an on-screen button. Right-click it > **Move to chain...**: **Move** and
**Cancel** are at the bottom, with an empty space above them. Then:
- pick `Meta`: the yellow lines fill that space. The list and the buttons don't move, and nothing has
  to be scrolled to reach **Move**;
- drag the window's corner as small as it goes, both ways: the list keeps a few rows, and **Move** and
  **Cancel** stay in view (a narrower window gets higher by itself);
- **Cancel**, open it again and double-click the lowest chain you can see in the list: the macro moves
  there at once;
- the same look at **Copy to chain...**, **Move to Scheduled...**, **Copy to Scheduled...** and **Move
  to...**: the buttons are always in view, at the biggest text size too.

**AP13. [P4] Text size.** At the biggest and the smallest text size (session M): the Chains node, the
"Move it into the chain?" pop-up, the Move to chain window and the chain's details fit, and long
chain names wrap.

**AP14. [P2] An older version.** *(new, 2026-12-16: format 2)* Back up the `addons` folder's
`GW2_Chat_Messages` folder and DLL first. Put release 2026.12.13.2018's DLL in place and start
the game: the library window says the macros are **read-only** (saved by a newer version), the
macros still send, and an edit isn't saved (`macros.json` unchanged, still with its chains). Put
this build back: everything is there and editable. Then delete every chain and folder of chains
and empty them from the trash bin: `macros.json` says `"format": 1` and has no `"chains"`.

### R. Backups and restore

Open the addon's page in **Nexus > Options**. Keep a UTC clock at hand (search "UTC time" on the
web) to compare the times.

**R5. [P2] Restore.** *(re-test, 2026-12-27: an open library comes in front)* On the Restore tab, the list is newest first, with the date and time (UTC),
folder and macro counts that match the library at that time, and the type (Backup or Safety
copy); hovering a date shows the file name. Rename a macro and delete another, then click
**Restore...** on a backup from before: it asks, with the date, time and counts. Click
**Restore**: the library window opens with the old library, and "Restored the backup from ..."
with **Undo restore** above the tree. Do it once more with the library already open behind the settings: it
comes in front. Click **Undo restore**: your changes are back. Restore
again and restart the game: the library is still the restored one.

**R7. [P3] A linked macro.** With a macro linked to a `.txt` file (session K), edit the file, then
restore a backup from before the edit: the macro shows the file's text, and the file isn't
changed.

### J. Import and export

**J9. [P2] Crafted files.** *(re-test, 2026-12-23: each command and its Copy button are now right under the step that needs them)* Five files made
to slow the game down; none should. Open the Import window once first (it makes the `imports`
folder). In **In-game tests** (local builds), each command below has a **Copy** button right under
its own step, with the command beside it (none are collected at the bottom of the check): it copies
the whole command with your addon folder filled in, ready to paste into any PowerShell window.
Hover **Copy** to see it. Without the window, replace `<addon>` with your addon folder (in single
quotes if it has a space).
- 5000 broken entries:
  `'{"format":1,"root":{"children":[' + ((1..5000 | % { '1' }) -join ',') + ']}}' | Set-Content -Encoding ascii -LiteralPath <addon>\imports\broken.json`.
  Open it in the Import window: it lists 200 warnings, then "...and 4800 more problem(s) like
  these.", and says there's nothing to import. The game doesn't slow down while the window is
  open. Close it.
- A line full of `{`: `'/s ' + ('{' * 200000) | Set-Content -Encoding ascii -LiteralPath <addon>\imports\braces.txt`.
  Open it in the Import window and leave the preview up for a few seconds: no stutter. Import it,
  select the macro so the editor shows it: still no stutter. **Send now**: refused at once as
  too long. Delete the macro.
- A line with a huge run of spaces *(new, 2026-12-09: SEC-040)*:
  `'/s x' + (' ' * 200000) + 'y' | Set-Content -Encoding ascii -LiteralPath <addon>\imports\spaces.txt`. Import it and
  select the macro: no stutter while the editor shows it, and **Split into two lines** is offered.
  Delete the macro.
- A macro with 100,000 lines (SEC-034):
  `'{"format":1,"root":{"children":[{"type":"macro","name":"Long","lines":[' + ((1..100000 | % { '{"channel":"say","message":"x"}' }) -join ',') + ']}]}}' | Set-Content -Encoding ascii -LiteralPath <addon>\imports\long.json`.
  Open it in the Import window: a warning says `"Long" has more than 50 lines. Only the first 50
  were kept.` Import it and select `Long`: the editor shows 50 lines and the game doesn't
  stutter. Delete the macro.
- A whisper with a 1,000,000-character recipient (SEC-035):
  `'{"format":1,"root":{"children":[{"type":"macro","name":"Far","lines":[{"channel":"whisper","whisper_to":"Bob' + ('x' * 1000000) + '","message":"hi"}]}]}}' | Set-Content -Encoding ascii -LiteralPath <addon>\imports\far.json`.
  Open it in the Import window: a warning says `"Far": a whisper recipient was longer than 29
  characters and was shortened.` Import it and select `Far`: the recipient is `Bob` and 26 `x`.
  Type one more letter in **Recipient**: a red note says it's longer than 29 characters, and
  **Send now** is refused without opening chat. Delete the macro.

Delete the five files afterwards:
`Set-Location -LiteralPath <addon>\imports ; Remove-Item broken.json, braces.txt, spaces.txt, long.json, far.json`.
Also pass if each **Copy** button's command, pasted into PowerShell, makes its file.

**J14. [P2] Copy a share code.** *(new, 2026-12-22)* Give `Say` the hotkey Ctrl+F1 and a note. Right-click it >
**Export** > **Copy share code** (hover it first: the tooltip is readable). The message under the
toolbar gives the number of characters and says notes aren't in it, and stays long enough to read.
Paste into Discord or Notepad: one line starting with `CHATMSG1:`. Do the same with the `Test` folder
and with a chain (the example chain under **Chains** will do). For something long (over 2,000 characters: the
whole **Examples** folder, or a folder with many macros), the message says it's too long for one
Discord message and to send a file, and the code is still copied.

**J15. [P2] Paste a share code.** *(new, 2026-12-22)* Copy `Say`'s code out of Discord or Notepad, open the Import window
and click **Paste from clipboard**: the preview shows `Say` (**NAME TAKEN**). Import it: the copy has
the same lines and filters, no hotkey, and a note with only "Imported ... from a share code."
Paste the folder's and the chain's codes too: the folder comes with everything inside, the chain
goes under **Chains**. Then paste a code with its last 10 characters missing, and one with a word
after it: both say the code is damaged or only partly copied, and nothing is listed. Change
`CHATMSG1` to `CHATMSG2`: it says a newer version made it. With **Advanced options** on and **A whole
library** chosen, paste a good code: the window switches to **Macros** and shows it. Delete what you
imported.

**J19. [P2] A broadcast says so.** *(new, 2027-01-02)* In Notepad write two lines and copy them: `/d ! Stack` and
`/d ! /3 Move to B`. Click **New** > **Paste a list...** > **Paste from clipboard**, and point at each macro in the
preview: the first shows `(broadcast) /d Stack`, the second `(broadcast to subgroup 3) /d /3 Move to B`. Click **Import
selected** and point at both in the library: the same. Click **Undo import**. Nothing is sent, so no squad is needed.

**J16. [P3] Lines in the preview.** *(new, 2026-12-26)* Load any export in the Import window and point at a macro in the
preview: its lines show with their channels, its note, and for a long one "...and N more line(s)". A macro that
sends one line at random says so. The tick box beside it keeps its own tooltip. The same in a preview from Blish HUD
and from a share code.

**J18. [P3] Paste a list.** *(new, 2027-01-01)* In Notepad write six lines and copy them: `- Stack on the tag`, `/d ! Move now` with two spaces in front,
an empty line, `1. Stack on the tag`, `3 adds left` and a line of over 200 characters. Select the `Test` folder and click **New** >
**Paste a list...**: the Import window comes to the front and says what to do. Click **Paste from clipboard**: five macros are listed, going into
`Test`: `Stack on the tag`, `Move now`, `Stack on the tag (2)`, `3 adds left`, and the long one marked **TOO LONG**. Point at `Move now`: a
squad broadcast. Untick **Take off bullets and numbers**: the dash and `1.` are back. Choose **One macro with all lines**:
one macro, **Pasted macro**, with five lines. Choose **One macro per line** again, tick the box, and click **Import selected**: they're in
`Test` without hotkeys. Click **Undo import**: all five are gone. Close the Import window, open it with **Import and export** >
**Import...** and paste again: **One macro with all lines** is chosen. Paste a share code: the choice isn't there. Your keys and the
mouse work in the game all the while.

**J17. [P4] A colour of your own in an older version.** *(new, 2027-01-01)* Needs release 2027.01.01.0000's DLL and a copy of the addon's folder. In this
build give `Test` a colour of your own and export it. Put the release's DLL in, start the game and import the file: the preview marks
`Test` **NEWER VERSION**, and it's the usual pale yellow in the library. Close the game, put this build back and start it: both have your colour.

### W. First-run welcome, tour and What's new

W2 to W5 passed: their text is in [Done](#done-passed-checks). W1 is due again (2026-12-26): the welcome
has a new line, which names the toolbar's **Get packs** button since 2026-12-28.

Close the game first, and keep a copy of the addon folder (`<GW2>\addons\GW2_Chat_Messages\`).
Run it with **Advanced options** off (the default on a new install).

**W1. [P2] The welcome.** *(re-test, 2026-12-28: a new line about the Get packs button)* Rename the addon folder to `GW2_Chat_Messages.keep` (a real first run).
Start the game and load a character:
- on the loading screen and at character select nothing opens; once in game, the library opens
  by itself with the **Examples** folder already in it (selected and open), and the **Welcome to
  Chat Messages** window in front of it, in the middle of the screen, with the tour's look (a
  thick yellow border and a solid background, so it stands out from the library). It has one page: what the
  addon keeps, the Examples folder, where ready-made macros are ("Want ready-made macros? Get packs, at the top of the library, ..."; new), "Take a short tour...?", a line saying the settings are under
  the gear or the chat bubble's right-click menu (new), and **Take the tour** and **Not
  now** (2026-11-28: the examples are no longer asked about, and the welcome is no longer a
  pop-up, which never showed);
- before answering: click the library, open and click another addon's window or Nexus' menu,
  and close the library: the welcome stays in front and open (it has no close button);
- close the game before answering: `macros.json` has the Examples folder, and `settings.json`
  has `"examples_added": true` and `"welcome_pending": true`. Start again: the welcome is back,
  and there's still only one Examples folder;
- **Not now**: the welcome closes. Close the game: `settings.json` has `"welcome_shown": true`,
  `"welcome_pending": false`, and `"notes_seen"` is this version. Start again: no welcome. Delete
  the Examples folder and remove `macros.json`: no welcome and no examples (they were added
  once); on the options page **Add the example macros** asks "Add the examples again?", and with
  the folder there it asks "Replace the examples?".

### V. The macro editor layout

V1 to V6 and V8 passed with `2ca43dd`, V7 and V9 (their re-test after the one **New** button) with
`05e35d1`: their text is in [Done](#done-passed-checks).

**V10. [P4] Special characters from Alt codes and pasting.** *(new, 2026-12-10; needs a keyboard with a number pad: the owner's has none, 2026-12-12)* Checks what the
wiki's chart says (Editing macros, "Special characters"). Advanced options off, then on (the same
result). In `Test`, make a macro `Chars`, Say:
- click into its message box, hold **Alt**, type `0149` on the number pad (Num Lock on), let go:
  `•` appears; do the same with `0128` (`€`), `0150` (`–`), `0169` (`©`) and `0233` (`é`). Note
  any that give another character, or nothing;
- copy `★` from the wiki page and paste it with **Ctrl+V**: it's inserted (it may show as `?` in
  the addon's font) and the red line names "★ (U+2605)"; take it out again;
- **Send now**: `•€–©é` arrives in Say as written;
- the same Alt codes in **Raw text** (Advanced options on: **Edit the lines as: Raw text**).

**V11. [P4] No sideways scrolling for nothing.** *(new, 2026-12-26)* Advanced options off, then on:
- select `Two`: **Placeholders (?)** shows in full, with its last ")", and the editor has no scrollbar at
  its bottom edge;
- drag the library window's right edge slowly in and out, from wide to as narrow as it goes and back:
  text wraps at the pane's edge all the way, no scrollbar at the bottom comes and goes, and nothing
  flickers;
- a macro with a line `★ ready`: under the red text, **Why?** is one word, beside the text or on a row
  of its own, at every width;
- something that really doesn't fit (in a narrow window, a macro whose **Hotkey and favourite** header has a
  long warning, such as a shared hotkey): the pane does scroll sideways, to the end of it.

The details pane was rearranged (`docs/design.md`, "Macro editor layout"). Run V1 to V4 and V6 to V9 with
**Advanced options** off, then V5 with it on.

### G. Quick menu

**G3. [P4] Action camera (question).** *(skipped with `05e35d1`, 2026-12-18)* Turn on action camera (mouse hidden), press the quick menu key.
Where does it appear, and can you use it? We may need a "centre of the screen" option.

**G7. [P4] A name with `##` shows in full (SEC-052).** Make a macro named `A##B` and a folder named
`C##D`, and mark both as favourites. Open the quick menu: the macro shows as `A# #B` and the
folder as `C# #D` (a space is added between the two `#`, nothing is cut off), and both still
open and send as before. Type `A#` in the quick menu's search box: the macro is found and shows
the same way. Open the library: the names there show as typed (`A##B`). Put a file named
`X##Y.txt` into `<GW2>\addons\GW2_Chat_Messages\imports\`: Import lists it as `X# #Y.txt`
and opens it. Give `A##B` a whisper line to `Bob##x` and turn on the quick menu's channel
tags: its entry shows the whole tag, `[W: Bob# #x]`, with nothing cut off.

### AM. Quick menu window

AM1 to AM3 and AM5 to AM13 passed with `05e35d1` (2026-12-18; their text is in
[Done](#done-passed-checks)). **AM4** passed with `8f37fc8` (2026-12-19). **AM14** is
AM12's linked-macro part, which the owner didn't test (kept open, 2026-12-18).

All new (2026-12-16). The quick menu opened by its **key** is a window now: it stays open until
you send a macro, its folders open in place, you can drag it, and **Keep it here** opens it at
the same spot (`docs/design.md`, "Quick menu window"). The Quick Access right-click menu is
unchanged. Start with **Advanced options** off; AM12 runs it on. Needs A3's `Test` folder (with
a sub-folder inside it: make `Test > Inner` with a macro in it if you haven't), `Say` on
Ctrl+F1 (F1), and a key for **Open Chat Messages quick menu** in Nexus > Options > Keybinds.
Settings > Library > **Quick menu** has the two new options (defaults: **Keep the quick menu
open until I send a macro** ticked, **Close the quick menu after this many idle seconds** 0).

**AM14. [P3] A linked macro with Advanced options off.** *(split from AM12, 2026-12-18; needs session K's linked macro)* With a macro linked to a text file (session K) and **Advanced options** off, it's greyed out with "(advanced option)" in the quick menu window and clicking it sends nothing; the window stays open.

### AO. The New button

AO1 and AO2 passed with `05e35d1` (2026-12-18; their text is in [Done](#done-passed-checks)).

All new (2026-12-16). The library's toolbar has one **New** button in place of **New folder** and
**New macro**; its menu also puts a button on the screen for a macro or folder you have
(`docs/design.md`, "The New button"). Start with **Advanced options** off; AO6 runs it on. Needs
A3's `Test` folder (with `Test > Inner`), `Say` and `Two`, the trash bin on, and a key for
**Show/hide on-screen buttons** (as for AN).

**AO5. [P4] Text size and the tour.** At the biggest and the smallest text size (session M): **New**
and its arrow fit, the toolbar wraps without a gap in front of a moved group, and the picker,
its rows and its buttons fit. **Get packs** (new, 2026-12-28) is in the toolbar too. Take the tour from the options page:
step 2 outlines the toolbar, **New** included, and its text says that **Get packs** has ready-made macros.

### AW. Get packs

AW23 is new (2026-12-28). Every other check passed (AW1 to AW7 and AW10 to AW12 with `233e5e4`, AW8, AW9 and AW13 to AW20 with `cd8f408`,
2026-12-28, AW21 and AW22 with `71e8bd9`, 2026-12-29): their text is in [Done](#done-passed-checks). Two parts of AW17 can't be run until a pack has them: a
new order in a pack's chain, and an updated scheduled macro whose box is open.

**AW23. [P3] Getting a pack while it's ticked.** *(new, 2026-12-28)* Tick **Only packs I don't have** and get a small pack: after
**Import selected** it leaves the list, and its details on the right have **Added** and **Show in library**. **Undo
import**: it's back in the list. Get it again and delete its folder (to the trash bin): it's back in the list too.

**AW24. [P4] Portuguese packs.** *(new, 2027-01-02)* With the addon's language on
**Português Brasileiro** (its options page), and no language picked in **Get packs** before (a fresh addon folder, or one
where you never touched its **Language**): the window starts on **Português (Brasil)** and lists the **(PT-BR)** packs, and a
selected pack says the same language, not **Outros**. Pick **Alemão** (German) there, restart the game: it stays on German.

### T. Saved files: older and newer versions

Every T check passed (`2ca43dd`): their text is in [Done](#done-passed-checks).

Run each check with **Advanced options** off, then once more with it on (T3's Raw text and link
file points only apply with it on). Close the game before each edit of `macros.json`, keep a copy
of the file first, and put it back after the check. Edit with Notepad and keep the JSON valid.

### O. Trash bin

Every O check passed (`2ca43dd`): their text is in [Done](#done-passed-checks).

Turn on (if you turned it off) Nexus > Options > Addons > Chat Messages > Library > **Use a trash bin for
deleted folders and macros**, and read its description. Make a scratch folder `Bin test` with a
sub-folder `Sub` and a macro `Junk` (one line) inside `Sub`.

### AX. Rating and sharing packs

Every AX check passed (`2802f3b`): their text is in [Done](#done-passed-checks).

## Priority 3: everyday features

Features many players use, and the Advanced options box with it off (the default).

### AI. Help menu

AI1 and AI2 passed (`107273f`), and AI8 (`cd8f408`): their text is in [Done](#done-passed-checks). AI3 to AI7 are new
(2026-12-23): **Report a problem** and **Suggest a feature** open a form here in the game. You need a
web browser and your GitHub account. **Never submit the issue** in these checks: close the page.

**AI3. [P1] The form shows everything.** *(new, 2026-12-23)* With **Advanced options** off, click **?** >
**Report a problem**: a form opens in front, with **When it happened** filled in (your time and the
offset from UTC). At the bottom, **Your settings**, **Setup check** and (after at least one send)
**Your last sends** are ticked, with their whole text under them. Check that no line's text, whisper
name, character name or account name is in them. Then:
- untick a part: its text goes; tick it: it's back. **Edit**, change a word, **Done**: the change
  shows;
- type fast in every box, with accents and Enter in the big ones: no letter is lost and nothing
  reaches the game. Your hotkeys don't fire while you type;
- close it with the x and open it again: what you typed, the word you changed and what you unticked
  are as you left them. Click **Report a problem** while it's open: it only comes to the front;
- right after starting the game, before using **Check my setup**: a moment after the form opens, its
  **Setup check** says whether the addon folder can be written, with no "checking..." left in it;
- turn **Advanced options** on: the form is the same, and a new report says "Advanced options: on".

**AI4. [P3] GitHub's form, filled in (signed in).** *(new, 2026-12-23)* Be signed in to GitHub in your
browser. Fill in every box of the form, with `ü`, `★`, `&`, `#`, `%` and a line break in **What
happened**, and click **Open it on GitHub**. The browser opens the **Bug report** form with the
title ("[Bug] " and yours), **Error report**, version, build, Nexus version, time, what happened, the
steps, **How often** and the settings filled in, exactly as in the game. The form in the game says
it's open in your browser. Your clipboard is as it was. (**How often** and the new texts only work once
this change is on `main`: GitHub reads the forms from there.)

**AI5. [P3] GitHub's form after signing in.** *(new, 2026-12-23)* Sign out of GitHub in the browser (or
make a private window your default browser's front window) and do AI4 again: GitHub asks you to sign
in first. After signing in (with your second step, if you use one) the form is still filled in. If it
isn't: note it, and check that **Copy it all** in the game and Ctrl+V in **Error report** gives the
whole report.

**AI7. [P3] Suggest a feature, and text sizes.** *(new, 2026-12-23)* **?** > **Suggest a feature**: title,
idea and why; the page opens as **Idea or request** with them and the version filled in. At the
smallest and the biggest text size, and with the window made small, every box and button of both
forms can be reached. In German, the forms' texts fit.

**AI6. [P4] Too long.** *(new, 2026-12-23)* Paste a long text (about 6,000 characters) into **What
happened**: the yellow line at the bottom names what's too long to fill in. **Open it on GitHub**: the
page opens with the rest filled in, and Ctrl+V gives the whole report. Make the long text shorter
again: the yellow line goes.

### H. Filters (where a macro is active)

**H3. [P1] Same hotkey, different modes.** Give `Say` a WvW-only filter and `Two` a PvE-only filter, both
with the same hotkey: no warning in the editor, and the hotkey sends the right one in each mode.
Make both PvE: now the editor warns, and pressing it in PvE shows the "set on 2 macros" alert.
Clear the filters and `Two`'s hotkey afterwards.

**H1. [P3] Game modes.** On `Emote`, open **Where it's active**: by default it's everywhere. Untick
PvE. In the open world: `Emote` is dimmed in the library, missing from the quick menu, and its
mouse hotkey does nothing; **Send now** still sends it. Unticking the last game mode is refused (error window).

**H2. [P3] Maps.** **Add this map** adds the map you're on, shown by name (and `maps.json` appears in
the addon folder). The macro is then active only on this map: check on another map, then remove it
with its **x**. While the current map is in the list, **Add this map** is greyed out, and
**Add id** with the same number opens the error window: it's already in the list.

**H5. [P3] Finding a map.** On `Emote`'s **Where it's active**, type `lions` in **Find a map by name or
id**: "Lion's Arch - ..." is listed with its region and id; click it and it's added. Type `15`:
Queensdale is found by its id. A map already in the list is greyed out. Type `zzzz`: nothing
listed, no error. Remove the maps afterwards.

**H6. [P3] Maps you've been to.** Visit two or three maps, then open **Maps you've been to**: they're
listed newest first, marked "(been there)" in the search results too. Picking one adds it.
Restart the game: the list is still there.

**H9. [P3] Filters on folders.** **New** > **Folder** `Roam`: the name box has **Active in:** PvE, WvW,
PvP, all ticked; try to untick all three: the last one stays. Untick PvE and PvP and create it:
the tree shows `Roam  [WvW]`. In PvE it's dimmed, with everything in it. Move `Say` into it:
`Say` is dimmed in PvE, its hotkey does nothing there and it's gone from the quick menu, and its
editor says "Also limited by the folders above it: Roam (WvW)". Go to WvW (or Armistice
Bastion): all of it is active, not dimmed, and the hotkey sends. In `Say`'s filter, tick only
PvE: the editor warns it can't be active anywhere. Put it back to all modes.

**H10. [P3] Folder maps, sub-folders and sharing.** Select `Roam`, open **Where it's active** in its
details, and **Add this map**: the tag becomes `[WvW, 1 map]`. Make a sub-folder inside it with
the map of a different WvW borderland: the sub-folder and everything in it are never active
(its details warn), and it's dimmed everywhere. Remove that map again. Rename `Roam`: the name box
shows WvW ticked; tick PvE too and rename: the tag says `[PvE, WvW, 1 map]`. Give `Say` (in
`Roam`) and a macro outside it the same hotkey, the outside one PvE only, and untick PvE on
`Roam` again: no clash warning (they can never be active together). Export `Roam` and import
it as a copy (**Keep both**): the copy has the same tag. Restart the game: the folder filters are
still there. Move `Say` back out of `Roam` and delete the test folders.

**H4. [P4] What mode is this map? (question)** The editor's "Active here (mode, map name (id))" line
shows the mode it thinks you're in. Visit as many of these as you can and note the mode and map number for
each: Heart of the Mists, Edge of the Mists, Armistice Bastion, a WvW borderland, a fractal, a
raid, a strike mission, your home instance, a guild hall, a story instance, a PvP match. Note
any that land in the wrong mode. On a map where no macro is active, the quick menu says "No macros
for this map."

**H7. [P4] A map the API doesn't list.** **Add id** `99999`: it's shown in yellow with **(!)**, and
hovering it says the GW2 API doesn't list that map. Remove it.

**H8. [P4] The map list on the options page.** *(advanced option: Refresh map list)* With **Advanced options** on, on the addon's page in
**Nexus > Options**, **Library** tab: "Map list: N maps, from (date)." Click **Refresh map list**: it says it's loading, then shows the new date,
and the game doesn't stutter. Block the GW2 API (GW2 can't be
played offline): in `C:\Windows\System32\drivers\etc\hosts`, opened in Notepad as administrator, add
`0.0.0.0 api.guildwars2.com` and `:: api.guildwars2.com`, save and run `ipconfig /flushdns`. Click it again: the old count stays
and a yellow line says the refresh failed and why. Take the lines out and flush again.

### AR. The library's order

New (2026-12-17). The library is sorted A-Z by itself; **Arrange the library by hand** (gear >
Library tab, under *How macros look*, off by default) gives the old drag-and-sort back. Start with
that box unticked, **Advanced options** off, and a library with folders and macros named out of
order (use `Test`, plus `Boss 10`, `Boss 2`, `Zeta`, `alpha`, `Émile`, `Emma` at the top level).
Run AR2 to AR6 and AR9 with **Advanced options** off, then AR2 and AR9 once more with it on. AR5
ticks the box and AR6 is run from there: after AR6, untick it again (with **Confirm**) for AR2 to
AR4. AR1 passed (`11a9624`): its text is in [Done](#done-passed-checks).

**AR5. [P2] Arrange the library by hand ticked.** Tick it. Handles are no longer faded; dragging above
and below rows and into folders, **Move up** / **Move down** (including out of a folder at its
ends), and a folder's **Sort contents A-Z** work as before, and the toolbar's and the empty space's
**Sort A-Z** are back. Put `Zeta` first by hand: it stays there (nothing re-sorts). Click the
toolbar's **Sort A-Z**: a **Sort A-Z?** window opens with "You have chosen to arrange the library
by hand. Clicking this button could move folders and macros from where you set them. Is this
what you want to do?", **Confirm** and **Cancel**. **Cancel**: nothing moves. Click **Sort A-Z**
again, **Confirm**: the whole library (and the folders under Chains) sorts, and the setting stays
ticked. Do the same from the empty space's **Sort A-Z**. A folder's **Sort contents A-Z** sorts
that folder at once, with no window.

**AR6. [P2] Unticking asks first.** With it ticked and the library in your own order, untick it: the
same kind of window asks, saying it sorts the library now, keeps it sorted and makes a backup
first. **Cancel**: the box stays ticked and nothing moves. Untick again, **Confirm**: the library
is sorted, the box is unticked, and in the gear > **Restore** tab there's a new backup (or a
safety copy, with backups off) dated now. Tick the box again and restore that backup: your hand
order is back (and it sorts again once the box is unticked).

**AR8. [P2] A new install.** With a fresh addon folder (rename yours first, as W1 does): the library
(the Examples folder) is sorted, **Arrange the library by hand** is unticked, and the example
chain sits in **Chains**. Add some macros: they sort on their own.

**AR2. [P3] Dragging and Move up / down while sorted.** Every row's grab handle is faded; hover one:
the tooltip says to drag the row onto a folder and where the setting is (gear > Library tab).
Drag a macro over another macro: no drop marker, and the drag tooltip says why in red; drop: nothing
moves. Drag a macro onto a folder (its middle framed, "Into ..."): it goes in, at its sorted
place. Drag a folder into another folder, a folder or macro onto the empty space under the tree
("To the top level"), and a macro onto the trash bin: all work. Right-click an item: **Move up**
and **Move down** are greyed out with the same tooltip; **Move to...** works and puts the item at
its sorted place. With a search typed, or **Only active...** ticked, the handles are faded with
that tooltip instead.

**AR3. [P3] What's hidden while sorted.** The toolbar has no **Sort A-Z**. The empty space's menu has
**New folder at the top level**, **New macro at the top level**, **Expand all**, **Collapse
all** and no **Sort A-Z**. A folder's menu and **Chains**' menu have no **Sort contents A-Z**.

**AR4. [P3] Chains.** Under **Chains**, in a chain with three macros (`Step 1` to `Step 3`): drag
`Step 3` above `Step 1`: it moves, and the chain's details number the new order. **Move up** and
**Move down** work on its macros (greyed only at the ends). Rename `Step 1` to `Zzz`: it stays
where it is (never sorted). Rename the chain, and a folder of chains: they take their sorted places
under **Chains**, folders first.

**AR9. [P3] The quick menu and the on-screen folder windows.** Sorted: open the quick menu and a
folder in it, and a folder's on-screen button window: the macros and folders are in the same A-Z
order as the library, and a new macro shows in its place. **Favourites** keep the pinned order
and **Recently sent** the newest first. With the box ticked and a hand order set: the same views
follow that order.

**AR11. [P3] Open and closed headings after a restart.** *(new, 2026-12-29)* With a chain, a scheduled macro and something in the trash bin:
- Click **Collapse all**, close the trash bin too, and close the game. Start it again and open the library: every folder,
  **Chains**, **Scheduled** and the **Trash bin** are closed.
- Open **Chains** and the **Trash bin**, leave **Scheduled** closed, and restart: the same again.
- Search for a macro in **Scheduled**: it opens for the search, and is closed again once the search is cleared.
- The same for **Schedule Chains** in **Scheduled**, with a schedule chain in it: closed, then open, each time after a restart.

**AR7. [P4] Updating with a library you arranged by hand.** With the previous release (2026.12.17.1920)
in game, arrange a few folders by hand (not A-Z), then update to this build (the DLL replaced,
game restarted): nothing is reordered, **Arrange the library by hand** is ticked, and **What's
new** (open on its own) starts with "Your library keeps its order." with where to untick it.
Close and reopen the game: the box is still ticked and the line doesn't come back. Then again with
a library that was already in A-Z order (or has only the Examples folder, or is empty): after the
update it's sorted, the box is unticked, and there is no such line.

**AR10. [P4] Looks.** At the biggest text size and in German: the **Sort A-Z?** window and the
faded-handle tooltip fit and wrap; the setting's **(?)** tooltip in the Library tab opens clear of
the cursor.

### U. Duplicate, notes, and the map list after a game update

Run U1, U2 and U4 to U6 with **Advanced options** off, then once more with it on. U4 to U6
(moving items) run after U2, before U3 (which waits for a game update). Since 2026-12-17 the
library is sorted A-Z by default: tick **Arrange the library by hand** (gear > Library tab) before
U4 to U7 and untick it after (session AR has the sorted case).

**U2. [P2] Notes.** Select `Two`. Open the **Note: none** section: a grey line says what it's for
(never typed into chat), with a box about 3 lines tall under it:
- type `Before each boss`, Enter, `Needs commander tag`; select another macro and come back:
  the note is still there; spaces you type at the end stay while you're typing;
- open the quick menu and hover `Two`: the note is in grey above the lines, with a line between
  them;
- search `commander`: `Two` shows with "(found in its note)"; search `test map`: "(found in its
  lines)";
- **Send now**: only the lines are sent, never the note;
- paste over 1000 letters into the box: a yellow warning says the rest isn't kept; click
  elsewhere: the note is cut;
- export `Two` (as .json), delete it, import the file: the note came back; close the game:
  `macros.json` has `"note"` for `Two` and none for macros without one.
- Fold the section: its header shows "Note: Before each boss..." (the first line, cut, with
  "...").
- With a big text size (Text size, the largest): the box and the warning fit the pane.

**U1. [P3] Duplicate.** Give `Say` a hotkey, tick **Favourite**, and add a game mode filter (untick
PvP). Right-click `Say` > **Duplicate** (hover first: the tooltip says what isn't copied):
- `Say (2)` appears right below `Say`, selected, with the same line and filter;
- it has no hotkey, **Favourite** is off, and with Advanced options on it isn't linked to a
  file even if `Say` is; `Say` keeps its hotkey and favourite;
- duplicate `Say (2)`: the new one is `Say (3)`; duplicate `Say` again: `Say (4)`, right below
  `Say`;
- a folder's right-click menu has no **Duplicate**;
- close the game and start it again: the copies are still there; delete them.

**U4. [P3] Move up and down out of a folder.** *(new, 2026-11-30)* With **Arrange the library by hand** ticked, in `Test`, make a folder `Sub`
with two macros `S1` and `S2`. Right-click `S1` (first in `Sub`) and hover **Move up**: the
tooltip says it moves out of the folder. Click it: `S1` is now in `Test`, just above `Sub`.
**Move up** again: `S1` is at the top level, just above `Test`. Hover a top-level item that's
first: **Move up** is greyed out. Do the same downwards with `S2` (last in `Sub`): just below
`Sub`, then below `Test`; on the last top-level item **Move down** is greyed out. Make a
macro `Say` at the top level and another `Say` in `Sub`, first: **Move up** twice: the second
click shows an error that the name is taken, and nothing moves. Search something: **Move up**
and **Move down** are greyed out. Tidy up afterwards (Move to... does it quickly).

**U5. [P3] The empty space's menu.** *(new, 2026-11-30)* Select a macro inside a folder, then
right-click the empty space under the tree: a menu with **New folder at the top level**, **New
macro at the top level**, **Expand all**, **Collapse all**, **Sort A-Z** (shown only with
**Arrange the library by hand** ticked). Both **New** items
make the item at the top level (not in the selected folder). **Collapse all** and **Expand
all** do what the toolbar's buttons do; **Sort A-Z** asks first in a **Sort A-Z?** window (AR5); after **Confirm** it sorts every folder
(hover: the tooltip).
Right-clicking an item still opens the item's menu; dragging onto the empty space still moves
to the top level.

**U6. [P3] Move to...** *(new, 2026-11-30)* Right-click `S1` > **Move to...**: a window **Move to...**
(its text names `S1`) with **Top level** and every folder, indented; the folder it's in is greyed out (hover:
"It's in this folder now."; for a top-level item, **Top level** says "It's at the top level
now."). The text at the top says "It's put in its A-Z place in that folder." (with **Arrange the library
by hand** ticked: "It's added at the end of that folder."). Pick `Sub` and click **Move**: `S1` is in
`Sub`, at the place the text said; `Sub` opens, and `S1` is selected. Again with a double-click on a
folder: it moves at once. Then:
- right-click a macro inside a chain > **Move to...**, with the library sorted A-Z: the text says "In a
  folder it's put in its A-Z place; in a chain it's added at the end."; move it to another chain: it's
  that chain's last macro;
- right-click the `Test` folder > **Move to...**: `Test` itself and the folders inside it are
  greyed out with the reason; a folder 6 levels deep is greyed out for a folder with
  subfolders ("more than 6 levels"); a folder holding a macro of the same name is greyed out;
- type part of a folder's name in the window's search box: a flat list of matching folders
  with their paths; type nonsense: "No folder has that in its name.", **Top level** stays;
- with nothing picked, **Move** is faint and does nothing (hover: "Pick a folder in the list
  first."); **Cancel** and the window's x close it, nothing moves;
- open it, then delete `S1` (to the trash bin): the window closes by itself;
- open it, close the library window, click **Move**: it moves (open the library to see);
- with a search typed in the library, **Move to...** still works;
- at the biggest text size: the window and its rows fit; with Advanced options on: the same.

**U7. [P3] Grab handles in the tree.** *(new, 2026-12-01)* *(re-test, 2026-12-17: library sorted A-Z by default)* Tick **Arrange the library by hand** first (gear > Library tab, *How macros look*): the library is sorted A-Z by default now, and these steps need the hand order. (AR2 has the faded handles of the sorted library.) In the `Test` folder:
- every row has a dotted handle at the tree's left edge, in one column whatever the depth;
  hover it: it lights up and says "Drag to move it"; clicking it selects the row;
- drag a macro by its handle over a folder's middle: the folder is framed and lightly filled,
  and the tooltip says "Into <folder>"; over the top or bottom of a row: a line between the rows
  and "Above <name>" / "Below <name>". Drop: it moves there. Dragging by the name still works
  the same way;
- *(re-check, 2026-12-02)* drag a handle straight down the handle column and let go over
  another row's handle, and over the empty indent left of a deep row's name: the marker shows
  there too, and the item moves (this failed in A2 with the `fe94522` build);
- drag a folder by its handle into its own sub-folder: no marker, the tooltip says why in red,
  and dropping does nothing;
- drag onto the empty space under the tree: a line under the last row, "At the end of the top
  level"; onto the **Trash bin** (bin on): it's framed, "Into the trash bin", and the item goes
  to the bin (restore it);
- type a search, or tick **Only active...**: the handles are faded, don't drag, and hovering one
  says to clear the search or untick the box;
- with a long name deep in folders, scroll the tree sideways: the handles scroll with the rows
  and stay lined up; at the biggest text size the handles grow with the text.

**U3. [P4] The map list after a game update** (only on a patch day, or skip). Before the update, note
the map list's time on the options page. After the game updates and you're in a map for a
minute or two: the Nexus log (Advanced options on: **Nexus > Log**, filter "Chat Messages") says
"Map list: the game was updated (build ...)", and within a couple of minutes the options page
shows a new time. In `maps.json`, `"build"` and `"listed_build"` are the new build. A day later
the time changes once more. On a first start with no `maps.json`, the list is fetched only once.

### AL. Pin to Favourites

All new (2026-12-15). Pinned favourites sit at the top of the quick menu's **Favourites**, in an
order you choose (`docs/design.md`, "Favourites and recently sent"). Start with **Advanced
options** off; AL8 runs it on. Needs A3's `Test` folder with a few macros (`Say`, `Two`,
`Whisper`, `Fill`...) and enough room to mark four favourites.

**AL10. [P1] A pinned chain.** Put `Meta` on `3/4`. In the quick menu, open **Chains** and right-click `Meta`: **Pin to
Favourites**; nothing is sent. It's now under **Favourites** too, with a pin and the same text as lower down (`Meta: 3/4 Step 3`). Click
it there: `Step 3` is sent once, the menu closes, and the step is still `3/4`. Do the same from the chat bubble's right-click
menu. Press the mouse button somewhere else in the menu and let go over the row: nothing is sent. Set `Step 3` for another map: the
row is faded and a click does nothing. Set every macro of `Meta` for another map: **Chains** hides it, **Favourites**
still lists it, faded, and a click does nothing. Take the filters away again. Make a new chain without macros and tick **Favourite** in
its details: it's listed greyed as "No macros yet", and a click does nothing.

**AL11. [P1] A pinned scheduled macro and schedule chain.** Tick **Pin to Favourites** in `Advert`'s editor and on the page of
`Short`. Both are under **Favourites** with their times at the right. Click each: **nothing is sent**, its box opens. Click again:
the open box pulses. Wait until `Advert` is due and click its row: still nothing is sent, only the box's own **Send** does. Right-click
each row: **Unpin**, **Move up** and **Move down**, and nothing is sent or opened. Mix them with two macros and `Meta`, and put them in
another order in the settings' list: the menu agrees, also after a restart.

**AL1. [P3] Pin from the editor.** Open `Say`: next to **Favourite** there is a **Pin to Favourites**
box. Tick it: **Favourite** ticks too. Do the same for `Two` and `Fill` (in that order). Open the
quick menu: **Favourites** lists `Say`, `Two`, `Fill`, each with a small pin at its left, and the
rows line up. Untick **Favourite** on `Two`: it leaves the list and its **Pin to Favourites** box
is unticked. Tick **Pin to Favourites** on `Two` again: it comes back, last among the pinned.
Untick **Pin to Favourites** on `Say` only: `Say` stays a favourite but moves below the pinned
ones, in library order, without a pin.

**AL2. [P3] Pin and unpin from the quick menu.** Right-click `Whisper` in the quick menu's folders
(or in **Recently sent**, or in a search result): **Pin to Favourites**. It joins the pinned
at the end and becomes a favourite (a `*` in the library). Right-click it in **Favourites**:
**Unpin**, **Move up**, **Move down**. **Unpin** keeps it a favourite. Try the pop-up menu and
the Quick Access right-click menu: both do it.

**AL3. [P3] The order.** With `Two`, `Fill`, `Whisper` pinned: **Move up** on `Whisper` puts it above
`Fill`; **Move down** on the last one and **Move up** on the first are greyed out. Right-click a
search result that's pinned: **Unpin** shows, with no Move entries (the order isn't shown while
searching). Close and reopen the game: the order is the same.

**AL4. [P3] The settings list.** Settings > Library > **Quick menu**: **Pinned favourites, in the
order they're listed** shows the pinned with a grab handle, up and down arrows and an **X**. Drag
`Fill`'s handle onto another row: the drop line shows where it lands and the quick menu agrees.
The arrows move it one place; **X** unpins (it stays a favourite). With nothing pinned the list
says **None yet.** Try the biggest text size: nothing overlaps.

**AL6. [P3] Folders.** Pin a folder (its details: **Pin to Favourites**): it opens as a sub-menu as
a favourite folder does; a macro inside it that's pinned or a favourite is listed on its own too.
Delete a pinned macro to the trash bin and restore it: it comes back a favourite, no longer pinned.

**AL7. [P3] Where it's active.** Pin a macro whose filter excludes the map you're on: its row is
faded (and its pin), it still sends, and its hotkey still follows its filters.

**AL12. [P3] Recently sent.** Send a step of `Meta` from its window and from the quick menu, a stage of `Short` and `Advert`
from their boxes, and each once with **Send now**: none of them gets into **Recently sent**, and the macros that were in it stay. The send
log lists every one. Send `Two`: it's first in **Recently sent**.

**AL8. [P3] Advanced options on.** Tick **Advanced options**: everything above looks and works the
same (pinning isn't behind the box).

**AL5. [P4] The limit of 10.** Mark 10 favourites in all (some pinned, some not). The **Pin to
Favourites** box of an eleventh macro is greyed out, with a tooltip about unpinning or unticking;
its right-click **Pin to Favourites** is greyed out too. A favourite that isn't pinned can still
be pinned with the 10 full. Unpin nothing, untick one **Favourite**: the box of the eleventh works
again.

**AL9. [P2] Files.** Export a pinned macro: the export has no `"pinned"` and imports it as an
ordinary macro, not pinned and not a favourite. **Duplicate** a pinned macro: the copy isn't a
favourite or pinned. Open `macros.json` (game closed) in a text editor: a top-level `"pinned"`
list of ids, in your order. Take the line out and start the game: the favourites are in library
order, nothing else lost.

**AL13. [P2] Moving, the bin and files.** Pin `Say` and move it to **Scheduled**: the question doesn't name its favourite mark,
and afterwards it's still pinned; give it a schedule, and a click on it opens its box. Move it into `Meta`: now the question says
"It's no longer a favourite.", and it's gone from **Favourites**. Delete a pinned chain to the bin and restore it: a favourite, no longer pinned,
with its step. **Duplicate** `Advert`: the copy isn't a favourite. Export `Meta` and import it under another name: not a favourite.
A step, a stage and a folder in **Chains**, **Scheduled** or **Schedule Chains** have no **Favourite** anywhere.

### N. The error window

N1 to N3 and N5 passed (`2ca43dd`), N6 (`71e8bd9`): their text is in [Done](#done-passed-checks). N4 is due again.
N7 uses N6's macro `Star`.

These look at the error window itself. The other sessions have already opened it many times:
note anything odd you saw there too.

**N4. [P1] Report it on GitHub.** *(re-test, 2026-12-23: the button opens a form in the game with the error
in it)* Make an error (N1's `test` folder). Click **Copy to clipboard**: a small **Report it on
GitHub?** window opens in front of the error window, in the middle of the screen, saying the error is
copied, that a form opens here in the game and that nothing is sent before you submit it on GitHub.
Then:
- click the error window or the library: the question stays in front; **Not now** closes it,
  and the error window is still there;
- **Copy to clipboard** again: it asks again; **Open the bug report form**: the question closes and
  the **Report a problem** form opens in front, its title the error's text, **The error** ticked with
  the text you copied, and **Setup check** and **Your last sends** there but not ticked;
- make a send fail (press Escape while a long macro is sending) and report that: the setup check and
  the last sends are ticked this time, and the title is the new error;
- **Open it on GitHub**: the page has all of it. Don't submit it. In windowed full screen and in full
  screen, the game keeps its keys and mouse after switching back (Alt+Tab), and nothing was typed
  into the game;
- make a duplicate name in the **New folder** box (the error shows inside it), **Copy to
  clipboard**: the question waits until you click **OK** in that error, then opens;
- at the biggest text size: the question and its buttons fit.

**N7. [P4] Alerts in a small window, in German, with a long name.** *(new, 2026-12-28)* Play in a window,
make it as small as it goes, and set the game's Interface Size to **Larger** and the addon to German. Rename `Star` to a name
as long as the box takes, with spaces in it. Then:
- copy a picture and press its hotkey: no line is cut off on the left or the right, and it ends with "Der Rest steht
  im Fehlerfenster.";
- with **Advanced options** on, give it a cooldown of 10 seconds, copy some text, and press its hotkey twice, two seconds apart: the
  cooldown alert shows all of its text, and doesn't mention the error window.

Put the window, Interface Size, language and Advanced options back.

### I. Placeholders

Use `Fill` from A3 and change its line for each check.

The others passed (I1 to I4 and I7 to I9 with `2ca43dd`, I6 with `6baa4ee`): their text is in
[Done](#done-passed-checks).

**I5. [P3] Map name.** *(re-test, 2026-12-26: downloads work differently inside)*
`/s Hello from {map}`: sends the map name, also right after you arrive on a map you haven't
visited this session.

### Y. The Settings window

Y1 to Y4, Y6, Y8 and Y9 passed (`2ca43dd`): their text is in [Done](#done-passed-checks). Y5 and Y7
are due again and Y10 is new (2026-12-22): Advanced options have their own tab. Y11 is new
(2026-12-24): the licences of what's built in.

The addon's settings in a window of its own (new, 2026-11-28), the same as its page in Nexus >
Options. Start with **Advanced options** off.

**Y5. [P3] Advanced options.** *(re-test, 2026-12-22: the box has its own Advanced tab)* With the box
off, the window's last tab is **Advanced**: **Advanced options** unticked, its **[?]** and text,
and "Tick it and these places get advanced options:" with four rows (Settings' General and Library
tabs, the macro editor, the Import window). **General** has no Advanced options section any more
and no **Advanced** heading, and the Library tab has no **Refresh map list** button and no
**Advanced** heading. Tick it in the window: the note says "These places have advanced options
now:", the General tab ends with an **Advanced** heading with the clipboard setting (AJ14), the
Library tab with one with **Refresh map list**, in the window and on the page (click it: a grey
"loading" line takes its place until the list is back), and the library's editor gets its
**Advanced** section. In a local build the frame recorder, the test checklists' and the character
lab's buttons are under the note. Untick it again.

**Y7. [P3] Tabs and sections.** *(re-test, 2026-12-22: the new Advanced tab)* With **Advanced options** off, then on, in the
window and on the Nexus page:
- **General:** sections *Your library* (where the macros are saved, **Open macro library**,
  **Take the tour**), *Updates* (**Show what's new after each update** with a grey **(?)**),
  *Check my setup* (Y8), *Game keys* (F12), *Sending macros* (AB1), and *Advanced* (the clipboard
  setting, AJ14) last, only with the box on;
- **Look and language** (renamed from "Text and language", 2026-12-04): *Text size* (the
  dropdown and its note), *Colours* (**Use Pie UI's colours in this addon's windows** with a
  **(?)**, session AA), *Language* (the dropdown), and *Your own language files* (the checkbox;
  ticked, its buttons and the folder text);
- **Library:** *Trash bin* (the checkbox, **(?)**, a grey line while it's on (none while it's
  off), and how many items it holds when it isn't empty), *Example macros* (the button and its tooltip), *Quick menu* (how to open
  it, **Recently sent** with **(?)** and **Clear the list** when it isn't empty), *Map list* (the
  count and date, **(?)**), and *Advanced* (**Refresh map list**) last, only with the box on;
- **Advanced:** the last tab, after **Backups** and **Restore**: *Advanced options* (Y5), with the
  box off and on;
- each section has a title in the folder colour with a line under it, and some space above;
- hover each **(?)**: its tooltip has the long explanation and wraps (no text off the screen);
  in a narrow window a **(?)** that doesn't fit goes under its setting instead of off the edge;
- at the biggest text size, make the window narrow: the tab bar scrolls (arrows) instead of
  cutting tabs off, and nothing runs off the edge;
- pick the Library tab, close the window and open it again: it's still on Library (until the
  game restarts).

**Y10. [P3] Open the Advanced tab.** *(new, 2026-12-22)* With a macro linked to a text file (session
K) and **Advanced options** off:
- select the macro: under the yellow note in its editor is **Open the Advanced tab**. Click it:
  the Settings window opens in front at the **Advanced** tab, with the box at the top;
- pick the **General** tab, leave the window open, and click the macro's faded **Send now**: the
  error window has **Open the Advanced tab** too. Click it: the open Settings window switches to
  **Advanced**, and the error stays until **OK**. Press the macro's hotkey (if it has one): the
  same button in the error window, and nothing is sent;
- **General** > *Check my setup* > **Check now**: the yellow "Advanced options: off" line has the
  button, and it switches the tab. Tick the box and go back to **General**: the line is gone from
  the list without another **Check now**; untick it: it's back. On Nexus' page the same button
  opens our own window;
- pick **Library**, close the window and open it with the gear: it's still on **Library** (not
  pulled back to **Advanced**);
- tick the box: the note and its button are gone, and **Send now** works. Another error (New > Folder
  with a name that's taken) has no such button.
Try it in German once (session Q): the button and the tab's rows fit and wrap.

**Y11. [P4] Licences.** *(new, 2026-12-24)* With **Advanced options** off, then on, at the end of any
tab:
- **Licences** is under the **ArenaNet's macro policy** link, underlined like it; hovering it shows
  the hand and a tooltip. Click it in our Settings window, then on Nexus' page: each time a
  **Licences** window opens in front, and no web page opens;
- it has two lines at the top and a box that scrolls: `THIRD-PARTY-NOTICES.txt`,
  `LICENSE-JuliaMono.txt` and `LICENSE-MPLUS1p.txt`, one under the other, each to its last line, with no `?`
  or boxes in the text;
- at the biggest text size the box scrolls sideways too and no line is cut off for good; the
  window can be resized and moved, and **X** closes it. After a reload it's closed;
- **General** > **Take the tour**: the *Send now and Preview* step says that Preview "shows how
  they'll read in chat".

### BB. Hotkeys window

All new (2027-01-01). It's the same with **Advanced options** off and on. It only reads what's set: nothing in it sends.

**BB1. [P3] The list.** Give `Say` Ctrl+Shift+F1 and `Two` Ctrl+Mouse 4. Click **Hotkeys** in the library's toolbar (after
**Send log**). Every macro with a hotkey is listed, `Two` too, with the right folder, channels and **Works in**. Click
**Macro** twice: the order turns around. Close the library and click `Two`'s row: the library opens in front with `Two`
selected. Clear its hotkey: its row goes at once. Close the window, and open it again with a right-click on the chat bubble icon >
**Hotkeys**. Press Ctrl+Shift+F1 with the window open: `Say` is sent once, as always.

**BB2. [P3] Problems and the copy.** Put one more macro on Ctrl+Shift+F1 (**Use it anyway** if it asks): both rows get the red "Also
set on: ..." line. Set one to **WvW** only and the other to **PvE** only: the lines go. Put a macro on a key you use in the game:
a yellow line names what it does there, in the same words as its editor. If another program has a Windows shortcut, put a macro on it: after a
few seconds its row has a red line. Tick **Only problems**: only rows with a line are left. Click **Copy as text** and
paste into Notepad: the same rows in the same order, one a line, without the name of anyone you whisper.

**BB3. [P4] Looks.** At the smallest and the biggest **Text size**, and in German: make the window narrow and wide. The
problems' lines wrap inside the window and never cover the next row, the headers can be read, and pointing at a row shows
what its columns cut off. Scroll a long list: no line shows over the header row.

### K. Text file links

Have Notepad ready. "Within a second" means after you save, not after you switch back. Text file
links are an advanced option: **Advanced options** must be ticked (see "Before you start").

**K1. [P3] New file.** On `Two`, open **Advanced** at the bottom; under **Text file link: none**, type `test.txt`, click **Link**:
`<GW2>\addons\GW2_Chat_Messages\links\test.txt` appears with `Two`'s lines, and the status says the
file was created.

**K6. [P2] A file that isn't UTF-8.** Make `links\ansi.txt` in Notepad with `/s Käse`, saved with
Encoding **ANSI**. Make a new macro `Ansi` in `Test` and link it to `ansi.txt`: it shows `�` (or
`?`) for `ä`, and the library still saves (no "couldn't be saved" message). Wait a few seconds
without editing: the file isn't rewritten (Notepad doesn't ask to reload). Edit `Ansi` in the
addon: the file is rewritten as UTF-8, with `�` for the `ä`. Delete `Ansi`.

**K8. [P2] Network and refused paths.** On a macro with no link, type `\\server\share\k8.txt` and
click **Link**: refused, the error window says network and device paths can't be linked. Same
for `//server/share/k8.txt`, and `COM1.txt` is refused as a device's name. Close the game, copy `macros.json` aside, and in `macros.json` set
one macro's `"link_file"` to `"\\\\server\\share\\k8.txt"` and another's to
`"C:\\Windows\\notepad.exe"`. Start the game with **Advanced options** on: both macros show
**Text file link: ... (needs attention)** in yellow with the reason, and only **Unlink** (no
**Open file**, **Open folder** or **Recreate the file**). The game doesn't stall, and no
Windows sign-in or network prompt appears. Edit one of them and wait a few seconds: no file
appears anywhere. Close the game: `macros.json` still holds both values. Start it again and
**Unlink** both: the warnings go. Put the copied `macros.json` back.

**K2. [P3] Both ways.** **Open file**, add `/s from notepad` and save: within a second `Two` shows it
(Lines and Raw text). Edit `Two` in the addon: within a second the file changes (Notepad asks to
reload when you switch to it). Keep Notepad open on the file while you type in the addon's
message box: no stutter, nothing lost, hotkeys still work.

**K3. [P3] Existing file and duplicates.** Make `links\other.txt` with one line, link `Say` to it:
`Say` now has that line. Link `Emote` to `TEST.txt`: refused, the error window says it's "already linked".

**K4. [P3] Gone and back.** Delete `test.txt`: the editor says the file isn't there. Edit `Two`: the
file is **not** recreated. Click **Recreate the file**: it's back with `Two`'s lines.

**K5. [P3] Edited while closed.** Close the game, edit `test.txt`, start the game: `Two` has the new
lines. **Unlink**: the macro and the file both stay; editing either no longer changes the other.

**K7. [P3] Several links.** Link five macros to five files (`k1.txt` to `k5.txt`). Edit all five
files in Notepad and save them one after another: within about 2 seconds every macro shows its
file's text. Edit the five macros in the addon: every file changes within about 2 seconds. Unlink
one and delete another macro: no error, and the other three still follow their files.

**K9. [P3] Open file and Open folder.** On `Two` (linked to `test.txt`), **Open file**: Notepad
opens it. **Open folder**: Explorer shows `links\`. With Notepad's `.txt` association intact,
no error appears. Then, from the toolbar's Help (?) menu, **FAQ** opens in the browser, and the
options page's **Open the backups folder** opens Explorer; none shows an error. Now rename
`test.txt` to `test2.txt` and click **Open file** on `Two`: nothing opens, and the error window
says what you clicked and that Windows couldn't open the file (it used to do nothing). Rename it
back.

### S. Advanced options

The checkbox in the options page's **Advanced** tab. Have K's `test.txt` linked to
`Two`, and `Say` with Ctrl+F1 and a **Cooldown:** of `10`.

**S1. [P3] Linked macros with the box off.** Give `Two` a hotkey (e.g. Ctrl+F7) and give `Emote` the
same one. Untick **Advanced options**:
- the options page's **Advanced** tab shows two yellow lines: 1 macro linked to a text file, 1 macro with a cooldown;
- no macro's editor has the **Advanced** section any more (no text file link, cooldown or Raw text);
- `Two` is dimmed in the library, with "(advanced option)" in grey after its name (new,
  2026-11-30); hovering it says why it can't be sent; its editor shows the yellow note that it's linked to a text
  file and can't be sent, and **Send now** is faded. Click it: the error window explains, nothing
  is sent;
- `Two`'s **Hotkey and favourite** header still shows Ctrl+F7, and `Emote`'s says "(the hotkey is
  shared)" in yellow, even when folded;
- press Ctrl+F7 with the library closed: nothing is sent, and the alert says Ctrl+F7 is set on 2
  macros (`Two` still counts, as the warning says). Clear `Emote`'s hotkey and press Ctrl+F7
  again: nothing is sent, and a Nexus alert says `Two` is linked to a text file. Press it a few
  more times quickly: no new alert for 5 seconds;
- in the quick menu `Two` is faded, reads `Two (advanced option)` and can't be clicked; hovering it says why. Search for `Two`
  in the quick menu and press Enter: nothing is sent, and the menu stays open;
- edit `test.txt` in Notepad and save: `Two` doesn't change. Edit `Two` in the addon: the file
  doesn't change.

**S2. [P3] The other features with the box off.** Still unticked:
- `Say`'s editor has no **Cooldown:** row, only a grey "Cooldown: 10 s, ignored while advanced
  options are off." under the header. Press Ctrl+F1, wait 2 seconds, press it again: sent both times (only the
  1-second guard applies);
- no macro's editor has the **Edit the lines as: Lines / Raw text** choice (it's in Advanced): just
  the lines under **Lines (n)** and **Placeholders (?)**. If Raw text was showing before you
  unticked the box, the editor is back on Lines;
- **Import...**: **Macros** and **From Blish HUD** only (no **A whole library**), and no **Keep hotkeys**
  box. Import an export of `Say`: it comes without its hotkey;
- the options page has no **Refresh map list** button and no **Advanced** heading in its Library tab
  (the map list line is still there). The
  Language section still has **Use language files from the localization folder** (it has its own
  box now, not this one): ticked, its buttons show, and a file in the folder is listed;
- in a filter's map search with no map list loaded, the hint says "Try again later" instead of
  pointing at Refresh map list (only if you can make the list empty, e.g. offline on a first
  run: skip otherwise).

**S3. [P3] Back on.** Tick **Advanced options** again:
- within a second `Two` has the lines you saved in Notepad in S1 (the file wins, as when both
  change), the **Advanced** section is back at the bottom with its text file link, and Ctrl+F7
  sends it;
- `Say`'s **Cooldown:** row (in Advanced) shows `10` again, the grey line under the header is
  gone, and the hotkey waits 10 seconds;
- Raw text, A whole library, Keep hotkeys and Refresh map list are back; the language box and
  its buttons are as they were (this box doesn't change them);
- click **[?]** next to the box: the browser opens the wiki's **Advanced options** page.

### AS. Meta chain packs (Heart of Thorns, world bosses)

*AS2 is done (see [Done](#done-passed-checks)).* The chain packs are made from the GW2
wiki's facts (`docs/todo.md`, section 7, item kk). They aren't built into the addon: they're files you import.
Download them from the [macro pack library](https://marthisdil.github.io/GW2_Chat_Messages_Macro_Packs/) (**Download** on the pack's page).
Advanced options off (nothing in them needs the box).

**AS1. [P3] Import the Heart of Thorns pack.** *(re-test, 2026-12-22: the note is now the chain's, not the
Formup step's)* Put the library's `heart-of-thorns.json` into `<addon>\imports\` and open the Import
window: the preview lists it under a **Chains** heading as the folder **Heart of Thorns** with four
chains and 25 macros, all new, with no warnings or flags. Import it: the folder is at the top of
**Chains**, and each chain's steps are in order, the first one called **Formup**. Select a chain:
its **Note** has the pack and map, the UTC start times, the wiki credit, the wiki revisions and the
build time, all readable and not cut. A step's note has only the "Imported ... from" line.

**AS3. [P3] Import the world boss pack.** The same with `world-bosses.json`: the folder **World
bosses** with 13 chains and 59 macros, all new, no warnings. Each chain's note is readable and not
cut (look at **Bloodtide Coast: Triple Trouble**, the longest). Away from a chain's map, its
window is dimmed.

**AS4. [P3] Run one world boss with its chain.** Pick a boss that starts soon, show its chain's window on
its map and step through it. Check that the waypoint link in **Formup** is the one you'd use (the
links are the wiki's event timer's), that no step is wrong for the fight, and that no step comes at
the wrong time.

**AS5. [P3] Import the other packs.** Download these into `<addon>\imports\` and import each: the preview
shows one folder of chains, all new, with no warnings, and the counts match.

| File | Folder | Chains | Macros |
|---|---|---|---|
| `core-tyria.json` | Core Tyria | 44 | 173 |
| `living-world-season-2.json` | Living World Season 2 | 2 | 11 |
| `living-world-season-3.json` | Living World Season 3 | 7 | 30 |
| `path-of-fire.json` | Path of Fire | 7 | 32 |
| `living-world-season-4.json` | Living World Season 4 | 10 | 50 |
| `icebrood-saga.json` | The Icebrood Saga | 8 | 41 |
| `end-of-dragons.json` | End of Dragons | 7 | 37 |
| `secrets-of-the-obscure.json` | Secrets of the Obscure | 5 | 26 |
| `janthir-wilds.json` | Janthir Wilds | 6 | 30 |
| `visions-of-eternity.json` | Visions of Eternity | 4 | 21 |

**AS6. [P3] Run one meta per pack.** For each pack in AS5 that you want to hand out, run one of its
chains at its meta as in AS4: the **Formup** waypoint is the one you'd use (many are picked from the
waypoint's name, not named by the wiki: the pack PR lists them), no step is wrong for the fight, and
the steps come in the right order. Note the pack and chain for each.

**AS7. [P3] Import one pack per language and send an accented message.** Download
`heart-of-thorns-de.json`, `heart-of-thorns-fr.json` and
`heart-of-thorns-es.json` into `<addon>\imports\` and import each: under **Chains** are the
folders **Heart of Thorns (DE)**, **(FR)** and **(ES)**, four chains and 25 macros each, no
warnings, none with "(2)" (keep the English **Heart of Thorns** there). Then, on a Western European
PC, send the first step of the Auric Basin (Tarir) chain of each to map chat: **Sammeln** in
**Güldener Talkessel: Tarir**, **Rassemblement** in **Bassin aurique : Tarir**, **Reunión** in
**Valle Áurico: Tarir**. No red line in the editor, the message is typed (not pasted), and it
arrives in chat exactly as written, with its accented letters (and the Spanish one's **¡**).

### Z. Send log

All new (2026-12-02). The **Send log** lists your last 50 sends and what happened to each. Z1 to
Z4 and Z6 passed (`107273f`), and so did Z5 (`8f37fc8`, 2026-12-19); all are in
[Done](#done-passed-checks).

## Priority 4: looks, languages and rare cases

Text size, the languages, tools only in local builds, and what needs a number pad. Rare cases inside other sessions (U3 on a patch day, the **(question)** checks) can be skipped when time is short.

### Q. Languages

Languages are on the addon's page in **Nexus > Options** (the **Look and language** tab), under **Text size**. The German, French,
Spanish and Portuguese texts were made by AI: if you speak one of them, note any text that reads oddly.

**Q6. [P4] A file of your own.** Run it with **Advanced options** off (it no longer matters). Under the
Language dropdown, **Use language files from the localization folder** is unticked (the default),
with a grey line saying what it's for, and there's no **Open localization folder** or **Reload
language files**. Tick it: the two buttons and the text about adding a language appear. Click
**Open localization folder**: Explorer opens
`<GW2>\addons\GW2_Chat_Messages\localization\`. Copy `localization\template.json` from the
repository into it as `nl.json`, set `"Identifier": "nl"`, `"DisplayName": "Nederlands"`, and
translate one text, e.g. `"Open macro library": "Macrobibliotheek openen"`. Click **Reload
language files**: **Nederlands (0%) - file from your localization folder** is in the list. Pick
it: that one text is in Dutch, the rest in English.

**Q7. [P4] A bad file.** In `nl.json`, change a text with a `%s` so the `%s` is missing (e.g. `"Sent
%s from the quick menu": "Verzonden"`), then click **Reload language files**: the error window
says one text was left out, and that text shows in English. Then break the file (delete the last
`}`) and reload: the error window says the file wasn't loaded and why, and the dropdown falls
back. Put the last `}` back and reload, for Q9.

**Q9. [P4] Files from other versions, and the opt-in (new 2026-11-26).** With Q6's `nl.json` (fixed
again) and **Nederlands** picked:
- in `nl.json`, change `"Format": 1` to `"Format": 2`, add `"Plurals": {"one": 1},` on the next
  line, and add a text this version doesn't have under `Texts` (`"A text from a newer version":
  "Nieuw",`). Click **Reload language files**: no error window; Nederlands is still picked, Q6's
  text is still in Dutch, and a yellow line under the box says `nl.json` was made for a newer
  version. Put `"Format": 1` back, take the two additions out again and reload: the yellow line
  is gone;
- change the English side of Q6's text (`"Open the macro library": "Macrobibliotheek openen"`) and
  reload: no error window, and that text is back in English (as for a text reworded in an update);
- untick **Use language files from the localization folder**: the buttons go, Nederlands isn't in
  the list any more, the addon is in English and the dropdown shows "nl (a language file: turn on
  language files below)". Restart the game: still unticked, still English. Tick it again:
  Nederlands is back and shown again. In `settings.json`, `"own_language_files"` is `true`;
- tick **Advanced options**, then untick it: the language box and Nederlands don't change.
Delete `nl.json`, reload, and untick the box afterwards.

### AZ. Brazilian Portuguese

New, 2026-12-31 (`docs/design.md`, "Brazilian Portuguese"). The texts are a machine translation: if you
speak Portuguese, note any that reads oddly. Pick **Português Brasileiro** in the **Language** dropdown.

**AZ1. [P3] A first run in Portuguese.** With the game closed, rename the addon's folder away, start the
game, set **Language** to **Português Brasileiro** and add the example macros again (**Biblioteca** tab).
The folder is **Exemplos**, with Portuguese names and lines. Send one with accented letters (ã, ç, é, õ)
to **Say** on your home instance: it arrives exactly as the editor shows it, and no error. A macro with
`{map}` types the map's English name. Close the game and put your own folder back.

**AZ2. [P4] Nothing is cut off.** With **Advanced options** off, at the smallest and then the biggest
text size, open the library, a macro's editor, the quick menu, the settings (every tab), the welcome
tour, **Get packs**, the Import and Export windows and a scheduled macro's box: no label, button or
dropdown is cut off (the Export window's buttons may run past its edge at the biggest size, as in
English: its scroll bars reach them). Tick **Advanced options** and check the editor's **Avançado**
section and the settings again.

**AZ3. [P4] Follow Nexus.** Set Nexus' language to Portuguese (Brazil) and the addon's **Language** to
**Follow Nexus**: the addon is in Portuguese, and so are its keybind names in **Nexus > Options >
Keybinds** and the icon's tooltip. Set Nexus back afterwards.

### AA. Folder colours and Pie UI's colours

New, 2026-12-04. AA1 and AA2 passed with `44fe326` (2026-12-13, in Done). For
AA2, Pie UI isn't installed (or is turned off in Nexus' addon list); AA3 and AA4 need it.

**AA5. [P3] A colour of your own.** *(new, 2027-01-01)* Select `Test`, and click the colour wheel at the end of its **Colour:** row.
Drag on the ring and in the triangle: the name in the library changes while you drag, and your character and camera don't move. Click
**Cancel**: the old colour is back. Open it again, type `#3FA9F5` in **Hex**: the name is blue, and your keys don't move your character.
Click **OK**. Open it again, type 255, 136 and 0 in the **RGB** boxes, then click somewhere else in the library: the orange stays. Do the same with
another colour and close the library instead: it stays too. Type `#101010`: the yellow line about reading shows. Click **Before**, then **OK**.
Give `Test` the blue square, open the picker, type `#FF0000` in **Hex** and press Esc: the code is blue's again.
Click **OK**: the blue square is still the framed one.
The colours you kept are at **Recent**, the newest first; a click uses one. Give a chain a colour the same way.
Restart the game: the names have their colours, and **Recent** is the same.

**AA6. [P3] Dragging in a big library.** *(new, 2027-01-01)* A build made on your own PC, with the sample library of session X (X7) and **Advanced
options** on. Open the library with all folders open, and a folder's colour picker. Record ten seconds with the frame recorder without touching
it, then ten seconds while you drag round the ring. The second has no more milliseconds a frame than the first.

**AA3. [P4] With Pie UI.** Install Pie UI and pick a theme in it (a colourful one shows it best).
Restart the game. The grey "isn't loaded" line is gone. Tick the box: the library, the quick menu,
the Settings window, the send log, Import, Export and the error window (as in N1) take Pie UI's
colours (backgrounds, buttons, title bars, frames). The addon's page in Nexus > Options, Nexus'
own windows, the Quick Access right-click menu and other addons don't change. Channel colours,
folder colours (AA1), the yellow and red notes and the tour's yellow outline stay as they were
and are still easy to read. Change the theme in Pie UI (try **Nyan Cat** too): our windows follow
within a frame or two. Untick the box: back to Nexus' look at once. Tick it and restart: it's
still on, and the colours come back by themselves.

**AA4. [P4] Load order** (question). With the box ticked, in Nexus' addon list unload Pie UI, then load
it again while the game runs: do our windows get its colours back? While it's unloaded, do they
keep its last colours (expected: yes, until you untick the box or restart)? Then load our addon
after Pie UI (unload and load Chat Messages): the colours are there. Note anything in the Nexus
log mentioning Pie UI or `Chat Messages`.

### AC. Settings tabs and tooltips

New, 2026-12-04 (AC5 2026-12-17). AC1 to AC3 passed with `44fe326` (2026-12-13, in Done).

**AC4. [P4] Restore tab columns.** *(re-test, 2026-12-27: each date broke over two lines on Nexus' options page; fixed)* Needs at least one backup and one safety copy
(session R, or **Back up now**). At the biggest **Text size**, open the **Restore** tab and make
the Settings window narrow, then slowly wider. The last column is just as wide as the
**Restore...** button. Widening the window first widens **Type**, until "Safety copy" fits on
one line; only then does blank space grow after the button. Making it narrow again shrinks the
blank space first, then **Type** (it wraps between words while there's room for a word). The
columns never flicker while you hold the window still. Try the smallest Text size, German,
French and Spanish (session Q), and **Advanced options** on: the same.
Then open the addon's page in Nexus' options, **Restore** tab: every date and time is on one line, also
with Nexus' own font (**Text size** as Nexus has it).
**AC5. [P4] The tabs stay at the top.** *(new, 2026-12-17; six tabs since 2026-12-22)* With **Advanced options** off, at the
biggest **Text size**, open the Settings window (the gear) and make it short, so the **General**
tab doesn't fit. Scroll down with the mouse wheel and by dragging the scroll bar: only the tab's
contents move; the six tabs and the line under them stay at the top, and the scroll bar starts
just under that line. The version, the build and the two links are at the end of the tab's
contents (scroll to the bottom). Scroll **General** halfway, open **Library**, scroll it to the
end, then go back to **General**: it's still halfway, and **Library** is still at its end when
you open it again. In the **Restore** tab (with a backup), **Restore...** still opens its
confirmation in front, and **Cancel** closes it. Drag a pinned favourite's handle in **Library**
(session AL): the drop line still shows. Then the same on the addon's page in **Nexus >
Options**: the grey "also under the gear" line and the tabs stay put while the tab scrolls, and
the page itself doesn't scroll (or only a little, when Nexus' window is very short). Tick
**Advanced options**, and try Pie UI's colours (session AA) and the smallest Text size: the same.

**AC6. [P4] The reworded help texts.** *(new, 2026-12-23)* With **Advanced options** off, hover or open
each of these and check it reads well, fits (no cut-off or very wide tooltip) and names what it
should:
- the **(?)** of **Wait until I've finished typing in chat** (General tab): on-screen buttons;
- the **Send log**'s first line: on-screen buttons;
- the tooltips of the library's search box and the quick menu's: notes;
- the tooltip of **Only active...** and, in a macro's **Where it's active**, the line under it:
  on-screen buttons;
- the **(?)** of **Map list** (Library tab): "after a game update".
Then tick **Advanced options**: the tab's own text says "editing lines as Raw text", and a macro's
**Advanced** section has the cooldown tooltip (on-screen buttons) and, with no file linked, the
text file link's help. Look at the two search tooltips and **Only active** in German, French or
Spanish too (session Q).

### X. Frame recorder and test checklists

Every X check up to X18 passed (X6 with `b01dbfd`; X9 again and X15 to X18 in an earlier game session,
build not noted): their text is in [Done](#done-passed-checks). X19 is new (2026-12-24).

Only in a build made on your own PC: a DLL from GitHub (any release, or a CI artifact) doesn't
have them. A local build has them whatever the version says (Dev, Beta or Rel); after the
first release (a Rel version), re-check X1 on a local build. Turn **Advanced options** on (options page,
Advanced tab). The recorder and the test checklists' buttons sit under the box. `docs/performance.md`, "The frame recorder", explains
the file; `docs/design.md`, "Test checklists", the checklists.

**X19. [P4] Old notes in the In-game tests window.** *(new, 2026-12-24)* Copy `in-game-tests.md` and
`screenshots.md` into a folder of their own and pick it with **Choose folder...** (pick your usual
folder again afterwards). Use two checks you haven't marked yet:
- mark both **Fail**, each with a note. In the copy, add `*(re-test, 2026-12-24: test)*` after both
  titles and click **Reload**: no choice is picked, the note field is empty, and a grey line says
  **Last time: Fail** with the build and your note;
- **Copy report** and paste it: both say `changed (was FAIL)`, without the notes;
- mark the first **Pass**, then tick **Show passed checks**: the grey line is gone and its note is empty;
- type a note on the second without picking a result: the grey line goes and only the new note is
  there; pick **Fail**: the new note stays, and **Copy report** has it;
- click **Clear**: the choice and the note are both gone. **Clear** the first one too.

### AG. Pasted characters (by hand)

*(owner, 2026-12-12: run it next.)* Which characters outside your PC's code page the game's
chat shows when **pasted**, the only way the game takes them (session AF). The results decide
whether an automatic paste is worth building (`docs/todo.md`, "Special characters the code page
lacks", step 4) and which characters it would allow. This needs no addon build: you paste by
hand from `docs/reference/paste-test.txt` (its top says how). Every line starts with `/s`, so it
goes to Say; do it in your home instance. Each character has a label in front (the last hex
digit of its code point), so a blank still shows which one it was.

AG1, AG3 and AG4 were answered on 2026-12-12 at the largest chat font size, and AG2 at the
smallest (in [Done](#done-passed-checks)); the results are in
`docs/reference/gw2-chat-characters.md`, "Pasted, every character" and "The smallest font
size".

**AG6. [P4] Alt codes straight into the game's chat.** *(question; new, 2026-12-12; needs a keyboard with a number pad: the owner's has none, 2026-12-12)* Press Enter to
open chat, then with Num Lock on, hold **Alt**, type the number on the number pad and let go:
`0169` (`©` expected), `0149` (`•`), then `3` (♥ in old DOS codes), `1` (☺) and `14` (♫).
Escape to close chat without sending. What appeared for each (the character, `?`, another
character, or nothing)?

### M. Text size

Every M check passed (M1 to M5 with `44fe326`, 2026-12-13): their text is in
[Done](#done-passed-checks).

### AT. Special character window

Every AT check passed (`81c6e37`): their text is in [Done](#done-passed-checks).

## Report template

```
Build: (stamp from the log)   Nexus version: (Nexus version)   System: (system)   Nexus and addon language: (languages)   Game language:
AK6 (which box, if one crashed or changed?):
AV1  AV3 (did anything go out?):  AV5  AV6  AV7  AV8  AV9  AV10 (was anything sent after the restart?):  AV18  AV11  AV13  AV14  AV15  AV17  AV19  AV21  AV22 (did the box start again, or was anything sent?):  AV23  AV24  AV25  AV31 (which place?):  AV20 (language and text size of what doesn't fit):  AV28  AV29 (did the game hang or stutter?):
AY14  AY17 (did a message cover the list, or leave the screen?):
AN11
BA1 (was anything sent that you didn't click?):  BA2  BA3 (did a drag ever send or open something?):  BA4  BA14 (was anything sent without your click?):  BA15 (did a click land on Send, or the camera stop?):  BA16  BA17 (did the schedule ever turn off?):  BA5  BA6  BA7  BA8  BA18  BA19  BA9  BA11  BA12  BA20  BA21  BA10 (text size and window size):  BA13 (text size and Nexus font):
AQ20 (did a step key send anything?):  AQ12
E2 (which numbers; what does chat show in front of the message?):  E4  E6  E3 (who saw what?):  E5 (which channel, if anything was sent?):  E7
AU1  AU2  AU3  AU6 (did Ctrl+F1 send anything after the move?):  AU10 (was anything ever sent by itself?):  AU4  AU5 (any time that should be taken but isn't?):  AU15  AU12  AU14 (read-only, and nothing lost?):  AU7  AU8  AU9  AU11  AU16  AU17  AU18:  AU13
AP1  AP2  AP3 (did Ctrl+F1 send anything after the move?):  AP15 (was the note ever sent?):  AP5  AP7  AP9  AP10  AP11  AP8  AP4  AP6  AP12  AP16 (did a chain step ever send only one of its lines?):  AP17 (was a button ever out of view?):  AP13  AP14
R5  R7
J9  J14  J15 (did a cut-off code ever list anything?):  J19 (which hover text didn't say it?):  J16  J18 (a line missing, or a wrong name or channel?):  J17 (what did the older version show?):
W1
V10 (any Alt code giving another character?):  V11 (at which width did a bar show?):
G3 (where did it appear?):  G7 (did the names show in full?):
AM14
AO5
AW23
AW24

AI3 (anything private in it?):  AI4 (any field not filled in?):  AI5 (still filled in after signing in?):  AI7  AI6
H3  H1  H2  H5  H6  H9  H10  H4 (map: mode, map id):  H7  H8
AR5  AR6  AR8  AR2 (did a macro row take a drop?):  AR3  AR4  AR9  AR11 (what was open or closed wrongly?):  AR7  AR10 (the Sort A-Z? window's text):
U2  U1  U4 (did the name clash show an error?):  U5  U6  U7  U3
AL10 (did a click send anything but the current step?):  AL11 (was anything ever sent?):  AL1  AL2  AL3  AL4  AL6  AL7  AL12  AL8  AL5  AL9  AL13
N4  N7
I5
Y5  Y7  Y10  Y11
BB1 (did a row open the wrong macro?):  BB2 (a problem missing, or one that isn't true?):  BB3 (text size and language):
K1  K6  K8  K2  K3  K4  K5  K7  K9
S1  S2  S3
AS1  AS3  AS4 (which boss, any wrong step or waypoint?):  AS5  AS6 (packs and chains run, any wrong step or waypoint?):  AS7 (did any letter arrive wrong?):
Q6  Q7  Q9   Translations that read oddly:
AZ1  AZ2  AZ3   Portuguese that reads oddly or is cut off:
AA5 (did a colour ever change back by itself?):  AA6 (milliseconds a frame, untouched and dragging):  AA3 (theme names tried; anything hard to read?):  AA4 (colours back after a reload?):
AC4  AC5  AC6
X19
AG6 (what each Alt code gave):
Nexus log warnings:
```

## Done (passed checks)

Checks that passed, or that failed and then passed their re-check after the fix. Nothing here
needs running again. If a later change affects one, it moves back up into its session and the
Progress table.

| Check | Result | Build | Notes |
|---|---|---|---|
| AE1 | Passed | `a8017f3` | The test set imported; no red line on a Western PC (Windows-1252). |
| AE2 | Passed | `a8017f3` | Smallest chat font: 115 of 121 shown; `ˆ ˜ · ¸ ƒ ÿ` show as blanks. |
| AE3 | Passed | `a8017f3` | Largest chat font: 115 of 121 shown; `ˆ ˜ ¤ · ƒ ÿ` show as blanks (`¤` shows only at the smallest size, `¸` only, barely, at the largest). Results in `docs/reference/gw2-chat-characters.md` and the wiki chart. |
| AE4 | Passed | `625d6dc` | Another player in the party sees the same as AE2 and AE3 showed in Say. |
| AE5 | Passed | `625d6dc` | The test folder and its import file deleted. |
| AG1 | Answered | - | Pasted by hand, no build (2026-12-12, largest font). The pasted `/s` worked: every line went to Say. After about a dozen lines the game suppressed messages ("excessive messaging"), so the owner made a squad and pasted the rest there. |
| AG3 | Answered | - | Part 2 pasted in full (P66 to P143), nothing skipped. |
| AG2 | Answered | - | The 22 lines at the smallest chat font size (5 screenshots, 2026-12-12): everything that showed at the largest size showed here too, and many of its blanks show (☀ ☎, all box drawing, all but ▓ of the blocks, ⓵ to ⓾, ₣ ₤ ₧, Hangul). The allow-list stays as drafted. The chat input box draws like the largest size: a character can look blank there and show once sent. |
| AG4 | Answered | - | 29 screenshots, all at the largest chat font size: 1,162 of 2,245 characters showed, about 1,130 of them outside Windows-1252. Results in `docs/reference/gw2-chat-characters.md`, "Pasted, every character". |
| AF1 | Passed | `625d6dc` | The lab is in a local build, behind Advanced options, with the code page line. |
| AF2 | Answered | `625d6dc` | E1a (`WM_UNICHAR` ★): nothing in the box, though the call returned 1 (also to `UNICODE_NOCHAR`); E1b (`WM_IME_CHAR` ★): nothing; E1c (`PostMessageW` `WM_CHAR` ★): `?`. The game's window isn't a Unicode window. No message types ★. |
| AF3 | Answered | `625d6dc` | E2a to E2d (`WM_PASTE`, `WM_CHAR` 0x16, Ctrl in the window thread's key state + V, Ctrl + V as messages), each run twice with `★♥č test` on the clipboard: nothing pasted. E2c's Ctrl went down and came back. No paste without `SendInput`. |
| AF4 to AF6 | Not needed | `625d6dc` | They paste with a way from AF3, and none worked. |
| AF7 | Skipped | - | Optional; the owner chose not to change Windows' settings. |
| AF8 | Passed | `625d6dc` | The "Char lab" log lines came with the report. |
| AH1 | Passed | `643d72d` | The lab has the E6 section with E6a, E6b and E6c. |
| AH2 | Answered | `643d72d` | E6a (one `SendInput` call): nothing pasted. Windows took all 4 events, Ctrl was down only 1 to 2 ms and up again afterwards. The game seems to read the keys once a frame, so Ctrl was already up. |
| AH3 | Answered | `643d72d` | E6b (Ctrl up after two frames): `★♥č test` pasted. Ctrl down 33 ms, up again afterwards. |
| AH4 | Answered | `643d72d` | E6c (Ctrl held 50 ms): pasted. Ctrl down 53 to 54 ms, up again afterwards. |
| AH5 | Passed | `643d72d` | Holding Pause: "a key or button was still held after 2 s (key 0x13)", nothing pasted. |
| AH6 | Answered | `643d72d` | With E6b, the box showed the text copied before E3, not `E3 AFTER`: the game reads the clipboard during the Ctrl+V itself (E3 put `E3 AFTER` on 0 ms after the paste), and the text was back on the clipboard. E3 refused text copied from Windows 11 Notepad (it adds "DataObject", "Ole Private Data" and "EnterpriseDataProtectionId") or a Chromium browser ("HTML Format"); the text from E4b's **Copy** (text only) was used instead. |
| AH7 | Answered | `643d72d` | E4a (`/p abc`, a line break, `def`): the box switched to party chat and showed `abc def`; the line break became a space and nothing was sent. E4b (250 characters): the ruler stopped at 199, the same limit as typing. |
| AH8 | Passed | `643d72d` | The "Char lab" log lines came with the report. |
| AJ1 | Passed | `107273f` | The editor's red lines, Advanced options off and on. |
| AJ2 | Passed after a re-test | `11a9624` | Sent with Send now and the hotkey, the clipboard back both times, no key stuck (after SEC-079 and SEC-080). |
| AJ3 | Passed | `a5a22d0` | Keys held: it waited for F2, refused after 2 s with F2 or the right mouse button held, nothing sent or pasted, no key stuck. |
| AJ4 | Passed | `107273f` | A picture and a file on the clipboard refused, nothing lost. Note: the error text shows on screen, but may be cut off at smaller resolutions (owner, 2026-12-13). Alerts have line breaks since 2026-12-28: N6. |
| AJ5 | Passed after a re-test | `11a9624` | An empty clipboard: sent, and empty again afterwards. |
| AJ6 | Passed after a re-test | `11a9624` | Text copied in Windows 11 Notepad and in a browser: sent, and the text is back. |
| AJ7 | Passed | `107273f` | Kept out of clipboard history. |
| AJ8 | Passed | `a5a22d0` | Two pasted lines in order, and a whisper with a typed name and a pasted message; the clipboard back after each. |
| AJ9 | Passed after a fix | `6baa4ee` | Ctrl+V as a game key: with Dodge on Ctrl+V (bindings saved), Send now on a pasted line was refused and named the action. It pasted with `a5a22d0`: the check used the key files' previous read (fixed in PR #218). |
| AJ10 | Passed | `107273f` | A low frame rate. |
| AJ11 | Passed | `107273f` | Alt-Tab away: never pasted into another window. |
| AJ12 | Passed | `6baa4ee` | Replacing characters that can't be sent: Yes/No, Raw text rows, and no "/" brought to the start (SEC-046), Advanced options off and on. |
| AJ13 | Passed | `11a9624` | A picture with the clear setting off: refused, with Advanced options off and on; the picture stayed. |
| AJ14 | Passed | `11a9624` | The clear setting on: a picture and a file cleared and the line sent, copied text put back, two pasted lines sent. |
| AJ15 | Passed, one step skipped | `11a9624` | Cells or formatted text refused and kept, `Say` leaves the picture alone, Shift held, Advanced options off, still ticked after a restart. The step with the Chat key unbound wasn't run (owner, 2026-12-24: it shouldn't hold up the release); in the code, a send without a Chat key stops before the clipboard is cleared. |
| AJ16 | Passed | `11a9624` | Only HTML on the clipboard: refused with the clear setting off and on. A first FAIL was a run with the wrong macro. |
| AK1 | Passed | `44fe326` | Fast typing: every character arrived, in order, in every field listed, Advanced options off and on. |
| AK2 | Passed | `44fe326` | Keys and characters reached the game after a field (Enter, Escape, a click, Alt+Tab). |
| AK3 | Passed | `44fe326` | Typing in Nexus' own text fields works as before. |
| AK4 | Passed | `44fe326` | A hotkey never fired while typing in a field, and fired after. |
| AK5 | Passed | `44fe326` | Accented letters, a dead key and pasted `★ ♥` arrived as typed and pasted. |
| A1 | Passed | `fe94522` | Loading, the version and stamp, the icon, the options page and its links, the imports/exports folders. |
| A1b | Passed | `fe94522` | The examples on a first run, Add the example macros, Replace, and the trash bin. |
| A3 | Passed | `95b3a16` | The test macros in `Test`. |
| A4 | Passed | `95b3a16` | The line editor: raw text, the counter (yellow and red are easy to see), 50 lines at most. |
| A5 | Passed | `95b3a16` | Saving: the tree, lines, expanded folders and selection after a restart; `macros.json.bak`. |
| A6 | Passed | `95b3a16` | A broken `macros.json`: restored from the backup, the error shown, the unreadable file kept. |
| A7 | Passed | `24b8ded` | A broken `settings.json`: restored from `settings.json.bak` with the error shown; both broken: defaults, macros untouched; a deleted file is a reset. |
| A2 | Passed | `05e35d1` | Building the tree. |
| B1 | Passed | `95b3a16` | Send now types `test 1` in Say and chat closes. |
| B2 | Passed | `c474e28` | Two lines in order and channels, an emote, a 196-character line; accents, – , “ ” and € typed as code page bytes (re-tested after SEC-045). |
| B3 | Passed | `95b3a16` | Right-click > Send now. |
| B3b | Passed after a re-test | `81c6e37` | Preview in the game's chat look. |
| B6 | Passed | `c474e28` | Characters the code page lacks (★ ♥ č): red line naming them (Advanced options off and on), Preview and Send now refused, chat never opened; `x!Hop` sent once they were taken out. |
| B4 | Passed after a fix | `757aa8a` | Leftover chat text is cleared before typing (failed with `95b3a16`: `leftover/s test 1` was sent; fixed in PR #142). |
| B5 | Passed | `95b3a16` | 4-5 lines to different channels, sent a few times: all arrive in order. |
| B7 | Passed | `81c6e37` | Preview matches chat. Whether the game adds an "Incoming Broadcast" line by itself wasn't answered. |
| C1 | Passed after a fix | PR #83 (`7a24eb6`) | Failed with the PR #81 build (the message after Tab was lost); fixed in PR #82 with pauses after `/w ` and Tab. Whispers send properly (ping 65-68 ms). |
| C2 | Answered | PR #81 | The game needs Tab for whispers: a space or a pasted `/w Name message` doesn't move to the message box. |
| C3 | Passed | PR #83 (`7a24eb6`) | The error window stays in front of the library. |
| D1 | Passed | PR #83 (`7a24eb6`) | Refused with the error, shown in front of the library. |
| D2 | Passed | `757aa8a` | A held modifier: refused. |
| D3 | Passed | `757aa8a` | Chat key not set: refused. |
| D4 | Passed | `757aa8a` | Busy: the second click is ignored. |
| D5 | Passed | `757aa8a` | Interrupting with Escape. |
| D6 | Passed | `757aa8a` | Not in game: refused. |
| F2 | Passed | `bd31bfc` | Mouse hotkeys need Ctrl, Alt or Shift; left and right buttons refused. |
| F3 | Passed | `bd31bfc` | Using a hotkey (tested with Ctrl+Shift+F1): sent once when held or pressed twice; Ctrl+Mouse 4 while moving the camera. |
| F4 | Passed | `bd31bfc` | Not while typing in chat or a text box. |
| F5 | Passed | `bd31bfc` | A shared hotkey and a missing Chat key: nothing sent, explained. |
| F6 | Passed | `bd31bfc` | Hotkeys kept after a reload. |
| F7 | Passed | `bd31bfc` | An old plain Mouse 4 hotkey: shown in red, never fires. |
| F8 | Passed | `bd31bfc` | GW2's default keys noted under the hotkey. |
| F9 | Passed | `bd31bfc` | The hotkey cooldown and the 1-second guard. |
| F1 | Passed after a re-test | `dd81092` | Setting a hotkey, with Ctrl+Shift+F1 (Ctrl+F1 is another program's Windows shortcut on the tester's PC); the missed-key error. |
| F10 | Passed | `dd81092` | Another program's Windows shortcut: the Set... hint, the red line, Check my setup. |
| F11 | Passed | `dd81092` | The "Your game keys" steps pop-up on the first Set... |
| F12 | Passed | `dd81092` | The Game keys section: where the keys come from, Read them again, Open the folder. |
| F13 | Passed | `dd81092` | A game key: the clash pop-up, Pick another key, Use it anyway, the yellow line. |
| F14 | Passed | `dd81092` | A Nexus keybind on the key: the error and the red line. |
| F15 | Passed | `dd81092` | Check my setup: hotkey clashes and the game keys line. |
| AB1 | Passed | `dd81092` | The setting: off by default, the delay 2 to 10 s, kept after a reload. |
| AB2 | Passed | `dd81092` | Off: still refused, your chat text untouched. |
| AB3 | Passed | `dd81092` | Held while chat is open, then sent after the delay; your own text sent as typed. |
| AB4 | Passed | `dd81092` | The delay starts over when chat opens again or the game loses focus. |
| AB5 | Passed | `dd81092` | One macro at a time; hotkeys never wait. |
| AB6 | Passed | `dd81092` | Cancel, and turning the setting off. |
| AB7 | Passed | `dd81092` | Dropped with an alert: chat open too long, a map change, the macro deleted. |
| AB8 | Passed | `dd81092` | The box: shown with the library closed, movable, grows with the text size. |
| X1 | Passed | `53ef2ff` | The recorder is hidden while Advanced options are off. |
| X2 | Passed | `53ef2ff` | Start, mark and stop; the live line; the perf folder. |
| X3 | Passed | `53ef2ff` | No input disturbed while recording. |
| X4 | Passed | `53ef2ff` | Stops at the time limit, when Advanced options go off, and on unload. |
| X5 | Passed | `53ef2ff` | `perf_report.ps1`'s summary. |
| X7 | Passed | `53ef2ff` | The sample library: added before the recording starts, once. |
| X8 | Passed after a re-test | `53ef2ff` | The In-game tests window; re-tested for text that wraps at the window edge and headers cut with ... |
| X10 | Passed | `bd31bfc` | The report's first line: Nexus version (matches Nexus), system and languages filled in. |
| X12 | Passed | `aa8bd12` | A big library's tree: rows in place while scrolling, dragging far down, the sideways scrollbar, a search. |
| X13 | Passed | `aa8bd12` | Saving a big library: after a wait, straight after an edit (unload within a second), Back up now. |
| X6 | Passed after re-tests | `b01dbfd` | A 10-minute recording with the 1,065-macro sample library: 0.96% of the frame, the hook 45 us; one 3.18 ms frame from the first search (fixed after); the library open at 0.55 ms a frame, accepted by the owner. |
| E1 | Passed | `9b2c948` | As commander a Broadcast squad line goes out as a squad broadcast; otherwise as squad chat. |
| AD1 | Passed | `9b2c948` | The Send one line at random tick box, its tooltip and hint, with Advanced options off and on. |
| AD2 | Passed | `9b2c948` | Send now: one line each time, never the same twice in a row; the status line. |
| AD3 | Passed | `9b2c948` | A hotkey, the quick menu and waiting for chat: one line each; the send log. |
| AD4 | Passed | `9b2c948` | An empty line is never sent; two lines take turns. |
| AD5 | Passed | `9b2c948` | Every line checked: a too-long line refuses every send, no Split button. |
| AD6 | Passed | `9b2c948` | The random (3) tag in the library and quick menu; the hover previews and Preview. |
| AD7 | Passed | `9b2c948` | Kept after a reload, Duplicate, the .txt warning, a .json export and import. |
| AD8 | Passed | `9b2c948` | The Welcome (random) example. |
| X11 | Passed | `9b2c948` | Copy buttons for the PowerShell commands in the In-game tests window. |
| X14 | Passed after a re-test | `9b2c948` | Searching while you change things: a changed line, a renamed folder, the quick menu, a hotkey in another language (re-tested with `rally`). |
| X15 | Passed | - | The lists come from a folder. Build not noted: the owner ran it in an earlier game session (reported 2026-12-24). |
| X16 | Passed | - | The screenshot mode, there and back. Build not noted: the owner ran it in an earlier game session (reported 2026-12-24). |
| X17 | Passed | - | The screenshot mode when something goes wrong. Build not noted: the owner ran it in an earlier game session (reported 2026-12-24). |
| X18 | Passed | - | Set up this group. Build not noted: the owner ran it in an earlier game session (reported 2026-12-24). |
| X9 | Passed after a re-test | - | The Screenshots needed window. Build not noted: the owner ran it in an earlier game session (reported 2026-12-24). |
| L1 | Passed | `2ca43dd` | Game input after everything: movement, skills, Tab, modifier combos, hotkeys' own game actions, mouse, camera and chat; no key stuck. |
| L3 | Passed | `2ca43dd` | Unloading within a second of a rename and a text size change: both kept. |
| W3 | Passed | `2ca43dd` | An update. |
| W4 | Passed | `b07d110` | What's new: opened at launch after the update to the 2026.12.09.1951 release, showing that release's changes. |
| W5 | Passed | `2ca43dd` | Advanced options on. |
| V1 | Passed | `2ca43dd` | The header. |
| V2 | Passed | `2ca43dd` | Line rows. |
| V3 | Passed | `2ca43dd` | Folding sections. |
| V4 | Passed | `2ca43dd` | Big text. |
| V6 | Passed | `2ca43dd` | Split a long line. |
| V8 | Passed | `2ca43dd` | Dragging lines. |
| V5 | Passed | `2ca43dd` | Advanced on. |
| V7 | Passed | `05e35d1` | Toolbar, hover preview and empty texts. |
| V9 | Passed | `05e35d1` | A new macro's first line. |
| G1 | Passed | `2ca43dd` | Right-click menu. |
| G4 | Passed | `2ca43dd` | Favourites. |
| G6 | Passed | `2ca43dd` | Favourite folders and the limit. |
| G5 | Passed | `2ca43dd` | Recently sent. |
| G2 | Passed | `05e35d1` | The quick menu key. |
| P1 | Passed | `2ca43dd` | Finding by name. |
| P2 | Passed | `2ca43dd` | Lines, recipients, hotkeys, accents. |
| P3 | Passed | `2ca43dd` | While searching. |
| P4 | Passed | `2ca43dd` | Clearing and keys. |
| P5 | Passed | `2ca43dd` | Text size and narrow windows. |
| P6 | Passed | `2ca43dd` | Only active here. |
| P8 | Passed | `2ca43dd` | Search in the Quick Access menu. |
| P9 | Passed | `2ca43dd` | Searching a big library. |
| T1 | Passed | `2ca43dd` | A newer library opens read-only. |
| T2 | Passed | `2ca43dd` | Fields from a newer version are kept. |
| T3 | Passed | `2ca43dd` | An unknown channel. |
| T4 | Passed | `2ca43dd` | Importing a newer export. |
| T5 | Passed | `2ca43dd` | Trash bin times and maps visited. |
| T6 | Passed | `2ca43dd` | A save that fails, then works. |
| R1 | Passed | `2ca43dd` | The tabs. |
| R2 | Passed | `2ca43dd` | The safety copy (backups off). |
| R3 | Passed | `2ca43dd` | Backups on. |
| R4 | Passed | `2ca43dd` | Only when changed. |
| R6 | Passed | `2ca43dd` | Other files in the folder. |
| R8 | Passed | `2ca43dd` | Backups in the background. |
| O1 | Passed | `2ca43dd` | Delete and restore. |
| O2 | Passed | `2ca43dd` | Folder gone. |
| O3 | Passed | `2ca43dd` | Name taken and drag. |
| O4 | Passed | `2ca43dd` | Empty and saved. |
| O5 | Passed | `2ca43dd` | Turned off. |
| Y1 | Passed | `2ca43dd` | Three ways in. |
| Y2 | Passed | `2ca43dd` | The same settings. |
| Y3 | Passed | `2ca43dd` | Buttons. |
| Y4 | Passed | `2ca43dd` | Pop-ups in both places. |
| Y6 | Passed | `2ca43dd` | Window. |
| Y8 | Passed | `2ca43dd` | Check my setup. |
| Y9 | Passed | `2ca43dd` | Channel names after macros. |
| AI1 | Passed | `107273f` | The Help menu's four links, Advanced options off and on. |
| AI2 | Passed | `107273f` | The toolbar fits or wraps at both text sizes. |
| Z1 | Passed | `107273f` | Opening the Send log. |
| Z2 | Passed | `107273f` | Sends listed. |
| Z3 | Passed | `107273f` | Refused, failed and ignored. |
| Z4 | Passed | `107273f` | Copy, clear and privacy. |
| Z6 | Passed | `107273f` | Many sends. |
| I1 | Passed | `2ca43dd` | Time and random. |
| I2 | Passed | `2ca43dd` | Removed placeholders. |
| I3 | Passed | `2ca43dd` | Left alone. |
| I4 | Passed | `2ca43dd` | Too long once filled in. |
| I6 | Passed | `6baa4ee` | The GW2 API blocked in `hosts`: `{map}` refused with "couldn't be reached", nothing sent; fine again once unblocked. (Rewritten 2026-12-13: the game can't be played offline.) |
| I7 | Passed | `2ca43dd` | Typing while it prepares. |
| I8 | Passed | `2ca43dd` | A damaged map cache. |
| I9 | Passed | `2ca43dd` | Map names in another language. |
| J1 | Passed | `2ca43dd` | Export. |
| J2 | Passed | `2ca43dd` | Import with conflicts. |
| J3 | Passed | `2ca43dd` | Undo. |
| J3b | Passed | `2ca43dd` | Choosing items. |
| J4 | Passed | `2ca43dd` | Files and folders. |
| J5 | Passed | `2ca43dd` | Focus. |
| J6 | Passed | `2ca43dd` | Trash bin stays out. |
| J7 | Passed | `2ca43dd` | A whole library. |
| J8 | Passed | `2ca43dd` | A file that isn't UTF-8. |
| J10 | Passed | `2ca43dd` | Preview marks. |
| J11 | Passed | `2ca43dd` | Export a selection. |
| J13 | Passed | `2ca43dd` | Where it came from. |
| J12 | Passed | `24b8ded` | From Blish HUD, re-tested after the import was rewritten for SEC-041, SEC-043 and SEC-044: imports as before. |
| N1 | Passed | `2ca43dd` | Looks and buttons. |
| N2 | Passed | `2ca43dd` | Queue and the game. |
| N3 | Passed | `2ca43dd` | Text size. |
| N5 | Passed | `2ca43dd` | Check my setup from a failed send. |
| S4 | Passed | `44fe326` | Off by default: with `"advanced_options"` deleted from `settings.json`, the box starts unticked. |
| M1 | Passed | `44fe326` | The choices: **Nexus font** on a first run, the windows on screen, the sizes change within a frame (no entries noted). |
| M2 | Passed | `44fe326` | Everything follows the chosen size. |
| M3 | Passed | `44fe326` | Nothing cut off at the biggest size. |
| M4 | Passed | `44fe326` | The size is saved. |
| M5 | Passed | `44fe326` | Font reload. |
| Q1 | Passed | `44fe326` | Following Nexus. |
| Q2 | Passed | `44fe326` | Picking a language. |
| Q3 | Passed | `44fe326` | German in the windows: nothing cut off reported. |
| Q4 | Passed | `44fe326` | Accented letters. |
| Q5 | Passed | `44fe326` | Names in Nexus. |
| Q8 | Passed | `44fe326` | Messages and key names. No translation reported as reading oddly. |
| AA1 | Passed | `44fe326` | A folder's colour. |
| AA2 | Passed | `44fe326` | Without Pie UI. |
| AC1 | Passed | `44fe326` | Framed tabs. |
| AC2 | Passed | `44fe326` | Version and links at the bottom. |
| AC3 | Passed | `44fe326` | Tooltips clear of the cursor (no notes on sizes or contrast). |

**A1. Loading.** Start the game. In the Nexus log: `Loaded 2026.MM.DD.HHMM (build abc1234, 2026-MM-DD HH:MM UTC).`
(the build's version and stamp; `+changes` after the commit if it was built with uncommitted
edits) and no warnings. Right-click the DLL > Properties > Details: File version and Product
version show the version, Comments shows the same stamp.
The chat bubble icon (a speech bubble with a lightning bolt, since 2026-11-25; re-check it with
a build from then on) is in the Nexus bar, sharp at the bar's size, and turns cream while the
mouse is over it. Clicking it opens and closes the library; so does your
library key. Nexus > Options > Addons > Chat Messages shows the version, the build stamp under it
("Build abc1234, ..."), and an **Open macro library** button that works.
Under the build stamp: **Chat Messages on GitHub** and **ArenaNet's macro policy** in the link
colour, underlined. Hovering one shows the hand cursor and its address; clicking it opens that
page in your browser (the repository; ArenaNet's "Policy: Macros and Macro Use"). Back in the
game, keys and Tab work. The line under them says the addon only sends messages you start.
In the addon folder, `imports\` and `exports\` exist (delete both before starting the game to
check they're created).

**A1b. Example macros.** Close the game. In the addon folder, rename `macros.json` to
`macros.keep.json` and `macros.json.bak` to `macros.keep.bak` (if you have them), and in `settings.json` delete the lines
`"examples_added": true`, `"welcome_shown": true` and `"welcome_pending"` (keep the file valid JSON). Start the game:
the examples are added without asking and the welcome offers the tour (session W); **Not now**: the library has an
**Examples** folder with Hello, Basics, Placeholders and Filters (Filters has In WvW and In
Lion's Arch inside), in the addon's language, and no macro has a hotkey. Preview `Two channels`
and `Roll a die`. In PvE, `Stack on tag` is dimmed (WvW only) and `Meet at the bank` too unless
you're in Lion's Arch. Delete the Examples folder and restart: it doesn't come back. On the
addon's page in Nexus options, click **Add the example macros**: the library opens and asks "Add
the examples again?" (they were added before); **Add**: a new Examples folder, selected. Rename it
to `Mine`, move it into another folder, and add a macro of your own inside it. Click the button
again: "Replace the examples?" names `Mine`, counts its folders and macros (yours included) and
says the old one goes to the trash bin. **Cancel**: nothing changes. Again, **Replace**: a fresh
Examples folder in `Mine`'s place (same folder), and `Mine` with your macro is in the trash bin.
No "Examples (2)" anywhere. Restore `Mine` from the bin: it comes back beside the new one; click
the button: the prompt names the new Examples folder, not `Mine`. Turn the trash bin off in the
options: the prompt says the old folder is deleted for good. Then close the game, delete
the new `macros.json` and `macros.json.bak`, put `macros.keep.json` and `macros.keep.bak` back
under their old names, and start again: your own library, no examples added.

**A3. The test macros.** In `Test`, create these (you'll use them in later sessions):

| Name | Lines |
|---|---|
| `Say` | Say: `test 1` |
| `Two` | Map: `test map`, then Party: `test party` (Say twice if you're not in a party) |
| `Whisper` | Whisper to **your own character name**: `test whisper` |
| `Emote` | Current channel: `/wave` |
| `Long` | Say: 196 characters (paste `1234567890` 20 times and delete 4) |
| `Accents` | Say: `héllo wörld ñ ü – “quotes” €` |
| `Fill` | Say: `fill` (B3b, F8 and session I change its line) |
| AM1 | Passed | `05e35d1` | Opens at the pointer, fully on the screen. |
| AM2 | Passed | `05e35d1` | Folders open in place. |
| AM3 | Passed | `05e35d1` | Closes after one send. |
| AM5 | Passed | `05e35d1` | The idle timer. |
| AM6 | Passed | `05e35d1` | Drag it. |
| AM7 | Passed | `05e35d1` | Keep it here. |
| AM8 | Passed | `05e35d1` | Map change and another program. |
| AM9 | Passed | `05e35d1` | Your keys and mouse while it's open (most important). No key reached the game that shouldn't have, as far as the owner could tell. |
| AM10 | Passed | `05e35d1` | A long list. |
| AM11 | Passed | `05e35d1` | The right-click menu is unchanged. |
| AM12 | Passed | `05e35d1` | Advanced options on: AM1 to AM3 and AM7 look and work the same (AM4 failed, see it). The linked-macro part wasn't tested; it's AM14 now. |
| AM13 | Passed | `05e35d1` | Saved settings. |
| AM4 | Passed | `8f37fc8` | Keep-open on and off. Failed with `05e35d1` (fixed); the 2026-12-19 "failure" was a note box left focused in the library, which takes the keys and closes the window on a click. |
| AO1 | Passed | `05e35d1` | The menu. |
| AO2 | Passed | `05e35d1` | Macro and Folder go where they did. |
| AG5 | Passed | `8f37fc8` | What another player sees: the owner's report said ok with no notes (2026-12-19). |
| W2 | Passed | `8f37fc8` | The tour, including the toolbar step about the New button. |
| AO3 | Passed | `8f37fc8` | The button picker. |
| AO4 | Passed | `8f37fc8` | Picking one. |
| AO6 | Passed | `8f37fc8` | Advanced options on. |
| Z5 | Passed | `8f37fc8` | From a failed send (marked ok in the report; it was skipped with `05e35d1` for lack of a linked macro). |
| AR1 | Passed | `11a9624` | Sorted A-Z by default, and still sorted after a game restart. |
| AS2 | Passed | `8f37fc8` | Run one meta with the chain: ok, no notes on the meta, a wrong step or the matched waypoints (report left that blank). |
| AT1 | Passed | `81c6e37` | Picking. |
| AT2 | Passed | `81c6e37` | The characters arrive in chat. |
| AT3 | Passed | `81c6e37` | How it looks. |
| AT4 | Passed | `81c6e37` | It closes, and the game keeps its keys. |
| AT5 | Passed | `81c6e37` | Nexus' fonts. |
| AT6 | Passed | `81c6e37` | Raw text and undo (Advanced options on). |
| A8 | Passed | `233e5e4` | Typing as soon as the name box opens: no letter reached the game. |
| AV12 | Passed | `233e5e4` | The default sound: every sound plays, and once when a box is due. |
| AV26 | Passed | `233e5e4` | Quitting or unloading while a sound plays: no hang. |
| AV27 | Passed | `233e5e4` | Own WAV files; the last sentence needs AV25's macro. |
| AN1 | Passed | `233e5e4` | Turn one on. |
| AN2 | Passed | `233e5e4` | A macro's button sends. |
| AN3 | Passed | `233e5e4` | Move and lock. |
| AN4 | Passed | `233e5e4` | Clicks never reach the game, and a drag never sends (most important). |
| AN5 | Passed | `233e5e4` | Hidden while not playing, and the show/hide key. |
| AN6 | Passed | `233e5e4` | A folder's button. |
| AN7 | Passed | `233e5e4` | Dimmed and greyed buttons. |
| AN8 | Passed | `233e5e4` | Random-line macros. |
| AN9 | Passed | `233e5e4` | Open in the library. |
| AN10 | Passed | `233e5e4` | Text size. |
| AN12 | Passed | `233e5e4` | Saved settings. |
| AQ1 | Passed | `233e5e4` | New > Chained macro. |
| AQ2 | Passed | `233e5e4` | Turning the window on. |
| AQ3 | Passed | `233e5e4` | The main button sends, and stays. |
| AQ4 | Passed | `233e5e4` | Prev, Next and Start over. |
| AQ5 | Passed | `233e5e4` | The tooltips. |
| AQ6 | Passed | `233e5e4` | The right-click menu. |
| AQ7 | Passed | `233e5e4` | A press must start on the button. |
| AQ8 | Passed | `233e5e4` | Dimmed outside the chain's map. |
| AQ9 | Passed | `233e5e4` | Make this the current step. |
| AQ10 | Passed | `233e5e4` | Deleting, moving out, the trash bin. |
| AQ11 | Passed | `233e5e4` | Kept across maps and restarts. |
| AQ13 | Passed | `233e5e4` | The quick menu's search: names only, no Enter. |
| AQ14 | Passed | `233e5e4` | Other ways to send never move the chain. |
| AQ15 | Passed | `233e5e4` | The example chain. |
| AQ16 | Passed | `233e5e4` | The waypoint links, in game. |
| AQ17 | Passed | `233e5e4` | Advanced options on and off. The part with a linked macro wasn't run (no linked macro). |
| AQ18 | Passed | `233e5e4` | Text size. |
| AQ19 | Passed | `233e5e4` | The title row: a little space, and it drags. |
| P7 | Passed after a re-test | `233e5e4` | Passed its re-test: the search in the quick menu window. |
| P10 | Passed after a re-test | `233e5e4` | Passed its re-test: the arrow keys. The linked macro point wasn't run (no linked macro). |
| AW1 | Passed | `233e5e4` | Open it. |
| AW2 | Passed | `233e5e4` | Search. |
| AW3 | Passed | `233e5e4` | The filters. |
| AW4 | Passed | `233e5e4` | The details. |
| AW5 | Passed | `233e5e4` | Get a pack. |
| AW6 | Passed | `233e5e4` | A taken name. |
| AW7 | Passed | `233e5e4` | A file from the website. |
| AW10 | Passed | `233e5e4` | Looks. |
| AW11 | Passed | `233e5e4` | Advanced options on. |
| AW12 | Passed | `233e5e4` | Frame rate. |
| L2 | Passed after a re-test | `cd8f408` | Unloading while sending and after `{map}`, and five times in a row: no freeze. |
| AW8 | Passed | `cd8f408` | The pack library can't be reached. |
| AW9 | Passed | `cd8f408` | Closing in the middle. |
| AW13 | Passed | `cd8f408` | Connect a folder. |
| AW14 | Passed | `cd8f408` | Update, with your own changes. |
| AW15 | Passed | `cd8f408` | The update's rows. |
| AW16 | Passed | `cd8f408` | The trash bin. |
| AW17 | Passed, two parts can't be run | `cd8f408` | A chain and a linked macro. No pack has a new order in a chain or a scheduled macro yet. |
| AW18 | Passed | `cd8f408` | The library can't be reached while updating. |
| AW19 | Passed | `cd8f408` | Updating while sending. |
| AW20 | Passed | `cd8f408` | The update window's looks. |
| AI8 | Passed | `cd8f408` | Discord Post. |
| AV30 | Passed | `71e8bd9` | Own sounds on a network drive that works: refused, and back once the folder is on the PC. |
| AN14 | Passed | `71e8bd9` | A scheduled macro's right-click menu: its box opens and closes, nothing sent. |
| AN13 | Passed | `71e8bd9` | The menu item on a macro, a folder and a chain. |
| L5 | Passed | `71e8bd9` | Unloading with a sounds folder that doesn't answer. |
| AW22 | Passed | `71e8bd9` | The toolbar's Get packs button. |
| AW21 | Passed | `71e8bd9` | Only packs I don't have. |
| N6 | Passed | `71e8bd9` | A long alert fits the screen. |
| AV2 | Passed | `2802f3b` | Start, countdown and Send; nothing before the click. |
| AV4 | Passed | `2802f3b` | Skip sends nothing. |
| AV16 | Passed | `2802f3b` | The quick menu and New > Button open boxes and send nothing. |
| AY1 | Passed | `2802f3b` | Backup, format 4 and back again. |
| AY8 | Passed | `2802f3b` | A whole short event. |
| AY9 | Passed | `2802f3b` | Clicks that must not send. |
| AY10 | Passed | `2802f3b` | Go to stage. |
| AY11 | Passed | `2802f3b` | A start time. |
| AY12 | Passed | `2802f3b` | A restart in the middle. |
| AY3 | Passed | `2802f3b` | Moving macros in and out. |
| AY2 | Passed | `2802f3b` | Making a chain, and its pages. |
| AY4 | Passed | `2802f3b` | Same message as the stage before. |
| AY5 | Passed | `2802f3b` | Trash bin, export, import, share code. |
| AY6 | Passed | `2802f3b` | Release 2026.12.28.2303 opens it read-only; nothing lost. |
| AY7 | Passed | `2802f3b` | Search, order, filters, Advanced options. |
| AY13 | Passed | `2802f3b` | A real evening. |
| AY15 | Passed | `2802f3b` | Two boxes at once. |
| AY16 | Passed | `2802f3b` | Looks. |
| AX1 | Passed | `2802f3b` | What goes along. |
| AX2 | Passed | `2802f3b` | GitHub's form comes up filled in. |
| AX5 | Passed | `2802f3b` | A new version, and somebody else's pack. |
| AX3 | Passed | `2802f3b` | Too big to paste. |
| AX4 | Passed | `2802f3b` | What the library wouldn't take. |
| AX6 | Passed | `2802f3b` | Your stars. |
| AX7 | Passed | `2802f3b` | Ratings in the list. |
| AX8 | Passed | `2802f3b` | Looks. |

**A4. The line editor.** On `Two`:
- *(advanced option)* Open **Advanced** at the bottom and pick **Edit the lines as: Raw text**: it
  shows `/m test map` and `/p test party`. Add a row `/sagen hallo` (German) and a row
  `/dire salut` (French); back in **Lines** they show as Say lines.
- The counter is **right of** each message box: `23/199`. On `Long` it shows 199/199 (196 plus
  `/s `) in bright red. Delete characters: it's yellow from 150 to 179 and grey below 150
  (question: are yellow and red easy to see in game?). Type one more than 199: the count is red
  and a red line under the row says "Over 199 characters: this line won't be sent." Put `Long`
  back to 196 characters.
- **Add line** stops at 50 lines (try on a scratch macro, then delete it).

**A5. Saving.** Close the game normally (or unload the addon in Nexus > Addons), start it again:
the whole tree, every line, expanded folders and selection are as you left them.
`<GW2>\addons\GW2_Chat_Messages\` has `macros.json` and `macros.json.bak`.

**A6. A broken file.** Close the game. Open `macros.json` in Notepad, delete the first `{` and
save. Start the game: the Nexus log says the file couldn't be read and the macros were restored
from the backup, and the error window shows the same (What you did: "Started the game"); the
library shows your macros (maybe missing the very last change); a
`macros.json.unreadable-<date>` file is in the folder. Nothing is lost.

**A2. Building the tree.** Tick **Arrange the library by hand** first (gear > Library tab, *How macros look*): the library is sorted A-Z by default now, and these steps need the hand order. In the library:
- **New** > **Folder** (toolbar) → name `Test`. In it, **New folder inside** five times, one inside the
  next, so the deepest is 6 folders deep. A 7th folder inside the deepest one is refused with a
  "levels deep" message: "New folder inside" isn't offered there, so select the deepest folder
  and click **New** > **Folder** in the toolbar. A macro inside the deepest folder is allowed.
- A second folder or macro called `test` (any case) in the same folder is refused ("There is
  already a ..."). *Re-check: the error opens in a window and isn't cut off* (N1 looks at that
  window in detail).
- Rename (right-click > Rename), Move up / Move down (a folder keeps the place you give it while the setting is ticked), **Sort contents A-Z**, Expand all / Collapse
  all: each does what it says.
- Drag a macro into another folder, and drag a folder into a folder: both move. Dragging a folder
  into its own sub-folder, or so that it would end up more than 6 deep, is refused. (Dragging by
  the grab handle: U7.) With the `fe94522` build, dragging by the handles moved nothing (only a
  row's name took the drop); fixed in PR #140, passed with `95b3a16`.
- Delete a folder with macros in it: with the trash bin on (the default) it goes straight to
  the **Trash bin** at the bottom of the tree (session O tests the bin). *Re-check the old
  pop-up:* untick the trash bin in the addon's Nexus options, delete another folder with macros
  in it: it asks first, its text about what's inside wraps and can be read in full, then it's
  removed. Tick the trash bin again.

**B1. `Say`.** Click **Send now** with the mouse over the addon window. `test 1` appears in Say
chat and chat closes again; the status says "Sent 1 line." If it fails, the error window says why;
copy it, and say which part:
- chat didn't open at all ("chat didn't open"), or
- chat opened but stayed empty (the game ignores our typed text: we'd need the clipboard way), or
- the text was typed but not sent ("the game didn't take the message").

**B2. More lines and kinds.** `Two`: both lines arrive, in order, in the right channels. `Emote`: your character
waves. `Long`: arrives in full. `Accents`: every character arrives exactly as written, – , “ ”
and € included.

**B3. Right-click.** Right-click `Say` in the tree > **Send now**: same as the button.

**B5. Many lines in a row (new 2026-11-25).** Make a macro with 4 or 5 lines, each to a
different channel you can use (for example Party, Squad, and `/g1` to `/g5` for the guilds
you're in), then send it a few times. Every line arrives, in order, each in its channel. If one
is ever missing, say which one and where you were: the gap between lines then gets longer.

**B6. Characters the game can't take.** With **Advanced options** off. In `Test`,
make a macro `Stars`, Say: `x!★Hop ♥ č`. Under the line, in red: "Characters that can't be typed
into chat on this PC: ★ (U+2605), ♥ (U+2665), č (U+010D). This line won't be sent." (on a
Western PC; the stars may show as `?` in the addon's font, the codes are right); its tooltip says
why. **Preview** and **Send now**: the error window ("Line 1: it has characters that can't be
typed into chat on this PC: ..."), chat never opens and nothing is sent. Take the three
characters out: `x!Hop` is sent. If you imported Blish HUD macros with ★ or ☀ (J12), they're
refused the same way. Then tick **Advanced options**: the same red line under the line, under
**Lines**.

**B4. Leftover text.** *(failed with `95b3a16`: `leftover/s test 1` was sent; fixed in PR #142, passed
with `757aa8a`)*
- Open chat yourself, type `leftover`, press Escape (GW2 keeps the text). Send `Say`: only
  `test 1` arrives, in Say. Then open chat yourself: the box is empty.
- Again, but type `leftover`, move the cursor to the middle with the left arrow key, then Escape.
  Send `Say`: only `test 1` arrives (End moves the cursor to the end first).
- With an empty box (nothing left over), send `Emote` (a **Current** line, `/wave`): your
  character waves. Then put chat on another channel yourself (type `/p ` or `/g ` and Escape, or
  pick it on the chat window's tab) and send a Current line like `Fill` set to Current: it goes to
  that channel, not Say. (Question: does Backspace in an empty box change the channel?)
- Type `/w YourName` yourself (the recipient box opens), Escape, then send `Say`: only `test 1`
  arrives, in Say. Tell what you saw if anything else happens.
- As a commander (skip if you can't tag up): type `leftover` in the squad broadcast box, Escape,
  send a broadcast line: only its message is broadcast.
- Watch for a hitch: sending with leftover text, and with an empty box, never freezes or
  stutters the game (the clear takes about 4 frames).

**C2. Whisper without Tab (answered 2026-11-25).** Typing `/w YourName test` by hand opens the
recipient and message boxes after `/w `, but a space after the name stays in the name box, and
pasting `/w YourName test` puts everything in the name box. So the game needs Tab, and the addon
keeps pressing it (only inside the chat box). Nothing to re-run.

**C1. Whisper.** Send `Whisper` (to yourself): it arrives as a whisper, with the whole message.
Then, with chat closed, press **Tab** a few times: it targets enemies as normal. Send `Whisper` 5
times in a row (wait for each), then Tab again: still normal. *Re-check (2026-11-25):* this failed
with the PR #81 build (the name went into the recipient box, the message box stayed empty,
nothing was sent and no error showed). The addon now waits for the game after `/w ` and after
Tab. Also try it in a busy place (a big meta event or a WvW zerg, low frame rate): if the message
is still lost there, say so, and the waits get longer. A lost message shows **no error**: the
addon can't see which box the game is typing into, and an empty Enter closes chat as if the
whisper went out. So check in chat that each whisper arrived with its message.

**C3. The error window stays in front.** With the library open, make a send fail: open chat
yourself (press Enter in game, leave it open), then click **Send now** on any macro. The error
window ("A text box is open in game...") shows **in front of** the library. Click in the library
(e.g. on another macro): the error window stays in front, and you can still type in the library's
search box. Click **OK**: it closes. (With the PR #81 build it opened behind the library.)

**D1. You're typing.** Open chat and type something. Move the mouse to the addon window and click
**Send now** on `Say` (the click takes focus from chat; if chat closes, say so). Expected: refused,
"A text box is open in game", and your own text is untouched.

**D2. Modifier held.** Hold Shift, click **Send now**, keep holding for a second: refused with
the "Shift, Ctrl, Alt or Windows key is held down" message. Repeat with Ctrl.

**D3. Chat key not set.** Clear **Chat** in Nexus Game Keybinds; send `Say`: refused with
"Nexus doesn't know your "Chat" key". Set it back afterwards.

**D4. Busy.** Click **Send now** on `Two` twice quickly: the second click is ignored ("Already
sending a macro.") and `Two` arrives once.

**D5. Interrupting.** Send `Two` and, while the first line is going out, press Escape yourself
(or click into the game). The send stops and the error window says why. The game menu must **not** open (we send
at most one Escape). Report what you see in chat.

**D6. Not in game.** Log out to character select, open the library from the Nexus bar and send
`Say`: refused, "Not in game". (If the bar isn't there on character select, mark skipped.)

**F1. Setting one.** *(passed with Ctrl+Shift+F1, `dd81092`)* First check Ctrl+F1 is free: run `tools\hold_hotkey.ps1 -Key F1 -Ctrl` beside the game. If it
says "already another program's Windows shortcut", use Ctrl+Shift+F1 wherever this list says
Ctrl+F1 (and try to find the program: report it); otherwise press Enter in it. On `Say`, open **Hotkey and favourite**, click **Set...** and press Ctrl+F1: the editor and the tree show
`Ctrl+F1`. **Set...** then Escape: cancelled, `Ctrl+F1` stays. **Set...** then plain Tab, plain
Enter or Ctrl+Escape: refused, with the reason in the error window. Closing the window while it waits for a key also
cancels it.
A key that never reaches the addon: if Ctrl+F1 still isn't recorded, about a second after you
press it the editor stops waiting and the error window says "Ctrl+F1 never reached this addon:
Nexus, another addon or another program's shortcut...". Then look for Ctrl+F1 in Nexus'
**Options > Keybinds** and in programs running beside the game (overlays, voice chat, your
graphics card's software; report what has it), and use Ctrl+Shift+F1 wherever this list says
Ctrl+F1. If Ctrl+F1 works now, give it to something in Nexus' Keybinds for a moment instead (any
addon's bind), try **Set...** with it to see the error, then put that bind back. No error for:
Alt+Tab away and back during **Set...** (also holding a key while you come back), a Windows-key
shortcut, Ctrl+Mouse 4 with the cursor outside the game's window (windowed mode, or over the
taskbar), and plain Escape (it cancels).

**F10. Another program's Windows shortcut.** *(new, 2026-12-03)* Run
`powershell -NoProfile -ExecutionPolicy Bypass -File tools\hold_hotkey.ps1 -Key F11 -Ctrl` beside
the game: it holds Ctrl+F11 the way an overlay does. On `Say`, click **Set...** and press
Ctrl+F11: nothing is recorded and no error shows, and about 4 seconds after **Set...** a yellow
line under the prompt says "Pressed a key and nothing happens? Windows may be giving it to another
program as a shortcut...". Escape cancels. Press Enter in the script's window, and set Ctrl+F11 on
`Two` (it's recorded). Start the script again and keep `Two` selected: within a minute the
**Hotkey and favourite** header says "(another program uses the key)" and a red line under the
hotkey says another program uses Ctrl+F11. In the settings, **Check my setup** > **Check now**:
"Hotkeys: 1 clash(es)" with "Ctrl+F11 (Two): another program's Windows shortcut" (it may say
"Hotkeys: checking..." for a moment). Press Enter in the script, wait a minute (or reselect `Two` after a minute): the
warnings go, and **Check now** says "Hotkeys: no clashes". Then clear `Two`'s
hotkey. With Advanced options on and off, the same.

The game-keys checks (F11 to F15, new 2026-12-03) need the game's **Options > Control Options**
and Nexus' **Options > Keybinds**. Note anything you change there and put it back at the end.
`docs/wiki/Game-Keys.md` explains the files.

**F11. The steps pop-up on the first Set...** *(new, 2026-12-03)* The first time you click
**Set...** with this build, a pop-up "Your game keys" lists the three steps (Options (F11) >
Control Options, **Save Bindings**, then **Done, read them now**), with **Done, read them now** and
**Not now**. Click **Not now**: it closes and the editor waits for a key; press Escape. Click
**Set...** again: no pop-up this time, it waits for a key at once (Escape). `settings.json` has
`"game_keys_asked": true`; after a game restart it still doesn't show. In the settings (**General**
tab, **Game keys**), **How to save them...** shows the same pop-up; **Done, read them now** closes
it. Did any key you pressed while it was open reach the game?

**F12. The Game keys section.** *(new, 2026-12-03)* In the settings' **General** tab, under
**Check my setup**, **Game keys** says where the keys come from: "From Nexus' copy of your game
keys (date)", "From your saved bindings (name.xml, date)" or "Only GW2's default keys are known...".
Note which, and the "Nexus keybinds: N read." count. Hover the (?): it names the three files. Then
in the game: **Options > Control Options > Save Bindings**, name it `Test keys`. Click **Read them
again**: within a second it says "From your saved bindings (Test keys.xml, today's date)". **Open
the folder** opens `Documents\Guild Wars 2\InputBinds` with `Test keys.xml` in it. The addon never
changed that file (its date stays the time you saved it). If the section showed a yellow "Over 30
days old" line before you saved, it's gone now.

**F13. A game key: the clash pop-up.** *(new, 2026-12-03)* In the game's Control Options, give an
action you rarely use the **secondary** key Ctrl+Shift+F3 (note which action), **Save Bindings**
(over `Test keys`), and **Read them again** in the settings. On `Two`, **Set...** and press
Ctrl+Shift+F3: nothing is saved yet; a pop-up "This key is already used" says "You pressed
Ctrl+Shift+F3 for "Two"..." and, in yellow, `Ctrl+Shift+F3 is "<the action>" in your game keys (from
your saved bindings, date), so pressing it does both`. Click **Pick another key**: the editor waits
for a key again; press Escape: `Two` still has no hotkey. **Set...**, Ctrl+Shift+F3 again, **Use it
anyway**: saved. The editor shows the same yellow line under the hotkey, and the folded **Hotkey and
favourite** header says "(it's a game key)". Press Ctrl+Shift+F3 in the game: `Two` is sent and the
game action happens too. Also: **Set...** on a macro and press plain `F` (Interact): the pop-up names
"Interact" (or what F is for you); **Pick another key**, Escape. Then in the game remove the
Ctrl+Shift+F3 binding again, **Save Bindings**, **Read them again**: the yellow line goes. Keep
`Two` on Ctrl+Shift+F3 for F15.

**F14. Nexus keybinds.** *(new, 2026-12-03)* In Nexus' **Options > Keybinds**, give any addon's
keybind (note which, and its old key) Ctrl+Shift+F4. Within a minute (or **Read them again**):
- on `Say`, **Set...** and press Ctrl+Shift+F4: the key doesn't reach the addon, and about a second
  later the error window says `Ctrl+Shift+F4 is the Nexus keybind "<its name>", which keeps the
  key...` (not the general "never reached this addon" text);
- with that keybind on the key, a macro that already has Ctrl+Shift+F4 (set it before you give it
  to Nexus) shows a red line under the hotkey, "is the Nexus keybind ... so this hotkey never fires",
  and the header says "(a Nexus keybind keeps the key)"; pressing it doesn't send the macro.
Put the Nexus keybind back as it was, then clear the macro's hotkey.

**F15. Check my setup: clashes and game keys.** *(new, 2026-12-03)* With `Two` on Ctrl+Shift+F3
(F13) and the Ctrl+Shift+F3 game binding back for a moment (save and **Read them again**), give
`Emote` the same hotkey as `Say` (both active everywhere), then **Check my setup > Check now**:
- "Hotkeys: N clash(es)" lists "Ctrl+F1 (Say): also on Emote (Ctrl+Shift+F1 if F1 uses it), active in the same place" (and the
  same for `Emote`) before `Ctrl+Shift+F3 (Two): game key "<the action>" (from your saved bindings,
  date)`;
- "Game keys: from your saved bindings (date)" is OK (green).
Remove the game binding again, **Save Bindings**, **Read them again**, clear `Emote`'s and `Two`'s
hotkeys, **Check now**: "Hotkeys: no clashes" (or only F10's line if its script runs). To see the
Note: rename `Test keys.xml` to `.txt` for a moment (and if Nexus' `GameBinds.xml` exists, skip
this part), **Read them again**: the section says where it now comes from, and Check my setup's
Game keys line follows it ("only GW2's defaults known" is a **Note** with the steps). Rename it
back. With Advanced options on and off, F11 to F15 look the same.

New 2026-12-03 (**Wait until I've finished typing in chat**, [Sending
macros](wiki/Sending-Macros.md#waiting-until-youve-finished-typing)). Have chat visible and the
send log open (library toolbar > **Send log**) to see each step. "Open chat and type" means: press
your chat key, type a few letters (`hello`), and leave the box open without sending.

**AB1. The setting.** Settings (gear) > **General**: a **Sending macros** section just above
*Advanced options*, with **Wait until I've finished typing in chat** unticked (the default) and,
greyed out, "Send it this long after chat closes: 2 seconds (2 to 10)". Tick it: the number box
works; type 1 (it becomes 2), 11 (it becomes 10), then 3. Reload the addon (or restart the
game): still ticked, still 3. The (?) explains it.

**AB2. Off still refuses.** Untick it. Open chat and type, then **Send now** on `Say`: refused
("A text box is open in game..."), nothing typed into your chat box (your `hello` is still
there, unchanged), the log says **Refused**, and no waiting box. Tick it again (3 s) for the rest.

**AB3. Held, then sent.** Open chat and type `hello`, then **Send now** on `Say` (click it with
the mouse while chat stays open). A small box appears near the top centre: `"Say": waiting for
chat to close...` with **Cancel**; nothing is typed into your chat box and the log shows **Waiting
for chat**. Press Enter to send your own `hello`: it goes out exactly as you typed it. The box
counts down (`sends in 3 s`, 2, 1), then `Say` goes out normally, the box goes away, and the log
row turns **Sent** with "(Waited N s for chat.)". Afterwards: Tab targets, movement and your
skills work as usual. **Question:** was the 3 s delay long enough, or did the chat box popping
open surprise you?

**AB4. The delay starts over.** Hold `Say` again as in AB3 and close chat with Escape this time
(the box counts down). During the countdown: open chat again: the box goes back to "waiting for
chat to close...". Close it: a full 3 s again. During the next countdown, Alt+Tab to another
window for a few seconds and back: a full 3 s again after you're back, never sent while you were
away. Then it goes out.

**AB5. One at a time, hotkeys never wait.** Open chat and type, then pick `Two` in the quick
menu (right-click the chat bubble icon): held, the box shows `"Two"`. While chat is still open,
press `Say`'s hotkey (Ctrl+Shift+F1): the letters/keys go to chat as usual and nothing is held or
listed. **Send now** on `Say`: refused (""Two" is waiting for chat. Cancel it first.");
**Send now** on `Two`: refused ("It's already waiting for chat."). Close chat and, during the
countdown, press Ctrl+Shift+F1: nothing extra is sent, and the log lists it **Ignored** ("A macro
was waiting for chat."). `Two` then goes out once.

**AB6. Cancel and turning it off.** Hold `Say` (chat open), click **Cancel** in the box: the box
goes, nothing is sent (not even after closing chat), no alert, and the log row says **Not sent**
"You cancelled it.". Hold it again, then untick the setting in the settings window: same, with
"Waiting for chat was turned off.". Tick it again.

**AB7. Dropped with an alert.** (a) Hold `Say` and keep chat open for over a minute: a Nexus
alert ""Say" wasn't sent: chat was open too long.", the box goes, the log says **Not sent**.
(b) Set the delay to 10, hold `Say`, close chat, and before the countdown ends take a waypoint
to another map: after the loading screen, an alert "...wasn't sent: you changed map." and
nothing is sent there. (c) Hold `Two`, then delete `Two` in the library (it goes to the trash
bin): an alert "...wasn't sent: it was deleted.". Restore `Two` from the bin, and set the delay
back to 3.

**AB8. The box itself.** Hold a macro with the library **closed** (from the quick menu): the box
still shows. Drag it to another place; the next time a macro waits it appears there (also after
reloading the addon). With a large text size (Settings > **Look and language**) the box grows
with its text and nothing is cut off. Do AB3 once more with **Advanced options** on: the same.

**E1.** Add a Squad line with **Broadcast** ticked. As commander it goes out as a squad broadcast;
when you're not commander, the same macro is sent as normal squad chat.

**AD1. The tick box.** Make a macro `Greet` in `Test` with three lines to Say: `hi one`,
`hi two`, `hi three`. **Send one line at random** is just above the lines, unticked. Hover it:
the tooltip explains it. Tick it: the grey line under it says "Each send picks one of these
lines." Remove two lines: it says "Add more lines: each send picks one." (no error); put them back.
The box and the hint look the same with **Advanced options** off and on.

**AD2. Send now.** Click **Send now** on `Greet` six times, a second or more apart: each time
exactly **one** line goes out in Say, never the same one twice in a row, and all three come up.
The status line under the buttons says "Sent line N of 3 (picked at random)." with the line that
went. Afterwards keys, Tab and typing in chat work normally.

**AD3. Hotkey, quick menu and waiting for chat.** Give `Greet` a free hotkey and press it a few
times (a second apart): one line each time. Send it from the quick menu: one line. Open the game's
chat, type a few letters, then **Send now** with "Wait until I've finished typing in chat" on:
after you close chat, one line goes. The **Send log** lists each send as "Sent line N of 3
(picked at random)."

**AD4. Empty lines and two lines.** Add an empty fourth line: send `Greet` several times, nothing
empty is ever sent and the tag still says `random (3)`. Delete the empty line and line 3: the two
lines take turns.

**AD5. Every line checked.** Paste text into line 2 until it's over 199 characters: the red
message under it says "Shorten it: this macro sends one line at random...", with no **Split into
two lines** button. **Send now** is refused **every** time (not only when line 2 would have been
picked), and the error names Line 2. Untick the box: the **Split** button is back. Put line 2
back and tick the box again.

**AD6. Tags and previews.** In the library, `Greet` shows `[random (3)]` after its name; with
**Show each macro's channels after its name** on (Settings), `[random (3), Say]`. The quick menu
shows the same, with the setting off and on. Hovering `Greet` in the library or the quick menu:
the preview says "Sends one of these lines, picked at random." above the lines. **Preview** in the
editor lists all three lines under "One of these lines is sent, picked at random."

**AD7. Kept and shared.** Restart the game (or reload the addon): `Greet` is still ticked.
Right-click > **Duplicate**: the copy is ticked. Right-click > Export: hovering **Save as a .txt
file** and **Copy the lines as text** warns that a .txt file doesn't keep it; save it as .txt
anyway: the status line says the same. Export `Greet` as .json and import it (keep both): the
copy is ticked.

**AD8. The example.** Settings > **Add the example macros** (or a first run): Examples > Basics
has **Welcome (random)**, ticked, with three greetings to Say and the `random (3)` tag. Send it
twice: two different greetings.

**X1. Hidden while the box is off.** With Advanced options off, the options page's **Advanced**
tab shows no frame recorder. Turn the box on: it appears under it.

**X2. Start, mark and stop.** Pick **5 minutes**, click **Start recording**: no recording
starts yet. It asks "Add the sample library first?" with **Add it, then start**, **Start without
it** and **Cancel**. Click **Cancel**: nothing recorded, no file. Click **Start recording** again,
then **Start without it**: the recording starts. The live line
shows the time, the game's ms a frame and fps, and this addon's average and maximum, and
changes every second. Click **Mark** twice. Open the library, send `Long`, close the library,
open the quick menu and close it. Click **Stop recording**: "Last recording" names the file and
says "stopped by you". **Open the perf folder** opens `<addon>\perf\` with that
`perf_..._UTC.csv`.

**X7. The sample library.** *(new, 2026-11-28)* Stopped, click **Start recording** and then
**Add it, then start**:
- "the recording starts in a moment" shows; about 2 seconds later the live line starts;
- the library has a new top-level folder **Perf sample library** with Area 01 to Area 10, Area 01
  open down to Group A > Set 1 > Deeper > Deepest;
- the Nexus log says `added the sample library (1046 macros)`, and `macros.json` has it after
  the save;
- the first second of the file has no `save macros` event, and its addon time is like the rest.
Stop it. Click **Start recording** again: it now says the sample library is in your library,
with **Start recording** and **Cancel** only, and adds nothing more. Send one sample macro with a
hotkey (Ctrl+Alt+Shift+F1, on any map; F2 if one of your own macros already has F1): it goes to party (or "not in a party"), never to say or map. Delete
the folder afterwards (or keep it for X6). Also click **Add it, then start** and at once
**Cancel**: no recording and nothing added; turn Advanced options off while it waits: nothing
starts.

**X3. No input disturbed while recording.** During X2 and X4, play normally: movement, skills,
Tab targeting, chat, and a macro hotkey all work as usual, and `Long` arrives complete.

**X4. Stops by itself.** Start a 5-minute recording and wait: it stops at 5:00 and says
"stopped at the time limit". Start another and turn **Advanced options** off: it stops ("stopped
when Advanced options were turned off"). Turn the box back on, start one more and unload the
addon in Nexus > Addons: the unload finishes at once, and the file ends with a `stop: unload` event row.

**X5. The summary.** Run
`powershell -NoProfile -ExecutionPolicy Bypass -File tools\perf_report.ps1 -Dir <addon>\perf`
on the X2 file (move the later ones aside, or use `-File`): it shows the game and addon
numbers, the sections, "By what you were doing" with "library open" and "sending" rows, and
both marks.

**X8. The In-game tests window.** *(passed after a re-test, `53ef2ff`)* With Advanced options off, the options
page shows no checklist buttons and the Quick Access right-click menu has no **In-game tests**
or **Screenshots needed**. Turn the box on: both show. Open **In-game tests** (from either):
- it lists this file's sessions (from the chosen folder since 2026-12-22: X15), tier by tier, each header
  with its letter, title, priority and "n of m marked", and inside it what the session needs;
- mark one check **Pass**, one **Fail** with a note, one **Skip**: the counts change ("... of
  them passed"); *(changed, 2026-12-02)* the passed one disappears straight away, and a session
  whose checks all passed is left out; tick **Show passed checks**: they're back, with their
  Pass, and **Clear** takes a mark off; **Hide marked checks** hides the Fail and Skip too;
- *(new, 2026-12-02)* add `*(re-test, 2026-12-02: test)*` after a check's title in
  `docs\in-game-tests.md` and click **Reload**: that check shows a yellow **Re-test** tag (its tooltip
  says it was run before); without the label no tag shows;
- **Copy report** and paste it into a text file: the report template, the Build line with this
  build's stamp, " ok", " FAIL" and " skip" after those ids, and the note after the Fail;
- close it, unload and load the addon, open it again: the marks and the note are still there
  (`checklist.json` in the addon folder);
- *(new, 2026-12-02)* a second after a mark, `checklist_report.txt` in the addon folder has a
  "written ... UTC" line, the same text as **Copy report** and the pictures ticked as taken; mark
  another check and open it again: it has that mark too, with a newer time; then unload, put a
  `{` at the start of `checklist.json`, load and open the window: it says the file wasn't read
  and that `checklist_report.txt` keeps a copy; mark a check: the report file's first line says
  it only has the marks made since the game started, and `checklist.json` is unchanged (take the
  `{` out again afterwards);
- change a marked check's text in `docs\in-game-tests.md` and click **Reload**: that
  check shows its old mark as a grey **Last time** line (since 2026-12-24: X19) and " changed" in the
  report; the others keep their marks.
- *(new, 2026-12-05)* make the window narrow (drag its edge in) and then wide: the text of a
  session's intro and of each check fills the line and wraps only at the window's edge (no short
  lines, no line starting with a comma); list items (`- `) start on their own line, with their
  continuation joined to them; a session header that doesn't fit ends with `...` and shows its
  full text in a tooltip; open **Screenshots needed**: the same for its text and headers.

**X6. A recording of real use.** *(failed with `53ef2ff`, 2026-12-05: the addon took 2.6 ms a frame with the library open, 4.45% of the frame on average; failed again with `864a8bf`, 2026-12-05: the library open was down to 0.37 ms, but the save took 5.9 ms in one frame, a search about 2 ms a key and twice a second, and the open In-game tests window was counted as the addon's; re-run with the fixes: the save copies a slice a frame, searches keep their folded text, and the test windows are timed apart; failed again with `aa8bd12`, 2026-12-05: 1.27% of the frame on average, the library's search 2.2 to 3.5 ms twice a second while a search was typed, and about 110 spikes of 3 to 13 ms outside every timed part; re-run with the cursor and the search timed on their own and the search's check made cheaper; failed again with `9b2c948`, 2026-12-06: the search is fixed (0.001 ms a frame), but the addon took 1.31% of the frame on average and 127 frames over 2 ms, all of them in measuring a new game cursor (up to 42 ms in one frame, 52 cursors measured); re-run with the cursor measured on its own thread; failed again with `2912e26`, 2026-12-07: 1.16% of the frame and 78 frames over 2 ms, all in the cursor part: asking Windows which cursor shows (`GetCursorInfo`) took up to 19 ms while the game changed it; re-run with the cursor checked only on its own thread; passed with `b01dbfd`, 2026-12-07: 0.96% of the frame, the cursor 0.000 ms, the hook 45 us, one 3.18 ms frame from the first search filling its cache (fixed: the cache is now filled ahead of the first search), and the library open at 0.55 ms a frame against 0.04 ms in gameplay, accepted by the owner)* The recording to keep, for how much the addon costs while it's
used (the first one, on 2026-11-28, had an empty library that was never opened: 0.024 ms a frame,
which says nothing about the library or the quick menu). Use the sample library: pick **10
minutes**, click **Start recording** and **Add it, then start** (or **Start recording** if it's
there from X7). It's about 1,050 macros in 163 folders with 22 hotkeys, five to ten times a big
real library, so if it passes, a real one does. Clicking **Mark** before each step:
1. Two minutes of normal play with everything closed.
2. Open the library, click through a few folders and macros, type in the search box, then clear
   it. Leave it open for a minute while you play.
3. Open the quick menu (pop-up key and Quick Access icon) a few times; search in it once.
4. Send five macros: from the library, the quick menu and a hotkey (a sample one,
   Ctrl+Alt+Shift+F1); `Long` once.
5. Change a macro (a line's text) so it saves; open the options page for a moment.
6. Close everything and play until it stops.
Then run `powershell -NoProfile -ExecutionPolicy Bypass -File tools\perf_report.ps1 -Dir <addon>\perf`
(it reads the newest recording; the window's **Copy** button copies it with your addon folder filled in) and keep its output with the results. Passes when:
the addon's average stays under 1% of the frame; no frame over 2 ms in the addon whose sections
add up to it (one that doesn't is the system pausing the game, not the addon); the hotkey hook's
maximum stays under 1 ms (1000 us); and no `library open` or `sending` row is much slower than
`in gameplay`. You can keep **In-game tests** open to read the steps: its time is shown on a
line of its own (`Not counted above: the test checklist windows`) and isn't part of the addon's.
The report also says how many slow frames were **mostly in timed parts** (those count against
the check) and how many **mostly in no timed part**, and shows the cursor and the search on their
own lines: keep the whole output, it says where the rest of the time went.

**X11. Copy buttons for commands.** In **In-game tests**, open session X: under
X6's text a **Copy** button stands before its `powershell ... perf_report.ps1 ...` command.
Hover **Copy**: the tooltip
shows the command with `<addon>` replaced by your addon folder, in single quotes if the path has a space or other sign.
Click it and paste into a PowerShell window in the repository folder: it runs and prints the
summary of your newest recording. A check with no command shows no button.

**X14. Searching while you change things.** With the sample library (X7):
type `rally` in the library's search box. Select a macro whose line matches and change its line
so it no longer says rally: it leaves the results at once (it stays selected, or the selection
clears). Type rally back in: it's found again. Rename a folder to `Zebra stripes`, search `zebra`: it's
found. Open the quick menu, search `zebra`: the macros in it that are active here are listed.
Change the language (Settings > **Look and language**) and search a hotkey's name as it's shown
in that language (German: `Strg`): the hotkey macros are found.

**X15. The lists come from a folder.** With this build loaded for the first
time, open **In-game tests** (options page, Advanced tab):
- it has no list, asks for the folder and shows only **Choose folder...**. Click it: Windows' own
  folder window opens in front of the game, which keeps running behind it (no freeze). Click the
  game: it takes keys and clicks as normal, no key is stuck, and the button now says **Show the
  folder window**, which brings that window back in front. Cancel it: nothing changes;
- click **Choose folder...** again and pick the repository's `docs` folder: the window shows the
  folder, `in-game-tests.md` with when it last changed (UTC), and the sessions. Marks you made
  with an older build are still there. **Screenshots needed** has its list too;
- change the text of a check that you marked, in `docs\in-game-tests.md`, save, and click
  **Reload**: the new text shows without a new DLL, and the check says its text changed. Undo
  the change and close and open the window: the old text is back, with its mark;
- **Copy report** and paste it: under the Build line, a `List: in-game-tests.md, last changed ...`
  line has the same date as the window;
- choose a folder without the two files: a red line says `in-game-tests.md` isn't in this folder,
  and the list read before stays. Choose `docs` again: the red line goes;
- restart the game and open the window: the folder is remembered. Click **Choose folder...**, leave
  Windows' window open and unload the addon in Nexus: that window closes and the game goes on as
  normal. Load the addon again: both windows still open and work.

If you play with the game in true full screen, say what happens when the folder window opens.
Under Wine or Proton, say whether it opens at all.

**X16. The screenshot mode, there and back.** Make a backup first (gear >
Backups > **Back up now**). Move the library window and the settings window somewhere you'll
recognise and give them an odd size. Now click this check's **Copy** button and paste the command in
a PowerShell window, which stays open until the end (don't copy it again later: in the demo library
it names the demo folder):
`Set-Location -LiteralPath <addon> ; Get-Item macros.json, settings.json | % { $_.Name, $_.LastWriteTime, (Get-FileHash $_).Hash }`.
- click **Use the demo library**: the window says to reload, and your own library is still there.
  Unload the addon and run the command again (Up arrow, Enter): these hashes and dates are the
  starting point;
- load the addon: the library is the demo one, and **Screenshots needed** opens by itself and
  says that screenshot mode is on. Your picture ticks are still there;
- rename a demo macro, change the text size, make a backup and an export. Unload, load: still the
  demo library, with your change. Then click **Set up this group** in group 2 and unload;
- run the command again (Up arrow): both hashes **and** both dates are the same as at the starting point;
- load the addon, click **Back to my own library**, unload and load: your own library, settings,
  hotkeys and favourites are back, the demo changes aren't in them, and the library and settings
  windows are where you put them, with their odd size. Restart the game: still so, and
  `screenshot_mode.json` is gone from the addon folder.

**X17. The screenshot mode when something goes wrong.** After X16. Each time, your own library
must be the one that comes back, with your windows in their places:
- **a normal restart:** with the demo library in use, close the game normally and start it again.
  Say which library you get: the demo one if Nexus unloads its addons when the game closes, else
  your own with a line in **Screenshots needed** that the last run didn't end cleanly. Both are fine;
- **a crash:** with the demo library in use, end `Gw2-64.exe` in Task Manager and start the game:
  your own library, and that line;
- **no demo folder:** click **Use the demo library**, unload, rename the addon folder's `demo` folder,
  load: your own library, and a line that the demo folder was missing. Rename it back;
- **a broken one:** the same, but put `x` in front of the text in `demo\macros.json`: the same line;
- **changed your mind:** click **Use the demo library**, then **Stay in my own library**, and reload:
  your own library.

**X18. Set up this group.** With the demo library in use, click **Set up this
group** in groups 1 to 4 and 6 to 9, one after another. Each time compare with the group's first line
and rows in the list: the right macros are there, the **Advanced options** box is as asked, and the
windows are fully on the screen, not over the Screenshots needed window's button. Also:
- group 1: the welcome shows; after **Not now**, What's new opens with the newest release's notes;
- group 4, with Advanced options on, then group 2: the box is off and Screenshots needed stays open;
- group 6: the on-screen buttons and the chain window are there;
- group 8: the Restore tab lists three backups and a safety copy;
- group 9: everything is in German but the Screenshots needed window; group 2 brings English back;
- groups 5 and 10 have no button and say so;
- **In-game tests** opened during a demo run still has your marks.

**X9. The Screenshots needed window.** Open **Screenshots needed** (from
the options page or Quick Access): it lists the pictures still needed or waiting on a retake,
group by group with what to set up first, each with its number, file name and what it shows (and
the retake's reason). Tick two as taken: the count changes, and **Copy the list of taken
pictures** copies their numbers and file names. Unload and load the addon: the ticks are kept.
Open **In-game tests** too, then turn Advanced options off: both windows stay open and still take
marks, while their buttons, the Quick Access entries, the frame recorder and the character lab's
window go. Close one: it can't be opened again until the box is ticked. Restart the game: both
are closed.

**L1. Game input after everything.** Movement keys, skills, Tab targeting, Shift/Ctrl/Alt combos,
the keys you used as hotkeys (doing their normal game action), left/right click, camera turning,
and the chat key all work normally. No key feels stuck.

**L3. Unloading saves what's waiting.** Saves are written in the background now. Rename a
macro and, right away (within a second), unload the addon in Nexus > Addons; do the same after
changing the text size on the options page. Load it again: the new name and the text size are
both there. The unload still finishes at once.

**W3. An update.** Put your own folder back (`GW2_Chat_Messages.keep` to `GW2_Chat_Messages`;
no `"welcome_shown"` in it yet). Start the game: no welcome (you have a library), and
`settings.json` gets `"welcome_shown": true`. This Dev build has no section of its own in the
changelog, so What's new doesn't open and `"notes_seen"` is set to this version.

**W4. What's new.** Needs a build whose `CHANGELOG.md` has a section for its version (run
`tools\set_version.ps1` on a test branch and build, or wait for the first release). In
`settings.json` delete `"notes_seen"`, or set it to an older version (`"2026.11.21.1412"`). Start
the game and load a character:
- **What's new in Chat Messages** opens once in game (not at character select), about half the
  screen at most, with the version's title, headings, bullets (nested ones indented) and a
  scrollbar when it's long; no `**` or backticks show;
- in German, French or Spanish it says the notes are in English;
- **Close**: `"notes_seen"` is this version; restart: it doesn't open again;
- set `"notes_seen"` back, untick **Show what's new after each update** in the window and close:
  the options page's box is unticked too; set `"notes_seen"` back again and restart: it doesn't
  open, and `"notes_seen"` is updated;
- by channel: on a test branch, add hand-made sections to `CHANGELOG.md` between `"notes_seen"`
  and this version, one each ending `(Dev)`, `(Beta)` and `(Rel)`, plus one older than
  `"notes_seen"`, then run `tools\set_version.ps1 -Channel Beta` and build. The window shows the
  Beta and Rel sections and this version's, newest first, but not the Dev one or the older one.
  Set `"notes_seen"` back each time, and run it again with `-Channel Rel`: the Rel ones only;
  with `-Channel Dev`: all but the older one;
- an older DLL: with `"notes_seen"` set to a newer version (`"2099.01.01.0000"`), start the
  game: nothing opens, and `"notes_seen"` is now this version.

**W5. Advanced options on.** Tick **Advanced options** and take the tour again: the same 8
steps; none points at the Advanced section; step 8 names the box.

**V1. The header.** Select `Two`:
- the name is at the top, with **Send now**, **Preview** and **...** on its row; under it in grey,
  as sentences with no dots (changed 2026-11-30): "At the top level." or "In Test." (the
  folders), "Hotkey Ctrl+F1." if it has one, and "Active everywhere." (or "Active in WvW.",
  "Active on 2 maps."...);
- **...** opens a small menu: **Rename** and **Delete** open their usual pop-ups, **Duplicate**
  makes `Two (2)`; delete the copy;
- **Send now** sends both lines; **Preview** shows the preview under the header; sending shows
  "Sending line 1 of 2..." under the header, in normal text, not yellow (changed 2026-11-30);
- select a folder: the same header with only **...** (Rename, Delete), the grey path and where
  it's active, then the folder level, what it contains, **Favourite**, **Where it's active** and
  the New folder/macro buttons;
- rename `Two` to something long (80 characters): the buttons go under the name, nothing runs off
  the right; rename it back.

**V2. Line rows.** On `Two`:
- under **Lines (2)** (with **Placeholders (?)** on the right; hover it: the list), each line is
  one row: a grab handle (dots), its number, the channel, the message, the count, up/down arrows
  and **X** (handle new 2026-12-01: V8);
- hover the arrows and **X**: they say what they do; move line 2 up and back; **X** removes a
  line (add it back);
- change a line to **Whisper**: a **Recipient** box appears in the row; to **Squad**: a
  **Broadcast** box;
- **Add line** is as wide as the pane and adds a row with the last line's channel;
- make the library window narrow: the message box goes on its own row under the channel, the
  count and buttons stay at its right; nothing overlaps.

**V3. Folding sections.** Under the lines: **Where it's active: Everywhere**, **Hotkey and
favourite: no hotkey** (or `Ctrl+F1`, `Ctrl+F1, favourite`), **Note: none**:
- each opens and closes with a click; select another macro: the same sections are open; close
  the game and start it again: still the same (`settings.json` has `"editor_sections"`);
- give `Emote` the same hotkey as `Say` and fold **Hotkey and favourite**: its header still says
  "(the hotkey is shared)" in yellow; clear it again; give a macro plain `F` (a game key): a pop-up
  says what F does in the game, **Use it anyway**; the folded header says "(it's a game key)" ("(it
  may be a game key)" when only GW2's default keys are known); give it Ctrl+F1 again;
- give a macro the map list of another game mode so it can't be active anywhere (e.g. PvP only in
  a WvW-only folder): the folded **Where it's active** header says "(can't be active anywhere)";
  a macro that's only inactive on this map says "(not here)";
- open **Hotkey and favourite**, click **Set...**, then fold it while it waits for a key: it opens
  again so the prompt stays visible; press Escape.

**V4. Big text.** Pick the biggest text size: the header, rows and sections fit and wrap; nothing
is cut off.

**V6. Split a long line.** On a new macro (Advanced options still off):
- one Say line of 250 characters with spaces in it (paste a sentence a few times): the count is
  red, "Over 199 characters: this line won't be sent." is under it, with **Split into two
  lines** (hover it: the tooltip); click it: two Say lines, the first ending on a whole word,
  both counts 199 or under, nothing lost or doubled at the break;
- a Whisper line with a recipient, and a Squad line with **Broadcast** ticked: the new line has
  the same recipient, and **Broadcast** ticked;
- put `{random 1 100}` or a chat link `[&BDAEAAA=]` right where the break would be: it stays
  whole on one of the two lines; a 300-character line: split it twice;
- **Send now** the split macro in game: every line arrives, in order, as written;
- add lines until **Add line** is gone, then make one too long: "To split it, make room..."
  shows instead of the button; delete the macro.

**V8. Dragging lines.** *(new, 2026-12-01)* On a macro with 3 lines (Advanced options off):
- each row starts with a dotted handle; hover it: it lights up and says "Drag to move this line";
- drag line 1 by its handle over line 3: a line shows between the rows where it will go, and the
  tooltip shows "Line 1:", the line with its channel, and "Below line 3" (or "Above line 3" over
  its top half). Drop it: it's now the last line, nothing else changed. Drag it back to the top;
- over the line itself, or just under it, no marker shows and dropping changes nothing;
- dragging from the message box selects text and never moves a line; the arrows still work;
- a macro with one line: its handle is faded and doesn't drag;
- drop a line on the library tree or outside the editor: nothing changes;
- at the biggest text size and in a narrow window: the handle sits before the number, nothing
  overlaps, and dragging still works;
- with **Advanced options** on and **Raw text** chosen: no rows, no handles; back on **Lines**:
  the handles are back.

**V5. Advanced on.** Tick **Advanced options**:
- an **Advanced** section is at the bottom (folded at first): **Edit the lines as:** Lines /
  Raw text, **Cooldown:**, and **Text file link: none** with its box and **Link**;
- a linked macro whose file is missing: the folded **Advanced** header says "(needs attention)"
  in yellow;
- untick the box: the section is gone with no gap; a macro with a cooldown shows the grey "kept,
  ignored" line under the header instead.

**V7. Toolbar, hover preview and empty texts.** Still with **Advanced
options** off:
- the toolbar is in groups with a wider gap between them: **New** (with a small down arrow) |
  **Expand all**, **Collapse all**, and **Sort A-Z** only with **Arrange the library by hand** ticked
  (hidden by default: AR3) | **Import and export** (with **Get packs** before it since 2026-12-28: AW22) | **Send log**, **?** and
  the gear. There's no **New folder** or **New macro** button any more (session AO has the New
  button), and no **Text size** dropdown (it's in the gear's Look and language tab);
- **Import and export** opens a menu: **Import...**, **Export all**, **Export some...**,
  **Exports folder**; hovering each shows its tooltip, and each does what it did as a button
  (Import opens the Import window, Export all saves `Chat Messages library.json`, Export some
  opens the Export window, Exports folder opens Explorer). Escape or a click elsewhere closes it;
- hover a macro in the tree: after a moment its lines show, each with its channel (and its note
  in grey above them, if it has one), as in the quick menu. Not while dragging it;
- click the empty space under the tree: nothing is selected, and the details pane says "Select a
  folder or macro, or make one with the New button.";
- delete every top-level item (to the trash bin): the tree says "No macros yet. Click New, then
  Macro, or add the example macros in Settings.", and the quick menu (right-click the chat bubble) says
  "No macros yet: open the library to make one." with **Open macro library** under it. Restore
  them from the trash bin;
- at the biggest text size, make the library narrow: a group that doesn't fit moves to the next
  row, with no gap in front of it.

**V9. A new macro's first line.** Advanced options off:
- **New** > **Macro**, name it `First`, OK: it's selected and has one line, channel **Current**, empty
  message, and the cursor is already in that message box: type `hello` without clicking first;
- **Send now** with an empty first line (make another new macro and send it straight away): it's
  refused with "There's nothing to send: every line is empty.", and nothing is typed in chat;
- the same from the tree's right-click **New macro inside** and the empty-space **New macro at
  the top level**: each starts with one empty Current line;
- **Duplicate** a macro, and add the example macros again: they keep their own lines (no extra
  empty line);
- while the cursor is in the new line's box, a macro hotkey does nothing (text box focused);
  click elsewhere and it works again.

**G1. Right-click menu.** Right-click the chat bubble icon: the library shows as nested menus (empty
folders hidden). Hovering a macro shows its lines; clicking it sends it and closes the menu.
Put a folder and a macro with the same name in one folder: both work.

**G4. Favourites.** In the library, tick **Favourite** in one macro's editor (under **Hotkey and
favourite**), and right-click
another > **Favourite**: both show `*` after their name. Open the quick menu: **Favourites** at
the top lists both (with their folders in brackets), above the folders. Untick one: it's gone
from the list. Give a favourite a filter that's off here (e.g. PvP only): it's still listed,
faded, its preview says it isn't set for this map, and clicking it sends it. Its hotkey doesn't
fire here.

**G6. Favourite folders and the limit.** Select a folder: its details have a **Favourite** box;
tick it (or right-click the folder > **Favourite**): the folder shows `*`. In the quick menu it's
under **Favourites** as a sub-menu with everything inside it, sub-folders too; macros filtered
out here are faded and still send. Give every macro in it a filter that's off here: the folder
itself is faded, and on a map where nothing at all is active the quick menu still shows
Favourites. Mark favourites until there are 10, then try an 11th from the box and from the
right-click menu: the error window says you can have up to 10, and nothing changes. Restart the
game: the folder is still a favourite.

**G5. Recently sent.** Send three macros that aren't favourites: one by hotkey, one from the
quick menu, one with Send now. **Recently sent** lists them newest first, under the favourites.
Send a favourite: it isn't added under Recently sent. Restart the game: the list is still there.
In the settings' Library tab (Quick menu), set **Recently sent in the quick menu** to 1: only the newest
shows; set 0: none. Set it back to 5, then **Clear the list**: it's empty. Delete a macro that
was listed: it drops out. Type in the menu's search box: both lists are hidden while you search.

**G2. The quick menu key.** Press your
quick menu key: the quick menu window opens at the mouse pointer (session AM has the details).
Press it again: it closes. Send something from it.

**P1. Finding by name.** Type `say` in the **Search (Ctrl+F)** box above the tree: only `Say`
shows, with `Test` (and any folders above it) opened, and "say" highlighted in its name. The line
above the tree says "Found: 0 folder(s), 1 macro(s)". Type `SAY`: the same (case doesn't matter).
Type `test`: the `Test` folder matches and shows everything inside it. Type `zzz`: "Nothing
matches "zzz"."

**P2. Lines, recipients, hotkeys, accents.** `test map` finds `Two` with "(found in its lines)";
your own character name finds `Whisper` (its recipient); `ctrl+f1` finds `Say` with "(found in its
hotkey)"; `hello` finds `Accents` (its line says `héllo`: accents don't matter).

**P3. While searching.** With a search typed: dragging an item does nothing; right-click > **Move
up** and **Move down** are greyed out; the trash bin isn't shown. Folders that were closed before
the search open to show matches. Select `Say`, then change the search so `Say` no longer shows: it
isn't selected any more. Rename a match or edit its lines: the tree updates.

**P4. Clearing and keys.** Click the **x** next to the box: the whole tree is back, with the same
folders open and closed as before the search, and the trash bin shows again. Click into the
library window (not the box) and press **Ctrl+F**: the cursor goes into the box. Type something
and press **Escape**: the box is cleared and the full tree is back. **(question)** Does Ctrl+F or
that Escape also do anything in the game (Escape opening the game menu, for example)? While typing
in the box, macro hotkeys don't fire (try Ctrl+F1).

**P5. Text size and narrow windows.** At the biggest text size, make the library narrow: the box
and its **x** stay inside the tree pane, the box gets narrower, and nothing is cut off.

**P6. Only active here.** Give `Emote` a PvE-only filter (as in H1). In the open world, look at
the checkbox under the search box: it names where you are, e.g. **Only active in PvE on Queensdale
(15)**. Tick it: `Emote` still shows, and the line above the tree says how many macros are active
here. Go into WvW (or the Edge of the Mists): the label changes to **Only active in WvW on ...**,
`Emote` is gone, and folders with nothing active are hidden. With the box ticked, type `emo`:
"Nothing active here matches". Restart the game: the box is still ticked. Untick it and clear
`Emote`'s filter afterwards. On the character select screen (or while loading), note what the
label says.

**P8. Search in the Quick Access menu.** Right-click the chat bubble icon: the search box is there but
not focused. Click it and type `say`: the same flat list. Click `Say` to send it. Close and reopen
the menu: the box is empty. A macro that isn't active here (P6's `Emote` in WvW) never shows in the
results.

**P9. Searching a big library.** Import or make a library with a few hundred macros (copy a
folder several times with Duplicate). Type in the library's search box: the tree follows each
letter at once, without a stutter in the game. With a search showing, rename a matching macro:
its row shows the new name within half a second, highlighted where it matches. Switch the
language (session Q) with a search showing: the rows' hotkey labels change language too.

**T1. A newer library opens read-only.** In `macros.json`, change the number after `"format"` to 9.
Start the game and open the library:
- a yellow line under the toolbar says it's read-only (saved by a newer version), and the error
  window says the same once;
- send `Say` (Send now and its hotkey): it's sent;
- rename `Say` to `Say 2` and wait 10 seconds, then unload the addon (or close the game): the
  file still has `"format": 9` and the name `Say`;
- on the options page, **Back up now**: the new file in `backups\` is a copy of `macros.json` as
  it was (`"format": 9`);
- on the Restore tab, **Restore...** an older backup: the error window says the library is
  read-only and nothing is restored; `macros.json` still has `"format": 9`.

**T2. Fields from a newer version are kept.** Put the number back. Add `"colour": "red",` to a
folder's object and `"delay_ms": 250,` to one of `Two`'s lines. Start the game, rename `Two` to
`Two b`, wait for the save, close the game: both fields are still in `macros.json`, unchanged.
The file starts with `"format"` (1, 2 with chains, 3 with scheduled macros), `"saved_by"` (this build's version) and `"kind": "library"`.

**T3. An unknown channel.** Change one of `Two`'s lines to `"channel": "guild_hall"`. Start the
game:
- that line's channel box shows **? guild_hall** in red, with an error under it: it won't be
  sent;
- **Send now**: nothing is sent, and the error window names the line and the channel; the
  hotkey and the quick menu send nothing either; the Send log (session Z) lists the try as
  **Failed** with the same reason;
- with the channel names on (Y9), `Two`'s grey text shows `guild_hall` as it was written;
- Advanced options on: the **Raw text** tab shows a note instead of the text; right-click >
  Export > as .txt is refused with its own message; if `Two` is linked to a file, the link
  section says it isn't kept in step (the file doesn't change); linking another macro with such
  a line to a new file is refused with its own message;
- the quick menu's hover preview and the trash bin show that line as **? guild_hall** in red;
- save something else, close the game: the line still has `"channel": "guild_hall"`;
- pick **Say** in that line's channel box: the error goes, and **Send now** sends both lines; if
  `Two` is linked, within a second its file gets the Say line (the macro wins, it isn't replaced
  by the file).

**T4. Importing a newer export.** Export `Two` (as .json). In the file, change the number after
`"format"` to 9 and add `"pinned_at": 5,` to the macro. Import it: the import window warns it was
saved by a newer version, the preview marks `Two` **NEWER VERSION** (hover: why), and the line
above the preview counts it. Import it: it comes in, and after the next save `pinned_at` is in
`macros.json` with it.

**T5. Trash bin times and maps visited.** Delete a macro to the trash bin and click it there: the
time is your **local** time. In `macros.json`, its `"deleted_at"` is in UTC with a `Z`
(`"2026-11-26T18:03:00Z"`). Then change map once, close the game and delete `maps.json`: start
the game again, and a filter's **Maps you've been to** still lists your maps (they're in
`settings.json`, `"visited_maps"`); `settings.json` has `"format": 1`.

**T6. A save that fails, then works.** Close the game, make `macros.json` read-only (right-click
> Properties > Read-only), start the game and rename a macro: the error window says the library
couldn't be saved, once (not again every few seconds). Untick Read-only while the game runs:
within about 5 seconds the library saves (the file has the new name), with no new error. Restart
the game: the rename is kept.

**R1. The tabs.** The page has **General**, **Look and language**, **Library**, **Backups** and
**Restore** tabs, and **Advanced** last (session Y7 checks them); the version, build and links are
at the end of every tab. `<GW2>\addons\GW2_Chat_Messages\backups\`
exists.

**R2. The safety copy (backups off).** With **Make backups of my macros** unticked (the default)
and a library that isn't empty, play for a minute: `backups\` has one
`macros_safety_<date>_<time>_UTC.json`, with the current UTC date and time. The Backups tab says
backups are off, explains the weekly safety copy (4 kept), and shows "Last safety copy: ... UTC".
No message or alert appeared in game.

**R3. Backups on.** Tick **Make backups of my macros**, set **Back up every** 1 **hour(s)** and
**Copies to keep** 2. Within a minute a `macros_backup_..._UTC.json` appears and "Last backup"
shows it. Click **Back up now** three times, a few seconds apart: "Backed up as ..." each time,
and the folder keeps only the 2 newest backups (the safety copy is still there). Try out-of-range
values: **every** 0 becomes 1, 100 hours becomes 48, then switch to **month(s)**: it shows 12.
**Keep** 0 becomes 1 and 60 becomes 50. Set it back to 1 hour, keep 2, and restart the game: the
settings are kept.

**R4. Only when changed** (optional, takes an hour). With hourly backups on, change nothing for
just over an hour: no new backup. Then rename a macro: a new backup appears within a minute.

**R6. Other files in the folder.** Put a `notes.txt` into `backups\`, and a text file named
`macros_backup_2020-01-01_00-00-00_UTC.json` containing just `{`. Click **Refresh**: `notes.txt`
isn't listed, and the 2020 row shows **Can't be read** (hover: why) with no Restore button. Make
more backups than you keep: `notes.txt` is never deleted. Delete both files afterwards.

**R8. Backups in the background.** With 20 or more backups in `backups\` (set **Copies to
keep** to 25 and click **Back up now** repeatedly), open the Restore tab: the rows fill in
within a second or two, with no stutter, and the counts are right. Click **Back up now**: "Backed
up as ..." appears. Click it twice quickly: the second click makes another backup right after
the first ("Backed up as ..." again), or, in the same second, the "couldn't be written" error. Rename a macro and unload the addon at once: the next load shows no
backup error in the Nexus log.

**O1. Delete and restore.** Select `Junk`, click **Delete**: no question, it's gone from `Sub`, the
message under the toolbar says it's in the trash bin, and **Trash bin (1)** at the bottom of the
tree holds it, counted as **Trash bin (0/1)** (folders/macros). Click it: the details show when (your local time) and where from, its line, and no editor. Its
hotkey (give it one first, e.g. Ctrl+F11) does nothing and it's not in the quick menu.
Right-click it > **Restore**: it's back in `Sub`, in its old place, and its hotkey works again.

**O2. Folder gone.** Delete `Junk`, then delete `Sub` too. In the bin, right-click `Sub` >
**Delete permanently...** (it asks; confirm). Now restore `Junk`: a pop-up says its folder no
longer exists. **Recreate the folders**: `Bin test > Sub > Junk` is back.
Do it again and choose **Put it at the top level**: `Junk` is at the top level.

**O3. Name taken and drag.** Make a new macro `Junk` in `Sub`, delete it, make another `Junk`
there and restore the deleted one: it comes back as `Junk (2)` and the message says so. Drag a
macro onto **Trash bin**: it's moved to the bin.
*Long name:* name a macro with 100 characters (paste `aaaaaaaaaa` ten times), delete it, make
another with the same name and restore the first: the game doesn't freeze, and it comes back
named with 96 `a`s and ` (2)`. Export that macro and import the file into the same folder: the
preview offers it as a new name ending ` (2)` (or ` (3)`), and the import works.

**O4. Empty and saved.** Delete a couple of items, restart the game: they're still in the bin.
Right-click the bin > **Empty trash bin...**: it asks, then the bin is empty.

**O5. Turned off.** Untick the setting: Delete asks first and removes for good; items already in
the bin stay, and the bin still shows until emptied. Tick it again. Delete `Bin test` when done.

**Y1. Three ways in.** In the library, the last thing in the toolbar is a gear (a clear cog with
 six teeth and a hole, in the text colour, at every text size; not a sun-like shape): its tooltip says
"Settings: the same as this addon's page in Nexus > Options.". Click it: **Chat Messages
settings** opens, with the version, the links and the **General / Look and language / Library / Backups /
Restore / Advanced** tabs; click
the gear again: it closes. Close the library, right-click the chat bubble icon: **Settings** is
at the end of the menu (under a line) and opens the window. In Nexus > Options > Keybinds, set a
key for **Show/hide Chat Messages settings**: it opens and closes the window, also while chat is
closed, and does nothing else in game. Clear the key afterwards.

**Y2. The same settings.** Open the window and the addon's page in Nexus > Options side by side:
- the page has a grey line "These settings are also under the gear in the library's toolbar.";
  the window doesn't;
- in the window, untick **Use a trash bin for deleted folders and macros** (Library tab): the page shows it unticked at
  once; tick it on the page: the window follows. Do the same with **Recently sent** and the
  **Language**;
- **Text size**: the window's note says "this one included" and the window's text changes size
  with it; the page's note says "(not this page)" and the page keeps Nexus' font.

**Y3. Buttons.** In the window, **Open macro library** opens the library; **Take the tour**
starts the tour (Skip it); **Add the example macros** asks "Add the examples again?" (or
"Replace the examples?") in the library window: answer **Cancel**.

**Y4. Pop-ups in both places.** Restore tab, click **Restore...** on a backup, in the window:
the confirmation opens and stays open until you click **Cancel** (it doesn't close by itself).
Do the same on the Nexus page. With both open side by side, click **Restore...** in each in
turn: the confirmation opens in the one you clicked, never in the other. Click into the game world, then into another addon's window,
while each one is up: report whether it closes.

**Y6. Window.** Resize and move the window, close it, restart the game and open it again: it
comes back where it was, at the same size (it's closed at start). Make it narrow: text and the
Backups tab's rows wrap, nothing runs off the edge. Open the error window (as in N1) while the
Settings window is in front: the error stays in front.

**Y8. Check my setup** (new, 2026-12-02). In the window's General tab, *Check my setup* shows a
grey line and **Check now**, and no list yet. Then:
- in game, click **Check now**: "Checked at <time>." and seven lines, each with a coloured word
  (OK green, Note yellow, Problem red, Later grey): Chat key, Squad Broadcast key, Game data
  ("You're in <this map>."), Addon folder (it may say "checking..." for a moment, then OK), Your
  library, Map list (with the count); the Nexus log has "Check my setup: OK". In the addon
  folder no `setup_check.tmp` is left;
- in Nexus > Options > Game Keybinds, clear **Chat** (note your key first), click **Check now**:
  the Chat key line is a red Problem saying where to set it. Put the key back, check again: OK;
- clear **Squad Broadcast**: with no squad broadcast lines in your macros it stays OK (with a
  grey line saying it's only for broadcast lines); add a squad line with **Broadcast** ticked to
  a macro and check again: a yellow Note naming 1 macro. Undo both;
- with **Advanced options** off and a macro linked to a text file (session K), a yellow
  "Advanced options: off" line names how many; with the box on it's gone;
- at character select, click **Check now** on the Nexus page: Game data says Later ("check again
  in game"); nothing is typed and no key is pressed;
- at the biggest text size, in a narrow window: the lines and their grey details wrap, nothing
  runs off the edge.

**Y9. Channel names after macros.** *(new, 2026-12-02)* In the Library tab, the first section is
*How macros look* with **Show each macro's channels after its name** (unticked) and a **(?)**
whose tooltip explains it. Before ticking it, the tree and the quick menu look as before. Tick it:
- in the tree, each macro has its channels in grey after its name (and hotkey): `Say  [Ctrl+F1]
  [Say]`, `Two  [Say + Party]` (or whatever its two channels are), `Whisper  [W: <your name>]`;
  folders have none. Add a squad line with **Broadcast** ticked to a macro: `[... + Squad
  broadcast]`. Give a macro lines in five different channels: three are named, then "+ 2 more";
- the grey text sits right after the name, on the same baseline, at every text size (M1);
  change the text size with the box ticked: it moves with the name, never overlapping it;
- a favourite (`*`), a search match (yellow highlight on the name, "(found in its lines)"),
  and a macro whose hotkey is off ("needs Ctrl/Alt/Shift", F7) all still read right, with the
  channels after them;
- with **Advanced options** off, a macro linked to a text file (session K) shows the channels,
  then "(advanced option)";
- make the library narrow: the tree's sideways scrollbar reaches the end of the longest grey
  text;
- dragging a row, clicking it, right-clicking it and the hover preview all work as before;
- edit a macro's line channel: its grey text changes within half a second;
- open the quick menu: each macro shows its channels after its name too (in its colour), in the
  folders, Favourites, Recently sent and the search results;
- untick the box: the grey text is gone in both places. Tick it and restart the game: still on.

**I1. Time and random.** `/s It's {time} on {today}, roll {random 1 6}`: the real time and date;
send it a few times, the roll stays 1-6. Note the date format as sent (question: is the weekday
in your Windows language, and is the format what you'd want?).

**I2. Removed placeholders.** `{txt}` and `{json}` were removed. Change `Fill`'s line to
`/s hello {txt names.txt}`: a red note under the line says they aren't available any more. Click
**Send now**: nothing is sent, and the error window says `Line 1: {txt} isn't available any
more: edit this line to remove it.` The same with `{JSON id https://api.guildwars2.com/v2/build}`
(any case). `/s {txts a}` is sent as typed (only those two names are refused). Hover
**Placeholders (?)**: neither is in the list.

**I3. Left alone.** `/s {smile} meet at [&BDAEAAA=]`: `{smile}` arrives as typed, and the code
arrives as a clickable waypoint link.

**I4. Too long once filled in.** Make `Fill`'s line 180 characters (paste `1234567890` 18
times) followed by ` {today}`: the counter shows `~` before the number. **Send now**: refused,
the error window says it's too long, nothing sent.

**I7. Typing while it prepares.** Close the game, delete `maps.json`, start it again and, as soon
as you're on a map, send `/s Hello from {map}`; while the status says "Preparing...", open chat
and start typing (if "Preparing..." is gone too fast to catch, mark this skipped). The send stops (error window: "A text box is open") and
**your chat box stays open with your text**. The error window doesn't take your typing away.

**I8. A damaged map cache.** Close the game. In `maps.json` in the addon folder, change
the number after `"format":` to `"x"` (with the quotes) and save. Start the game and enter a map: no error, and
`/s Hello from {map}` still sends the map name (the cache is rebuilt).

**I9. Map names in another language.** Set the addon's language to **Deutsch** (Q2) and wait about
10 seconds: in Lion's Arch, `/s Hello from {map}` sends `Löwenstein`, and the map search finds
`löwen`. Switch back to English: after a few seconds the names are English again.

**J1. Export.** Right-click `Say` > Export > **Save as a .json file**, twice: `exports\Say.json`
and `exports\Say (2).json` appear and the status names the file, with an **Open exports folder**
button under it that opens the folder (it goes away with the message). The toolbar's **Import
and export** > **Exports folder** opens it too. **Save as a .txt file** and
**Copy the lines as text** give the raw lines, one per row (paste into Notepad to check).

**J2. Import with conflicts.** *(advanced option: Keep hotkeys)* Right-click the `Test` folder > Export > **Copy to the clipboard**.
Then the toolbar's **Import and export** > **Import...** > **Paste from clipboard**, with `Test`'s parent as the target. The
preview shows `Test` as "goes into the existing folder" and the macros as conflicts. **Keep
hotkeys** is unticked and the preview shows no hotkeys. Tick it: each macro with a hotkey shows it
after its name (`Name  [Ctrl+F1]`). Click **Paste from clipboard** again: **Keep hotkeys** is
unticked again. Set `Say` to Replace (it's marked **YOUR HOTKEY GOES**: it has Ctrl+F1 from F1,
and the copy comes without it) and one other macro to Skip, and click **Import selected**. The
result matches the preview, and the imported macros (`Say` too) have no hotkeys.

**J3. Undo.** **Undo import**: the library is exactly as before (names, lines, hotkeys, filters).

**J3b. Choosing items.** Copy `Test` to the clipboard again and paste it into the Import window.
Every row has a checkbox, all ticked. Untick `Test`: everything inside unticks, rows say "not
selected", and the summary counts them. Tick just `Say`: `Test` ticks again with "[some]", and
only `Say` is ticked inside. Taken names show **NAME TAKEN** with their choice box. **Deselect
all**: **Import selected** is greyed out. **Select all**, then untick one macro and click **Import
selected**: everything but that macro arrives. **Undo import**.

**J4. Files and folders.** Copy `Say.json` into `imports\` and open **Import...**: it's listed and
loads when clicked. Make a folder in `imports\` with `.txt` files in two levels of sub-folders,
and import it into the deepest test folder (level 6): the preview leaves the too-deep folders
out, or with "Move the contents of too-deep folders up a level" ticked, their macros land one
level up. In the path box, paste a path with quotes (Explorer's "Copy as path") and press Enter:
it loads.

**J5. Focus.** **Open imports folder**: Explorer opens. Back in the game: keys and Tab work.
With the Import window open, hotkeys still work, and typing in its path box doesn't trigger them.

**J6. Trash bin stays out.** With something in the trash bin: right-click a folder > Export >
the menu says items in the trash bin aren't exported; **Export all**'s tooltip and the message
after exporting say the same. Then copy `macros.json` from the addon folder into `imports\` and
open it in the Import window: a warning says its trash bin isn't imported, and the preview shows
only the library. Cancel.

**J7. A whole library.** *(advanced option)* Copy `macros.json` from the addon folder into `imports\` and rename the
copy `Alex.json` (pretend a friend sent it; give one of its macros a hotkey first). Also copy
`macros.json.bak` into `imports\`. Open **Import...** and pick **A whole library**: the list shows
only `.json` and `.bak` files (no folders or `.txt`). Click `Alex.json`:
- step 2 asks for the new folder's name, filled in as `From Alex`; the "Import into" box and the
  "name is taken" choices aren't shown;
- the preview has one new folder, `From Alex`, with your whole library inside it, in order;
- **Keep hotkeys** is unticked; a warning says its trash bin isn't imported (if yours has items).
Rename it `Friend`, click **Import selected**: a top-level `Friend` folder holds the copy, with no
hotkeys and no text file links. Import `Alex.json` again with the name `Friend`: the preview
marks it NAME TAKEN, "new, as "Friend (2)"". Click `macros.json.bak`: it loads, named
`Imported library`. Pick a `.txt` file's path in the path box: refused ("A library file is a
macros.json..."). If your library is 6 folders deep, the deepest folder is shown as too deep (it
would be 7 deep inside the new folder). Switch back to **Macros**: the list shows `.txt` files and
folders again. **Undo import** removes the copies. Close and reopen the Import window: it's on
**Macros**.

**J8. A file that isn't UTF-8.** In Notepad, write `/s Käse für dich` and **Save as**
`imports\ansi.txt` with Encoding **ANSI**. Open it in the Import window: a warning says it isn't
saved as UTF-8, and the preview's macro has `�` (or `?`) where `ä` and `ü` were. Import it,
then rename any macro: no "couldn't be saved" message. Right-click the imported macro > Export >
**Save as a .json file** and **Copy to the clipboard**: both work, and the game stays open.
**Undo import**.

**J10. Preview marks.** *(advanced option: Keep hotkeys)* Give `Say` the hotkey Ctrl+F1. In `Test`, make these macros: `Old`
with the line `/s {txt notes.txt}`; `Key` with the line `/s key` and the plain hotkey F8; and
`Plain` with hotkey Ctrl+F1 too (yes, the same as `Say`) and the line `/s plain`. Export `Test`
to the clipboard, then delete `Old` and `Key` and change `Plain`'s hotkey to Ctrl+F2. **Paste
from clipboard** with `Test`'s parent as the target, and set macros to **Replace**:
- `Old` is marked **REMOVED PLACEHOLDER**, and a line above the preview counts it.
- Tick **Keep hotkeys**: `Key` (a new macro) is marked **KEY WITHOUT CTRL/ALT/SHIFT**; it would
  keep F8. `Plain` (Ctrl+F1, as `Say` has) is marked **COMES WITHOUT ITS HOTKEY** and **YOUR
  HOTKEY GOES**. Each mark has its line above the preview; hover each mark: a reason shows.
- **Import selected**: `Plain` has no hotkey now, `Say` keeps Ctrl+F1, and the line with **Undo
  import** says 1 replaced macro has no hotkey now, or a different one. Select `Old`: the red
  note shows under its line, and **Send now** refuses it. **Undo import**.
- Set macros to **Keep both (rename)** and paste again: `Plain (2)` is marked **YOUR HOTKEY**
  (it keeps it if imported). Close the window without importing. Delete `Old`, `Key` and `Plain`
  if they're still there.

**J11. Export a selection.** Select the `Test` folder and pick **Import and export** > **Export
some...** in the toolbar: the **Export** window opens with `Test` and everything in it ticked, and the count says
how many. Untick one macro inside `Test`: `Test` shows **[some]**. Tick `Say` (outside `Test`) and
a macro inside a sub-folder somewhere else: its folders tick too. Type `My pick` as the file
name and **Save as a .json file**: the window and the library say `Exported to ...My pick.json`;
save again: `My pick (2).json`. Open **Import...** with that file: the preview has exactly the
ticked items, in their folders, and nothing else. Close it without importing. Back in the Export
window, **Copy to the clipboard** and paste into **Import...**: the same. **Deselect all**: the
count is 0 and the save buttons are greyed out. Right-click a macro > Export > **Choose more to
export...**: the window starts again with only that macro ticked. While the window is open,
rename and delete a ticked macro in the library: nothing breaks, and the deleted one isn't
exported. Keys and Tab still work in the game afterwards.

**J13. Where it came from.** Right-click `Say` > Export > **Copy to the clipboard**. Open
**Import...** > **Paste from clipboard**: **Note where it came from** is ticked (with Advanced
options off and on). Import (keep both): the new `Say (2)`'s note starts with `Imported <today's
date and time> UTC from the clipboard.`, in UTC (compare with the clock in Windows: UTC is
not your local time), above the note `Say` had. Export `Say (2)` to the clipboard and import it
again: the new copy has one such line, with the new time (the old one is replaced, not stacked).
Give a macro a note of 10 full lines (paste the same long sentence until the editor stops),
export and import it: it's marked **NOTE SHORTENED**, with a line above the preview counting it;
after the import its note starts with the line and its end is cut. Untick **Note where it came
from** before importing: the notes come as they were. Load a `.txt` from `imports\`: the line says
`from a text file.` Switch the language to German and import again: the line is in German, and
importing that macro once more (still in German) replaces it. Give a macro the note
`Raid starts 2026-12-10 20:00 UTC`, export and import it: that line stays, below the new one.

**N1. Looks and buttons.** In the library, make a second folder called `test` next to `Test`:
an error pop-up opens over the name box with the error (wrapped, not cut off), "What you did:
Created a folder named "test" in ...", **OK** and **Copy to clipboard**. Click Copy to
clipboard ("Copied." shows), paste into Notepad: the version with its build stamp, time, what you did, the error and
"In game: ..." are there (paste it in your report). *(new, 2026-12-03)* The first line also has
"Nexus" and a version (compare with Nexus' own version), and the next line is "System: Windows
10.0.... ; Nexus language en, addon en" (on Linux: "Wine ... on Linux ..."). OK: back in the name box.

**N2. Queue and the game.** Give macros `Say` and `Two` the hotkey Ctrl+F9, and two other macros
Ctrl+F10 (all active here). Close the library and press Ctrl+F9 twice, then Ctrl+F10: a Nexus
alert shows each time, and the error window appears without taking focus. While it's open the
game keeps all its input (move, click to target, turn the camera, skills). It says "Error 1 of
2" (the repeated Ctrl+F9 is kept once); OK shows the next one, OK again closes it. Put the
hotkeys back afterwards.

**N3. Text size.** At the biggest text size the error window and its text get bigger and nothing
is cut off.

**N5. Check my setup from a failed send.** *(new, 2026-12-02)* Clear **Chat** in Nexus > Options
> Game Keybinds (note your key first) and send a macro from the library:
- the error window has a grey line about Check my setup and the send log, and the **Check my
  setup** and **Send log** buttons (an error that isn't a send, like N1's `test` folder, has
  none of them);
- **Copy to clipboard**, paste into Notepad: after "In game: ..." comes "Setup check:" and the
  list, one line each, with "Problem: Chat key: not set in Nexus - ...", then "Last sends (newest
  first):" with this send as "Failed" (or "Refused") and the reason, and up to 9 earlier sends;
- **Send log** opens the Send log window in front (session Z), with this send at the top;
- close the Settings window, click **Check my setup**: it opens in front at the **General** tab,
  scrolled to *Check my setup*, with the list just checked (Chat key: Problem). With the window
  already open on another tab, the button switches it to General;
- put the Chat key back, send again: it works.

**AM1. Opens at the pointer, fully on the screen.** Put the mouse in the middle of the screen
and press the key: the window's top-left corner is at the pointer, with a thin strip at its
top, **Keep it here** (unticked) and the addon's name, the search box, the lists and folders,
and **Open macro library** at the bottom. Press the key again: it closes. Open it with the
pointer near each edge and in each corner (bottom right, bottom left, top right): every time
the whole window shows, pulled left or up as far as needed, and it never flickers at a wrong
spot first.

**AM2. Folders open in place.** Click `Test`: it opens under itself, indented, like the
library tree (no sub-menu), and stays open when you click elsewhere in the window or on the
game. Click `Test > Inner`: it opens inside it. Click `Test` again: it closes. Open a
favourite folder under **Favourites**: it opens in place too, on its own (the same folder in
the tree below stays as it was). Close the window with the key and open it again: every folder
starts closed.

**AM3. Closes after one send.** Click `Say`: it's sent and the window closes. Open it, open a
folder and search for something without sending: it stays open. Then:
- while a long macro is sending, the entries are greyed out with "Sending..." and the window
  stays open;
- with **Wait until I've finished typing in chat** ticked (session AB), open chat, then click a
  macro in the window: it waits for chat (the small box shows) and the window closes;
- make a send refused (with a macro waiting for chat, click another one): the error window
  explains it and the quick menu window **stays open**.

**AM5. The idle timer.** Set **Close the quick menu after this many idle seconds** to 5. Open
the window and leave it: it closes after about 5 seconds. Open it again and keep clicking
folders or scrolling in it every few seconds: it stays open; stop, and 5 seconds later it
closes. Click the search box and type slowly (a letter every 3 seconds): it stays open. Untick
keep-open: the timer still closes it. Set it back to 0: the window stays open as long as you
like. Try 200 in the box: it stops at 120.

**AM6. Drag it.** Hover the thin strip at the top: the pointer becomes a four-way arrow and a
tooltip says "Drag to move the menu.". Drag it around: the window follows. Drag it against each
edge and past it: it stops at the edge (never partly off the screen), and when you move the
mouse back it follows from where you grabbed it. Dragging by a row or the background does
nothing (a row is a click). A drag never sends anything.

**AM7. Keep it here.** Drag the window somewhere, tick **Keep it here**, close it, move the
mouse elsewhere and press the key: it opens at the same spot. Drag it to a new spot, close
and reopen: the new spot. Close and restart the game: the box is still ticked and the spot
kept. Change the game's window size or resolution (windowed, then a smaller size): it opens in
the same relative place and fully on the screen. Untick **Keep it here**: the next opening is at
the pointer again.

**AM8. Map change and another program.** Open the window and take a waypoint to another map:
it's closed after the loading screen. Open it and Alt+Tab to another program: it closes.

**AM9. Your keys and mouse while it's open (most important).** Open the window and don't click
the search box:
- walk, use skills, open the inventory and chat with your usual keys: the game gets every key
  (the window never takes the keyboard);
- press Ctrl+F1: `Say` is sent by its hotkey (hotkeys still work), and the window stays open;
- the camera: right-drag and left-drag on the game world beside the window still turn it; a
  click on the window doesn't reach the game (no target change, no movement);
- start a left-drag on the game world and let go over a macro row in the window: nothing is
  sent (SEC-071; only a click that starts on the row sends). Tick **Keep it here**, then press
  the key while holding the left button over the spot where the window opens, and let go at
  once: nothing is sent.
Click the search box and type: the letters go into the box, not the game. Click the game world:
your keys reach the game again (walk to check). Click the box again, type `say` and click
`Say` in the results: it's sent, the window closes and your keys reach the game at once.
**(question)** Did any key or click ever reach the game when it shouldn't, or not reach it when
it should?

**AM10. A long list.** With many folders open (or the sample library of session X), the window
grows to about 60% of the screen's height, then the list scrolls inside it (mouse wheel, and the
scroll bar): the strip, **Keep it here** and the search box stay at the top, and **Open macro
library** at the bottom. Try the biggest and the smallest text size (session M): nothing
overlaps or is cut off.

**AM11. The right-click menu is unchanged.** Right-click the chat bubble icon: the menu works as
before (folders as sub-menus, it closes after a click on a macro or a click outside), with no
**Keep it here** box, whatever the two new options say.

**AM12. Advanced options on.** Tick **Advanced options**: AM1 to AM4 and AM7 look and work the
same (the window isn't behind the box). With a macro linked to a text file (session K) and
Advanced options off again, it's greyed out with "(advanced option)" in the window and clicking
it sends nothing; the window stays open.

**AM13. Saved settings.** With the game closed, look in `settings.json`: `quick_menu_keep_open`,
`quick_menu_idle_sec`, `quick_menu_lock` and `quick_menu_pos` (x, y and the screen size) are
there once you've changed them. Change `quick_menu_idle_sec` to `"abc"` and start the game: the
setting shows 0 and nothing else is lost.

**AO1. The menu.** Hover **New** (a small down arrow after the word): its tooltip says what it
makes. Click it: a menu with **Macro**, **Folder**, **Button** and **Chained macro**.
Hover each: a tooltip; **Chained macro** is on since 2026-12-16 (session AQ1 checks what it does) and
its tooltip says it makes a new chain. Escape or a click elsewhere closes the menu.

**AO2. Macro and Folder go where they did.** With nothing selected (click the empty space under
the tree), **New** > **Macro**: the name pop-up opens, and the macro goes to the top level. Select
`Test`, then **New** > **Folder**: the folder goes into `Test`. Select `Say` (in `Test`), then
**New** > **Macro**: it goes into `Test`, next to `Say`. Select a folder 6 levels deep (A2's) and
**New** > **Folder**: refused in the error window, "Clicked New > Folder with ... selected", and
"Folders can be nested at most 6 levels deep."; **New** > **Macro** there works. Delete what you
made.

**B3b. Preview.** Select `Two` and click
**Preview** (next to **Send now**): under the buttons, on a dark panel, each line reads as in chat
(`[S] You: ...`, `[P] You: ...`), and under it, small and grey, exactly what would be typed (`/s ...`,
`/p ...`); nothing appears in chat. Hover a line: its number and channel. Change a line: the preview
goes away. Preview a whisper macro: `[W] To Name: ...`, and in grey `/w Name (then Tab, then) ...`.
Preview `Fill` with `/s {map} {random 1 6}`: the map name and a number. Preview a macro with a Current
line `hello` (white, no tag, "(goes to the channel your chat is on)"), a Current line `/wave` ("(a chat
command: the game shows its own text)") and `★ ready` to Say (★, not `?`, and the grey line says it's
pasted). Preview a line over the limit once filled in (I4): the error window opens ("Clicked Preview for ...
(nothing was sent)"), the same message Send now gives. Make the window narrow and try the smallest and
biggest **Text size**: the lines wrap and nothing is cut off. **Close preview** hides it. Back in the
game, keys and Tab work.
**B7. Preview matches chat (new, 2026-12-23).** Make a macro with a line to each channel you can use
(Say, Party, Squad, Guild, Guild 1, a whisper to a friend, and Emote `waves hello`), click **Preview** and
then **Send now**, and compare the two: the same tags, the same order and colours that look the same,
with **You** where chat has your name. With a commander tag, a squad line with **Broadcast** ticked reads
`[Squad] Squad: ...` in both. Say whether the game adds an "Incoming Broadcast" line by itself.

**AT1. Picking.** Open `Say` and click into the middle of its message. Click the **Ω** icon beside
the box: the window opens under the line and the text cursor is still in the box, where it was.
Click ★, then ♥ (**Symbols** tab): both are in the message at that place, in that order (as `?` in
the box), the window stays open, and typing a letter goes on after them. The **In chat:** line
under the box shows the real ★ and ♥. **Ctrl+Z** takes out the letter, then ♥. Select a word and
click →: it replaces the word. Both new characters are first in **Recent**, also after a game
restart.
**AT2. It arrives.** Not in a party. Make a macro with one Say line per tab, with three or four
characters from each (typed and pasted ones, from the first and the last group), and **Send now**: every
character shows in chat, none as a blank. Look at the largest and the smallest chat font size.
Your clipboard's text is still there afterwards.
**AT3. How it looks.** Go through all ten tabs: no `?`, no empty cell, nothing cut off or over
another cell; the characters look like the ones in chat. Hover a few: large, with an English name,
the code, and "Alt + ..." (©: `Alt + 0 1 6 9`) or "Pasted into chat (no Alt code)". Do the same at
the smallest and the biggest **Text size**, and with the line near the bottom of the screen: the
window is always fully on the screen and never covers the message box.
**AT4. It closes, and the game keeps its keys.** With it open, each of these closes it: **Escape**
(what you typed in the box stays), the **Ω** icon again, its **X**, a click on the game world, a
click in the library's tree, and closing the library. Pick another line's icon while it's open: it
works for that line. Remove the line it's open for: it closes. After it has closed, your movement
keys and your chat key work at once, and with it open but no text box in use they work too.
**AT5. Nexus' fonts.** Nexus' own windows, the game's Nexus icons and another addon look the same as
before. The Nexus log has no line "Character picker: ... aren't in its font". Change Nexus' font size (Nexus > Options), then open the
window again: the characters are still there. Disable the addon in Nexus with the window
open, and enable it again: no crash, and it opens again.
**AT6. Raw text and undo.** With **Advanced options** on, choose **Edit the lines as: Raw text**
while the window is open: it closes, and the **Will send** list shows ★ as ★. Back to **Lines**:
type in `Say`'s message, click `Two`, click in its first message and press **Ctrl+Z** a few times:
nothing from `Say` appears.

**AJ2. Sending it.** **Send now** on `Paste`: chat opens, `/s ` is typed, the message appears
and is sent: ★ ♥ → show in Say. Notepad's Ctrl+V gives `my own text`. Then set the hotkey
Ctrl+Shift+F2 on `Paste` and press it (let go normally): sent the same way, and your clipboard
is back. Afterwards Tab still targets, and Ctrl, Shift and Alt aren't stuck (Ctrl+click and
Shift+click do what they normally do). Pass if both send, the clipboard is back both times, and
no key is stuck.

**AJ5. An empty clipboard.** Clear the clipboard (Win+V, **Clear all**; or restart the PC
and copy nothing), then send `Paste`: it's sent, and afterwards Notepad's Ctrl+V pastes
nothing. Pass if it's sent and the clipboard is empty again.

**AJ6. Text from other programs.** Copy a sentence in Windows 11 Notepad and send `Paste`: sent,
and the sentence is back. Copy a sentence from a web page in Edge or Chrome and send again: sent,
and the sentence is back (as plain text: its formatting is gone). Pass if both send and the
text is back.

**AJ13. A picture, the setting off.** With **Advanced
options** off, press Win+Shift+S and take a picture of anything, then send `Paste` with **Send
now**: refused, nothing is typed (chat doesn't open), and the error ends with how to turn on
**Clear a picture or file from my clipboard to send a pasted line** (Advanced options first). Ctrl+V in
Paint: the picture is still there. Tick **Advanced options**, leave the setting unticked, send
again: refused, and the error now only names the setting and the **General** tab. The picture is
still there.

**AJ14. The setting on.** Settings >
**General**, at the bottom: an **Advanced** heading with **Clear a picture or file from my clipboard
to send a pasted line**, unticked, a (?) and a grey line saying it's lost. Tick it.
- A picture on the clipboard, send `Paste` with its hotkey: the line arrives, Ctrl+V in Paint
  pastes nothing, and the send log's entry ends with "Clipboard cleared (a picture).". The Nexus
  log has one line about it.
- Copy a file in Explorer, send from the quick menu: the same with "(a file)", and the file is
  still in its folder.
- Copy `my own text` in Notepad and send: it's back on the clipboard, and the log says nothing
  about clearing.
- A macro with two `★` lines and a picture on the clipboard: both lines arrive.

**AJ15. What it never clears.** The setting
still on. Copy a few cells in Excel (or formatted text in Word; skip without either), send
`Paste`: refused, the error ends with "It wasn't cleared for you because there's text on it too.",
and the cells still paste. Then a picture on the clipboard and a macro with only typed lines
(`Say`): it's sent and the picture is still there. Then `Paste` with your Chat key unbound in
Nexus > Options > Game Keybinds: the error is about the key, and the picture is still there (bind it again). The
same with Shift held for 3 seconds after clicking **Send now**. Untick
**Advanced options** and send `Paste`: refused as in AJ13; tick it again: the setting is still
ticked. Restart the game: still ticked. Untick it when you're done.

**AJ16. Only HTML on the clipboard.** It uses the macro `Paste` (with `★`).
- Untick the clear setting (AJ14). Run this in a PowerShell window (it puts web formatting without
  plain text on the clipboard):
  `powershell -NoProfile -Sta -Command "Add-Type -AssemblyName System.Windows.Forms; [Windows.Forms.Clipboard]::SetText('<b>only HTML</b>', 'Html')"`.
  Send `Paste`: refused, chat doesn't open, and the error says the clipboard holds something that
  isn't plain text.
- Tick the clear setting, run the command again and send `Paste`: still refused, and the error now
  ends with "It wasn't cleared for you because there's text on it too.". Untick it again.

**AR1. Sorted by default.** The tree shows, at every level, folders first and then macros, A-Z
with case and accents ignored: `alpha` before `Boss 2`, `Boss 2` before `Boss 10` (numbers in
number order), `Émile` before `Emma`. Create a macro and a folder, rename one, move one with
**Move to...**, import one (**Import...**) and restore one from the trash bin: each takes its
place in the order at once. Close and reopen the game: the order is the same, and `macros.json`
lists them in that order. **Chains** (at the bottom) is never moved by the sorting, and its
folders and chains are sorted too: folders first, then chains.

**A8. Typing as soon as the name box opens.** The fault only shows the first time the box opens after a
start, so don't open it before this. Don't click in any box here.
- Start the game, open the library, **New** > **Macro** and type `First` straight away: it replaces "New
  macro", and no letter reaches the game (no window opens, your character doesn't move). Enter makes the
  macro, and typing goes on in its message box.
- **New** > **Macro** again, type `First`, Enter: the error says the name is taken. **OK**, and type `Second`
  straight away: it goes into the name box. Enter.
- **New** > **Folder**, untick **WvW** and press W: no letter goes into the name box. **Cancel**,
  close the library and walk with your keys: they work as always.
- Restart the game. Right-click `First` > **Rename** and type `Third` straight away: it replaces the old
  name. Enter.
- **New** > **Button** and type `thi` straight away: it goes into the search box and `Third` is listed.
  Escape clears the box, Escape again closes the list. Do it once more: the same.
- Delete `Second` and `Third`.

**AV12. The default sound.** gear > **General** > **Scheduled
macros**: **Play a sound when a scheduled macro is due**, unticked the first time. The list has Windows' default sound and
up to eight more; **Play** plays each one and reads **Stop** while it does (try **Alarm** and stop it). Pick **Chimes** and tick the box: when `Advert`
is due, it plays once, also with the boxes hidden (once they're shown). **Open box** itself is silent. Untick it: silent.

**AV26. Stopping and frame rate.** With **Alarm** playing: disable the addon in Nexus: it's silent at once, and the game goes on. Enable
it again. Then play **Alarm** and close the game: it closes as fast as always. Opening the list and **Play** cost no stutter.

**AV27. Your own sounds.** `Advert`'s list of sounds > **Open sounds folder**, at its end: the folder opens, new and empty, and the list
said "No WAV files in the sounds folder yet". Put in a short WAV file called `horn.wav`, one longer than 10 seconds, an MP3 renamed to `.wav`, and a folder with
another WAV file in it. Open the list again: **Your sounds** has the first three, A to Z, two of them grey with the reason when you point at them, and nothing from the folder.
Pick `horn.wav`: **Play** plays it, and so does `Advert`'s box when it's due. General's **Default sound** has the same list. AV25's
macro with `"file:horn.wav"` plays it now too.

**AN1. Turn one on.** Select `Say`: next to **Favourite** and **Pin to Favourites** there's
**Show a button on the screen**. Tick it: a button appears near the middle of the screen, with a
thin bar in `Say`'s channel colour, the name, and a dotted grip on its left. Tick it for `Two`
and for the `Test` folder too: each new button appears a little lower and to the right of the
last; the folder's has a small folder shape in the folder's colour instead of the bar. Give a
macro a very long name: its label is cut with "..." and the tooltip shows the full name. Untick
the box for `Two`: its button goes.

**AN2. A macro's button sends.** Click `Say`'s button: it's sent, and the send log (session Z)
says "On-screen button". Hover it: the tooltip shows its lines with their channels, as they're
typed. Click it twice quickly: it's sent once (the second click is in the send log as ignored,
within a second of its last send). While the long macro is sending, click `Say`'s button: the
button is faded, nothing is sent and the log says another macro was still sending. With **Wait
until I've finished typing in chat** ticked (session AB), open chat and click the button: it
waits for chat, then goes once you close it.

**AN3. Move and lock.** Hover the grip: the pointer becomes a hand and a tooltip says "Drag to
move the button.". Drag it by the grip: the button follows and stops at every screen edge
(never partly off it); let go: it stays there. Restart the game: it's in the same place. Change
the game's window size or resolution: it's in the same relative place, fully on the screen. A
drag by the grip never sends. Right-click the button: **Lock**, **Hide this button** and **Open
in the library**. Click **Lock**: the grip goes (the button can't be moved); right-click >
**Unlock** brings it back.

**AN4. Clicks never reach the game, and a drag never sends (most important).**
- Click the button: you don't target anything, move or turn the camera.
- Start a left-drag on the game world (turning the camera) and let go over a button: nothing is
  sent. Do the same over a row in a folder button's window (AN6): nothing is sent.
- Start a right-drag on the game world and let go over a button: nothing happens. Do the same
  over a row in a folder button's window, and over a row in the quick menu window: no Pin to
  Favourites menu opens.
- Press the left button on a button, move off it and let go on the game world: nothing is sent.
- With buttons on the screen, walk, use skills and chat with your usual keys: the game gets
  every key (the buttons never take the keyboard), and Ctrl+F1 still sends `Say`.
**(question)** Did any key or click ever reach the game when it shouldn't, or not reach it when
it should?

**AN5. Hidden while not playing, and the show/hide key.** Take a waypoint: the buttons are gone
during the loading screen and come back after it. Go to character select: no buttons. Press the
**Show/hide on-screen buttons** key: every button goes; press it again: they're back. Right-click
the chat bubble icon: **Hide on-screen buttons** (or **Show on-screen buttons**) does the same.
Restart the game while they're hidden: they stay hidden. Hide them, then tick **Show a button on
the screen** for another macro: they all show again.

**AN6. A folder's button.** Click `Test`'s button: a window opens right beside it (on the right,
or on the left when the button is near the right edge), listing what's in `Test` as the quick
menu does, with the folder's name at the top. It can't be dragged. Click `Inner`: it opens in
place and stays open. Click a macro in it: it's sent and the window closes. Open it again and:
- click `Test`'s button again: it closes;
- click on the game world or on the library window: it closes;
- open it, then click another folder button (make one for `Inner`): the first closes and the
  second opens;
- open it and take a waypoint: it's closed after the loading screen; open it and Alt+Tab: it
  closes;
- move the button to each screen edge and corner and open it: the whole window always shows;
- with many folders open (or session X's sample library), it grows to about 60% of the
  screen's height, then scrolls inside (mouse wheel, scroll bar).
There's no idle timer: it stays open until one of the above.

**AN7. Dimmed and greyed buttons.** Give `Say` a filter for another map (session H): its button
is faded, a click sends nothing, and the tooltip says it isn't set for this map. Give every
macro in `Inner` that filter: `Inner`'s button is faded and a click opens nothing. Put `Two`
(with its button shown) in the trash bin: its button is greyed and says it's in the trash bin;
restore it: the button works again. Delete a macro with a button for good (empty the bin): the
button is greyed, says it's gone, and right-click > **Hide this button** removes it.

**AN8. Random-line macros.** Tick **Send one line at random** on a macro with three lines and
show its button: the tooltip says "One of these, at random:" and lists every line with text.
Click it a few times (a second apart): a different line goes each time, as from the library.

**AN9. Open in the library.** Close the library, then right-click a button inside `Test > Inner`
> **Open in the library**: the library opens with that macro selected and its folders open. Then open the settings window, drag it
over the library and do it again: the library comes in front.

**AN10. Text size.** Try the biggest and the smallest text size (session M): the buttons, their
labels and the folder window grow and shrink with it; nothing overlaps or is cut off (only a
long name, with "...").

**AN12. Saved settings.** With the game closed, look in `settings.json`: `screen_buttons` lists
each button (`id`, `locked`, `shown`, and `x`, `y`, `screen_w`, `screen_h` once it's been moved),
and `screen_buttons_shown` is there once you've used the show/hide key. Change one button's `x`
to `"left"` and start the game: that button is back near the middle, and nothing else is lost.
Export a folder that has a button (Import and export): the exported file has no button in it.

**AQ1. New > Chained macro.** Hover **New** > **Chained macro**: it's on (not greyed), and its
tooltip says it makes a new chain that goes into the selected folder of chains, else at the top
of Chains. Click it with nothing selected: the name pop-up "New chain name:" opens with "New
chain"; confirm: the chain is at the top of **Chains**, selected, `New chain  (chain, 0)`, with
**Show a button on the screen** unticked. Select a folder of chains (`Trains` from AP2), **New** >
**Chained macro**: it goes into that folder. Select a macro inside `Meta` and do it again: the new
chain goes next to `Meta` (into the folder that holds it, or the top of Chains), never inside `Meta`. Select a folder of chains at level 6 (AP2's):
**New** > **Chained macro** opens the error window ("Clicked New > Chained macro with ... selected").
Delete what you made.

**AQ2. Turning the window on.** Select `Meta`, tick **Show a button on the screen**: a small window
appears near the middle of the screen: a title row `Meta` with `1/4` in the normal text colour
(as easy to read as the buttons' text, not grey), the main button `Step 1` across the whole window
with its name centred and a thin bar in its channel colour, and below it **< Prev** (greyed) at
the bottom left and **Next >** at the bottom right, their outer edges in line with the main
button's. Give `Step 2` a long name (about 30 letters): the window is that wide on every step, and
**Next >** doesn't move as you step (layout changed 2026-12-17). Hover the box: its
tooltip says what the window does. Untick it: the window goes; tick it again: it comes back where it
was. Drag the dotted grip: it moves and can't leave the screen; right-click > **Lock**: the grip
goes; **Unlock**: it's back. Use your show/hide key: the window goes and comes back; the chat bubble's right-click
menu has **Hide on-screen buttons** / **Show on-screen buttons** too. Open **New** > **Button**: after
the library's items a light blue **Chains** heading lists `Meta  (chain)` and your folders of chains
(faded, not pickable); pick `Meta` with its box unticked: it ticks and the library selects it. A
word typed in the picker's search finds a chain by its name or its macros' text; a chain's macros
aren't listed. Take another chain and tick its box too: two windows, each moves on its own. Untick
the extra one.

**AQ3. The main button sends, and stays.** Click the main button: `Step 1` is sent to Say, the
send log (session Z) says "On-screen button" and names the macro `Meta: Step 1`, and the window
still says `1/4 Step 1`. Click it again after a second: it sends again. Click it twice quickly: the
second click is ignored. While it's sending, the main button is faded and a click does nothing.
With **Wait until I've finished typing in chat** on (session AB) and the game's chat open, a click
waits and sends when you close chat.

**AQ4. Prev, Next and Start over.** On `1/4`, **Prev** is greyed (a click does nothing). Click
**Next**: `2/4 Step 2`, and nothing is sent (check the chat and the send log). **Next** twice more:
`4/4 Step 4`; **Next** is greyed now and **Start over** appears in the middle between **Prev** and
**Next** (the window keeps its width). Click **Prev**: `3/4`;
**Start over** goes away. Back on `4/4`, click **Start over**: `1/4`, nothing sent. A chain with one
macro has no **Start over**. While a long macro is sending (session B's `Long`), **Prev** and
**Next** still move the chain.

**AQ5. The tooltips.** Hover the main button: "Chain: Meta", "Step 1 of 4: Step 1", its line with
its channel, then the four titles numbered with "(you are here)" after the first, then "Click to
send this step. It stays on this step: Next moves on." and "Drag the grip on its left to move it.
Right-click for more." (locked: only "Right-click for more."). Hover the title row: the same
with "The chain's name and its step. Right-click for Start over." Hover **Next**: step 2's macro
and its line, the titles, "Click to move on to this step. Nothing is sent." Hover the greyed
**Prev**: "This is the chain's first step." On `3/4` hover **Prev**: step 2's macro and "Click to go
back to this step. Nothing is sent." On `4/4` hover **Next**: "This is the chain's last step:
Start over goes back to the first." and **Start over**: step 1's macro and "Click to go back to
the first step. Nothing is sent." Give a macro a note: the tooltip shows it in grey above the
lines (the chain's own note is AP15). A chain of 25
macros: the titles are cut to about 20 around the current one, with "...".

**AQ6. The right-click menu.** Right-click the title row, the main button, **Prev**, **Next**,
**Start over** (on `4/4`) and the grip in turn: each opens the same menu with **Start over** (greyed on step 1), **Lock** or
**Unlock**, **Hide this button** and **Open in the library**. **Start over** from the menu
goes to step 1. **Lock** hides the grip. **Hide this button** removes the window and unticks the
chain's box. **Open in the library** opens the library with the chain selected.

**AQ7. A press must start on the button.** Hold the left mouse button
on the game world, turn the camera and let go over the main button, **Next**, **Prev** and
**Start over** in turn: nothing is sent and the step doesn't move. Do the same with the right
button: no menu opens. A normal click on each still works.

**AQ8. Dimmed outside the chain's map.** Give `Meta` a filter for another map (its **Where it's
active**, AP7's way) so it's not active here: the window is dimmed, the main button does nothing
and its tooltip says "Not set for this map or game mode: the button doesn't send here.". **Prev**,
**Next** and **Start over** still work and change the step. Take the filter off. Give only `Step
3` a filter for another map and step to `3/4`: the main button is dimmed with that reason, while
`Step 2` and `Step 4` still send. **Next** and **Prev** don't skip `Step 3`.

**AQ9. Make this the current step.** Select `Step 3`: its header has **Make this the current
step** beside **Send now** and **Preview**; hover it: the tooltip says the button and the quick
menu send it next and nothing is sent now. Click it: the window says `3/4 Step 3`, the button is faded
with the tooltip "It's the chain's current step...", and the tree row `Step 3  (current step)`
shows it. Right-click `Step 1` in the tree: **Make this the current step** is there; pick it: the
step is 1 and the mark moves. Right-click the current macro: the item is ticked and greyed.
Select `Meta`: its details number the macros with "(current step)" after the current one, a grey
"Step 1/4" and **Start over** (greyed on step 1; hover: "Goes back to the chain's first macro.
Nothing is sent."). **Send now** and **Preview** on `Step 2` send it and show it, and the step
doesn't move.

**AQ10. Deleting, moving out, the trash bin.** Make `Step 2` current, then delete it: the step
goes to the macro in its place (`Step 3`, now 2/3). Make the last macro current and delete it:
the step is the new last. Restore the deleted ones from the bin (they come back at their old
place). Move the current macro out of the chain into `Test`: the same rule.
Put `Meta` at `3/4`, delete `Meta` (to the bin), then restore it: the window and the step are back
(`3/4`). With `Meta` in the bin, its window is greyed with "It's in the trash bin: restore it to
use this button."; empty the bin (or delete it for good): the window is greyed as missing, its
tooltip says so, and **Hide this button** removes it.

**AQ11. Kept across maps and restarts.** Put `Meta` at `3/4`, change map (a waypoint to
another map and back): still `3/4`. Reorder the chain so `Step 3` is first (AP5): the step stays on
`Step 3` (now 1/4). Close the game (or reload the addon in Nexus) and start again: still on `Step
3`, and the window is where you left it (and locked, if you locked it). With the game closed,
`settings.json` has `"chain_positions"` with the chain's id, `"macro"` and `"step"`.

**AQ13. The quick menu's search: names only, no Enter.** Open the quick menu and click its search
box. Type `meta`: under a **Chains** heading `Meta` is listed (after any macros that match). Type
`Step`: the macros `Step 1` ... are not listed here (they're in a chain, found only by the chain's name),
and `Meta` isn't either (the name has no "step"). Type `ME` and then `méta`: case and accents are
ignored. With `Meta` the only result: press **Enter**: **nothing is sent** and the menu stays
open; the arrow keys skip it. Click it: it sends. Then type a word that finds an ordinary macro
and a chain: **Enter** sends the highlighted ordinary macro as before.

**AQ14. Other ways to send never move the chain.** At `2/4`: **Send now** on `Step 4`, **Preview** on
`Step 1`: each sends or shows its macro
and the step stays `2/4`. The send log names the macro `Meta: Step 4` in every case. Chain macros
have no hotkey (their editor has no hotkey section).

**AQ15. The example chain.** With a fresh addon folder (W1's way, then put your own back): the
library's **Chains** node says **Chains (1)** and holds **Example: Battle in Tarir** with six macros,
`Formup` to `Thanks`, each one Squad line; select the chain: **Where it's active** lists **Auric
Basin**. Its window (tick its box) is dimmed outside Auric Basin and bright inside it. The library
is saved as format 2 (`macros.json` says `"format": 2`). Delete the chain, then **Add the example
macros** on the options page: it asks about the Examples folder as before and, once you confirm, the
chain comes back (a second one is not added while one with that name is at the top of Chains). Rename it and add the
examples again: a fresh copy of the chain is added.

**AQ16. The waypoint links, in game.** In Auric Basin, with a squad (or ask a friend to read it),
send `Formup` and `Pylons: split up` from the chain window: each `[&...]` code shows in the chat
as a waypoint name (`Forgotten City Waypoint`, and `Northwatch`, `Eastwatch`, `Southwatch`,
`Westwatch Waypoint`); clicking one shows that waypoint on the map. With the game in German,
French or Spanish the names are in that language. The macro's own lines in the editor show the
codes as typed.

**AQ17. Advanced options on and off.** Tick **Advanced options**: AQ1 to AQ6 work the same. With
session K's linked macro (or skip this part): link `Step 2` to a text file, step the chain to it,
then untick **Advanced options**: the main button is greyed with the reason, a click does nothing,
and **Prev** and **Next** still work; the quick menu's row is faded. Tick it again and unlink the macro.

**AQ18. Text size.** At the biggest and the smallest text size (session M): the chain window's title,
main button, **Prev**, **Next** and **Start over** fit (the main button's name centred, Prev and
Next at its left and right edges, Start over never over either), a long chain name or macro name is cut with "..."
(the tooltip shows it in full), the window still drags and stays on the screen, and the quick menu's
Chains row, its tooltip and the chain's details (**Start over**, "Step 2/4") fit.

**AQ19. The title row: a little space, and it drags.** On `Meta`'s window:
between the name `Meta` and `1/4` there's a clear gap (about the width of two letters), also at
the biggest and the smallest text size (session M). With the window unlocked, press on the title
row and drag: the window follows and can't leave the screen; let go and change map or restart:
it's where you left it. A click on the title alone does nothing (no send, no step, and the window
doesn't shift). Hold the left
mouse button on the game world (the camera turns) and let go over the title row: the window
doesn't move. Hover the main button: its tooltip ends "Drag the grip on its left or its title to
move it. Right-click for more." Right-click > **Lock**: the title row no longer drags (the grip is
gone too); **Unlock** again. The dotted grip still drags as before.

**P7. Search in the quick menu window.** Open the quick menu with its key: the search box at the
top, whose hint says "Search (arrows pick, Enter sends)", is **not** active (walk with your
movement keys: the character moves). Click the box and type `say`: the list becomes a flat list,
`Say  (Test)`, coloured by channel, with its hotkey on the right and the line preview on hover;
it's highlighted (the only result). Press **Enter**: `Say` is sent and the window closes. Open it
again: the box is empty and the folders are back. Type `zzz`: "No macro active here matches".
**(question)** While typing in the box, did any letter, or the Enter, also reach the game (chat
opening, a skill, movement)?

**P10. Arrow keys in the quick menu's search.** Open the quick menu with its key, click the search
box and type `t` (so `Test`'s macros all match: several results):
- the first result is highlighted (a filled box behind it, its text still readable); press
  **down**: the highlight moves to the next one; **up** goes back; up on the first goes round to
  the last, down on the last to the first. Press **Enter**: the highlighted macro is sent (check
  which one arrives in chat) and the window closes;
- type a different text: the highlight starts on the first result again;
- hover a different result with the mouse and press Enter: the *highlighted* one is sent, not
  the hovered one; clicking sends the clicked one;
- with **Advanced options** off and a macro linked to a text file among the results (session K):
  the highlight skips it (it's faded with "(advanced option)"); if it's the only result, nothing
  is highlighted and Enter does nothing;
- with a few hundred matches (P9's library), arrow down past the bottom of the list: the list
  scrolls inside the window to keep the highlight in view (only the first 30 are listed), and
  the search box stays at the top;
- in the Quick Access menu (right-click the chat bubble), click the box, type and use the arrows:
  the same, and that menu closes on Enter as before;
- **(question)** while pressing the arrows (hold one down too) and Enter in the box, does anything
  happen in the game: the character moving or turning, the camera, chat opening? Note if you use
  arrow keys for movement.

**AW1. Open it.** **Import and export** > **Get packs...** (the first item): the window opens, says it's
loading, then lists the packs in your language, the most downloaded first. The game doesn't stop while it
loads. Close it and open it from right-click **Chains** > **Get packs...**: the list is there at once.
In that menu, point at **New folder for chains** and at **Get packs...**: each has its own tooltip.

**AW2. Search.** Type `soo-won`: only packs with it are left, and a row says where it was found (a macro, a tag).
Add a second word that's in none of them: "No pack has all of that." Type a German word like `drachen` with
**English** chosen: it says how many are in other languages, and **Show all languages** shows them. Escape and
the x clear the box. No letter reaches the game.

**AW3. The filters.** Pick a **Type** and a **Language**, and sort by **Newest** and **A-Z**: the list follows. Tick
**Only for the map I'm on** on a pack's map: only packs for it are left, and still so after you change maps. Tick
**Only my packs**: "You have no pack from the library yet." Restart the game and open the window: type, language and
sorting are as you left them, both ticks are off.

**AW4. The details.** Click a few packs: description, maps, tags, version, and the names, with the first chain open.
Folders open and close. Point at the marks: each says what it means. **Report a problem** opens GitHub's
form in your browser with the pack's name filled in (don't send it).

**AW5. Get a pack.** Click **Get this pack** on a small one (Living World Season 2): the import preview opens,
with whose pack it is at the top and no choice of where it goes. Point at a macro: its lines show. **Cancel**: nothing
was added. Get it again and click **Import selected**: a new folder is under **Chains**, no hotkey came along
and nothing was sent. Its details say "From the macro pack library: ... (CC BY 4.0)" and **Show in Get packs** opens
the window at it. The pack now has **Added**, **Check for updates** and **Show in library**, which selects the folder and
brings the library in front of Get packs: click it with the two windows on top of each other, then with the library
closed. **Get packs** stays open. **Undo import**: the folder
is gone, and the pack can be got again.

**AW6. A taken name.** Make a folder under **Chains** with the same name as the pack, then get the pack: the preview says
yours stays and the new one becomes "... (2)". Import it: your folder is as it was. Delete both.

**AW7. A file from the website.** Download a pack on the
[website](https://marthisdil.github.io/GW2_Chat_Messages_Macro_Packs/) and import the file (**Import...**): its folder has
the credit too, and Get packs shows the pack as **Added**. Move and rename the folder, and restart the game:
still so. Export the folder and import the export: the copy has the credit too.

**AW10. Looks.** The smallest and the biggest text size, German and French, and the window as narrow as it goes (the
details move below the list): every text and button can be read and reached. With Pie UI's colours too, if you
have it.

**AW11. Advanced options on.** AW1 and AW5 work the same. A pack marked **Uses Advanced options** (if there is
one) can be got with the box off too: its macros are blocked until it's on.

**AW12. Frame rate.** With the window open and a pack selected, scroll the list and type in the search box: the frame rate is
the same as with the window closed.

**L2. Unloading.** Send `Long`
and, while it's sending, unload the addon in Nexus > Addons: the game doesn't freeze and the unload
finishes within about a second. Do the same right after sending `{map}` on a map that isn't looked
up yet (delete `maps.json` first): done within a few seconds. Load the addon again: everything's
there. Then unload and load it about five times with nothing sending (SEC-036): each unload
finishes at once.

**AW8. The pack library can't be reached.**
- Close the game. Open Notepad as administrator, open `C:\Windows\System32\drivers\etc\hosts`, add these two lines at the
  end and save: `0.0.0.0 marthisdil.github.io github.com` and `:: marthisdil.github.io github.com`. Then run
  `ipconfig /flushdns` in PowerShell.
- Start the game and open the window: it says why the list can't be loaded, and the game doesn't stop.
- With the game running, take both lines out, save, run `ipconfig /flushdns` again and click **Try again**: the list comes.
- Put the lines back, save, flush, and click **Get this pack**: the reason is in the details, not in the error window.
- **Take both lines out again**, save and flush: GitHub doesn't open in your browser while they're there.

**AW9. Closing in the middle.** Click **Get this pack** and close the window at once: no preview comes up later. Do
it again and quit the game at once, and once more and unload the addon in Nexus: neither hangs.

**AW13. Connect a folder.** Import version 1 of a small pack, whose file doesn't say what it is:
[Visions of Eternity, version 1](https://github.com/Marthisdil/GW2_Chat_Messages_Macro_Packs/releases/download/visions-of-eternity-v1/visions-of-eternity.json).
Rename its folder and move it into another folder under **Chains**. In Get packs, select the pack: "Your folder "..." looks like
this pack", with the right folder. Click **Get this pack**: nothing is downloaded, and **Get a new copy** is next to **No**. Click
**No**: a small **Connect** stays, also after a restart. Click it: the folder is connected, its details show whose it is, and the
pack says you have the newest version (versions 1 and 2 of it are the same). No macro changed.

**AW14. Update, with your own changes.** Quit the game. In `macros.json`, in that folder's `"pack"`, change `"version": 2` to `1`.
Start the game. In the folder's chain change one message, delete one macro, add one of your own, and drag one to another
place. Right-click the folder > **Check for updates**: the window opens at the pack, "1 of your 2 packs have a newer version" (the 2 is
how many packs you have), and it has **Newer version**. Click **Update...**: only the deleted macro is listed, unticked ("you deleted it: stays gone"). Click
**Update**: everything is as you left it, and the pack says you have the newest version. **Undo import**: it's version 1 again. Do
it once more with the deleted macro ticked: it's back, and nothing else changed.

**AW15. The update's rows.** Version 3 of Living World Season 2 changed some messages (2026-12-27). Delete the copy you got in
AW5, if you have one. Import
[version 2](https://github.com/Marthisdil/GW2_Chat_Messages_Macro_Packs/releases/download/living-world-season-2-v2/living-world-season-2.json)
of it. In its chain **Dry Top**, change the message of **Sandstorm**, and give **Formup** a hotkey, a colour and another place in
the chain. **Check for updates**, then **Update...**: ticked are **Formup**, **Locked chests** (new), **Chests** (taken out),
**Time Out** and the two chains (their notes); **Sandstorm** is listed, unticked ("you changed it: yours stays"). Point at the rows: yours and the
pack's lines show. Click **Update**: the ticked rows are done, and your **Sandstorm** is as you left it. **Formup** has the new
message, and still your hotkey, colour and place. **Chests** is in the trash bin. **Undo import**, change the message of **Chests** too, and click
**Update...** again: now **Chests** starts unticked, and it stays after **Update**.

**AW16. The trash bin.** *Needs AW15's folder at version 2: **Undo import** first.* Tick a macro you had changed and update: the pack's is in its place and yours is in the
bin. **Undo import**, turn the trash bin off, and tick it again: **Update** asks first and names it. **Cancel**: nothing happened.
**Turn on the trash bin and update**: yours is in the bin, and the setting is on.

**AW17. A chain, a box and a linked macro.** *Needs AW15's folder at version 2: **Undo import** first; for the link **Advanced options** on.*
Add a macro of your own behind **Favor**, and link **Formup** to a text file. **Update...**: the linked macro starts
unticked and says why. **Update**: your own macro is still behind **Favor**. *Can't be run yet, no pack has it (2026-12-27):* with a
new order in the pack's chain, the chain takes the new order. An open box of a scheduled macro that's updated stays in its place, starts again and sends nothing.

**AW18. The library can't be reached while updating.**
Do AW14's first steps again. Block the library's two addresses as in AW8. **Check for updates**, **Update...** and **Yes** (on a folder
without a mark) each say why it doesn't work, the list from before stays, and nothing in your library changed. The game doesn't stop.
Take the two lines out of `hosts` again and flush.

**AW19. Updating while sending.** Send a macro with three lines and a wait between them, and click **Update** (AW14) before the last line: the macro is sent
to its end, and nothing else is.

**AW20. The update window's looks.** With the smallest and the biggest text size, in German and French: every text and button in **Update a
pack**, and the third row in Get packs, can be read. With **Advanced options** on, AW14 works the same. With the window open, the frame rate is as with it closed.

**AI8. Discord Post.** With **Advanced options** off, click **?** and hover
**Discord Post** (the last entry): the tooltip says it opens this addon's Community Addons post on the
Raidcore Discord, that you need to be signed in and in that server, and shows the address. Click it:
your browser (or the Discord app, if your PC opens such links there) shows the addon's post. In full
screen it opens behind the game: Alt+Tab. With **Advanced options** on, the entry is the same.

**AV30. Your own sounds on a network drive that works.** *(new, 2026-12-28)* Right after L5, with the game closed. In the same Command Prompt:
`rmdir sounds` (that takes out only the link), then `mklink /D sounds \\localhost\C$\Windows\Media`: your own PC, reached as if it were a network
drive, with plenty of WAV files. Start the game:
- The list of sounds opens at once. It has Windows' sounds, and none under **Your sounds**. `Advert` shows "horn.wav (can't be used)" with the reason.
- Export `Advert` and import the file: the preview says "horn.wav, not on this PC" in yellow. Cancel.
- Close the game, run `rmdir sounds` again, and rename `sounds.keep` back to `sounds`. Start the game: `horn.wav` is still
  picked, isn't yellow any more, and **Play** plays it.

**AN14. A scheduled macro's right-click menu.** *(new, 2026-12-28)* Right-click `Advert` (AU3) in the library:
**Show a button on the screen** is there without a tick, and there's no **Open box**. Click it: its box opens and
**nothing is sent**. Right-click again: the item is ticked. Click it: the box closes, and nothing is sent. Open it again,
click **Start** in the box, then untick the item while the box counts down: the box goes, and nothing more is sent when
the time comes. Open it once more, click **Start**, right-click the box > **Hide until due**: the box hides, and the item has
no tick. Click the item: the box is back with its count and time as they were, not cancelled. The same after hiding all
the buttons with your key. A scheduled macro whose schedule is "not set" has the item greyed, with the reason in its tooltip.
A folder under **Scheduled** doesn't have the item.

**AN13. A macro, a folder and a chain.** *(new, 2026-12-28)* Right-click `Say` > **Show a button on the screen**: its
button appears, the box in its details is ticked, and so is the item the next time. Click it again: the button goes. Turn it
on once more: the button is back where it was. The same with the folder `Test` and with a chain (its window appears).
Hide all the buttons with your key and turn one on this way: they're all shown again. A macro inside a chain and a folder
under **Chains** don't have the item. The same with **Advanced options** on.

**L5. Unloading with a sounds folder that doesn't answer.** *(new, 2026-12-28)* This stands in for a network drive that's
gone, without touching one of yours: nobody has the address `192.0.2.1`.
- First with your real `sounds` folder: put a `horn.wav` in it and pick it for `Advert`; **Play** plays it. Pick **Alarm**, click **Play** and
  unload the addon in Nexus > Addons while it plays: silent at once, no freeze. Load it, open the list of sounds and unload again right away: no
  freeze. Load it, pick `horn.wav` again, and close the game.
- In the addon's folder (`<GW2>\addons\GW2_Chat_Messages`), rename `sounds` to `sounds.keep`. Open a Command Prompt as administrator, go to that folder
  (`cd /d "<the folder>"`) and run `mklink /D sounds \\192.0.2.1\x\sounds`.
- Start the game and select `Advert`: "horn.wav (can't be used)" in yellow, and pointing at it says that the sounds folder is on a network drive. Open the
  list and click **Play**: Windows' default sound at once, no wait and no stutter. (Don't click **Open sounds folder**: Windows itself
  looks for the address then.)
- Click **Play** once more and unload the addon right away: it's done **at once**. Before the fix that took about 21 seconds.
- Leave the link for AV30. Not running AV30 now: take it out as its last step says.

**AW22. The toolbar's button.** *(new, 2026-12-28)* The library's toolbar has **Get packs** right before **Import and
export**, with a wider gap in front of it. Point at it: the tooltip says what it does, and that it downloads the list. Click
it: the window opens in front. Make the library narrow: the buttons wrap, none is cut off or covers another. **Import and
export** > **Get packs...** and right-click **Chains** > **Get packs...** still open the same window. The same with
**Advanced options** on.

**AW21. Only packs I don't have.** *(new, 2026-12-28)* With one pack in your library, tick **Only packs I don't have**: that
pack is gone from the list, and the others are there. Tick **Only my packs**: the new tick goes off by itself, and only your
pack is left. Tick the new one again: **Only my packs** goes off. Search for your pack's name: "You already have every pack
that fits." On your pack's folder in the library, click **Show in Get packs**: every tick is off, and the pack is selected.
Restart the game and open the window: every tick is off.

**N6. A long alert fits the screen.** *(new, 2026-12-28)* Advanced options off. Make a macro `Star` with
the line `Hello ★`, give it a hotkey and close the library. Copy a picture (Windows+Shift+S, then drag over
something) and press the hotkey: nothing is sent. Look at the yellow alert near the top of the screen:
- it's on three lines, one under the other, and nothing is cut off on the left or the right;
- the second line ends in "...", and the third says "The rest is in the error window.";
- the error window opens without taking focus, and has the whole message.

Then a short one: press a hotkey that's set on two active macros. That alert takes one or two
lines, and doesn't mention the error window. Note your game window's size and the game's Interface Size.

**AV2. Start, the countdown and Send.** Click **Start**: the line is in chat once, and the box is
small and says "next in 0:5x", counting down each second. At 0:00: its border pulses gold for about 5 seconds
and stays gold, and there's a big gold **Send**. **Wait 10 seconds: nothing is sent.** Click **Send**: the line goes out
once, and the box counts down to the next minute as counted from **Start**, not from your click.

**AV4. Skip.** While it counts down, **Skip**: the countdown jumps to the next turn after, and
nothing is sent. When it's due, **Skip**: nothing is sent and it counts down. On `Rally` (**Every
day**, a time an hour away) open the box: **Skip** moves it to "tomorrow". Set it to **Once**: no **Skip** before its time.

**AV16. The quick menu and New > Button.** The quick menu (its key, and the icon's right-click menu) has a green **Scheduled**
row after **Chains**, with folders and each macro's schedule; an open one shows a tick and "next in ...". **A click opens
its box and sends nothing**; on an open one the border pulses. Type `Adv` in the
search box: it's under **Scheduled**; press Enter and the arrow keys: nothing is sent, opened or picked there. **New** > **Button** lists them:
a pick opens the box and selects the macro.

**AY1. A backup, and the saved file.** With the game closed, copy the whole `<GW2>\addons\GW2_Chat_Messages` folder
somewhere safe. Start the game: as long as **Schedule Chains** is empty, `macros.json` keeps its old `"format"` (1, 2 or 3).
Make a schedule chain (**New** > **Schedule chain**), close the game: `macros.json` says `"format": 4` and has a
`"schedule_chains"` section. Start again: it's still there, as you left it. **At the very end of this session**, after AY6: delete
everything in **Schedule Chains** and empty the trash bin: the file has its old `"format"` again and no `"schedule_chains"`.

**AY8. A whole short event.** *(new, 2026-12-29)* On `Short`'s page click **Open box**: a box with "Stage 1 of 3: One", **Start** and **Cancel**; nothing
was sent. **Start**: `One` is in chat once, and the box counts down with "2/2". At 0:00: a gold border and a gold **Send**. **Wait 10 seconds: nothing is
sent.** Click **Send**: `One` again, and the box says "Stage 2 of 3: Two", "1/2". Go on to the end, a click for each: `Two` twice, `Three` twice, six posts
in all, each once and with the text of the stage the box showed. Then "Done: 6 of 6" and **Start** again. Point at the box in between: the list of stages with
their times and "(you are here)" at the right one, and the text that will be sent.

**AY9. Clicks that must not send.** *(new, 2026-12-29)* With `Short` started:
- leave the last message of `One` unanswered with the pointer on **Send**, and click fast and without stopping as the time of `Two`'s first one comes: what's sent is
  never `One`'s text once the box says `Two`, and a click in the first half second after the change does nothing;
- right-click the box > **Go to stage** > `Three`: nothing is sent. Keep clicking where **Send** appears: a click in the first half second does nothing;
- hold the left (then the right) mouse button on the game world, turn the camera so the pointer is over **Send**, and let go: nothing. The same
  over an open **Go to stage** menu: nothing is picked;
- walk, use skills and press Enter, Space and Tab with the pointer over the box: the game gets every key, and the box does nothing.

**AY10. Go to stage.** *(new, 2026-12-29)* While `Short` counts down: **Go to stage** > `Three`: the box is due with "Stage 3 of 3: Three", "1/2", and **nothing was sent**. **Send**:
`Three`, and the next one is due a minute after you picked the stage. Back to `One`, then the one that says "(now)": each begins at "1/2". Do it before **Start** too: the box offers
**Send**, not **Start**. A message that was due when you picked is **Skipped** in the send log. With **Wait until I've finished typing in chat** ticked and
chat open, click **Send**: the waiting box shows and **Go to stage** is greyed. Close chat: that stage's message goes out, once. Again, and **Cancel** in the waiting
box: nothing is sent, the box is still due, and **Go to stage** works again.

**AY11. A start time.** *(new, 2026-12-29)* Give `Short` a start time 2 minutes from now, **Every day**. The box: "Starts ..." with a greyed **Start**. At the time it pulses and **Start** can be
clicked; nothing is sent. Wait until the second minute of the event, then **Start**: it joins there and doesn't begin at the first message (the box named the stage before your click), and the times on the
chain's page stay true. Leave one message unanswered until the next comes: one **Missed** entry "Short: ..." and nothing sent. **Skip** once: nothing is sent, and it counts down to the one
after. After the last one: "Starts tomorrow ...". Set the start to an hour from now: **Skip** before Start moves it to tomorrow. **Once** instead of every day: no **Skip**
before its time, and the box closes at the end.

**AY12. A restart in the middle.** *(new, 2026-12-29)* Make the stages of `Short` every 2 minutes, 5 times, with a start time 2 minutes from now, every day. **Start**, then
**Go to stage** > `Two` and **Send**. Close the game and start it again: the box is where it was and still at `Two`, with the number that fits the
time that passed. **Nothing is sent** at the start, on the character select or after a map change. Click **Send** when it's due: `Two`, once. Then take the start time
away (**When I click Start**), **Start**, and restart the game: the box is back at **Start**.

**AY3. Moving macros in and out.** Drag `Say` (hotkey, favourite, on-screen button) onto a schedule chain: a pop-up "Move it
into the schedule chain?" lists what it loses. **Cancel**: nothing changes. Drag it again, **Move**: it's the last stage, with a
timer, no hotkey, no `*`, its on-screen button is gone, and **Ctrl+F1 in the game sends nothing**. Drag it back to `Test`: a
pop-up says its timer is removed. **Move**: its text is as before, and it has no hotkey (give it Ctrl+F1, Favourite and its button
again). **Copy to schedule chain...** on `Advert` (every 15 minutes): the copy has its minutes, and `Advert` stays where it is with
its schedule. **Move to schedule chain...** opens a window that lists only schedule chains and their folders. Drag `Meta` (a chain), a folder of
the library and a folder of **Scheduled** onto **Schedule Chains**: each is refused with a reason, and nothing moves.
**Send now** on a stage sends its lines once, and only on that click.

**AY2. Making one, and its pages.** Under **Scheduled**, first in it: **Schedule Chains (0)**. **New** > **Schedule chain**, name
it `WvW Rally`: it has one stage, `Stage 1`. On the chain's page set the start to **At a set time**, `7:45 pm`, Tue and Thu. Make
the stages of an evening: `Form Up` every 3 minutes, 6 times; **Add a stage** `1st Hour` every 10 minutes, 6 times; **Add a stage**
`2nd Hour` every 15 minutes, 2 times. The chain's page says 7:45 to 8:00, 8:10 to 9:00 and 9:15 to 9:30, "14 message(s) in all. The last
one: 9:30 pm.", and which stages have no text yet. Give each a line to `/party`. Pick **When I click Start**: the
times read "0:00 to 0:15 after Start" and so on. Type `7:75 pm`: red, and it says which time stays. Drag `2nd Hour` above `1st Hour`: the
numbers and the times follow. Put it back. A second `WvW Rally` beside it is refused. In another
schedule chain with `Stage 1` to `Stage 3`, delete `Stage 2`: **Add a stage** suggests a name that's free, not `Stage 3`.

**AY4. Same message as the stage before.** On `2nd Hour` tick **Same message as the stage before**: a question names both
stages (its own text goes); **Cancel** keeps it. Tick it again, **Replace**: its lines are grey and those of `1st Hour`,
and its row says "(same message)". `Form Up` has no such tick. Change the text of `1st Hour`: `2nd Hour` shows the change.
**Go to that stage** selects `1st Hour`, also while a search for `2nd` hides it (the search is cleared). Untick: the text stays, and can be changed. Tick it again, then drag `2nd Hour` right
below `Form Up`: **it still has the text it had**, and the tick is gone. Put it back, tick it, and delete `1st Hour`: `2nd Hour` keeps the text.
Restore `1st Hour` from the bin.

**AY5. The trash bin, export, import and a share code.** Delete `WvW Rally`: the bin shows `WvW Rally (schedule chain, 3 inside)`.
**Restore**: it's back, with its start time and ticks. **Export some...**: a **Schedule Chains** heading; tick only `WvW Rally`,
save it, and import the file: the preview lists it under **Schedule Chains** with the start time, "your local time" and each stage's
timer, and it comes in as `WvW Rally (2)`. **Undo import**. Right-click `WvW Rally` > **Export** > **Copy share code**, then
**Import...** > **Paste from clipboard**: the same. **Copy share code** on `2nd Hour` with its tick on: the import has an ordinary macro
with the text. Nothing opens or is sent.

**AY6. The release before.** With `WvW Rally` in the library, close the game and put release 2026.12.28.2303's DLL in place: the
library window says the macros are **read-only** (saved by a newer version), they still send, and an edit isn't saved:
`macros.json` still has its `"schedule_chains"` section after closing the game. Put this build back: everything is there and editable.

**AY7. Search, order, filters and Advanced options.** Type `Hour` in the library's search box: **Schedule Chains** and `WvW Rally`
open with both stages marked; a word from `1st Hour`'s line also finds `2nd Hour` while its tick is on. Clear it. Sorted A-Z,
folders come first in **Schedule Chains**, then schedule chains; the stages keep their order. Give `WvW Rally` a filter (WvW only): in PvE
it and its stages are dimmed. Clear it. Tick **Advanced options**, link `1st Hour` to a text file (session K) and edit the file: both stages show
the change. Untick **Advanced options**: both are dimmed with "(advanced option)". Tick it again and unlink it.

**AY13. A real evening.** *(new, 2026-12-29)* The wiki's example with your guild, or any event of an hour or more in WvW: each message when the chain's page says, the texts you
wanted, and the box out of the way. Give one stage a filter (PvE only) for a while: in WvW, at that stage, the box says **Not set for this map** and the button reads **Force
Send**: it sends here, once. At the other stages it says **Send**.

**AY15. Two boxes at once.** *(new, 2026-12-29)* `Short` and `Advert` open and started: each keeps its own time, and a **Send** in one never changes the other. Give `Short` a sound of its own on its
page: it plays at every stage, once. Both due in the same minute: one sound. No stutter each second, and the frame rate is the same as with the boxes
closed.

**AY16. Looks.** *(new, 2026-12-29)* The box in all states, with a long stage name, at the smallest and the biggest text size, in German and French, with a 24-hour clock, and with Pie UI's
colours if you have it: every text and button fits, and the box doesn't change its width when the stage changes. **Go to stage** with 20 stages fits on the screen.

**AX1. What goes along.** *(new, 2026-12-29)* Take a folder with a hotkey on one macro, notes on two, and a macro you
imported with **Note where it came from** ticked. Right-click it > **Export** > **Share to the pack library...**: **Include the
notes** is off, and the grey line counts the hotkey. Click **Show the notes**: every note is there with its macro's path,
and none has the line about where it was imported from. Click **Copy the pack and open GitHub's form**, close the page, and
in the library **Import and export** > **Import...** > **Paste from clipboard** > **Import selected**: the new folder has no notes and no
hotkeys. Now tick **Include the notes**, click **Copy the pack again** and import that: the notes are there, still without the line about
the import. Delete both folders.

**AX2. GitHub's form comes up filled in.** *(new, 2026-12-29)* Type a name, a description, two tags and a name to credit, one of them with
`&`, `#`, `%` and an accent (`Räid & "fun" #1 100%`), and click the button. Your browser opens the pack library's form with exactly
those texts, and the window in the game says what's left to do. Click into **Share code** and press Ctrl+V: the code is there, from
`CHATMSG1:` on. Close the page without submitting. Do it once more signed out of GitHub (a private window as your default browser, or
sign out): after signing in the form is filled in too. Take the picture `pack-share-form.png` here (`docs/screenshots.md`). Restart the game and open the window for another macro: the name to credit is
still there, the other fields are its own.

**AX5. A new version, and somebody else's pack.** *(new, 2026-12-29)* Open the window for a folder from **Get packs**: there's a tick
**This is a new version of "..."**, off, and a grey line about naming the author. Click the button: **New version of a pack** is empty on
the form. Tick it and click again: the pack's id is in that field, like `end-of-dragons`. A folder you made yourself has neither the tick
nor the line.

**AX3. Too big to paste.** *(new, 2026-12-29)* Get two or three big packs (Core Tyria) and put their chains' folders into one folder, or duplicate one in
itself, until the window says it's too long to paste. The button is now **Save the file and open GitHub's form**. Click it: the exports folder
and the form open, and the window names the file. Drag the file into **The pack's file**: GitHub takes it. Close the page without
submitting. Import the file: without the tick it has no notes. Delete it and the folder.

**AX4. What the library wouldn't take.** *(new, 2026-12-29)* Type a name of two letters: a red line, and the button is grey. The same with a
description over 300 characters and with 16 tags. Correct them: the button works. Then paste a long Chinese text (about 250 characters)
into **What is it for?** and one into **Tags**, and click the button: what didn't fit is named, with a button that copies it, and it pastes into its field. Last, share
a macro that whispers to a name you typed: a yellow line counts it. One whose whisper has no name yet isn't counted.

**AX6. Your stars.** *(new, 2026-12-29)* In **Get packs**, select a pack that's in your library. Move the mouse over the stars at **Your
rating**: they fill up to the mouse, and the tooltip says how many. Click the fourth: GitHub's form opens with the pack's id and `4` filled
in. Close the page without sending. The window shows four stars. Click the second: the form has `2`. Restart the game: two stars are still there.

**AX7. Ratings in the list.** *(new, 2026-12-29)* Select a pack that isn't in your library: no **Your rating**. A pack nobody has rated says
**Not rated yet** and has no star in the list. Choose **Best rated** in **Sort**: rated packs come first, the others A-Z, and it's still chosen after a
restart. If a pack has comments, click **Read comments**: GitHub shows only that pack's ratings (skip this while no pack has any).

**AX8. Looks.** *(new, 2026-12-29)* In German and at the biggest Text size, look at the **Get packs** details and the **Share to the pack
library** window, also made narrow: nothing is cut off, and the stars stay in one row. With [Pie UI](https://github.com/PieOrCake/pie_ui)'s colours (or skip it)
the texts are still easy to read.
