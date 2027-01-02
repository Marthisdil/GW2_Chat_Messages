# Sending macros

There are several ways to send a macro. All of them type the lines into chat the same way. Two of
them, a [hotkey](#hotkeys) and the [quick menu](#quick-menu):

![Clip: a macro gets a hotkey, then the same macro is found in the quick menu](../images/clip-hotkey-quick-menu.gif)

The clip opens the quick menu with a key, which you set yourself in Nexus > Options > Keybinds.
Without one, right-click the chat bubble icon.

## Send now

**Send now**, next to the macro's name at the top of the editor (or in a macro's right-click
menu), sends it straight away.
It always works, even where the macro's [filters](Filters) say it isn't active.

The editor shows the progress ("Preparing...", "Sending line 2 of 3...") and the result under
its name.

<!-- screenshot: send-status.png (docs/screenshots.md) -->
> 📷 *Screenshot to come: the status line after Send now.*

### Preview

**Preview**, next to **Send now**, shows how your lines will read in chat, without sending anything:

- each line as the game's chat shows it, in the game's colours, with
  [placeholders](Placeholders) filled in: `[P] You: I'll wait for you at the gate`. It always says
  **You**; other players see your character's name there;
- under it, small and grey, what's typed for it: `/p I'll wait for you at the gate`. For a whisper
  that's `/w Name`, then Tab, then the message; for a squad broadcast (when you can
  broadcast), just the message, in the broadcast box. One to a subgroup reads `[Squad] Subgroup: ...`.

Hover a line for its number and channel. Some lines read a little differently:

- **Current** lines have no tag and are white: they go to whichever channel your chat is on.
- **Emotes** (`/e waves hello`) read "You waves hello", without a tag, as in chat.
- **Commands** like `/wave` say "(a chat command: the game shows its own text)".
- **Reply** says "the last player who whispered you": the addon can't know who that is.

The tags (`[P]`, `[Squad]`) are the English client's. It leaves out what the addon doesn't know or
show: the time, your guild's tag, "Commander" and the map in WvW.

It runs the same checks as a real send. If one fails (a line too long once filled in, a whisper
with no recipient, a placeholder that can't be filled in), the error window says why, exactly as
Send now would, and nothing is shown.

For a macro that [sends one line at random](Editing-Macros#send-one-line-at-random), it lists
every line and says one of them is sent.

The preview stays under the buttons until you change the macro's lines, pick another macro or
click **Close preview**. `{random}` and the time are filled in again when you really send, so
they can differ. `{map}` only uses map names the addon already knows: the first time on a map,
the preview may ask you to try again in a moment while the name is looked up.

![The preview under Send now](../images/send-preview.png)

## Hotkeys

Each macro can have its own hotkey. In the macro editor, open **Hotkey and favourite**, click
**Set...** (or **Change...**) next to **Hotkey:** and press the key you want.

- You can add **Ctrl**, **Alt** or **Shift**. **Mouse 3** (middle), **Mouse 4** and **Mouse 5**
  work too, but only together with Ctrl, Alt or Shift (for example **Ctrl+Mouse 4**): on their
  own they're often dodge or a skill, so they'd send the macro by accident.
- Escape cancels. **Clear** removes the hotkey.
- Not allowed: left and right mouse buttons, Escape, a modifier key on its own, plain Mouse 3/4/5,
  and plain Tab, Enter, Space or Backspace.
- **Why never the left or right mouse button?** Not even with Ctrl, Alt or Shift. You click them
  all the time (to move the camera, target, use the UI), and in GW2 Ctrl+click and Shift+click
  already do things: they put chat links into chat and target or call targets. A macro on them
  would go off by accident, so the addon refuses them as a safety measure.
- A plain mouse hotkey set with an older version of the addon is kept but **doesn't work any
  more**: the tree shows it as `[Mouse 4: off, needs Ctrl/Alt/Shift]` and the editor in red.
  Click **Change...** to set a new one.
- **The key still does its normal job in game.** The addon only listens; it never blocks a key.
  Pick a key you don't use in game. Plain letters and numbers get a warning, because they're
  usually game keys; adding Ctrl, Alt or Shift is safer.
- **Game keys and Nexus keybinds:** if the key you press is a game key or a Nexus keybind, a
  pop-up says what uses it, for example `F1 is "Profession skill 1" in your game keys (from Nexus,
  2026-02-24)`, with **Use it anyway** and **Pick another key**. The hotkey is only saved after
  **Use it anyway**. The editor then keeps a yellow line under the hotkey (red for a Nexus keybind
  that keeps the key, because then the hotkey never fires). The addon reads your game keys from
  your saved bindings or Nexus' copy of them, and the Nexus keybinds from Nexus' file, only ever
  reading them: see [Game keys](Game-Keys). The first time you click **Set...**, a pop-up shows
  how to save your bindings in the game. Without either file it uses GW2's default keys and says
  so (`In GW2's default keys, F1 is "Profession skill 1"`).
