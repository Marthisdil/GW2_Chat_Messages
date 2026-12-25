---
paths:
  - "src/{resource.h,GW2_Chat_Messages.rc}"
  - "resources/**"
  - "/THIRD-PARTY-NOTICES.txt"
  - "tools/{draw_chat_icon,draw_gear_icon}.ps1"
  - "tests/LicencesTests.cpp"
---

# Embedded resources

- `src/resource.h` + `src/GW2_Chat_Messages.rc`: Quick Access icons embedded as resource type
  `PNG`, the built-in language files (`localization/en|de|fr|es.json`) as type `LOCALE`,
  `CHANGELOG.md` as type `NOTES` (for "What's new"), and `THIRD-PARTY-NOTICES.txt` and the fonts'
  licences as type `LICENCE` (the settings' **Licences** window; `docs/design.md`, "Licence notices
  in the DLL"; `tests/LicencesTests.cpp`). The icon is a speech bubble with a lightning bolt (the "quick bubble"); regenerate it with `tools/draw_chat_icon.ps1 -OutDir resources\icons`. The toolbar's settings gear is `IDB_GEAR` (`resources/icons/gear.png`, white, tinted when drawn); regenerate it with `tools/draw_gear_icon.ps1 -OutDir resources\icons`.
  The other icon concepts that were considered are in `docs/icon-suggestions/` (README + SVGs).
