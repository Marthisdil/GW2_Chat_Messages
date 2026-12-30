---
paths:
  - "src/{PackLibrary,PackFetch,PackMark,PackUpdate,PackConnect,PackShare,Sha256}.*"
  - "tests/{PackLibrary,PackFetch,PackMark,PackUpdate,PackConnect,PackShare}Tests.cpp"
  - "tests/samples/packs_*.json"
---

# Macro pack library

The packs, the website and the numbers are in their own repository
(https://github.com/Marthisdil/GW2_Chat_Messages_Macro_Packs); this is the addon's side
(`docs/design.md`, "Macro pack library"). The list, the ratings and every pack are untrusted inputs.
None of these files depends on Nexus or ImGui, and nothing here sends to chat.

- `src/PackLibrary.*`: the list (`ReadList`: every text through `PackMark::CleanText`, a bad entry
  left out alone, never an address from it), the search, filters and order (`Index`, `Find`: the
  same rules as the website's `site/search.js`, so change both), the addresses (`FileUrl`,
  `ReportUrl`, `RateUrl`, `CommentsUrl`: from a checked id, version and number of stars only), `NeedsNewerAddon`, and a downloaded file
  (`CheckFile`: size and SHA-256, its mark, at most one plain folder at the top of each section).
  A rating counts whole or not at all (`ReadNumbers`); `CommentsUrl`'s label is cut as the library's `scripts/ratings.py` cuts it.
  Read the parsed JSON in place with find and a type check, never `value()`, never a copy. Tested by
  `tests/PackLibraryTests.cpp` with `tests/samples/packs_list.json` and `packs_ratings.json`
  (parts of the live files, and a made-up pack), and `CheckFile` by `tests/PackFetchTests.cpp`.
- `src/PackFetch.*`: the downloads, on one thread of its own that starts with the first ask, never at
  load. Reading, the search index, hashing and reading a pack all run there; no lock is held
  meanwhile, and no exception leaves it. The render thread asks (`LoadList`, `GetPack`, `Connect`, `Cancel`) and
  takes answers (`TakeList`, `TakePack`). `Shutdown` stops a download at once (`Http::Options::Stopped`).
  Tested by `tests/PackFetchTests.cpp` with a made-up getter. Never test with the released packs' files: each
  download counts in the pack's public number.
- `src/PackMark.*`: a pack's id, version, name and author: what's valid (the packs repository's
  `valid_id`), `CleanText`, the JSON. Also built into `tools/pack_check/`. Tested by
  `tests/PackMarkTests.cpp`.
- `src/PackUpdate.*`: updating a pack (`docs/design.md`, "Updates"): what counts as changed by the player (`SameContent`,
  `SameNote`), three versions compared (`Compare`: the marked one, the new one, the player's), the ticks (`SetTick`,
  `KeepTicks`, `SameRows`), a chain's order (`MergeOrder`), what's lost without a bin (`Lost`) and `Apply` (items found
  again by id; a copy to the trash bin first). **Never change the player's hotkeys, favourites, names, colours, places or link
  files here, and never list or change what only they made or changed.** Tested by `tests/PackUpdateTests.cpp`; its time by
  `tests/PerfTests.cpp`.
- `src/PackConnect.*`: folders without a mark that came from a pack: `NameIndex` (built on the download thread, given with the
  list), `Find` (walks the library: only when it or the list changed) and `Compare` (which version). Tested by
  `tests/PackConnectTests.cpp` with the live list (`tests/samples/packs_list_full.json`).
- `src/PackShare.*`: sharing a pack (`docs/design.md`, "Sharing a pack"): what the player typed, the library's limits
  (`ProblemWith`: the same as its `scripts/packlib.py`, so change both), the address of its form (`Build`, within
  `ReportForm`'s caps) and `IsFormAddress`, which `Storage::OpenPackShare` asks before opening anything. The field ids are those of
  the packs repository's `share-a-pack.yml`; only text fields can be filled in. What's in the pack is `Exchange::LibraryCode`.
  The addon never submits. Tested by `tests/PackShareTests.cpp`.
- `src/Sha256.*`: SHA-256 of a text through Windows' CNG. Tested by `tests/PackMarkTests.cpp`.

- **What the window needs** is in `PackLibrary` too, so it can be tested: what's remembered (`Settings`, `"packs"` in
  `settings.json`, with the folders the player said No to: `DontConnect`; the three ticks aren't; the stars the player clicked: `SetMyRating`), the packs in the player's library (`OwnedIn`, `VersionsOf`, `NotListed`), the names' rows
  (`NameRows`, `OpenAtFirst`) and the package handed to the import (`ForImport`: it puts the list's mark on). `Ui.cpp` draws
  the window (`DrawPacksWindow`, `###chatmsg_packs`, state in `s_Packs`, opened with `OpenPacks`; see `ui.md`).
- **"Update a pack"** (`DrawPackUpdateWindow`, `###chatmsg_packupdate`, state in `s_PackUpdate`): the plan is made again after a library
  change, at most every `kCacheRefreshSec`, and applied only while it says what was shown (`PackUpdateIsCurrent`). Rows point into the
  new version's package, which `Plan::Next` keeps.
- **Import only the newest version** (`PackAnswer::Versions`): older ones have no hash in the list. Draw the list's texts only
  as `%s` arguments, unformatted, or through `LabelText::Label`. Open only what `ReportUrl`,
  `RateUrl` and `CommentsUrl` return (`Storage::OpenPackReport`, `OpenPackRating`, `OpenPackComments`).

`src/Http.*` is in `game-keys-maps.md`.
