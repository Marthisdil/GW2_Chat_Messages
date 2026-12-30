# Walkthrough videos

The plan for the addon's videos (owner, 2026-12-27): one overview, and a short clip for each thing
a wiki page explains. They're made by `tools/doc_pictures/`, which draws the addon's real windows
without the game.

**Status (2026-12-27):** all nine wiki clips are made. The overview is finished,
and the owner uploads it after the next full release: the title, the description and the steps are in
"The upload" below.

## What they're for

- **The overview** shows a player on GitHub or Raidcore why the addon is worth installing.
- **A wiki clip** shows how to do one thing, on the page that explains it.

They must make sense without sound. They aren't a full manual: the wiki is.

## What was decided

| Question | Decision | Not chosen, and why |
|---|---|---|
| Where the overview lives | YouTube, uploaded by the owner | GitHub's video uploads: 10 MB on a free account, and not confirmed to play on a wiki page |
| Where the wiki clips live | GIFs in `docs/images/` | YouTube: a video can't be replaced, so every redo has a new address. A video file in the repository or on a release shows as a link, without a player |
| Sound | None: captions only, no voice, no music | A voice has to be made again with every change |
| A message arriving in chat | The owner records one shot in the game | Leaving it out: it's the moment that explains the addon |

My calls, open to change: English first (the captions are in the scripts, so other languages can
follow), **Advanced options** off unless a clip is about one, and made-up names only.

## The overview

About 75 seconds, 1920 x 1080, 30 frames a second.

| Seconds | On the screen | Caption |
|---|---|---|
| 4 | Title card | GW2 Chat Messages: chat macros for Guild Wars 2 |
| 8 | The library: folders opened, a search | Keep your messages in folders, and find them fast |
| 12 | A macro is made | Pick a channel for each line and type your message |
| 12 | A hotkey, the quick menu, an on-screen button | Send it with a hotkey you choose... / ...from the quick menu... / ...or with a button on the screen |
| 6 | The game shot | It's typed into chat for you |
| 11 | A chain's window, **Next** clicked | Chains: the right message at each step of an event |
| 9 | A scheduled macro's box becomes due | Scheduled macros remind you when it's time. You press send. |
| 10 | **Get packs**, a pack's preview | Get ready-made packs, and see every line before you add them |
| 7 | End card, with the name in Nexus' addon library and ArenaNet's notice | Free, for Nexus. Unofficial fan-made addon, not endorsed by ArenaNet or NCSOFT |

To make it: run the `overview-*` scripts with `tools/doc_pictures/run.ps1`, then
`tools/doc_pictures/join_overview.ps1 -GameShot <the recording>`. It writes
`build/doc_pictures/out/overview.mp4`.

It's published after the next full release, since it shows **Get packs**. The video itself stays out of
the repository. The README, the wiki's Home and the Raidcore page (`nexus-library-listing.md` and its
HTML copy) link to it with a clickable picture, `docs/images/overview-video.png` (script
`overview-video`). Whether Raidcore's page can play a video isn't
confirmed, so the plan doesn't need it to.

## The upload (when the owner posts the overview)

**When:** after the first full release with **Get packs** in it. Whoever does that release reminds the
owner (`CLAUDE.md`, "Raidcore listing").

**Before it:**

1. `overview.mp4` is in the owner's hands. It isn't in the repository. If it's lost, make it again
   ("The overview" above); that needs the owner's recording of the game shot.
2. Watch it once next to the released version. If a screen in it now misleads, make it again first.
3. Read ArenaNet's Content Terms of Use again, and check the notice in the text below against the wiki's
   Home.
4. Check that the text below is still right: the features, the links and the times.

**Settings:** category Gaming, language English, not made for children, no paid promotion. Set it to
**Unlisted** first, check the video, the links and the chapters, then make it **Public**.

**Thumbnail:** `docs/images/overview-video.png` (1280 x 720), the same picture the links use.

