---
paths:
  - "src/{GameKeys,GameBinds,KeyFiles,Http,MapNames,MapCatalog}.*"
  - "tests/{GameKeys,GameBinds,MapCatalog,Http}Tests.cpp"
---

# Game keys, the network and maps

- `src/GameKeys.*`: GW2's default keybinds (from the GW2 wiki), so the hotkey editor can warn
  about a shared key (the fallback when no key file can be read). No Nexus or ImGui dependency.
  Tested by `tests/GameKeysTests.cpp`.
- `src/GameBinds.*`: the player's own keys from their files (`docs/design.md`, "Game keys"): our
  attribute-only parser for the game's saved bindings and Nexus' `GameBinds.xml` (`ParseXml`),
  Nexus' `InputBinds.json` (`ParseAddonBinds`), the game's key codes (`KeyToVk`: only codes
  checked against a real file, never guessed), the defaults by action id (`Defaults`, for the
  saved file's changes), newest wins (`Pick`), `FindGame`/`FindAddon`, `Stale`. Untrusted input
  (`docs/security-review.md`). No Nexus, ImGui or windows.h dependency. Tested by
  `tests/GameBindsTests.cpp` with made-up samples (never a player's real file).
  `src/KeyFiles.*`: reads the three files on the writer thread (read only: never written, moved
  or copied; unchanged files not read again) and hands the table to the render thread
  (`Current`, `Gen`, `Refresh`). Never read `Local.dat` or the game's memory.
- `src/Http.*`: a small blocking WinHTTP GET (worker threads only), only for addresses built into
  the addon. `Options`: a limit for each step and for the whole download, the size, https only, and
  `Stopped`, which ends it at once (always pass one that's true while unloading). WinHTTP runs
  asynchronously inside: the request's context is freed only after its last callback
  (`HANDLE_CLOSING`), and nothing may follow the `SetEvent` there. Tested by `tests/HttpTests.cpp`
  against a web server of its own on 127.0.0.1. `src/MapNames.*`: GW2 API map names cached in `maps.json`, looked up on a background
  thread, plus the API's full map list (fetched weekly, on a language change, after a game
  update (MumbleLink's `BuildID`, `MapNames::Check`, and once more a day later) and on request) and
  the maps visited (saved in `settings.json`, `visited_maps`: `maps.json` is only a cache). Link
  `winhttp.lib`. `src/MapCatalog.*`: its rules (parsing the API, the `maps.json` format, the map
  picker's search, visited maps, when a game build makes a refresh due: `NoteBuild`,
  `ListFetched`), no Nexus or ImGui dependency,
  tested by `tests/MapCatalogTests.cpp`.
