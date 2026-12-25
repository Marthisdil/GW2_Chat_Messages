---
paths:
  - "packs/**"
  - "tools/meta_pack/**"
  - "tests/samples/meta_pack/**"
  - "tests/PackTests.cpp"
  - "tests/PackCheckTests.cpp"
  - "tools/pack_check/**"
---

# Chain packs and the macro pack library's check

- `packs/<lang>/` and `tools/meta_pack/`: the meta chain packs players download (`docs/design.md`, "Chain
  packs in four languages") and the scripts that make them: read `tools/meta_pack/README.md` first,
  extend the scripts in place. `packs/` holds only packs to import (`tests/PackTests.cpp` fails
  otherwise); the sources are in `tools/meta_pack/src/<lang>/`, the facts in `private/meta_pack_facts/`
  (never committed). An English fix is made in every language there is.
- `tools/pack_check/`: `PackCheck.exe`, which checks packs sent to the macro pack library (`docs/design.md`,
  "Macro pack library"; the library is the repository `GW2_Chat_Messages_Macro_Packs`, which builds it
  from a fixed commit of `main` with `build.ps1`). The file it reads is an **untrusted input**. No
  Nexus, ImGui or network; plain English messages, not `TR`.
  - `PackCheck.*`: `Run` refuses, cleans and shapes a pack and lists the reviewer's points. The same
    input always gives the same file, and checking a pack again changes nothing: publishing compares
    bytes. Tested by `tests/PackCheckTests.cpp`.
  - `OfficialPacks.*`: the rules for our own packs, used by `tests/PackTests.cpp` on `packs/` and by the
    library. A new rule needs a broken pack in `PackTests.cpp`.
  - `main.cpp`: the commands `check` and `official`, their files and exit codes (0 passed, 1 refused, 2
    couldn't run). The library's scripts rely on them. Tested by `build.ps1 -Test` (CI runs it).
  - A source file these need goes into `build.ps1` (and `tools/run_tests.ps1` if it's new there). A new
    field in `macros.json` or an export: check whether a published pack may have it (`Clean`).