**Title** (YouTube's limit is 100 characters):

```text
GW2 Chat Messages: chat macros for Guild Wars 2 (free Nexus addon)
```

**Description** (paste all of it; YouTube takes no angle brackets, and there are none):

```text
Write your Guild Wars 2 chat messages once, then send them with a hotkey, a menu or a button. GW2 Chat Messages is a free addon for Nexus.

What it does:
• Keeps your messages in folders, with a search
• Sends each line to the channel you pick: say, map, party, squad, guild, whisper and more
• Sends from a hotkey you choose, the quick menu or a button on the screen
• Chains: the right message at each step of a meta event
• Scheduled macros: a box reminds you when it's time, and you press send
• Get packs: ready-made messages for meta events and world bosses. You see every line before you add them

It only sends when you press something. It never plays the game for you.

Chapters:
0:00 Your macro library
0:12 Make a macro
0:25 Ways to send it
0:44 Chains and scheduled macros
1:01 Get packs

Get it:
In the game: Nexus' addon library, "Chat Messages"
Raidcore: https://raidcore.gg/gw2/addons/chat-messages
GitHub: https://github.com/Marthisdil/GW2_Chat_Messages
You need Nexus first: https://raidcore.gg/Nexus

Learn more:
Quick start guide: https://github.com/Marthisdil/GW2_Chat_Messages/wiki/Quick-Start-Guide
Using it within ArenaNet's rules: https://github.com/Marthisdil/GW2_Chat_Messages/wiki/ArenaNet-Policies
Report a problem or share an idea: https://github.com/Marthisdil/GW2_Chat_Messages/issues

The video has no sound. The addon's windows were recorded outside the game, and the chat message was recorded in the game.

This is an unofficial, fan-made addon and video. It isn't made, approved or endorsed by ArenaNet or NCSOFT.

© ArenaNet LLC. All rights reserved. NCSOFT, ArenaNet, Guild Wars, Guild Wars 2, GW2, Heart of Thorns, Path of Fire, End of Dragons, Secrets of the Obscure, Janthir Wilds, Visions of Eternity, and all associated logos, designs, and composite marks are trademarks or registered trademarks of NCSOFT Corporation. All other trademarks are the property of their respective owners.

#GuildWars2 #GW2
```

The times are from the finished video of 2026-12-27 (75.8 seconds). YouTube wants the first chapter at 0:00
and each one at least 10 seconds long, so chains and scheduled macros share one.

**After it:** the owner sends the video's address, and the second PR adds the links (README, the wiki's
Home, `nexus-library-listing.md` and its HTML copy), each as `overview-video.png` linked to the
video. Write the address here too.

## The wiki clips

Each is a GIF named `clip-<name>.gif`, under 3 MB, with a view close enough to read the text.

**First batch**

| Clip | Wiki page | What it shows | Length |
|---|---|---|---|
| `clip-make-a-macro.gif` | Quick start guide, step 3 | **New**, **Macro**, a name, a channel, a message, **Preview** | 15 to 20 s |
| `clip-hotkey-quick-menu.gif` | Sending macros | A hotkey set, then the same macro found in the quick menu window | 20 s |
| `clip-run-a-chain.gif` | Chained macros | The step read, **Next** to the last step, **Start over** | 20 to 25 s |

**After it**

| Clip | Wiki page | What it shows | Length |
|---|---|---|---|
| `clip-scheduled-macro.gif` | Scheduled macros | One made for a set time, **Open box**, the box when it's time | 26 s |
| `clip-get-packs.gif` | Get packs | A pack found, read in the preview, added, **Show in library** | 23 s |
| `clip-share-codes.gif` | Share codes | A macro copied as a code, a friend's code pasted, read in the preview and added | 25 s |
| `clip-organise.gif` | The macro library | A folder made, a macro dragged into it, a colour, the search | 22 s |
| `clip-filters.gif` | Filters | A macro and a folder limited to WvW, **Only active in** ticked | 19 s |
| `clip-restore.gif` | Backups and restore | A deleted macro back from the trash bin, then a backup restored | 28 s |

These nine cover what the addon does now. New features can need more: see below.

## When a feature needs a clip

Asked for every new or clearly changed feature (`CLAUDE.md`, "Say whether a feature needs a clip"). A clip is worth it when
a picture and a few words can't show it well:

