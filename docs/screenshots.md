# Screenshots

The screenshots the README and the wiki pages need. Each one has a placeholder in those pages,
marked with `<!-- screenshot: file-name.png -->` and a line "Screenshot to come".

## Where to put them

Save each screenshot as a PNG with exactly the file name below, in:

```
C:\Dropbox\~ Github\GW2_Chat_Messages\docs\images\
```

At each build, Claude checks that folder. Each new file replaces its placeholders with the
image, and its row is marked **Captured** and moves from the list to [Done](#done) at the bottom.
Nothing in the folder is overwritten. So the list only shows pictures still to take, and
[Retakes](#retakes) the ones to redo.

The list is kept up to date with every change, in the order described in
[How this list is ordered](#how-this-list-is-ordered-keep-it-this-way).

## Tips

- **Crop to the addon's window** (or the menu or dialog), with a little of the game around it.
  Win+Shift+S (Snipping Tool) works well with the game in windowed or borderless mode.
- **Hide names:** blur or crop out character names, account names and guild tags you don't want
  shown, especially in chat screenshots.
- Use made-up example macros (like the ones suggested below), not private ones.
- **Advanced options** (options page, Advanced tab) is off on a new install, and most pictures
  are taken that way. A row that needs it ticked says so.
- Keep the game's default UI size, the Nexus default font, the addon's **Text size** on Nexus font,
  the size it starts with (except for `text-size.png`) and its **Language** on English (except for `library-german.png`),
  so the pictures match what most players see.
- Take a whole group in one sitting: its first line says what to set up.
- PNG, ideally under 1 MB each.

## The screenshot mode (quicker set-ups)

A build made on your own PC can set most groups up for you (`docs/design.md`, "Screenshot mode"):

1. Tick **Advanced options**, open **Screenshots needed** (options page, Advanced tab) and click
   **Use the demo library**. Then reload the addon in Nexus: it now uses a made-up library and
   settings in its `demo` folder. Your own library and settings aren't touched.
2. In that window (it opens by itself), open a group and click **Set up this group**. It puts a
   fresh demo library in and sets the settings, the **Advanced options** box and the windows. The
   line under the button says what's left to do by hand. Groups 5 and 10 are all by hand.
3. When you're done, click **Back to my own library** and reload the addon. Your library, settings
   and window places are as before.

In the demo library the hotkeys send for real, so be alone or in a squad of your own. With the mode
on, group 1 needs no fresh addon folder.

## Pictures without the game

`tools/doc_pictures/run.ps1` takes pictures of the addon's own windows without the game, from a
script for each (`tools/doc_pictures/README.md`; owner, 2026-12-26: the trial's look is fine, so the
rest is made this way, one group at a time; groups 1, 2, 7 and 9 are
done, groups 3 and 4 but for the two that need a send that worked, the error and report windows and the waiting box of group 5, and groups 6 and 8 but for the four
that need the game or Nexus itself). Our page in Nexus' options is shown without Nexus around it. The results land in
`build\doc_pictures\out\`: compare them with their rows below before copying them to
`docs\images\`. When a screen changes, run its script again instead of taking the picture by hand.
The game's chat and Nexus' own windows can't be taken this way, and are never made up.

## What you take in the game

Only these need you. Everything else marked **Needed** below is made with the picture tool or in a browser
(owner, 2026-12-27), so skip it. This list is kept in step with the rows: a picture you've taken leaves it.

| Sitting | Pictures |
|---|---|
| 3. The macro editor | `send-status.png` |
| 4. Advanced options on | `hotkey-cooldown.png` |
| 5. Sending in game | `chat-result.png` (retake), `send-alert.png`, `send-log.png`, `send-log-scheduled.png` |
| 6. The quick menu | `chain-keybinds.png` |
| 7. Import and export | `pack-share-form.png` (in your browser, at check AX2) |
| 8. The options page in Nexus | `tooltip-cursor.png`, `nexus-game-keybinds.png`, `uninstall-nexus.png` |
| 10. Pie UI's colours | `pie-ui-theme.png` |

## How this list is ordered (keep it this way)

Owner, 2026-11-27. The pictures are grouped by the part of the addon they show and the setup they
need, so one sitting covers a whole group. The groups are in the order to take them (each
builds on the setup of the ones before), and the rows in each group in the order the screens
come up. With every change:

- **A new picture** goes into the group of its screen, placed where its screen comes up; when
  none fits, a new group goes where its setup fits the order.
- **The `#` is the picture's id:** it's never reused or renumbered, and a new picture takes the
  next one (the last given is 186; 150 to 159, 178 and 179 were never given).
- **A row whose screen changed** gets a new description, and goes back to **Needed** (moving
  from [Done](#done) to its group) if its picture is out of date.
- Each group says what to set up first; keep that line current when a row is added or moved.
- **A picture only the game can show** is also added to [What you take in the game](#what-you-take-in-the-game).

## The list

### 1. First run and updates

Nothing left to take: the picture tool made the last two (2026-12-27).

| # | File name | What to capture | Used in | Status |
|---|---|---|---|---|

### 2. The library window

Nothing left to take: the picture tool made the last four (2026-12-27). For a retake by hand:

Your own library, with a few folders (e.g. *Raids › Wing 3*, *WvW*, *Guild*, a folder with a filter) and the examples. **Advanced options** off. For `folder-colours.png` give three folders a colour (and set them back afterwards if you like). For `channel-tags.png` tick **Show each macro's channels after its name** (gear > Library), and untick it afterwards: the other pictures are taken without it. For the chains pictures (`chains-tree.png` to `chain-macro-editor.png`, 2026-12-16): under **Chains**, a folder `Meta trains` holding a chain `Meta formups` with three or four macros (party or squad lines, one with a filter) and a second chain `Instructions`, plus a library macro with a hotkey and **Favourite** ticked to move in. For the scheduled macros' pictures (`scheduled-tree.png` to `scheduled-move-popup.png`, 2026-12-24): under **Scheduled**, a folder `Guild evenings` with `Guild rally` (Mon and Thu, 7:30 pm to 10:00 pm, every 15 minutes, 10 times) and one at a set time, and `Squad advert` (every 15 minutes) beside it. Make a backup first: the released version opens a library with scheduled macros read-only. For the chain pictures added 2026-12-16 (`chain-new-name.png`, `chain-details.png`, `chain-example.png`): a chain with four macros whose second is the current step, and the starter library's example chain (a fresh install or **Add the example macros**). Take `text-size.png` last, then set the text size back to Nexus font.

| # | File name | What to capture | Used in | Status |
|---|---|---|---|---|

### 3. The macro editor

What's left needs the game: one macro selected, with 3-4 lines that nobody minds being sent (say lines, or party while alone). **Advanced options** off.

| # | File name | What to capture | Used in | Status |
|---|---|---|---|---|
| 9 | `send-status.png` | The editor after **Send now**, with the status line ("Sent 3 lines." or "Sending line 2 of 3...") under the header with the **Send now** and **Preview** buttons, in normal text (not yellow, 2026-11-30). A successful send: errors now show in the error window instead. | Sending macros | Needed |

### 4. The macro editor with Advanced options on

What's left needs the game: tick **Advanced options** (options page, Advanced tab), and give a macro that nobody minds being sent a hotkey and a cooldown.

| # | File name | What to capture | Used in | Status |
|---|---|---|---|---|
| 30 | `hotkey-cooldown.png` | With **Advanced options** ticked (options page, Advanced tab): the macro editor's **Advanced** section open with the **Cooldown:** row showing a value (e.g. 10 seconds) and the yellow "(N s left)" just after a hotkey send, and the **Hotkey and favourite** header above showing the hotkey. | Sending macros | Needed |

### 5. Sending in game

Chat visible, in a party or squad if you can (so every line shows), and the library closed for `send-alert.png`. For `send-log.png`, send a few macros first (Send now, a hotkey, the quick menu), one refused or stopped, one held while typing in chat, and a hotkey pressed twice quickly.

| # | File name | What to capture | Used in | Status |
|---|---|---|---|---|
| 2 | `chat-result.png` | The game's chat box right after sending a multi-line macro, showing two or three lines in different channels (e.g. squad, party, map). | README | Captured (2026-11-25), retake |
| 15 | `send-alert.png` | A Nexus alert on screen from a hotkey that couldn't send, with the error window it also opens. Easiest: in-game check N6, whose alert is on three lines: a hotkey for a macro with a `★`, pressed with the library closed and a picture on your clipboard. | Safety and troubleshooting | Needed |
| 57 | `send-log.png` | The **Send log** window after a few sends: rows newest first with the time, macro, **Send now** / **Hotkey** (its key in grey) / **Quick menu**, the channels, and the results: two or three **Sent** (green), one **Refused** or **Failed** (yellow or red, with its reason, e.g. Escape pressed while sending), and one **Ignored x2** (grey, a hotkey pressed twice quickly), and one **Sent** with "(Waited N s for chat.)" (a macro held while typing). The library's toolbar with its **Send log** button behind it, if it fits. | Sending macros | Needed |
| 112 | `send-log-scheduled.png` | With **Advanced options** off (the same with it on): the **Send log** after a few turns of a scheduled macro set to every 1 minute: **Scheduled box, Start** and **Scheduled box** (green, Sent), one **Skipped** (grey), one **Missed x2** (yellow) and one **Cancelled** (grey). Crop to the window. | Scheduled macros | Needed |

### 6. The quick menu

What's left needs Nexus: keys set for this addon in Nexus > Options > Keybinds for `chain-keybinds.png`.

| # | File name | What to capture | Used in | Status |
|---|---|---|---|---|
| 93 | `chain-keybinds.png` | Nexus > Options > Keybinds, this addon's whole list: the library, the settings, the quick menu, **Show/hide on-screen buttons**, **Chained macros: previous step** and **Chained macros: next step**, with keys set for the quick menu and the chain steps (added 2026-12-17; the whole list since 2026-12-27, so other pages can use it). Crop to the addon's keybinds. | Chained macros | Needed |

### 7. Import and export

Left to take: `pack-share-form.png`, in your browser. The picture tool and a browser made the others. Share codes are pasted from the tool's own clipboard, never the PC's. The tool reads the pack library's list from a file, so no picture counts as a download.

| # | File name | What to capture | Used in | Status |
|---|---|---|---|---|
| 163 | `pack-share-form.png` | **In your browser, signed in to GitHub.** After the window's button: GitHub's form with the name, the description and the tags filled in and the code pasted into **Share code**. Crop out your account's picture and name. Close the page without submitting. | Share a pack | Needed |

### 8. The options page in Nexus

What's left needs the game or Nexus itself: the game's own mouse cursor for `tooltip-cursor.png`, Nexus' Game Keybinds page for `nexus-game-keybinds.png`, and its Addons page for `uninstall-nexus.png`.

| # | File name | What to capture | Used in | Status |
|---|---|---|---|---|
| 66 | `tooltip-cursor.png` | With **Advanced options** off, the game's **Interface Size** on **Larger** and its mouse contrast on **Low** (as most players don't have it: set them back afterwards): the **Chat Messages settings** window, **Look and language** tab, with the mouse over the **(?)** after **Use Pie UI's colours in this addon's windows**, its tooltip open beside or below the big cursor with none of its text under it. | The macro library | Needed |
| 5 | `nexus-game-keybinds.png` | Nexus > Options > Game Keybinds, showing the **Chat** (and **Squad Broadcast**) keys set. | Installation | Needed |
| 146 | `uninstall-nexus.png` | **In the game.** Nexus' **Addons** page with **Chat Messages** and its **Uninstall** in view (don't confirm it). Crop out the names of other addons if you like. | Uninstalling | Needed |

### 9. Another language

Nothing left to take: the picture tool made it (2026-12-27), with the examples added again in German and the maps' German names (`tools/doc_pictures/files/maps-de.json`).

| # | File name | What to capture | Used in | Status |
|---|---|---|---|---|

### 10. Pie UI's colours

[Pie UI](https://github.com/PieOrCake/pie_ui) installed, with a theme picked in it (a colourful one shows the difference best), and **Use Pie UI's colours in this addon's windows** ticked (gear > Look and language). **Advanced options** off. Untick it afterwards if you don't want it.

| # | File name | What to capture | Used in | Status |
|---|---|---|---|---|
| 63 | `pie-ui-theme.png` | The library window (a few folders, one with a colour, and a macro selected) in Pie UI's colours, and the **Chat Messages settings** window beside it on the **Look and language** tab, showing *Text size* and the *Colours* section with the box ticked. A bit of Pie UI's own HUD in view helps show that they match. | The macro library | Needed |

## Retakes

Captured pictures that work but could be better. Save the new picture in `docs\images\` under
the same name, replacing the old one (the README and wiki already point to it). Its row in the
list above says "Captured, retake" until then; once the new picture is in, its row here goes and
its row in the list moves to Done.

| Image | What to change | Noted |
|---|---|---|
| `chat-result.png` | The middle line is the game's red "No one hears you." because nobody was near for the **Say** line. Retake with someone nearby, or with a macro whose lines go to Party and Squad, so every line shows as sent. | 2026-11-25 |

## Clips

Short moving pictures (GIF) on the wiki pages, made by the picture tool; `docs/videos.md` has the plan
behind them, and says when a new feature needs one ("When a feature needs a clip"). A PR that changes a
screen a clip shows runs its script again and replaces the file in `docs/images/` under the same name.

| Clip | Script | What it shows | Used in |
|---|---|---|---|
| `clip-make-a-macro.gif` | `clip-make-a-macro.txt` | The library window, the **New** menu, the name pop-up, the macro editor and its preview | Quick start guide |
| `clip-hotkey-quick-menu.gif` | `clip-hotkey-quick-menu.txt` | The editor's **Hotkey and favourite** section, the quick menu window and its search | Sending macros |
| `clip-run-a-chain.gif` | `clip-run-a-chain.txt` | A chain's window from its first step to its last, and its tooltips | Chained macros |
| `clip-scheduled-macro.gif` | `clip-scheduled-macro.txt` | The **New** menu, the name pop-up, the **Schedule** section with **At a set time**, a scheduled macro's box waiting and due, and its tooltip | Scheduled macros |
| `clip-schedule-chain.gif` | `clip-schedule-chain.txt` | A schedule chain's box ready, waiting and due, its tooltip, and its right-click menu with **Go to stage** and a stage's message | Schedule chains |
| `clip-get-packs.gif` | `clip-get-packs.txt` | The toolbar's **Get packs** button, the Get packs window with a search and a pack, before and after it's added, its import preview, and the pack's folder in the library | Get packs |
| `clip-share-codes.gif` | `clip-share-codes.txt` | A macro's right-click menu with **Export**, the message after **Copy share code**, the **Import and export** menu, the Import window with a pasted code's preview, and **Undo import** | Share codes |
| `clip-share-pack.gif` | `clip-share-pack.txt` | A chain's right-click menu with **Export**, the **Share to the pack library** window filled in, its button's tooltip, and the steps it lists after the click | Share a pack |
| `clip-organise.gif` | `clip-organise.txt` | The **New** menu, the New folder name box, a macro dragged onto a folder, a folder's details with its **Colour** row, and the search with its matches | The macro library |
| `clip-filters.gif` | `clip-filters.txt` | A macro's and a folder's **Where it's active** with the game modes, faded items and a folder's `[WvW]` in the tree, and the tree with **Only active in** ticked | Filters |
| `clip-restore.gif` | `clip-restore.txt` | A macro's right-click menu with **Delete**, the trash bin open with an item selected, the settings' **Backups** and **Restore** tabs, the question before a restore, and the library after it with **Undo restore** | Backups and restore |
| `clip-button-boxes.gif` | `clip-button-boxes.txt` | A button box with two squares; an on-screen button and a chain's window dragged in by their grips, a square dragged to the front, and the chain's window opened from its square | Button boxes |

## Done

Pictures that are in the docs and need nothing more. If a later change makes one out of date,
its row goes back to **Needed** in the list above.

| # | File name | What to capture | Used in | Status |
|---|---|---|---|---|
| 4 | `nexus-quick-access.png` | The Nexus Quick Access bar with the chat bubble icon (the quick bubble, since 2026-11-25), mouse over it so the tooltip shows. A small crop is fine. | Installation, Quick start guide | Captured (2026-11-25) |
| 94 | `quick-start-macro.png` | With **Advanced options** off: a new macro in a folder of your own in the editor (made with **New** > **Macro**, name `Greeting`) with one line typed ("Hello everyone!"), its channel dropdown open on the line, the **Ω** button, and **Send now** and **Preview** in the header. Crop to the editor's top. (Added 2026-12-17, for the Quick start guide.) | Quick start guide | Captured (2026-12-27) |
| 95 | `quick-start-favourite-button.png` | With **Advanced options** off: a macro's **Hotkey and favourite** section open with a hotkey set, **Favourite**, **Pin to Favourites** and **Show a button on the screen** ticked. Crop to the section. (Added 2026-12-17, for the Quick start guide.) | Quick start guide | Captured (2026-12-22) |
| 45 | `tour-step.png` | The tour on step 4 ("Send now and Preview"): the first run's library, a macro selected, its header outlined in yellow, and the step's box beside it, with the same yellow border and a solid background, showing "Step 4 of 8", **Back**, **Next** and **Skip the tour**. | The macro library | Captured (2026-12-27) |
| 46 | `whats-new.png` | **What's new in Chat Messages** after an update: a version's title, headings and bullets, the scrollbar, **Show what's new after each update** ticked and **Close**. | Installation | Captured (2026-12-24) |
| 1 | `library-window.png` | The whole library window: the Examples folder expanded with **Two channels** selected, so the editor shows on the right (the name with **Send now** / **Preview** / **...**, the grey line in sentences ("In Examples > Basics. Active everywhere."), **Lines (2)**, then the open **Where it's active** and **Hotkey and favourite** sections; with **Advanced options** off). The toolbar with **Get packs** (new, 2026-12-28), **Import and export**, **Send log** and the gear, the empty **Search (Ctrl+F)** box, the unticked **Only active in ...** checkbox and the tree's grab handles show. The toolbar has one **New** button (with a small down arrow) in place of **New folder** and **New macro** (2026-12-16): retake it. The tree is sorted A-Z by default now and the toolbar's **Sort A-Z** is hidden (2026-12-17): retake it with the library as it comes, folders first and then macros in A-Z order, and no **Sort A-Z** button. | README, wiki Home, The macro library | Captured (2026-12-26) |
| 77 | `new-menu.png` | With **Advanced options** off (the same with it on): the toolbar's **New** menu open (**Macro**, **Folder**, **Button**, **Chained macro**, now switched on, 2026-12-16, **Button box...**, new 2026-12-31, **Scheduled macro**, new 2026-12-24, and **Schedule chain**, new 2026-12-29), the mouse over **Chained macro** so its tooltip ("A new chain: macros sent one at a time, in order, from one button...") shows. Crop to the library window's top. | The macro library | Captured (2026-12-31) |
| 38 | `new-folder-modes.png` | The **New folder** name box with a name typed and **Active in:** PvE / WvW / PvP below it (WvW only ticked), and the "Maps: in the folder's details" line. Crop to the pop-up itself. | The macro library | Captured (2026-12-26) |
| 32 | `examples-replace.png` | The "Replace the examples?" prompt in the library after **Add the example macros** on the options page, with the trash bin on: the folder's current name, the yellow count of folders and macros that go to the trash bin, "can't be merged", and **Replace** / **Cancel**. Crop to the pop-up itself. | The macro library | Captured (2026-12-26) |
| 88 | `chain-new-name.png` | With **Advanced options** off: after **New** > **Chained macro**, the name pop-up "New chain name:" with its suggestion "New chain" typed over as `Example: Battle in Tarir`, and its confirm and cancel buttons. Crop to the pop-up and a little of the library. | Chained macros | Captured (2026-12-26) |
| 6 | `tree-context-menu.png` | Right-click menu on a folder in the library tree (shows **Move up** / **Move down**, **Move to...**, **Show a button on the screen** (new, 2026-12-28), **Make a chain from this folder**, Export, Import into this folder, Sort...). The menu has new items (2026-11-30, and **Make a chain from this folder** 2026-12-16). While the library is sorted A-Z (the default, 2026-12-17) **Move up** / **Move down** are greyed and **Sort contents A-Z** isn't in the menu: take it with **Arrange the library by hand** ticked, so it shows **Sort contents A-Z**. | The macro library | Captured (2026-12-26) |
| 50 | `move-to.png` | Right-click a macro inside a folder > **Move to...**: the **Move to...** window (its first line names the macro) with **Top level** and the folders indented as a tree, one folder picked (highlighted), the folder it's in now greyed out (hover it so the tooltip "It's in this folder now." shows), and **Move** / **Cancel** at the bottom. | The macro library | Captured (2026-12-28) |
| 52 | `import-export-menu.png` | The toolbar's **Import and export** menu open (**Get packs...**, **Import...**, **Export all**, **Export some...**, **Exports folder**), the mouse over one so its tooltip shows, with the toolbar's groups visible behind it (**Get packs** beside the menu's button, new 2026-12-28; since 2026-12-02 the last group is **Send log** and the gear). | Import and export | Captured (2026-12-26) |
| 68 | `help-menu.png` | The toolbar's **?** (Help) menu open, just before the gear: **Report a problem**, **Suggest a feature**, **FAQ**, **Wiki**, **Discord Post**, the mouse over **Report a problem** so its tooltip shows (it opens a form here in the game, since 2026-12-23). With **Advanced options** off. Crop to the library window's top. | The macro library | Captured (2026-12-26) |
| 103 | `suggest-feature.png` | With **Advanced options** off: the **Suggest a feature** form (**?** > **Suggest a feature**) with a short title, idea and reason typed in, and **Open it on GitHub**, **Copy it all** and **Close** at the bottom. | Reporting a problem | Captured (2026-12-26) |
| 58 | `channel-tags.png` | With **Show each macro's channels after its name** ticked (gear > Library tab): the library tree with four or five macros showing their channels in grey after the name, e.g. `[Squad broadcast]`, `[Party + Say]`, `[Map]`, `[W: Name]` (blur the name, or use a made-up one), one with a hotkey and one favourite (`*`) so the order shows. Crop to the tree. | The macro library | Captured (2026-12-26) |
| 53 | `tree-preview.png` | The mouse resting on a macro in the library tree (one with two channels and a short note, e.g. **Two channels**): its preview tooltip with the note in grey and each line with its channel. Crop to the tree and the tooltip. | The macro library | Captured (2026-12-26) |
| 17 | `text-size.png` | The library window at the biggest text size, with the Settings window's **Text size** dropdown (gear > Look and language tab) open in front of it. The dropdown left the toolbar (2026-11-30). | The macro library | Captured (2026-12-26) |
| 62 | `folder-colours.png` | The library with three or four top-level folders in different colours (e.g. *Raids* red, *WvW* green, *Guild* blue, one left on the default pale yellow) and one of them selected: its details show the **Colour:** row with **Default** and the eight squares, the chosen one framed, under **Favourite**. Crop to the library window. | The macro library | Captured (2026-12-26) |
| 54 | `tree-grab-handles.png` | With **Arrange the library by hand** ticked (gear > Library tab; the library is sorted A-Z by default since 2026-12-17, so out of date until retaken that way): dragging a macro by its grab handle (the dotted column at the tree's left edge): the drop line between two rows, or a folder framed for "into", and the drag tooltip showing the macro's name and "Above ..." / "Into ...". Crop to the tree. | The macro library | Captured (2026-12-26) |
| 96 | `tree-grab-sorted.png` | With the library sorted A-Z (**Arrange the library by hand** unticked, the default) and **Advanced options** off (the same with it on): the mouse resting on a row's faded grab handle, with its tooltip (drag the row onto a folder; where the setting is). A few folders and macros in A-Z order show around it. Crop to the tree. | The macro library | Captured (2026-12-26) |
| 97 | `sort-az-ask.png` | With **Arrange the library by hand** ticked and **Advanced options** off (the same with it on): the **Sort A-Z?** window in front of the library, after clicking the toolbar's **Sort A-Z**: the text ("You have chosen to arrange the library by hand. ...") with **Confirm** and **Cancel**. | The macro library | Captured (2026-12-26) |
| 37 | `folder-filters.png` | The library with two or three folders that have filters, showing their tags (`Roaming  [WvW]`, `LA  [1 map]`), one of them dimmed because it isn't active here, and that folder selected: its details show **Where it's active** open with WvW ticked, a map listed, and "Not active here". | Filters | Captured (2026-12-26) |
| 20 | `search.png` | The library tree while searching: a word typed in the **Search** box (e.g. `stack`), the "Found: ..." line, an opened folder path with a highlighted match, and one macro marked "(found in its lines)". Crop to the tree pane. | The macro library | Captured (2026-12-26) |
| 19 | `trash-bin.png` | The library with the **Trash bin (F/M)** opened at the bottom of the tree (two or three items, one a folder), one item selected so the details pane shows **Restore** / **Delete permanently...**. | The macro library | Captured (2026-12-26) |
| 79 | `chains-tree.png` | With **Advanced options** off (the same with it on): the library tree with **Chains (3)** open (the example chain is the third) just above **Scheduled** and the **Trash bin**: the folder `Meta trains` with the chain `Meta formups  (chain, 4)` open (its macros in order) and `Instructions  (chain, 3)` closed; `Meta formups` selected, so the details pane shows "Chain with 4 macro(s), sent in this order:" with the numbered list (the current one marked "(current step)", and the tree row of that macro ending with "(current step)" too; changed 2026-12-16), the colour row, **Where it's active**, **Note: none** (new 2026-12-22) and **New macro inside**. Crop to the library window. | Chained macros, The macro library | Captured (2026-12-26) |
| 87 | `chain-details.png` | With **Advanced options** off: a chain selected (the one with 4 macros, its second macro the current step): its details with the numbered list ("(current step)" after the second), **Start over** with the grey "Step 2/4" beside it, the **Show a button on the screen** box ticked with the mouse over it so its tooltip shows, the colour row, **Where it's active** and the **Note** section folded shut (new 2026-12-22). Crop to the details pane. | Chained macros | Captured (2026-12-26) |
| 99 | `chain-note.png` | With **Advanced options** off (the same with it on): a chain selected, its **Note** section open under **Where it's active**: the grey "What the chain is for..." text and a two-line note in the box (e.g. "Starts at 01:00, 03:00, 05:00 UTC" / "Bring a commander tag"), **New macro inside** under it (added 2026-12-22). Crop to the details pane. | Chained macros | Captured (2026-12-26) |
| 80 | `chain-move-popup.png` | With **Advanced options** off: a macro with a hotkey, **Favourite** ticked and an on-screen button dragged onto `Meta formups`: the **Move it into the chain?** pop-up listing what it loses (its hotkey, its favourite mark, its on-screen button, "Moving it out of the chain later doesn't bring these back."), the grey line about **Copy to chain...**, and **Move** / **Cancel**. | Chained macros | Captured (2026-12-26) |
| 82 | `chain-macro-editor.png` | With **Advanced options** off: a macro inside `Meta formups` selected: the header ("In Chains > Meta trains > Meta formups."), its lines, **Where it's active**, the grey line "In a chain: no hotkey, cooldown, favourite or on-screen button...", and no **Hotkey and favourite** section and no **Send one line at random** box (since 2026-12-22). Since 2026-12-16 the header also has **Make this the current step** beside **Send now** and **Preview** (the mouse over it so its tooltip "The chain's on-screen button and the quick menu send this macro next. Nothing is sent now." shows). | Chained macros | Captured (2026-12-26) |
| 89 | `chain-example.png` | With **Advanced options** off: the starter library's **Example: Battle in Tarir** at the top of **Chains**, open with its six macros (Formup to Thanks) and the chain selected: its details with the numbered list, **Where it's active** open with **Auric Basin** in the map list. Crop to the library window. | Chained macros | Captured (2026-12-26) |
| 105 | `scheduled-tree.png` | With **Advanced options** off (the same with it on): the library tree with **Scheduled (4)** open between **Chains** and the **Trash bin**: **Schedule Chains (1)**, the folder `Guild evenings` with `Guild rally` and `Missions tonight`, and `Squad advert`, each row ending with its schedule in grey ("7:30 pm to 10:00 pm, every 15 min"); the **Scheduled** node selected, so the details pane says what scheduled macros are, with **New scheduled macro** and **New folder**. Crop to the library window. | Scheduled macros, The macro library | Captured (2026-12-26) |
| 106 | `scheduled-section.png` | With **Advanced options** off (the same with it on): `Guild rally` selected: its editor with the **Schedule** section first and open: **Repeating** picked, **Every** 15 **minutes**, **Only between** 7:30 pm **and** 10:00 pm, **Days:** Chosen days with Mon and Thu ticked, **Stop after** 10 **times**, the schedule in words, **Play a sound when it's due** with "as in General", and the grey line ("Start sends the first message..."), then **Lines (1)**. Crop to the details pane. | Scheduled macros | Captured (2026-12-26) |
| 107 | `scheduled-move-popup.png` | With **Advanced options** off: a macro with a hotkey, **Favourite** ticked and an on-screen button dragged onto **Scheduled**: the **Move it to Scheduled?** pop-up listing what it loses, the grey line about **Copy to Scheduled...**, and **Move** / **Cancel**. | Scheduled macros | Captured (2026-12-26) |
| 73 | `quick-menu-window.png` | With **Advanced options** off (the same with it on): the quick menu window opened by its key over the game: the thin strip at the top, **Keep it here** (unticked) and the addon's name, the empty search box, **Favourites** (one favourite folder opened in place, indented under it), and in the folders below one folder opened in place with a sub-folder open inside it (rows indented like the library tree), **Open macro library** at the bottom. The mouse over the strip so its "Drag to move the menu." tooltip shows. Crop to the window and a little of the game around it. | Sending macros | Captured (2026-12-26) |
| 110 | `scheduled-box-due.png` | With **Advanced options** off (the same with it on): the same box when it's due (set it to every 1 minute first): the gold border, "due 7:45 pm", the gold **Send** button, **Skip** and **Cancel**. Wait until the border's pulse is over, so it's bright. Same crop. | Scheduled macros, Quick start guide | Captured (2026-12-27) |
| 117 | `scheduled-sound-macro.png` | With **Advanced options** off (the same with it on): `Guild rally` as in the picture above, with a sound of its own: **Play a sound when it's due** ticked, **Tada** picked, **Play** and **Use General's** beside it. Crop to the **Schedule** section. | Scheduled macros | Captured (2026-12-27) |
| 118 | `scheduled-own-sounds.png` | With **Advanced options** off (the same with it on): `Guild rally` as in the picture above, its list of sounds open: Windows' sounds, then **Your sounds** with Airhorn, Bell tower, Meta fanfare (grey: it's too long), Squad horn (picked) and Whole song, and **Open sounds folder** at its end. Crop to the details pane. | Scheduled macros | Captured (2026-12-27) |
| 81 | `move-to-chain.png` | With **Advanced options** off: right-click a library macro > **Move to chain...**: the window titled **Move to chain...**, its first line naming the macro, **Chains** with `Meta trains` and its chains listed (each marked "(chain)"), `Meta formups` picked (highlighted) and the loss lines above **Move** / **Cancel**. | Chained macros | Captured (2026-12-26) |
| 7 | `macro-editor-lines.png` | With **Advanced options** off (the default): the macro editor's **Lines (n)** rows with 3-4 lines, each starting with its grab handle (dots, 2026-12-01): a say line, a whisper with its **Recipient** box in the row, a squad line with **Broadcast** ticked, each with its **Ω** icon (special characters, 2026-12-23), count, up/down arrows and **X** on the right (ideally one long line with a yellow count). | Editing macros | Captured (2026-12-26) |
| 71 | `pin-to-favourites-box.png` | With **Advanced options** off: a macro's editor with the **Hotkey and favourite** section open: the **Favourite**, **Pin to Favourites** and **Show a button on the screen** boxes (2026-12-16) all ticked in one row, the mouse over **Pin to Favourites** so its tooltip shows. Crop to that section. | Editing macros | Captured (2026-12-26) |
| 55 | `line-drag.png` | Dragging line 1 of a 3-line macro by its grab handle: the drop line between lines 2 and 3 (or under 3), and the tooltip with "Line 1:", the line in its channel colour and "Below line 3". | Editing macros | Captured (2026-12-26) |
| 67 | `random-line.png` | With **Advanced options** off: a macro with 3 greetings to Say and **Send one line at random** ticked above its lines, the grey "Each send picks one of these lines." under it, and in the library its row with `[random (3)]` after the name (channel tags off) or `[random (3), Say]` (on); ideally the status line "Sent line 2 of 3 (picked at random)." after a **Send now**. | Editing macros | Captured (2026-12-26) |
| 48 | `split-long-line.png` | With **Advanced options** off: a macro's **Lines (n)** rows with one line over 199 characters: its red count, the red "Over 199 characters: this line won't be sent." under it and the **Split into two lines** button, ideally with its tooltip showing. | Editing macros | Captured (2026-12-26) |
| 69 | `editor-pasted-line.png` | With **Advanced options** off (the same with it on), on a Western PC: a macro with two Say lines, `★ ready ♥ →` and `sun ☀`: under the first, the red "This line will be pasted into chat, not typed: it has ? (U+2605), ? (U+2665), ? (U+2192)..." line with its underlined **Why?** link; above each red line, the grey "In chat:" line with the real characters (2026-12-23: the box and the red lines show "?"); under the second, the red "Characters the game can't show in chat, not even pasted: ? (U+2600)..." line with its **Why?**, followed by "Replace characters that can't be sent with a space?" and its **Yes** and **No** buttons. Ideally the mouse over the first red line, with its tooltip. | Editing macros | Captured (2026-12-26) |
| 104 | `special-characters.png` | With **Advanced options** off (the same with it on): the special character window opened from the **Ω** icon of a line in the macro **Stars** (screenshot mode), the **Symbols** tab picked, some characters in **Recent**, and the mouse over one (e.g. ♥) so its tooltip shows it large with its name, its code and "Pasted into chat (no Alt code)". The line's message box and its "In chat:" line in view above it. | Editing macros | Captured (2026-12-26) |
| 12 | `placeholders-tooltip.png` | The tooltip from hovering **Placeholders (?)** in the editor: `{time}` to `{nexus}`, with the line about other `{ }` text under it (no `{txt}` or `{json}` any more). | Placeholders | Captured (2026-12-26) |
| 29 | `send-preview.png` | With **Advanced options** off (the same with it on): the macro editor after **Preview** on **Boss pull** (screenshot mode), or any macro with a whisper and a placeholder: under the buttons, on a dark panel, each line as chat shows it in the game's colours (`[S] You: ...`, `[W] To ...`), with what's typed small and grey under it (the whisper's with "(then Tab, then)"; 2026-12-23), the note about placeholders, and **Close preview**. No real player's name in it. | Sending macros | Captured (2026-12-26) |
| 11 | `filters.png` | **Where it's active** opened: game modes ticked, two or three maps listed by name, and the "Active here" line. | Filters | Captured (2026-12-26) |
| 25 | `filter-map-search.png` | **Where it's active** opened with `lion` typed in **Find a map by name or id**: the list of matches ("Lion's Arch - Kryta (50)", one marked "(been there)"), and the **Maps you've been to** dropdown next to it. | Filters | Captured (2026-12-26) |
| 10 | `hotkey-set.png` | The open **Hotkey and favourite** section of a macro: its **Hotkey:** row with a hotkey set (e.g. Ctrl+F1) and its **Change...** / **Clear** buttons, ideally with the "Also set on: ... Where both are active, this hotkey sends nothing." warning (two macros active in the same place with the same hotkey). | Sending macros, Quick start guide | Captured (2026-12-26) |
| 59 | `key-steps.png` | The "Your game keys" pop-up from the first **Set...**: the line about reading the game keys (never changing them), the three steps (Options (F11) > Control Options, **Save Bindings**, **Done, read them now**), the grey line under them and the **Done, read them now** / **Not now** buttons. | Game keys | Captured (2026-12-26) |
| 60 | `key-clash.png` | The "This key is already used" pop-up after pressing a key that's a game key for **Set...** (e.g. F1 or Ctrl+T): "You pressed ... for "<macro>"...", the yellow line `... is "<action>" in your game keys (from your saved bindings, date), so pressing it does both.`, the grey line about it being only a warning, and **Use it anyway** / **Pick another key**. | Game keys | Captured (2026-12-26) |
| 26 | `hotkey-game-key.png` | The open **Hotkey and favourite** section of a macro (header ending "(it's a game key)"): its **Hotkey:** row set to one of your game keys (e.g. F1 or Ctrl+T), with the yellow note `F1 is "Profession skill 1" in your game keys (from your saved bindings, date)...` under it (2026-12-03: it used to say "In GW2's default keys"). | Sending macros | Captured (2026-12-26) |
| 42 | `editor-note.png` | A macro selected in the library, its **Note** section open (under **Where it's active** and **Hotkey and favourite**) with the grey "What it's for..." line and a two-line note in the box (e.g. "Before each boss" / "Needs commander tag"). | Editing macros | Captured (2026-12-26) |
| 43 | `editor-advanced.png` | With **Advanced options** ticked: a macro's editor scrolled to the bottom, the **Advanced** section open: **Edit the lines as:** Lines / Raw text, **Cooldown:** and **Text file link: none** with its box and **Link**. | Editing macros | Captured (2026-12-26) |
| 8 | `macro-editor-raw.png` | With **Advanced options** ticked (options page, Advanced tab): the same macro edited as **Raw text** (chosen in the **Advanced** section), with the **Will send:** list under it. | Editing macros | Captured (2026-12-26) |
| 16 | `link-file.png` | With **Advanced options** ticked on the options page: a macro's **Advanced** section opened at the bottom, its **Text file link** part with a file linked ("In step") and the Open file / Open folder / Unlink buttons. | Advanced options | Captured (2026-12-26) |
| 40 | `advanced-off-macro.png` | With **Advanced options** off: a macro linked to a text file selected in the library, dimmed in the tree with "(advanced option)" in grey after its name, its header with a faded **Send now** and the yellow "This macro is linked to a text file, which is an advanced option..." note under it with its **Open the Advanced tab** button (since 2026-12-22), and no **Advanced** section at the bottom. | Advanced options | Captured (2026-12-26) |
| 22 | `quick-menu-search.png` | The quick menu window (opened by its key, since 2026-12-16 a window with a thin strip and **Keep it here** at its top) with a word typed in its search box (click the box first) that finds three or more macros: the flat result list with each macro's folders in brackets, the second result highlighted with the down arrow (since 2026-12-02), and the mouse over another so its preview shows. | Sending macros | Captured (2026-12-27) |
| 35 | `quick-menu-favourites.png` | The quick menu window (the menu from the chat bubble icon has the same rows) with 2-3 **Favourites** (one a folder, opened, one faded because it isn't active on this map) and 2-3 **Recently sent** macros above the folders (each with its folders in brackets), and the library beside it showing a favourite with `*` after its name. | Sending macros | Captured (2026-12-27) |
| 70 | `quick-menu-pinned.png` | With **Advanced options** off (the same with it on): the quick menu with 3 pinned **Favourites** (each with a small pin at its left; one faded because it isn't active on this map) above 1-2 favourites that aren't pinned (their names lined up with the pinned ones), then **Recently sent**. Right-click a pinned row so the small menu shows **Unpin**, **Move up**, **Move down**. Crop to the quick menu. | Sending macros | Captured (2026-12-27) |
| 90 | `quick-menu-chains.png` | With **Advanced options** off (the same with it on): the quick menu window with its light blue **Chains** row open under the folders: a folder of chains opened in place and two chains (`Example: Battle in Tarir: 2/6 Pylons: split up` in its channel colour, a faded one that isn't set for this map), the mouse over the first so the chain tooltip shows (the line, the numbered titles, "Click to send this step. It doesn't move the chain: use its on-screen window's Next."). Crop to the window and the tooltip. | Chained macros | Captured (2026-12-27) |
| 91 | `quick-menu-chain-search.png` | With **Advanced options** off: the quick menu window with `tarir` typed in the search box (click the box first): the **Chains** heading and the found chain under it (and a macro above it, if any matches). Crop to the window. | Chained macros | Captured (2026-12-27) |
| 75 | `screen-buttons.png` | With **Advanced options** off (the same with it on): three or four on-screen buttons over the game: a macro's (a thin bar in its channel colour, the name, the dotted grip on its left), a locked one (no grip), the folder's (a small folder shape in the folder's colour), and the one with a filter for another map faded. The mouse over the first so its tooltip shows the lines with their channels and "Drag the grip on its left to move it. Right-click for more.". Crop to the buttons and a little of the game around them. | Sending macros, Quick start guide | Captured (2026-12-27) |
| 76 | `screen-button-folder.png` | With **Advanced options** off: the folder's on-screen button clicked: its window open right beside it, the folder's name at the top, its sub-folder opened in place (indented) and its macros in their channel colours. Ideally a second shot with the button near the right edge and the window on its left (either one will do). Crop to the button, the window and a little of the game. | Sending macros | Captured (2026-12-27) |
| 78 | `button-picker.png` | With **Advanced options** off (the same with it on): the library's **New** > **Button** picker open: "Put a button on the screen for:", a word typed in its search box (e.g. `say`) with the match highlighted and the folders above it, one or two rows marked "(has a button)", and **Cancel**. Crop to the library window. | Sending macros | Captured (2026-12-27) |
| 83 | `chain-window.png` | With **Advanced options** off (the same with it on): in Auric Basin, the chain window of **Example: Battle in Tarir** over the game on step 2/6: the dotted grip, the title row with a little space before "2/6" (2026-12-17) in the normal text colour, the main button **Pylons: split up** across the window with its name centred and its channel bar, and **< Prev** at the bottom left and **Next >** at the bottom right (layout changed 2026-12-17). The mouse over the main button so its tooltip shows ("Chain: ...", "Step 2 of 6: ...", the line with its channel, the numbered titles with "(you are here)"). Crop to the window, its tooltip and a little of the game. | Chained macros, Quick start guide | Captured (2026-12-27) |
| 84 | `chain-window-next-tooltip.png` | With **Advanced options** off: the same window with the mouse over **Next**: the tooltip shows step 3's macro with its line, the numbered titles, and "Click to move on to this step. Nothing is sent.". Crop to the window and the tooltip. | Chained macros | Captured (2026-12-27) |
| 85 | `chain-window-last-step.png` | With **Advanced options** off: the window on its last step (6/6): **< Prev** at the left, **Start over** in the middle and **Next >** greyed at the right (changed 2026-12-17); the right-click menu open with **Start over**, **Lock**, **Hide this button** and **Open in the library**. Crop to the window and the menu. | Chained macros | Captured (2026-12-27) |
| 92 | `chain-windows-keys.png` | With **Advanced options** off (the same with it on): two chain windows over the game (the example chain on 2/6 and a second chain), the second one last clicked so its name is underlined in light blue, the mouse over its title row so the tooltip shows "The Prev and Next keybinds move this chain." (added 2026-12-17). Crop to both windows and the tooltip. | Chained macros | Captured (2026-12-27) |
| 108 | `scheduled-box-ready.png` | With **Advanced options** off (the same with it on): the box of a repeating scheduled macro over the game, just opened (demo library: `Squad advert`): a plain border, its name, "every 15 min" under it, the big **Start** button and **Cancel**. Crop to the box with a little of the game around it. | Scheduled macros | Captured (2026-12-27) |
| 109 | `scheduled-box-waiting.png` | With **Advanced options** off (the same with it on): the same box after **Start** (this sends for real: change the line's channel to Party first): the small box with "next in 14:5x", **Skip** at the left and **Cancel** at the right. Same crop. | Scheduled macros | Captured (2026-12-27) |
| 111 | `quick-menu-scheduled.png` | With **Advanced options** off (the same with it on): the quick menu window with its pale green **Scheduled** row (after **Chains**) open: the **Schedule Chains** folder, then two or three scheduled macros with their schedule in grey, one of them open with its tick and "next in ...". Crop to the window. | Scheduled macros | Captured (2026-12-27) |
| 86 | `chain-window-dimmed.png` | With **Advanced options** off: the window outside Auric Basin (any other map): the main button (across the window, name centred) dimmed, the mouse over it so the tooltip shows "Not set for this map or game mode: the button doesn't send here.", **< Prev** and **Next >** bright at the bottom corners (changed 2026-12-17). Crop to the window and the tooltip. | Chained macros | Captured (2026-12-27) |
| 114 | `get-packs.png` | With **Advanced options** off (the same with it on): the **Get packs** window (its three ticks in the second row, 2026-12-28), `soo-won` typed in the search box, one of the packs found selected: the list with marks (**Official**, **New** if there is one) and a row that says where the word was found, and the details with **Get this pack**, **Report a problem**, the maps, tags and the names with the first chain open. | Get packs | Captured (2026-12-27) |
| 115 | `get-packs-preview.png` | With **Advanced options** off (the same with it on): in the same window click **Get this pack**: the import preview with the credit at the top ("From the macro pack library: ..."), the ticked chains under **Chains**, and the mouse over a macro so its lines show. | Get packs | Captured (2026-12-27) |
| 116 | `pack-update.png` | With **Advanced options** off (the same with it on): the **Update a pack** window of `Raid night`, a made-up pack that only the picture tool has (in the game: check AW15, with Living World Season 2): a chain with ticked rows and one you changed yourself, unticked, and the mouse over that row so your macro and the pack's show. | Get packs | Captured (2026-12-27) |
| 101 | `share-code.png` | Right after right-clicking a macro with a short line or two > **Export** > **Copy share code**: the library with the message under the toolbar ("Copied a share code for ... (N characters)..."). | Share codes | Captured (2026-12-27) |
| 36 | `export-window.png` | The **Export** window: the library as a tree with tick boxes, one folder ticked with a sub-folder showing **[some]**, a macro outside it ticked, the "N folder(s) and M macro(s) ticked" line, a file name typed, and the **Save as a .json file** / **Copy to the clipboard** buttons. | Import and export | Captured (2026-12-27) |
| 14 | `import-window.png` | With **Advanced options** ticked (options page, Advanced tab): the Import window with something loaded: the target folder, the options, **Note where it came from** (ticked), **Select all / Deselect all**, and the preview with its checkboxes (one item unticked), at least one **NAME TAKEN** item and its choice box, a macro marked **REMOVED PLACEHOLDER**, and (with **Keep hotkeys** ticked) one marked **YOUR HOTKEY** with its notice above the preview. In-game check J10 sets this up (use **Keep both (rename)**). | Import and export | Captured (2026-12-27) |
| 47 | `import-blish.png` | With **Advanced options** off: the Import window with **From Blish HUD** chosen and a Chat Shorts `macros.db` loaded (**Load from Blish HUD**): the three-way choice (**Macros**, **From Blish HUD**, no **A whole library**), the **Load from Blish HUD** button, step 2's folder name (`Imported`), and the preview with the new folder holding the macros A to Z. | Import and export | Captured (2026-12-27) |
| 21 | `import-library.png` | With **Advanced options** ticked (options page, Advanced tab): the Import window with **A whole library** chosen and a file like `Alex.json` loaded: step 2's folder name (`From Alex`), **Keep hotkeys** unticked, and the preview with the new folder holding their folders and macros. | Import and export | Captured (2026-12-27) |
| 13 | `export-menu.png` | Right-click a macro > **Export** submenu open, with **Copy share code** and **Share to the pack library...** at the top (2026-12-29). | Import and export | Captured (2026-12-27) |
| 72 | `pinned-settings-list.png` | With **Advanced options** off: our Settings window, **Library** tab, **Quick menu** part: **Recently sent in the quick menu** and under it **Pinned favourites, in the order they're listed** with 3 rows (grab handle, name with its folders in brackets, up and down arrows, **X**), one handle being dragged so the drop line shows. Crop to that part. | Sending macros | Captured (2026-12-27) |
| 74 | `quick-menu-settings.png` | With **Advanced options** off: our Settings window, **Library** tab, **Quick menu** part: the line about the key, the grey text about the window, the pointer and **Keep it here**, **Keep the quick menu open until I send a macro** (ticked) with its **[?]**, and **Close the quick menu after this many idle seconds:** with its box (0) and **[?]**, above **Recently sent in the quick menu**. The mouse over the first **[?]** so its tooltip shows. Crop to that part. | Sending macros | Captured (2026-12-27) |
| 98 | `settings-library-order.png` | With **Advanced options** off (the same with it on): our Settings window, **Library** tab, **How macros look** part: **Show each macro's channels after its name**, and under it **Arrange the library by hand** ticked with its **[?]**. Crop to that part. | The macro library | Captured (2026-12-27) |
| 28 | `options-links.png` | The end of a tab on the addon's page in Nexus > Options, scrolled to the bottom (the version and links are at the end of every tab's contents since 2026-12-17, under a line; the tabs stay at the top): the line, the version, the build stamp, the **Chat Messages on GitHub**, **ArenaNet's macro policy** and **Licences** (since 2026-12-24) links (the mouse over the policy link, so its address shows) and the line about the policy under them. | ArenaNet's policies | Captured (2026-12-27) |
| 23 | `language-options.png` | The addon's page in Nexus > Options, **Look and language** tab, with the **Language** dropdown open: **Follow Nexus (...)**, English (US), Deutsch, Español, Français, Português Brasileiro (only an unfinished one has a percentage). The open list covers the section under it (**Use language files from the localization folder**, unticked by default). **Advanced options** off (it makes no difference here). | Languages | Captured (2026-12-31) |
| 41 | `language-own-files.png` | The same section with **Use language files from the localization folder** ticked: the **Open localization folder** / **Reload language files** buttons and the text under them, and a file of your own picked in the dropdown (e.g. **Nederlands (0%) - file from your localization folder**, from in-game check Q6). | Languages | Captured (2026-12-27) |
| 33 | `options-backups.png` | The **Backups** tab of the addon's options page with backups on: **Make backups of my macros** ticked, **Back up every** 1 day(s), **Copies to keep** 7, the text about the folder and file names, "Last backup: ... UTC." and the **Back up now** / **Open the backups folder** buttons. | Backups and restore | Captured (2026-12-27) |
| 34 | `options-restore.png` | The **Restore** tab (in our Settings window) with 3-4 backups and one safety copy listed: the Date (UTC), Time (UTC), Folders, Macros and Type columns and the **Restore...** buttons (the mouse over a date, so the file name shows). "Safety copy" on one line, the last column just as wide as its button (2026-12-04). | Backups and restore | Captured (2026-12-27) |
| 39 | `options-advanced.png` | The addon's page in Nexus > Options, **Advanced** tab (the last one, since 2026-12-22): the **Advanced options** checkbox (unticked) with **[?]** next to it (the mouse over **[?]**, so its tooltip with the wiki address shows), the text under it listing the features behind it, the two yellow lines "1 macro(s) linked to a text file..." and "1 macro(s) with a cooldown..." (have one of each), and the note under them, "Tick it and these places get advanced options:", with its four rows. | Advanced options | Captured (2026-12-27) |
| 27 | `options-map-list.png` | With **Advanced options** ticked (options page, Advanced tab): the addon's page in Nexus > Options, **Library** tab, its *Map list* section (with the *Trash bin*, *Example macros* and *Quick menu* sections above it): "Map list: 1087 maps, from ..." (the number the GW2 API lists), and under it the **Advanced** heading with the **Refresh map list** button (since 2026-12-22). | Filters | Captured (2026-12-27) |
| 49 | `settings-window.png` | With **Advanced options** off: the library window with the mouse over the gear at the end of its toolbar (its tooltip showing, clear of the cursor), and the **Chat Messages settings** window open beside it on the **General** tab, showing the six framed tabs (**Advanced** last, since 2026-12-22) (**General** filled and joined to the line under them, since 2026-12-04) and the titled sections, with the window short enough that **General** scrolls: its scroll bar starts under the tabs (since 2026-12-17). | The macro library | Captured (2026-12-27) |
| 56 | `setup-check.png` | With **Advanced options** off, in game: the **Chat Messages settings** window, **General** tab, scrolled to *Check my setup* after **Check now**: the grey line, the button, "Checked at ...", and the list with its coloured words (all OK is fine; a yellow Note on the map list or Squad Broadcast key shows the colours better). | Safety and troubleshooting | Captured (2026-12-27) |
| 61 | `game-keys-settings.png` | With **Advanced options** off: the **Chat Messages settings** window, **General** tab, its *Game keys* section (under *Check my setup*): "From your saved bindings (<name>.xml, date).", the (?) with its tooltip showing (the three files), "Nexus keybinds: N read." and the **How to save them...** / **Read them again** / **Open the folder** buttons. | Game keys | Captured (2026-12-27) |
| 65 | `chat-wait-setting.png` | With **Advanced options** off: the **Chat Messages settings** window, **General** tab, its *Sending macros* section (above *Scheduled macros*): **Wait until I've finished typing in chat** ticked, "Send it this long after chat closes: 2 seconds (2 to 10)", and the (?) with its tooltip showing. | Sending macros | Captured (2026-12-27) |
| 113 | `scheduled-sound-setting.png` | With **Advanced options** off: the **Chat Messages settings** window, **General** tab, its *Scheduled macros* section (the last one): **Play a sound when a scheduled macro is due** ticked, **Default sound** on **Chimes** with **Play**, and **Volume** at 70%, the mouse over the (?) so the tooltip shows without covering them. | Scheduled macros | Captured (2026-12-27) |
| 100 | `clear-clipboard-setting.png` | With **Advanced options** on: the **Chat Messages settings** window, **General** tab, scrolled to its **Advanced** section at the bottom: **Clear a picture or file from my clipboard to send a pasted line** ticked, the mouse over its (?) so the tooltip shows, and the grey line "What's on the clipboard then is lost and can't be brought back." | Advanced options | Captured (2026-12-27) |
| 44 | `welcome.png` | A first run (with **Advanced options** off): the library window open by itself with the Examples folder in it, and the **Welcome to Chat Messages** window in front (its one page: the Examples folder, "Want ready-made macros?" with where **Get packs** is, "Take a short tour...?", the line about the gear and the chat bubble's Settings, **Take the tour** / **Not now**). | The macro library | Captured (2026-12-27) |
| 31 | `starter-library.png` | The library on a first run, after **Not now** in the welcome: the **Examples** folder open with Basics, Placeholders and Filters (and Filters' two sub-folders) expanded, one example macro (e.g. Two channels) selected in the editor. Basics now has **Welcome (random)** with its `[random (3)]` tag (2026-12-06). | Quick start guide, The macro library | Captured (2026-12-27) |
| 24 | `library-german.png` | The library window in German (pick **Deutsch**), with a macro selected so the editor shows. | Languages | Captured (2026-12-27) |
| 119 | `hotkey-press.png` | Right after **Set...** in **Hotkey and favourite**: the yellow "Press a key or mouse button (Escape cancels)..." and **Cancel**. Crop to the section. | Quick start guide, Sending macros | Captured (2026-12-27) |
| 120 | `quick-start-hotkey.png` | A macro's **Hotkey and favourite** section with a hotkey set (F6) and no warning under it. Crop to the section. | Quick start guide | Captured (2026-12-27) |
| 18 | `error-window.png` | The error window with "What you did" and the OK / Copy to clipboard buttons. Easiest: toolbar **Export all** with an empty library, or select a folder 6 levels deep and click **New** > **Folder**. (A duplicate name shows it as a pop-up over the name box, which works too.) | Safety and troubleshooting | Captured (2026-12-27) |
| 51 | `report-github.png` | The **Report it on GitHub?** window in front of the error window, right after **Copy to clipboard** (the error window's "Copied." showing behind it), with **Open the bug report form** / **Not now**. | Reporting a problem | Captured (2026-12-27) |
| 102 | `report-form.png` | With **Advanced options** off: the **Report a problem** form right after **Open the bug report form** on an error that has a harmless name in it (toolbar **Export all** with an empty library, or the demo library's macros): the title filled in with the error, a sentence typed under **What happened**, two steps, **How often** picked, and below them the ticked parts, **The error** with its text. Make the window tall enough to show the buttons and at least the first ticked part. No real names or paths. | Reporting a problem | Captured (2026-12-27) |
| 122 | `setup-check-problem.png` | **Check my setup** after **Check now** with the game's Chat key not set in Nexus: the **Problem** line and what to do. Crop to the section. | Safety and troubleshooting | Captured (2026-12-27) |
| 137 | `chain-build-step.png` | A macro just added to a new chain with **New macro inside**, its line typed and its channel set to **Squad**: the chain in the tree, the macro in the editor. | Chained macros | Captured (2026-12-27) |
| 121 | `chain-pack-library.png` | After importing a chain pack: its folder open under **Chains**, a chain selected, and **Show a button on the screen** in its details. | Chain packs | Captured (2026-12-27) |
| 145 | `chain-packs-website.png` | The macro pack library's website with a pack's page open and its **Download** button (taken in a browser, without clicking it). | Chain packs | Captured (2026-12-27) |
| 125 | `pack-folder-details.png` | The details of a folder that came from the macro pack library: the line with the pack, its version and author, and **Show in Get packs**. | The macro library | Captured (2026-12-27) |
| 126 | `get-packs-newer.png` | The Get packs window after **Check for updates**: a pack marked **Newer version**, the line saying how many of your packs have one, and **Update...**. | Get packs | Captured (2026-12-27) |
| 149 | `get-packs-not-mine.png` | With **Advanced options** off: the Get packs window with **Only packs I don't have** ticked and **Only my packs** not: the list without the pack that's in the library. | Get packs | Captured (2026-12-28) |
| 127 | `pack-connect.png` | The Get packs window's question "Your folder ... looks like this pack. Connect it, so it can be updated?" with **Yes** and **No**. | Get packs | Captured (2026-12-27) |
| 142 | `pack-update-bin-off.png` | The question after **Update** while the trash bin is off: **Turn on the trash bin and update**, **Update without it**, **Cancel**. Crop to the pop-up. | Get packs | Captured (2026-12-27) |
| 128 | `scheduled-set-time.png` | A scheduled macro's **Schedule** section on **At a set time**, with the time and the **Days** choices. Crop to the section. | Scheduled macros | Captured (2026-12-27) |
| 138 | `hotkey-nexus-key.png` | A macro's hotkey row with the red line saying a Nexus keybind keeps the key, so the hotkey never fires. Crop to the section. | Sending macros, Game keys | Captured (2026-12-27) |
| 129 | `scheduled-box-force.png` | A scheduled macro's box on a map it isn't set for: "Not set for this map" in yellow, and **Force Start** (or **Force Send**). Crop to the box. | Scheduled macros | Captured (2026-12-27) |
| 130 | `scheduled-box-menu.png` | The right-click menu of a scheduled macro's box: **Hide until due**, **Lock**, **Open in the library**. Crop to the box and the menu. | Scheduled macros | Captured (2026-12-27) |
| 144 | `scheduled-cancel-all.png` | The question after **Cancel all...** on the **Scheduled** entry. Crop to the pop-up. | Scheduled macros | Captured (2026-12-27) |
| 131 | `screen-button-menu.png` | The right-click menu of an on-screen button: **Lock**, **Hide this button**, **Open in the library**. Crop to the button and the menu. | Quick start guide, Sending macros | Captured (2026-12-27) |
| 133 | `trash-restore.png` | The pop-up when an item is restored from the trash bin and its folder is gone: **Recreate the folders**, **Put it at the top level**. Crop to the pop-up. | The macro library | Captured (2026-12-27) |
| 135 | `macro-context-menu.png` | The right-click menu of a macro in the tree: **Send now**, **Duplicate**, **Favourite**, **Show a button on the screen** (new, 2026-12-28), **Move to chain...**, **Copy to chain...**, the same for Scheduled, **Export** and the rest. | The macro library | Captured (2026-12-27) |
| 136 | `only-active-here.png` | The tree with **Only active in ...** ticked: just the macros active on this map, and the "N macro(s) active here" line. Crop to the left half. | The macro library | Captured (2026-12-27) |
| 143 | `filter-never-active.png` | **Where it's active** of a macro whose folder limits it to something else: the yellow warning that it can't be active anywhere. Crop to the section. | Filters | Captured (2026-12-27) |
| 139 | `editor-more-menu.png` | The editor's **...** menu open: **Rename**, **Duplicate**, **Delete**. Crop to the editor's top. | Editing macros | Captured (2026-12-27) |
| 123 | `undo-import.png` | The library's top after an import: the message with **Undo import** and **Dismiss**. Crop to the top. | Import and export, Backups and restore | Captured (2026-12-27) |
| 170 | `schedule-chain-page.png` | With **Advanced options** off (the same with it on): the details of the schedule chain `WvW rally`: **At a set time** 7:45 pm with Tue and Thu ticked, the sound row, the three stages with their timers and times, "14 message(s) in all. The last one: 9:30 pm.", **Open box** and **Add a stage**. Crop to the details pane. | Schedule chains | Captured (2026-12-29) |
| 171 | `schedule-chain-stage.png` | With **Advanced options** off (the same with it on): the stage `1st Hour`: **Stage** open with every 10 minutes, 6 times and when that is, the unticked **Same message as the stage before**, and its two lines. Same crop. | Schedule chains | Captured (2026-12-29) |
| 172 | `schedule-chain-same-message.png` | With **Advanced options** off (the same with it on): the stage `2nd Hour` with **Same message as the stage before** ticked: the grey lines of `1st Hour` and **Go to that stage**. Same crop. | Schedule chains | Captured (2026-12-29) |
| 173 | `schedule-chain-tree.png` | With **Advanced options** off (the same with it on): the library tree with **Scheduled** and **Schedule Chains** open: `WvW rally` with its three stages, each with its timer in grey and the last one "(same message)"; **Schedule Chains** selected. Crop to the library window. | Schedule chains | Captured (2026-12-29) |
| 174 | `schedule-chain-box-start.png` | With **Advanced options** off (the same with it on): a schedule chain's box, ready: "Stage 1 of 3: Form Up", "Until 9:30 pm", **Start**, **Skip** and **Cancel**. Crop to the box with a little of the game around it. | Schedule chains | Captured (2026-12-29) |
| 175 | `schedule-chain-box-due.png` | With **Advanced options** off (the same with it on): the same box when a message of the second stage is due: the gold border, "1/6", "Stage 2 of 3: 1st Hour", "due 8:10 pm" and the gold **Send**. Same crop. | Schedule chains | Captured (2026-12-29) |
| 176 | `schedule-chain-go-to-stage.png` | With **Advanced options** off (the same with it on): the box's right-click menu with **Go to stage** open: the three stages, "(now)" after the second, and the mouse on the third with its times and message beside the menu. Crop to the box, the menus and the message. | Schedule chains | Captured (2026-12-30) |
| 177 | `schedule-chain-import.png` | With **Advanced options** off: the Import window's preview of a file with a schedule chain: the **Schedule Chains** heading, its start time in your local time, and each stage's timer. Crop to the window. | Schedule chains | Captured (2026-12-29) |
| 132 | `import-scheduled.png` | The Import window's preview of a file with scheduled macros: the **Scheduled** heading, each one's times, and a sound that isn't on this PC. | Import and export | Captured (2026-12-27) |
| 140 | `backups-off.png` | The settings' **Backups** tab with backups off, and what it says about the weekly safety copy. | Backups and restore | Captured (2026-12-27) |
| 134 | `restore-confirm.png` | The question after **Restore...** on the Restore tab, before your library is replaced. Crop to the pop-up. | Backups and restore | Captured (2026-12-27) |
| 141 | `licences.png` | The **Licences** window opened from the settings. | The macro library | Captured (2026-12-27) |
| 124 | `share-code-paste.png` | With **Advanced options** off: the Import window after **Paste from clipboard** with a made-up share code, its preview, and the mouse over a macro to show its line. Crop to the window. | Share codes | Captured (2026-12-27) |
| 64 | `chat-wait-box.png` | With **Wait until I've finished typing in chat** ticked and **Advanced options** off: the small waiting box with `"Guild hello": sends in 2 s` and **Cancel**, right after chat was closed (a macro picked in the quick menu while chat was open). Crop to the box. | Sending macros | Captured (2026-12-28) |
| 147 | `error-window-send.png` | With **Advanced options** off: the error window after a send that was refused (**Send now** while the game's chat box is open): the error, "What you did", **OK** and **Copy to clipboard**, and under them **Check my setup** and **Send log** with their explanations. Crop to the window. | Safety and troubleshooting | Captured (2026-12-28) |
| 148 | `overview-video.png` | The picture that links to the overview video (`docs/videos.md`, "The upload"), 1280 x 720: the library with a macro open, a play mark of our own over it, and the line "GW2 Chat Messages: see what it does". | README, wiki Home and Raidcore page, YouTube's thumbnail | Captured (2026-12-28) |
| 3 | `quick-menu.png` | With **Advanced options** off: the menu from right-clicking the chat bubble icon, without Nexus' bar around it: the empty search box, **Favourites**, **Recently sent**, the folders with **Chains** and **Scheduled**, **Open macro library**, **Settings** and **Send log**, two folders open beside it, and the mouse over a macro with a note, so its note and lines show. | README, Raidcore page, Quick start guide, Sending macros | Captured (2026-12-28) |
| 160 | `pack-share.png` | With **Advanced options** off (the same with it on): the **Share to the pack library** window for a small chain with a note (demo library: `Instructions`), every field filled in with made-up texts, **Include the notes (1)** unticked, and the button. | Share a pack | Captured (2026-12-29) |
| 161 | `pack-share-notes.png` | With **Advanced options** off: the same window for a folder with two notes, two hotkeys and a whisper to a name (demo library: `Raids`): **Include the notes** ticked, the notes shown under it, the grey line about what's left out and the yellow one about the whisper. | Share a pack | Captured (2026-12-29) |
| 162 | `pack-share-too-big.png` | With **Advanced options** off: the same window for a folder that's too long to paste with its notes (the picture tool's `Guild library`): the notes ticked, the yellow text, and the button **Save the file and open GitHub's form**. | Share a pack | Captured (2026-12-29) |
| 164 | `pack-rating.png` | With **Advanced options** off (the same with it on): the **Get packs** window sorted by **Best rated**, with made-up packs and numbers. The selected one is in the library: its average, **Read comments (5)** and four of five stars at **Your rating**. | Get packs | Captured (2026-12-29) |
| 180 | `button-box.png` | With **Advanced options** off (the same with it on): two button boxes on the screen. One with its name (`WvW`) and two rows of squares: macros without a mark, a faded one, a folder and a chain with the small mark in the corner, some with letters of their own, some with a symbol, and a schedule chain. One without its name, the grip at the left of its squares. | Button boxes | Captured (2026-12-31) |
| 181 | `button-box-new.png` | **New** > **Button box...**: the pop-up with the name box, **Create**, the grey explanation, and two button boxes with **Shown** and **Remove...**. Crop to the pop-up. | Button boxes | Captured (2026-12-31) |
| 182 | `button-box-chain.png` | A click on a chain's square: the chain's window open beside the button box, without a grip. Crop to both. | Button boxes | Captured (2026-12-31) |
| 186 | `button-box-schedule.png` | A scheduled macro that's due, in a button box: its square is gold with a dark line inside its edge, and its box is open beside the button box with the gold **Send**. Around it squares for a schedule chain that's waiting, a chain, a folder and macros, one of them guild chat (nearly the same gold, without the line). Crop to both. | Button boxes | Captured (2026-12-31) |
| 183 | `button-box-square-look.png` | **Change look...** for a square: the square as it will be with its name, the colours in one row with one picked, **Letters:**, **Symbol:** with the search box, the list with its **Recent** row and the first groups, the credit line, **Default look** and **Close**, the button box beside it. | Button boxes | Captured (2026-12-31) |
| 185 | `button-box-symbols.png` | **Change look...** for a square with `heart` in the search box: the groups it finds something in, the mouse on a symbol with its name, and that symbol on the square at the top. The button box beside it. | Button boxes | Captured (2026-12-31) |
| 184 | `button-box-look.png` | **Look...** for a button box: **Columns**, **Square size**, **Show the name** and **Close**, over the box. | Button boxes | Captured (2026-12-31) |
