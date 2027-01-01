---
paths:
  - "src/{MacroTree,LibraryOrder,FolderColours,CustomColour,Search,Examples}.*"
  - "tests/{MacroTree,Filter,Trash,Format,Schema,Series,LibraryOrder,CustomColour,Search,Examples}Tests.cpp"
  - "src/Ui.cpp"
  - "tests/samples/macros_*.json"
  - "docs/macros.schema.json"
  - "tools/check_schema.ps1"
---

# The library

- `src/MacroTree.*`: the library data model (`Tree`, `Node` folder/macro, `Line`, channels) with the
  rules (6-folder depth, unique sibling names, move checks) and JSON (de)serialization. No Nexus or
  ImGui dependency. Tested by `tests/MacroTreeTests.cpp`; run `tools/run_tests.ps1` (CI runs it too).
  It also holds the filter rules (`GameModeOfMapType`, `ReachOf`, `IsActive`, `NeverActive`,
  `FiltersOverlap`; a folder's filter adds to everything inside it), tested by
  `tests/FilterTests.cpp`, and the trash bin (`MoveToTrash`, `Restore`, saved under `"trash"`),
  tested by `tests/TrashTests.cpp`. A macro's note (`Node::Note`, never sent, cleaned by
  `Tree::CleanNote`: 10 lines, 1000 bytes) and `Tree::Duplicate` (no hotkey, favourite or link
  file) are tested in `tests/MacroTreeTests.cpp`, and so is `TreeCopier` (a tree copied a slice
  at a time, for saves and backups off the render thread).
  Every tree rule change needs a test. The saved-file rules (`docs/design.md`, "Saved files"):
  `kFormatVersion`, fields from a newer version kept (`Extra`, size-limited), an unknown channel
  kept and never sent (`Line::UnknownChannel`), a newer file read-only (`FromNewerVersion`),
  tested by `tests/FormatTests.cpp` with a sample file per format in `tests/samples/`.
  `docs/macros.schema.json` is the format's JSON Schema: a new field, channel, folder colour or
  limit goes into it in the same PR (`tests/SchemaTests.cpp` fails otherwise, through
  `SavedFields`); `tools\check_schema.ps1`, run last by `run_tests.ps1`, validates the samples and
  two of our packs (`tests/samples/official/`) with `check-jsonschema` (says SKIPPED without it; CI requires it).
  Chains (`docs/design.md`, "Chained macros"): a chain is a folder-type node with `Node::Chain`,
  only in the second tree `Tree::Chains()` (top node id `kChainsNodeId`, saved as the top-level
  `"chains"`); `InChains`, `ChainOf`, `StripForChain`, `AddChain`, `CopyToChain`,
  `MakeChainFromFolder`. Hotkeys walk `Root()` only.
  **What can be a favourite or pinned is `CanBeFavourite`** (library folders and macros, whole chains, scheduled macros, whole schedule
  chains; never a step, a stage or another section's folder): reading a file, moves, `SetFavourite`, `SetPinned` and the menus all ask it. A library or export with chains is saved as format 2 (`kFormatWithChains`), without as
  format 1 (`Tree::Format`). Tested by `tests/ChainTests.cpp` (sample `tests/samples/macros_format2.json`).
  Scheduled macros (`docs/design.md`, "Scheduled macros"): the third tree `Tree::Scheduled()` (top node id
  `kScheduledNodeId`, saved as the top-level `"scheduled"`; format 3, `kFormatWithScheduled`, while
  there's anything in it or its part of the bin), with folders and macros that have a
  `Node::Schedule`. `SectionOf` says which tree a node is in, and `Tree::Top` gives a tree's top node.
  **Every route into a tree drops what isn't allowed there** (`FitSection` for moves, restores and
  imports, `StripForChain` and `StripForScheduled` when reading a file; a schedule outside
  Scheduled): a new route must too. `CopyToScheduled`. Tested by
  `tests/ScheduledTests.cpp` (sample `tests/samples/macros_format3.json`).
  Schedule chains (`docs/design.md`, "Schedule chains"): the fourth tree `Tree::ScheduleChains()` (top node id `kScheduleChainsNodeId`, saved
  as `"schedule_chains"`; format 4, `kFormatWithScheduleChains`). A schedule chain is a folder-type node with `Node::Series` (a "series" in
  the code), its stages are macros with a `Node::Stage`, at most 20. `IsPlainFolder` is neither a chain nor a series; `GroupOf` says which.
  `AddSeries`, `CopyToSeries`, `StripForSeries`, `PlanOf`. **A stage with `SameMessage` has no lines in memory: whatever
  needs a macro's message asks `MessageOf(node)`**, never `node.Lines` (sending, previews, search, exports). A change of the stages' order goes through
  `KeptMessages` (made before, `Restore` after), so no stage's text changes; `SetSameMessage` sets the tick. Tested by
  `tests/SeriesTests.cpp` (sample `tests/samples/macros_format4.json`). `Ui.cpp` draws the node (`DrawScheduleChainsNode`), a chain's page
  (`DrawSeriesDetails`, texts cached in `SeriesPageOf`) and a stage's (`DrawStageSection`, `DrawSameMessageRow`).
  A folder from the macro pack library has a mark (`Node::Pack`, saved as `"pack"`: id, version, name, author; plain
  folders only, an invalid one is dropped without a warning). It stays through moves, the bin and exports; share codes,
  **Duplicate** and chains made from the folder leave it out.
  `CopyToTrash` puts a copy of an item into the bin (new id, no hotkey, favourite, link file or mark); `CopyOf` copies a folder for
  another thread to read.
- `src/LibraryOrder.*`: the library's A-Z order (`docs/design.md`, "Library order"): folders,
  then chains, then macros, by folded name with numbers in number order (`CompareKeys`), never
  inside a chain (`Sortable`); `IsSorted`, `Sort`, the first-start decision (`FirstStartManual`),
  the `"manual_sorting"` setting and `Keeper` (keys cached by node id). No Nexus or ImGui
  dependency. Tested by `tests/LibraryOrderTests.cpp`. `Ui.cpp` keeps the tree itself sorted
  (`KeepLibrarySorted`, once a frame before anything is drawn, only after a change) unless
  "Arrange the library by hand" is ticked, and draws the **Sort A-Z?** window
  (`DrawSortAskWindow`).
- `src/FolderColours.*`: the folder colour palette (eight keys saved in `macros.json` as a folder's
  `"colour"`, `TX` labels, RGB for dark themes; `Find`). Never rename or reuse a key, and never start one with `rgb-`.
  **Whatever draws a colour asks `ColourOf`**, which knows the custom ones too; `Find` is for the palette alone. The field is
  `Node::Colour` (`MacroTree::ValidColourKey`; an unknown key is kept). No Nexus or ImGui
  dependency. Tested by `tests/MacroTreeTests.cpp` and `tests/FormatTests.cpp`
  (`docs/design.md`, "Folder colours").
- `src/CustomColour.*`: custom colours (`docs/design.md`, "Custom colours"): the key `rgb-3fa9f5` (`FromKey`, `KeyOf`; untrusted), hex
  codes, RGB and HSV, the contrast of two colours, the open picker's `Draft` (exact bytes, hue and saturation kept for greys)
  and the last 8 colours (`Recent`, `"recent_colours"`). No Nexus or ImGui dependency. Tested by `tests/CustomColourTests.cpp`.
  `Ui.cpp` draws the picker (`WheelButton`, `DrawColourPicker`). **While it's open only the draft changes** (`Drafted`, `InkOf`): the library or
  button box changes once, in `StepColourPicker`. A new place with a colour needs an `EPick` and its part in `KeepPicked`.
- `src/Search.*`: the library's search box: what matches (names, line text, whisper recipients,
  hotkeys, notes; case and accents ignored) and which tree nodes show, plus the "only active here" filter (`Where`), also used by the
  quick menu search, and `FoldCache` (folded text kept per node, folded again only when its
  texts' fingerprint changed; with `SetGen`, an unchanged library checks one node in
  `kCheckEvery` per search; `Warm` fills it ahead of the first search, a few nodes a frame from
  `Ui.cpp`'s `WarmSearch`). No Nexus or ImGui dependency.
  Tested by `tests/SearchTests.cpp`.
- `src/Examples.*`: the starter library (the Examples folder added on the first run and by
  "Add the example macros"); its names and lines are `TR` texts. With it comes an example chain
  (`AddChain`: "Example: Battle in Tarir", Auric Basin's meta with waypoint chat links), added only
  when no chain of that name is at the top of Chains. Its top folder has the reserved
  id `MacroTree::kReservedExamplesId`, which nothing else may ever get: never hand it out
  except through `Tree::ClaimReservedId`. No Nexus or ImGui dependency. Tested by
  `tests/ExamplesTests.cpp`.