- it takes three or more steps in a set order, or in more than one window;
- or the movement is the point: dragging, a countdown, a box that appears;
- and it's something many players will do, not a rare setting.

A picture is enough for one window, one setting, or a new button in a window that's already shown. If
the page has a clip of the same task, make that one again instead of adding a second: one clip for
each task, and at most two on a page.

**To make one:**

1. Suggest it to the owner: the name, the wiki page, what it shows, the length (15 to 30 seconds).
2. Write `tools/doc_pictures/scripts/clip-<name>.txt`. Start from the clip that's most like it; the commands
   are in that folder's `README.md`.
3. Run it, and watch the whole clip: every caption can be read in time, the text is large enough, and
   there are only made-up names. Keep it under 3 MB (a closer view and fewer moving parts help).
4. Show it to the owner.
5. Put it in `docs/images/`, link it on its wiki page with a description, and add its row to the table
   above and to "Clips" in `docs/screenshots.md`.

**Suggested clips** (not made yet; a row goes once the clip is made or the owner says no):

| Clip | Wiki page | What it shows | Length | Suggested |
|---|---|---|---|---|
| `clip-share-pack.gif` | Share a pack | Right-click a chain > **Export** > **Share to the pack library...**, the texts typed in, the button, and the steps that are left. Several steps in two windows, and most players have never used GitHub. The browser itself can't be shown | 20 to 25 s | 2026-12-29 |
| `clip-schedule-chain.gif` | Schedule chains | A schedule chain's box: **Start**, a message that's due, the change to the second stage, and **Go to stage**. Several steps, and the countdown is the point. The sends themselves can't be shown | 25 to 30 s | 2026-12-29 |

## What's never faked

The tool can't show the game's chat, the map, Nexus' own windows or a send that worked. A clip stops
before the send, and its caption says what happens next.

**The game shot (the owner records it):**

1. Go somewhere quiet, with no other player's name or chat in view.
2. Clear the chat window or use an empty chat tab, and make the chat box large enough to read.
3. Have a macro with a made-up line for **Say** and a hotkey.
4. Record at 1920 x 1080 or more, 30 frames a second or more, without game sound.
5. Wait 2 seconds, press the hotkey, then wait 3 seconds with the message in view.

It's cropped to the chat box and the character's name is blurred. The recording itself is never
committed.

## ArenaNet's terms

From the [Content Terms of Use](https://www.arena.net/en/legal/content-terms-of-use) (last updated
2025-10-28, read 2026-12-27): fan videos must be non-commercial (YouTube's own advertising programme
is allowed), clearly unofficial, and carry ArenaNet's notice. They may not promote add-ons that break
the User Agreement, so a clip never shows a use that the wiki's ArenaNet's policies page advises
against. The notice goes on the end card and in the video's description, copied from the wiki's
Home. Read the terms again before each upload.

## Keeping them current

- Each clip has a script in `tools/doc_pictures/scripts/`, which stops when a text it needs has
  changed.
- `docs/screenshots.md` gets a **Clips** section: each clip, its script, the screens it shows and the
  pages that use it.
- A PR that changes a screen makes its GIFs again, like the pictures. The name stays the same, so
  the links do too.
- A new feature that needs a clip of its own: "When a feature needs a clip" above.
- Before every full release, the media check (`CLAUDE.md`) looks for missing pictures and clips.
- The overview is only made again when it would mislead someone. That means a new upload, and new
  links in the README, the wiki and on Raidcore.

## Additions to the picture tool

- **A closer view:** zoom in on a part of the screen during a clip, and back out.
- **Cards:** a title and an end card.
- **GIFs:** `record` with a name ending in `.gif`.
- **Scenes:** the overview is joined from short clips, one of them the game shot. Until that's there,
  a plain card marks its place, and a video with that card is never published.

## Order of work

1. The owner checks this plan.
2. The tool's additions.
3. The three GIFs, each shown to the owner before it's linked anywhere.
4. A PR with the tool, the GIFs, their wiki links and the **Clips** section.
5. The overview, finished with the game shot, and shown to the owner.
6. After the release: the owner uploads it ("The upload"). A second PR adds its links.
