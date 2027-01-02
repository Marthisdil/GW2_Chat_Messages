# GW2 Chat Messages

Chat macros for Guild Wars 2, as a [Nexus](https://raidcore.gg/Nexus) addon.

**New here? Read the [Quick start guide](https://github.com/Marthisdil/GW2_Chat_Messages/wiki/Quick-Start-Guide).**

> Download it from the [latest release](https://github.com/Marthisdil/GW2_Chat_Messages/releases/latest).

[![Watch the overview video: GW2 Chat Messages, see what it does](docs/images/overview-video.png)](https://youtu.be/K3zqrQsyKfw)

## What it does

GW2 Chat Messages keeps your chat macros in a library you organise yourself, and types them into
chat for you, from a hotkey, a menu or a button.

![The macro library window](docs/images/library-window.png)

- **Folders:** keep macros in folders nested up to 6 levels deep (for example
  expansion › map › event), or at the top level. The library is sorted A–Z, or arrange it by hand.
  A search box finds macros by name, line text, hotkey or note. A macro shows its channel by colour,
  and in words too if you like (`[Party + Say]`). Give a folder any colour you like, so *Raids* or
  *WvW* stands out.
- **Chains:** put macros in order in a chain under **Chains** in the library, for a meta train or
  another event. Chain macros have no hotkeys, so nothing is sent out of order. Drag macros in,
  copy them, or make a chain from a folder. A small on-screen window shows the current step:
  one button sends it, and Prev and Next move along the chain. Ready-made
  [meta chain packs](https://github.com/Marthisdil/GW2_Chat_Messages/wiki/Chain-Packs) for the
  game's meta events and world bosses are in the
  macro pack library, in English, German, French, Spanish or Brazilian Portuguese (all but English machine-translated).
- **Get packs:** find ready-made macros and chains, mine and other players', in the
  [macro pack library](https://marthisdil.github.io/GW2_Chat_Messages_Macro_Packs/) and add them without
  leaving the game. You see every line before anything is added, and a pack always goes into folders of its own.
  When there's a newer version, you choose what to take: your own changes stay. Players rate the packs with 1 to 5
  stars.
- **Share your own:** right-click a folder, chain or macro to
  [share it](https://github.com/Marthisdil/GW2_Chat_Messages/wiki/Share-a-Pack) with every player. The addon fills in the
  form, and you check and submit it on GitHub.
- **Scheduled macros:** give a macro times, like every 15 minutes between 7:30 and 10:00 pm, or
  Thursdays at 7:15 pm. When one comes, a small box on the screen reminds you, and your click sends
  the macro. Nothing is ever sent by itself. It can play a sound too: one of Windows' or your own.
- **Schedule chains:** an event made of stages, like every 3 minutes while your guild forms up, then every
  10 minutes in the first hour. One box follows the whole evening, and each message waits for your click.
- **Multi-line macros:** each macro sends one or more lines, and each line goes to its own
  channel: say, map, party, squad (with broadcasts to the whole squad or one subgroup when you're commander or lieutenant), team, guild 1–6,
  whisper, emote, reply, or whichever channel is open. Edit them line by line, or as raw text
  typed the way you would in game (`/s hi`, `/w [Name] hi`). German, French and Spanish chat
  commands work too.
- **Special characters:** click a line's **Ω** icon to pick from over 700 characters the game's
  chat can show (★ ♥ → and many more).
- **Ways to send:**
  - **Hotkeys:** give any macro a key, with Ctrl, Alt or Shift if you like. Mouse 3, 4 and 5
    work too, with Ctrl, Alt or Shift. The left and right mouse buttons can never be hotkeys,
    not even with Ctrl, Alt or Shift: you click them all the time, and in GW2 Ctrl+click and
    Shift+click already do things (chat links, targeting), so a macro would go off by accident.
    The editor warns when a key is one of your game keys or a Nexus keybind (like F1 or Ctrl+T), and the
    **Hotkeys** window lists every key with what it sends and what's wrong with it.
  - **Quick menu:** right-click the chat bubble icon in the Nexus bar for nested menus, or press a
    key you choose to open it as a small window that stays open until you send, opens folders in
    place and can be dragged or kept in one spot. Your favourites (macros, folders, chains
    and scheduled macros) and the macros you sent last are at the top.
  - **On-screen buttons:** tick **Show a button on the screen** for a macro or a folder (or use
    **New** > **Button** in the library) and a small button appears on the screen. Click a
    macro's button to send it, or a folder's to open a list of what's in it beside the button.
    Drag a button by its grip, lock it in place, and hide or show them all with a keybind.
  - **Button boxes:** many buttons as coloured squares in one small window. Make one with **New** > **Button box...**, drag
    your buttons into it, and give each square its own colour, and letters or one of 338 symbols. Scheduled macros go in too:
    their square counts down, and the box with **Send** opens beside it when it's time.
  - **Send now** in the library. **Preview**, next to it, shows how your lines will read
    in chat, in the game's colours, with what's typed for them underneath, without sending anything.
  - A **send log** lists your last sends and what happened to each (sent, or why not), so "did
    my hotkey fire?" has an answer. It's kept only until the game closes, without your text.
- **Filters:** limit a macro, or a whole folder, to PvE, WvW or PvP, and to certain maps. A
  folder's filter applies to everything inside it, on top of each macro's own. Hotkeys and the
  quick menu only use macros that are active where you are, so one key can do different things
  in WvW and in PvE. Find maps by name (or pick one you've been to); names come from the official GW2 API.
- **Placeholders:** `{time}`, `{today}`, `{random 1 6}`, `{map}` and more, filled in when the
  message is sent.
- **Safe input:** it never interferes with normal game controls. Keys go only to the game window,
  chat opens with your own Chat key, and a macro won't fire while you're typing. A line with a
  symbol that can't be typed (like ★) is pasted: that's the only time the addon presses Ctrl+V,
  and never while you hold a key.
- **Import and export:** share or back up the whole library, a folder or one macro, as `.json`
  or `.txt` files or through the clipboard. Imports show a preview first (new, merged, renamed,
  replaced), and the last import can be undone. A friend's whole library (their `macros.json`)
  can be imported into a folder of its own, and so can your macros from Blish HUD's Chat Shorts
  module.
- **Paste a list, get macros:** copy your callouts out of Notepad or Discord and click **New** > **Paste a list...**:
  every line becomes a macro of its own.
- **Share codes:** copy a macro, a folder or a chain as one line of text and paste it into
  Discord; your friend pastes it into the Import window.
- **Advanced options:** extras most players never need stay hidden behind one checkbox, so the
  addon stays simple: **text file links** (keep a macro in step with a `.txt` file, both ways),
  hotkey cooldowns, Raw text, importing a whole library, keeping hotkeys on import, refreshing
  the map list by hand and clearing a picture or file off the clipboard so a pasted line can be
  sent.
- **Trash bin:** deleted folders and macros can be restored, until you empty the bin (can be
  turned off).
- **Reports from the game:** report a problem or suggest a feature from the library's **?** menu.
  The addon fills in what it knows, shows you all of it, and opens GitHub's form in your browser
  for you to check and submit. It never sends anything by itself.
- **Discord:** talk about the addon in its
  [Community Addons post on the Raidcore Discord](https://discord.com/channels/410828272679518241/1580590791758323772)
  (you need to be in that server), also under **Discord Post** in the **?** menu.
- **Backups:** copies of your library every few hours, days, weeks or months, as many as you
  choose, named with the date and time in UTC; a weekly safety copy if you leave them off. The
  Restore tab puts one back (with undo).
- **Text size:** make the addon's text bigger (or smaller) with the fonts Nexus provides; the
  windows resize to match.
- **Languages:** English, German, French, Spanish and Brazilian Portuguese, following Nexus' language or your own
  choice. Every message and key name is translated, and map names come in your language where
  the GW2 API has them. More languages can be added with a file (see [Contributing](#contributing)).

![A multi-line macro sent to several chat channels](docs/images/chat-result.png)

![The window of a chain, on its second step](docs/images/chain-window.png)

![A scheduled macro's box when its message is due](docs/images/scheduled-box-due.png)

![A schedule chain's box when a message of its second stage is due](docs/images/schedule-chain-box-due.png)

![The Get packs window with a pack selected](docs/images/get-packs.png)

![A pack's rating and Your rating in the Get packs window](docs/images/pack-rating.png)

![The Share to the pack library window, filled in](docs/images/pack-share.png)

![The quick menu](docs/images/quick-menu.png)

![A button box with coloured squares](docs/images/button-box.png)

![The Hotkeys window](docs/images/hotkeys-window.png)

## Quick start

1. Install [Nexus](https://raidcore.gg/Nexus). Then install **Chat Messages** from the addon
   library in Nexus, or download `GW2_Chat_Messages.dll` from the
   [latest release](https://github.com/Marthisdil/GW2_Chat_Messages/releases/latest) and copy it
   into `<GW2>\addons\`. Nexus keeps it up to date from then on.
2. In Nexus > Options > Game Keybinds, make sure your **Chat** key is set (and **Squad
   Broadcast** if you're a commander). The addon uses them to open chat.
3. Left-click the chat bubble icon in the Nexus bar to open the macro library. The **Examples**
   folder shows what a macro can do. Click **New** > **Macro**, type a message in its first line, and pick
   a channel if it shouldn't go to the chat tab that's open.
4. Press **Send now**, set a hotkey in the macro editor, or right-click the chat bubble icon for the
   quick menu.

Your macros are saved in `<GW2>\addons\GW2_Chat_Messages\macros.json`.

## Macro use and ArenaNet's policy

This addon is for **your convenience**: it types chat messages that you start yourself (a
hotkey, the quick menu, an on-screen button, a scheduled macro's box or **Send now**) into the
channels you chose. One press sends one macro once. It never sends on a timer or while you're away (a
scheduled macro only reminds you, and waits for your click), and it doesn't use skills, move your character or press any other game key.

**Don't try to use it to automate gameplay**, to play or stay "active" while you're away, or to
spam other players. ArenaNet allows macros only while you're at the keyboard, and only when they
give no unfair advantage: read their
[Policy: Macros and Macro Use](https://help.guildwars2.com/hc/en-us/articles/360013762153-Policy-Macros-and-Macro-Use) and
[Policy: Third-Party Programs](https://help.guildwars2.com/hc/en-us/articles/360013625034-Policy-Third-Party-Programs).
The addon's options page in Nexus links to the macro policy too.

GW2 Chat Messages is unofficial and isn't made, reviewed or endorsed by ArenaNet. You use it at
your own risk and are responsible for following ArenaNet's rules. More in the wiki's
[ArenaNet's policies](https://github.com/Marthisdil/GW2_Chat_Messages/wiki/ArenaNet-Policies) page.

## Documentation

Full usage documentation is in the [wiki](https://github.com/Marthisdil/GW2_Chat_Messages/wiki): installation, the macro
library, editing and sending macros, chains, Get packs and the meta chain packs, scheduled macros, schedule chains, filters, placeholders, import and
export, share codes, languages, files, backups, troubleshooting, frame rate and ArenaNet's policies.

## Building from source

```
git clone --recurse-submodules https://github.com/Marthisdil/GW2_Chat_Messages.git
msbuild GW2_Chat_Messages.sln /p:Configuration=Release /p:Platform=x64
```

The DLL is written to `build\Release\GW2_Chat_Messages.dll`. Copy it into `<GW2>\addons\`.

If you'd rather compile the addon than download a release, I wrote a step-by-step guide for
players: [Building from source](https://github.com/Marthisdil/GW2_Chat_Messages/wiki/Building-From-Source).
It covers what to install, fetching the code and its libraries, building, putting your DLL in
`<GW2>\addons\` and what's different about a build you made.

For editors that use clangd, each build also writes `build\compile_commands.json` (or run
`tools\compile_commands.ps1` yourself). It's never committed.

## Versioning

Versions look like `2026.11.21.1412`: the year, month, day and time (24-hour, `HHMM`) the
version was set, numbers only. Releases are full GitHub releases; test builds are GitHub
pre-releases, which Nexus only offers if you opt in. **The date and the time are both UTC**, not local time: `1412` is 14:12 UTC (8:12 in US
Central time), and an evening release in the Americas can carry the next day's date. The version
is set once per release, so test builds made in between keep the same number. It's shown in the
Nexus log and on the DLL's Properties > Details tab.

Each build also carries a **build stamp**: the git commit it was built from (`+changes` if it had
uncommitted edits) and the build time, also UTC, for example
`build db84a1e, 2026-11-21 19:20 UTC`. It's in the Nexus log line, under the version on the
addon's options page, in copied error reports and in the DLL's Properties (Comments), so two
builds with the same version can be told apart.

## Contributing

Translations, bug reports, ideas and code are all welcome. [CONTRIBUTING.md](CONTRIBUTING.md)
explains how, including how to translate the addon into your language with the files in
[localization/](localization/). The German, French, Spanish and Brazilian Portuguese
translations were made by AI, so corrections from native speakers would help a lot.

## Frame rate

The addon is drawn inside the game's frame, so I built it to cost no frames you can notice, with
the library open or closed, while sending, and with a big library:

- Nothing it does in a frame touches the disk or the network. Saving your macros, settings and
  backups goes to a background thread of its own, and so do the GW2 API lookups for map names.
- The frame never waits for that background work: it only picks up results that are ready.
- Nothing walks the whole library every frame. The tree, the search results and the quick
  menu's list are worked out once and kept until something they depend on changes.

To check this in game instead of guessing, my own builds have a frame recorder that times every
frame and the addon's part of it, with a sample library of over 1,000 macros. It's never in a
published release.

In a 10-minute recording with 1,065 macros, the addon took 0.038 ms of a 17 ms frame while
playing with the library closed (about 0.2%), 0.55 ms with the library window open, and 0.96% of
the frame over the whole test, with one frame over 2 ms (since fixed). It took six recordings and
five rounds of fixes to get there, and I'll keep re-checking it as the addon grows. The
[Frame rate](https://github.com/Marthisdil/GW2_Chat_Messages/wiki/Frame-Rate) wiki page has the
details, the test method, every recording's results and what's next.

## Credits

This addon is modelled on [Chat Shorts](https://github.com/agaertner/bhm-chat-macros), a
[Blish HUD](https://www.blishhud.com) module by Nekres
([agaertner on GitHub](https://github.com/agaertner)). I took its feature set as the starting
point, along with a few facts I learnt from it: the chat commands in the English, German, French
and Spanish clients, the chat channels' colours, and the length limit on names. No code was
copied: the module is written in C# for Blish HUD, and this addon was written from scratch in C++
for Nexus. Thank you for the module and the ideas.

Thank you to Delta and the RaidCore team for [Nexus](https://raidcore.gg/gw2/nexus), the addon
loader this addon runs in, and for the excellent Nexus API documentation
([Nexus on GitHub](https://github.com/RaidcoreGG/Nexus)).

To match [Pie UI](https://github.com/PieOrCake/pie_ui)'s theme, I use the cross-addon API that its
author, [PieOrCake](https://github.com/PieOrCake), publishes for other addons. Thank you for
making it available.

The addon's windows are drawn with [Dear ImGui](https://github.com/ocornut/imgui) by Omar Cornut,
its files are read and written with [JSON for Modern C++](https://github.com/nlohmann/json) by
Niels Lohmann, and it talks to Nexus and MumbleLink through RaidCore's headers. Thank you to
their authors. Their copyright notices and licences are in
[THIRD-PARTY-NOTICES.txt](THIRD-PARTY-NOTICES.txt).

Thank you to the writers of the [Guild Wars 2 Wiki](https://wiki.guildwars2.com/): the game's
default keys, the steps of the example chain and the facts in the chain packs come from it (GNU
FDL 1.3; facts only, no wiki text copied). Map names come from ArenaNet's Guild Wars 2 API.

Thank you to every player who shares a pack in the macro pack library. Each pack stays its author's, under
[CC BY 4.0](https://creativecommons.org/licenses/by/4.0/), and the addon shows the author's name with it.

The special character window draws with a small font I made from two open source fonts:
[JuliaMono](https://github.com/cormullion/juliamono) by [cormullion](https://github.com/cormullion),
for almost all of its characters, and
[M PLUS 1p](https://github.com/google/fonts/tree/main/ofl/mplus1p) by the M+ Project Authors, for the
Chinese, Japanese and Korean punctuation. Thank you for sharing them. Their copyright notices and
licence are under [License](#license).

The icons on the button boxes' squares come from [game-icons.net](https://game-icons.net). Icons made
by Lorc, Delapouite, Skoll, Sbed, Caro Asercion, Aussiesim, Carl Olsen, DarkZaitzev, HeavenlyDog and
John Colburn, under [CC BY 3.0](https://creativecommons.org/licenses/by/3.0/). I turned them into a
font, without their black background. Thank you for sharing them. Who made which icon is in
[THIRD-PARTY-NOTICES.txt](THIRD-PARTY-NOTICES.txt).

### Guild Wars 2

This is an unofficial, fan-made addon. It isn't made, approved or endorsed by ArenaNet or NCSOFT.

> © ArenaNet LLC. All rights reserved. NCSOFT, ArenaNet, Guild Wars, Guild Wars 2, GW2, Heart of
> Thorns, Path of Fire, End of Dragons, Secrets of the Obscure, Janthir Wilds, Visions of Eternity,
> and all associated logos, designs, and composite marks are trademarks or registered trademarks of
> NCSOFT Corporation. All other trademarks are the property of their respective owners.

## License

Since version 2026.12.09.1951, GW2 Chat Messages is licensed under the
[GNU Lesser General Public License v3](COPYING.LESSER) (LGPL-3.0-only). The LGPL is a set of
extra permissions on top of the [GNU General Public License v3](COPYING), so the repository has
both texts. The first release, 2026.12.09.0548, was published under the GPLv3 alone and keeps
that licence. The libraries in `vendor/` (Dear ImGui, nlohmann/json, the Nexus and MumbleLink
headers) keep their own MIT licences.

The notices and licences of everything built in are also in the addon itself: **Licences**, at the
end of every settings tab.

The special character window's built-in font ("Chat Symbols", `resources/fonts/symbols.ttf`) isn't
under the LGPL. It's a modified version of parts of two fonts and stays under their licence, the
[SIL Open Font License 1.1](https://openfontlicense.org):

- JuliaMono: Copyright (c) 2020 - 2023, cormullion, with Reserved Font Name JuliaMono
  ([licence](resources/fonts/LICENSE-JuliaMono.txt));
- M PLUS 1p: Copyright 2016 The M+ Project Authors
  ([licence](resources/fonts/LICENSE-MPLUS1p.txt)).

The button boxes' icon font ("Chat Game Icons", `resources/fonts/game-icons.ttf`) isn't under the LGPL
either. Its icons are from [game-icons.net](https://game-icons.net) and stay under
[Creative Commons Attribution 3.0](https://creativecommons.org/licenses/by/3.0/) (CC BY 3.0). The
artists and what was changed are under [Credits](#credits).

## AI Disclosure

This addon was built with the help of AI. Most of the code, design notes and documentation were
written by Claude, an AI model made by Anthropic, working with me in Claude Code. I set the
direction, decide what goes in, and review every change before it's merged.

I know some players aren't comfortable with AI being used to make software, and I respect that.
If that's how you feel, no hard feelings. There are other great chat macro tools out there, and
I'd rather you use one you're happy with.

I'm just a player who enjoys Guild Wars 2. I made this to send the messages I want while I play,
and I'm sharing it in case it's useful to you too.
