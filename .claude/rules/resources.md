---
paths:
  - "src/{resource.h,GW2_Chat_Messages.rc}"
  - "resources/**"
  - "/THIRD-PARTY-NOTICES.txt"
  - "tools/{draw_chat_icon,draw_gear_icon}.ps1"
  - "tools/{build_icon_font,build_symbol_font}.py"
  - "tests/LicencesTests.cpp"
---

# Embedded resources

- `src/resource.h` + `src/GW2_Chat_Messages.rc`: Quick Access icons embedded as resource type
  `PNG`, the built-in language files (`localization/en|de|fr|es|pt-br.json`) as type `LOCALE`,
  `CHANGELOG.md` as type `NOTES` (for "What's new"), and `THIRD-PARTY-NOTICES.txt` and the fonts'
  licences as type `LICENCE` (the settings' **Licences** window; `docs/design.md`, "Licence notices
  in the DLL"; `tests/LicencesTests.cpp`). The icon is a speech bubble with a lightning bolt (the "quick bubble"); regenerate it with `tools/draw_chat_icon.ps1 -OutDir resources\icons`. The toolbar's settings gear is `IDB_GEAR` (`resources/icons/gear.png`, white, tinted when drawn); regenerate it with `tools/draw_gear_icon.ps1 -OutDir resources\icons`.
  The other icon concepts that were considered are in `docs/icon-suggestions/` (README + SVGs).

# Finding a new icon

Whenever something needs an icon (a new feature, a button, a wiki page), look at
**[game-icons.net](https://game-icons.net)** first (owner, 2026-12-30): over 4,200 icons in one colour and one style,
made for games. Button boxes use 249 of them (`docs/reference/button-box-symbols.md`).

- **Licence:** [CC BY 3.0](https://creativecommons.org/licenses/by/3.0/), a few CC0. Each artist has a folder, and
  `license.txt` in the repository says who they are. Use an icon only when its artist is listed there.
- **Credit, in the same pull request** ("Attribution" in `CLAUDE.md`): the artist, the icon's name, a link to the site
  and to the licence, and what was changed. The places are in `docs/design.md`, "Button boxes", "Game symbols".
- **Search the names** in the [game-icons/icons](https://github.com/game-icons/icons) repository without downloading it:
  `gh api "repos/game-icons/icons/git/trees/master?recursive=1" --jq '.tree[].path'`. An icon is
  `<artist>/<name>.svg`: a black square (leave it out) and one white shape.
- **Look at it before picking it:** a name doesn't always say what's drawn (13 of the first picks for button boxes had to
  be changed). Draw the candidates at the size they'll have, and show the owner the picture.
- **Drawn as text** they need a font of their own: the SIL Open Font License of `symbols.ttf` doesn't allow mixing them in. Button
  boxes have one, `resources/fonts/game-icons.ttf` (type `TTF`), made by `tools/build_icon_font.py` with **fontTools** from a clone of the
  icons' repository. **Adding more icons to it, with both tools' versions and sources, step by step:**
  `docs/reference/button-box-symbols.md`, "Adding an icon".
- Leave out political and religious symbols, and never use ArenaNet's own icons.
