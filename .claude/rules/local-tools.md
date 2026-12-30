---
paths:
  - "src/{Perf,PerfRecorder,PerfSample,Checklist,FolderDialog,ScreenshotMode,CharLab,CharLabRun,CharLabUi}.*"
  - "tests/{Perf,PerfSample,Checklist,ScreenshotMode,CharLab}Tests.cpp"
  - "tools/{check_no_recorder,perf_report}.ps1"
  - "tools/doc_pictures/**"
  - "docs/{in-game-tests,screenshots}.md"
---

# Tools only in local builds

- `src/Perf.*`: the frame recorder's rules (a second's summary, percentiles, the CSV rows, the
  file name, the limits). No Nexus or ImGui dependency. Tested by `tests/PerfTests.cpp`.
  `src/PerfRecorder.*`: the recorder itself (timing, the file through the writer thread), only
  compiled in where the `.vcxproj` defines `CHATMSG_PERF_RECORDER`: builds made on the owner's
  PC, never on GitHub Actions, so **no published release has it** (owner, 2026-11-28). CI checks
  every DLL with `tools\check_no_recorder.ps1`; keep `kMarker` and that script's text the same.
  Behind Advanced options. `tools\perf_report.ps1` sums a recording up. `docs/performance.md`,
  "The frame recorder". `src/PerfSample.*`: the recorder's sample library (about 1,050 macros,
  offered by **Start recording**; lines only to party, squad without broadcast or a made-up
  whisper), compiled only with `CHATMSG_PERF_RECORDER` or `CHATMSG_UNIT_TESTS` (`run_tests.ps1`
  defines it). No Nexus or ImGui dependency. Tested by `tests/PerfSampleTests.cpp`.
  `src/Checklist.*`: the test checklists' rules (reading and parsing `in-game-tests.md` and
  `screenshots.md` from the folder the owner chose, `"checklist_folder"`, never built in, so a
  changed list needs no new DLL; an untrusted input, `docs/security-review.md`; `ReadLists` on the
  writer thread only; the marks in `checklist.json`; the filled-in report, also written to `checklist_report.txt`), compiled like `PerfSample.*`. No Nexus or
  ImGui dependency. Tested by `tests/ChecklistTests.cpp`, which also parses the real docs: keep
  their format. `src/FolderDialog.*`: Windows' folder dialog for it, on its own thread without an
  owner window, closed and joined in `Ui::Shutdown`; same define. `check_no_recorder.ps1` looks for
  both `kMarker`s too (`docs/design.md`, "Test checklists").
- `src/ScreenshotMode.*`: the screenshot mode's rules (`docs/design.md`, "Screenshot mode"), same
  define, English only: the switch in `<addon>\screenshot_mode.json` (`Decide`, `AfterUnload`), what
  a demo run may write (`MayWrite`: never the player's own files), the demo library and one set-up
  per group of `docs/screenshots.md`, found by its whole heading (`Groups`, `Build`: rename or add a
  group there and `tests/ScreenshotModeTests.cpp` fails until the set-up follows). No Nexus or
  ImGui dependency. `Storage::Init` picks the folder (`Storage::DemoRun`, `HomeDir`: the real one);
  a new way to write a file goes through `Storage::WriteText`/`WriteJson`/`AppendText`, which keep
  the rule. `Ui.cpp`'s `ScreenshotStep` does the set-ups and puts the windows' places back.
  `check_no_recorder.ps1` looks for its `kMarker`. A new setting shown in a picture goes into
  `Build`'s settings.
- `src/CharLab.*`: the character lab's rules (`docs/todo.md`, "Special characters the code page
  lacks", steps 2 and 4; in-game sessions AF and AH): the tries E1 to E6, the texts it pastes,
  the clipboard check (`OnlyText`), E6's key events and key-up rule (`Events`, `StillDown`) and
  log lines that never hold the clipboard's text. No Nexus or ImGui dependency; tested by
  `tests/CharLabTests.cpp`. `src/CharLabRun.*`: the tries, each a job on `Sender`'s thread
  (`Sender::StartLab`, `Sender::Lab::*`): chat opened the normal way, one message or paste,
  **never Enter**; E2c's thread key state and E2d's Ctrl down undone by scope guards; E6's
  `SendInput` Ctrl+V only with no key held, the game in front, chat open and Ctrl+V unbound, every
  key it pressed let go by a scope guard; only E3 writes the clipboard (text only, put back). `src/CharLabUi.*`:
  its window, behind Advanced options. All three only where the `.vcxproj` defines
  `CHATMSG_CHAR_LAB` (with `CHATMSG_PERF_RECORDER`: never on GitHub Actions); English only.
  `check_no_recorder.ps1` looks for its `kMarker`.
- `tools/doc_pictures/`: takes the docs' pictures and makes clips without the game (its `README.md`):
  the real addon DLL with a stand-in for Nexus, the library from `ScreenshotMode::Build`, and a
  script for each picture. `FakeNexus.*` never gives the addon a game window, and its `Guard`
  replaces the Windows functions that reach the player's files, clipboard, keyboard, browser and the
  internet: a new one the addon uses goes there too. It gives the addon the local time a script asks for (`clock`). Downloads only get the files a script gives
  (`FakeNexus::Serve`, `files/`), so a picture never counts as a pack's download. Nexus' fonts and look are read from the installed
  Nexus and never committed. `FakeNexus::DrawOptions`
  draws our page of Nexus' options in a plain window, and `DrawIconMenu` the menu on our icon: never
  Nexus' own frame, tabs or bar around them. `ChatBox` only tells the addon that chat is open. `ScreenText.*` finds a text on the screen, so scripts click by name.
  Never part of the DLL.
