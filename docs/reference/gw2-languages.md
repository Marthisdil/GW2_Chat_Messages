# Languages in Guild Wars 2, Nexus and the addon

Research for `docs/todo.md`, "more languages that need no new fonts", "Show every letter a player
can type" and "languages that need other fonts", gathered 2026-12-24. The design that came out of
it: `docs/design.md`, "Brazilian Portuguese".

**How sure this is:** the GW2 wiki and the official forum refuse automated reading (403), so what's
said here about them comes from search results, not from the pages. Nexus' source, the fan projects
and the fonts were read directly. Nothing here was tried in game for this research; the game chat
results are our own from `gw2-chat-characters.md`.

## The game

- **Client languages:** English, French, German (text and voice) and Spanish (text only). China has
  its own client, in Chinese only.
- **No more are planned:** forum threads quote ArenaNet (December 2017) saying so, and that it can't
  use translations made by the community. No newer statement was found.
- **Simplified Chinese is hidden in the normal client.** Addons such as Lang5 switch it on by
  changing the game's memory; its author warns that it's at the player's own risk.
- **Letters the client doesn't support** still travel in a chat message: copied out of chat, they're
  the real characters. The chat font just can't draw them, so the reader sees blanks.

## How players manage

- They write in Latin letters (Russian "translit", Japanese romaji) or in English.
- Since 2026 there are unofficial mods that change the running game: GlyphCore draws Cyrillic and
  Korean, and Russian and Korean translations are built on it. Only players who have one see those
  letters.
- CatBridge, a separate program, translates chat in both directions.

## Which letters show

"Our windows" is the font Nexus gives addons (Menomonia). "Game chat" is the largest chat size, on a
Western PC.

| Language | Our windows, Nexus 2026.12.8 | Our windows, the next Nexus (expected) | Game chat |
|---|---|---|---|
| Portuguese, Italian, Dutch, Swedish, Danish, Norwegian | all | all | all |
| Finnish | `š ž` show `?` (rare in Finnish) | all | all |
| Polish | most accented letters `?` | all | blank: ą ć ę ń ś ź ż |
| Czech, Slovak | some `?` | all | blank: č ď ě ň ř ť ů ĺ ľ ŕ |
| Hungarian | ő ű `?` | all | blank: ő ű |
| Turkish | ğ ş ı İ `?` | all | blank: ğ ş İ |
| Romanian | ă ș ț `?` | nearly all | blank: ă ș ț |
| Russian, Ukrainian, Greek | `?` | all | blank |
| Chinese | `?` | all | the 16 characters tried show |
| Korean | `?` | all | 16 tried: only at the smallest size |
| Japanese | `?` | all | kana blank |

**An open contradiction:** in a 2021 forum thread a player says Polish, Czech, Hungarian and Turkish
letters all work in chat. Our test (session AG) found them blank, but only at the largest size; lines
P40 to P47 of `paste-test.txt` were never tried at the smallest, which uses another font. Try them
before any work on those languages.

## Nexus

- It lists 12 languages: en, de, fr, es, cn, tw, kr, pt-br, cz, it, pl, ru.
- **Nexus 2026.12.8** asks its fonts for Latin with Central European letters, but Menomonia has only
  3 of the 128 letters in Latin Extended-A (Œ œ Ÿ), so the others show as `?` (in-game check B6).
- **The next Nexus** (its `main` branch, read 2026-12-24, not released) looks up a missing letter the
  first time it's drawn, in Windows' Microsoft YaHei and Malgun Gothic. Counted in this PC's files,
  YaHei has all of Cyrillic, Greek and kana, the 20,902 CJK characters checked and 122 of the 128
  Latin Extended-A letters; Malgun Gothic is there for Korean. If it's released like that, our `?`
  should go away without any font of ours. On Linux those two fonts may be missing.

## Who might use it

Steam reviews by language, from SteamPeaks (read 2026-12-24; Steam players only, and the page lists
only these six):

| English | Brazilian Portuguese | Spanish | German | French | Russian |
|---|---|---|---|---|---|
| 19,116 | 2,324 | 1,661 | 1,568 | 1,005 | 841 |

There's no public count of players per language.

## Sources

- GW2 Wiki: [Options](https://wiki.guildwars2.com/wiki/Options), [FAQ](https://wiki.guildwars2.com/wiki/FAQ)
- Official forum: [Cyrillic](https://en-forum.guildwars2.com/topic/96049-cyryllic-ingame/),
  [Japanese](https://en-forum.guildwars2.com/topic/97553-japanese-language-input-support-%E6%97%A5%E6%9C%AC%E8%AA%9E/),
  [Brazilian Portuguese](https://en-forum.guildwars2.com/discussion/32921/guild-wars-2-translated-into-brazilian-portuguese)
- Fan projects: [GlyphCore](https://github.com/nourlie/GlyphCore),
  [Russian translation](https://github.com/K13or/crowdsource),
  [Korean patch](https://github.com/motionsilse/gw2-korean-patch),
  [CatBridge](https://github.com/motionsilse/CatBridge),
  [Lang5](https://github.com/cy-sp-howard/lang5), [Lang5 Nexus CN](https://github.com/DayuGuo/lang5-nexus-cn)
- Nexus: [source](https://github.com/RaidcoreGG/Nexus), [translations](https://github.com/RaidcoreGG/Nexus-Translations)
- [SteamPeaks: Guild Wars 2 reviews](https://steampeaks.com/app/1284210/guild-wars-2/reviews)
