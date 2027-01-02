---
paths:
  - "src/{ErrorReport,ReportForm,SetupCheck,HotkeyList}.*"
  - "tests/{ErrorReport,ReportForm,SetupCheck,HotkeyList}Tests.cpp"
  - "src/{Ui,Storage}.cpp"
  - ".github/ISSUE_TEMPLATE/**"
---

# Errors, reports and the setup check

- `src/ErrorReport.*`: the error window's queue and its clipboard text. No Nexus or ImGui
  dependency. Tested by `tests/ErrorReportTests.cpp`. Errors in `Ui.cpp` go through `ShowError`
  (what the user did + the error); never show an error inline instead.
- `src/ReportForm.*`: reports from the game (`docs/design.md`, "Reports from the game"): the form's
  data, the address of GitHub's pre-filled form (`Build`, `Encode`, the two caps, what's left out),
  the clipboard text (`FullText`), `Clean`/`Gathered`/`HideUserNames` for untrusted text, and
  `IsFormAddress`, which `Storage::OpenReportForm` asks before opening anything. The field ids it
  fills must be text fields in `.github/ISSUE_TEMPLATE/*.yml` (GitHub can't pre-fill a dropdown):
  change both together, the tests compare them. No Nexus or ImGui dependency. Tested by
  `tests/ReportFormTests.cpp`. `Ui.cpp` draws the window (`DrawReportForm`,
  `###chatmsg_reportform`).
- `src/SetupCheck.*`: "Check my setup": the facts (game binds, MumbleLink, the folder's test
  write, the library's state, the map list) turned into the list shown in the settings and added
  to a send failure's error report (`Build`, `Worst`, `ToText`, `CountBroadcastMacros`,
  `KeyboardHotkeyMacros`). `Ui.cpp`
  gathers the facts and draws it; `Storage::CheckFolderLater` does the test write on the writer
  thread. Read-only: it never presses a key. No Nexus or ImGui dependency. Tested by
  `tests/SetupCheckTests.cpp`.
- `src/HotkeyList.*`: the **Hotkeys** window's rows (`Build`, `Sort`, `ToText`) and every check of a hotkey (`Problems`, `KeyUses`,
  `SharedWith`, `Words`; `docs/design.md`, "Hotkey overview"). **The macro editor and Check my setup use the same checks: add a new one
  here, never in `Ui.cpp`.** Also the words for where a macro works (`WhereWords`). Read-only, render thread only; a whisper's name never
  gets into a row. Lists with many macros use `SameKey`, never `SharedWith` for each macro (SEC-098). No Nexus or ImGui dependency.
  Tested by `tests/HotkeyListTests.cpp`. `Ui.cpp` draws the window
  (`DrawHotkeyListWindow`, `###chatmsg_hotkeys`) and caches the rows (`RefreshHotkeyRows`), only while it's open.
