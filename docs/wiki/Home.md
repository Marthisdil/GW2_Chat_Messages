# GW2 Chat Messages

GW2 Chat Messages is a [Nexus](https://raidcore.gg/Nexus) addon for Guild Wars 2. It keeps your
chat macros in folders and types them into chat for you.

[![Watch the overview video: GW2 Chat Messages, see what it does](../images/overview-video.png)](https://youtu.be/K3zqrQsyKfw)

> More screenshots for these pages are coming soon.

These pages describe the newest version; a few features may still be on their way in the next
release.

![The macro library window](../images/library-window.png)

## Pages

- [Quick start guide](Quick-Start-Guide): from install to your first macro, hotkey, quick menu,
  on-screen button and chain, in a few short steps.
- [Installation](Installation): install the addon and set the keys it needs.
- [Uninstalling](Uninstalling): remove the addon through Nexus or by hand; your macros and
  settings stay unless you delete their folder.
- [The macro library](The-Macro-Library): folders, macros, A-Z order, drag and drop.
- [Chained macros](Chained-Macros): macros in an order of their own, under Chains in the library,
  sent one at a time from a small on-screen window with Prev and Next, with a step-by-step example
  (a meta event).
- [Scheduled macros](Scheduled-Macros): macros with times. A small box on the screen reminds you, and
  your click sends them, with examples (a squad advert every 15 minutes, a weekly guild rally).
- [Schedule chains](Schedule-Chains): one event made of stages, each with its own message, timer and count,
  followed by one box on the screen, with an evening in WvW as the example.
- [Editing macros](Editing-Macros): lines, channels, whispers, squad broadcasts,
  special characters, raw text.
- [Sending macros](Sending-Macros): Send now, hotkeys, the quick menu and on-screen buttons.
- [Button boxes](Button-Boxes): many on-screen buttons as coloured squares in one small window, in the
  order, colours and letters you choose.
- [Game keys](Game-Keys): how the hotkey warnings know your game and Nexus keys, which files
  are read (never changed), and how to keep them up to date.
- [Filters](Filters): limit a macro, or a whole folder, to game modes and maps.
- [Placeholders](Placeholders): `{time}`, `{random}`, `{map}` and more.
- [Import and export](Import-and-Export): share and back up macros, with a preview and undo.
- [Share codes](Share-Codes): a macro, folder or chain as one line of text for Discord, and how
  the codes are made and read.
- [Get packs](Get-Packs): find ready-made macros and chains in the macro pack library, from other
  players and from me, and add them to yours without leaving the game.
- [Share a pack](Share-a-Pack): put your own macros or a chain into the pack library, starting in the game.
- [Meta chain packs](Chain-Packs): ready-made chains for meta events and world bosses, and which
  pack to get.
- [Languages](Languages): show the addon in English, German, French, Spanish, Brazilian
  Portuguese, or a language file of your own.
- [Files and data](Files-and-Data): where your macros are saved.
- [Backups and restore](Backups-and-Restore): backups on a schedule you choose, and putting
  one back.
- [Advanced options](Advanced-Options): the features kept behind one checkbox (text file links,
  cooldowns, Raw text and more), and why.
- [Frame rate](Frame-Rate): how the addon keeps from costing the game frames, how that's
  measured, and the results.
- [Safety and troubleshooting](Safety-and-Troubleshooting): how sending stays safe, and what the
  error messages mean.
- [FAQ](FAQ): what happens to your macros when you uninstall or update, damaged files, and
  moving to another PC.
- [Reporting a problem](Reporting-a-Problem): how to send a bug report or an idea, and what to put in it.
- [Building from source](Building-From-Source): compile the addon yourself and install your own
  build.
- [ArenaNet's policies](ArenaNet-Policies): the macro policy, what the addon is for (and not
  for), and the disclaimer.

## In short

New here? Follow the [Quick start guide](Quick-Start-Guide).

1. Open the library by left-clicking the chat bubble icon in the Nexus bar. The first time, it
   opens by itself with the [example macros](The-Macro-Library#the-examples-folder) to look at
   and try, and a [welcome](The-Macro-Library#the-welcome-and-the-tour) that offers a short
   tour.
2. Make a macro: give it one or more lines, each with its own channel and message.
3. Send it with **Send now**, a hotkey of your own, the quick menu (right-click the chat
   bubble icon) or an on-screen button.

## License

Since version 2026.12.09.1951, the addon is licensed under the GNU LGPL v3 (LGPL-3.0-only): see
[COPYING.LESSER](https://github.com/Marthisdil/GW2_Chat_Messages/blob/main/COPYING.LESSER) and
[COPYING](https://github.com/Marthisdil/GW2_Chat_Messages/blob/main/COPYING). The first release,
2026.12.09.0548, keeps the GPLv3 it was published under.

The open source code and fonts built into the addon keep their own licences. To read them in the
game, click **Licences** under the version at the end of any tab in the addon's settings.

## Credits

The addon is modelled on [Chat Shorts](https://github.com/agaertner/bhm-chat-macros), a
[Blish HUD](https://www.blishhud.com) module by Nekres
([agaertner on GitHub](https://github.com/agaertner)): its feature set, and a few facts from it
(the chat commands in each game language, the channel colours, the name length limit). No code
was copied; this addon was written from scratch in C++ for Nexus.

Thank you to Delta and the RaidCore team for [Nexus](https://raidcore.gg/gw2/nexus), the addon
loader this addon runs in, and for the excellent Nexus API documentation
([Nexus on GitHub](https://github.com/RaidcoreGG/Nexus)).

To match [Pie UI](https://github.com/PieOrCake/pie_ui)'s theme, I use the cross-addon API that its
author, [PieOrCake](https://github.com/PieOrCake), publishes for other addons. Thank you for
making it available.

It's built with [Dear ImGui](https://github.com/ocornut/imgui) by Omar Cornut and
[JSON for Modern C++](https://github.com/nlohmann/json) by Niels Lohmann (all licences:
[third-party notices](https://github.com/Marthisdil/GW2_Chat_Messages/blob/main/THIRD-PARTY-NOTICES.txt)).
Thank you also to the writers of the [Guild Wars 2 Wiki](https://wiki.guildwars2.com/).

The [special character window](Editing-Macros#the-special-character-window) draws with a font made
from [JuliaMono](https://github.com/cormullion/juliamono) by [cormullion](https://github.com/cormullion)
and [M PLUS 1p](https://github.com/google/fonts/tree/main/ofl/mplus1p) by the M+ Project Authors,
both under the [SIL Open Font License 1.1](https://openfontlicense.org). Thank you for sharing them.

The icons on the [button boxes'](Button-Boxes) squares come from [game-icons.net](https://game-icons.net), under
[CC BY 3.0](https://creativecommons.org/licenses/by/3.0/). Icons made by Lorc, Delapouite, Skoll, Sbed, Caro Asercion, Aussiesim,
Carl Olsen, DarkZaitzev, HeavenlyDog and John Colburn. Changed: turned into a font, without their black background. Thank you for
sharing them.

## Guild Wars 2

This is an unofficial, fan-made addon. It isn't made, approved or endorsed by ArenaNet or NCSOFT.

> © ArenaNet LLC. All rights reserved. NCSOFT, ArenaNet, Guild Wars, Guild Wars 2, GW2, Heart of
> Thorns, Path of Fire, End of Dragons, Secrets of the Obscure, Janthir Wilds, Visions of Eternity,
> and all associated logos, designs, and composite marks are trademarks or registered trademarks of
> NCSOFT Corporation. All other trademarks are the property of their respective owners.
