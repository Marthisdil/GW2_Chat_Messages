# Chained macros

A **chain** is a list of macros in an order of your own, kept under **Chains** in the
[library](The-Macro-Library). It's made for things like a meta train: a series of messages to the
squad or your guilds that you send one after another, each when you're ready for it.

Nothing in a chain is sent by itself. Every macro in it is sent only when you send it, like any
other macro.

> **Not in this update:** the small on-screen window that steps through a chain with **Prev**,
> **Next** and **Start over** and a step counter, remembering which step you're on, and the
> quick menu's Chains entry come in a later update. For now you build and keep chains in the
> library and send their macros from there with **Send now**. **New** > **Chained macro** in the
> toolbar is still greyed out: its tooltip tells you to right-click **Chains** and pick **New
> chain**.

Chains aren't behind [Advanced options](Advanced-Options): they work the same with the box off and
on.

## The Chains node

At the bottom of the library tree, just above the [trash bin](The-Macro-Library#trash-bin), is a
light blue **Chains (N)** entry (N is how many chains you have). It can't be renamed,
moved or deleted.

- Select it to see what chains are, with **New chain** and **New folder for chains** buttons.
- Right-click it for **New chain**, **New folder for chains**, **Sort contents A-Z**, and
  **Expand all inside** / **Collapse all inside**.
- The empty space under the tree's right-click menu has **New chain** too.

Inside Chains you can have folders (to group chains, for example one per community or per meta),
chains in those folders or at the top, and each chain's macros in order. A chain shows as
`Name  (chain, N)`, with N its macros.

<!-- screenshot: chains-tree.png (docs/screenshots.md) -->
> 📷 *Screenshot to come: the tree with Chains open: a folder of chains, a chain open with its macros, and the chain's details with its numbered list.*

### Levels

The Chains node counts like the top level of the library. The folders inside it and the chain
itself share the usual 6 levels: a chain at the top of Chains is level 1, and a chain inside five
folders is level 6.

## Making chains and folders

- **New chain** (in the Chains node's menu or buttons, or from the empty space under the tree)
  asks for a name and adds an empty chain, inside the selected folder of chains or at the top.
- **New folder for chains** adds a folder to group chains. Library folders can't be moved into
  Chains, and folders of chains can't be moved into the library.
- Rename, Move up, Move down, Move to... and Delete work as for folders (see the
  [right-click menu](The-Macro-Library#right-click-menu)). **Sort contents A-Z** on Chains or on
  a folder of chains sorts the folders and chains, but never the macros inside a chain, because
  their order is the point.

## Putting macros in a chain

- **Drag** a macro from the library onto a chain, or above or below a macro that's already in it.
- Right-click a macro > **Move to chain...**: a window lists only Chains. Pick the chain and click
  **Move**.
- Right-click a macro > **Copy to chain...**: the same window, but the macro is copied to the end
  of the chain and the original stays where it is. If the chain already has a macro with that
  name, the copy is named "Name (2)".
- Right-click a library folder > **Make a chain from this folder**: a new chain at the top of
  Chains with a copy of every macro in the folder and in its sub-folders, in order. The folder
  isn't changed.

<!-- screenshot: move-to-chain.png (docs/screenshots.md) -->
> 📷 *Screenshot to come: the Move to chain... window.*

### What a macro loses on the way in

A chain's macros are only sent in the chain's order, so a macro that goes **into** a chain gives
up what could send it out of order:

- its hotkey,
- its cooldown,
- its favourite mark and pin,
- its on-screen button (it's hidden).

If the macro has any of these, a pop-up asks **Move it into the chain?** and lists what goes. The
**Move to chain...** window shows the same lines above its **Move** button. Moving the macro out
to the library later doesn't bring them back. A macro with none of them goes in without a
question. **Copy to chain...** leaves the original untouched, so it asks nothing.

<!-- screenshot: chain-move-popup.png (docs/screenshots.md) -->
> 📷 *Screenshot to come: the "Move it into the chain?" pop-up listing what the macro loses.*

## The order

The macros of a chain are in the order you send them. Change it by dragging a macro up or down
inside the chain, or with **Move up** / **Move down** in its right-click menu: they stop at the
chain's ends. A chain's details show its macros in a numbered list.

## What a chain's macro can do

A macro in a chain has the ordinary [editor](Editing-Macros#the-editor): lines and channels,
filters, a note, and Raw text and a text file link when Advanced options are on. It has **no
hotkey, no cooldown, no favourite and no on-screen button**, so it can never be sent out of
order. **Send now** and **Preview** work in the library as usual (see
[Sending macros](Sending-Macros)).

<!-- screenshot: chain-macro-editor.png (docs/screenshots.md) -->
> 📷 *Screenshot to come: a chain's macro in the editor, with no Hotkey section.*

Taking a macro back out of a chain, by dragging it or with **Move to...**, makes it an ordinary
library macro again, with nothing given back.

### Filters and colours

Chains and folders of chains can have a [filter](Filters#filters-on-folders) (game modes and
maps) and a colour, like folders. Everything inside follows, and each macro's own filter adds to
it. So a chain limited to WvW is dimmed in PvE, with all its macros.

## Search, Recently sent and favourites

- The library's [search box](The-Macro-Library#search) finds the macros in chains too; they show
  under Chains.
- Favourites and pinning aren't offered for chains or their macros.
- The quick menu's **Recently sent** shows a macro sent from a chain as `Chain name: macro`.

## The trash bin

- A deleted **chain** goes to the [trash bin](The-Macro-Library#trash-bin) with its macros, shown
  as `Name (chain, N inside)`, and **Restore** brings it back whole.
- A macro deleted **from a chain** shows "(from a chain)" in the bin, and **Restore** puts it back
  into its chain at its old place (or at the end if that place is gone).
- If its chain is gone, a pop-up offers **Recreate the chain** or **Put it at the library's top
  level**.

## Import and export

Exports carry chains and folders of chains: the **Export** window lists a **Chains** heading. The
import preview lists them under a **Chains** heading too. Imported chains always go to the top of
Chains and are never merged into one you have: a taken name gets " (2)". A macro imported into a
chain loses its hotkey. Importing a whole library puts its chains in a folder of the same name
under Chains. Blish HUD and Chat Shorts imports make no chains. See
[Import and export](Import-and-Export).

## Saved files and older versions

Chains are saved in `macros.json` under a new `"chains"` section (see
[Files and data](Files-and-Data)). While you have chains, the file is saved in a newer format, so
an older version of the addon opens your library **read-only**: you can still send your macros,
but changes there aren't saved, and your chains are never lost. Update the addon to edit again.
Once you've deleted every chain and emptied them from the trash bin, older versions can edit
the library again.

An export with chains in it is in the newer format too: an older version imports its macros
and folders, with a warning, and leaves the chains out.
