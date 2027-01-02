# Quick start guide

This page takes you from installing the addon to sending your first macro, with a hotkey, the
quick menu, an on-screen button, a chain and a scheduled macro. It shows the **default setup** (the **Advanced
options** box off). Each step ends with a link to the full page if you want more.

## 1. Install it

1. Install [Nexus](https://raidcore.gg/Nexus) and start the game once.
2. Install **Chat Messages** from the addon library in Nexus. Or download
   `GW2_Chat_Messages.dll` from the
   [latest release](https://github.com/Marthisdil/GW2_Chat_Messages/releases/latest) and copy it
   into `<GW2>\addons\`.
3. Start the game. A chat bubble icon appears in the Nexus bar.

![The chat bubble icon in the Nexus bar](../images/nexus-quick-access.png)

4. In **Nexus > Options > Game Keybinds**, check that your **Chat** key is set to the same key as
   in the game. The addon opens chat with it. (Set **Squad Broadcast** too if you're a commander
   and want broadcast lines.)

More: [Installation](Installation).

## 2. Open the library and look at the examples

Left-click the chat bubble icon. The first time, the library opens by itself with an **Examples**
folder and offers a short tour. The tree is on the left, and the details of what you select are on
the right.

![The macro library with the Examples folder](../images/starter-library.png)

Click a macro in **Examples** to see how it's made. Nothing is sent until you choose to: none of
the examples has a hotkey.

More: [The macro library](The-Macro-Library), [the Examples folder](The-Macro-Library#the-examples-folder).

## 3. Make a folder and a macro

1. Click **New** > **Folder**, type a name and confirm. A folder can hold folders (up to 6 levels)
   and macros.
2. With the folder selected, click **New** > **Macro**, type a name and confirm. The new macro
   goes into the selected folder.
3. In the editor, type your message in the first line. It goes to **Current** (the chat tab that's
   open in game): open the channel dropdown to pick another, like **Say**, **Party** or **Squad**.
   Click **Add line** for more lines, each with its own channel.

Do you have your callouts in Notepad or Discord already? Copy them and click **New** > **Paste a list...**: every line becomes
a macro of its own (see [One macro per line](Import-and-Export#a-list-one-macro-per-line)).

![Clip: a new macro gets a name, a channel and a message, and is previewed](../images/clip-make-a-macro.gif)

![The toolbar's New menu open](../images/new-menu.png)

![A new macro in the editor with one line typed, its channel dropdown, and Send now and Preview in its header](../images/quick-start-macro.png)

More: [Editing macros](Editing-Macros), [Folders and macros](The-Macro-Library#folders-and-macros).

## 4. Try it: Preview and Send now

- **Preview** shows how your lines will read in chat and what's typed for them, without sending
  anything.
- **Send now** types it into game chat. Let it finish: don't type or press keys while it runs.

The editor shows the result under the macro's name, and the **Send log** (in the toolbar) lists
every send and why one didn't go.

![The preview under Send now](../images/send-preview.png)

More: [Sending macros](Sending-Macros).

## 5. Give it a hotkey

In the macro's editor, open **Hotkey and favourite**, click **Set...** next to **Hotkey:** and
press the key you want, with Ctrl, Alt or Shift if you like. A hotkey sends the macro without
opening the library. It works while you play, never while you're typing, and it only sends macros
that are [active where you are](Filters).

If the key is one the game or Nexus uses, a pop-up says so: pick another one.

![The hotkey row waiting for a key after Set...](../images/hotkey-press.png)

![The hotkey row with a key set](../images/quick-start-hotkey.png)

More: [Hotkeys](Sending-Macros#hotkeys), [Game keys](Game-Keys).

## 6. Use the quick menu

Right-click the chat bubble icon to see your library as a menu: click a macro to send it. Your
**Favourites** and the macros you sent last are at the top, and a search box finds a macro by
name. Set a key for **Open Chat Messages quick menu** in **Nexus > Options > Keybinds** to open it
as a small window at the mouse pointer instead.

![The quick menu](../images/quick-menu.png)

More: [The quick menu](Sending-Macros#quick-menu).

## 7. Mark a favourite and put a button on the screen

In the same **Hotkey and favourite** section of a macro (or a folder's details):

- Tick **Favourite**, and it's listed at the top of the quick menu on every map. You can have up
  to 10. Tick **Pin to Favourites** to keep it above the others.
- Tick **Show a button on the screen**, and a small button appears in the game. Click it to send
  the macro (a folder's button opens a list of what's inside it). Drag it by the dotted grip on
  its left, then right-click it > **Lock** to keep it in place.

You can also use **New** > **Button** in the library to pick a macro or folder from a list.

![The Hotkey and favourite section with Favourite, Pin to Favourites and Show a button on the screen ticked](../images/quick-start-favourite-button.png)

![A few on-screen buttons](../images/screen-buttons.png)

![The right-click menu of an on-screen button](../images/screen-button-menu.png)

More: [Favourites](Sending-Macros#favourites-and-recently-sent),
[On-screen buttons](Sending-Macros#on-screen-buttons).

## 8. Send messages in order with a chain

A **chain** is a list of macros you send one at a time, in an order of your own, for something like
a meta event. Nothing in it is sent by itself.

1. Click **New** > **Chained macro**, name it, and add macros with **New macro inside**.
2. Tick **Show a button on the screen** on the chain. A small window appears.
3. Its big button sends the current step. **Next** and **Prev** move along the chain without
   sending anything.

A finished chain, **Example: Battle in Tarir**, comes with the examples: open it under **Chains**
at the bottom of the tree.

![A chain's details, with its macros in order and the Show a button on the screen box](../images/chain-details.png)

![The chain window for Example: Battle in Tarir on step 2/6](../images/chain-window.png)

More: [Chained macros](Chained-Macros).

## 9. Get reminded with a scheduled macro

A **scheduled macro** has times, for something like a squad advert every 15 minutes or a guild rally on
Thursdays. A box on the screen reminds you; nothing is sent until you click.

1. Click **New** > **Scheduled macro**, name it and write its line.
2. Pick its times in the **Schedule** section, then click **Open box**.
3. Click **Start** in the box to send the first message. When the box turns gold, click **Send** for the
   next one, or **Skip**. **Cancel** turns it off.

![The Schedule section of a macro that repeats every 15 minutes in the evening](../images/scheduled-section.png)

![A due box with its gold border and Send button](../images/scheduled-box-due.png)

More: [Scheduled macros](Scheduled-Macros).

## Where to find the rest

- The **gear** at the end of the library's toolbar opens the settings (text size, language, the
  trash bin, backups and more).
- The **?** menu in the toolbar has forms to report a problem or suggest a feature, and links to
  the wiki, the FAQ and the addon's post on the Raidcore Discord.
- Deleted items go to the **Trash bin** at the bottom of the tree, so you can restore them.
- The addon keeps a weekly safety copy of your library by itself. For more, turn on backups: see
  [Backups and restore](Backups-and-Restore).
- Everything else, such as [filters](Filters), [placeholders](Placeholders) and
  [import and export](Import-and-Export), has its own page: see [Home](Home).
- Some extras most players never need are behind one checkbox, **Advanced options**: see
  [Advanced options](Advanced-Options).

Read ArenaNet's rules too: [ArenaNet's policies](ArenaNet-Policies).
