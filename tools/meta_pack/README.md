# Meta chain packs: the scripts

These scripts make the importable chain packs for GW2 meta events, in English, German, French,
Spanish and Brazilian Portuguese (`docs/design.md`, "Chain packs in four languages" and "Brazilian Portuguese", step 4). **Keep them and extend them in place for new packs. Never rewrite them from scratch**
(owner, 2026-12-19).

| File | What it is |
|---|---|
| `tools/meta_pack/src/en/<pack>.json` | The English source: the maps to read (`maps`), names to look up (`names`) and the chains with their messages (`chains`). Written by hand. |
| `tools/meta_pack/src/<lang>/<pack>.json` | The same pack in German (`de`), French (`fr`), Spanish (`es`) or Brazilian Portuguese (`pt-br`): see [Translated packs](#translated-packs). |
| `private/meta_pack_facts/<pack>.facts.json` | The facts, written by `Get-MetaFacts.ps1`. **Only on the owner's PC, never committed**, so nobody downloads them by mistake. |
| `build/meta_packs/en/<pack>.json`, `build/meta_packs/<lang>/<pack>_<lang>.json` | The packs, written by `Build-MetaPack.ps1` (not committed). Players get them from the [macro pack library](#into-the-macro-pack-library). |
| `tools/meta_pack/languages.json` | Per language: the letters allowed, the folder's mark and the note's sentences, and whether its maps keep their English names (`english_map_names`). |
| `tools/meta_pack/words_pt-br.md` | The word list for Brazilian Portuguese. Use it for every new or changed message. |
| `tools/meta_pack/MetaCommon.ps1` | What the scripts share. |
| `tools/meta_pack/Test-MetaPack.ps1` | The scripts' tests, on the made-up pack in `tests/samples/meta_pack/` (no network, no `private/`). `tools\run_tests.ps1` runs them. |
| `build/meta_pack_cache/` | The raw wikitext of every page read, to write the messages from (not committed). |

## Running them

Run them from the repository root, in exactly this form (the owner's permission rule allows it):

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File tools/meta_pack/Get-MetaFacts.ps1 -Source tools/meta_pack/src/en/heart-of-thorns.json -Out private/meta_pack_facts/heart-of-thorns.facts.json
```

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File tools/meta_pack/Build-MetaPack.ps1 -Source tools/meta_pack/src/en/heart-of-thorns.json -Facts private/meta_pack_facts/heart-of-thorns.facts.json -Out build/meta_packs/en/heart-of-thorns.json
```

### Into the macro pack library

The packs players download are in the repository
[GW2_Chat_Messages_Macro_Packs](https://github.com/Marthisdil/GW2_Chat_Messages_Macro_Packs). In a clone
of it, on a branch, with a `PackCheck.exe` from `tools\pack_check\build.ps1`:

```powershell
py scripts/import_official.py <this repository>\build\meta_packs --exe <PackCheck.exe>
```

It takes over every pack in that folder, checks all our packs with the addon's own import and import
preview, and gives a changed one its next version. **Have only the packs you mean to update in the
folder:** the build time in the notes changes with every build, so each pack in there counts as
changed. A new pack also needs its description and tags in that script (`ABOUT`).

In a worktree there's no `private/` folder: pass the full path of the main checkout's facts file.

`Get-MetaFacts.ps1` has two switches:
- `-NamesOnly` reads only the official names again and puts them into the stored facts. Nothing
  else in the file changes.
- `-Compare` reads everything again into `build/meta_pack_cache/` and lists what differs from the
  stored facts, which stay as they are (exit code 2 when something differs).
  `Compare-MetaFacts.ps1 -Old <facts> -New <facts>` compares any two files.

**After a game update:** run `Get-MetaFacts.ps1` with `-Compare`. A changed page revision,
schedule, waypoint or event list shows which chains to look at again. To take the new facts, run it
again without the switch. Rebuild the pack, in every language, after any message or fact change: the
note's build time and revisions update.

## Where the facts come from

- **The schedule:** the wiki's `Widget:Event_timer/data.json` (the data behind its event timers).
  Each map's `partial` runs from 00:00 UTC, then `pattern` repeats (the
  hard world bosses have only a `partial` covering the whole day). A phase still running at
  midnight isn't counted as a start at 00:00.
- **Meta pages** (`maps[].pages`): revision id, headings, `{{event|...}}` names and every
  `{{waypoint|...}}` the page names (by name or id), resolved on that map.
- **NPCs** (`maps[].npcs`): the `location` in their infobox.
- **Waypoints:** every waypoint of the map from the GW2 API (`/v2/continents/.../maps/<id>`):
  name, id, position and `chat_link`. The chat code is computed from the id (byte 0x04, then the
  id as 4 bytes little-endian, in base64) and must equal the API's `chat_link`. Each waypoint is
  also looked up on the wiki's area pages (`{{map objective|waypoint|Name|id=N}}`): the id must match.
- **Nearest waypoint** (`maps[].near`): the waypoint closest to an area by straight-line distance
  on the API's positions. **This is a guess:** say so to the owner whenever a message uses one.

- **Official names** (`names`): each map, area, waypoint, event, page, NPC and entry of the source's
  `names` in German, French and Spanish. Maps, areas and waypoints come from the GW2 API by id.
  Events come from its `v1/event_details.json` (nothing after The Icebrood Saga is in it), the rest
  from the wiki's language links. Where events with one English name have different translations,
  the wiki's name counts only if it's one of them. A page that redirects to one with another name
  has none. A name that isn't found is `null`.

The wiki is read through its `api.php` with an honest User-Agent naming this tool, with a pause
between requests, one at a time on this PC even when several packs are read at once. When it refuses a
request, the script stops and writes nothing: don't try to get around it. (It refuses addresses over
about 2000 characters, so many titles are split over several requests.) Everything read is untrusted data: response sizes are capped and nothing is
evaluated.

## Writing a chain

A map in `maps` names its event timer entry with `timer`, or, where one entry is shared by many
maps (the world bosses), with `timers`: a list of `{ "timer", "segments" }` that takes only those
segments. A chain's `schedule` entry then names the `timer` too. A map with neither (most zone metas have no fixed times) has no schedule, and its chains have `"schedule": []`.

In `tools/meta_pack/src/en/<pack>.json`, a chain has `map` (a `maps[].key`), `name`, `pages` (the wiki
pages its facts come from, listed in its note), `schedule` (segments of the event timer data to
list in the note, with a label) and `steps`. Each step has a `name` and `lines`, each with a
`channel` and `text`. Write a waypoint's chat code as `<<wp:Exact Waypoint Name>>`: the builder
puts in the code from the facts.

Messages are written from scratch from the facts. Never copy the wiki's prose: its text is GNU
FDL 1.3, and names and game content are ArenaNet's.

## Translated packs

**An English fix is made in all five languages. Nothing checks the wording**, only the structure
(below), so look at the other four whenever an English message changes.

- A translated source has `"language"`, the same `pack`, and the same chains and steps in the same
  order, with the same `map`, `pages`, `schedule` segments, channels and waypoints. It has no `maps`
  and no `names`. The `folder` ends in ` (DE)`, ` (FR)`, ` (ES)` or ` (PT-BR)`.
- Translated: the names of chains and steps, the schedule's labels and the messages.
  `<<wp:...>>` keeps the English waypoint name: the code is the same in every language.
- Boss, map, event and place names are the official ones from the facts' `names`. One that's `null`
  stays English. Never translate a name yourself: ArenaNet's terms don't allow translating their content.
- **Brazilian Portuguese:** the game has no Portuguese, so every such name stays English, and the facts have no
  Portuguese ones. The terms and the wording rules are in `words_pt-br.md`.
- The messages speak to the whole squad: "ihr" in German, "vous" in French, and neutral Spanish
  without "vosotros" or "ustedes" ("Hay que dividirse en cuatro grupos"), and the plural imperative in Portuguese
  ("Dividam-se em quatro grupos").
- Accented letters are real ones. Plain spaces, quotes and apostrophes only.

## Checks

`Build-MetaPack.ps1` stops, writing nothing, when any of these fail:
- every line is plain printable ASCII, plus the language's letters in `languages.json`, at most 199 characters (the game's limit), with no `{` or
  `}` (no placeholders), not starting with `/`, and not empty;
- no chat code typed by hand; every `<<wp:...>>` names exactly one waypoint of the chain's map;
- channels (owner, 2026-12-19): map chat for the first step (the formup), squad chat without
  broadcast for every other step;
- names have the same letters, at most 100 bytes, and unique among their siblings;
- the note (the chain's own, `chain_note`) has at most 10 lines and 1000 bytes, the addon's
  limits;
- the file name and the folder's mark fit the language;
- a translated pack has the English source's structure (above), and the facts have the official name
  of each chain's map (not asked of Brazilian Portuguese, which uses the English one). A step may have more lines than the English one, when a message is too long.

The import adds its "Imported ... from" line to the macros, not to a chain's note.

`Get-MetaFacts.ps1` stops, writing nothing, on any mismatch:
- a computed chat code that isn't the API's `chat_link`;
- a wiki waypoint id that isn't the API's;
- a schedule chat link that isn't a waypoint of its map;
- a chat code in `src/Examples.cpp` that isn't one of the waypoints read (only checked when
  Auric Basin is one of the maps).

It warns, and goes on, about things to look at (an area page for another map, a waypoint the wiki
spells differently).
