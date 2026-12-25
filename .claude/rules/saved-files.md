---
paths:
  - "src/{Storage,SettingsFile,Backups}.*"
  - "tests/{SettingsFile,Backups}Tests.cpp"
---

# Saved files and backups

- `src/Storage.*`: the addon folder (looked up once in `Storage::Init`), the writer thread
  (`Init`/`Shutdown`, `Post`, `Flush`: `docs/design.md`, "Saving off the render thread"; writer
  jobs only use `Storage`/`Backups` and what they're given, never the tree or ImGui), atomic
  JSON writes (temp + rename, `.bak` of the previous file), and `LoadMacros`/`SaveMacros`
  (`SaveMacrosLater`, given a tree copy made a slice a frame with `MacroTree::TreeCopier`,
  + `LastMacrosSave` for the render thread; the JSON is built on the writer thread). `settings.json` is cached in
  memory and written by the writer. An unreadable `macros.json` is renamed aside, never
  overwritten; a newer one is never saved over, and an older one is copied to
  `macros.json.v<N>.bak` before its first save. `settings.json` has `"format"`
  (`kSettingsFormat`), keeps `settings.json.bak` on every write, and one that can't be read is
  renamed aside and the `.bak` used (`TakeSettingsLoadNote` for the error window; the choice is
  `src/SettingsFile.*`, no Nexus or ImGui dependency, tested by `tests/SettingsFileTests.cpp`). Don't name functions `LoadLibrary` etc.: `windows.h` macros clash.
- `src/Backups.*`: backups on the user's schedule (or a weekly safety copy while they're off):
  the file names (`macros_backup_YYYY-MM-DD_HH-MM-SS_UTC.json`, `macros_safety_...`), when one is
  due, which old copies go, and the `"backups"` setting. No Nexus or ImGui dependency. Tested by
  `tests/BackupsTests.cpp`. `Storage` reads and writes the files in `<addon>\backups\` (only
  names `ParseFileName` accepts); `Ui.cpp` checks the schedule once a minute and draws the
  options page's Backups and Restore tabs.
