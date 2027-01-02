# The macro library

The library window holds all your macros. Open it by left-clicking the chat bubble icon in the Nexus
bar, from the addon's page in Nexus options ("Open macro library"), or with the "Show/hide Chat
Messages library" keybind.

The window has two parts: the **tree** on the left, and the **details** of the selected item on
the right (laid out as described in [Editing macros](Editing-Macros#the-editor)). A folder's
details show its level, what's in it, its **Colour:** row, the **Favourite** (see
[Favourites and recently sent](Sending-Macros#favourites-and-recently-sent)), **Pin to
Favourites** and **Show a button on the screen** boxes, **Where it's active** (its
[filter](Filters#filters-on-folders), for everything inside it) and buttons for a new folder or
macro inside it.

![The library window, with the tree and the editor](../images/library-window.png)

## The welcome and the tour

The first time the addon starts (with no library yet), your library starts with the
[Examples folder](#the-examples-folder), and the library window opens by itself once you're in
game, with a welcome in front of it (framed in yellow, like the tour). The welcome asks **Take a
short tour of the library window?** and says where to [get ready-made macros](Get-Packs). It stays until you answer it (closing the library leaves it
open), and if you close the game first, it asks again next time.

The tour has eight steps. Each one outlines a part of the window in yellow (the tree, the New
button, the search box, a macro's **Send now** and **Preview**, its lines and its
folding sections) with a box beside it, framed in the same yellow; the last two tell you about the quick menu and the
options page. It opens the Examples folder and shows you one of its macros (**Two channels**).
**Back** and **Next** move between the steps, and **Skip the tour** stops it. Closing the
library window stops it too.

To take the tour again, click **Take the tour** on the addon's page in Nexus options. If you
update from an older version and already have macros, you don't get the welcome.

![The welcome on a first run](../images/welcome.png)

![A step of the tour, with Send now and Preview outlined](../images/tour-step.png)

## The Examples folder

A new library starts with an **Examples** folder that shows what a macro can do. None of them
has a hotkey, so nothing is sent until you choose to. Select a macro to see how it's made, try
**Preview** or **Send now**, and change or delete anything you like. It's an ordinary folder.

```
Examples
├── Basics
│   ├── Two channels           Say, then Party
│   ├── Wave                   an emote
│   ├── Welcome (random)       one of three greetings, picked at random
│   └── Whisper a friend       a whisper to "Friend Name"
├── Filters
│   ├── In Lion's Arch
│   │   └── Meet at the bank   map chat, only in Lion's Arch
│   └── In WvW
│       └── Stack on tag       squad (broadcast as commander), WvW only
├── Placeholders
│   ├── Roll a die             {random 1 6}
│   ├── Time check             {time}
│   └── Where am I             {map}
└── Hello                      Say: "Hello everyone!"
```

- The examples are in the addon's language at the time, and none has a hotkey.
- With them comes one **chain**, **Example: Battle in Tarir**, at the top of **Chains** (just above
  the trash bin): six Squad messages for the Auric Basin meta event, with waypoint chat links. It's
  limited to Auric Basin, so its on-screen window is dimmed elsewhere. The
  [Chained macros](Chained-Macros#walk-through-the-battle-in-tarir-chain) page builds it step by
  step. Because it's a chain, a new library is saved in the newer format (see
  [Chained macros](Chained-Macros#saved-files-and-older-versions)).
- The welcome only asks once. If you delete the examples, or start over by removing
  `macros.json`, they don't come back by themselves.
- To get them back, click **Add the example macros** on the addon's page in Nexus options. The
  library opens and:
  - **If you still have the Examples folder** (even renamed or moved), it asks whether to
    **replace** it with a fresh copy, in the same place. The old folder goes to the trash bin
    (or, with the trash bin off, is deleted for good), with everything in it, including macros
    you added or changed there. The two are never merged.
  - **If you had the examples before** but deleted them, it asks whether to add them again.
  - Otherwise it adds them at once.

  Your other macros are never changed.

![The "Replace the examples?" prompt](../images/examples-replace.png)

![The library on a first run, with the Examples folder open](../images/starter-library.png)

## Folders and macros

![Clip: a new folder is made, a macro is dragged into it, it gets a colour, and the search finds macros](../images/clip-organise.gif)

- Folders can be nested up to **6 levels** deep, for example *Raids › Wing 3 › Escort*. Macros can
  sit in any folder, or at the top level.
- Names are up to 100 characters (fewer with accents or symbols, which take more room). Two items in the same folder can't have the same name.
- The **New** button at the top (with a small down arrow) opens a menu. **Macro** and **Folder**
  create the item in the folder shown as "New items go into: ..." (the selected folder, or the
  top level).
- A new macro starts with one empty line to **Current** (the chat tab that's open), with the
  cursor in its message box: type the message, or pick another channel first.
- **New** > **Folder** is refused where the folder would go past level 6.
- **New** > **Paste a list...** makes a macro from every line of a text you copied, like callouts you keep in Notepad or
  Discord (see [One macro per line](Import-and-Export#a-list-one-macro-per-line)).
- **New** > **Button** puts a button on the screen for a macro or folder you already have: pick it
  from a searchable list (see [On-screen buttons](Sending-Macros#on-screen-buttons)).
- **New** > **Button box...** makes a small window that holds many buttons as coloured squares, and lists the ones you
  have (see [Button boxes](Button-Boxes)).
- **New** > **Chained macro** makes a new chain under **Chains** at the bottom of the tree: it asks
  for a name ("New chain name:"), and puts the chain into the selected folder of chains, or at the
  top of Chains (see [Chained macros](Chained-Macros#making-chains-and-folders)).
- **New** > **Scheduled macro** makes a macro with times under **Scheduled**: a box on the screen
  reminds you and your click sends it (see [Scheduled macros](Scheduled-Macros)).
- **New** > **Schedule chain** makes an event with stages under **Scheduled** > **Schedule Chains** (see
  [Schedule chains](Schedule-Chains)).
- When you create or rename a folder, the name box also has **Active in:** PvE, WvW, PvP: the
  game modes everything in the folder is limited to (see
  [Filters on folders](Filters#filters-on-folders)).

![The New folder name box with "Active in:"](../images/new-folder-modes.png)

![The toolbar's New menu open, with Macro, Folder, Paste a list, the buttons, Chained macro and the scheduled ones, and the mouse over Chained macro so its tooltip shows](../images/new-menu.png)

### Folder colours

Select a folder and pick a colour in its **Colour:** row: **Default** (the usual pale yellow) or
one of eight colours (red, orange, yellow, green, teal, blue, purple, pink). For any other colour, click the colour
wheel at the end of the row ([below](#your-own-colours)). The folder's name
is drawn in it in the library, the quick menu, **Move to...** and the Import and Export windows, so *Raids*,
*WvW* or *Guild* stand out in a big library. Only that folder's name changes: the folders inside
it keep their own colour, and macros keep their channel's colour. A folder that isn't active
where you are is still dimmed.

The colour is saved with the folder in `macros.json` and goes along when you export it.

![Coloured folders in the library, and a folder's Colour row](../images/folder-colours.png)

### Your own colours

Click the colour wheel at the end of a **Colour:** row. It works for folders, chains and schedule chains, and for the
[squares of a button box](Button-Boxes#colour-letters-and-symbols).

![Clip: a folder's colour is dragged on the wheel, then typed as a hex code, and used again on a second folder](../images/clip-custom-colours.gif)

![The colour picker: the wheel with New and Before, the hex, RGB and HSV boxes, the recent colours, OK and Cancel](../images/colour-picker.png)

- **The wheel:** drag on the ring to pick the colour, and in the triangle to make it lighter, darker or greyer. The name in
  the library changes while you drag.
- **Codes:** type or paste a **Hex** code (`#3FA9F5`, or the short form `#3AF` and Enter), or type the numbers of an **RGB** or
  **HSV** colour. For a CMYK or Pantone colour, look up its hex code and type that.
- **Recent:** the last 8 colours you made, to use again. It's there once you've made one.
- **Close it:** **OK**, a click elsewhere or closing the library keeps the new colour. **Only Cancel puts the old one back.** To go
  back to the old one and carry on, click **Before**.
- **"Hard to read on this background."** is a warning, in yellow. You can use the colour anyway.

An older version of the addon shows the usual pale yellow for a colour of your own, and keeps yours for the next update.

### Folders from the macro pack library

A folder you got with [Get packs](Get-Packs) shows whose it is in its details: "From the macro pack
library: End of Dragons by Chat Messages, version 2 (CC BY 4.0)". **Show in Get packs** opens the window
at that pack, and right-click the folder > **Check for updates** looks for a newer version
([Update a pack](Get-Packs#update-a-pack)). You can rename, move and change the folder like any other, and the
line stays.

![The details of a folder from the macro pack library](../images/pack-folder-details.png)

## Search

The **Search (Ctrl+F)** box above the tree finds folders and macros in a big library. Type part
of:

- a folder's or macro's **name**,
- the **text of a macro's lines**, or a whisper's **recipient**,
- a **hotkey**, like `ctrl+f1`,
- a macro's [note](Editing-Macros#note), or a [chain's](Chained-Macros#a-chains-note).

Case and accents don't matter: `cafe` finds `Café`. While you search:

- The tree shows only what matches, with the folders above each match opened. Matched text in a
  name is highlighted; a macro found by its lines, hotkey or note says "(found in its lines)",
  "(found in its hotkey)" or "(found in its note)". A matching folder shows everything inside it.
- A line above the tree counts the matches, or says nothing matches.
- Dragging, **Move up** and **Move down** are off, because the tree isn't complete. The trash bin
  isn't searched or shown.
- A selected item that no longer shows is unselected.

Click **x** next to the box, or press **Escape** in it, to clear the search: the whole tree is
back, with the same folders open and closed as before. **Ctrl+F** anywhere in the library window
puts the cursor in the box. Hotkeys don't fire while you type in it.

### Only what's active here

Under the search box, the checkbox shows only the macros your hotkeys and the quick menu would
use where you are now. Its label says where that is, for example **Only active in WvW on
Eternal Battlegrounds (38)** or **Only active in PvE on Queensdale (15)**, and it follows you as
you change maps. Folders with nothing active are hidden, and the line above the tree says how many
macros are active here. It works together with the search text, and the addon remembers it.
Like searching, it turns off dragging and **Move up** / **Move down** while ticked. (See
[Filters](Filters) for setting where a macro is active.)

![The library while searching, with a highlighted match](../images/search.png)

![The tree with Only active in ticked](../images/only-active-here.png)

## Right-click menu

Right-click any item in the tree for:

- **New folder inside** / **New macro inside** (folders)
- **Send now** (macros)
- **Duplicate** (macros): a copy right below it, without the hotkey, see
  [Editing macros](Editing-Macros#duplicate)
- **Favourite**: ticks or unticks it (folders, macros, chains, scheduled macros and schedule chains, up to 10 in all), see [Favourites and recently sent](Sending-Macros#favourites-and-recently-sent)
- **Show a button on the screen**: puts its [on-screen button](Sending-Macros#on-screen-buttons) there or takes it
  away (macros, folders and chains). It has a tick while the button is on. For a scheduled macro it opens or closes
  its [box](Scheduled-Macros#the-box-on-the-screen), or shows it again while it's hidden.
- **Rename**
- **Move up** / **Move down** (only with [**Arrange the library by hand**](#how-the-library-is-ordered)
  ticked, and not while [searching](#search)): one place up or down. On the
  first item in a folder, **Move up** takes it out of the folder, just above it (click again to
  keep climbing to the top level); **Move down** on the last item takes it out just below it.
  While the library is sorted A-Z they're greyed out; hover one to see why.
- **Move to...**: a window lists **Top level** and all your folders, with a search box. Pick
  one and click **Move** (or double-click it): the item goes to the end of that folder (or, while
  the library is sorted A-Z, to its place in it). Places
  it can't go (inside itself, too deep, a name already used there, where it is now) are greyed
  out; hover one to see why.
- **Move to chain...** / **Copy to chain...** (macros): put the macro, or a copy of it, into a
  chain (see [Chained macros](Chained-Macros#putting-macros-in-a-chain)).
- **Move to Scheduled...** / **Copy to Scheduled...** (macros): put the macro, or a copy of it, under
  **Scheduled** to give it times (see [Scheduled macros](Scheduled-Macros#making-a-scheduled-macro)).
- **Move to schedule chain...** / **Copy to schedule chain...** (macros): make it a stage of a
  [schedule chain](Schedule-Chains#adding-moving-and-copying-stages).
- **Make a chain from this folder** (folders): a new chain under **Chains** with a copy of every
  macro inside, in order; the folder isn't changed.
- **Export**: copy a [share code](Share-Codes) for Discord, save as a .json or .txt file, copy
  to the clipboard (see [Import and export](Import-and-Export)), or [share it with every player](Share-a-Pack)
- **Import into this folder...** (folders)
- **Sort contents A-Z** (folders; only with **Arrange the library by hand** ticked, it doesn't ask
  first), **Expand all inside**, **Collapse all inside** (folders)
- **Delete (to trash bin)**: moves it, and everything inside a folder, to the
  [trash bin](#trash-bin). If you turned the trash bin off, this is **Delete...**: it asks first,
  says how many folders and macros are inside, and can't be undone.

![The right-click menu of a folder](../images/tree-context-menu.png)

![The right-click menu of a macro](../images/macro-context-menu.png)

![The Move to... window](../images/move-to.png)

Right-click the **empty space** under the tree for **New folder at the top level**, **New macro
at the top level**, **New chain**, **New scheduled macro**, **New schedule chain**, **Expand all**, **Collapse all** and, with
**Arrange the library by hand** ticked, **Sort A-Z** (the same as the toolbar's buttons, but new items
go to the top level, a new chain to the top of Chains, a new scheduled macro to the top of
Scheduled and a new schedule chain to the top of Schedule Chains).

## Chains

Near the bottom of the tree, a light blue **Chains** entry holds your **chains**: lists of macros in
an order of your own, for things like a meta train. Right-click it for **New chain**, **New
folder for chains** or **Get packs...** ([ready-made chains](Get-Packs)). Macros in a chain have no hotkey, so they're only sent in order, when you
send them, one at a time, from the chain's small on-screen window (**Prev**, **Next** and a button
that sends the current step) or from the quick menu. Drag a macro onto a chain, or use **Move to
chain...** / **Copy to chain...**. See [Chained macros](Chained-Macros) for everything about
them, with a step-by-step example.

![The tree with Chains open: a folder of chains, a chain open with its macros, and the chain's details with its numbered list](../images/chains-tree.png)

## Scheduled

Between **Chains** and the trash bin, a pale green **Scheduled** entry holds your **scheduled macros**:
macros with times, like every 15 minutes in the evening, or Thursdays at 7:15 pm. **Open box** puts a small box on the screen
that reminds you when it's time, and your click sends the macro. Nothing is sent by itself. They have no
hotkey. Right-click the entry for **New scheduled macro**, **New folder** and **Cancel all...** (closes every
open box). Drag a macro onto it, or use **Move to Scheduled...** / **Copy to Scheduled...**. See
[Scheduled macros](Scheduled-Macros) for everything about them, with examples.

Its first entry, **Schedule Chains**, holds events made of stages, each with its own message, timer and count: see
[Schedule chains](Schedule-Chains).

![The tree with Scheduled open: a folder with two scheduled macros, each row with its schedule](../images/scheduled-tree.png)

## Trash bin

Deleted folders and macros go to the **Trash bin** at the bottom of the library tree, so a
mistake can be undone. You can also drag an item onto the bin. Its counter shows folders/macros:
**Trash bin (1/4)** is 1 folder and 4 macros, counting everything inside deleted folders.
The trash bin is never exported, and isn't imported from someone else's `macros.json`.

- Click an item in the bin to see what it is, when it was deleted (in your local time) and where from. Items in the
  bin can't be sent, edited or used by a hotkey, and don't show in the quick menu.
- **Restore** (button, or right-click the item): it goes back where it was. If its folder has
  been deleted since, you choose: **Recreate the folders** or **Put it at the top level**. If an
  item with the same name is already there, the restored one gets " (2)" added (a very long name
  is shortened so it fits).
- **Delete permanently...** removes one item for good. Right-click the bin > **Empty trash
  bin...** removes everything in it. Both ask first and can't be undone.
- Items stay in the bin until you restore them or empty it.
- To turn the bin off: the settings' **Library** tab (Trash bin), untick **Use a trash bin for
  deleted folders and macros**. Delete then asks first and removes items for good. Anything
  already in the bin stays there until you empty it.

![The trash bin opened, with an item selected](../images/trash-bin.png)

![The question where a restored item goes when its folder is gone](../images/trash-restore.png)

## How the library is ordered

The library is **sorted A-Z** by itself: at every level, folders come first and then macros (in
**Chains**, folders, then chains; **Scheduled** is like the library). Case and accents don't matter, and numbers go in number order:
"Boss 2" comes before "Boss 10". A new, renamed, moved or imported item takes its place on its
own, and the [quick menu](Sending-Macros#the-quick-menu-window) and the on-screen folder windows
show the same order. Never sorted: the macros inside a chain (they're in sending order), a
macro's lines, your pinned favourites, **Recently sent** and the trash bin.

To keep an order of your own, tick **Arrange the library by hand** in the settings' **Library**
tab, under **How macros look**. It's one setting for the whole library, and it's off by default.
Ticked, you can drag items to where you want them, use **Move up** / **Move down**, and the
toolbar's and the empty space's **Sort A-Z** and a folder's **Sort contents A-Z** are back:

- **Sort A-Z** in the toolbar (or the empty space's menu) asks first, in a **Sort A-Z?** window:
  "You have chosen to arrange the library by hand. Clicking this button could move folders and
  macros from where you set them. Is this what you want to do?" **Confirm** sorts the whole
  library and leaves the setting ticked; **Cancel** does nothing. A folder's **Sort contents A-Z**
  doesn't ask, as you picked it on that one folder.
- **Unticking** the setting asks in the same window. **Confirm** makes a
  [backup](Backups-and-Restore) of your library as it is (it counts as one of the copies kept,
  or a safety copy while backups are off) and then sorts it A-Z. To get your own order back, tick
  the setting again and restore that backup.

If you already had a library when this came in, it isn't reshuffled: one that was in A-Z order
(or empty, or only the Examples folder) is sorted from now on, and one in any other order keeps
it, with **Arrange the library by hand** ticked for you and a note at the top of **What's new**.
New installs start sorted.

![The Sort A-Z? window](../images/sort-az-ask.png)

![Arrange the library by hand, in the settings' Library tab](../images/settings-library-order.png)

## Drag and drop

Every row has a small dotted **grab handle** at the left edge of the tree. Drag an item by its
handle, or by its name, to move it:

- Drop it on the **middle of a folder** to put it inside that folder.
- Drop it **above or below an item** to place it next to that item.

While you drag, a line shows where the item will land, or a frame shows the folder it will go
into, and the tooltip says what the drop will do ("Into Raids", "Above Stack", "At the end of the
top level"). A move is refused if it would put a folder deeper than level 6, or if the target
already has an item with the same name: the tooltip tells you why. Drop an item on the **Trash
bin** to delete it (with the bin on).

Dragging is off while you [search](#search) or have **Only active...** ticked: the handles are
faded, and hovering one says what to clear.

While the library is [sorted A-Z](#how-the-library-is-ordered) (the default), the handles are
faded too, and their tooltip says to drag the row onto a folder and where the setting is. A row
still drags, but only **into** a folder or chain: drop it on a folder or chain row, or on the
empty space under the tree to put it at the top level. Dropping it on a macro is refused, and the
tooltip says why. The item takes its sorted place. With **Arrange the library by hand** ticked,
everything above applies.

![The tooltip on a faded grab handle while the library is sorted A-Z](../images/tree-grab-sorted.png)

![Dragging a macro by its handle, with the drop line and the tooltip](../images/tree-grab-handles.png)

## Toolbar

The buttons are in groups:

- **New**: a menu with **Macro** and **Folder** (they go into the selected folder; the line under
  the toolbar says which), **Paste a list...** (a macro from every line of a text you copied, see
  [Import and export](Import-and-Export#a-list-one-macro-per-line)), **Button** (a button on the screen for a macro or folder you have),
  **Chained macro** (a new chain under **Chains**, see [Chained macros](Chained-Macros)),
  **Scheduled macro** (a macro with times under **Scheduled**, see
  [Scheduled macros](Scheduled-Macros)) and **Schedule chain** (an event with stages, see
  [Schedule chains](Schedule-Chains)).
- **Expand all** / **Collapse all** (what's open stays open the next time you start the game, **Chains**, **Scheduled** and the
  **Trash bin** too), and **Sort A-Z** (only with **Arrange the library by hand**
  ticked, after asking: see [How the library is ordered](#how-the-library-is-ordered)): sorts
  every folder, folders first and then macros, each alphabetically. It sorts folders of chains
  too, but never the macros inside a chain.
- **Get packs**: ready-made macros and chains to add to yours (see [Get packs](Get-Packs)).
- **Import and export**: a menu with **Get packs...** too, **Import...**, **Export all**, **Export some...**
  and **Exports folder** (see [Import and export](Import-and-Export)).
- **Send log**: your last sends and what happened to each (see
  [Sending macros](Sending-Macros#send-log)).
- **Hotkeys**: every hotkey you've set, and what's wrong with it, if anything (see
  [All your hotkeys](Sending-Macros#all-your-hotkeys)).
- **?** (Help): a menu with **Report a problem** and **Suggest a feature**, which open a form here
  in the game (see [Reporting a problem](Reporting-a-Problem)), and links to the **FAQ**, the
  **Wiki** (this wiki) and **Discord Post**, which open in your web browser. **Discord Post** is
  this addon's post in the Community Addons forum on the Raidcore Discord: you need to be signed
  in to Discord and in that server. In full screen, the browser opens behind the game: switch to it
  with Alt+Tab.
- **The gear** (last): opens and closes the [Settings window](#settings).

When the window is too narrow, the buttons that don't fit continue on the next line.

![The toolbar's Help (?) menu open](../images/help-menu.png)

With nothing in the library yet, the tree says "No macros yet. Click New, then Macro, or add the
example macros in Settings." (**Add the example macros**, Library tab). With nothing selected,
the details pane says "Select a folder or macro, or make one with the New button."

## Settings

The addon's settings are on its page in **Nexus > Options > Chat Messages**, and also in
a **Chat Messages settings** window of its own, so you don't have to go through Nexus. Open it with:

- **the gear** at the end of the library's toolbar;
- the Quick Access menu: right-click the chat bubble icon and pick **Settings**;
- a key, if you set one for **Show/hide Chat Messages settings** in Nexus > Options > Keybinds
  (none by default).

Both show the same settings, in six tabs: a change in one shows in the other at once.

- **General:** **Open macro library**, **Take the tour**, **Show what's new after each update**,
  [Check my setup](Safety-and-Troubleshooting#check-my-setup), [Game keys](Game-Keys) and
  [Wait until I've finished typing in chat](Sending-Macros#waiting-until-youve-finished-typing).
  With Advanced options ticked, an **Advanced** section at the bottom has
  [**Clear a picture or file from my clipboard to send a pasted line**](Advanced-Options#clearing-the-clipboard).
- **Look and language:** [Text size](#text-size), [Pie UI's colours](#pie-uis-colours), the
  [Language](Languages), and your own language files.
- **Library:** [**Arrange the library by hand**](#how-the-library-is-ordered) (off by default),
  [channel names after macros](#channel-names), the [trash bin](#trash-bin),
  **Add the example macros**, the quick menu (**Recently sent**, the order of your pinned
  favourites, **Keep the quick menu open until
  I send a macro** (on by default) and **Close the quick menu after this many idle seconds** (0 =
  never): see [Sending macros](Sending-Macros#the-quick-menu-window)), and the map list the
  filters use. With Advanced options ticked, an **Advanced** section at the bottom has **Refresh
  map list**.
- **Backups** and **Restore:** see [Backups and Restore](Backups-and-Restore).
- **Advanced:** the [Advanced options](Advanced-Options) box, and where the options behind it show up.

The tabs are framed boxes at the top; the selected one is filled and joins the line under them.
They stay at the top while you scroll: only the tab's contents scroll, and each tab remembers how
far down you were. The addon's version, its build, and the links to
this project and to [ArenaNet's macro policy](ArenaNet-Policies) are at the end of every tab,
under a line. **Licences**, under them, opens the licences of the open source code and fonts built
into the addon, in a window in the game.
Each tab is split into titled sections. Where a setting has a longer explanation, hover the grey
**(?)** after it: the explanation opens beside or below the mouse cursor, never under it, at any
interface size and with any mouse contrast setting (this goes for all of the addon's tooltips).

<!-- screenshot: tooltip-cursor.png (docs/screenshots.md) -->
> 📷 *Screenshot to come: a (?) tooltip beside the big cursor, at a large interface size.*

The window uses the addon's text size; Nexus' page keeps Nexus' font.
The window remembers where you put it and how big it was.

![The gear in the library's toolbar, and the Settings window](../images/settings-window.png)

![The Licences window](../images/licences.png)

## Text size

The **Text size** dropdown (in the settings' **Look and language** tab: the gear at the end of the toolbar)
sets how big the text is in all of this addon's windows: the library, the Import window, the
quick menu, the Settings window and their tooltips. Nexus' own options page isn't changed.

- The sizes are the fonts Nexus provides, shown with their size in pixels, for example
  "Default (15 px)", "Nexus font (20 px)" and "Nexus large font (24 px)". How many there are
  depends on Nexus.
- The addon starts with **Nexus font**, the size Nexus' own text uses. Pick **Default** for
  smaller text, or a bigger one.
- Open windows grow or shrink to match, and stay on screen.
- Long text wraps at the edge of the window. Buttons that don't fit move to the next line. If a
  name is too long for the tree, scroll it sideways.
- Your choice is saved in `settings.json` and used again next time.

![The library at a large text size, with the Text size dropdown open in the settings](../images/text-size.png)

## Pie UI's colours

[Pie UI](https://github.com/PieOrCake/pie_ui) is another Nexus addon, with themes of its own. If
you use it, tick **Use Pie UI's colours in this addon's windows** in the settings' **Look and
language** tab (*Colours*). This addon's windows (the library, the quick menu, the Settings
window and the others) then take the colours of the theme you picked in Pie UI, and change when
you change it there. It's off by default: like other addons, this one uses Nexus' look.

- Only the colours change, not the text size or anything you send. Channel colours, folder
  colours and the yellow and red warnings stay as they are.
- The addon's page in Nexus > Options, Nexus' own windows and other addons aren't changed.
- You can tick it before Pie UI is installed. A grey line under it says when Pie UI isn't
  loaded; the windows keep Nexus' look until it is.

<!-- screenshot: pie-ui-theme.png (docs/screenshots.md) -->
> 📷 *Screenshot to come: the library and the Settings window in a Pie UI theme.*

## Dimmed macros

Macros that aren't active where you are right now (see [Filters](Filters)) are shown dimmed.
They still work with **Send now**. A macro that's dimmed with "(advanced option)" in grey after
its name is linked to a text file while [Advanced options](Advanced-Options) are off: it can't be
sent anywhere until you turn them on.

Hover over a macro for a moment to see its lines, each with its channel (and its note, in grey,
above them), the same preview as in the [quick menu](Sending-Macros#quick-menu).

![A macro's lines shown on hover in the library](../images/tree-preview.png)

A folder whose own filter (or a folder above it) is off here
is dimmed too, with everything inside it. A folder with a filter shows it after its name, like
`Roaming  [WvW, 2 maps]`.

## Channel names

A macro takes the colour of its first line's channel. To see its channels in words too, tick
**Show each macro's channels after its name** in the settings' **Library** tab. Each macro then
shows them in grey after its name, in line order and each once, for example `[Squad]`,
`[Party + Say]`, `[Squad broadcast]` or `[W: Name]` (after three, "+ 2 more"). The quick menu
shows them after the name too. It's off by default.

![The library with channel names after the macros](../images/channel-tags.png)

## Credits

- The library is modelled on [Chat Shorts](https://github.com/agaertner/bhm-chat-macros), the [Blish HUD](https://www.blishhud.com)
module by Nekres; the chat channels' colours
  and the length limit on names are facts learnt from it. No code was copied.
- The example chain's facts come from the [Guild Wars 2 Wiki](https://wiki.guildwars2.com/) (GNU FDL 1.3; facts only, no wiki text
  copied).
- [Pie UI's colours](#pie-uis-colours) use the cross-addon API that
  [PieOrCake](https://github.com/PieOrCake) publishes.
