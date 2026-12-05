# Frame rate

Nexus addons are drawn inside the game's own frame, so any time an addon spends drawing is time
the game waits. This addon is built so that loading it costs no frames you can notice: with the
library closed or open, while a macro is being sent, and with a big library. This page explains
how, and how that's checked.

> **Early development:** the rules below are in the code, but the in-game measurements haven't
> been made yet. Their results will be added to this page.

## What the addon does in each frame

Every frame, the addon:

- checks whether a macro being sent has finished, and whether one of its keys or hotkeys was
  pressed;
- works out where you are (map and game mode, from the game's MumbleLink data, with no file or
  network use);
- picks up results from the background: a save that finished, a backup, the map list;
- checks a couple of [text file links](Advanced-Options) (a round each second; a file is only
  read when it changed);
- draws its open windows. With the library closed and the quick menu shut, that's nothing.

## The rules it follows

- **No disk or network in a frame.** Saving your macros, settings and backups is handed to a
  background thread of its own (the "writer"), so a slow disk or Dropbox never holds up a frame.
  Reads that can wait go there too. The GW2 API (map names) is only used on its own thread.
  The only file work left in a frame is what you click (import, export, restore), which you'd
  wait for anyway, and reading a linked text file that changed.
- **No waiting on the background.** When the frame needs a result from a background thread, it
  only takes a quick look: the background never holds the frame up while it reads or writes a
  file or waits for the network.
- **Nothing walks the whole library every frame.** The tree's rows, the search results and the
  quick menu's list of what's active here are worked out once and kept. They're only worked out
  again when the library, your map or mode, the language or the search text changes (and at most
  twice a second).
- **Only the rows you can see are drawn.** In the library's tree, a row scrolled out of view only
  keeps its place, so a library of a thousand macros costs about the same as one screenful.
- **Bigger jobs are spread out.** Work that grows with the library, like checking many linked
  text files, does a few items per frame. Saving copies the library a slice per frame; turning
  that copy into the file happens in the background.
- **Searching doesn't start from scratch.** The text a search looks in is kept for each folder
  and macro, and only worked out again for one you changed, so typing in a search box costs
  about the same with a thousand macros as with a few.
- **No needless copies.** Lists are reused from frame to frame where that's easy.

Every change to the addon's code is checked against these rules: the pull request says what the
change adds to a frame, and the code review looks for disk, network or waiting in a frame and for
loops over the library without a kept result.

## How it's measured: the frame recorder

To measure the addon in game instead of guessing, the developer builds have a **frame
recorder**. It's only in builds made on the developer's own PC: **no published release has it**
(not regular releases, betas or Dev pre-releases). Every build GitHub makes is checked for it
before it's published.

While it records, for every frame it notes:

- how long the game's whole frame took, and how long the addon took within it;
- the addon's parts: the languages, the checks above, the library window, the quick menu, the
  other windows, saving, and the options page;
- the slowest pass through the addon's hotkey reader each second (it reads your key presses, so
  it must never slow them down);
- what you were doing: in game or not, the map, whether the library or the quick menu was open,
  whether a macro was being sent, and how many macros there were.

Each second becomes one line of a file (the frames, the average, the slowest and the 99th
percentile, frames where the addon took over 2 ms). Slow frames are written out on their own,
with their parts, and so are events such as opening the library, sending a macro, a map change
or a save. The lines are written by the background thread once a second, so the recorder
doesn't slow the frames it measures. It stops by itself after the chosen time.

### The sample library

A real library can be small, so the recorder offers to add a **sample library** first: 1,046
made-up macros in 163 folders, six levels deep, with long lines, placeholders, notes, filters
and a few hotkeys. Its lines only go to party, squad (without the broadcast) or a whisper to a
name no character can have, so a test send never reaches public chat. It's added before the
recording starts and saved first, so the save isn't in the numbers. It's an ordinary folder
after that, and is deleted when the test is done.

### The method

The test runs for 10 minutes with the sample library, and a **Mark** is put in the file before
each step:

1. two minutes of normal play with everything closed (the cost of just having the addon loaded);
2. the library open: clicking through folders and macros, typing in the search box and
   clearing it, then a minute of play with it left open;
3. the quick menu opened a few times (by its key and from the Nexus bar), and searched once;
4. five macros sent: from the library, from the quick menu and by a hotkey, one of them long;
5. a macro changed, so it's saved, and the options page opened for a moment;
6. everything closed, and play until the recording stops.

The sample library is five to ten times a big real one, so if it passes, a real library does.
A script then sums the file up: the game's and the addon's average and slowest frame, the
addon's share of the frame, how many frames it took over 2 ms, each part's average, the same
numbers for each step, and the slowest frames with what happened around them.

It passes when:

- the addon's average stays under 1% of the frame;
- no frame has the addon over 2 ms (a slow frame whose parts don't add up to it is the computer
  pausing the game, not the addon);
- the hotkey reader never takes over 1 ms;
- no step is much slower than plain play: not with the library open, and not while sending.

## Results

*To come:* the numbers from the first full recording (in-game check X6) will be added here,
with the sample library against a small one: what the addon costs per frame with the library
closed, open and while sending, its 99th percentile, and the slowest frames.
