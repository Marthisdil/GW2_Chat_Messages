# Meta chain packs: the scripts

These two scripts make the importable chain packs for GW2 meta events (`docs/todo.md`, section 1a, item b). **Keep them and extend them in place for new packs. Never rewrite them from scratch**
(owner, 2026-12-19).

| File | What it is |
|---|---|
| `packs/src/<pack>.json` | The pack's source: the maps to read (`maps`) and the chains with their messages (`chains`). Written by hand. |
| `packs/<pack>.facts.json` | The facts, written by `Get-MetaFacts.ps1`. Committed, so a re-run shows what changed on the wiki. |
| `packs/<pack>.json` | The pack players import, written by `Build-MetaPack.ps1`. |
| `build/meta_pack_cache/` | The raw wikitext of every page read, to write the messages from (not committed). |

## Running them

Run both from the repository root, in exactly this form (the owner's permission rule allows it):

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File tools/meta_pack/Get-MetaFacts.ps1 -Source packs/src/heart-of-thorns.json -Out packs/heart-of-thorns.facts.json
```

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File tools/meta_pack/Build-MetaPack.ps1 -Source packs/src/heart-of-thorns.json -Facts packs/heart-of-thorns.facts.json -Out packs/heart-of-thorns.json
```

Then run `tools\run_tests.ps1`: `tests/PackTests.cpp` loads every `packs/*.json` through the
addon's own import and import preview.

**After a game update:** run `Get-MetaFacts.ps1` again and `git diff packs/*.facts.json`. A
changed page revision, schedule, waypoint or event list shows which chains to look at again.
Rebuild the pack after any message or fact change: the note's build time and revisions update.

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

The wiki is read through its `api.php` with an honest User-Agent naming this tool, with a pause
between requests. Everything read is untrusted data: response sizes are capped and nothing is
evaluated.

## Writing a chain

A map in `maps` names its event timer entry with `timer`, or, where one entry is shared by many
maps (the world bosses), with `timers`: a list of `{ "timer", "segments" }` that takes only those
segments. A chain's `schedule` entry then names the `timer` too. A map with neither (most zone metas have no fixed times) has no schedule, and its chains have `"schedule": []`.

In `packs/src/<pack>.json`, a chain has `map` (a `maps[].key`), `name`, `pages` (the wiki
pages its facts come from, listed in its note), `schedule` (segments of the event timer data to
list in the note, with a label) and `steps`. Each step has a `name` and `lines`, each with a
`channel` and `text`. Write a waypoint's chat code as `<<wp:Exact Waypoint Name>>`: the builder
puts in the code from the facts.

Messages are written from scratch from the facts. Never copy the wiki's prose: its text is GNU
FDL 1.3, and names and game content are ArenaNet's.

## Checks

`Build-MetaPack.ps1` stops, writing nothing, when any of these fail:
- every line is plain printable ASCII, at most 199 characters (the game's limit), with no `{` or
  `}` (no placeholders), not starting with `/`, and not empty;
- no chat code typed by hand; every `<<wp:...>>` names exactly one waypoint of the chain's map;
- channels (owner, 2026-12-19): map chat for the first step (the formup), squad chat without
  broadcast for every other step;
- names are plain ASCII, at most 100 bytes, and unique among their siblings;
- the note (the chain's own, `chain_note`) has at most 10 lines and 1000 bytes, the addon's
  limits. The import adds its "Imported ... from" line to the macros, not to a chain's note.

`Get-MetaFacts.ps1` stops, writing nothing, on any mismatch:
- a computed chat code that isn't the API's `chat_link`;
- a wiki waypoint id that isn't the API's;
- a schedule chat link that isn't a waypoint of its map;
- a chat code in `src/Examples.cpp` that isn't one of the waypoints read (only checked when
  Auric Basin is one of the maps).

It warns, and goes on, about things to look at (an area page for another map, a waypoint the wiki
spells differently).
