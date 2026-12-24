# Meta chain packs

Ready-made [chains](Chained-Macros) for Guild Wars 2's meta events and world bosses: the callouts
for each step, with waypoint links. You download a pack and [import](Import-and-Export) it; they
aren't built into the addon. The messages are in English.

## What to import

**One file per pack: `<name>.json`. That's all you need.**

The `packs` folder on GitHub also holds files you **don't** import:

| Don't import | What it is |
|---|---|
| `<name>.facts.json` | The game facts the pack was built from, kept so the pack can be checked and rebuilt. It isn't a macro file: the Import window says it isn't a Chat Messages export. |
| the `src` folder | The source the packs are built from. |

Take any packs you like. None of them needs another.

| Pack | File to import | Chains | Macros |
|---|---|---|---|
| World bosses | [world-bosses.json](https://github.com/Marthisdil/GW2_Chat_Messages/blob/main/packs/world-bosses.json) | 13 | 59 |
| Core Tyria | [core-tyria.json](https://github.com/Marthisdil/GW2_Chat_Messages/blob/main/packs/core-tyria.json) | 44 | 173 |
| Living World Season 2 | [living-world-season-2.json](https://github.com/Marthisdil/GW2_Chat_Messages/blob/main/packs/living-world-season-2.json) | 2 | 11 |
| Heart of Thorns | [heart-of-thorns.json](https://github.com/Marthisdil/GW2_Chat_Messages/blob/main/packs/heart-of-thorns.json) | 4 | 25 |
| Living World Season 3 | [living-world-season-3.json](https://github.com/Marthisdil/GW2_Chat_Messages/blob/main/packs/living-world-season-3.json) | 7 | 30 |
| Path of Fire | [path-of-fire.json](https://github.com/Marthisdil/GW2_Chat_Messages/blob/main/packs/path-of-fire.json) | 7 | 32 |
| Living World Season 4 | [living-world-season-4.json](https://github.com/Marthisdil/GW2_Chat_Messages/blob/main/packs/living-world-season-4.json) | 10 | 50 |
| The Icebrood Saga | [icebrood-saga.json](https://github.com/Marthisdil/GW2_Chat_Messages/blob/main/packs/icebrood-saga.json) | 8 | 41 |
| End of Dragons | [end-of-dragons.json](https://github.com/Marthisdil/GW2_Chat_Messages/blob/main/packs/end-of-dragons.json) | 7 | 37 |
| Secrets of the Obscure | [secrets-of-the-obscure.json](https://github.com/Marthisdil/GW2_Chat_Messages/blob/main/packs/secrets-of-the-obscure.json) | 5 | 26 |
| Janthir Wilds | [janthir-wilds.json](https://github.com/Marthisdil/GW2_Chat_Messages/blob/main/packs/janthir-wilds.json) | 6 | 30 |
| Visions of Eternity | [visions-of-eternity.json](https://github.com/Marthisdil/GW2_Chat_Messages/blob/main/packs/visions-of-eternity.json) | 4 | 21 |

You need version 2026.12.17.1920 or newer. The note on each chain (start times and sources) only
shows in versions released after that one.

## Import a pack

1. Click the pack's file in the table, then GitHub's **Download raw file** button (the arrow
   above the file). Keep the name ending in `.json`.
2. Put the file in `<GW2>\addons\GW2_Chat_Messages\imports\` (in the addon: **Import and
   export** > **Import...** > **Open imports folder**).
3. In the Import window choose **Macros** (not **A whole library**), and click the file in the
   list. If it's not there yet, click **Refresh**.
4. The preview shows one folder of chains under a **Chains** heading. Import it.

The folder is now under **Chains** in your library. No [advanced option](Advanced-Options) is
needed, the packs bring no hotkeys, and nothing is sent by importing.

## Use a chain

1. Open the pack's folder, select the chain for your map and tick **Show a button on the
   screen**. Each chain gets its own [window](Chained-Macros#the-chain-window-on-the-screen).
2. Its first step, **Formup**, goes to **map chat**. Every later step goes to **squad chat**
   (without broadcast), so be in a squad for those.
3. Click the middle button to send the current step, then **Next >** to move on. Sending alone
   never moves the chain.

Away from the chain's map its window is dimmed. Start times in a chain's note are in **UTC**.
Read a chain's lines before your first run and change whatever you like: they're your macros
now.

## Getting a newer copy of a pack

Importing again doesn't update your chains: the new ones are added beside the old, with " (2)"
on their names. To replace a pack, delete its folder under **Chains** first, then import the new
file. Export anything you changed in it before you delete it.

## Credits

The packs' schedules, waypoints and event steps are facts from the
[Guild Wars 2 Wiki](https://wiki.guildwars2.com/) (GNU FDL 1.3; no wiki text copied) and the
Guild Wars 2 API. Game names and content belong to ArenaNet: see
[ArenaNet's policies](ArenaNet-Policies).
