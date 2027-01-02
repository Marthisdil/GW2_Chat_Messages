# Nexus addon library listing

The text for the addon's page in Nexus' addon library:
<https://raidcore.gg/gw2/addons/chat-messages>. Every Rel release's PR updates it here for new or
changed major features (`CLAUDE.md`, "Raidcore listing"); once the release is published, paste it
into the page on Raidcore. How it was submitted:
Raidcore's
[Packaging and Distributing](https://raidcore.gg/gw2/guides/tools/nexus/addon-development/packaging-and-distribution)
guide, "Listing your addon in the Nexus library". Raidcore reviews every addon before it's
listed; only approved, public addons with a signature and a release source show in the game.

**Status (2026-12-23):** approved and live. Submitted on 2026-12-09; the page was 14 days old on
2026-12-23, with 107 downloads. The steps below are done and kept for reference. The page content
was updated on 2027-01-02 for version 2027.01.02.1817 (button boxes, the Hotkeys window, Paste a list, pinned chains,
any colour, and two more pictures): paste it into the page once that release is out. The short summary below didn't change. The page has had
the version for 2026.12.26.0130 since 2026-12-26. Raidcore drops text in angle brackets, even written as
`&lt;...&gt;`, so the page content has none.

## Steps

1. Wait until the first Rel release is published on GitHub (its DLL is the download below).
2. Sign in at [raidcore.gg](https://raidcore.gg) and open
   [Start a project](https://raidcore.gg/gw2/addons/create).
3. Fill in the fields from the next section.
4. Declare the labels (see "Labels") and submit for review.
5. After approval, check that the addon shows in Nexus' in-game library and installs from it.

Updates need nothing more: every new GitHub release (numbers-only tag, one DLL, the same
signature) reaches players through Nexus.

## Form fields

| Field | Value |
|---|---|
| Name | GW2 Chat Messages |
| Short summary | Chat macros in folders and chains, with timed reminders: send them to any chat channel from a hotkey, a menu or a button. |
| Signature | `0x523CBA0E` (never changes; it's the value `GetAddonDef` returns) |
| Release source URL | `https://github.com/Marthisdil/GW2_Chat_Messages` |
| Direct download URL | `https://github.com/Marthisdil/GW2_Chat_Messages/releases/latest/download/GW2_Chat_Messages.dll` |
| Cover image | The quick bubble icon (`resources/icons/`), or a screenshot of the library window once it's taken (`docs/images/library-window.png`) |
| Categories | Chat, and Utility / quality of life (whichever of the form's categories are closest) |
| Custom URL | `/gw2/addons/chat-messages` |
| Website | `https://github.com/Marthisdil/GW2_Chat_Messages/wiki` |
| Visibility | Public |

## Labels

From Raidcore's [Addon Policy](https://raidcore.gg/gw2/addon-policy). A review can add a label
the author didn't declare, so declare honestly:

- **Macro Usage: yes.** The addon types chat messages for you when you press a hotkey, pick
  one from a menu or click a button. Each press sends one macro (its lines in order) and only
  chat: it never moves your character, uses skills or repeats on its own. See ArenaNet's macro
  policy note below.
- **Memory Access: no.** It reads only MumbleLink (through Nexus) and its own files, never the
  game's memory.
- **AI Notice: yes.** The code was written with AI help (the README's "AI Disclosure").

## Page content

Raidcore's editor (TinyMCE) doesn't take Markdown, so paste from the HTML copy,
[nexus-library-listing-tinymce.html](nexus-library-listing-tinymce.html): open it in a web
browser, press Ctrl+A then Ctrl+C, and paste into the editor. If the editor has a **Source code**
(`<>`) button, you can paste the file's text there instead. A change to the text below goes into
that file too.

---

**GW2 Chat Messages** keeps your chat macros in a library you organise yourself, and types
them into chat for you, from a hotkey, a menu or a button.

[![Watch the overview video: GW2 Chat Messages, see what it does](https://raw.githubusercontent.com/Marthisdil/GW2_Chat_Messages/main/docs/images/overview-video.png)](https://youtu.be/K3zqrQsyKfw)

![The macro library window](https://raw.githubusercontent.com/Marthisdil/GW2_Chat_Messages/main/docs/images/library-window.png)

### Chains for meta trains and events

- **Chains:** put macros in the order you'll send them. A small on-screen window shows the
  current step: one button sends it, and **< Prev** and **Next >** move along (you can set keys
  for them). Nothing is sent or moves by itself, and the addon remembers your step.
- **Ready-made packs:** open **Get packs** in the library to find macros and chains and add them
  without leaving the game. My 12
  [meta chain packs](https://github.com/Marthisdil/GW2_Chat_Messages/wiki/Chain-Packs) have 117
  chains for the game's meta events and world bosses, from core Tyria to Visions of Eternity,
  with callouts and waypoint links, in English, German, French and Spanish. You see every line
  before anything is added. When a pack has a newer version, you choose what to take, and your
  own changes stay.
  [How Get packs works](https://github.com/Marthisdil/GW2_Chat_Messages/wiki/Get-Packs)
- **Share your own:** right-click a folder, chain or macro to share it with every player in the
  [macro pack library](https://marthisdil.github.io/GW2_Chat_Messages_Macro_Packs/). The addon copies the pack and
  opens a form on GitHub with your texts filled in, for you to check and submit (you need a free GitHub account).
  [How to share a pack](https://github.com/Marthisdil/GW2_Chat_Messages/wiki/Share-a-Pack)
- **Ratings:** **Get packs** shows what players rated each pack and can sort by **Best rated**. Give a pack you
  have 1 to 5 stars and send them from GitHub's form, and read what others wrote.

![The window of a chain, on its second step](https://raw.githubusercontent.com/Marthisdil/GW2_Chat_Messages/main/docs/images/chain-window.png)

![The Get packs window with a pack selected](https://raw.githubusercontent.com/Marthisdil/GW2_Chat_Messages/main/docs/images/get-packs.png)

![A pack's rating and Your rating in the Get packs window](https://raw.githubusercontent.com/Marthisdil/GW2_Chat_Messages/main/docs/images/pack-rating.png)

![The Share to the pack library window, filled in](https://raw.githubusercontent.com/Marthisdil/GW2_Chat_Messages/main/docs/images/pack-share.png)

### Scheduled macros

- **Reminders for squad adverts, guild rallies and missions:** give a macro times, like every 15
  minutes between 7:30 and 10:00 pm, or Thursdays at 7:15 pm.
- **Your click sends it:** when it's time, a small box on the screen shows a **Send** button. Nothing
  is ever sent by itself, and you can skip one or cancel the rest.
- **A sound if you want one:** one of Windows' sounds or your own WAV file, the same for all of
  them or a different one for each macro.
- **Schedule chains for a whole evening:** make one event of stages, each with its own message, timer
  and count: every 3 minutes while your guild forms up, then every 10 minutes in the first hour. One box follows it
  all, and each message waits for your click.
  [How schedule chains work](https://github.com/Marthisdil/GW2_Chat_Messages/wiki/Schedule-Chains)

![A scheduled macro's box when its message is due](https://raw.githubusercontent.com/Marthisdil/GW2_Chat_Messages/main/docs/images/scheduled-box-due.png)

![A schedule chain's box when a message of its second stage is due](https://raw.githubusercontent.com/Marthisdil/GW2_Chat_Messages/main/docs/images/schedule-chain-box-due.png)

### Organise

- **Folders:** up to 6 levels deep (expansion › map › event), with drag and drop and any colour you like.
  The library is sorted A–Z, or tick **Arrange the library by hand** to keep your own order.
- **Search:** find a macro by name, line text, hotkey or note.
- **Filters:** limit a macro, or a whole folder, to PvE, WvW or PvP and to certain maps, so one
  hotkey can do different things in different places.
- **Notes:** add a reminder to a macro or a chain. It's never typed into chat.
- **Trash bin:** deleted macros and folders can be restored until you empty it.

### Write

- **Multi-line macros:** each line goes to its own channel: say, map, party, squad (with
  broadcasts to the whole squad or one subgroup when you're commander or lieutenant), team, guild, guild 1–6, whisper, reply, emote, or
  whichever chat tab is open.
- **Special characters:** click a line's **Ω** icon to pick from over 700 characters the game's
  chat can show (★ ♥ → and many more).
- **Placeholders:** `{time}`, `{today}`, `{random 1 6}`, `{map}` and more, filled in as the
  message is sent.
- **Chat links:** paste waypoint and item links into a line, and they work in game.
- **Variety:** **Send one line at random** picks one of a macro's lines each time (not in
  chains).
- **Long lines:** a counter shows how close you are to the game's 199-character limit, and
  **Split into two lines** fixes one that's over.

![Chat lines sent by a two-line macro](https://raw.githubusercontent.com/Marthisdil/GW2_Chat_Messages/main/docs/images/chat-result.png)

### Send

- **Hotkeys:** give a macro its own key, with Ctrl, Alt or Shift if you like (mouse buttons 3
  to 5 need one of them). The addon warns you if it's already a game key or a Nexus keybind.
- **All your hotkeys in one window:** what each key sends, where it works, and what's wrong with
  it, like the same key twice or a game key.
- **Quick menu:** right-click the chat bubble icon in the Nexus bar, or set a key to open it as
  a small window at your mouse. It has your favourites (pin macros, folders, chains and scheduled
  macros on top), recently sent macros and a search box.
- **On-screen buttons:** a button for a macro, or for a folder that opens its list. Drag it,
  lock it, or hide them all with a key.
- **Button boxes:** many buttons as coloured squares in one small window, each with its own colour
  and letters or one of 338 game symbols. Chains and scheduled macros go in too: a countdown, and
  the **Send** box opens beside it when it's time.
  [How button boxes work](https://github.com/Marthisdil/GW2_Chat_Messages/wiki/Button-Boxes)
- **Send now** in the library, and **Preview** to see how your lines will read in chat without
  sending anything.
- **Wait until I've finished typing in chat:** optional. A macro you send while chat is open
  goes out once you close it (not for hotkeys).

![The quick menu](https://raw.githubusercontent.com/Marthisdil/GW2_Chat_Messages/main/docs/images/quick-menu.png)

![A button box with coloured squares](https://raw.githubusercontent.com/Marthisdil/GW2_Chat_Messages/main/docs/images/button-box.png)

![The Hotkeys window](https://raw.githubusercontent.com/Marthisdil/GW2_Chat_Messages/main/docs/images/hotkeys-window.png)

### Share and import

- **Paste a list, get macros:** copy your callouts out of Notepad or Discord, and every line
  becomes a macro of its own. You see them all before anything is added.
- **Share codes:** copy a macro, folder or chain as one line of text, paste it into Discord,
  and your friend pastes it into their Import window. A very long one doesn't fit in one
  Discord message: send a file then.
  [How share codes work](https://github.com/Marthisdil/GW2_Chat_Messages/wiki/Share-Codes)
- **Files and clipboard:** export one macro, a selection or your whole library as `.json` (or a
  macro as `.txt`). English, German, French and Spanish chat commands work in text files.
- **Safe imports:** a preview shows what will happen before anything changes, and **Undo
  import** puts it back.
- **From Blish HUD:** bring over your Chat Shorts macros.

### Safe for your game

- Keys go only to the game window, chat opens with your own Chat key, and a macro won't fire
  while you're typing.
- Hotkeys are read, never blocked: the key still does its normal job in game, so pick one you
  don't use.
- A line with a symbol that can't be typed (like ★) is pasted. That's the only time the addon
  presses Ctrl+V, never while you hold a key, and your clipboard's text is put back.
- While you play, the addon costs about 0.04 ms a frame
  ([how that's measured](https://github.com/Marthisdil/GW2_Chat_Messages/wiki/Frame-Rate)).

### Help, backups and extras

- **Send log:** "did my hotkey fire?" It lists your last sends and why one didn't go.
- **Check my setup** shows what the addon needs and what to do about anything missing.
- **Report a problem** or **Suggest a feature** from the library's **?** menu. GitHub's form
  opens in your browser, filled in, for you to check and submit. Nothing is sent by itself.
- **Discord Post** in the same menu opens the addon's
  [Community Addons post on the Raidcore Discord](https://discord.com/channels/410828272679518241/1580590791758323772).
- **Backups** on the schedule you choose, with restore (and a weekly safety copy while they're
  off).
- **Getting going:** an Examples folder, a short tour, and **What's new** after updates.
- **Looks and language:** text size, Pie UI's colours if you use it, and English, German,
  French, Spanish and Brazilian Portuguese (or your own language file).

### Advanced options

A few extras stay hidden behind the **Advanced options** box (in the settings' **Advanced**
tab), so the addon stays simple. It's off by default.

- **Text file links:** keep a macro in step with a `.txt` file, both ways.
- **Cooldown:** make a hotkey wait before it sends that macro again.
- **Raw text:** edit lines the way you'd type them in game.
- Importing **A whole library**, and **Keep hotkeys** on import.
- **Clear a picture or file from my clipboard to send a pasted line:** what was on the
  clipboard is lost.

[More about Advanced options](https://github.com/Marthisdil/GW2_Chat_Messages/wiki/Advanced-Options)

### Getting started

1. Install it from this page (or copy `GW2_Chat_Messages.dll` into the `addons` folder of your
   Guild Wars 2 folder).
2. In Nexus > Options > Game Keybinds, set your **Chat** key (and **Squad Broadcast** if you're
   a commander): the addon uses them to open chat.
3. Left-click the chat bubble icon in the Nexus bar. The **Examples** folder shows what a macro
   can do, and a short tour walks you through the library.

The [Quick start guide](https://github.com/Marthisdil/GW2_Chat_Messages/wiki/Quick-Start-Guide)
takes you from there, and the [wiki](https://github.com/Marthisdil/GW2_Chat_Messages/wiki)
explains every feature.

### Macros and ArenaNet's policy

ArenaNet's macro policy allows macros while you're at the keyboard, as long as they don't
exploit the game or give an unfair advantage, and each one is a single action you start again
yourself. This addon only types chat: you start every send, one press sends a macro's lines
once, and it never uses skills, moves your character or sends while you're away. Read
ArenaNet's own pages, and how the addon fits them:
[ArenaNet's policies](https://github.com/Marthisdil/GW2_Chat_Messages/wiki/ArenaNet-Policies).

It's unofficial: ArenaNet and NCSOFT haven't made, reviewed or endorsed it, and you use it at
your own risk.

### Thanks

Modelled on [Chat Shorts](https://github.com/agaertner/bhm-chat-macros), the Blish HUD module by
Nekres. Thank you to Delta and the Raidcore team for Nexus. The button boxes' icons are from
[game-icons.net](https://game-icons.net), made by its artists (CC BY 3.0).

---

## Before submitting, check

- The release is out, and the direct download URL above downloads the DLL.
- The ArenaNet policy paragraph matches the
  [ArenaNet-Policies](https://github.com/Marthisdil/GW2_Chat_Messages/wiki/ArenaNet-Policies)
  wiki page (it's the longer version; I kept this one short).
- The summary fits the form's length limit (it's 99 characters).
