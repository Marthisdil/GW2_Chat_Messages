# Changelog

All notable user-visible changes to this project are documented here.
The format follows [Keep a Changelog](https://keepachangelog.com/en/1.1.0/).

## [Unreleased]

### Fixed
- **Get packs** knows **Portuguese (Brazil)** packs. It listed them as **Other**, and with the addon in Brazilian
  Portuguese its **Language** filter started on English. It now starts on Portuguese (Brazil).

## [2027.01.02.1817] - 2027-01-02 (Rel)

### Added
- **Button boxes: many on-screen buttons in one small window**, as coloured squares. Make one with **New** > **Button box...**,
  then drag your buttons into it, or right-click it > **Add...** to pick macros, folders, chains, scheduled macros and
  schedule chains.
  - A square does what its button does: a macro's sends it, a folder's opens its list, and a chain's opens its window beside
    the box. **Nothing is ever sent without your click**, and dragging a square never sends.
  - Right-click a square > **Change look...** for its colour and up to 3 letters, or one of **338 symbols**: castles and siege
    for WvW, skulls and shields for raids, animals, food, arrows, numbers and more. Search them by name, point at one to see it
    on the square, and click to pick it. The icons are from [game-icons.net](https://game-icons.net).
  - **Messages and announcements** is a group of its own in that list: horns, bells, envelopes, notes, microphones and more.
  - **Symbol colour** in the same window makes a square's symbol or letters **White**, **Black** or a colour of your own.
    **Automatic** picks black or white, whichever is easier to read.
  - Drag a square to another place, onto another box, or off the box to make it a normal button again.
  - Right-click the box to rename, lock, hide or remove it, and to choose how many squares are next to each other and how big
    they are. You can have up to 10 boxes.
  - **Scheduled macros and schedule chains** go in too. Their square counts down. When it's time, it turns gold and the box with
    **Send** opens by itself beside the button box, and it's gone again after your click. Moving or removing a square never turns a
    schedule off: only **Cancel** does.
- **Chains, schedule chains and scheduled macros can be favourites, and pinned to the top of the quick menu**, like macros and
  folders. Right-click one in the quick menu > **Pin to Favourites**, or tick **Favourite** in its details. A click on a pinned
  chain sends its current step and leaves the chain on it. A click on a scheduled macro or a schedule chain only opens its box.
  The 10 places are shared by all of them.
- **Paste a list, get macros.** Do you keep your callouts in Notepad or Discord? Copy them and click **New** > **Paste a list...**:
  every line becomes a macro of its own, named after its first words.
  - You see them all in the Import window before anything is added, and **Undo import** takes them all back.
  - Bullets and numbers in front of a line are taken off. Lines like `/d ! Stack` go to the right channel.
  - A pasted text or a .txt file with two or more lines has the same choice under **Import...**: **One macro with all lines**, as
    before, or **One macro per line**. At most 500 macros at once.
- **All your hotkeys in one window.** Click **Hotkeys** in the library's toolbar, or right-click the chat bubble icon > **Hotkeys**.
  Each row has the key, the macro, its folder, where it sends and where it works. Mouse buttons are listed too.
  - Click a column to sort by it, and a row to open its macro.
  - What's wrong with a hotkey is under its row: another macro on the same key, a Nexus keybind, a game key, another program's
    Windows shortcut, or a mouse button without Ctrl, Alt or Shift. **Only problems** leaves out the rest.
  - **Copy as text** copies the list for a guild note or to print, without the names of people you whisper.
- **Any colour you like, not only one of eight.** The colour wheel at the end of a folder's, chain's or schedule chain's
  **Colour:** row opens a picker: drag on the wheel, or type a **hex**, **RGB** or **HSV** code.
  - The new colour shows at once. **OK** or a click elsewhere keeps it, **Cancel** puts the old one back.
  - Your last 8 colours are at the bottom, to use again. A yellow line tells you when a name is hard to read in a colour.
  - It goes along in exports, share codes and packs. An older version of the addon shows the usual colour instead, and keeps yours.
  - A square in a button box can have any colour too, and so can its symbol (**Change look...**).
- **Broadcast to one subgroup.** A squad line with **Broadcast** ticked has a new dropdown next to it: **Whole squad**, or
  **Subgroup 1** to **Subgroup 15**. Only that subgroup gets the message on its screen.
  - The subgroup is written at the start of the message, like `/3 Move to B`, so you can type it too. The game doesn't show it.
  - When you can't broadcast, it's left out and the line goes out as a normal squad message, as before.
- **Broadcast as a lieutenant.** Tick **I'm a lieutenant: broadcast too** in the settings' **General** tab, and your **Broadcast**
  lines go out as broadcasts, as they do for the commander. It's off again each time you start the game.
- **Brazilian Portuguese (Português Brasileiro).** Pick it in the **Language** dropdown, or leave **Follow Nexus** on. It's a
  machine translation that no native speaker has checked yet: corrections are very welcome. What the game shows on its own
  screen (channel names, game modes, the names of its settings) stays in English, and so do map names.
- **The meta chain packs are translated into Brazilian Portuguese too**, all 12 of them, by machine. They aren't in the macro
  pack library yet.

### Changed
- The import preview now marks a macro with a line that's too long for the game's chat (**TOO LONG**).
- When you point at a macro to read its lines, a squad broadcast now says so: **(broadcast)**, or **(broadcast to subgroup 3)**.
  Before, it looked like a normal squad message, also in the import preview.
- The limit of 50 on-screen buttons and open boxes now counts the squares in button boxes too. An open box of a scheduled macro
  that has a square takes no place of its own.
- The quick menu's **Recently sent** no longer lists what you send from a chain, a schedule chain or a scheduled macro, so your
  ordinary macros stay in it. The send log still shows every send.
- A favourite macro you move to **Scheduled** stays a favourite. A click on it then opens its box.

### Fixed
- The Import window no longer slows the game down while it shows a file with very long messages.

## [2027.01.01.0000] - 2027-01-01 (Rel)

### Fixed
- **Ctrl+Z could crash the game** in one of the addon's text or number boxes, after the box had been emptied or its text
  replaced. For example: type in the library's search box, press Backspace, click its **x**, click the box again and press Ctrl+Z.
  Pasting very long texts and undoing them could do it too. An old undo step no longer fitted the text. Ctrl+Z now does nothing there, and still undoes what you typed otherwise.

## [2026.12.31.0551] - 2026-12-31 (Rel)

### Added
- **Schedule chains: one event made of stages.** Each stage has a message, a timer and a count: every 3 minutes, 6 times,
  while your guild forms up, say, then every 10 minutes in the first hour. Make one with **New** > **Schedule chain**. They're
  in **Schedule Chains**, inside **Scheduled**.
  - **One box on the screen follows the whole event** and says which stage it's at. **Nothing is ever sent without your
    click** on **Start** or **Send**.
  - It can begin at a set time on the days you choose, or when you click **Start**. If you're late, the times stay as they are.
  - **Go to stage** in the box's right-click menu is for an event that starts early or late. It sends nothing.
    Point at a stage there to see its times and its message.
  - **Same message as the stage before** is for when only the timer changes.
  - After a restart of the game, an event with a start time goes on where it was.
  - They're in exports, share codes, the quick menu, **New** > **Button**, the send log and the trash bin. They can't be in packs of the
    macro pack library yet.
  - A library with a schedule chain is saved in a newer format. An older version of the addon opens it read-only.
- **Share to the pack library...** puts your own macros or chain into the macro pack library, for every player. Right-click a
  folder, chain or macro > **Export**.
  - Say what it's for, and one click copies the pack and opens the library's form on GitHub with your texts filled in. You
    paste the pack there, check it and submit it. Nothing is shared before that. You need a free GitHub account.
  - Hotkeys and links to text files are left out. Your notes too, unless you tick **Include the notes**, and you can
    read them all first.
  - A pack that's too long to paste is saved as a file that you drag into the form.
- **Ratings in the Get packs window.** A pack shows its average and how many players rated it, and **Sort** has **Best rated**.
  - For a pack in your library, click 1 to 5 stars under **Your rating**. GitHub's form opens in your web browser with the
    pack and your stars filled in, and your rating counts once you send it there. You need a free GitHub account.
  - **Read comments** opens what players wrote about a pack, on GitHub.
- **Get packs** has a button of its own at the top of the library, next to **Import and export**. The two other ways
  to open it are still there.
- **Only packs I don't have** in the Get packs window leaves out the packs that are in your library. Ticking it unticks
  **Only my packs**, and the other way round.
- **Show a button on the screen** is in the library's right-click menu too, for macros, folders, chains and scheduled
  macros. It has a tick while the button is on the screen.

### Changed
- A scheduled macro's right-click menu has **Show a button on the screen** in place of **Open box**. Ticking it opens the
  box, and unticking it closes the box and turns its schedule off, like **Cancel** in the box. Nothing is sent. The
  **Open box** button in the macro's details is still there.
- A scheduled macro's box opens where you last left it, also after it was cancelled or finished. Before, a closed box
  forgot its place and opened near the middle of the screen again.
- **Your own sounds have to be on a drive of your PC.** If the `sounds` folder is on a network drive, also through a link,
  its files aren't used any more. A scheduled macro with one of them plays Windows' default sound, and the
  macro says why. Your choice is kept, and plays again once the folder is on your PC.

### Fixed
- **Chains**, **Scheduled** (also its **Schedule Chains**) and the **Trash bin** in the library stay open or closed as you left them when you start the
  game again. Before, Chains and Scheduled were always open and the trash bin always closed.
- Unloading or updating the addon could look frozen, from 21 seconds to more than a minute, when the `sounds` folder was on a network drive
  that had stopped answering.
- **On-screen alerts are no longer cut off at the sides of the game.** A long one is broken into lines that
  fit your game window. One that would take more than three lines says that the rest is in the error window,
  which opens with it.
- A damaged or made-up library file could list thousands of folders for a macro in the trash bin, and restoring it
  could freeze or crash the game. Such a list is left out now, and the macro can be put at the top level.

## [2026.12.28.2303] - 2026-12-28 (Rel)

### Added
- **Discord Post** in the library's **?** menu opens this addon's Community Addons post on the Raidcore
  Discord in your browser. You need to be signed in to Discord and in that server.
- **Get packs.** Find ready-made macros and chains in the macro pack library and add them without leaving
  the game: callouts for meta events and world bosses, and packs from other players. Open it with
  **Import and export** > **Get packs...**, or right-click **Chains**.
  - Search by name, map, boss or macro, pick a type and a language, or show only packs for the map
    you're on.
  - **Get this pack** shows what's in it first. Nothing is added before you click **Import selected**. It
    always goes into new folders, and **Undo import** takes it back.
  - The folder shows whose pack it is. **Report a problem** opens a form for that pack on GitHub.
  - **Check for updates** says which of your packs have a newer version, and **Update...** shows what would
    change. What you changed yourself stays unless you tick it, and a copy of it goes to the trash bin
    first. Your hotkeys, favourites, names, colours and places are never touched.
  - A pack you imported before can be updated too: the window finds its folder and asks to connect it.
  - The addon goes online for this only when you open the window, check for updates, get or update a pack,
    or connect a folder.
- **Read a macro's lines before you import it:** point at it in the import preview, for every import.
- **A sound for each scheduled macro.** Its **Schedule** section has **Play a sound when it's due**: turn it
  on or off for that macro, and pick a sound, so you can tell by ear which one is due. Until you do, it
  follows **Settings** > **General** > **Scheduled macros**.
- **Choose the sound and its volume.** The General tab now has a **Default sound** (Windows' default, or
  Chimes, Ding, Tada, Notify, Calendar, Message, Alarm or Ring), a **Volume**, and **Play** to hear it.
- **Use your own sounds.** Put WAV files (up to 10 seconds) in the addon's `sounds` folder: they're in the same list, under **Your
  sounds**, and **Open sounds folder** at its end takes you there. A shared macro has the file's name, never the file. The wiki's
  Scheduled macros page says where to find free ones.

### Changed
- The first-run welcome says where to find ready-made macros.
- The scheduled macros' sound now belongs to the game in Windows' volume mixer, not to "System Sounds". The
  game's own volume sliders still don't change it.

### Fixed
- **Open in the library**, from the right-click menu of an on-screen button or a scheduled macro's box, now
  brings the library in front of your other Chat Messages windows. It could stay hidden behind one.
- **Move to...** says where the item really goes: while the library is sorted A-Z, that's its A-Z place in
  the folder you pick, not the end of it.
- **Restore...** on the **Restore** tab now brings the library in front of the settings, so you see that the
  backup was restored, and **Undo restore**. An open library stayed behind them.
- The name box (**New** > **Macro**, **Folder**, **Chained macro** or **Scheduled macro**, and **Rename**) didn't
  take your typing the first time it opened after the addon loaded, until you clicked in it. The search box
  in **New** > **Button** didn't either, every time. Now you can type as soon as they open.
- **Move to chain...** and the other move and copy windows hid their own buttons when they said what the
  macro would lose, so you had to scroll down to confirm. The buttons are always in view now, and nothing
  in the window moves when you pick a row.
- The macro editor scrolled sideways although everything fitted, cut off the end of **Placeholders (?)**, and
  kept text too wide after you made the window narrower. It scrolls sideways now only when something
  really doesn't fit. **Why?** after a red line's text is no longer squeezed into one letter per row.
- On the **Restore** tab, each date in the backups table could break over two lines, such as on the
  addon's page in Nexus' options. Dates and times stay on one line now.

## [2026.12.26.0130] - 2026-12-26 (Rel)

### Good to know after this update
- **Once you make a scheduled macro, an older version of the addon opens your library read-only.**
  Nothing is lost: update the addon again to edit. Without scheduled macros nothing changes.

### Added
- **Scheduled macros.** Give a macro times: every 15 minutes, every hour between 7:30 and 10:00 pm on
  Mondays and Thursdays, or once at 7:15 pm. **Nothing is ever sent by itself**: when it's time, a
  small box on the screen reminds you, and your click sends the macro.
  - They have their own place in the library, **Scheduled**, below Chains. Make one with **New** >
    **Scheduled macro**, or drag or copy a macro there, and pick its times in the **Schedule** section of
    its editor. Times are your PC's local time.
  - **Open box** puts its box on the screen, which turns the schedule on. **Start** sends the first
    message, then the box counts down to the next one. When it's due, the box gets a gold border and a
    big **Send** button. **Skip** leaves one out, and **Cancel** turns the schedule off.
  - A turn you don't answer isn't sent. The next one takes its place, and the send log lists it as
    missed. A turn only counts once the macro was really sent.
  - Right-click a box to lock it or to hide it until it's due. Open boxes come back after a restart, and
    nothing is sent then.
  - On a map the macro isn't set for, the button says **Force Send**, and still works.
  - Want a sound too? Tick **Play a sound when a scheduled macro is due** (Settings > **General**).
  - The quick menu has a **Scheduled** row, its search finds them, and **New** > **Button** lists them. A
    click there opens the box and never sends.
  - Exports and share codes carry the times. An import never opens a box and never sends anything.
- **The meta chain packs in German, French and Spanish.** All 12 packs, with the official boss, map
  and event names where they exist and English names where they don't. They're machine-translated,
  so tell me if a callout reads wrong. They're files you import, not part of the addon.
- **The macro pack library.** All the meta chain packs are now on
  [a website of their own](https://marthisdil.github.io/GW2_Chat_Messages_Macro_Packs/): search them
  by map, event or boss, read every message and download the file you want. You can share your own
  chains and macros there too.

### Changed
- The **send log** has three new results, **Skipped**, **Missed** and **Cancelled**, for scheduled
  macros.
- The **meta chain packs** moved to the macro pack library (above), so old links to a pack's file no
  longer work. The chains are the same: there's nothing to import again.

## [2026.12.24.1435] - 2026-12-24 (Rel)

### Good to know after this update
- **Your library is now sorted A-Z**, unless you had arranged it by hand: then nothing moves.
  Settings > **Library** > **Arrange the library by hand** switches it.
- **A macro in a chain now always sends all its lines.** If one of yours had **Send one line at
  random** ticked, check it before you use the chain.
- **The Advanced options box moved** to its own **Advanced** tab, the last one in the settings.

### Added
- **Special characters with a click.** Each line in the macro editor has a small Omega icon beside
  its message. It opens a window with over 700 characters the game's chat can show: stars, hearts,
  arrows, shapes, circled numbers, accented letters and more. They're in tabs, with your last 16 in
  a **Recent** row. A click puts the character where your text cursor is, and the window stays open
  so you can pick several. Hover one to see it large with its name, its Alt code on your PC, and
  whether it's typed or pasted into chat.
- **A line shows what it will look like in chat.** The message box shows a **?** for characters its
  font doesn't have. Such a line now has an **In chat:** line under it with the real characters.
- **Preview looks like the game's chat.** Each line now shows the way it will read in chat,
  `[P] You: I'll wait for you`, in the game's own colours, with what's typed for it small and grey
  underneath. Your character's name is never shown, only "You". Commands like `/wave` say that the game
  shows its own text.
- **Report a problem or suggest a feature from the game.** The library's **?** menu, and the
  question after an error's **Copy to clipboard**, now open a small form in the game. The addon
  fills in what it knows (the error, the versions, a few settings, the setup check and your last
  sends), you see all of it, and you can edit it or leave parts out. **Open it on GitHub** then
  opens GitHub's form in your browser with everything filled in; you check it there and submit it.
  Nothing leaves your PC before that click, the addon never submits anything itself, and what your
  lines say and whisper names aren't filled in.
- **Share codes.** Right-click a macro, a folder or a chain > **Export** > **Copy share code** puts
  it on your clipboard as one line of text to paste into Discord. Your friend copies the line and
  clicks **Paste from clipboard** in the Import window, with the usual preview. Hotkeys and notes
  aren't in a code. If it's too long for one Discord message, the addon says so: send a file then.
- **Send a pasted line with a picture on your clipboard** (an advanced option, off by default). A
  line with characters like a star is pasted, and that isn't possible while your clipboard holds a
  picture or a file. Tick **Clear a picture or file from my clipboard to send a pasted line**
  (Settings > **General**, under **Advanced** at the bottom) and the addon clears it right before
  the paste, without asking: **what was on the clipboard is lost and can't be brought back.** Text
  is always put back as before, and a clipboard with text and more on it (Excel cells) is never
  cleared. The send log says when it happened. With it off, nothing changes, and the error now
  says where to find it.
- **One click to the Advanced options box.** Where a macro linked to a text file can't be sent
  because **Advanced options** is off (the error window, the macro's editor and **Check my
  setup**), an **Open the Advanced tab** button opens the settings at the box.
- **A note on a chain.** A chain's details have a **Note** section, like a macro's: what the chain
  is for, when it starts, and so on. It's never typed into chat. It shows in grey when you hover
  the chain in its on-screen window or in the quick menu, the library's search finds it, and it's
  exported and imported with the chain.
- **Ready-made chains for meta events and world bosses.** 12 packs (117 chains) with the callouts
  and waypoint links for each step, from core Tyria to Visions of Eternity. They're files you
  download and import, not part of the addon: see **Meta chain packs** in the
  [wiki](https://github.com/Marthisdil/GW2_Chat_Messages/wiki/Chain-Packs).
- **The licences of what's built in, in the game.** The end of every settings tab has a
  **Licences** link: it shows the notices and licences of the open source code and fonts the addon
  uses. They now travel in the addon's one file.

### Changed
- **No Send one line at random in chains.** The box isn't shown for a chain's macros any more: a
  step always sends all its lines. A macro moved or copied into a chain loses the option (moving it
  asks first and says so), and moving it out again doesn't bring it back. **If a macro already in
  one of your chains had it ticked, it now sends all its lines.**
- **The settings have an Advanced tab** (the last one). The **Advanced options** box moved there
  from the end of **General**, with a note of where the options behind it show up. In the
  **Library** tab, **Refresh map list** is now under an **Advanced** heading at the bottom, which
  only shows while the box is ticked.
- **The settings' tabs stay at the top.** In the Settings window and on the addon's page in
  Nexus > Options, only the tab's contents scroll now, and each tab remembers how far down you
  were. The version and the links are at the end of every tab.
- **The library is sorted A-Z by default.** Folders come first, then macros (and in **Chains**,
  folders, then chains), at every level: case and accents are ignored and numbers are in number
  order ("Boss 2" before "Boss 10"). New, renamed, moved and imported items take their place on
  their own. The quick menu and the on-screen folder windows follow the same order. A chain's
  macros (the sending order), a macro's lines, your pinned favourites and the trash bin are never
  sorted. While it's sorted, a row's grab handle is faded: you can still drag a row onto a
  folder or chain (or onto the empty space under the tree for the top level), **Move to...**
  works, and **Move up** / **Move down**, the toolbar's **Sort A-Z** and a folder's **Sort contents
  A-Z** aren't offered.
- **New setting: Arrange the library by hand** (Settings > **Library**, under **How macros
  look**, off by default). Tick it to keep your own order: dragging, **Move up** / **Move down**
  and **Sort A-Z** work as before, and **Sort A-Z** now asks first ("**Sort A-Z?**") before it
  moves anything. Unticking it asks too, makes a backup of your library first (tick the setting
  and restore that backup to get your order back), then sorts it.
- **Your library keeps its order when you update.** If your library was already in A-Z order,
  it's sorted from now on. If you had arranged it in another order, it isn't touched:
  **Arrange the library by hand** is ticked for you, and **What's new** says so. New installs
  start sorted.

### Fixed
- **Undo stays in its own message.** Ctrl+Z in a line's message box could bring back text from
  the macro you had edited before. It now only undoes changes to the message you're in.
- **Help texts that were out of date.** The tour now says that **Preview** shows how your lines
  will read in chat. The help for **Wait until I've finished typing in chat**,
  the **Send log**'s first line, the cooldown and **Where it's active** texts and **Only active**
  now mention on-screen buttons; both search boxes say they also look in notes; the map list's
  help says it's fetched again after a game update; and nothing calls **Raw text** a tab any more.
- **The quick menu window closes when it should.** With **Keep the quick menu open until I send
  a macro** unticked, a click on the game world now closes it (before, only a click on another
  window did). **Escape** closes it again after you've clicked in it; a click elsewhere (the game,
  the library) hands Escape back to the game. The click and Escape still reach the game as always.
- **An on-screen folder button's window** now closes on a click on the game world too.
- **Restore tab:** "Safety copy" in the **Type** column fits on one line again once the window is
  wide enough, at every text size (with some sizes it always wrapped).
- **Pasted lines are more careful with your clipboard.** Something copied in the instant before or
  after the paste is no longer overwritten. A clipboard that holds only web formatting (HTML with
  no plain text, rare) is refused like a picture; before, the paste emptied it. Updating or
  unloading the addon just as a line is about to be pasted no longer loses what you had copied.

## [2026.12.17.1920] - 2026-12-17 (Rel)

### Changed
- **Chain windows: keys for Prev and Next, and a draggable title.** Set **Chained macros: previous
  step** and **Chained macros: next step** in Nexus > Options > Keybinds (no key until you set
  one): they move the chain window you used last (or the only one on the screen) one step back or
  on, sending nothing, like its **< Prev** and **Next >**. With two or more chain windows shown,
  the one the keys move has its name underlined. A chain window can now also be dragged by its
  title row while it's unlocked, and its name and step counter have a little more room between
  them.
- **The quick menu opened by its key now stays open until you send a macro.** It's a small window
  now: open folders in place (they stay open while you look around), search, click elsewhere,
  and it closes once you've sent one macro, when you press its key again, or on Escape. To get
  the old behaviour (a click outside closes it), untick **Keep the quick menu open until I send a
  macro** in the settings' **Library** tab, under **Quick menu**. There you can also have it
  close after a number of idle seconds. The search box no longer takes your keys when the menu
  opens: click it to type. The right-click menu on the chat bubble icon works as before.
- **One New button in the library.** The toolbar's **New macro** and **New folder** are now one
  **New** button with a menu: **Macro** and **Folder** work as the old buttons did (the new item
  goes into the selected folder), and **Button** puts a button on the screen for a macro or folder
  you already have: pick it from a searchable list (items that have a button say so), and the
  library selects it with its **Show a button on the screen** box ticked. **Chained macro** makes
  a new chain (see Added: **Sending chains**).

### Added
- **Sending chains: a window with Prev and Next.** Tick **Show a button on the screen** on a
  chain (or pick it from **New** > **Button**) and a small window appears in the game: the chain's
  name and step ("2/6") in the normal text colour, a main button across the window that sends the
  current step's macro (its name centred), and below it **< Prev** at the left and **Next >** at
  the right, which move along the chain without sending anything. The window is as wide as the
  chain's longest step, so the buttons stay put while you step. Hover **Prev** or **Next** to see
  the macro it would move to, with its lines. On the last step **Next** is greyed and **Start
  over** appears between them. The main button never moves the chain: you click **Next** when you're
  ready for the next message. The step is remembered across maps and restarts; **Make this the
  current step** (a chain macro's header and right-click menu) moves it by hand. The window is
  dimmed where the current macro isn't set for the map, can be dragged, locked or hidden like any
  on-screen button, and a click only counts when it started on the button. **New** > **Chained
  macro** now makes a chain, and the quick menu has a **Chains** entry that sends a chain's current
  step (its search finds chains by name; Enter never sends one, only a click does). The starter
  library comes with **Example: Battle in Tarir**, a six-step chain for Auric Basin's meta with
  waypoint links that work in game; the wiki's **Chained macros** page builds it step by step.
- **Chains in the library (the first part of chained macros).** A new **Chains** node at the
  bottom of the library, just above the trash bin, holds chains: macros kept in an order of their
  own, for meta trains and other events where messages go out one after another. Right-click
  **Chains** to make a chain or a folder to group them, then drag macros into a chain (or
  right-click a macro > **Move to chain...** or **Copy to chain...**), and drag them into the
  order you want. Right-click a folder > **Make a chain from this folder** copies its macros into
  a new chain. A chain's macros have no hotkey, cooldown or favourite, so they're never sent out
  of order: moving a macro in asks first when it would lose one, and moving it out doesn't bring
  them back. Chains have a colour and a filter like folders, are found by the search, go to the
  trash bin and come back whole, and are exported and imported (always under **Chains**). While you
  have chains, an older version of the addon opens your library read-only (you can still send
  your macros), so it can never lose them.
- **A button on the screen for a macro or a folder.** Tick **Show a button on the screen** next to
  **Favourite** in a macro's editor or a folder's details: a small button appears in the game.
  Click a macro's button to send it; click a folder's to open a list of what's in it right beside
  the button (sub-folders open in place, and it closes once you've sent a macro or click
  elsewhere). Hover a button to see the lines it sends. Drag it by the grip on its left, and
  right-click it to **Lock** it, **Hide this button** or **Open in the library**. A button for a
  macro that isn't set for this map is faded and doesn't send. The buttons hide during loading
  screens and cutscenes, and a new keybind, **Show/hide on-screen buttons** (no key until you set
  one), or the chat bubble icon's right-click menu hides them all.
- **Put the quick menu where you want it.** The menu opened by its key appears at the mouse
  pointer, always fully on the screen. Drag it by the thin strip at its top, and tick
  **Keep it here** in it to open it at that spot every time (kept in the same place if you
  change the game's resolution or window size).
- **Pin to Favourites.** Pin a favourite to the top of the quick menu's **Favourites**, in an
  order you choose. Right-click an entry in the quick menu (or in its search results) >
  **Pin to Favourites**, or tick **Pin to Favourites** next to **Favourite** in a macro's editor
  or a folder's details. Pinned rows have a small pin; **Move up** / **Move down** in the same
  right-click menu change the order, and the settings' **Quick menu** part lists them with
  grab handles. Pinning also ticks **Favourite**, and the limit stays 10 favourites in all.

### Security
- **Link files can't point at a network share any more.** A text file link (Advanced options)
  that starts with `\\` (or `//`), such as `\\server\share\calls.txt`, is refused, whether
  you type it or it comes from a `macros.json` or backup someone else made. A link like that in
  your library is kept as it is but never read, written or opened: the editor says why, and
  **Unlink** removes it. **Open file** now only opens a `.txt` file.

### Fixed
- **A folder, file or web page that Windows can't open now says so.** The "Open ... folder"
  buttons, **Open file**, the Help (?) menu and the other links used to do nothing when Windows
  couldn't open what they point at. Now the error window shows what you clicked and why; for a
  web page, it gives the address to copy into your browser.
- **Names with `##` show in full.** A macro, folder or import file named like `Hello##x` was
  shown as just "Hello" in the quick menu, the import file list and the import target. They now
  show as `Hello# #x` (a space between the two `#`); the saved names don't change. The same
  goes for a whisper recipient shown in the quick menu's channel tag.

## [2026.12.13.2018] - 2026-12-13 (Rel)

### Added
- **Stars, hearts, arrows and about 1,100 other symbols can be sent.** Your keyboard can't type
  ★ ♥ → ① ∞ ■ and the like into the game's chat, so a line with them used to be refused. Now
  such a line is pasted instead: the channel command is still typed, the message is put on your
  clipboard for a moment, the addon presses Ctrl+V, and your clipboard's text is put back right
  away. Only lines that need it are pasted, and only with symbols the game's chat can show (a
  red line in the editor says so, with a **Why?** link to the wiki). It never pastes while you
  hold a key, never into another window, never loses an image or file on your clipboard (it
  refuses instead), and keeps the line out of Windows' clipboard history. If Ctrl+V is one of
  your keys in the game (saved with **Save Bindings**) or in Nexus, the line is refused, and
  that's checked again at every send, so a key you've just saved counts. Symbols the game
  can't show even pasted (☀, emoji, Greek, Cyrillic...) are still refused.
- **One click to fix a line with characters that can't be sent.** The red line under such a
  line now asks "Replace characters that can't be sent with a space?". **Yes** turns each of
  them into a space (and trims spaces at the start and end), so the line can be sent; symbols
  that can be pasted, like ★, stay. **No** leaves the line as it is.
- **Help (?) button** at the end of the library's toolbar, just before the gear. It opens a menu
  with **Report a problem** (the bug report form), **Suggest a feature** (the idea form), the
  **FAQ** and the **Wiki**, each opened in your browser. Hover one to see its address.

### Fixed
- **No more lost letters when typing fast in the addon's windows.** A key typed quickly into a
  text field (a new macro's title, a line, a note, the search boxes) could go missing, because
  Nexus sometimes threw a typed character away before the field read it. The addon now collects
  what you type into its own fields itself, so every character arrives. Typing in the game's
  chat and in other addons is unchanged.

## [2026.12.10.1514] - 2026-12-10 (Rel)

### Added
- **A damaged `settings.json` no longer resets your settings silently.** Every save now keeps
  the previous file as `settings.json.bak`. If `settings.json` can't be read when the game
  starts, it's kept aside as `settings.json.unreadable-<date>`, your settings come back from the
  backup, and the error window tells you. Only if the backup can't be read either does the
  addon start with the default settings. Your macros were never affected.
- **New wiki pages:** Uninstalling (through Nexus or by hand: your macros and settings stay in
  their folder until you delete it) and a FAQ.

## [2026.12.09.1951] - 2026-12-09 (Rel)

### Changed
- **Version numbers are numbers only** (like `2026.12.09.1951`), without `.Rel` or `.Dev`
  at the end, everywhere: the options page, the Nexus log, `{nexus}` and the DLL's Properties.
- **The licence is now the GNU LGPL v3** (LGPL-3.0-only) instead of the GPLv3, from this release
  on. The DLL's Properties show it under Copyright. The 2026.12.09.0548 release keeps the GPLv3.

### Fixed
- **Special characters are typed the way the game takes them.** The game only accepts typed
  characters from your Windows code page (as from a keyboard), and characters such as – or “ ”
  were lost, ♥ arrived as "e", and a few letters (like č or ě) could even act as Enter or Escape
  halfway through a line. Now every character your code page has arrives as written. A line
  with one it doesn't have (★, ☀, ♥, emoji on most Western PCs) isn't sent: the editor and
  Preview name the characters, so you can take them out. Blish HUD can send them because it
  pastes; this addon never uses your clipboard.

## [2026.12.09.0548] - 2026-12-09 (Rel)

**First public release.** It's been tested in game, but think of it as a beta: please report
anything odd (the error window has a button for it, or see the wiki's "Reporting a problem").

### Added
- **A macro library in folders:** chat macros in folders nested up to 6 levels deep, or at the
  top level. Drag and drop, sort A-Z, search by name, line text, hotkey or note, colour a
  folder, and see each macro's channels at a glance. A starter **Examples** folder shows what a
  macro can do.
- **Multi-line macros:** each line goes to its own channel (say, map, party, squad, squad
  broadcast, team, guild 1-6, whisper, emote, reply, or whichever channel is open). Edit them
  line by line, or as raw text with English, German, French or Spanish chat commands. A line
  that's too long for chat can be split in two. **Send one line at random** picks one line per
  send instead of all of them.
- **Three ways to send:** hotkeys (with Ctrl, Alt or Shift, and mouse buttons 3-5), the
  **quick menu** (right-click the chat bubble icon, or a key you choose) with favourites and
  recently sent macros, and **Send now** with a **Preview** of exactly what would be typed. The
  editor warns when a hotkey is one of your game or Nexus keys.
- **Wait until I've finished typing in chat:** a macro sent from Send now or the quick menu
  waits while you're typing in chat, then goes a moment after you close it.
- **Filters:** limit a macro, or a whole folder, to PvE, WvW or PvP and to certain maps, so
  one hotkey can do different things in different places.
- **Placeholders:** `{time}`, `{today}`, `{random 1 6}`, `{map}` and more, filled in when the
  message is sent.
- **Import and export:** share or back up the whole library, a folder or one macro, as `.json`
  or `.txt` files or through the clipboard, with a preview first and an undo. Import a friend's
  whole library, or your macros from Blish HUD's Chat Shorts module. Imported macros can note
  where they came from.
- **Keeping your macros safe:** a trash bin, backups on a schedule you choose (or a weekly
  safety copy) with a Restore tab. A library saved by a newer version of the addon is opened
  read-only, never overwritten.
- **Help when something goes wrong:** a send log of your last sends and what happened to each,
  "Check my setup", and an error window that copies a report or opens a GitHub issue form.
- **First-run welcome and tour**, and "What's new" after an update.
- **Advanced options:** extras most players never need stay behind one checkbox: text file
  links, hotkey cooldowns, the Raw text tab, importing a whole library, keeping hotkeys on
  import, and refreshing the map list by hand.
- **Languages and looks:** English, German, French and Spanish (following Nexus or your own
  choice, and your own language files if you opt in), text size, and an optional Pie UI theme.

### Safety and frame rate
- **Game input is never touched outside the game window:** keys go only to the game, chat
  opens with your own Chat key, your Tab, Shift and Ctrl are never pressed or released for
  you, and a macro won't fire while you're typing. Hotkeys are read, never blocked.
- **Frame rate:** measured in game with a 1,065-macro library: about 0.04 ms a frame while you
  play, and nothing that touches the disk or the network runs on the game's render thread.
  The wiki's "Frame rate" page has the method and the numbers.
- **Security review:** every file the addon reads from someone else (imports, shared
  libraries, Blish HUD's database, language files, key files) was audited before this release;
  the findings were fixed, including five ways a crafted file could freeze the game.

The full development history before this release is in
[docs/development-history.md](https://github.com/Marthisdil/GW2_Chat_Messages/blob/main/docs/development-history.md).
