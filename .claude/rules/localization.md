---
paths:
  - "src/**"
  - "localization/**"
  - "tools/localization.ps1"
  - "tests/LocalizationTests.cpp"
  - "/CONTRIBUTING.md"
---

# Localization

- `src/Localization.*`: language files (`Catalog`, `ParseCatalog` and its safety checks: size,
  depth, ids, `SafeText`, matching `%`-codes) and the lookup. **The English text is the key:**
  wrap every new UI text in `T("...")` (literals only; render thread only), mark texts in
  tables with `TX("...")` and look them up with `Localization::Lookup`, and format with
  `Fmt(T("...%s..."), ...)`. Messages built in a core module or on a worker thread use
  `TR("...")` (literals only, any thread; whole sentences with `%`-codes, never English pieces
  glued together). Never compare a message's text to decide something. Window and pop-up titles
  use `"Text###stableid"`. Then run
  `tools\localization.ps1 -Write` (updates `localization/en.json`, `template.json` and the
  other languages; `run_tests.ps1` fails if they're stale) and translate the new texts in
  `de.json`, `fr.json`, `es.json` and `pt-br.json` (the tests require them complete). Portuguese
  wording: `docs/design.md`, "Brazilian Portuguese" ("você"; what the game shows stays as the game
  writes it). No Nexus or ImGui
  dependency. Tested by `tests/LocalizationTests.cpp`.
  `src/Languages.*`: loads the built-in languages (resource type `LOCALE`) and
  `<addon>\localization\*.json`, follows Nexus' language, gives Nexus the keybind names, and
  saves the `language` setting. The localization folder is read only after its own opt-in
  (`Languages::UseFolder`, the `"own_language_files"` setting: `Localization::OwnFilesFromSettings`),
  not Advanced options. Language files have a `"Format"` (`Localization::kFormat`; no field = 1);
  a newer one is used for what this version understands (`FromNewer`), unknown fields are
  ignored, and a text this version doesn't use counts as `Unused`, not a problem. Tested by
  `tests/LocalizationTests.cpp` with `tests/samples/language_format1.json`. Language files are an untrusted input
  (`docs/security-review.md`). `CONTRIBUTING.md` is the translators' guide.
