---
paths:
  - "src/{PackLibrary,PackFetch,PackMark,Sha256}.*"
  - "tests/{PackLibrary,PackFetch,PackMark}Tests.cpp"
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
  `ReportUrl`: from a checked id and version only), `NeedsNewerAddon`, and a downloaded file
  (`CheckFile`: size and SHA-256, its mark, at most one plain folder at the top of each section).
  Read the parsed JSON in place with find and a type check, never `value()`, never a copy. Tested by
  `tests/PackLibraryTests.cpp` with `tests/samples/packs_list.json` and `packs_ratings.json`
  (parts of the live files, and a made-up pack), and `CheckFile` by `tests/PackFetchTests.cpp`.
- `src/PackFetch.*`: the downloads, on one thread of its own that starts with the first ask, never at
  load. Reading, the search index, hashing and reading a pack all run there; no lock is held
  meanwhile, and no exception leaves it. The render thread asks (`LoadList`, `GetPack`, `Cancel`) and
  takes answers (`TakeList`, `TakePack`). `Shutdown` stops a download at once (`Http::Options::Stopped`).
  Tested by `tests/PackFetchTests.cpp` with a made-up getter. Never test with the released packs' files: each
  download counts in the pack's public number.
- `src/PackMark.*`: a pack's id, version, name and author: what's valid (the packs repository's
  `valid_id`), `CleanText`, the JSON. Also built into `tools/pack_check/`. Tested by
  `tests/PackMarkTests.cpp`.
- `src/Sha256.*`: SHA-256 of a text through Windows' CNG. Tested by `tests/PackMarkTests.cpp`.

- **What the window needs** is in `PackLibrary` too, so it can be tested: what's remembered (`Settings`, `"packs"` in
  `settings.json`), the packs in the player's library (`OwnedIn`, `VersionsOf`, `NotListed`), the names' rows
  (`NameRows`, `OpenAtFirst`) and the package handed to the import (`ForImport`: it puts the list's mark on). `Ui.cpp` draws
  the window (`DrawPacksWindow`, `###chatmsg_packs`, state in `s_Packs`, opened with `OpenPacks`; see `ui.md`).
- **Import only the newest version** (`PackAnswer::Versions`): older ones have no hash in the list. Draw the list's texts only
  as `%s` arguments, unformatted, or through `LabelText::Label`. Open only what `ReportUrl` returns (`Storage::OpenPackReport`).

`src/Http.*` is in `game-keys-maps.md`.
