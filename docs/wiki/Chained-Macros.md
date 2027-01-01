# Chained macros

A **chain** is a list of macros in an order of your own, kept under **Chains** in the
[library](The-Macro-Library). It's made for things like a meta train: a series of messages to the
squad or your guilds that you send one after another, each when you're ready for it. A small
window on the screen shows the chain's **current step**: one button sends it, and **Prev** and
**Next** move along the chain.

Nothing in a chain is sent by itself, and nothing moves by itself. Every message goes out only
when you click a button, like any other macro: one click, one macro. A chain's macros can't have
hotkeys, so they can never be sent out of order by accident.

Chains aren't behind [Advanced options](Advanced-Options): they work the same with the box off and
on.

**On this page:** [How it works](#how-it-works-in-one-minute) -
[The Chains node](#the-chains-node) - [Making chains](#making-chains-and-folders) -
[Putting macros in a chain](#putting-macros-in-a-chain) - [The order](#the-order) -
[A chain's note](#a-chains-note) -
[What a chain's macro can do](#what-a-chains-macro-can-do) -
[The current step](#the-current-step) - [The chain window](#the-chain-window-on-the-screen) -
[Keys for Prev and Next](#keys-for-prev-and-next) -
[The quick menu](#the-quick-menu) - [Walk-through](#walk-through-the-battle-in-tarir-chain) -
[Waypoint chat links](#waypoint-chat-links) - [Filters and colours](#filters-and-colours) -
[Search and Recently sent](#search-the-send-log-and-recently-sent) -
[The trash bin](#the-trash-bin) - [Import and export](#import-and-export) -
[Saved files](#saved-files-and-older-versions)

## How it works in one minute

![Clip: a chain's window moves from its first step to its last with Next, then starts over](../images/clip-run-a-chain.gif)

1. Make a chain and put macros in it, in the order you'll need them (**New** > **Chained
   macro**).
2. Tick **Show a button on the screen** on the chain. A small window appears in the game.
3. The window's big button sends the **current step**. It never moves on by itself: when you're
   ready for the next message, click **Next**, then the big button.
4. **Prev** goes back, and on the last step **Start over** goes back to the first. Neither
   sends anything.

## The Chains node

At the bottom of the library tree, just above the [trash bin](The-Macro-Library#trash-bin), is a
light blue **Chains (N)** entry (N is how many chains you have). It can't be renamed,
moved or deleted.

- Select it to see what chains are, with **New chain** and **New folder for chains** buttons.
- Right-click it for **New chain**, **New folder for chains**, **Get packs...** (see
  [Get packs](Get-Packs)), **Sort contents A-Z** (only with **Arrange the library by hand** ticked), and **Expand all inside** / **Collapse all inside**.
- The empty space under the tree's right-click menu has **New chain** too.

Inside Chains you can have folders (to group chains, for example one per community or per meta),
chains in those folders or at the top, and each chain's macros in order. A chain shows as
`Name  (chain, N)`, with N its macros. The row of a chain's current step ends with
"(current step)".

![The tree with Chains open: a folder of chains, a chain open with its macros, and the chain's details with its numbered list](../images/chains-tree.png)

### Levels

The Chains node counts like the top level of the library. The folders inside it and the chain
itself share the usual 6 levels: a chain at the top of Chains is level 1, and a chain inside five
folders is level 6.

## Making chains and folders

- **New** > **Chained macro** (the library's toolbar) asks for a name ("New chain name:", the
  suggestion is "New chain") and adds an empty chain. It goes into the folder of chains that's
  selected, or the folder that holds the selected chain or chain macro, and otherwise at the top
  of **Chains**. The new chain is selected, and its **Show a button on the screen** box isn't
  ticked yet. Hover **Chained macro** in the menu for a reminder. If the selected folder of chains
  is already at level 6, an error window says so.
- **New chain** (in the Chains node's menu or buttons, or from the empty space under the tree)
  does the same.
- **New chain inside** (right-click a folder of chains, or the button in its details) adds one to
  that folder.
- **New folder for chains** adds a folder to group chains. Library folders can't be moved into
  Chains, and folders of chains can't be moved into the library.
- Rename, Move up, Move down, Move to... and Delete work as for folders (see the
  [right-click menu](The-Macro-Library#right-click-menu)). The folders and chains under Chains are
  [sorted A-Z](The-Macro-Library#how-the-library-is-ordered) like the library's folders (with
  **Arrange the library by hand** ticked, you order them yourself, and **Sort contents A-Z** on
  Chains or on a folder of chains sorts them). The macros inside a chain are never sorted,
  because their order is the point.

![The "New chain name:" pop-up after New > Chained macro](../images/chain-new-name.png)

## Putting macros in a chain

- With a chain selected, **New macro inside** (in its details) adds a new macro at the end of it.
  With a chain or one of its macros selected, **New** > **Macro** does the same.
- **Drag** a macro from the library onto a chain, or above or below a macro that's already in it.
- Right-click a macro > **Move to chain...**: a window lists only Chains. Pick the chain and click
  **Move**.
- Right-click a macro > **Copy to chain...**: the same window, but the macro is copied to the end
  of the chain and the original stays where it is. If the chain already has a macro with that
  name, the copy is named "Name (2)".
- Right-click a library folder > **Make a chain from this folder**: a new chain at the top of
  Chains with a copy of every macro in the folder and in its sub-folders, in order. The copies lose
  the same things as below. The folder isn't changed.

![The Move to chain... window](../images/move-to-chain.png)

### What a macro loses on the way in

A chain's macros are only sent in the chain's order, so a macro that goes **into** a chain gives
up what could send it out of order:

- its hotkey,
- its cooldown,
- its favourite mark and pin,
- its on-screen button (it's hidden),
- its squares in [button boxes](Button-Boxes) (they're removed),
- **Send one line at random**: in a chain, all its lines are sent.

If the macro has any of these, a pop-up asks **Move it into the chain?** and lists what goes. The
**Move to chain...** window shows the same lines above its **Move** button. Moving the macro out
to the library later doesn't bring them back. A macro with none of them goes in without a
question. **Copy to chain...** leaves the original untouched, so it asks nothing (its
window says so when the copy won't send one line at random).

![The "Move it into the chain?" pop-up listing what the macro loses](../images/chain-move-popup.png)

## The order

The macros of a chain are in the order you send them. Change it by dragging a macro up or down
inside the chain, or with **Move up** / **Move down** in its right-click menu: they stop at the
chain's ends. This works whether or not **Arrange the library by hand** is ticked: the library's
A-Z order never touches a chain's macros. A chain's details show its macros in a numbered list.

## A chain's note

A chain's details have a **Note** section, like a [macro's](Editing-Macros#note): what the chain is
for, when the meta starts, who it's for. Type in its box (click the section's header to
fold it away). It's never typed into chat. You see it in grey when you hover the chain's title or main button in
[its window](#the-chain-window-on-the-screen), or its row in the [quick menu](#the-quick-menu),
and the library's search finds it ("(found in its note)"). It can have up to 10 lines and 1000
bytes, and it's exported and imported with the chain. Folders of chains have no note.

![A chain's details with its Note section open and a two-line note](../images/chain-note.png)

## What a chain's macro can do

A macro in a chain has the ordinary [editor](Editing-Macros#the-editor): lines and channels,
filters, a note, and Raw text and a text file link when Advanced options are on. It has **no
hotkey, no cooldown, no favourite and no on-screen button**, so it can never be sent out of
order. (The whole chain can be a [favourite](#the-quick-menu) and have a button.) It has no **Send one line at random** either: a step always sends all its lines. **Send
now** and **Preview** work in the library as usual (see
[Sending macros](Sending-Macros)) and **never move the chain**.

![A chain's macro in the editor, with Make this the current step in its header and no Hotkey section](../images/chain-macro-editor.png)

Taking a macro back out of a chain, by dragging it or with **Move to...**, makes it an ordinary
library macro again, with nothing given back.

## The current step

Every chain has a **current step**: the macro the chain's button and the quick menu send next.
A new chain starts on step 1.

**What moves it** (and nothing else does):

- **Next** and **Prev** on the [chain window](#the-chain-window-on-the-screen), and **Start over**
  there (on the last step, or in its right-click menu).
- **Start over** in the chain's details (greyed while it's already on step 1): back to the first
  macro, nothing is sent.
- **Make this the current step**: in a chain macro's editor header, next to **Send now** and
  **Preview**, and in the macro's right-click menu in the tree. It's faded (and ticked in the
  menu) when the macro already is the current step. Nothing is sent.

**What doesn't move it:** sending. The chain window's big button, the quick menu, a pinned chain and
**Send now** all send a macro and leave the chain where it is (**Preview** sends nothing). So
you can send the same step again, and clicking **Next** is always your own decision.

**Where you see it:** the current step's row in the library tree ends with "(current step)"; the
chain's details number its macros, mark the current one with "(current step)" and show a grey
"Step 2/4" beside **Start over**; and the chain window and the quick menu show the counter too.

**What it survives:** the step is kept across map changes and restarts (a meta train crosses
maps). If you reorder the chain, the step stays on the same macro. If you **delete** the current
macro, or move it out of the chain, the step goes to the macro that's now in its place (the next
one), or to the new last one if it was the last. A chain in the **trash bin** keeps its step, so
**Restore** brings it back to where you left it.

![A chain's details: the numbered list with "(current step)", Start over, the grey "Step 2/4" and the Show a button on the screen box](../images/chain-details.png)

## The chain window (on the screen)

Select a chain and tick **Show a button on the screen** in its details or its right-click
menu (or pick it from **New** > **Button**: chains are listed under a **Chains** heading, as "(chain)"; a folder of
chains only groups them and can't be picked). A small window appears near the middle of the
screen, each new one a little lower and to the right. It's the same kind of window as an
[on-screen button](Sending-Macros#on-screen-buttons): it counts toward the limit of 50, it's
hidden during loading screens, character select and cutscenes, and the **Show/hide on-screen
buttons** key and the chat bubble's **Hide on-screen buttons** hide it too. Untick the box and it
goes; its place is remembered.

A chain can be a square in a [button box](Button-Boxes) instead. A click on the square opens the same window beside the
box, without the grip and without **Lock** and **Hide this button** in its right-click menu: it moves with the box, and
another click on the square tucks it away.

Hover the box for what it does: "Puts this chain's window on the screen: its main button sends
the current step, Prev and Next move along the chain. Drag it by the grip on its left; right-click
it to lock it, start over, hide it or find it here."

```
 ⋮ Example: Battle in Tarir  2/6       <- the title row: the chain's name and the step
 ┃     Pylons: split up       ┃        <- the main button: the current step's macro
 [< Prev]              [Next >]        <- on the last step: [< Prev] [Start over] [Next >]
```

The main button spans the whole window with the macro's name in the middle, **< Prev** is at the
bottom left and **Next >** at the bottom right. The window is as wide as the chain's longest
step, so it doesn't change size while you step through, and **Prev** and **Next** stay where your
mouse expects them.

![The chain window for Example: Battle in Tarir on step 2/6, with the main button's tooltip open](../images/chain-window.png)

### Every part of the window

| Part | Click | Mouse over |
|---|---|---|
| **Title row**: the chain's name, cut to fit, a little space, and the step, like "2/6" | **Drag** it to move the window, like the grip (only while the window is unlocked). A click alone does nothing. | The current step's tooltip (below), with "The chain's name and its step. Right-click for Start over." While two or more chain windows are shown, the one the [Prev and Next keys](#keys-for-prev-and-next) move has its name underlined in light blue, and its tooltip says "The Prev and Next keybinds move this chain." |
| **Main button** (the whole width, its name centred): the current step's macro, with a thin bar in its first line's channel colour (a chain with no macros shows "No macros yet") | **Sends the current step's macro**, with every check a normal send has (see below). **It never moves the chain**: to send the next step, click **Next** first. | "Chain: *name*", the [chain's note](#a-chains-note) (grey, if it has one), "Step 2 of 6: *macro name*", the reason it can't send (if any), the macro's note (grey) and every line with its channel, then the chain's titles and "Click to send this step. It stays on this step: Next moves on." and "Drag the grip on its left or its title to move it. Right-click for more." |
| **< Prev** (bottom left) | Goes back one step. Nothing is sent. | The macro it would go back to, with its lines (and a note if that macro isn't set for this map or can't be sent), the titles, and "Click to go back to this step. Nothing is sent." |
| **Next >** (bottom right) | Moves on one step. Nothing is sent. | The macro it would move to, with its lines, the titles, and "Click to move on to this step. Nothing is sent." |
| **Start over** (only on the **last** step of a chain of two or more, between Prev and Next) | Goes back to step 1. Nothing is sent. | Step 1's macro and lines, and "Click to go back to the first step. Nothing is sent." |
| **The grip** (the dotted strip on the left, only while the window is unlocked) | Drag to move the window (it can't leave the screen). The title row drags it too. | "Drag to move the button." Right-click it for the window's menu too. |

![The mouse over Next, with the next step's macro and its lines, and the numbered list of titles](../images/chain-window-next-tooltip.png)

**The tooltips' list of titles.** Every tooltip ends with the chain's macros numbered in order,
the current one marked "(you are here)": up to 20 around the current one, with "..." when there
are more. So you can see where you are, and check the macro Prev or Next would take you to,
before you click. The lines in the tooltips are shown the way **Preview** shows them, with their
channels (up to 30).

### Prev, Next and Start over: greyed out

- **Prev** is **greyed** on the first step. Hover it: "This is the chain's first step."
- **Next** is **greyed** on the last step. Hover it: "This is the chain's last step: Start over
  goes back to the first." The chain **stops** on the last step; it never wraps round by itself.
- **Start over** only appears on the last step, in the middle between **Prev** and **Next** (a
  chain with one macro has none).
- **Prev, Next and Start over work whatever the current step can do:** even when the current macro
  isn't set for this map (so a commander can set the step before arriving) and while another macro
  is sending. They never skip a step because it's inactive here: a step that isn't set for this
  map is still a step.

### The main button: dimmed, greyed, faded

- **Dimmed** (clicking does nothing): the current macro isn't set for this map or game mode. The
  chain's own [filter](Filters) adds to the macro's, so a chain limited to Auric Basin is dimmed
  everywhere else. The tooltip says "Not set for this map or game mode: the button doesn't send
  here."
- **Greyed**: the current macro can't be sent because it's [linked to a text file](Advanced-Options)
  while **Advanced options** is off. The tooltip says why. Turn the box on, or unlink the macro.
- **Faded** while a macro is being sent.
- A chain in the **trash bin** shows its window greyed: "It's in the trash bin: restore it to use
  this button." One that's gone for good is greyed as missing; use **Hide this button** to remove
  it.

**Sending** from the main button works exactly like **Send now**: the same checks and refusals, a
click within a second of the last send is ignored, [Wait until I've finished typing in
chat](Sending-Macros#waiting-until-youve-finished-typing) applies, and one macro is sent at a
time (a click while another macro is sending is ignored).

### The right-click menu

Right-click anywhere on the window (the title row, the main button, **Prev**, **Next**, **Start
over** or the grip) for:

| Item | What it does |
|---|---|
| **Start over** | Goes back to step 1, sending nothing. Greyed on step 1. |
| **Lock** / **Unlock** | **Lock** hides the grip so the window can't be moved; **Unlock** brings it back. |
| **Hide this button** | Unticks the chain's **Show a button on the screen** box: the window goes. |
| **Open in the library** | Opens the library with the chain selected. |

![The chain window on its last step: Next greyed, Start over between Prev and Next, and the right-click menu open](../images/chain-window-last-step.png)

![The chain window dimmed outside its map, with the tooltip saying "Not set for this map or game mode"](../images/chain-window-dimmed.png)

### Your keys and the mouse

A click on the window never reaches the game, and the window never takes your keys. **Every button
only acts when the mouse press also started on it**: if you drag on the game world to turn the
camera and let go over **Prev**, **Next**, **Start over** or the main button, nothing happens,
with the left or the right mouse button. The same goes for the title row: a drag that started on
the game world never moves the window. Nothing is sent by itself.

## Keys for Prev and Next

You can step through a chain with keys of your own: set them in **Nexus > Options > Keybinds**,
in this addon's list, as **Chained macros: previous step** and **Chained macros: next step**
(Nexus has no sections for an addon's keybinds, so the two names start alike to stay together).
Neither has a key until you set one.

- They do what **< Prev** and **Next >** do: move one step, **sending nothing**. To send the step,
  click the main button. On the first step the previous-step key does nothing, and on the last
  step the next-step key does nothing (there's no key for **Start over**).
- **Which chain they move:** the chain window you used last: the one whose button you last
  clicked (main button, **Prev**, **Next** or **Start over**), dragged, or turned on with **Show a
  button on the screen**. With only one chain window on the screen, they move that one. With
  several and none used yet since the game started, they move nothing until you click one.
- With two or more chain windows shown, the one the keys move has its name **underlined in light
  blue**.
- They only work while the chain's window is on the screen: not while it's hidden (its box
  unticked, **Show/hide on-screen buttons**, loading screens, character select, cutscenes), and
  never while the game's chat box is open, so a key typed into a message doesn't move a chain.
- They're Nexus keybinds, so they work like the addon's other keybinds; the chain's macros still
  can't have hotkeys of their own.

![Two chain windows, the one the keys move underlined, with its title's tooltip](../images/chain-windows-keys.png)

<!-- screenshot: chain-keybinds.png (docs/screenshots.md) -->
> 📷 *Screenshot to come: the two chain keybinds in Nexus > Options > Keybinds.*

### The send log

A send from the window shows in the [send log](Sending-Macros#send-log) as **On-screen button**.
The log names every macro of a chain as "Chain name: macro", whichever way it was sent.

## The quick menu

The [quick menu](Sending-Macros#quick-menu) (the window opened by its key, and the chat bubble
icon's right-click menu) has a light blue **Chains** row after the folders. In the window it opens
in place; in the right-click menu it's a sub-menu. Inside are your folders of chains (open them the
same way) and the chains.

- **Only chains with a step active here are listed.** A chain whose macros are all set for other
  maps is hidden, and so is a folder of chains with none, and the **Chains** row itself.
- A chain's row reads like `Meta formups: 2/4 Formup: Tangled Depths`: the chain's name, the step
  counter and the current macro, in the colour of that macro's first line.
- **A click sends the current step** and closes the menu, as after any send. It never moves the
  chain. If the current step isn't set for this map (while other steps are), or it can't be sent,
  the row is faded and does nothing.
- **Hover** it for the chain's tooltip (the chain's note, the step, the macro's lines, the numbered titles with
  "(you are here)") and "Click to send this step. It doesn't move the chain: use its on-screen
  window's Next."
- There's no **Prev** or **Next** in the menu: they're on the chain's window.
- **Keep a chain at the top:** right-click its row > **Pin to Favourites**, or tick **Favourite** or **Pin to
  Favourites** in the chain's details. It's then listed under
  [Favourites](Sending-Macros#favourites-and-recently-sent) on every map, with the same row and the same
  click. Where its current step can't be sent, the row is faded and does nothing. Its macros and folders of
  chains can't be favourites.
- **Searching the menu** finds chains by their **name only** (case and accents don't matter). They
  show under a **Chains** heading after the macros that match, active here, up to 30. **Enter
  never sends a chain**, and the arrow keys skip them: only a **click** sends. (This is on purpose:
  it's too easy to press Enter out of habit at the end of a search.) Enter still sends the
  highlighted ordinary macro.

![The quick menu with its Chains row open: a folder of chains and two chains, one with its tooltip](../images/quick-menu-chains.png)

![The quick menu with a chain's name typed in the search: the Chains heading and the found chain](../images/quick-menu-chain-search.png)

## Walk-through: the Battle in Tarir chain

This builds a chain for **Battle in Tarir**, the Auric Basin meta event, from scratch. All of it
happens in one zone, so it makes a good first chain. A finished copy, **Example: Battle in Tarir**,
comes with the addon's [starter library](The-Macro-Library#the-examples-folder): look at it to
check your own. (Add it back any time with **Add the example macros** on the addon's page in Nexus
options.) For the event's timer and details, see the GW2 wiki's
[Battle in Tarir](https://wiki.guildwars2.com/wiki/Battle_in_Tarir) and
[Auric Basin](https://wiki.guildwars2.com/wiki/Auric_Basin) pages.

**The event, in short.** It runs in Auric Basin, in these phases: **Defending Tarir** (help
the four outposts, Northwatch, Eastwatch, Southwatch and Westwatch, by their pylons), **Trial by
Fire** (each outpost has a challenge that picks champions for an enchanted armor), and **Battle in
Tarir** (destroy the vines at Tarir's north, east, west and south entrances and slay the four
octovines; after one octovine dies, the other three must die within 2 minutes or they regain
health), then a short rest. The chain has one message for each moment you'd speak up.

### Step 1: make the chain

1. Open the library. Click **New** > **Chained macro**.
2. The name pop-up asks "New chain name:". Type `Example: Battle in Tarir` (use a different name
   such as `My Battle in Tarir` if you want to keep the starter copy untouched: two chains at the
   same level can't have the same name) and confirm.
3. The chain appears under **Chains**, selected: `Example: Battle in Tarir  (chain, 0)`.

### Step 2: add the six macros

With the chain selected, click **New macro inside** in its details. A name pop-up asks for the
macro's name; type it and confirm. The macro is selected and starts with one empty line to
**Current**. In the editor:

- open the line's channel dropdown and pick **Squad**,
- click the message box and type or paste the text,
- leave **Broadcast** unticked (a broadcast only works while you're the squad's commander; a
  normal squad message works for everyone in the squad).

Then select the chain again and click **New macro inside** for the next one. Make these six, in
this order. The text in square brackets is a waypoint chat link (see [below](#waypoint-chat-links)):
type or paste it just as shown.

| # | Macro name | Squad line |
|---|---|---|
| 1 | **Formup** | `Auric Basin meta (Tarir) starts soon! Join the squad at Forgotten City [&BMYHAAA=].` |
| 2 | **Pylons: split up** | `Defending Tarir: split up and help all four outposts! North [&BN0HAAA=] East [&BGwIAAA=] South [&BAIIAAA=] West [&BAYIAAA=]` |
| 3 | **Trial by Fire** | `Outposts done! Trial by Fire: win the outpost challenges for an enchanted armor. The octovines come next.` |
| 4 | **Octovines: pick a gate** | `Battle in Tarir: pick a gate and stay there! North [&BN0HAAA=] East [&BGwIAAA=] South [&BAIIAAA=] West [&BAYIAAA=]` |
| 5 | **Kill timer** | `First octovine down! The other three must fall within 2 minutes, or they heal back up.` |
| 6 | **Thanks** | `Tarir is saved! Thanks for coming, everyone.` |

Each line has to fit the game's 199-character limit; the counter under the box tells you. Use
**Preview** to see each line as it would be sent, and select the chain to see them numbered in its
details. The order is the sending order: if it's wrong, drag a macro up or down, or use **Move
up** / **Move down**.

![The finished example chain in the library, its six macros in order, and the chain's details](../images/chain-example.png)

![A new chain's macro in the editor, its line going to Squad](../images/chain-build-step.png)

### Step 3: limit it to Auric Basin

Select the chain (not a macro), and open **Where it's active** in its details. Under **Maps**,
type `Auric` in the map search and click **Auric Basin** (id 1043) in the list. Now the chain, and
so everything in it, is only active in Auric Basin: its window is dimmed anywhere else, and the
quick menu doesn't list it elsewhere. (See [Filters](Filters).)

### Step 4: put its window on the screen

In the chain's details, tick **Show a button on the screen**. The chain window appears near the
middle of the screen with the title `Example: Battle in Tarir  1/6` and the big button **Formup**.
Drag it by the dotted grip on its left to where you want it, then right-click it > **Lock** so you
can't move it by accident. Hover the big button to review the line it will send.

### Step 5: running the meta

Stand in Auric Basin. The window is bright there (and dimmed anywhere else). Then:

| When | Do this | The window shows |
|---|---|---|
| The meta is about to start and you're gathering the squad | Click the big button. It sends **Formup**. | 1/6, Formup |
| You're ready for the next message | Click **Next** (nothing is sent). | 2/6, Pylons: split up |
| **Defending Tarir** begins | Click the big button: **Pylons: split up**, with the four outposts' waypoints as links. | 2/6 |
| The outposts are done | **Next**, then the big button: **Trial by Fire**. | 3/6 |
| The challenges are over and the octovines are next | **Next**, then the big button: **Octovines: pick a gate**, with the gates' waypoints. | 4/6 |
| The first octovine dies | **Next**, then the big button: **Kill timer**. | 5/6 |
| The event is won | **Next**, then the big button: **Thanks**. | 6/6: **Next** is greyed and **Start over** appears |
| Ready for the next run | Click **Start over**. | 1/6 |

Things to know while you run it:

- The big button **never moves on by itself**. If you want to say a step again (the squad missed
  it), just click the big button again; the step stays put.
- Pressed **Next** too early? Click **Prev**. Hover **Prev** or **Next** first to see what the
  step says before you go there.
- Want to prepare? The step is remembered, so you can set it before the event, even in another
  zone: use **Next** on the window (it works while the window is dimmed), or **Make this the
  current step** on a macro in the library.
- You can also send the current step from the [quick menu](#the-quick-menu): open it, open
  **Chains**, and click the chain's row (`Example: Battle in Tarir: 3/6 Trial by Fire`). A search
  for `tarir` finds it too, but only a click sends it.

## Waypoint chat links

A **chat link** is a short code in square brackets, like `[&BMYHAAA=]`. When it's in a chat message,
the game shows it as a name that players can click: a **waypoint** link shows the waypoint's name
(in each reader's own language) and clicking it shows the waypoint on the map, so the squad knows
exactly where to meet. The addon sends a link as typed text, so it works like one you made in game.

The example chain uses these waypoint links, all in Auric Basin:

| Link | Waypoint |
|---|---|
| `[&BMYHAAA=]` | Forgotten City Waypoint |
| `[&BN0HAAA=]` | Northwatch Waypoint |
| `[&BGwIAAA=]` | Eastwatch Waypoint |
| `[&BAIIAAA=]` | Southwatch Waypoint |
| `[&BAYIAAA=]` | Westwatch Waypoint |

**Getting a link for another waypoint:** open the map in game, find the waypoint, and link it into
chat the way the game lets you, then copy the code (the part in square brackets) out of the chat
box. The GW2 wiki page of a waypoint lists its chat link, too. Paste the code into a macro's
message box. A link counts toward the 199-character limit with all its characters.

## Filters and colours

Chains and folders of chains can have a [filter](Filters#filters-on-folders) (game modes and
maps) and a colour, like folders. Everything inside follows, and each macro's own filter adds to
it. So a chain limited to WvW is dimmed in PvE, with all its macros, and its window is dimmed too.
![The quick menu's Favourites with a pinned chain, a schedule chain and a scheduled macro](../images/quick-menu-pinned-chains.png)

A chain whose macros are **all** inactive where you are is left out of the quick menu, unless it's a favourite.

## Search, the send log and Recently sent

- The library's [search box](The-Macro-Library#search) finds chains (by name or
  [note](#a-chains-note)) and the macros in them too; they show under Chains.
- The quick menu's search finds chains by name (see [The quick menu](#the-quick-menu)).
- The quick menu's **Recently sent** doesn't list what you send from a chain. To keep a chain at hand, make it a
  [favourite](#the-quick-menu).
- The [send log](Sending-Macros#send-log) names a chain's macro "Chain name: macro".

## The trash bin

- A deleted **chain** goes to the [trash bin](The-Macro-Library#trash-bin) with its macros, shown
  as `Name (chain, N inside)`, and **Restore** brings it back whole, on the step it was on.
- A macro deleted **from a chain** shows "(from a chain)" in the bin, and **Restore** puts it back
  into its chain at its old place (or at the end if that place is gone).
- If its chain is gone, a pop-up offers **Recreate the chain** or **Put it at the library's top
  level**.
- Deleting the chain's current macro moves the step to the next macro (or the new last one).

## Import and export

Ready-made chains for meta events and world bosses: [Meta chain packs](Chain-Packs). The [Get packs](Get-Packs)
window adds them, and other players' chains, without leaving the game.

Exports carry chains and folders of chains: the **Export** window lists a **Chains** heading. The
import preview lists them under a **Chains** heading too. Imported chains always go to the top of
Chains and are never merged into one you have: a taken name gets " (2)". A macro imported into a
chain loses its hotkey. A chain's [note](#a-chains-note) comes along as it is. Importing a whole library puts its chains in a folder of the same name
under Chains. Blish HUD and Chat Shorts imports make no chains. The step and the on-screen window
are yours: they aren't exported. See [Import and export](Import-and-Export). A chain can also be
shared as one line of text, without its notes: see [Share codes](Share-Codes).

## Saved files and older versions

Chains are saved in `macros.json` under a `"chains"` section; the current step of each chain is
in `settings.json` (`"chain_positions"`); see [Files and data](Files-and-Data). While you have
chains (and a new library has one from the start, the example chain), the library is saved in a
newer format, so an older version of the addon opens it **read-only**: you can still send your
macros, but changes there aren't saved, and your chains are never lost. Update the addon to edit
again. Once you've deleted every chain and emptied them from the trash bin, older versions can
edit the library again.

An export with chains in it is in the newer format too: an older version imports its macros
and folders, with a warning, and leaves the chains out.

## Credits

The example chain's steps and waypoints come from the [Guild Wars 2 Wiki](https://wiki.guildwars2.com/)'s Auric Basin and Battle in
Tarir pages (GNU FDL 1.3; facts only, no wiki text copied).
