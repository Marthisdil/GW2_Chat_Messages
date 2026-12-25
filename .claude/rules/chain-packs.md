---
paths:
  - "packs/**"
  - "tools/meta_pack/**"
  - "tests/samples/meta_pack/**"
  - "tests/PackTests.cpp"
---

# Chain packs

- `packs/<lang>/` and `tools/meta_pack/`: the meta chain packs players download (`docs/design.md`, "Chain
  packs in four languages") and the scripts that make them: read `tools/meta_pack/README.md` first,
  extend the scripts in place. `packs/` holds only packs to import (`tests/PackTests.cpp` fails
  otherwise); the sources are in `tools/meta_pack/src/<lang>/`, the facts in `private/meta_pack_facts/`
  (never committed). An English fix is made in every language there is.