- **A key that never arrives:** if **Set...** keeps waiting after you press a key, something
  ahead of the addon is using that key and doesn't pass it on: Nexus, another addon, or another
  program's shortcut (an overlay, a voice chat, your graphics card's software). After about a
  second the error window says so, and names the Nexus keybind when it's one: look for that key
  in Nexus' **Options > Keybinds**, your other addons' settings and those programs, or pick
  another one.
- **Another program's Windows shortcut:** some programs take a key for themselves as a Windows
  shortcut, and then Windows never passes it to the game at all, so the addon can't tell which
  key you pressed. If **Set...** still waits a few seconds after you pressed a key, a yellow line
  says so: find the program that uses it (an overlay, a voice chat, your keyboard's or graphics
  card's software) and change its shortcut, or try another key. A hotkey that's already set and
  becomes another program's shortcut gets a red line under it ("(another program uses the key)"
  on the section's title), and [Check my setup](Safety-and-Troubleshooting#check-my-setup) lists
  it. The addon checks this by asking Windows for the key for an instant (never while you hold
  that key or its Ctrl, Alt or Shift), then letting it go; it never presses anything. Some
  programs take keys in a way Windows can't report: then only the **Set...** hint shows.
- Hotkeys don't fire while you're typing in chat or in any text box, or outside gameplay
  (loading screens, character select).
- A hotkey only sends a macro that's **active where you are** (see [Filters](Filters)). So two
  macros can share a key if they're never active in the same place, for example one for WvW and
  one for PvE.
- If a key is set on two macros that are both active, it sends nothing and shows an alert. The
  editor warns you about this ("Also set on: ...").
- If a hotkey send fails, a Nexus alert says why, since the library may be closed, and the
  [error window](Safety-and-Troubleshooting) opens (without taking focus) with the details.

![The hotkey row waiting for a key after Set...](../images/hotkey-press.png)

![The hotkey row with the yellow note saying what the key does in the game](../images/hotkey-game-key.png)

![The red line under a hotkey that a Nexus keybind keeps](../images/hotkey-nexus-key.png)

![A macro's hotkey row](../images/hotkey-set.png)

### All your hotkeys

The **Hotkeys** window lists every macro that has a hotkey. Open it with **Hotkeys** in the library's
toolbar, or in the Quick Access menu (right-click the chat bubble icon).

![The Hotkeys window: two macros on the same key, one without a problem and one on a game key](../images/hotkeys-window.png)

- Each row has the key, the macro, its folder, the channels it sends to and where it works (its own
  [filter](Filters) and its folders' together; **Nowhere** when they never meet). Macros in the trash
  bin aren't listed.
- Click a column to sort by it, and again to turn the order around. Click a row to open its macro in the
  library. Point at a row to read what a narrow column cuts off.
- **Problems** are under the row, in the same words as in the macro editor. Red means that the hotkey
  sends nothing, at least in some places: another macro active in the same place has it, a Nexus keybind
  keeps the key, another program uses it as a Windows shortcut, or it's a mouse button without Ctrl, Alt or
  Shift. Yellow means that the key does something else too: a game key, or a Nexus keybind that lets it
  through (see [Game keys](Game-Keys)).
- **Only problems** leaves out the rows without one.
- **Copy as text** copies what the window shows, in the same order, one hotkey a line:
  `Ctrl+1  Stack on tag  [Squad broadcast]  WvW`. It's for a guild note or to print. A whisper is only
  called "Whisper", without the name. The problems aren't copied.

The window only reads what you've set: to change a hotkey, click its row.

### Cooldown

> **Advanced option:** only with **Advanced options** ticked on the addon's options page; see
> [Advanced options](Advanced-Options). While it's off, a
> cooldown you set is kept but ignored.

In the editor's **Advanced** section at the bottom, **Cooldown:** sets how many seconds the hotkey waits before it sends that
macro again: 0 (off, the default) up to 600 (10 minutes).

- It counts from when the macro was last sent, **from anywhere**: a hotkey, the quick menu, an
  on-screen button or **Send now**.
- **Only the hotkey waits.** Send now, the quick menu and on-screen buttons don't wait for it,
  because you picked the macro on purpose.
- The first press during the cooldown shows one Nexus alert, for example `Say: cooldown, wait
  3 s.`; more presses during the same cooldown are ignored without an alert.
- While it runs, the editor shows how long is left, for example `(12 s left)`.
- If the send failed, there's no cooldown, so you can try again.
- Even with no cooldown, a hotkey ignores presses for **1 second** after its macro was sent, so
  a bouncing key or a double press doesn't send it twice.
- The cooldown is saved with the macro and comes along in exports. The time left isn't saved:
  after a reload, the hotkey works at once.

<!-- screenshot: hotkey-cooldown.png (docs/screenshots.md) -->
> 📷 *Screenshot to come: the Cooldown row with "(12 s left)".*

## Quick menu

![The quick menu with a macro's line preview](../images/quick-menu.png)

The quick menu shows your library, so you can pick a macro with the mouse.

- **Right-click the chat bubble icon** in the Nexus bar, for the version with nested menus, or
- set a key for **Open Chat Messages quick menu** in Nexus > Options > Keybinds, to open it as a
  **window** (see [The quick menu window](#the-quick-menu-window)).

It lists only the macros that are active where you are, and hides folders with none. Macros are
coloured by channel, show their hotkey, and preview their lines when you hover over them (with
the macro's [note](Editing-Macros#note) in grey above them, if it has one). The
bottom item opens or hides the library.

### The quick menu window

The right-click menu on the chat bubble icon is unchanged: nested menus that close after a click.
The menu you open with its **key** is a window:

- **It opens at the mouse pointer**, always fully on the screen (pulled left or up near the
  edges). While you turn the camera (the pointer is hidden), it opens where the game left the
  pointer.
- **Press the key again to close it.**
- **A thin strip at the top drags it.** It never leaves the screen. The rows and the background
  don't drag it.
- **Keep it here:** a check box at the top, beside the addon's name. Ticked, the menu opens at the
  remembered spot every time, and dragging it moves that spot. Unticked (the default), it opens at
  the pointer. The spot is kept relative to the screen size, so after a resolution or window size
  change it's in the same relative place, fully visible.
- **Folders open in place:** click a folder and an indented list opens under it, like the library
  tree (no sub-menu). It stays open while you click elsewhere. All folders start closed the next
  time the menu opens. A favourite folder under **Favourites** opens in place too.
- **Height:** at most about 60% of the screen. Then the list scrolls inside the window, while the
  strip, **Keep it here**, the search box and **Open macro library** stay put.
- **Your keys:** while the window is open, and until you click its search box, your game keys and
  macro hotkeys work as normal.

What the window lists is the same as the right-click menu: Favourites (pinned first), Recently
sent, the search box, the folders and, after them, a light blue **Chains** row (see
[Chains in the quick menu](#chains-in-the-quick-menu)) and a pale green **Scheduled** row (see
[Scheduled macros in the quick menu](#scheduled-macros-in-the-quick-menu)).

**When it closes.** Two settings in the settings' **Library** tab, under **Quick menu**, decide:

- **Keep the quick menu open until I send a macro** (on by default). On, the window stays open
  through clicks anywhere, opening folders and searching, and closes after you send one macro (or
  when a macro is held by [Wait until I've finished typing in chat](#waiting-until-youve-finished-typing)).
  A send that's refused (the error window says why) leaves it open. Off, a click outside the
  window (on the game world or on another window) closes it too. The click still reaches the game
  or the window you clicked.
- **Close the quick menu after this many idle seconds:** 0 to 120, and **0 means never** (the
  default). Idle means no click, scroll or typing in the window. It works with keep-open on or off.

Either way, it also closes when you press its key again, on **Escape** while it has focus (after
you clicked in it; after a click on the game or another window, Escape is the game's again), when
you change map, and when you switch to another program. Clicking a
folder, **Keep it here** or **Open macro library** never counts as a send.

![The quick menu window with the strip and Keep it here at the top, and folders opened in place](../images/quick-menu-window.png)

![The settings' Quick menu part, with the tooltip about keeping the menu open](../images/quick-menu-settings.png)

### Favourites and recently sent

Above the folders, the quick menu lists:

- **Favourites:** what you marked as a favourite, in library order, on **every map**, whatever the
  filters: folders, macros, [chains](Chained-Macros), [scheduled macros](Scheduled-Macros) and
  [schedule chains](Schedule-Chains). Mark one with the **Favourite** box (in its details on the
  right), or right-click it in the library > **Favourite** (click again to unmark it). Favourites have a `*` after their name in the library.
  - A favourite that isn't [active where you are](Filters) is **faded**. Clicking it still sends
    it; its hotkey still follows its filters.
  - A favourite **folder** opens as a sub-menu in the right-click menu, and in place in the
    window, with everything inside it, whatever the filters (what isn't active here is faded).
  - A favourite **chain** shows its current step, like `Battle in Tarir: 2/6 Pylons`. A click sends
    that step and leaves the chain on it. If that step isn't set for this map, the row is faded and
    does nothing.
  - A favourite **scheduled macro** or **schedule chain** shows its time at the right. A click only
    opens its box on the screen: nothing is sent.
  - You can have up to **10** favourites, all kinds together. To mark another,
    untick one first: the addon tells you if you try.
  - **Pin to Favourites:** a pinned favourite sits at the top of the list, above the others, in
    the order you choose, with a small pin at its left. Right-click an entry in the quick menu
    (a favourite, a recently sent macro, a folder, a chain, a scheduled macro, or a search result) >
    **Pin to Favourites**, or tick the **Pin to Favourites** box next to **Favourite** in its details. Pinning also ticks **Favourite**, and unticking **Favourite** unpins it.
    Right-click a pinned entry for **Unpin** (it stays a favourite), **Move up** and
    **Move down**; the settings' **Library** tab, under **Quick menu**, lists the pinned with
    grab handles to drag them into order. The limit stays 10 in all: with 10 taken, **Pin to
    Favourites** is greyed out. A pinned item inside a favourite folder is listed on its own too,
    and a pinned one that isn't active where you are is faded like any favourite.
- **Recently sent:** the macros you sent last, newest first, from anywhere (a hotkey, the quick
  menu, an on-screen button or Send now). What you send from a chain, a schedule chain or a scheduled
  macro isn't listed here, and neither is a favourite. It shows 5 by default; set 0 to 10, or
  **Clear the list**, in the settings' **Library** tab, under **Quick menu** (**Recently sent in the quick
  menu**). The list is kept when you restart the game.

Recently sent only shows macros that are active where you are. Both lists show macros and folders with
their folders in brackets, and deleted macros drop out. What you export or import isn't a favourite (or pinned) on the other side:
favourites are your own.

![The quick menu with Favourites and Recently sent above the folders](../images/quick-menu-favourites.png)

![The quick menu with pinned favourites, and the right-click menu on one](../images/quick-menu-pinned.png)

![The quick menu's Favourites with a pinned chain, a schedule chain and a scheduled macro](../images/quick-menu-pinned-chains.png)

![The settings' list of pinned favourites, with a row being dragged](../images/pinned-settings-list.png)

**Searching the menu:** type in the box at the top to swap the folders for a flat list of the
macros active here that match (by name, line text, whisper recipient, hotkey or
[note](Editing-Macros#note)), each with its
folders in brackets. Click one, or use the keyboard: the first one you can send is highlighted,
**up** and **down** move the highlight, and **Enter** sends the highlighted one and closes the menu. In the
window and in the right-click menu, click the box first to type. The box is
empty again each time the menu opens. While you type in it, your keys (arrows and Enter included)
go to the box, never to the game.

![The quick menu with a search typed and its flat result list](../images/quick-menu-search.png)

**Chains found by search:** the search also finds your [chains](Chained-Macros) by their **name
only**. They're listed under a **Chains** heading after the matching macros. **Enter never sends a
chain** and the arrow keys skip them: click the chain to send its current step. (It's too easy to
press Enter out of habit at the end of a search.) [Scheduled macros](Scheduled-Macros) are found the
same way, under a **Scheduled** heading, and so are [schedule chains](Schedule-Chains): click one to open its box, which sends nothing.

### Chains in the quick menu

After the folders, a light blue **Chains** row opens your [chains](Chained-Macros) (in place in the
window, a sub-menu in the right-click menu), with their folders. A chain's row reads like
`Meta formups: 2/4 Formup: Tangled Depths` (the chain, its step and its current macro) in the
macro's channel colour. A click sends the current step and closes the menu, and **never moves the
chain**: use its on-screen window's **Next** for that. Hover a row to see the lines it will send
and the chain's list of steps. Only chains with a step active where you are are listed; when the
current step isn't set for this map, the row is faded and does nothing. See
[Chained macros](Chained-Macros#the-quick-menu).

### Scheduled macros in the quick menu

After **Chains**, a **Scheduled** row opens your [scheduled macros](Scheduled-Macros) with their
folders. Each row shows its schedule or, while its box is open, what the box shows ("next in 4:12") and
a tick. All of them are listed, on every map; one that isn't set for where you are is faded. **A click only opens the box
on the screen**, and never sends (one without a schedule is greyed). Your [schedule chains](Schedule-Chains) are in a
**Schedule Chains** folder, first in the list.

## On-screen buttons

A macro or a folder can have a small button on the screen, so you can send a macro with one click
or open a folder's list, without opening the library or a menu.

- **Turning one on:** tick **Show a button on the screen** in the macro editor's **Hotkey and
  favourite** section, next to **Favourite** and **Pin to Favourites** (a folder's details have it
  too), or right-click the macro or folder in the library and
  pick it there. A small button appears near the middle of the screen, and each new one a little lower and
  to the right. You can have up to 50. Untick the box and the button goes; its place is
  remembered for when you tick it again. Ticking one while all the buttons are hidden shows them
  all again. You can also use **New** > **Button** in the library's toolbar: it opens a list of
  your folders and macros with a search box (the library's search rules). One that already has a
  button is marked "(has a button)". Picking one without a button ticks its box for you; picking
  one that has a button never makes a second one, and shows the buttons again if they're all
  hidden. Either way the library then selects that item, so you can see its ticked box.

![The New > Button picker with a search typed and one item marked "has a button"](../images/button-picker.png)

- **Look:** a macro's button has a thin bar in its first line's channel colour, then the macro's
  name (cut with "..." if it's long: the tooltip shows it in full). A folder's button has a small
  folder shape in the folder's colour, then its name. The size follows the text size setting.
- **A macro's button:** a click sends the macro, like **Send now**, with every check the same
  (with [Wait until I've finished typing in chat](#waiting-until-youve-finished-typing) on, it
  waits for chat). The [send log](#send-log) shows it as **On-screen button**. A second click
  within a second of the last send is ignored, so a double click sends once; the hotkey
  [cooldown](#cooldown) doesn't apply to clicks. A click while another macro is sending is ignored,
  and macro buttons are faded while a macro sends. A macro that
  [sends one line at random](Editing-Macros#send-one-line-at-random) works too: each click picks a
  line.
- **Hover a button** to see the full name, the macro's note (in grey) and the lines it sends with
  their channels, as they're typed. A random-line macro lists
  every line under "One of these, at random:". A folder's tooltip says "Click to see what's in
  it.".
- **A folder's button:** a click opens a window right beside the button (on the right, or on the
  left when there's no room), always fully on the screen, and it can't be dragged. It lists what's
  in the folder like [the quick menu window](#the-quick-menu-window) does: only macros that are
  active where you are, sub-folders open in place (click to open; they stay open), and a blocked
  macro greyed with "(advanced option)". Click a macro to send it and the window closes. It also
  closes when you click its button again, open another folder button's window, click anywhere
  outside it, change map, or switch to another program. It's at most about 60% of the screen
  tall, then it scrolls. There's no idle timer.
- **Moving and locking:** while a button is unlocked, a small dotted grip on its left drags it
  (a [chain's window](Chained-Macros#the-chain-window-on-the-screen) can also be dragged by its
  title row). A click on the button itself always sends and never drags. A button can't leave the screen, and
  its place is kept relative to the screen size, so after a resolution or window size change it's
  in the same relative place. **Right-click** a button for **Lock** (hides the grip, so it can't be
  moved) or **Unlock**, **Hide this button** (unticks the box) and **Open in the library** (opens
  the library with it selected).
- **Faded and greyed buttons:** a macro that isn't set for this map or game mode (see
  [Filters](Filters)) is faded, and a click does nothing. A folder with nothing active here is
  faded and opens nothing. A button whose macro or folder is in the trash bin, deleted, or (with
  **Advanced options** off) linked to a text file is greyed, and its tooltip says why. Restore
  it from the trash bin (see [The macro library](The-Macro-Library)) and the button comes back.
  For a macro that's gone, right-click its button > **Hide this button** to remove it.
- **Hidden and shown:** the buttons are hidden during loading screens, character select and
  cutscenes. To hide or show them all, set a key for **Show/hide on-screen buttons** in Nexus >
  Options > Keybinds (it has no key until you set one), or use **Hide on-screen buttons** /
  **Show on-screen buttons** in the chat bubble icon's right-click menu (it's there while at least
  one button is ticked, or you have a [button box](Button-Boxes)). This is kept after a restart.
- **Your keys and the mouse:** a click on a button never reaches the game, and the buttons never
  take your keys. Only a click that **starts** on a button sends: if you drag on the game world
  (turning the camera) and let go over a button or a row, nothing is sent. Nothing sends by
  itself: one click, one macro.

**A chain's window:** a [chain](Chained-Macros) can have a window too (tick **Show a button on the
screen** in its details, or use **New** > **Button**): the chain's name and step, a button that
sends the current step, and **Prev** and **Next** buttons that move along the chain without
sending. It's moved, locked and hidden like any on-screen button, and a click only counts when it
starts on the button. Every button and mouse-over of it is described in
[Chained macros](Chained-Macros#the-chain-window-on-the-screen).

**A scheduled macro's box** is another small window: it reminds you when the macro is due, with a
button to send it. It can be moved, locked and hidden like an on-screen button, and counts toward the
50. See [Scheduled macros](Scheduled-Macros#the-box-on-the-screen). A [schedule chain](Schedule-Chains#the-box) has one box for all
its stages.

**A button box** holds many buttons as coloured squares in one small window. Make one with **New** > **Button box...** and
drag your buttons into it, scheduled macros' boxes too: see [Button boxes](Button-Boxes). Its squares count toward the 50 too.

On-screen buttons aren't an [advanced option](Advanced-Options): they work the same with
**Advanced options** on or off. Exports leave them out.

![A few on-screen buttons: a macro's with its channel bar and grip, a locked one, a folder's, and a faded one, with a tooltip](../images/screen-buttons.png)

![The right-click menu of an on-screen button](../images/screen-button-menu.png)

![A folder button's window open beside it, with a sub-folder opened in place](../images/screen-button-folder.png)

## One at a time

Only one macro is sent at a time. A trigger that comes in while a macro is still being sent is
ignored (the [send log](#send-log) lists it).

## Broadcast as a lieutenant

Lieutenants can send squad broadcasts too, but the game only tells addons who the **commander**
is. So if you're a lieutenant, say it yourself: tick **I'm a lieutenant: broadcast too** in the
settings' **General** tab, under **Sending macros**. Your lines with **Broadcast** ticked then go
out as broadcasts, to the whole squad or to
[one subgroup](Editing-Macros#broadcast-to-a-subgroup).

- **Tick it only while you're a lieutenant.** If the broadcast box doesn't open, the macro isn't
  sent, and the error says to untick it.
- It's off again each time you start the game, so you can't forget it.
- As the commander you don't need it.

![The setting in the General tab, with its tooltip](../images/lieutenant-setting.png)

## Waiting until you've finished typing

Normally a macro you send while the game's chat box is open (you're typing) isn't sent: the
addon tells you "A text box is open in game". With **Wait until I've finished typing in chat**
ticked (settings, **General** tab, **Sending macros**; off by default), it waits instead and goes
out once you're done:

- It's for **Send now**, the **quick menu**, and **on-screen buttons** (chain windows and
  the boxes of scheduled macros and schedule chains too).
  **Hotkeys never wait**: while you type, their
  keys are letters going into chat, so they're ignored as before.
- The wait starts when you **close chat**. The macro goes out after the delay you set next to
  the checkbox, **2 to 10 seconds** (2 by default). If you open chat again, switch to another
  window, or a loading screen comes up during the delay, the delay starts over once you're back.
- A small box shows the waiting macro, `"Say hello": waiting for chat to close...`, then the
  countdown, `"Say hello": sends in 2 s`, with **Cancel**. It starts at the top centre of the
  screen; drag it anywhere and it stays there.
- **It isn't sent**, and an alert says why, if you **change map** while it waits, if it's **still
  waiting after 60 seconds** (chat stayed open, or you were away), or if you delete the macro.
  **Cancel** and turning the setting off drop it too, without an alert.
- The game only tells addons that *a* text box of its own is open, not which one: typing in
  another one (the Trading Post's search, for example) counts as chat too.
- **One at a time:** while one macro waits, starting another with **Send now** or the quick menu
  is refused ("... is waiting for chat. Cancel it first."), and hotkeys and on-screen button
  clicks are ignored.
- When it's due, everything is checked again, as for any send: the game in front, in
  gameplay, chat closed. What goes out is the macro as it is then, so an edit you make while it
  waits counts. Send now still ignores the macro's filters, as always.
- The [send log](#send-log) shows it as **Waiting for chat**, then **Sent** with how long it
  waited ("Sent 1 line. (Waited 7 s for chat.)"), or **Not sent** with the reason.

![The waiting box with its countdown and Cancel](../images/chat-wait-box.png)

![The Sending macros setting in the General tab, with its tooltip](../images/chat-wait-setting.png)

## Send log

"Did my hotkey fire?" The **Send log** window lists your last 50 sends since the game started,
newest first. Open it with **Send log** in the library's toolbar, in the Quick Access menu
(right-click the chat bubble icon), or in the error window after a macro couldn't be sent.

Each row has the time, the macro, how you started it (**Send now**, **Hotkey** with its key,
**Quick menu**, **On-screen button**, or **Scheduled box** and **Scheduled box, Start** for a
[scheduled macro's](Scheduled-Macros) or [schedule chain's box](Schedule-Chains)), its channels and what happened. A schedule
chain's stage is named with its chain ("WvW rally: Form Up"):

- **Sent** (green): every line went out (for a macro that sends one line at random: which line,
  like "Sent line 3 of 5").
- **Failed** (red): it stopped part-way, and why (for example "Line 2: chat didn't open").
- **Refused** (yellow): it never started, and why (a text box was open, the game window wasn't
  focused, an advanced option is off...).
- **Ignored** (grey): a hotkey press or an on-screen button click that didn't start anything, because
  another macro was still being sent or [waiting for chat](#waiting-until-youve-finished-typing),
  or you did it again within a second; for a hotkey, also because its cooldown wasn't over. The same press repeated shows once, as
  "Ignored x3".
- **Waiting for chat** (grey): held until you've finished typing; it changes to **Sent**,
  **Failed** or **Not sent** (yellow, with the reason: you cancelled it, changed map, chat was
  open too long...).
- **Skipped** (grey), **Missed** (yellow) and **Cancelled** (grey): a [scheduled macro](Scheduled-Macros#send-log)
  that wasn't sent, because you clicked **Skip**, didn't answer in time, or closed its box, with the
  time it was due. A macro's missed turns in a row show once, as "Missed x3".

A hotkey pressed while a text box is open (chat, or a box in the addon) goes to that box, so it
isn't listed.

If you ticked [clearing the clipboard](Advanced-Options#clearing-the-clipboard) and a pasted line
did it, the entry ends with "Clipboard cleared (a picture)." (or "a file", or "something that isn't
text").

**Copy to clipboard** copies the list for a bug report, and **Clear** empties it. It's kept only
until the game closes, and what your lines say is never kept: only the macro's name and its
channels (whispers without the name).

<!-- screenshot: send-log.png (docs/screenshots.md) -->
> 📷 *Screenshot to come: the Send log window with a few sends.*

## While a macro is sent

- Don't type or press keys until it's done. If you open chat yourself, click away or press
  Escape, the macro stops with a message.
- Don't hold Shift, Ctrl, Alt or the Windows key: the addon waits briefly for them to be
  released, and otherwise doesn't send.

See [Safety and troubleshooting](Safety-and-Troubleshooting) for the messages you may see.
