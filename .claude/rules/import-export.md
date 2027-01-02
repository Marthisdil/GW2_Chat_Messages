---
paths:
  - "src/{Exchange,ShareCode,LiteDb,ChatShorts,LinkSync}.*"
  - "tests/{Exchange,ShareCode,LiteDb,ChatShorts,LinkSync}Tests.cpp"
---

# Import, export and link files

- `src/Exchange.*`: import and export: the export format, the Export window's ticks (`Pick`,
  `ExportPickedJson`), reading .json/.txt/folders into a package, the import preview
  (`BuildPlan`, every frame: what needs a macro's whole message is in `CheckMessages`, read once in `TakeImportPkg`, SEC-097), `Apply`, and the line saying where an imported macro came from
  (`SourceNoteLine`, `NoteWithSource`, `Package::Kind`). No Nexus or ImGui dependency. Tested by
  `tests/ExchangeTests.cpp`. A pasted list is `FromList` (one macro for each row); `ReadAs` reads a package's `ListText` again the
  other way, only when a choice changes, never each frame. Exports go to `<addon>\exports\`; the Import window lists
  `<addon>\imports\`. "A whole library" (`FromLibraryFile`, `WrapInFolder`) imports someone's
  `macros.json` into one new top-level folder. A pack's mark at the top of a file (`"pack"`) goes on its top folders,
  and one on a folder comes along. In `Ui.cpp` a pack from the library uses the Import window with
  `EImportMode::Pack` (`OpenPackImport`: always new folders at the top level, no hotkeys). Pointing at a macro in any
  preview shows its lines (`MacroPreviewTooltip`).
- `src/ShareCode.*`: a share code's envelope (`docs/design.md`, "Import / export"): `CHATMSG1:` +
  strict base64, the version, the size cap (`IsCode`, `Encode`, `Decode`). An untrusted input. The
  JSON inside is `Exchange`'s (`ShareCodeText`: no hotkeys, notes, link files or ids;
  `FromShareCode`; `LibraryCode` and `LibraryFileText` for the macro pack library: with the pack's mark, and notes only when
  ticked, without an import's first line; `FactsFor` says what's left out). A changed encoding raises `kVersion` and updates the wiki's `Share-Codes`. No
  Nexus or ImGui dependency. Tested by `tests/ShareCodeTests.cpp`.
- `src/LiteDb.*`: a read-only LiteDB 5 reader (pages, slots, block chains, BSON as JSON), for
  Blish HUD Chat Shorts' `macros.db`; an untrusted input with size caps. `src/ChatShorts.*`: its
  macros as ours (`Build`: channels, filters, hotkeys, `{blish}` -> `{nexus}`, A-Z), read by
  `Exchange::FromChatShorts` into one "Imported" folder (`docs/design.md`, "Import / export").
  No Nexus or ImGui dependency. Tested by `tests/LiteDbTests.cpp` and `tests/ChatShortsTests.cpp`
  (sample `tests/samples/chatshorts_macros.db`: a real file with its text replaced by filler).
- `src/LinkSync.*`: link files (a macro kept in step with a `.txt` file both ways): path rules
  and the sync decision. No Nexus or ImGui dependency. Tested by `tests/LinkSyncTests.cpp`. The
  UI (`Ui.cpp`) polls once a second and does the reads and writes.
