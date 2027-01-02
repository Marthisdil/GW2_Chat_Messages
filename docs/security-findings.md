# Security findings

Every security finding from audits ([security-audit.md](security-audit.md)): when it was found,
what was decided, and where it was fixed. Times are UTC, like the version and the build stamp.
New findings get the next ID and are never removed; a finding that turns out to be wrong is
closed as **Not a bug** with the reason.

**Status:** **Open** (not decided yet), **Fixing** (decided, fix in progress), **Fixed**
(merged; the PR and the first build with the fix are named), **Accepted** (kept on purpose, with
the reason), **Not a bug** (false positive).

**Severity:** **High** (can crash the game, break game input, or read/write outside the addon
folder with someone else's file), **Medium** (wrong behaviour reachable with real input),
**Low** (hardening; hard or impossible to reach), **Info** (code quality, no real risk).

## Summary

| ID | Found (UTC) | Severity | Where | Finding | Status | Fixed in |
|---|---|---|---|---|---|---|
| [SEC-001](#sec-001) | 2026-11-21 20:07 | High | `src/Sender.cpp` (`OnWndProc`, `Type`) | An exception in our call inside the game's window procedure would end the game | Fixed | PR #29, build `29feb1d`; released in 2026.12.09.0548 |
| [SEC-002](#sec-002) | 2026-11-21 20:22 | High | `src/Sender.cpp` (`WorkerMain`) | No exception handling on the sender thread: any exception during a send would end the game | Fixed | PR #29, build `29feb1d`; released in 2026.12.09.0548 |
| [SEC-003](#sec-003) | 2026-11-21 20:07 | Info | `src/Sender.cpp:401` | Optional job read without a check | Fixed | PR #29, build `29feb1d`; released in 2026.12.09.0548 |
| [SEC-004](#sec-004) | 2026-11-21 20:07 | Low | `src/MapNames.cpp:57` | Map ids from the cache parsed with `stoul` inside an empty `catch` | Fixed | PR #29, build `29feb1d`; released in 2026.12.09.0548 |
| [SEC-005](#sec-005) | 2026-11-21 20:07 | Info | `src/Ui.cpp:1319` | Implicit `uint32_t` to `float` conversions (x3) | Fixed | PR #29, build `29feb1d`; released in 2026.12.09.0548 |
| [SEC-006](#sec-006) | 2026-11-21 20:13 | Info | `tests/MacroTreeTests.cpp:32` | Test uses a pointer after a failed null check | Fixed | PR #29, build `29feb1d`; released in 2026.12.09.0548 |
| [SEC-007](#sec-007) | 2026-11-22 00:00 (approx.) | Info | `src/Search.h:27` (`Search::Result`) | The search result's implicit move could throw (MSVC's `unordered_set` move allocates) | Fixed | PR #30, commit `afab95b`, build `afab95b`; released in 2026.12.09.0548 |
| [SEC-008](#sec-008) | 2026-11-22 01:59 | High | `src/MacroTree.cpp:700` (`Tree::FromJson`) | A deeply nested trash item was deep-copied recursively: stack overflow, the game closes | Fixed | PR #33 (merged via #34), commit `5b97f25`, build `1dcd3c0`; released in 2026.12.09.0548 |
| [SEC-009](#sec-009) | 2026-11-22 01:59 | High | `src/MacroTree.cpp:258` (`MakeNamesUnique`) | Renaming repeated names took cubic time, and never ended for names near 100 bytes: the game freezes | Fixed | PR #33 (merged via #34), commit `dc2cba4`, build `1dcd3c0`; released in 2026.12.09.0548 |
| [SEC-010](#sec-010) | 2026-11-22 01:59 | High | `src/MacroTree.cpp:185` (`ParseChildren`) | A wrongly typed `"expanded"` threw `type_error` out of the render callback | Fixed | PR #33 (merged via #34), commit `f8f58b1`, build `1dcd3c0`; released in 2026.12.09.0548 |
| [SEC-011](#sec-011) | 2026-11-22 01:59 | High | `src/MacroTree.cpp:662` (`Tree::FromJson`) | A wrongly typed `"format"` threw `type_error` out of the render callback | Fixed | PR #33 (merged via #34), commit `36e562c`, build `1dcd3c0`; released in 2026.12.09.0548 |
| [SEC-012](#sec-012) | 2026-11-22 01:59 | Medium | `src/Placeholders.cpp:181` (`{json}`) | An imported `{json}` can fetch this PC's or the LAN's addresses and type the answer into chat | Fixed | PR #37, commits `9f7d407`, `07fcc1a`, build `1c64321`; released in 2026.12.09.0548 |
| [SEC-013](#sec-013) | 2026-11-22 01:59 | Medium | `src/Sender.cpp:149` (`TypeUtf8`) | Placeholder values can add control characters or start a line with a `/` command | Fixed | PR #36, commit `727675a`, build `15aba71`; released in 2026.12.09.0548 |
| [SEC-014](#sec-014) | 2026-11-22 01:59 | High | `src/Exchange.cpp:445` (`ExportJsonText`) | Non-UTF-8 text from a `.txt` made every save fail and a JSON export close the game | Fixed | PR #33 (merged via #34), commit `8ea6ce0`, build `1dcd3c0`; released in 2026.12.09.0548 |
| [SEC-015](#sec-015) | 2026-11-22 01:59 | Medium | `src/Sender.cpp:149` (`TypeUtf8`) | Control characters in imported lines were typed into chat as `WM_CHAR` | Fixed | PR #33 (merged via #34), commit `d7435e2`, build `1dcd3c0`; released in 2026.12.09.0548 |
| [SEC-016](#sec-016) | 2026-11-22 01:59 | Medium | `src/Exchange.cpp:350` (`CopyMacro`) | Imported macros kept their hotkeys by default | Fixed | PR #33 (merged via #34), commit `11e0ab7`, build `1dcd3c0`; released in 2026.12.09.0548 |
| [SEC-017](#sec-017) | 2026-11-22 (approx.) | High | `src/MacroTree.cpp` (`Tree::FromJson`, `NewId`) | Giving ids to many id-less imported nodes takes quadratic time: the game freezes | Fixed | PR #35, commit `644f9ed`, build `f055144`; released in 2026.12.09.0548 |
| [SEC-018](#sec-018) | 2026-11-22 (approx.) | High | `src/Exchange.cpp:179`, `src/MacroTree.cpp:414` (`FreeName`) | Rename (import) and trash Restore loop forever on a taken name of 99-100 bytes | Fixed | PR #35, commit `644f9ed`, build `f055144`; released in 2026.12.09.0548 |
| [SEC-019](#sec-019) | 2026-11-22 (approx.) | Low | `src/MacroTree.cpp` (`MakeNamesUnique`, after SEC-009) | Names crafted to share a hash bucket still cost about 13 s | Fixed | PR #38, commit `5d1d31f`, build `b76b291`; released in 2026.12.09.0548 |
| [SEC-020](#sec-020) | 2026-11-22 (approx.) | Low | `src/Exchange.cpp:65` (`Utf8Name`) | `path::u8string()` throws on a file name with an unpaired surrogate, outside any `try` | Fixed | PR #38, commit `7bc9411`, build `b76b291`; released in 2026.12.09.0548 |
| [SEC-021](#sec-021) | 2026-11-22 (approx.) | Low | `src/MapNames.cpp:51` (`LoadFile`) | `json::value()` on `maps.json` throws on a wrongly typed value | Fixed | PR #38, commit `92381e8`, build `b76b291`; released in 2026.12.09.0548 |
| [SEC-022](#sec-022) | 2026-11-22 (approx.) | Low | `src/Ui.cpp:2471` (import preview) | Every import warning is drawn each frame; a crafted file can have about 2 million | Fixed | PR #38, commit `82e86e0`, build `b76b291`; released in 2026.12.09.0548 |
| [SEC-023](#sec-023) | 2026-11-22 (approx.) | Low | `src/Ui.cpp:1636` (link files, after SEC-014) | A repaired non-UTF-8 link file can grow past the 256 KB limit and stop syncing | Fixed | PR #38, commit `973b231`, build `b76b291`; released in 2026.12.09.0548 |
| [SEC-024](#sec-024) | 2026-11-22 (approx.) | Low | `src/Storage.cpp:98`, `LinkSync.cpp:47`, `Ui.cpp:2401` | A typed name or path with a lone surrogate makes `fs::u8path` throw in the render callback | Fixed | PR #38, commit `7bc9411`, build `b76b291`; released in 2026.12.09.0548 |
| [SEC-025](#sec-025) | 2026-11-22 (approx.) | Low | `src/Exchange.cpp` (folder import) | A crafted folder import can hold about 1.5 GB; an out-of-memory error there isn't caught | Fixed | PR #38, commit `7afa630`, build `b76b291`; released in 2026.12.09.0548 |
| [SEC-026](#sec-026) | 2026-11-22 (approx.) | Info | `src/Ui.cpp:1404` (`InputString`) | A C1 control character pasted into the editor stays in the line until the next load | Fixed | PR #38, commit `4716bfe`, build `b76b291`; released in 2026.12.09.0548 |
| [SEC-027](#sec-027) | 2026-11-22 22:05 | High | `src/Exchange.cpp` (`ApplyItems`), `src/MacroTree.cpp` (`CheckName`) | Importing many macros into one folder, and its preview on a re-import, took quadratic time: the game freezes | Fixed | PR #35, commit `1247a73`, build `f055144`; released in 2026.12.09.0548 |
| [SEC-028](#sec-028) | 2026-11-23 01:14 | High | `src/Placeholders.cpp` (`Uses`, `HasPlaceholders`, `Expand`) | Finding placeholder names took quadratic time on a line full of `{`, every frame in the import preview and the editor: the game freezes | Fixed | PR #39, commit `83be7f6`, build `aa37a53`; `Expand`: PR #40, commit `f225118`, build `ce420d7`; released in 2026.12.09.0548 |
| [SEC-029](#sec-029) | 2026-11-23 05:00 | Medium | `src/MapNames.cpp` (`ThreadMain`) | The map-names worker thread had no `try`: an exception there (out of memory, a bad answer) would end the game | Fixed | PR #45, commit `0bdcc55`, build `c52820b`; released in 2026.12.09.0548 |
| [SEC-030](#sec-030) | 2026-11-23 04:59 | Info | `src/Exchange.h` (`Package`), `src/MacroTree.h` (`Tree`), `src/MapCatalog.h` (`Cache`) | Moving these can throw (MSVC's `std::set` allocates when moved), only when out of memory | Accepted | - |
| [SEC-031](#sec-031) | 2026-11-23 04:59 | Info | `src/GameKeys.h` (`Bind::Use`) | Field without a default value | Fixed | PR #45, commit `0bdcc55`, build `c52820b`; released in 2026.12.09.0548 |
| [SEC-032](#sec-032) | 2026-11-23 04:59 | Info | `src/Ui.cpp` (`DrawMapPicker`) | `size_t` to `float` without a cast | Fixed | PR #45, commit `0bdcc55`, build `c52820b`; released in 2026.12.09.0548 |
| [SEC-033](#sec-033) | 2026-11-24 03:34 | High | `src/MacroTree.cpp` (`ParseFilter`, `ReachOf`) | A file (an import, a shared library) could give a folder a huge map list; with folder filters, every item inside it sorted that list every frame: the game freezes | Fixed | PR #63, commit `5cf4246`, build `3070952`; released in 2026.12.09.0548 |
| [SEC-034](#sec-034) | 2026-11-24 05:01 | High | `src/MacroTree.cpp:289` (`ParseMacro`) | A JSON import (or a shared library) skipped the 50-line limit: one macro can hold about 1.4 million lines, and selecting it freezes the game | Fixed | PR #67, commit `7389e5d`, build `7d9876e`; released in 2026.12.09.0548 |
| [SEC-035](#sec-035) | 2026-11-24 12:58 | High | `src/SendPlan.cpp:110` (`Build`), `src/Sender.cpp:146` (`TypeUtf8`) | A whisper recipient from a file has no length limit: sending it types every character on the game's window thread (the game freezes) and leaves chat open | Fixed | PR #70, commit `7f3167e`, build `e1d33cf`; released in 2026.12.09.0548 |
| [SEC-036](#sec-036) | 2026-11-24 22:12 | Low | `src/MapNames.cpp:291` (`Shutdown`), `src/Sender.cpp:406` (`Shutdown`) | The stop flag is set and the worker woken without its mutex: a wakeup lost at exactly the wrong moment would hang unloading the addon (the game freezes) | Fixed | PR #73, commit `134714d`, build `b4815cd`; released in 2026.12.09.0548 |
| [SEC-037](#sec-037) | 2026-11-28 13:30 | Low | `src/ChatShorts.cpp` (`Build`) | The new Blish HUD import didn't clean lines as every other import does: control characters stayed in messages and whisper recipients, and a recipient had no length limit (SEC-035's cap) | Fixed | PR #107, commit `ae83fa2`; released in 2026.12.09.0548 |
| [SEC-038](#sec-038) | 2026-11-28 18:30 | Low | `src/ChatLine.cpp` (`SplitLong`) | The new "Split into two lines" could leave the new line starting with an invisible or other non-ASCII space and then `/`, which the game may read as a command the user didn't write | Fixed | PR #109, commit `3703810`; released in 2026.12.09.0548 |
| [SEC-039](#sec-039) | 2026-12-05 14:55 | Low | `src/Checklist.cpp` (`FillCommand`) | The In-game tests window's new Copy button put the addon folder in double quotes, so a `$`, `;` or `&` in the folder's name would be run by PowerShell when the copied command is pasted | Fixed | PR #158; released in 2026.12.09.0548 |
| [SEC-040](#sec-040) | 2026-12-07 20:19 | High | `src/ChatLine.cpp:323` (`SplitLong`) | "Split into two lines" looked for the closing bracket from every `{` or `[` to the end of the line (quadratic), every frame in the editor: an imported line full of `{` freezes the game | Fixed | PR #178, commit `7df5c0c`, build `90a959c`; released in 2026.12.09.0548 |
| [SEC-041](#sec-041) | 2026-12-08 22:15 | High | `src/ChatShorts.cpp:160` (`FixPlaceholders`) | The Blish HUD import looked for `}` from every `{` to the end of the message (quadratic): a crafted `macros.db` freezes the game | Fixed | PR #178, commit `27e8f5f`, build `90a959c`; released in 2026.12.09.0548 |
| [SEC-042](#sec-042) | 2026-12-08 22:15 | High | `src/LiteDb.cpp:316` (`Read`) | Many documents of a crafted `macros.db` can share one 1 MB block chain: the reader rebuilds it each time (about 20 GB, or hundreds of GB copied), so the game freezes or runs out of memory | Fixed | PR #178, commit `dbb9a83`, build `90a959c`; released in 2026.12.09.0548 |
| [SEC-043](#sec-043) | 2026-12-08 22:15 | High | `src/ChatShorts.cpp:227` (`Build`) | The Blish HUD import copies a line's text once per reference, with no total limit: 5,000 macros x 50 references to one 1 MB line is about 250 GB on the render thread | Fixed | PR #178, commit `27e8f5f`, build `90a959c`; released in 2026.12.09.0548 |
| [SEC-044](#sec-044) | 2026-12-09 04:05 | High | `src/ChatShorts.cpp:261` (`Build`) | The Blish HUD import renames a repeated title by trying "Title (2)" to "Title (1000)" in turn, each try comparing with every macro already added: 4,999 macros with one title freeze the game for about a minute | Fixed | PR #178, commit `038942f`, build `90a959c`; released in 2026.12.09.0548 |
| [SEC-045](#sec-045) | 2026-12-09 16:45 | High | `src/Sender.cpp` (`TypeUtf8`) | Typed text reached the game (not a Unicode window) as UTF-16 units it read as one byte: a character above U+00FF lost its high byte, so `č` was typed as Enter, `ě` as Escape and `į` as "/", and ★ was lost | Fixed | PR #185, commits `139cf25` + `092f3e3`, build `1a03e90`; released in 2026.12.09.1951 |
| [SEC-046](#sec-046) | 2026-12-13 02:16 | Low | `src/PasteRules.cpp` (`SpacesForRefused`) | The editor's new "Replace characters that can't be sent with a space?" could bring a "/" to the start of a message: `▀/w Name hi` became `/w Name hi`, a whisper the original only had as text | Fixed | PR #214, commit `c03671b` (never on `main` before the fix); released in 2026.12.13.2018 |
| [SEC-047](#sec-047) | 2026-12-15 23:08 | Low | `src/PieTheme.cpp:19` (`Copy`) | Pie UI's theme payload is copied whole (396 bytes) before its count is checked: a sender with a shorter buffer is over-read | Fixed | PR #237, commit `9159046`, build `b385a17`; released in 2026.12.17.1920 |
| [SEC-048](#sec-048) | 2026-12-15 23:08 | Medium | `src/MacroTree.cpp:419`, `src/Ui.cpp` (`SyncOne`, `DrawLinkFile`) | A `link_file` loaded from `macros.json` (or a restored backup) skips `LinkSync::CheckPath`: any extension, a UNC path, synced every second and opened with **Open file** | Fixed | PR #238, commits `4080613`, `01b2c86`, `bbca0f0`, build `624d3dd`; released in 2026.12.17.1920 |
| [SEC-049](#sec-049) | 2026-12-15 23:08 | - | `src/KeyFiles.cpp` | Key file caches not reset on unload | Not a bug | - |
| [SEC-050](#sec-050) | 2026-12-15 23:08 | Info | `src/Ui.cpp:8684` (`Ui::Shutdown`) and other modules | Module state not reset on unload (not a bug); `Ui::Shutdown` calls `ImGui::GetTime()` through `SyncLinks` | Fixed | PR #238, commits `481093c`, `428f6ad`, build `624d3dd`; released in 2026.12.17.1920 |
| [SEC-051](#sec-051) | 2026-12-15 23:08 | - | `src/entry.cpp`, `src/Localization.cpp` and others | Unchecked null API pointers, keybind identifiers and format strings | Not a bug | - |
| [SEC-052](#sec-052) | 2026-12-15 23:08 | Low | `src/Ui.cpp` (quick menu, map list, import list) | A `##` in a macro, folder or file name hides the rest of it where the name is an ImGui label | Fixed | PR #237, commit `5d6ad3c`, build `b385a17`; released in 2026.12.17.1920 |
| [SEC-053](#sec-053) | 2026-12-15 23:08 | - | `src/Ui.cpp:2161` (`MakeExportText`) | `aNodes.front()` on an empty list | Not a bug | - |
| [SEC-054](#sec-054) | 2026-12-15 23:08 | - | `src/Checklist.cpp` (`FillCommand`) | `<addon>` inside double quotes; locale-dependent `<cctype>` | Not a bug | - |
| [SEC-055](#sec-055) | 2026-12-15 23:08 | - | `src/Storage.cpp:682` (`SaveSetting`) | Null key or a non-object `settings.json` | Not a bug | - |
| [SEC-056](#sec-056) | 2026-12-15 23:08 | Low | `tools/compile_commands.ps1` (`Values`) | The clang audit never sees `CHATMSG_PERF_RECORDER`/`CHATMSG_CHAR_LAB`: the character lab's `SendInput` code and the recorder are compiled out of it | Fixed | PR #239, commit `9a06615`, merge `e63dd11` (a tool: not in the DLL); on `main` at release 2026.12.17.1920 |
| [SEC-057](#sec-057) | 2026-12-15 23:08 | Low | `tools/run_audit.ps1:33` | `-Changed` doesn't check `git`: a bad `-Base` gives "No C++ files to audit" and exit 0 (the rest of the report's item: not a bug) | Fixed | PR #239, commits `ddc0772`, `e75a51a`, merge `e63dd11` (a tool: not in the DLL); on `main` at release 2026.12.17.1920 |
| [SEC-058](#sec-058) | 2026-12-15 23:08 | - | `tools/localization.ps1`, `virustotal_scan.ps1`, `perf_report.ps1`, `update_screenshots.ps1`, `set_version.ps1` | Parser and error-handling edge cases in the automation scripts | Not a bug | - |
| [SEC-059](#sec-059) | 2026-12-15 23:08 | Low | `.claude/hooks/guard_testing_results.py` | The private-notes guard misses `git.exe`, `Git` and quoted targets (`git add "."`): with any of them, an add and a commit pass it | Fixed | PR #239, commits `04ffd42`, `3647f94`, merge `e63dd11` (the hook: not in the DLL); on `main` at release 2026.12.17.1920 |
| [SEC-060](#sec-060) | 2026-12-15 23:08 | - | `src/LinkSync.cpp`, `Placeholders.cpp`, `KeyFiles.cpp`, `Languages.cpp`, `GameBinds.cpp` | Locale-dependent `<cctype>` calls | Not a bug | - |
| [SEC-061](#sec-061) | 2026-12-15 23:08 | - | `src/Http.cpp:15` (`Widen`) | Second `MultiByteToWideChar` result unchecked | Not a bug | - |
| [SEC-062](#sec-062) | 2026-12-15 23:08 | Info | `src/Storage.cpp:264` (`OpenFolder`, `OpenWebPage`) | `ShellExecuteW`'s result is ignored: a failed **Open file** or link shows nothing | Fixed | PR #238, commit `ebabcf0`, build `624d3dd`; released in 2026.12.17.1920 |
| [SEC-063](#sec-063) | 2026-12-15 23:08 | - | `src/Storage.cpp`, `src/KeyFiles.cpp` | Symlinks followed; size checked before the read (TOCTOU) | Not a bug | - |
| [SEC-064](#sec-064) | 2026-12-15 23:08 | - | `src/MapNames.cpp:69` (`LoadFile`), `src/GameBinds.cpp:299` | Stream state unchecked; long XML attributes dropped silently | Not a bug | - |
| [SEC-065](#sec-065) | 2026-12-15 23:08 | - | `tools/build_stamp.ps1:39`, `tools/run_tests.ps1:26` | Relative `-OutFile` and the `cmd /c` line | Not a bug | - |
| [SEC-066](#sec-066) | 2026-12-15 23:08 | - | `tools/draw_chat_icon.ps1`, `tools/draw_gear_icon.ps1` | GDI+ objects not disposed; `-OutDir` not mandatory | Not a bug | - |
| [SEC-067](#sec-067) | 2026-12-15 23:08 | Info | `tests/TestCheck.h` | `CHECK`'s counters aren't atomic | Accepted | - |
| [SEC-068](#sec-068) | 2026-12-15 23:08 | Info | `tests/*Tests.cpp` | Fixed temp folder names, unchecked test file writes, fixtures read from the working folder | Accepted | - |
| [SEC-069](#sec-069) | 2026-12-15 | Info | `src/CharLabRun.cpp`, `Checklist.cpp`, `PerfRecorder.cpp` | Eight clang-tidy findings the SEC-056 defines uncovered: four fixed, four false positives | Fixed (4), Accepted (4) | PR #239, commits `4cd33c3`, `5c720c8`, `84b083b`, build `e63dd11` (local-only code: not in a published DLL); on `main` at release 2026.12.17.1920 |
| [SEC-070](#sec-070) | 2026-12-16 02:41 | Info | `src/Ui.cpp` (`DrawPinnedSettings`) | `i + 1` added in `int` before the cast to `size_t` (clang-tidy `bugprone-misplaced-widening-cast`) | Fixed | PR #243, commit `35c9ef1`, build `e764645`; released in 2026.12.17.1920 |
| [SEC-071](#sec-071) | 2026-12-16 14:50 | Medium | `src/Ui.cpp` (`DrawMenuMacro`, `BeginMenuList`) | The new quick menu window sent a row on a left-button release over it that started elsewhere (a camera drag on the game), and its list took clicks while it was still unseen | Fixed | PR #245, commit `8de2c83`, build `aabafad` (never in a published DLL); released in 2026.12.17.1920 |
| [SEC-072](#sec-072) | 2026-12-16 21:20 (approx.) | Info | `tests/ChainTests.cpp` (`TestTrash`) | A second `Find` result used without its own null check (clang-analyzer `core.CallAndMessage`) | Fixed | PR #252, commit `e71ecc7`, build `6ead0c9`; on `main` at release 2026.12.17.1920 |
| [SEC-073](#sec-073) | 2026-12-16 21:20 (approx.) | Info | `src/MacroTree.h` (`Node`) | The new `Chain` field added a padding hole (clang-analyzer `optin.performance.Padding`) | Fixed | PR #252, commit `e71ecc7`, build `6ead0c9`; released in 2026.12.17.1920 |
| [SEC-074](#sec-074) | 2026-12-17 02:25 | Info | `src/ButtonPicker.cpp` (`AddChainRows`) | Two branches with the same body (clang-tidy `bugprone-branch-clone`) | Fixed | PR #255, commit `90b2bdb`, build `e9d26b9`; released in 2026.12.17.1920 |
| [SEC-075](#sec-075) | 2026-12-23 00:45 | Medium | `src/PasteRules.cpp` (`Clearable`) | With the new "clear the clipboard" setting on, text held only as HTML (a web page's own Copy button), CSV or an unreadable format counted as "not text" and was cleared | Fixed | PR #290, commit `6f8f841`, first `main` build `3699f94` (never in a published DLL); released in 2026.12.24.1435 |
| [SEC-076](#sec-076) | 2026-12-23 00:45 | Low | `src/PasteRules.cpp` (`Clearable`) | Format names were compared with their case, but Windows gives them as first registered: rich text under another casing could be cleared | Fixed | PR #290, commit `6f8f841`, first `main` build `3699f94` (never in a published DLL); released in 2026.12.24.1435 |
| [SEC-077](#sec-077) | 2026-12-23 00:45 | Low | `src/Sender.cpp` (`PasteText`) | An unload in the middle of a send could still clear the clipboard for a line that was then not sent | Fixed | PR #290, commit `6f8f841`, first `main` build `3699f94` (never in a published DLL); released in 2026.12.24.1435 |
| [SEC-078](#sec-078) | 2026-12-23 00:45 | Info | `src/Sender.cpp` (`s_Cleared`) | Two pasted lines of one macro that each clear something: the send log names only the last | Accepted | - |
| [SEC-079](#sec-079) | 2026-12-23 00:45 | Low | `src/Clipboard.cpp` (`Write`, `PutBack`) | The clipboard is emptied without checking, once it is open, that it still holds what was read: something copied in between is lost (older than PR #290, setting on or off) | Fixed | PR #304, commit `f24a258`, first `main` build `f69eb3d`; released in 2026.12.24.1435 |
| [SEC-080](#sec-080) | 2026-12-23 00:45 | Low | `src/Clipboard.cpp` (`Write`) | Our own sequence number is read after the clipboard is closed: another program writing in those microseconds would be taken for us (older) | Fixed | PR #304, commit `b18225b`, first `main` build `f69eb3d`; released in 2026.12.24.1435 |
| [SEC-081](#sec-081) | 2026-12-23 00:45 | Low | `src/PasteRules.cpp` (`Check`) | A clipboard with only "HTML Format" (or "DataObject") counts as empty, so it is emptied without a word, setting on or off (older) | Fixed | PR #304, commit `48f5944`, first `main` build `f69eb3d`; released in 2026.12.24.1435 |
| [SEC-082](#sec-082) | 2026-12-23 00:45 | Low | `src/Sender.cpp` (`PasteText`) | With an unload pending and no key held, Ctrl+V is still pressed, then let go at once, and the player's copied text can't be put back (older) | Fixed | PR #304, commit `fb6f71b`, first `main` build `f69eb3d`; released in 2026.12.24.1435 |
| [SEC-083](#sec-083) | 2026-12-23 00:45 | Info | `src/Ui.cpp` (`SendMacro`) | A send that ends between `PollSender` and `Sender::Start` can lose its result: its send log entry stays "Sending" (older) | Fixed | PR #304, commit `daa37e1`, first `main` build `f69eb3d`; released in 2026.12.24.1435 |
| [SEC-084](#sec-084) | 2026-12-24 17:38 | Info | `tests/ScheduledTests.cpp` (`TestCopies`) | A test uses a pointer after a null check that may have failed (clang-analyzer `core.NullDereference`) | Fixed | PR #331, commit `51227f2`, first `main` build `063a4a8`; released in 2026.12.26.0130 |
| [SEC-085](#sec-085) | 2026-12-24 19:10 | Info | `tests/ScheduleBoxesTests.cpp` | Two casts to `int64_t` after an `int` calculation (clang-tidy `bugprone-misplaced-widening-cast`) | Fixed | PR #333, commit `535fb93`, first `main` build `929090f`; released in 2026.12.26.0130 |
| [SEC-086](#sec-086) | 2026-12-25 00:12 | Info | `src/Ui.cpp` (`SectionNode`) | A new struct's fields had no default values (clang-tidy `cppcoreguidelines-pro-type-member-init`) | Fixed | PR #334, commit `381cdc7`, first `main` build `baa8378`; released in 2026.12.26.0130 |
| [SEC-087](#sec-087) | 2026-12-28 20:58 | Info | `src/SoundPlayer.cpp` (`Shutdown`) | Unloading the addon waits for a sound file or folder that's slow to answer: with `sounds` on a network drive that stopped answering, the game can look frozen until Windows gives up | Fixed | PR #423, commit `c3aaf10`, first `main` build `c89febd`. In the DLL of release 2026.12.28.2303 (accepted for it); released in 2026.12.31.0551 |
| [SEC-088](#sec-088) | 2026-12-28 21:39 | Low | `tools/doc_pictures/main.cpp` (`MakeGameFolder`, `DeleteGameFolder`) | The picture tool makes, fills and deletes a folder under `C:\Users\Public` that other accounts on the PC can swap for a link | Accepted | Owner, 2026-12-28: a local tool, never in the DLL |
| [SEC-089](#sec-089) | 2026-12-29 03:30 (approx.) | Low | `src/PackLibrary.cpp` (`HasPackShape`), `src/Ui.cpp` (`LoadImport`) | A pack or an import could bring in schedule chains that no window shows yet | Fixed | PR #427, commit `c10ee3c`, before its merge: never in `main` or a release |
| [SEC-090](#sec-090) | 2026-12-29 04:35 (approx.) | Low | `src/MacroTree.cpp` (`readTrash`, `Tree::Restore`) | A made-up library file can give a deleted macro thousands of folders to be put back into, and restoring it makes them all | Fixed | Schedule chains' first pull request (#427), commit `492e315`, first `main` build `fa654f5`; released in 2026.12.31.0551 |
| [SEC-091](#sec-091) | 2026-12-31 04:17 | Info | `src/Exchange.cpp` (`AddFacts`) | The window that shares a pack doesn't count a name on a line whose channel is from a newer version, so the name can go into the pack without the warning | Fixed | PR #451, commit `911cc63`, first `main` build `7ab941f`: in no release before it; released in 2026.12.31.0551 |
| [SEC-092](#sec-092) | 2026-12-31 20:36 (approx.) | High | `src/Ui.cpp` (`DrawSquareLook`'s letters box, `DrawBoxSettings`, `DrawNewButtonBox`) | Ctrl+Z in a button box's text boxes could crash the game: ImGui's old undo steps no longer fitted the text | Fixed | In the button boxes' first pull request, before its merge: never in `main` or a release |
| [SEC-093](#sec-093) | 2026-12-31 20:36 (approx.) | High | `src/Ui.cpp` (`InputString` and the other text and number boxes) | The same in the text boxes the addon had before: Ctrl+Z after its text was cleared or replaced can crash the game | Fixed | PR #465, commit `02dfaf8`; released in 2027.01.01.0000 |
| [SEC-094](#sec-094) | 2026-12-31 22:30 (approx.) | High | `src/Ui.cpp` (every text and number box) | Undo and redo after very long pastes could crash the game: ImGui's own undo code gets its steps wrong | Fixed | PR #465, commit `ced4698`; released in 2027.01.01.0000 |
| [SEC-095](#sec-095) | 2027-01-02 07:04 | Low | `src/ChatLine.cpp` (`SetSubgroup`) | Taking the subgroup off a broadcast line is very slow on a made-up line of millions of characters: one click in the editor can freeze the game for a minute or more | Fixed | PR #488, commit `4181b75`, build `d37968c`: in no release before it; released in 2027.01.02.1817 |
| [SEC-096](#sec-096) | 2027-01-02 07:15 (approx.) | Low | `src/Ui.cpp` (`DrawLinePreview`) | The import preview shows a squad broadcast as an ordinary squad line (`/d text`), so a file can bring in a broadcast that a commander doesn't see until opening the macro (older) | Fixed | PR #488, commit `5d48092`, build `d37968c`; released in 2027.01.02.1817 |
| [SEC-097](#sec-097) | 2027-01-02 07:40 (approx.) | Low | `src/Exchange.cpp` (`BuildPlan`: `HasTooLong`, `UsesRemoved`) | The import preview reads every message again in every frame, and a schedule chain's message once for each stage that repeats it: a made-up 4 MB file takes the game to 1 or 2 frames a second while the Import window is open (partly older) | Fixed | PR #489, commit `fab8855`; released in 2027.01.02.1817 |
| [SEC-098](#sec-098) | 2027-01-02 16:42 (approx.) | Low | `src/HotkeyList.cpp` (`Build`, `SharedWith`) | The **Hotkeys** window compares every macro with every other one on the same hotkey, again at least every half second: with thousands of macros on one hotkey, each for another map, the game stands still for seconds at a time while the window is open | Fixed | PR #490, commits `2055f02` and `5130139`; released in 2027.01.02.1817 |

"Build" is the build stamp's commit (shown in the Nexus log and the DLL's Properties). The
release that first shipped a fix is added to its row and to its "Release:" line when the release
is made (2026.12.09.0548 was the first release, 2026.12.09.1951 the second).

## Findings

### SEC-001

- **Found:** 2026-11-21 20:07 UTC, first `tools/run_audit.ps1` run (clang-tidy
  `bugprone-exception-escape`), on `main` @ `ece9dd2` + the audit tooling (PR #28).
- **Severity:** High. **Where:** `src/Sender.cpp`, the window-thread call (`OnWndProc`) and the
  `Type` lambda.
- **Finding:** keys and text are sent from a call that runs inside the game's window procedure.
  If that call threw (for example out of memory while converting the text), the exception would
  go through the game's message loop and end the game.
- **Decision (2026-11-21):** fix. Catch everything around the call and report the step as
  failed, so the worker aborts the macro the usual safe way (Escape only if our chat box is
  still open). The lambda's own text copy happens on the worker thread, covered by SEC-002; it
  keeps a `NOLINT(bugprone-exception-escape)` with that reason.
- **Status:** Fixed in **PR #29** (`feature/audit-fixes`, commit `29feb1d`), first build
  `29feb1d`.
- **Release:** 2026.12.09.0548.

### SEC-002

- **Found:** 2026-11-21 20:22 UTC, while fixing SEC-001 (the rerun's remaining warning led to
  `WorkerMain`).
- **Severity:** High. **Where:** `src/Sender.cpp`, `WorkerMain`.
- **Finding:** the sender thread had no `try`. Any exception while preparing or running a send
  (placeholders, a bad value from a `{json}` page, `{map}`, out of memory) would reach
  `std::terminate` and close the game.
- **Decision (2026-11-21):** fix. Catch `std::exception` and everything else around
  `Prepare`/`Run` and treat it as a failed send: `CloseChatIfOpen`, status Failed with "Internal
  error while sending", logged.
- **Status:** Fixed in **PR #29**, commit `29feb1d`, first build `29feb1d`.
- **Release:** 2026.12.09.0548.

### SEC-003

- **Found:** 2026-11-21 20:07 UTC, first audit run (`bugprone-unchecked-optional-access`).
- **Severity:** Info. **Where:** `src/Sender.cpp:401`, `WorkerMain`.
- **Finding:** `*s_Job` was read without a check. The wait before it only returns when there is
  a job or the addon is stopping, so it couldn't be empty: a false positive in practice.
- **Decision (2026-11-21):** fix anyway (one line, and safer if the wait ever changes):
  `if (!s_Job) continue;`.
- **Status:** Fixed in **PR #29**, commit `29feb1d`, first build `29feb1d`.
- **Release:** 2026.12.09.0548.

### SEC-004

- **Found:** 2026-11-21 20:07 UTC, first audit run (`bugprone-empty-catch`).
- **Severity:** Low. **Where:** `src/MapNames.cpp:57`, reading the `maps.json` cache.
- **Finding:** map ids were parsed with `std::stoul` inside `catch (...) {}`. It worked (a bad
  key was skipped), but it hid errors and accepted partial numbers like `"12abc"`. `maps.json`
  can be damaged or hand-edited.
- **Decision (2026-11-21):** fix. Parse with `std::from_chars`, which can't throw, and accept only
  a whole number that fits in 32 bits.
- **Status:** Fixed in **PR #29**, commit `29feb1d`, first build `29feb1d`.
- **Release:** 2026.12.09.0548.

### SEC-005

- **Found:** 2026-11-21 20:07 UTC, first audit run (`bugprone-narrowing-conversions`, 3 places).
- **Severity:** Info. **Where:** `src/Ui.cpp:1319`, `ChannelColorVec`.
- **Finding:** colour bytes (0 to 255) converted from `uint32_t` to `float` without a cast.
  Harmless: the values always fit.
- **Decision (2026-11-21):** fix with explicit `static_cast<float>`, so the audit stays clean.
- **Status:** Fixed in **PR #29**, commit `29feb1d`, first build `29feb1d`.
- **Release:** 2026.12.09.0548.

### SEC-006

- **Found:** 2026-11-21 20:13 UTC, audit run with `-Tests`
  (`clang-analyzer-core.NonNullParamChecker`).
- **Severity:** Info (test code only; not in the DLL). **Where:**
  `tests/MacroTreeTests.cpp:32`, `TestDepthLimit`.
- **Finding:** `CHECK` doesn't stop the test, so a failed `deepest != nullptr` check would be
  followed by `*deepest`.
- **Decision (2026-11-21):** fix: return after the failed check.
- **Status:** Fixed in **PR #29**, commit `29feb1d`, first build `29feb1d`.
- **Release:** 2026.12.09.0548.

### SEC-007

- **Found:** 2026-11-22 00:00 UTC (approx.), quick audit of `feature/search-import-mouse`
  (`tools/run_audit.ps1 -Changed -Tests`, clang-tidy `bugprone-exception-escape`), on commit
  `821f6cd`.
- **Severity:** Info. **Where:** `src/Search.h:27`, `Search::Result`, moved into `s_Search` every
  frame (`Ui.cpp`, `UpdateSearch`).
- **Finding:** `Search::Run` returned a new `Result` (three `unordered_set`s) that was moved into
  the UI's copy each frame. MSVC's `unordered_set` move can allocate, so the move can throw; only
  when out of memory, like any other allocation on the render thread. No real risk, but it also
  rebuilt the sets every frame.
- **Decision (2026-11-22):** fix. `Search::Run` now fills the caller's `Result` in place (cleared
  first), so nothing is moved and the sets keep their memory.
- **Status:** Fixed in **PR #30** (`feature/search-import-mouse`), commit `afab95b`, first build
  `afab95b`.
- **Release:** 2026.12.09.0548.
- The same audit's `/security-review` (the branch diff, with `docs/security-review.md`) found
  nothing: the checked candidates (search range maths, UTF-8 folding at string ends, highlight
  pointers, `WrapInFolder` ownership and the import package's lifetime, link files from an
  imported library, the mouse hotkey rules) were all false positives.

### The 2026-11-22 full audit (SEC-008 to SEC-026)

- **How:** the claude-security full scan (medium effort, scope from
  [security-review.md](security-review.md): `src/`, `tests/`, `tools/`, `.github/workflows/`) on
  `feature/localization` @ `028549c`, started 2026-11-22 01:59 UTC. Report:
  `CLAUDE-SECURITY-20261122-015931/` (git-ignored). Every finding below was confirmed by the
  scan's three-lens panel. The `tools/run_audit.ps1` clang audit on the same commit was clean.
  The scan's ids (F1-F9) are given for each.
- **Patches:** claude-security's suggest-patches job wrote a patch for each finding, checked by
  an independent verifier and an adversarial reviewer; one revision was allowed. F5 and F6 were
  declined (see SEC-012, SEC-013). SEC-017 to SEC-026 were found by those reviewers while
  checking the patches; they aren't in the scan report.
- **Release:** SEC-008 to SEC-026 are released in 2026.12.09.0548 (each finding names it).

### SEC-008

- **Found:** 2026-11-22 01:59 UTC, claude-security full scan (F1). **Severity:** High.
  **Where:** `src/MacroTree.cpp:700`, `Tree::FromJson`.
- **Finding:** each trash item was copied with `json::array({*item})`. nlohmann's copy recurses
  once per nesting level, so an import, a whole library or a `macros.json` whose trash item is
  nested about 200,000 levels deep overflowed the stack, and the game closed.
- **Decision (2026-11-22):** fix. The item is read in place through `Parser::ParseNode`.
- **Status:** Fixed in PR #33 (into `feature/localization`, brought to `main` by PR #34), commit `5b97f25`; first build `1dcd3c0`.
- **Release:** 2026.12.09.0548.

### SEC-009

- **Found:** 2026-11-22 01:59 UTC, claude-security full scan (F2). **Severity:** High.
  **Where:** `src/MacroTree.cpp:258`, `MakeNamesUnique`.
- **Finding:** every repeated name tried `Name (2)`, `Name (3)`... and rescanned all siblings for
  each try, about N³ work: 10,000 same-named macros froze the game. The patch review also found
  that the loop never ended for two copies of a 99- or 100-byte name, because the 100-byte cut
  removes the number again.
- **Decision (2026-11-22):** fix. Hash sets of taken names and a counter per name, with the same
  names as before; a name too long for its number is cut shorter. Output was compared with the old
  code on 20,000 random libraries.
- **Status:** Fixed in PR #33 (into `feature/localization`, brought to `main` by PR #34), commit `dc2cba4`; first build `1dcd3c0`.
- **Release:** 2026.12.09.0548.

### SEC-010

- **Found:** 2026-11-22 01:59 UTC, claude-security full scan (F3). **Severity:** High.
  **Where:** `src/MacroTree.cpp:185`, `ParseChildren`.
- **Finding:** `jc.value("expanded", true)` throws `type_error` when the key isn't a bool (for
  example `"yes"`). Nothing on the import or paste path catches it, so it left the render
  callback.
- **Decision (2026-11-22):** fix. `find` plus `is_boolean`; a wrongly typed value reads as open,
  like a missing one. A `macros.json` with such a value now loads instead of being set aside.
- **Status:** Fixed in PR #33 (into `feature/localization`, brought to `main` by PR #34), commit `f8f58b1`; first build `1dcd3c0`.
- **Release:** 2026.12.09.0548.

### SEC-011

- **Found:** 2026-11-22 01:59 UTC, claude-security full scan (F4). **Severity:** High.
  **Where:** `src/MacroTree.cpp:662`, `Tree::FromJson`.
- **Finding:** `aJson.value("format", 0)` throws on `null`, text, a list or an object, the same
  way as SEC-010.
- **Decision (2026-11-22):** fix. Such a file is refused (`FromJson` returns false: an import
  error, or "unreadable" for `macros.json`, as before). Numbers and bools read exactly as before.
  `Exchange::FromJsonText` also catches `std::exception` and shows "It couldn't be read.". A first
  attempt that loaded these files with a warning was rejected for changing more than needed.
- **Status:** Fixed in PR #33 (into `feature/localization`, brought to `main` by PR #34), commit `36e562c`; first build `1dcd3c0`.
- **Release:** 2026.12.09.0548.

### SEC-012

- **Found:** 2026-11-22 01:59 UTC, claude-security full scan (F5; the panel lowered it to Low).
  **Severity:** Medium. **Where:** `src/Placeholders.cpp:181`, `{json}`, through `Http::Get`.
- **Finding:** the URL of `{json path url}` can come from someone else's import. Only the scheme
  is checked, so it can reach `localhost`, the LAN or link-local services (also through a
  redirect), and one value of the answer is typed into a chat channel the macro's author chose.
- **Decision:** open, needs the owner. Two patches were declined. The first checked the address
  when connecting, but a reused keep-alive connection skipped the check. The second checks the
  connection actually used (`WINHTTP_OPTION_CONNECTION_INFO` at `SENDING_REQUEST`), closing every
  path the reviewer tried, but anyone with a WinHTTP proxy on their PC or LAN would lose `{json}`
  entirely. Its draft is `CLAUDE-SECURITY-20261122-015931/F5-declined-draft.diff`. See also the
  todo "Hide {txt} and {json} behind an advanced setting".
- **Decision (2026-11-22, the owner):** fix it proxy-aware. `Http::GetPublic` (for `{json}`) uses
  the draft's address rules (`src/NetAddress.*`) and pins WinHTTP's default proxy setting for the
  request:
  - **no proxy:** the draft's check, on the address of the connection actually used, before every
    request (new, reused keep-alive and redirect hops);
  - **a proxy:** that address is the proxy's, so the target's name is looked up first
    (`GetAddrInfoW`) and every redirect's (`WINHTTP_CALLBACK_STATUS_REDIRECT`); any local address
    refuses it, and so does a name that can't be looked up (owner: fail closed). Only plain host
    names (letters, digits, `-`, `.`) and IP literals are sent, so the proxy can't read the name
    differently from our lookup. The real connection is still checked before every request: a
    local address passes only if it is one of the proxy's own (its names looked up when the
    request starts), so a host WinHTTP reaches directly (the bypass list) gets the no-proxy check.
  - **Accepted limit (owner):** behind a proxy, a DNS server that answers us with a public
    address and the proxy with a local one (DNS rebinding), or split-horizon DNS on the proxy's
    side. It needs the attacker's own DNS server and a proxy that can reach the LAN.
  Quick audit of the PR (2026-11-22, `/security-review`): no findings; its notes 1 (check the real
  connection behind a proxy too) and 2 (odd host names) are closed as above, note 3 (split-horizon
  DNS) falls under the accepted limit.
  Checked without a proxy: the GW2 API works; `127.0.0.1`, `localhost`, `[::1]`, `192.168.1.1`,
  `169.254.169.254` and `localtest.me` (a public name for 127.0.0.1) are refused. Through a real
  local proxy (`127.0.0.1:8888`, a test build that pins it): the GW2 API works through the proxy;
  the same local targets are refused at the lookup and never reach the proxy; `odd_name.example.com`
  is refused for its name. With a dead proxy: "couldn't connect". Not checked: a redirect through
  a proxy, and a bypass-list host (in-game check I5).
- **Status:** Fixed in PR #37, commits `9f7d407` and `07fcc1a`; first build `1c64321`.
- **Release:** 2026.12.09.0548.
- **Later (2026-11-23, owner):** `{json}` was removed altogether (branch `feature/remove-txt-json`,
  commit `b606a93`), and with it `Http::GetPublic` and `src/NetAddress.*`: no macro can make the
  addon fetch an address now. A line that still has `{json}` is refused. The finding stays Fixed.

### SEC-013

- **Found:** 2026-11-22 01:59 UTC, claude-security full scan (F6). **Severity:** Medium.
  **Where:** `src/Sender.cpp:149` (`TypeUtf8`), `src/Placeholders.cpp`, `src/SendPlan.cpp`.
- **Finding:** a `{json}` value (or a `{txt}` line) can hold control characters such as Backspace
  or Escape, or start with `/`, so it can pick a channel or a chat command the macro didn't name.
- **Decision:** open, needs the owner. The second patch attempt was still rejected: after a
  channel command the user wrote (`/g {json ...}`), a value `/w Name` still picks another channel.
  Its draft is `CLAUDE-SECURITY-20261122-015931/F6-declined-draft.diff`. SEC-015 already cleans
  control characters in stored lines.
- **Decision (2026-11-22, the owner):** finish the fix. Built on the draft, with the gap closed:
  `Placeholders::Expand` marks which bytes came from a value (`Result::FromValue`), and
  `SendPlan::Build` walks each box we type into the way chat reads commands. Every `/` at the
  start (after any kind of space) or right after a command word and its spaces must be one the
  user wrote, so `/g /w Name` from `/g {json}` is refused while `/g {time}` and the user's own
  `/g /wave` are not. Control characters in every value become spaces; typed text with one is
  refused. Tests: `TestControlCharacters`, `TestFromValue` (placeholders), `TestControlCharacters`,
  `TestPlaceholderCommand` (send plan); in-game check I8.
- **Status:** Fixed in PR #36, commit `727675a`; first build `15aba71`.
- **Release:** 2026.12.09.0548.
- **Later (2026-11-23, owner):** `{txt}` and `{json}` were removed (branch
  `feature/remove-txt-json`, commit `b606a93`). The guard stays: `{map}` and `{today}` still bring
  outside text into a line.

### SEC-014

- **Found:** 2026-11-22 01:59 UTC, claude-security full scan (F7). **Severity:** High.
  **Where:** `src/Exchange.cpp:445` (`ExportJsonText`), `src/Storage.cpp` (`WriteJson`).
- **Finding:** a `.txt` import, pasted text or a link file that isn't UTF-8 (for example an ANSI
  file with `ä`) stored bytes that nlohmann's strict `dump()` refuses. Every save then failed for
  the rest of the session, and a JSON export threw out of the render callback.
- **Decision (2026-11-22):** fix. Invalid UTF-8 becomes U+FFFD where text comes in
  (`ChatLine::RepairUtf8`, with a warning), both dumps use `error_handler_t::replace`, and exports
  catch exceptions and go through `ShowError`. Checked against Python's decoder on about 2.9
  million inputs.
- **Status:** Fixed in PR #33 (into `feature/localization`, brought to `main` by PR #34), commit `8ea6ce0`; first build `1dcd3c0`.
- **Release:** 2026.12.09.0548.

### SEC-015

- **Found:** 2026-11-22 01:59 UTC, claude-security full scan (F8; 2 of 3 panel votes).
  **Severity:** Medium. **Where:** `src/Sender.cpp:149` (`TypeUtf8`), fed by `ParseMacro`,
  `ParseLine` and `ParseRaw`.
- **Finding:** CR, Tab, Esc and other control characters in an imported line were stored and then
  typed into chat as `WM_CHAR`, outside the sender's checked steps.
- **Decision (2026-11-22):** fix. `ChatLine::ControlsToSpaces` turns each C0, DEL and C1 character
  into a space where text comes in. Control-free lines parse exactly as before (200,000 inputs
  compared).
- **Status:** Fixed in PR #33 (into `feature/localization`, brought to `main` by PR #34), commit `d7435e2`; first build `1dcd3c0`.
- **Release:** 2026.12.09.0548.

### SEC-016

- **Found:** 2026-11-22 01:59 UTC, claude-security full scan (F9). **Severity:** Medium.
  **Where:** `src/Exchange.cpp:350` (`CopyMacro`), `src/Exchange.h` (`Options::KeepHotkeys`).
- **Finding:** **Keep hotkeys** was ticked by default and the preview didn't show hotkeys, so a
  shared file could bind its macro to an ordinary key such as `1`.
- **Decision (2026-11-22):** fix. The box starts unticked on every load; when ticked, the preview
  shows each hotkey. Left for later: flagging `{txt}`/`{json}` in the preview, and imported
  hotkeys without Ctrl/Alt/Shift or that clash with one of yours.
- **Status:** Fixed in PR #33 (into `feature/localization`, brought to `main` by PR #34), commit `11e0ab7`; first build `1dcd3c0`.
- **Release:** 2026.12.09.0548.

### SEC-017

- **Found:** 2026-11-22 (approx.), the SEC-009 patch reviewers. **Severity:** High.
  **Where:** `src/MacroTree.cpp`, `Tree::FromJson` → `NewId` → `IdInUse` → `Find`.
- **Finding:** every node without an id gets a new id by walking the whole tree, so N id-less
  nodes cost about N²: 50,000 id-less macros (1.4 MB) took about 40 s with SEC-009 fixed.
- **Decision (2026-11-22):** fix. The tree keeps the set of ids in use (filled from the parser's
  ids on load, or once on the first new id), so each new id is one lookup. 50,000 id-less macros
  now load in well under a second (test `TestManyMissingIds`). Importing many items into one
  folder was also slow for another reason, fixed in the same PR: see SEC-027.
- **Status:** Fixed in PR #35, commit `644f9ed`; first build `f055144`.
- **Release:** 2026.12.09.0548.

### SEC-018

- **Found:** 2026-11-22 (approx.), the SEC-009 and SEC-011 patch reviewers. **Severity:** High.
  **Where:** `src/Exchange.cpp:179-186` (`FreeName`), `src/MacroTree.cpp:414-421`
  (`Tree::FreeName`).
- **Finding:** the same `CleanName(name + " (n)")` loop as SEC-009: for a taken name of 99-100
  bytes it never ends. The import one runs every frame in `BuildPlan`, so re-importing your own
  export of a folder with a 100-character macro name into the same place freezes the game. The
  trash one runs on Restore.
- **Decision (2026-11-22):** fix. Both loops (and `AddNamed` in `Apply`, which gave up after 1,000
  tries) now use `Tree::NumberedName`, the shortened-name rule from SEC-009: the name is cut so
  all of " (n)" fits, so every number gives a new name. A 100-byte name becomes 96 bytes + " (2)".
- **Status:** Fixed in PR #35, commit `644f9ed`; first build `f055144`.
- **Release:** 2026.12.09.0548.

### SEC-019

- **Found:** 2026-11-22 (approx.), the SEC-009 patch verifier. **Severity:** Low.
- **Finding:** with SEC-009's hash sets, 32,768 names crafted to share one bucket (3.7 MB) still
  take about 13 s (the old code: about 217 s). `std::set` would bound it at N log N.
- **Decision (2026-11-22, the owner):** fix them in a batch (PR 3), one commit per finding. Ordered `std::set`/`std::map` for the names and ids read from files: `MakeNamesUnique`, the parser's `SeenIds` and the tree's `m_UsedIds`, and the import's `Dest` and `NameIndex` maps (from SEC-027), so crafted hash collisions can't slow them. Language-file keys must already be known English texts, so those sets stay hashed.
- **Status:** Fixed in PR #38, commit `5d1d31f`; first build `b76b291`.
- **Release:** 2026.12.09.0548.

### SEC-020

- **Found:** 2026-11-22 (approx.), the SEC-011 adversarial reviewer. **Severity:** Low.
  **Where:** `src/Exchange.cpp:65` (`Utf8Name`) and its callers (folder reader, `FromPath`,
  `FromLibraryFile`, `Ui.cpp:2212/2349`).
- **Finding:** `path::u8string()` throws `std::system_error` on a file name with an unpaired
  surrogate, outside any `try`. A file `a\xD800.json` in `imports\` would throw every frame.
  Getting such a name onto the disk is not verified.
- **Decision (2026-11-22, the owner):** fix them in a batch (PR 3), one commit per finding. New `src/PathText.*` converts paths to and from UTF-8 without throwing (a bad sequence becomes U+FFFD); every `u8string()` (also in log lines inside `catch` blocks) uses it. Tested by `tests/PathTextTests.cpp`.
- **Status:** Fixed in PR #38, commit `7bc9411`; first build `b76b291`.
- **Release:** 2026.12.09.0548.

### SEC-021

- **Found:** 2026-11-22 (approx.), the SEC-011 adversarial reviewer. **Severity:** Low.
  **Where:** `src/MapNames.cpp:51`, `LoadFile`.
- **Finding:** `j.value("format", 0)` and `j.value("lang", "")` throw on a wrongly typed
  `maps.json`, outside any `try`. Local file only.
- **Decision (2026-11-22, the owner):** fix them in a batch (PR 3), one commit per finding. `format` and `lang` are read with `find` plus a type check; a wrongly typed cache is thrown away and rebuilt. No other `json::value()` call is left.
- **Status:** Fixed in PR #38, commit `92381e8`; first build `b76b291`.
- **Release:** 2026.12.09.0548.

### SEC-022

- **Found:** 2026-11-22 (approx.), the SEC-009 adversarial reviewer. **Severity:** Low.
  **Where:** `src/Ui.cpp:2471`, the import preview's warnings.
- **Finding:** every warning is drawn each frame; a crafted 4 MB file can produce about 2 million
  (for example non-object entries). Older than the audited changes.
- **Decision (2026-11-22, the owner):** fix them in a batch (PR 3), one commit per finding. At most `kMaxWarnings` (200) are kept: the tree parser counts the rest while reading (so memory stays small too), and the folder reader is cut the same way; the last line says how many more there were. Test `TestWarningsCapped`.
- **Status:** Fixed in PR #38, commit `82e86e0`; first build `b76b291`.
- **Release:** 2026.12.09.0548.

### SEC-023

- **Found:** 2026-11-22 (approx.), the SEC-014 adversarial reviewer. **Severity:** Low.
  **Where:** `src/Ui.cpp:1636`, `LinkSync`.
- **Finding:** with SEC-014, a 100 KB non-UTF-8 link file is repaired to about 300 KB. After an
  edit it's written back that size, past the 256 KB read limit, so the link stops syncing; a
  `.txt` export of it can't be imported again.
- **Decision (2026-11-22, the owner):** fix them in a batch (PR 3), one commit per finding. A link file over 256 KB once repaired is refused (the editor says why), a macro whose file text would be over 256 KB isn't written to its link (a warning, tried again after the next edit), and a `.txt` import over its limit once repaired is left out. Tests in `LinkSyncTests` and `ExchangeTests`. A typed macro over 256 KB can still be exported as `.txt` and then not imported; accepted, as no chat macro needs that much.
- **Status:** Fixed in PR #38, commit `973b231`; first build `b76b291`.
- **Release:** 2026.12.09.0548.

### SEC-024

- **Found:** 2026-11-22 (approx.), the SEC-014 adversarial reviewer. **Severity:** Low.
  **Where:** `src/Storage.cpp:98` (`FreeFile`, from `ExportToFile`), `src/LinkSync.cpp:47`,
  `src/Ui.cpp:2401`.
- **Finding:** ImGui 1.80 passes a lone surrogate `WM_CHAR` into a text box, and `fs::u8path`
  then throws in the render callback. Needs a crafted keypress or a faulty input method.
- **Decision (2026-11-22, the owner):** fix them in a batch (PR 3), one commit per finding. Fixed with SEC-020: every `fs::u8path` uses `PathText::FromUtf8` (an encoded surrogate from ImGui becomes U+FFFD).
- **Status:** Fixed in PR #38, commit `7bc9411`; first build `b76b291`.
- **Release:** 2026.12.09.0548.

### SEC-025

- **Found:** 2026-11-22 (approx.), the SEC-014 adversarial reviewer. **Severity:** Low.
  **Where:** `src/Exchange.cpp`, folder import.
- **Finding:** 2,000 files of 256 KB can hold about 1.5 GB after repair; a `bad_alloc` in
  `FromPath` or `Apply` on the render thread isn't caught. Needs a crafted 512 MB folder.
- **Decision (2026-11-22, the owner):** fix them in a batch (PR 3), one commit per finding. A folder import reads at most `kMaxFolderBytes` (16 MB) of text, `FromPath` turns anything thrown into the package's error, and if `Apply` throws, the library is put back from the Undo import copy and the error window says nothing was imported. With SEC-023 each file stays within 256 KB after repair.
- **Status:** Fixed in PR #38, commit `7afa630`; first build `b76b291`.
- **Release:** 2026.12.09.0548.

### SEC-026

- **Found:** 2026-11-22 (approx.), the SEC-015 adversarial reviewer. **Severity:** Info.
  **Where:** `src/Ui.cpp:1404`, `InputString`.
- **Finding:** the editor maps only `\n`, `\r` and `\t`, and ImGui doesn't filter C1 characters,
  so a pasted U+0085 stays in the line (and is typed) until the library is next loaded. Needs the
  user's own paste. Fix: use `ChatLine::ControlsToSpaces` there.
- **Decision (2026-11-22, the owner):** fix them in a batch (PR 3), one commit per finding. `InputString` uses `ChatLine::ControlsToSpaces`.
- **Status:** Fixed in PR #38, commit `4716bfe`; first build `b76b291`.
- **Release:** 2026.12.09.0548.

### SEC-027

- **Found:** 2026-11-22 22:05, while fixing SEC-017 (a timing test of `Exchange::Apply`).
  **Severity:** High. **Where:** `src/Exchange.cpp` (`ApplyItems` → `AddNamed`) →
  `src/MacroTree.cpp` (`Tree::Add` → `CheckName`).
- **Finding:** every imported item is checked against all its new siblings, lower-casing each
  name again, so importing N macros into one folder costs about N². One import is capped at 5,000
  items (`kMaxImportItems`); measured in the unoptimised test build, those 5,000 took 19 s to
  apply (reading and planning took under 0.5 s). Release is faster but still freezes the game
  for a while, and the folder can already hold many more items. SEC-017's fix removed the id
  half of this cost, not the name half.
  The import preview had the same problem: on every clash `BuildPlan` found the existing item by
  scanning all its siblings (`Dest::Find`), and the plan is rebuilt every frame while the Import
  window is open, so re-importing a big file into the same folder froze the game before Import was
  even clicked.
- **Decision (2026-11-22):** fix, in the SEC-017/018 PR. `Apply` keeps a name index per
  destination folder (`NameIndex`) and adds with `Tree::AddKnownFree`, which skips the sibling
  scan; `Dest` keeps the existing items by lower-case name. Test `TestApplyMany`: 5,000 macros
  into one folder, again (all renamed), then with Replace.
- **Status:** Fixed in PR #35, commit `1247a73`; first build `f055144`.
- **Release:** 2026.12.09.0548.

### SEC-028

- **Found:** 2026-11-23 01:14 UTC, the quick audit (`/security-review`) of the import-flags PR
  (a lower-confidence note). **Severity:** High (a game freeze from an imported file, as
  SEC-027). **Where:** `src/Placeholders.cpp` (`Uses`, `HasPlaceholders`, both through
  `NameAt`).
- **Finding:** both called `NameAt` for every `{`, and each call scanned forward to the next `}`.
  A line full of `{` (an imported macro's message can be megabytes) cost about N² per call. The
  new `Uses` runs on every imported macro every frame while the Import window is open (the
  preview's {txt}/{json} marks), and `HasPlaceholders` every frame in the editor once such a
  macro is in the library, so either froze the game. `Expand` has the same loop, but runs on
  the sender's worker thread, once per send.
- **Decision (2026-11-23):** fix in the same PR, since that PR adds `Uses`. One shared pass
  (`AnyName`) finds the same names as `NameAt` (a `{` whose first `}` comes before any other
  `{`). Tests: edge cases matching `Expand`, and 2 MB of `{` under 2 s in the test build.
  `Expand` is left as it is (worker thread, not a freeze); open for the owner to revisit.
- **Decision (2026-11-23, owner):** fix `Expand` too. `NameAt` now carries the first `}` it
  found forward (the `{` it's asked about only moves forward), and `Expand` copies a run of `{`
  in one go (only the last can start a placeholder). Same output; tests add 2 MB of `{` through
  `Expand` and cases for the carried `}`. Timed in an optimized build: 2 MB in about 0.15 s,
  growing in step with the length.
- **Status:** Fixed for `Uses` and `HasPlaceholders` in PR #39, commit `83be7f6`, first build
  `aa37a53`. `Expand` fixed in PR #40, commit `f225118`, first build `ce420d7`.
- **Release:** 2026.12.09.0548.

### SEC-029

- **Found:** 2026-11-23 05:00 UTC, following up SEC-030 in the quick audit of
  `feature/todo-section-2` (`tools/run_audit.ps1 -Changed -Tests` and `/security-review`).
- **Severity:** Medium. **Where:** `src/MapNames.cpp`, `ThreadMain`.
- **Finding:** the map-names worker thread (single lookups, and since PR #45 the full map list:
  about 10 requests, parsing and saving `maps.json`) ran without a `try`. Anything thrown there,
  out of memory or an unexpected library error, would reach `std::terminate` and close the game,
  as SEC-002 did for the sender thread. The thread existed before PR #45, but that PR gives it
  much more to do.
- **Decision (2026-11-23):** fix. Each step (one wait, then one batch or the full list) runs
  inside `try`; a throw is logged, "loading" is cleared and the queued ids may be asked for
  again, and the thread carries on.
- **Status:** Fixed in **PR #45** (`feature/todo-section-2`), commit `0bdcc55`, first build
  `c52820b`.
- **Release:** 2026.12.09.0548.

### SEC-030

- **Found:** 2026-11-23 04:59 UTC, quick audit of `feature/todo-section-2` (clang-tidy
  `bugprone-exception-escape`).
- **Severity:** Info. **Where:** the implicit move constructors of `Exchange::Package`,
  `MacroTree::Tree` and `MapCatalog::Cache`.
- **Finding:** each holds a `std::set`, and MSVC's `std::set` allocates a new head node when
  moved, so the move can throw `bad_alloc`. `Package` and `Tree` were the same on `main`; they
  show up now because their headers changed.
- **Decision (2026-11-23):** accept. It only happens when out of memory, like any other
  allocation; none of these moves is in a `noexcept` function or a callback from the game, and
  the worker threads that move a `Cache` catch everything (SEC-029).
- **Status:** Accepted. Since 2026-11-23 each of the three has a
  `// NOLINT(bugprone-exception-escape): SEC-030` (`feature/security-scan-plan`), so CI's clang
  audit stays clean.

### SEC-031

- **Found:** 2026-11-23 04:59 UTC, quick audit of `feature/todo-section-2` (clang-tidy
  `cppcoreguidelines-pro-type-member-init`).
- **Severity:** Info. **Where:** `src/GameKeys.h`, `Bind::Use`.
- **Finding:** the field had no default value. Every entry in the table sets it, so nothing read
  an uninitialized pointer.
- **Decision (2026-11-23):** fix: `= nullptr`.
- **Status:** Fixed in **PR #45** (`feature/todo-section-2`), commit `0bdcc55`, first build
  `c52820b`.
- **Release:** 2026.12.09.0548.

### SEC-032

- **Found:** 2026-11-23 04:59 UTC, quick audit of `feature/todo-section-2` (clang-tidy
  `bugprone-narrowing-conversions`).
- **Severity:** Info. **Where:** `src/Ui.cpp`, `DrawMapPicker` (the results box height).
- **Finding:** a `size_t` (at most 6) added to a `float` without a cast. Harmless.
- **Decision (2026-11-23):** fix with an explicit `static_cast<float>`.
- **Status:** Fixed in **PR #45** (`feature/todo-section-2`), commit `0bdcc55`, first build
  `c52820b`.
- **Release:** 2026.12.09.0548.
- The same audit's `/security-review` of the branch found nothing else: the GW2 API responses
  and `maps.json` (ids checked, names at most 200 bytes and `SafeText`, file read up to 4 MB,
  the request language from a fixed list), map names drawn as `%s` arguments or labels (never as
  a format string), and `TR()` texts shared with worker threads (freed only after every thread
  is joined) were all fine. Not a security issue but fixed too: importing a whole library
  compared an error message's text to choose its own message (`Exchange::FromLibraryFile`); it
  now uses a flag (`Package::NotOurFormat`).

### SEC-033

- **Found:** 2026-11-24 03:34 UTC, quick audit of `feature/folder-filters` (diff review).
- **Severity:** High (can freeze the game). **Where:** `src/MacroTree.cpp`, `ParseFilter` (reading
  `"map_ids"`) and `ReachOf` (combining a node's filter with its folders').
- **Finding:** `"map_ids"` was read from a file without a limit (the editor allows 50, but a file
  could have any number: about 500,000 fit in a 4 MB import). With folder filters, `ReachOf`
  copies and sorts every map list on the way up, for every folder and macro drawn in the library
  tree, every frame (and for every hotkey and quick menu check). One crafted folder in an
  imported file, or a shared `macros.json`, would make every frame sort it once per item inside
  it, and the game would freeze. Before folder filters a macro's own huge list was only scanned,
  not sorted, once per frame.
- **Decision (2026-11-24):** fix it: read at most `kMaxMapIds` (50) ids per folder or macro, the
  same limit as the editor, with a warning naming the item. Tested in `tests/FilterTests.cpp`
  (`TestFolderFilterJson`).
- **Status:** Fixed in **PR #63** (`feature/folder-filters`), commit `5cf4246`, first build
  `3070952`.
- **Release:** 2026.12.09.0548.

### SEC-034

- **Found:** 2026-11-24 05:01 UTC, by claude-security area A (whole, `be4c6e8`, high effort;
  confirmed by all three verifiers).
- **Severity:** High (can freeze the game; claude-security rated it Medium on its own scale).
  **Where:** `src/MacroTree.cpp:289`, `ParseMacro` (reading `"lines"`).
- **Finding:** every other way lines come in stops at `kMaxLines` (50): the `.txt` import
  (`Exchange.cpp`, `AddTextMacro`), link files (`LinkSync.cpp`) and the raw editor. The JSON
  path (`Exchange::FromJsonText` → `Tree::FromJson` → `ParseMacro`) adds every object in
  `"lines"`, and `Exchange::Finish` only counts folders and macros. A 4 MB export can hold one
  macro with about 1.4 million lines (`{}` each); the preview shows "1 new macro". Selecting it
  draws every line every frame (the game freezes), every save writes over 100 MB of JSON on the
  render thread, it stays in the trash after a delete, and sending it would type every non-empty
  line into chat. Same class as SEC-033 (a list from a file without the editor's limit).
- **Suggested fix:** stop after `kMaxLines` lines in `ParseMacro`, with a warning naming the
  macro (counted against `kMaxWarnings`), which covers imports, `macros.json` and backups at
  once; test with a JSON macro of `kMaxLines + 5` lines.
- **Decision (2026-11-24):** fix it as suggested (owner), in `feature/security-lines-cap`.
- **Status:** Fixed in **PR #67** (`feature/security-lines-cap`), commit `7389e5d`, first build
  `7d9876e`. Tested in `tests/MacroTreeTests.cpp` (`TestJsonLineLimit`); in-game check J9.
- **Release:** 2026.12.09.0548.
- The same scan's panel rejected six candidates: a trashed item's `from_ids` list (any length)
  rebuilding that many folders on Restore (3 variants), and a `link_file` path loaded without
  `CheckPath` reaching `ShellExecuteW` or a write (3 variants). Both are real gaps in the code but
  can only be set by the user's own `macros.json`, `.bak` or backups: every import path empties
  the trash and clears link paths (`Exchange::FromJsonText`, `CopyMacro`).

### SEC-035

- **Found:** 2026-11-24 12:58 UTC, by claude-security area B (whole, `cd2868b`, high effort;
  reported twice, as F1 and F2, both confirmed by all three verifiers).
- **Severity:** High (can freeze the game and leave chat open with someone else's file;
  claude-security rated it Low on its own scale). **Where:** `src/SendPlan.cpp:110` and `:177`
  (`SendPlan::Build`), `src/Sender.cpp:146` (`TypeUtf8`).
- **Finding:** the only length check before typing measures `ChatLine::TypedText(l)`, which for
  a whisper is `"/w " + Message`: the recipient (`Line::WhisperTo`) never meets the 199-unit
  limit, and nothing on the way in limits it either (`MacroTree::ParseMacro`,
  `ChatLine::ParseLine`, link files; only the whole file is capped, 4 MB for JSON, 256 KB for
  `.txt`). `Build` queues the whole recipient as one Type step, and `TypeUtf8` sends one
  `WndProc_SendToGameOnly(WM_CHAR)` per UTF-16 unit inside a single call on the game's window
  thread. A shared macro with a recipient of "Bob" plus megabytes of filler imports fine (the
  editor's recipient box shows "Bob"); sending it stalls the game's message loop for as long as
  the typing runs, the worker's 1 s wait runs out, its Escape is dropped as too late, and chat is
  left open with junk in the recipient box. Nothing extra is typed into chat or executed (control
  characters are already spaces, a `/` from a placeholder is refused), and no modifier is held.
  Same class as SEC-033/SEC-034 (a field from a file without the editor's limit).
- **Suggested fix:** a recipient limit (`ChatLine::kMaxRecipientLength`, e.g. 64 UTF-16 units;
  GW2 account and character names are far shorter) checked in `SendPlan::Build` after
  placeholders are filled in, with a `SendPlanTests` case; optionally also cut `whisper_to` to it
  on load in `ParseMacro` and `ChatLine::ParseLine`.
- **Decision (2026-11-24):** fix it (owner), in `feature/security-whisper-cap`, with the limit
  set to the longest GW2 character name (19 characters, per the GW2 wiki) plus 10:
  `ChatLine::kMaxRecipientLength = 29` UTF-16 units. `SendPlan::Build` refuses a longer
  recipient after placeholders are filled in; `MacroTree::ParseMacro` (with a warning naming the
  macro) and `ChatLine::ParseLine` (`.txt` imports, link files, the raw editor) cut it to 29
  with `ChatLine::CutToUtf16`, which never splits a character; the line editor shows a red note.
- **Status:** Fixed in **PR #70** (`feature/security-whisper-cap`), commit `7f3167e`, first
  build `e1d33cf`. Tested in `tests/SendPlanTests.cpp`
  (`TestRecipientTooLong`), `tests/ChatLineTests.cpp` (`TestCutRecipient`) and
  `tests/MacroTreeTests.cpp` (`TestJsonRecipientLimit`); in-game check J9.
- **Release:** 2026.12.09.0548.
- The same scan's panel rejected one candidate (1 of 3): a language file in `localization\`
  changing the Examples folder's lines; no real impact, since the example lines are checked and
  sent like any other line.

### SEC-036

- **Found:** 2026-11-24 22:12 UTC, by claude-security area C (whole, `cac1442`, medium effort).
  The panel rejected both candidates (0 of 3) as **not security issues**, since only the
  addon's own unload reaches them, but every voter agreed the race is real; the owner chose to
  record it and fix it.
- **Severity:** Low (a correctness bug, not reachable from any file or web response, and it
  needs exact timing; the effect would be a hang when the addon unloads or the game closes).
  **Where:** `src/MapNames.cpp:291` (`MapNames::Shutdown`) with the wait in `ThreadStep`
  (`:217-218`); `src/Sender.cpp:406` (`Sender::Shutdown`) with the wait in `WorkerMain`
  (`:347`).
- **Finding:** both `Shutdown`s set their atomic `s_Stop` and call `notify_all` without taking
  the mutex the worker waits on (`s_Mutex`, `s_JobMutex`). The worker checks its predicate under
  that mutex and then blocks; if the store and the notify fall between the check and the block,
  the wakeup is lost. With no refresh due (`MapNames`) or no job queued (`Sender`) the wait has
  no timeout, nothing else notifies after unload has begun, and the `join` in `AddonUnload`
  waits forever. The comment at `src/Sender.cpp:408` ("every wait in the worker times out")
  doesn't hold for this idle wait.
- **Suggested fix:** set `s_Stop` while holding the worker's mutex (a small `lock_guard` scope
  around the store, then `notify_all` after it), in both `Shutdown`s; correct the comment.
- **Decision (2026-11-24):** fix it (owner), in `feature/security-shutdown-wakeup`.
- **Status:** Fixed in **PR #73** (`feature/security-shutdown-wakeup`), commit `134714d`,
  first build `b4815cd`. No unit test (`Sender` and `MapNames` need Nexus); in-game check L2
  (idle unload/load).
- **Release:** 2026.12.09.0548.

### SEC-037

- **Found:** 2026-11-28 13:30 UTC, by `/code-review` (medium) on `feature/blish-import`, before
  its first commit. The quick audit of the same branch (`run_audit.ps1 -Changed -Tests` and
  `/security-review`) found nothing else.
- **Severity:** Low (never reached a release or `main`; `SendPlan` already refuses a line with a
  control character or a recipient over `kMaxRecipientLength`, so nothing wrong could be typed).
  **Where:** `src/ChatShorts.cpp` (`ChatShorts::Build`), reading Chat Shorts' `macros.db`.
- **Finding:** `Tree::FromJson` puts every message and whisper recipient from a file through
  `ChatLine::ControlsToSpaces` and cuts recipients to `kMaxRecipientLength` (SEC-035). The new
  import only repaired UTF-8, so a crafted `macros.db` could bring lines that are refused at
  every send and a recipient of any length into `macros.json`.
- **Decision (2026-11-28):** fix it on the same branch.
- **Status:** Fixed on `feature/blish-import` before its first commit: both fields are cleaned,
  the recipient is cut with a warning, tested in `tests/ChatShortsTests.cpp`. **PR #107**,
  commit `ae83fa2` (the first build with it is that commit).
- **Release:** 2026.12.09.0548.

### SEC-038

- **Found:** 2026-11-28 18:30 UTC, by `/code-review` (medium) on `feature/split-long-line`,
  before its first commit. The quick audit of the same branch (`run_audit.ps1 -Changed -Tests`
  and `/security-review`) found nothing else.
- **Severity:** Low (never reached a release or `main`; it needs a line the user wrote with an
  invisible space right before a `/` in the middle, split at that place).
  **Where:** `src/ChatLine.cpp` (`ChatLine::SplitLong`), the editor's **Split into two lines**.
- **Finding:** the split refused a second line starting with `/` only after ASCII spaces. A
  zero-width, no-break or ideographic space (the characters SEC-013's check treats as spaces)
  before the `/` let a mid-line `/w Name ...` become the start of the new line, so sending it
  could type a whisper or another command the original line only had as text.
- **Decision (2026-11-28):** fix it on the same branch.
- **Status:** Fixed on `feature/split-long-line` before its first commit: `CodePointAt` and
  `IsSpaceLike` moved unchanged from `SendPlan.cpp` into `ChatLine` (one list for both checks),
  and `SplitLong` skips every space-like character before looking for `/`. Tested in
  `tests/ChatLineTests.cpp`. **PR #109**, commit `3703810` (the first build with it is
  that commit).
- **Release:** 2026.12.09.0548.

### SEC-039

- **Found:** 2026-12-05 14:55 UTC, by the quick audit's `/security-review` step on
  `feature/tree-row-clipping` (PR #158), before it was merged.
- **Severity:** Low (local builds only, never in a release: the test checklist windows are
  compiled out of GitHub builds; it needs an addon folder whose name has PowerShell syntax in it,
  and the user pastes the command themselves).
  **Where:** `src/Checklist.cpp` (`Checklist::FillCommand`), the In-game tests window's **Copy**
  buttons.
- **Finding:** `<addon>` was replaced by the addon folder and the word put in double quotes only
  when it had a space. PowerShell expands `$(...)` inside double quotes, and without quotes a
  `;` or `&` ends the command, so a folder name like that would run as code when pasted.
- **Decision (2026-12-05):** fix it on the same branch.
- **Status:** Fixed on `feature/tree-row-clipping`: the word goes in single quotes (a `'` inside
  doubled) whenever it has anything but letters, digits and `_-.:\/`. Tested in
  `tests/ChecklistTests.cpp` (`TestCommands`). **PR #158**.
- **Release:** 2026.12.09.0548.

### SEC-040

- **Found:** 2026-12-07 20:19 UTC, by claude-security (changes-only scan of area B since
  `cd2868b`, at `e005818`, effort high; 2 of 2 verifiers confirmed it). I checked it by hand
  with the same code.
- **Severity:** High (it can freeze the game with someone else's file). The scan rated it
  Medium. It needs the user to import a crafted file and then open that macro in the editor,
  and the macro must not be set to one random line.
  **Where:** `src/ChatLine.cpp:319-330` (`ChatLine::SplitLong`, its bracket pre-scan), called
  every frame from `Ui.cpp:3696` (`DrawLinesEditor`) for each line over 199 characters.
- **Finding:** a line's message from a file has no length limit (`MacroTree.cpp:404`; up to
  about 4 MB from a `.json` import or a shared `macros.json`, 256 KB from a `.txt`). For every
  `{` or `[`, the pre-scan searched for the closing bracket to the end of the message
  (`msg.find(close, i + 1)`, and `msg.find(' ', i + 1)` for `[`), and only skipped ahead
  when it found one close by. So a message of N unclosed `{` costs about N²/2 byte
  comparisons on the render thread every frame. Measured with the old code: 400,000 `{` took
  2.5 s for one call (/O2), so a 4 MB line would take minutes a frame. It's the same pattern
  as SEC-028 (`Placeholders`).
- **Proposed fix (patch written, not applied):** make the pre-scan linear. A `{` looks for its
  `}` only in the next `kMaxKeptWhole - 1` bytes (the only case where it was ever kept whole).
  For `[`, the next `]` and the next space are found once and carried forward, never searched
  again from every opener. The split it finds is unchanged. A new test in
  `tests/ChatLineTests.cpp` splits 400,000 `{`, 400,000 `[`, and 200,000 `{` followed by
  200,000 `}`. With the patch, the ChatLine and SendPlan tests pass (310 checks) in 14 ms; the
  old code needs 2.5 s for the same checks. The patch is kept outside the repository with the
  scan's report. Also possible: cap a line's message on load and import (for example a few
  times `kMaxChatLength`), which would bound every per-frame text check.
- **Checked (2026-12-09):** the patch applies to `8decb73`, and its split is the same as the old
  code's for every input (a `{` was only ever kept whole when its `}` was within
  `kMaxKeptWhole` bytes). Timed with clang -O2: 400,000 `{` took 1,183 ms a call before and 3 ms
  with the patch. The same function has a second slow spot that neither the scan nor the patch
  covers: in the split loop, `restStart(i)` (and `startsCommand`) scan the whole run of spaces
  after each of the first ~199 characters. A line with a huge run of spaces or invisible spaces
  (U+200B) still took about 55 ms a call for 1 MB of spaces and about 220 ms for 300,000 U+200B,
  with or without the patch: up to about 1 s a frame at the 4 MB a line can hold.
- **Decision (2026-12-09):** fix it with the patch, and fix the second slow spot in the same
  commit (find where the rest starts once, not again from every possible cut), with a test.
  Kept: no per-line length cap for now. The fixes go on their own branch, one commit per
  finding, before the release.
- **Status:** Fixed: PR #178 (first build `90a959c`), commit `7df5c0c` (the patch, and the
  second slow spot: `restStart` and `startsCommand` carried forward, the `{` search too, so a 4
  MB line of `{`, spaces or U+200B takes about 10 ms, what any 4 MB line costs; the split is the
  same as before on 200,000 random lines). Tests in `tests/ChatLineTests.cpp`.
- **Release:** 2026.12.09.0548.

### SEC-041

- **Found:** 2026-12-08 22:15 UTC, by claude-security (changes-only scan of area A since
  `be4c6e8`, at `aa0e5ba`, effort high; 2 of 2 verifiers confirmed it).
- **Severity:** High (it can freeze the game with someone else's file). The scan rated it
  Medium. It needs the user to import a crafted `macros.db` with **From Blish HUD**.
  **Where:** `src/ChatShorts.cpp:158-167` (`ChatShorts::FixPlaceholders`), run by `Build` on
  every line reference of every imported macro, on the render thread.
- **Finding:** for every `{`, `FixPlaceholders` searched for the `}` to the end of the message
  (`aText.find('}', open + 1)`). When another `{` came first, it moved on by one character and
  searched again. A message of N `{` and then one `}` (up to 1 MB, LiteDB's per-document cap)
  costs about N²/2 byte comparisons, and the same line can be referenced 50 times per macro.
  It's the same pattern as SEC-028 and SEC-040.
- **Proposed fix (patch `F1.patch`, passed claude-security's patch panel on its second
  attempt, not applied):** find the first `}` once and the innermost `{` before it with one
  backward search (`rfind`), so the scan is linear. The output and the missing-placeholder list
  are the same for every input. The first attempt stopped there; the panel noted the same freeze
  was still reachable through SEC-043's route, so the patch also reads each referenced line once
  (a cache in `Build`) and stops the import after 16 MB of kept line text
  (`ChatShorts::kMaxLineTextBytes`, one new warning, translated; a sentence in
  `docs/design.md`). It closes SEC-043 too. Tests in `tests/ChatShortsTests.cpp`
  (`TestCraftedFile`). Reviewed by reading: the project's tests couldn't build in the panel's
  scratch checkout, so run `tools\run_tests.ps1` after applying it. The patch is kept outside
  the repository with the scan's report (`CLAUDE-SECURITY-20261208-220346/patches/`).
- **Checked (2026-12-09):** `F1.patch` applies to `8decb73`. The new `FixPlaceholders` finds
  the same innermost `{` as the old one (the last `{` before the first `}`) and looks at each
  character a bounded number of times. The patch adds no `CHANGELOG.md` line for its new
  warning.
- **Decision (2026-12-09):** fix it with `F1.patch`, plus a `CHANGELOG.md` line for the new
  warning; run `tools\run_tests.ps1` after applying it. `F1.patch` also fixes SEC-043. The fixes
  go on their own branch, one commit per finding, before the release.
- **Status:** Fixed: PR #178 (first build `90a959c`), commit `27e8f5f` (`F1.patch` as
  written, plus the CHANGELOG line).
- **Release:** 2026.12.09.0548.

### SEC-042

- **Found:** 2026-12-08 22:15 UTC, by claude-security (changes-only scan of area A since
  `be4c6e8`, at `aa0e5ba`, effort high; 2 of 2 verifiers confirmed it).
- **Severity:** High (it can freeze the game or run it out of memory with someone else's
  file). The scan rated it Medium. It needs the user to import a crafted `macros.db` with
  **From Blish HUD**.
  **Where:** `src/LiteDb.cpp:296-338` (`LiteDb::Read`, the page and block-chain walk), called
  from `Exchange::FromChatShorts` on the render thread.
- **Finding:** the loop check (`seen`) is kept per document, and `kMaxDocBytes` caps one
  document at a time. Nothing stops many first blocks (slots) from pointing at the same 1 MB
  chain, so a file of about 1.7 MB can make the reader build 20,000 copies of a 1 MB document
  (about 20 GB kept in memory). If the documents don't parse, they aren't counted toward
  `kMaxDocuments`, so up to about 485,000 first blocks can each copy the chain (hundreds of GB
  of copying). Empty 6-byte blocks also let a chain run long without adding bytes.
- **Proposed fix (patch `F2.patch`, passed claude-security's patch panel, not applied):** one
  file-wide budget: every block read (first or chain, of a good or damaged document) counts its
  slot length, and the total may not pass the file's own size. In a real LiteDB file every
  block is its own stretch of a page, so real files never reach it. A file that reuses blocks
  gets the existing "damaged entries were left out" warning for the rest. No new texts. Test in
  `tests/LiteDbTests.cpp` (255 slots pointing at one 6-block document). Reviewed by reading
  (tests couldn't build in the panel's checkout). The patch is kept outside the repository with
  the scan's report (`CLAUDE-SECURITY-20261208-220346/patches/`).
- **Checked (2026-12-09):** `F2.patch` applies to `8decb73`, alone and with `F1.patch` (they
  change different files).
- **Decision (2026-12-09):** fix it with `F2.patch`; run `tools\run_tests.ps1` after applying
  it. The fixes go on their own branch, one commit per finding, before the release.
- **Status:** Fixed: PR #178 (first build `90a959c`), commit `dbb9a83` (`F2.patch` as
  written).
- **Release:** 2026.12.09.0548.

### SEC-043

- **Found:** 2026-12-08 22:15 UTC, by claude-security (changes-only scan of area A since
  `be4c6e8`, at `aa0e5ba`, effort high; 2 of 2 verifiers confirmed it).
- **Severity:** High (it can freeze the game or run it out of memory with someone else's
  file). The scan rated it Medium. It needs the user to import a crafted `macros.db` with
  **From Blish HUD**.
  **Where:** `src/ChatShorts.cpp:217-243` (`ChatShorts::Build`, the line references), on the
  render thread.
- **Finding:** a macro's `"lines"` are references to `chat_lines` documents, and `Build` copies
  the referenced line's message (no length limit) for every reference. A valid file of about
  15 MB can have 4,999 macros each referencing one 1 MB line 50 times: about 250,000 copies,
  roughly 250 GB. `whisper_to` and `channel` were also copied in full before being cut.
- **Proposed fix:** SEC-041's patch (`F1.patch`) closes this too: each line is read once and
  the import stops after 16 MB of kept line text. An alternative patch (`F3.patch`, passed the
  patch panel, not applied) counts each reference's text before copying it against a 16 MB
  budget (`ChatShorts::kMaxTextBytes`) and looks up the channel without copying it. **Apply
  only one of the two:** `F3.patch` doesn't apply on top of `F1.patch` (both change `Build` and
  add a warning text). Real Chat Shorts files reference each line once, so they never reach
  either budget. Also possible, and SEC-040's open question: cap one line's message on load and
  import (a few times `kMaxChatLength`), in `MacroTree::FromJson` and here. That would bound
  SEC-040, SEC-041 and this one together, but it changes which files import whole.
- **Decision (2026-12-09):** fixed by SEC-041's `F1.patch` (each line read once, the 16 MB
  budget); `F3.patch` is not used. No per-line length cap for now.
- **Status:** Fixed with SEC-041: PR #178 (first build `90a959c`), commit `27e8f5f`.
- **Release:** 2026.12.09.0548.

### SEC-044

- **Found:** 2026-12-09 04:05 UTC, by hand while checking SEC-040 to SEC-043. claude-security's
  patch panel for area A (`CLAUDE-SECURITY-20261208-220346`) had seen it while reviewing
  `F1.patch` and set it aside as outside that finding; it wasn't logged then.
- **Severity:** High (it can freeze the game with someone else's file). It needs the user to
  import a crafted `macros.db` with **From Blish HUD**. The file is small (about 0.5 MB) and
  otherwise valid.
  **Where:** `src/ChatShorts.cpp:260-273` (`ChatShorts::Build`, the retry loop around
  `Tree::AddMacro`), with `Tree::CheckName` (`src/MacroTree.cpp`), on the render thread.
- **Finding:** Chat Shorts allows the same title twice, so a later macro is renamed "Title (2)"
  and so on. Each try is a whole `AddMacro`, and `CheckName` lower-cases (a string copy) and
  compares every macro already at the top level. The k-th macro with one title tries k names,
  each against about k siblings, and after the 1,000th every macro tries all 999 numbers against
  1,000 or more siblings before it's left out (with a warning each). Measured on `8decb73`
  (clang -O2, calling `ChatShorts::Build` with N macros titled "X" pointing at one short line):
  N = 500: 0.6 s; 1,000: 4.6 s; 2,000: 18 s; 4,999 (the import's limit): 58 s.
  `Exchange`'s own `FreeName` (a `std::set`) and `Tree::FreeName` were not checked for the
  same pattern.
- **Proposed fix (not written):** keep the top level's taken names (lower-cased) in a set while
  `Build` runs, and per title the next number to try, so each macro costs a few set lookups.
  The names given stay the same ("Title (2)", "(3)", ..., left out after "(1000)"). A test
  in `tests/ChatShortsTests.cpp` with 4,999 same-titled macros. Behind no option: nothing
  visible changes.
- **Decision (2026-12-09):** fix it with the others, on the same fix branch (its own commit), as
  proposed: the same names as now, with a test.
- **Status:** Fixed: PR #178 (first build `90a959c`), commit `038942f`: a set of the top
  level's names and, per title, the next number that may be free (and the error for a title with
  all 1,000 numbers taken, found once). The names and warnings are the same as before on 3,000
  random imports (titles that clash, differ in case, are too long, empty or another's numbered
  name); 4,999 macros with one title now take milliseconds instead of 58 s. Test in
  `tests/ChatShortsTests.cpp`.
- **Release:** 2026.12.09.0548.


### SEC-045

- **Found:** 2026-12-09 16:45 UTC, by hand, from the owner's in-game report: an imported Blish
  HUD macro with ★ (U+2605) arrived without it, though Blish HUD sends it.
- **Severity:** High (game input). It needs a line with such a character: written by the user,
  imported or shared by someone else (an untrusted file), or a placeholder value (`{map}` in
  another language). No file has to be crafted: ordinary letters of Central and Eastern European
  languages do it.
  **Where:** `src/Sender.cpp` (`TypeUtf8`, the Type step), on the game's window thread.
- **Finding:** GW2's window isn't a Unicode window (`IsWindowUnicode` is false; class
  `ArenaNet_Gr_Window_Class`). A keyboard's characters reach it as code page bytes, converted by
  Windows. The sender posted each UTF-16 unit as a `WM_CHAR` through Nexus'
  `WndProc_SendToGameOnly`, which hands it to the game unconverted, and the game kept the low
  byte. In-game test on `66bb462` (Say, code page 1252): `1é2–3“4♥5★6日7` arrived as
  `1é234e56å7`: – (U+2013) and “ (U+201C) became control bytes 0x13 and 0x1C and were dropped,
  ♥ (U+2665) became `e`, ★ (U+2605) 0x05 (dropped) and 日 (U+65E5) `å`. So any character whose
  low byte is a control code or a command character is typed as one: `č` (U+010D) as 0x0D, Enter,
  which sends the line early; `ě` (U+011B) as 0x1B, Escape; `ĉ` (U+0109) as Tab; `į` (U+012F) as
  `/`, which can start a chat command that SEC-013's check never saw (it checks code points, not
  what's typed). In-game check B2 had passed with `日本` in its line: the wrong letters weren't
  noticed.
- **Fix:** the sender types the PC's code page bytes, as Windows does for a keyboard
  (`CodePage::ToBytes`: `WideCharToMultiByte` on the PC's code page, no "best fit" stand-ins,
  checked by a round trip, never a control byte or plain ASCII standing in for another
  character). A character the code page doesn't have can't be typed at all: `SendPlan::Build`
  refuses the line (the error names the characters, as "★ (U+2605)"), the editor marks it, and
  the sender refuses it too before typing anything. Tests in `tests/CodePageTests.cpp`.
  Pasting (what Blish HUD does) would send such characters, but the sender never uses the
  clipboard: a separate idea in `docs/todo.md`.
- **Decision (2026-12-09):** the owner approved the fix as proposed; pasting is for later.
- **Status:** Fixed: PR #185 (first build `1a03e90`), commits `139cf25` (the fix) and `092f3e3`
  (code review: a repeated character listed once without re-checking it). In-game checks B2
  (accents, – , “ ” and € arrive as written) and B6 (★ ♥ č refused and named, Advanced
  options off and on) passed on 2026-12-09. Not checked: other code pages
  and keyboard layouts (`docs/design.md`, "Typed as code page bytes").
- **Release:** 2026.12.13.2018.

### SEC-046

- **Found:** 2026-12-13 02:16 UTC, by the quick audit of PR #214 (`feature/replace-unsendable`;
  `run_audit.ps1 -Changed -Tests` found nothing; the diff review against
  `docs/security-review.md` found this), before the branch was merged.
- **Severity:** Low (never reached `main` or a release; the player clicks **Yes** and sees the
  new text in the editor before any send). The text can come from an untrusted file (an import,
  a shared macro, a link file).
  **Where:** `src/PasteRules.cpp` (`PasteRules::SpacesForRefused`), the editor's **Yes** on
  "Replace characters that can't be sent with a space?" (`src/Ui.cpp`, `ReplaceRefused`).
- **Finding:** the replacement turns each character that can't be sent into a space and trims
  the ends. A message like `▀/w Name hi` became `/w Name hi`: a "/" at the start (also when only
  spaces were left before it, which the game skips, SEC-013) starts a chat command, so the line
  would send a whisper (or another command, typed after the channel's own `/g2 `) that the
  original only had as text. The same kind of change as SEC-038 (Split into two lines).
- **Decision (2026-12-13):** fix it on the same branch, as SEC-038 was.
- **Status:** Fixed on `feature/replace-unsendable` before merging: when the result would start
  with "/" (after space-like characters, `PasteRules::StartsCommand`) and the original didn't,
  nothing is replaced and the library's status line says why ("Not replaced: the message would
  then start with "/", a chat command..."). A "/" the message already started with, or one
  further in, is fine. Tested in `tests/PasteRulesTests.cpp`. **PR #214**, commit `c03671b`.

### The 2026-12-15 outside remediation report (SEC-047 to SEC-068)

An outside system's "Consolidated Remediation Plan" (Markdown, no tool name or commit given;
22 findings: 0 critical, 2 high, 11 medium, 9 low) over `src/`, `tools/`, `.github/`, `.claude/`
and `tests/`. It was triaged by hand on 2026-12-15 against `main` at `3ffea07` (no code change
since release 2026.12.13.2018): the Claude Security plugin's triage only takes SARIF or its own
reports. Every claim was checked in the code, and the report's line numbers still match. Each of
its findings is one entry, in the report's order. "Report:" is the report's own severity. The
report itself is kept outside the repository.

The owner then gave the same report as SARIF (`REMEDIATION_PLAN.sarif`: SARIF 2.1.0 inside a
Markdown wrapper; tool "GW2_Chat_Messages Security & Quality Audit" 1.0.0, rules `GCM001` to
`GCM022`). Its 22 results are the Markdown's 22 findings in the same order (SEC-047 =
`GCM001` ... SEC-068 = `GCM022`), with the same severities and locations. Every sentence of its
rule texts is also in the Markdown, so it brings no new claim. Its sharper wording of `GCM013`
led to the `git.exe`/`Git` bypass added to SEC-059, tried against the hook. The rest of the
triage stands as first written.

### SEC-047

- **Found:** 2026-12-15 23:08 UTC, by the outside remediation report (its first High). Area A
  (`PieTheme`); not the input path.
- **Severity:** Low (report: High). **Where:** `src/PieTheme.cpp:19` (`PieTheme::Copy`).
- **Finding:** after the version check, `Copy` copies the whole `Payload` (396 bytes: 12 bytes
  of header and 96 colours) before it looks at `Count`. A sender whose buffer only holds its
  `Count` colours (for example 53, 224 bytes) is read past its end, which could crash the game
  if that runs into unmapped memory.
- **Why Low:** Pie UI's published contract is the fixed-size struct, so Pie UI itself always
  sends 396 bytes. Only another addon raising `EV_PIEUI_THEME` with a short buffer reaches it,
  and an addon already runs inside the game process. Still, reading less is free.
- **Proposed fix:** copy the 12-byte header first, check `Count` (1 to `kMaxColors`), then copy
  only `min(Count, aOurCount)` colours from offset 12. Test in `tests/PieThemeTests.cpp` with a
  buffer of exactly `12 + Count * 4` bytes.
- **Decision (2026-12-15, owner):** fix as proposed (Sonnet, Opus medium review after).
- **Status:** Fixed in PR #237, commit `9159046`, first build `b385a17` (main). Released in 2026.12.17.1920.

### SEC-048

- **Found:** 2026-12-15 23:08 UTC, by the outside remediation report (its second High). Area A
  (`MacroTree`, `LinkSync`) and D (`Ui`, `Storage::OpenFolder`); not the input path.
- **Severity:** Medium (report: High). **Where:** `src/MacroTree.cpp:419` (`ParseMacro`:
  `n.LinkFile = StringField(j, "link_file")`), `src/Ui.cpp` (`SyncOne`, `DrawLinkFile`'s
  **Open file**), `src/Storage.cpp:264` (`OpenFolder`).
- **Finding:** a typed link path goes through `LinkSync::CheckPath` (must end in `.txt`, no
  wildcard or quote characters), but a `link_file` loaded from `macros.json` or a restored
  backup is only cleaned of control characters. Every second while Advanced options are on,
  `SyncOne` reads and stats that path, loads its text into the macro, and writes it after an
  edit. **Open file** passes it to `ShellExecuteW(L"open")`, which runs a program if the path is
  one. A UNC path (`\\host\share\x.txt`) makes Windows contact that host every second, which
  can send the player's Windows credentials (NTLM) to it.
- **Reach:** imports never carry a link file (`Exchange::ClearLinkFiles`, and "A whole
  library" erases `link_file`), so only a `macros.json` or backup that someone else wrote and
  the player put in place by hand reaches it. That is "read/write outside the addon folder with
  someone else's file", but only through a manual file swap and with Advanced options on, so
  Medium rather than High.
- **Proposed fix:** check a loaded `link_file` with `LinkSync::CheckPath`, plus a new rule that
  refuses UNC and device paths (`\\`, `\\?\`, `\\.\`) for typed paths too. Keep a refused value in
  `macros.json` (no data lost), but never sync or open it, and show it as "needs attention" with
  the reason. **Open file** checks the path again and only opens a `.txt`. Tests in
  `tests/LinkSyncTests.cpp` and `tests/MacroTreeTests.cpp`. The saved format doesn't change.
- **Decision (2026-12-15, owner):** fix as proposed, and UNC paths are refused everywhere, typed
  paths too. Done on `feature/security-link-files`: `LinkSync::CheckPath` refuses a path that
  starts with any two of `\` and `/` after trimming (`\\host\...`, `//host/...`, `\\?\...`,
  `\\.\...`), with its own message, and a file name that is a Windows device's (CON, PRN, AUX,
  NUL, CONIN$, CONOUT$, COM0-9, LPT0-9, also with ¹ ² ³), whatever its extension: Windows 10
  opens the device for `COM1.txt` (found by the PR's code review), and a `:` anywhere but after
  a drive letter (a stream such as `calls.exe:x.txt`, or `con:.txt` hiding a device's name; a
  low-confidence note from the PR's quick audit, closed anyway). `Ui.cpp`'s `SyncOne` checks every link first: a refused one
  is never stat'ed, read or written, its agreed state is dropped, and it shows as "needs
  attention" with the reason (`s_LinkProblems`). The editor checks it too, so it hides **Open
  file**, **Open folder** and **Recreate the file** at once and leaves only **Unlink**. **Open
  file** (`OpenLinkFile`) checks the path again and the resolved file's extension (`.txt`)
  right before `ShellExecuteW`. The value stays in the macro and in `macros.json`. Tests:
  `tests/LinkSyncTests.cpp` (UNC, `//`, mixed slashes, `\\?\`, `\\.\`, a program, one leading
  slash still allowed) and `tests/MacroTreeTests.cpp` (`TestJsonKeepsRefusedLink`).
- **Status:** Fixed in PR #238, commits `4080613`, `01b2c86`, `bbca0f0`, build `624d3dd` (main). Released in 2026.12.17.1920.

### SEC-049

- **Found:** 2026-12-15 23:08 UTC, by the outside remediation report (Medium).
- **Finding (claimed):** `KeyFiles`' file-scope caches (`s_FirstRead`, the tables, the mtimes)
  aren't cleared in `Shutdown`, so a reload "in the same process" keeps stale tables.
- **Decision: Not a bug.** Nexus unloads an addon with `FreeLibrary` (hot reload is on for us:
  `AF_None`, not `AF_DisableHotloading`), so a reload maps a fresh copy of the DLL whose
  file-scope variables start from their initial values. `KeyFiles::Shutdown` stops its work.
  The same holds for every module's statics.

### SEC-050

- **Found:** 2026-12-15 23:08 UTC, by the outside remediation report (Medium). Area D (`Ui`).
- **Severity:** Info. **Where:** `src/Ui.cpp:8684` (`Ui::Shutdown` -> `SyncLinks(true)` ->
  `ImGui::GetTime()` at `Ui.cpp:4080`).
- **Finding:** (1) `Languages`, `PieUi`, `Hotkeys`, `GameCursor`, `MapNames` and `Ui` statics
  aren't reset on unload. **Not a bug**, for the reason in SEC-049. (2) `Ui::Shutdown` reaches
  `ImGui::GetTime()` outside a frame. That only reads `GImGui->Time`, and Nexus calls
  `AddonUnload` with its ImGui context alive. Released builds have done this with no report,
  but the time isn't needed on that call.
- **Proposed fix:** with `aNow`, `SyncLinks` skips the clock (it only sets the next round's
  time). This goes in SEC-048's PR, which changes `SyncLinks`' callers anyway.
- **Decision (2026-12-15, owner):** fix part (2) as proposed; part (1) is not a bug. Done on
  `feature/security-link-files`: `SyncLinks(true)` no longer reads the clock while
  `Ui::Shutdown` runs it (elsewhere it still schedules the next round a second later), and `MarkDirty`, which a linked file loaded during that
  last sync calls, skips the clock while `Ui::Shutdown` runs it (`s_Unloading`; the save follows
  at once in `Shutdown` anyway).
- **Status:** Fixed in PR #238, commits `481093c`, `428f6ad`, build `624d3dd` (main). Released in 2026.12.17.1920.

### SEC-051

- **Found:** 2026-12-15 23:08 UTC, by the outside remediation report (Medium).
- **Finding (claimed):** `aApi`, `g_Api`, keybind identifiers and format strings are used
  without null checks.
- **Decision: Not a bug.** Nexus always passes its API to `AddonLoad`, and `g_Api` is set
  before anything is registered (callbacks are deregistered before unload ends).
  `OnToggleKeybind`'s identifier is one Nexus got from our own registration. Every format
  string comes from `T()`/`TR()` (`Localization::Lookup` returns `""` for null, never null) or
  a literal.

### SEC-052

- **Found:** 2026-12-15 23:08 UTC, by the outside remediation report (Medium). Area D (`Ui`).
- **Severity:** Low (report: Medium). **Where:** `src/Ui.cpp` (lines 4621, 4649, the quick
  menu's `BeginMenu`/`MenuItem` with `n.Name`; 1956, the map chips; 5395, the import file list;
  5634/5642, `FolderPath` in the import target).
- **Finding:** macro and folder names (from imports too) aren't cleaned of `##`, so a name
  like `Hello##anything` shows as "Hello" where it's an ImGui label. That can hide what an
  imported macro is called.
- **Not the claimed ID collision:** every entry is inside `PushID(n.Id ...)`, so a `###` in a
  name can't reach another widget's ID. Map names already refuse `##` (`MapCatalog`,
  `SafeText`).
- **Proposed fix:** a display helper that breaks `##` (for example `#` + U+2060 or `# #`)
  for every label built from a name, so the saved names don't change. Or refuse `##` in
  `Tree::CleanName` like `SafeText` does, which changes names on load: the owner chooses.
- **Decision (2026-12-15, owner):** fix it only where names are drawn (`src/LabelText.*`:
  a space after the first `#` of every `##`, so `A##B` shows as `A# #B`); saved names never
  change. A space, not a zero-width character, because Nexus' fonts may lack that glyph.
- **Status:** Fixed in PR #237, commit `5d6ad3c`, first build `b385a17` (main). Released in 2026.12.17.1920.
- **Follow-up (2026-12-15, the Opus medium review of PR #237, after its merge):** two nits,
  fixed on `feature/label-nits`. With channel tags on, a quick-menu entry's tag holds whisper
  recipients, and only the name went through `LabelText`, so a recipient `Bob##x` still cut
  the tag off. Now the whole label (name, tag and "(advanced option)") does. And the quick
  menu's folders copied every name every frame; now only a name with `##` is copied
  (`NeedsFix` first, as at the other places).

### SEC-053

- **Found:** 2026-12-15 23:08 UTC, by the outside remediation report (Medium).
- **Decision: Not a bug.** `MakeExportText` reads `aNodes.front()`, but both callers
  (`ExportToFile`, `ExportToClipboard`) return first when `aNodes` is empty or its first entry is
  null.

### SEC-054

- **Found:** 2026-12-15 23:08 UTC, by the outside remediation report (Medium).
- **Decision: Not a bug.** `FillCommand` (local builds only) single-quotes a word holding
  `<addon>` (SEC-039's fix). No command in `docs/in-game-tests.md` or `docs/screenshots.md`
  puts `<addon>` inside double quotes. The `<cctype>` calls cast to `unsigned char`, and the
  addon's static CRT (`/MT`) keeps the "C" locale (nothing calls `setlocale`).

### SEC-055

- **Found:** 2026-12-15 23:08 UTC, by the outside remediation report (Medium).
- **Decision: Not a bug.** Every `SaveSetting` key is a literal. `s_Settings` is only ever an
  object: it starts as one, and `SettingsFile::Choose` refuses a file that isn't
  (`!j.is_object()`). `SaveSettings` refuses a non-object too.

### SEC-056

- **Found:** 2026-12-15 23:08 UTC, by the outside remediation report (Medium). Area D
  (`tools/`).
- **Severity:** Low (report: Medium). **Where:** `tools/compile_commands.ps1` (`Values`).
- **Finding:** `Values` skips every `ItemDefinitionGroup` whose condition doesn't mention
  "Release". The group that defines `CHATMSG_PERF_RECORDER;CHATMSG_CHAR_LAB` is conditioned on
  `GITHUB_ACTIONS`, so `compile_commands.json` never has them, locally or in CI. clang-tidy and
  clangd then audit `PerfRecorder`, `CharLab`, `CharLabRun` (with its guarded `SendInput`) and
  `CharLabUi` with their code compiled out. The tests' entries define `CHATMSG_UNIT_TESTS`, so
  the parts the tests build are audited there.
- **Why Low:** no published release has that code. It's a hole in the audit's coverage, not a
  bug in the addon.
- **Proposed fix:** always add the two defines to the analysis commands (they only change what
  clang reads, never the DLL), and say so in the script. Then run `run_audit.ps1 -Tests` and
  fix or accept what it finds.
- **Decision (2026-12-15, owner):** fix: always add the two defines to the analysis commands.
- **Status:** Fixed in PR #239, commit `9a06615`, merge `e63dd11` (a tool: not in the DLL). On `main` at release 2026.12.17.1920.

### SEC-057

- **Found:** 2026-12-15 23:08 UTC, by the outside remediation report (Medium). Area D
  (`tools/`).
- **Severity:** Low (report: Medium). **Where:** `tools/run_audit.ps1:33-35`.
- **Finding:** in `-Changed` mode the three `git` calls aren't checked. With a mistyped or
  unfetched `-Base`, `git diff` fails, the list is empty, and the script prints "No C++ files to
  audit." and exits 0, which reads as a clean quick audit.
- **The rest of the report's item is not a bug:** a `Set-Content` failure is printed in red;
  `run_tests.ps1` and `hold_hotkey.ps1` fail with a visible error; the workflows' `dumpbin`
  lookup throws under `pwsh` (the step fails, never passes); and `gh release view 2>$null`
  falling through to `gh release create` fails closed (`create` refuses an existing tag, and
  `$LASTEXITCODE` is checked).
- **Proposed fix:** check `$LASTEXITCODE` after each `git` call in `-Changed` mode and `exit 2`
  ("the audit couldn't run") on a failure.
- **Decision (2026-12-15, owner):** fix: check `$LASTEXITCODE` after each `git` call.
- **Also fixed (Opus review of the fix):** with exactly one name from the first `git diff`,
  `$names` was a string and `+=` glued the names into one (`src/A.cppsrc/B.cpp src/C.cpp`), so
  `Test-Path` dropped them and the script said "No C++ files" and exited 0. Each result is now
  wrapped in `@(...)`.
- **Status:** Fixed in PR #239, commits `ddc0772`, `e75a51a`, merge `e63dd11` (a tool: not in the DLL). On `main` at release 2026.12.17.1920.

### SEC-058

- **Found:** 2026-12-15 23:08 UTC, by the outside remediation report (Medium).
- **Decision: Not a bug.** These are developer scripts that read our own repository and
  recordings, and each edge case either fails visibly or can't happen with our files.
  `localization.ps1`'s parser misses block comments and rare escapes, but our sources don't use
  them in `T()` texts, and `run_tests.ps1` fails on stale language files. `virustotal_scan.ps1`
  throwing on an odd answer holds the release, which is fail-closed. `perf_report.ps1`'s `/ 0`
  is a double division in PowerShell (Infinity, no crash). For `update_screenshots.ps1` and
  `set_version.ps1`, their output is reviewed in the PR diff.

### SEC-059

- **Found:** 2026-12-15 23:08 UTC, by the outside remediation report (Medium). Area D
  (`.claude/hooks/`).
- **Severity:** Low (report: Medium). **Where:** `.claude/hooks/guard_testing_results.py`
  (`BROAD`, the commit check).
- **Finding:** the hook's checks miss three forms. Each was tried by feeding the command to the
  hook (2026-12-15).
  - **`git.exe` or `Git`:** `ADD_RE` and `COMMIT_RE` need `git` then a space, and the first
    check is case-sensitive (`'git' not in cmd`). So `git.exe add -A` and `Git add -A` pass, and
    so does a later `git.exe commit`: its staged-files check never runs.
  - **Quoted targets:** `BROAD` doesn't match `git add "."` or `git add "docs/"`. A plain
    `git commit` afterwards is still blocked, because it reads what's staged.
  - **An add and a commit in one command:** the hook runs before the command, so
    `git add "." && git commit -m x` in one call stages and commits the file before there's
    anything staged for it to see.

  `git add -A` and `git -c a=b add -A` are blocked. A hook error passing (exit 0) is on purpose
  (its docstring), so that part is not a bug.
- **Proposed fix:** add `docs/testing results.txt` to `.git/info/exclude` (local, never
  committed), so no `git add` short of `-f` stages it, whatever the spelling. In the hook: match
  `git` case-insensitively with an optional `.exe` (and a path in front), strip quotes before
  `BROAD`, and block an add and a commit chained in one command.
- **Decision (2026-12-15, owner):** fix the hook as proposed (case, `.exe`, path, quotes, add plus commit in one command). The `.git/info/exclude` line is local and waits for the owner.
- **Also fixed (Opus review of the fix):** `git stage` (an alias of `add`) is matched too, and
  quotes are dropped only in an add's arguments, so a commit message that mentions an add isn't
  blocked. Globs like `git add docs/*.txt` stay uncovered by the hook; the exclude line covers
  them.
- **Status:** Fixed in PR #239, commits `04ffd42`, `3647f94`, merge `e63dd11` (the hook: not in the DLL). On `main` at release 2026.12.17.1920.

### SEC-060

- **Found:** 2026-12-15 23:08 UTC, by the outside remediation report (Low).
- **Decision: Not a bug.** Every `<cctype>` call in `src/` casts to `unsigned char` (the
  `towlower` in `LinkSync.cpp` only for `c < 0x80`), and the addon's static CRT keeps the "C"
  locale (no `setlocale` anywhere).

### SEC-061

- **Found:** 2026-12-15 23:08 UTC, by the outside remediation report (Low).
- **Decision: Not a bug.** `Http::Widen` only converts addresses and the user agent built into
  the addon. The second call writes at most `len` units into a buffer of `len`, and a failed
  first call gives `len == 0`, an empty string.

### SEC-062

- **Found:** 2026-12-15 23:08 UTC, by the outside remediation report (Low). Area D
  (`Storage`).
- **Severity:** Info. **Where:** `src/Storage.cpp:264-275` (`OpenFolder`, `OpenWebPage`).
- **Finding:** `ShellExecuteW`'s result is ignored, so a failed **Open file**, **Open folder**
  or Help link does nothing, with no message.
- **Proposed fix:** return whether it worked (`> 32`) and show the failure through `ShowError`.
  This goes in SEC-048's PR, which changes **Open file**.
- **Decision (2026-12-15, owner):** fix as proposed. Done on `feature/security-link-files`:
  `Storage::OpenFolder` and `OpenWebPage` return `bool` (`ShellExecuteW`'s result `> 32`; an
  empty path or a refused address is false), and every caller in `Ui.cpp` goes through
  `OpenFolderOrError` / `OpenWebPageOrError` (or `OpenLinkFile`), which show a failure in the
  error window with the clicked label and the path, or the address to copy.
- **Status:** Fixed in PR #238, commit `ebabcf0`, build `624d3dd` (main). Released in 2026.12.17.1920.

### SEC-063

- **Found:** 2026-12-15 23:08 UTC, by the outside remediation report (Low).
- **Decision: Not a bug.** The reads named (`Storage.cpp` backups and addon files,
  `KeyFiles.cpp`) read into a buffer of the checked size with `in.read`, so a file that grows
  after the check is still capped. A link or reparse point in the player's own folders needs
  local access that already owns those files.

### SEC-064

- **Found:** 2026-12-15 23:08 UTC, by the outside remediation report (Low).
- **Decision: Not a bug.** If `maps.json` can't be opened, the text is empty, the parse fails
  (`is_discarded`), and the cache is fetched again from the API, as designed. A key-file
  attribute over 1024 bytes is dropped on purpose (the caps in `GameBinds.h`): no real binding
  is that long, and the file is never written.

### SEC-065

- **Found:** 2026-12-15 23:08 UTC, by the outside remediation report (Low).
- **Decision: Not a bug.** The `.vcxproj` calls `build_stamp.ps1` with `-OutFile
  "$(IntDir)gen\..."` from the project folder, where PowerShell's location and the process's
  folder are the same. `run_tests.ps1`'s `cmd /c` line quotes its paths and runs under the
  repository path with `~` and a space, as every run shows.

### SEC-066

- **Found:** 2026-12-15 23:08 UTC, by the outside remediation report (Low).
- **Decision: Not a bug.** `draw_chat_icon.ps1` and `draw_gear_icon.ps1` are run by hand to
  redraw the icons. Their GDI+ objects are freed when the short-lived PowerShell process ends,
  and a missing `-OutDir` makes the save fail visibly.

### SEC-067

- **Found:** 2026-12-15 23:08 UTC, by the outside remediation report (Low).
- **Severity:** Info. **Where:** `tests/TestCheck.h`.
- **Decision: Accepted.** The report itself notes every `CHECK` runs on the main thread (the
  threaded tests hand their results back first). Making the counters atomic would only matter
  for a future test that checks from a worker thread, and its review would catch that.

### SEC-068

- **Found:** 2026-12-15 23:08 UTC, by the outside remediation report (Low).
- **Severity:** Info. **Where:** `tests/ExchangeTests.cpp`, `ChatShortsTests.cpp`,
  `ChecklistTests.cpp`, `LocalizationTests.cpp`, `LiteDbTests.cpp`, `FormatTests.cpp`,
  `CharLabTests.cpp`.
- **Decision: Accepted.** Test hygiene, with no effect on the addon: `run_tests.ps1` runs
  `UnitTests.exe` from the repository root (`Push-Location $root`), a missing fixture fails its
  checks visibly, and the fixed temp folders only collide if two test runs overlap.

### SEC-069

- **Found:** 2026-12-15 UTC, by `tools\run_audit.ps1 -Tests` after SEC-056's fix (the recorder
  and the character lab are now compiled into the analysis). Found in the Opus review of PR #239.
- **Severity:** Info. **Where:** see each bullet.
- `src/CharLabRun.cpp` `~Restore` (`bugprone-exception-escape`): **Fixed.** The destructor
  called `Run()`, which assigns `std::string`s, so an out-of-memory throw would end the game.
  It now catches everything.
- `src/Checklist.cpp:410` (`bugprone-branch-clone`): **Fixed.** Two identical arms merged;
  behaviour unchanged.
- `src/CharLabRun.cpp:130` (`clang-analyzer-deadcode.DeadStores`): **Accepted**, false
  positive. `emptied` is read by `SeqAfter`'s destructor through its reference. `NOLINT` with
  the reason.
- `src/CharLabRun.cpp:364` (`bugprone-empty-catch`): **Accepted**, on purpose. The key-ups are
  already sent; only the log words may throw. `NOLINT` with the reason.
- `src/PerfRecorder.cpp:106` and `:174` (`bugprone-exception-escape`, lambdas): **Accepted**,
  false positives. `Storage::Post` jobs run inside `WorkQueue`'s catch. `NOLINT` with the
  reason.
- `src/Checklist.cpp:407` and `:503` (`cert-err34-c`, `std::atoi`): **Fixed.** Only CI's clang-tidy
  reports them (the local one doesn't); the numbers come from the checklist docs (digits only).
  Now `std::strtol`, same result.
- **Status:** the four fixes are in PR #239, commits `4cd33c3`, `5c720c8`, `84b083b`, build `e63dd11` (local-only code: not in a published DLL); the four false positives are Accepted with a `NOLINT` and its reason. On `main` at release 2026.12.17.1920.

### SEC-070

- **Found:** 2026-12-16 02:41 UTC, by the quick audit of `feature/pin-favourites` (PR #243): `run_audit.ps1
  -Changed -Tests` (clang-tidy). The audit's `/security-review` part (the new `"pinned"` list read
  from `macros.json`, backups and import files; the quick menu's right-click menu; the settings
  list) found nothing.
- **Severity:** Info (never reached `main`; `i < count <= 10`, so nothing could overflow).
  **Where:** `src/Ui.cpp`, `DrawPinnedSettings`, the down arrow's `s_PinnedRows[static_cast<size_t>(i + 1)]`.
- **Finding:** `bugprone-misplaced-widening-cast`: the `+ 1` is done in `int` before the cast.
- **Decision:** fix it on the same branch.
- **Status:** Fixed in PR #243 before merging: `static_cast<size_t>(i) + 1`, same result. Commit
  `35c9ef1`, first build `e764645` (`main`, 2026-12-16). Released in 2026.12.17.1920.

### SEC-071

- **Found:** 2026-12-16 14:50 UTC, by the quick audit of `feature/quick-menu-window` (PR #245):
  its `/security-review` part (a sub-task over the diff, with `docs/security-review.md`), checked
  by hand against ImGui 1.80's source. The same audit's code review (medium) had found the unseen
  frames taking clicks on the window itself; this showed the list child still took them.
- **Severity:** Medium (a macro sent that the player didn't choose, with real input; it never
  reached `main`). **Where:** `src/Ui.cpp`: `DrawMenuMacro` (the quick menu window's rows are
  `MenuItem`s) and `BeginMenuList` (the scrolling list, a child window).
- **Finding:** a `MenuItem` fires on a left-button **release** over it (`SelectOnRelease`), wherever
  the press began. The old pop-up closed on a press outside it, so it never saw such a release; the
  new window stays open over the game (keep-open on, the default). So a left-drag on the game
  (turning the camera) that ended over a row sent that macro. Also, `ImGuiWindowFlags_NoInputs` on
  the window during its 3 unseen opening frames isn't passed on to the list's child window
  (`BeginChildEx` only passes `NoMove`), so a release over the unseen list could send a row the
  player hadn't seen (most likely with **Keep it here** ticked, where the window opens at a fixed
  spot whatever the pointer does).
- **Decision:** fix it on the same branch.
- **Status:** Fixed in PR #245 before merging, commit `8de2c83`, first build `aabafad` (`main`,
  2026-12-16). Released in 2026.12.17.1920. In the window, a row (and **Open macro library**)
  acts only when the left press also started on it (`PressStartedOnItem`: the item's rectangle
  holds `io.MouseClickedPos[0]`); the Quick Access menu is unchanged. The list's child gets
  `NoInputs` while the window is unseen. In-game check AM9 covers the drag.

### SEC-072

- **Found:** 2026-12-16 21:20 UTC (approx.), by the quick audit of `feature/chains-library`
  (PR #252, chained macros part 1): `run_audit.ps1 -Changed -Tests` (clang-analyzer). The audit's
  `/security-review` part (the new `"chains"` section read from `macros.json`, backups and import
  files: item cap, depth, the trash and link files left out of imports, hotkeys removed from a
  chain's macros) found nothing.
- **Severity:** Info (test code only; not in the DLL). **Where:** `tests/ChainTests.cpp`,
  `TestTrash`.
- **Finding:** `CHECK(l.t.Find(aId) && l.t.Find(aId)->Parent == ...)` calls `Find` twice; the
  analyzer can't tell the second call returns the same non-null pointer.
- **Decision:** fix it on the same branch.
- **Status:** Fixed in PR #252 before merging: the result is kept in one pointer and checked
  once. Commit `e71ecc7`, first build `6ead0c9` (`main`, 2026-12-16; a test: not in the DLL). On `main` at release 2026.12.17.1920.

### SEC-073

- **Found:** 2026-12-16 21:20 UTC (approx.), by the same quick audit as SEC-072
  (clang-analyzer `optin.performance.Padding`).
- **Severity:** Info (memory only: every folder and macro is a `Node`, so a few bytes each).
  **Where:** `src/MacroTree.h`, `struct Node`.
- **Finding:** the new `bool Chain` sat after `Extra` on its own, adding a padding hole (32
  padding bytes in all).
- **Decision:** fix it on the same branch, without reordering the other fields (their order
  follows the folder/macro grouping the comments describe).
- **Status:** Fixed in PR #252 before merging: `Chain` moved next to `RandomLine`, into the
  padding that bool already had. Commit `e71ecc7`, first build `6ead0c9`
  (`main`, 2026-12-16). Released in 2026.12.17.1920.

### SEC-074

- **Found:** 2026-12-17 02:25 UTC, by CI's clang audit (`run_audit.ps1 -Tests`) on PR #255
  (chained macros part 2: sending), and by the PR's quick audit (`run_audit.ps1 -Changed
  -Tests`). The audit's `/security-review` part (the new `"chain_positions"` setting read from
  `settings.json`: ids and steps checked and capped; every chain button and quick menu row needs
  the press to start on it, SEC-071; every send through `SendMacro`) found nothing.
- **Severity:** Info (style: both branches set the same flag). **Where:** `src/ButtonPicker.cpp`,
  `AddChainRows`.
- **Finding:** `if (chain) any = true; else if (AddChainRows(...)) any = true; else ...` repeats
  the same body in two branches.
- **Decision:** fix it on the same branch.
- **Status:** Fixed in PR #255 before merging: the two conditions joined with `||` (the same
  behaviour). Commit `90b2bdb`, first build `e9d26b9` (`main`, 2026-12-17). Released in 2026.12.17.1920.

### SEC-075

- **Found:** 2026-12-23 00:45 UTC, by `/security-review` with this project's rules, in PR #290's quick audit
  (clearing the clipboard, todo 1g). By reading the code.
- **Severity:** Medium (the player's copied text is lost; only with the opt-in setting on). **Where:** `src/PasteRules.cpp`, `Clearable`.
- **Finding:** only the three plain text formats and rich text counted as text. HTML without plain text beside it,
  next to any format `Check` doesn't know (Chromium adds its own), came out as "something that isn't
  text" and was cleared. So did CSV, `text/...` names and a format whose name couldn't be read.
- **Decision:** fix it on the same branch (2026-12-23).
- **Status:** Fixed in PR #290 before merging, commit `6f8f841`, first `main` build `3699f94`, released in 2026.12.24.1435. All of these count as text now and are refused; HTML
  beside a picture or a file (a browser's Copy image) can still be cleared. Tests in
  `tests/PasteRulesTests.cpp`, `TestClearing`.

### SEC-076

- **Found:** 2026-12-23 00:45 UTC, by `/security-review` with this project's rules, in PR #290's quick audit
  (clearing the clipboard, todo 1g). By reading the code.
- **Severity:** Low (needs another program that registered the name first with another casing). **Where:** `src/PasteRules.cpp`, `Clearable`.
- **Finding:** Windows' registered format names ignore case, and a program gets the casing first registered. An
  exact compare could miss "rich text format".
- **Decision:** fix it on the same branch (2026-12-23).
- **Status:** Fixed in PR #290 before merging, commit `6f8f841`, first `main` build `3699f94`, released in 2026.12.24.1435. `Clearable` compares without case; `Check` is unchanged: a name
  it misses is refused, which loses nothing.

### SEC-077

- **Found:** 2026-12-23 00:45 UTC, by `/security-review` with this project's rules, in PR #290's quick audit
  (clearing the clipboard, todo 1g). By reading the code.
- **Severity:** Low (a moment during an unload; only with the setting on). **Where:** `src/Sender.cpp`, `PasteText`.
- **Finding:** the wait for keys to be let go tests its condition before the stop flag, so with no key held the
  clear still ran after `Shutdown` had set it.
- **Decision:** fix it on the same branch (2026-12-23).
- **Status:** Fixed in PR #290 before merging, commit `6f8f841`, first `main` build `3699f94`, released in 2026.12.24.1435. The stop flag is checked right before the clear.

### SEC-078

- **Found:** 2026-12-23 00:45 UTC, by `/security-review` with this project's rules, in PR #290's quick audit
  (clearing the clipboard, todo 1g). By reading the code.
- **Severity:** Info (the Nexus log has a line for each). **Where:** `src/Sender.cpp`, `s_Cleared`.
- **Finding:** a picture cleared by line 1 and a file copied during the pause and cleared by line 2: the send
  log says only "a file".
- **Decision:** accept it (owner, 2026-12-23): it takes a new copy in the middle of a macro, with the opt-in setting on, and only the
  send log's wording is incomplete.
- **Status:** Accepted.

### SEC-079

- **Found:** 2026-12-23 00:45 UTC, by `/security-review` with this project's rules, in PR #290's quick audit
  (clearing the clipboard, todo 1g). By reading the code.
- **Severity:** Low (needs a copy within the milliseconds before the paste, or before the put-back). **Where:** `src/Clipboard.cpp`, `Write` and `PutBack`.
- **Finding:** both open the clipboard (up to 200 ms of tries) and empty it without comparing the sequence number
  with the one that was read. What another program put there in between is lost, and the older text
  is put back.
- **Decision:** fix it (owner, 2026-12-23).
- **Status:** Fixed in PR #304, commit `f24a258`, first `main` build `f69eb3d`, released in 2026.12.24.1435. `Write` and `PutBack` take the number of what the caller knows is on the
  clipboard and compare it once it's open, as `Clear` does. Something newer is left alone: before the paste
  the line isn't sent, before the put-back the newer copy stays. Tests in `tests/ClipboardTests.cpp` (a
  clipboard of their own, never the user's).

### SEC-080

- **Found:** 2026-12-23 00:45 UTC, by `/security-review` with this project's rules, in PR #290's quick audit
  (clearing the clipboard, todo 1g). By reading the code.
- **Severity:** Low, raised from Info on 2026-12-23 (microseconds, but that program's text would be sent to chat). **Where:** `src/Clipboard.cpp`, `Write`.
- **Finding:** the number that marks our own text is read after `CloseClipboard`. A program writing right then
  would have its contents taken for ours, and pasted.
- **Decision:** fix it (owner, 2026-12-23). The number can't be read before the clipboard is closed: closing
  moves it (measured: 2 before, 5 after).
- **Status:** Fixed in PR #304, commit `b18225b`, first `main` build `f69eb3d`, released in 2026.12.24.1435. `Clipboard::Owner::Holds` also checks that our window owns the clipboard: before
  the press, after the paste and before the put-back. Tests in `tests/ClipboardTests.cpp`.

### SEC-081

- **Found:** 2026-12-23 00:45 UTC, by `/security-review` with this project's rules, in PR #290's quick audit
  (clearing the clipboard, todo 1g). By reading the code.
- **Severity:** Low (HTML without plain text is rare). **Where:** `src/PasteRules.cpp`, `Check`.
- **Finding:** "HTML Format" and "DataObject" count as describing the text beside them. With no text beside them
  the clipboard counts as empty, and is emptied by the paste.
- **Decision:** fix it for HTML (owner, 2026-12-23). "DataObject" alone still counts as empty: it's only a marker, and a
  program's real formats are listed beside it.
- **Status:** Fixed in PR #304, commit `48f5944`, first `main` build `f69eb3d`, released in 2026.12.24.1435. HTML without plain text is refused like anything else that can't be put back, and
  the "clear it for me" setting doesn't clear it. Tests in `tests/PasteRulesTests.cpp`.

### SEC-082

- **Found:** 2026-12-23 00:45 UTC, by `/security-review` with this project's rules, in PR #290's quick audit
  (clearing the clipboard, todo 1g). By reading the code.
- **Severity:** Low, raised from Info on 2026-12-23 (nothing is sent, but the player's copied text is lost). **Where:** `src/Sender.cpp`, `PasteText`.
- **Finding:** the same order of checks as SEC-077, at the press.
- **Decision:** fix it (owner, 2026-12-23). `AddonUnload` stops our drawing before the sender, so after a press the wait for
  one more drawn frame can't succeed: the unload would take 1.5 s longer and leave our line on the clipboard (by reading the code). An unload
  during the few frames Ctrl is held still ends that way: putting the text back sooner could
  paste it into chat.
- **Status:** Fixed in PR #304, commit `fb6f71b`, first `main` build `f69eb3d`, released in 2026.12.24.1435. The stop flag is checked right before the press; the text then goes back at once.
  The code review's fix (the commit after it) sets the flag first thing in `AddonUnload` (`Sender::Stop`), before the
  drawing stops: `Shutdown` set it only several steps later.

### SEC-083

- **Found:** 2026-12-23 00:45 UTC, by `/security-review` with this project's rules, in PR #290's quick audit
  (clearing the clipboard, todo 1g). By reading the code.
- **Severity:** Info (a log entry, not security). **Where:** `src/Ui.cpp`, `SendMacro`.
- **Finding:** `SendMacro` takes in an ended send first, but one ending right after that, before `Sender::Start`,
  has its status overwritten. The "Clipboard cleared" note would be lost with it.
- **Decision:** fix it (owner, 2026-12-23), more simply than proposed. Every other way to send already refuses while
  busy, so only a hotkey or an on-screen button could meet it, in the instant between two calls. A failed send's error
  window would have been lost as well.
- **Status:** Fixed in PR #304, commit `daa37e1`, first `main` build `f69eb3d`, released in 2026.12.24.1435. `SendMacro` reads whether the sender is busy before it takes in the last
  result, so a send that ends in between still counts as busy.

### SEC-084

- **Found:** 2026-12-24 17:38 UTC, by CI's clang audit (clang-tidy `clang-analyzer-core.NullDereference`) on PR #331,
  commit `2b8b887` (the library side of scheduled macros).
- **Severity:** Info (test code only, never in the DLL). **Where:** `tests/ScheduledTests.cpp`, `TestCopies`.
- **Finding:** `CHECK` counts a failure and goes on, so the next line would read the copy through a null pointer if
  `CopyToScheduled` ever failed: the test run would crash instead of saying what failed.
- **Decision:** fix it, as SEC-006.
- **Status:** Fixed in PR #331, commit `51227f2`, first `main` build `063a4a8`, released in 2026.12.26.0130: the test stops there without a copy. The rest of that audit (136 files,
  `src/` included) and the security review of the PR's changes with [security-review.md](security-review.md) found nothing.

### SEC-085

- **Found:** 2026-12-24 19:10 UTC, by the clang audit on the owner's PC (clang-tidy `bugprone-misplaced-widening-cast`),
  commit `81d0df7` (the boxes of scheduled macros), before PR #333 was opened.
- **Severity:** Info (test code only, never in the DLL). **Where:** `tests/ScheduleBoxesTests.cpp`, two made-up time zones.
- **Finding:** the number is worked out as an `int` and widened after, which would lose digits if it were too big. These
  are a few hours in seconds, so nothing was lost.
- **Decision:** fix it, to keep the audit clean.
- **Status:** Fixed in PR #333, commit `535fb93`, first `main` build `929090f`, released in 2026.12.26.0130. The rest of that audit (138 files, `src/` included)
  and the quick audit of the PR's changes (`/security-review` with [security-review.md](security-review.md), 2026-12-24
  19:28 UTC, commit `c0b6720`) found nothing.

### SEC-086

- **Found:** 2026-12-25 00:12 UTC, by CI's clang audit (clang-tidy `cppcoreguidelines-pro-type-member-init`) on PR #334,
  commit `035a94c` (the `Ui.cpp` cleanup, pass 1). The newer clang-tidy on the owner's PC (LLVM 23.1.6) didn't report it.
- **Severity:** Info. **Where:** `src/Ui.cpp`, `SectionNode` (what the Chains and the Scheduled node look like).
- **Finding:** six of its fields had no default value, so one made without values would hold leftover memory. Both places that
  make one set every field, so nothing was ever read unset.
- **Decision:** fix it, to keep the audit clean.
- **Status:** Fixed in PR #334, commit `381cdc7`, first `main` build `baa8378`, released in 2026.12.26.0130. The rest of that audit (138 files, `src/` included) and the quick audit of the
  PR's changes (`/security-review` with [security-review.md](security-review.md), 2026-12-24, commit `035a94c`) found nothing.

### SEC-087

- **Found:** 2026-12-28 20:58 UTC, by reading the code in area A's scan session (the project's notes asked to look at this
  place), `cc37d73`..`9ea52a3`. The scan's researchers didn't report it. Not reproduced, and how long the wait can be wasn't measured.
- **Severity:** Info (a delay, no security risk). **Where:** `src/SoundPlayer.cpp`, `Shutdown` (`ReadFolder`, `LoadOwn` and the file's reads).
- **Finding:** `Shutdown` joins the sound thread, and nothing ends a Windows call that thread is waiting in
  (`FindFirstFileExW`, `FindNextFileW`, `CreateFileW`, `ReadFile`). With the game, or the `sounds` folder, on a network
  drive that stops answering, unloading or updating the addon waits until Windows gives up, and the game can look frozen. An
  import, a pack, a setting or a downloaded sound file can't cause it. Changes to the library are saved before the wait.
- **Decision:** accept it for this release and fix it in the next update (owner, 2026-12-28). The fix is on the todo
  list: stop the waiting call (`CancelSynchronousIo`), and look at the stop flag while the folder is listed. It needs a test
  with a drive that really stops answering, and a scan of the change.
- **Reproduced (2026-12-28, Windows 11, outside the game):** a server that can't be reached keeps `FindFirstFileExW` and `CreateFileW`
  waiting for 21 seconds. A connection that worked and then died does so for about 61 seconds, and `CreateFileW`, `CloseHandle` and `FindClose` weren't
  over after 65. `CancelSynchronousIo` ends only the first kind; on the second it hung itself for 61 seconds, and 60 cancelling threads ended
  nothing. It also hung in 93 of 3,305 rounds where it came between two file calls. So the planned fix would have left the worse half,
  with a new way to hang (`docs/design.md`, "A sounds folder on a network drive").
- **New decision (owner, 2026-12-28):** don't use a `sounds` folder on a network drive. `SoundPlayer::OnNetwork` finds that out without asking the
  network, also through links; Windows' default sound goes through it too. The stop flag is looked at between the folder's entries and files.
- **Not proven:** a real NAS that dies while it's in use; and a USB drive that's slow to answer can still hold up the unload for the call it's in. If the
  whole game is on a drive that died, saving the macros can wait the same way: not part of this finding.
- **Status:** Fixed in PR #423, commit `c3aaf10`, first `main` build `c89febd`. In the DLL of release 2026.12.28.2303, accepted for it; released in 2026.12.31.0551. The change is in area A
  (`Sound`, `SoundPlayer`), so that area needs a changes-only scan from `9ea52a3` before the next release.

### SEC-088

- **Found:** 2026-12-28 21:39 UTC, by claude-security (area D, changes-only `cc37d73`..`9ea52a3`, effort medium; confirmed 2 of 2,
  confidence low). In the code since PR #378, commit `a411196`.
- **Severity:** Low (local tool only, never in the DLL, CI or a release). **Where:** `tools/doc_pictures/main.cpp`, `MakeGameFolder` and `DeleteGameFolder`.
- **Finding:** for a picture that shows a path, the tool makes `C:\Users\Public\Games\Guild Wars 2`, writes the addon's
  folder in it and deletes it at the end, by path and without looking for a link. Someone signed in to another account on the same
  PC could swap one of these folders for a link while the tool runs, so that it writes or deletes files elsewhere with the
  rights of whoever runs it.
- **Decision:** accept it (owner, 2026-12-28 22:59 UTC). It needs a second person signed in to the PC while the tool is run by
  hand. If it's ever fixed: make both folders with access for the own account only, and stop if `Games` is already there.
- **Status:** Accepted.

### SEC-089

- **Found:** 2026-12-29 03:30 UTC (approx.), by the code review and the quick audit (`/security-review` with
  [security-review.md](security-review.md)) of `feature/schedule-chains-core`, `c89febd`..`9feb037`, before its pull request.
- **Severity:** Low. **Where:** `src/PackLibrary.cpp`, `HasPackShape`; `src/Exchange.cpp`, `BuildPlan` and `Apply`, as used by `Ui.cpp`'s Import window.
- **Finding:** with format 4 known, a pack with a `"schedule_chains"` part passed the check of its shape, which looked at three parts
  only, and any import added its schedule chains. The preview didn't list them, only the totals counted them, and no window shows them before
  the feature's second pull request. Their text could then go along in the player's own exports. Nothing would have been sent.
- **Decision:** fix before the merge. A pack with anything in Schedule Chains is refused. Every import leaves schedule chains out and says so
  (`Exchange::LeaveOutScheduleChains`) until the pull request that shows them in the preview takes that out again.
- **Status:** Fixed in commit `c10ee3c`, before the merge. Never in `main` or a release.
- **2026-12-29:** the Import window's preview lists schedule chains now, with their start time, sound, timers and lines, so
  `LeaveOutScheduleChains` is gone, as decided. Packs with schedule chains are still refused (`HasPackShape`).

### SEC-090

- **Found:** 2026-12-29 04:35 UTC (approx.), by the independent review of the same branch. Read in the code, not reproduced.
- **Severity:** Low (a freeze or crash; needs a made-up `macros.json` or backup, and the player's own click). **Where:** `src/MacroTree.cpp`,
  `readTrash` in `Tree::FromJson`, and `Tree::Restore` with `RecreateFolders`.
- **Finding:** the list of folders a deleted item came from (`"from_ids"`) has no limit, and the check of the depth on a restore is only made for
  folders. Restoring a macro with thousands of them makes that many folders inside each other. Past level 64 the next load leaves them out,
  the macro with them, and far more could crash the game. An import can't bring it: it leaves the trash bin out.
- **Decision:** fix it now (owner, 2026-12-28), in PR #427. A list of more than 64 folders (as deep as a file's folders are read) is left out with a
  warning, and the item stays in the bin. Putting folders back so that more than 6 would be nested is refused for macros too; the top level still
  takes them. Tested by `tests/TrashTests.cpp` (`TestLongPath`).
- **Status:** Fixed in PR #427, commit `492e315`, first `main` build `fa654f5`. Releases up to 2026.12.28.2303 have it; the fix was released in 2026.12.31.0551.

### SEC-091

- **Found:** 2026-12-31 04:17 UTC, by the session that ran area A's scan (`9ea52a3`..`1d6beb7`), reading the changed code itself; the scan's
  researchers didn't report it. Reproduced by a unit test before the fix. In the code since PR #432, commit `4fa7d91`; in no release.
- **Severity:** Info (privacy; only with a line made by a newer version of the addon, or in a hand-edited or imported file). **Where:** `src/Exchange.cpp`,
  `AddFacts` (used by `FactsFor`); what's written comes from `NodeJson` in `src/MacroTree.cpp`.
- **Finding:** a line whose channel this version doesn't know keeps its recipient, and `LibraryCode` and `LibraryFileText` write it into the
  shared pack. `AddFacts` counts names only on lines with the channel Whisper, so the share window doesn't warn about this one.
  The library's check refuses such a line, but only after the player has put the pack on a public form.
  [security-review.md](security-review.md) says what the window counts must agree with what's written.
- **Proposed fix:** in `AddFacts`, count the name also when the channel is unknown: `(l.Channel == EChannel::Whisper || !l.UnknownChannel.empty()) &&
  HasWrittenName(l.WhisperTo)`, with a test in `tests/ShareCodeTests.cpp`. An empty recipient isn't a name, so nothing else changes.
- **Decision:** fix it before the release (owner, 2026-12-31), as proposed. Tested by `TestShareFacts` in `tests/ShareCodeTests.cpp`.
- **Status:** Fixed in PR #451, commit `911cc63`, first `main` build `7ab941f`. In no release before it; released in 2026.12.31.0551.

### SEC-092

- **Found:** 2026-12-31 20:36 UTC (approx.), by the `/security-review` of the button boxes' first part (a subagent reading the code). Reproduced the
  same day in `DocPictures.exe` with the real DLL: three of the four step lists tried on the new text boxes crashed it.
- **Severity:** High (writes outside a text buffer and can crash the game with normal typing; no made-up file needed). **Where:** `src/Ui.cpp`: the letters
  box in **Change look...**, the name in **Rename...** and in **New** > **Button box...**, and, by reading, the two sliders in **Look...** (Ctrl+click
  makes a text box of a slider).
- **Finding:** ImGui 1.80 keeps the undo steps of the last text box used, by its id, and never checks them against its text. When the text is changed from
  outside (**Default look**, a pop-up opened again, `LettersCallback` cutting it to three characters), Ctrl+Z runs an old step at a place the shorter
  text doesn't have. Its only check is an `IM_ASSERT`, which a Release build leaves out. Example: type `abc`, Backspace, **Default look**, click the box, Ctrl+Z.
- **Decision:** fixed on the branch, before the merge. The letters box has no undo (`ImGuiInputTextFlags_NoUndoRedo`), the sliders take no typing
  (`ImGuiSliderFlags_NoInput`), and `ForgetOldUndo` drops ImGui's memory of a name box when its text isn't the one remembered. The same step lists
  pass with the fix. In-game check BA6 tries it.
- **Status:** Fixed before the merge. Never in `main` or a release.

### SEC-093

- **Found:** with [SEC-092](#sec-092), which has the cause. Reproduced the same day in the search box of the on-screen button picker (**Add...** on a button box, and
  **New** > **Button**): type a few letters, Backspace, **Close**, open it again, click the box, Ctrl+Z. It crashed `DocPictures.exe`.
- **Severity:** High (as SEC-092). **Where:** `src/Ui.cpp`, every text box whose text the addon can clear or replace while it isn't used: those drawn by
  `InputString` and `InputStringMultiline`, `##name`, `##search`, `##menusearch`, `##mapsearch` and `##note`, and the number boxes (`InputInt`), whose text is
  the number. Only the picker's box was tried. A line's message box already drops its old undo steps.
- **Proposed fix:** call `ForgetOldUndo` before each of them (inside `InputString` for most), and give the number boxes no undo or the same check.
- **Decision:** fixed as proposed: every such text box calls `ForgetOldUndo`, and the number boxes go through `InputNumber`, which does too. The search boxes (not the map search), the
  name pop-up and a number box were tried before and after with the real DLL. In-game check AK6 tries it.
- **Status:** Fixed in PR #465. In releases up to 2026.12.31.0551; the fix was released in 2027.01.01.0000.

### SEC-094

- **Found:** 2026-12-31 22:30 UTC (approx.), by the `/code-review` (first case) and the `/security-review` (the others, a subagent reading the code) of SEC-093's
  fix.
- **Severity:** High (writes outside a buffer and can crash the game; it only takes pasting, Ctrl+Z and Ctrl+Y). **Where:** `src/Ui.cpp`, every text and
  number box; the cause is in ImGui 1.80 (`imstb_textedit.h`), which isn't edited.
- **Finding:** the steps go wrong while the box is in use, so comparing its text (SEC-093's fix) doesn't see it:
  - A paste over a selection that's too long for a box of a fixed size deletes the selection, but loses the step for it.
  - Undoing pastes of about 1000 characters in all keeps a redo step without its text, or with an old place and length. Example, in a macro's message box:
    paste 600 characters twice, Ctrl+Z twice, Ctrl+Y. It crashed `DocPictures.exe` with the real DLL (0xC0000374, a damaged heap).
- **Decision:** fixed. `DropBrokenUndo` checks all steps before each text box is drawn (each must fit the text, and its characters must be where the store
  has them) and clears them when one doesn't. Checked with ImGui itself under AddressSanitizer: the four cases, and 400,000 random actions with no
  memory error; with short texts no undo step was ever dropped. In-game check AK6 tries it.
- **Status:** Fixed in PR #465. In releases up to 2026.12.31.0551; the fix was released in 2027.01.01.0000.

### SEC-095

- **Found:** 2027-01-02 07:04 UTC, by claude-security (area B, changes-only `cc37d73`..`25652b0`, effort high; confirmed 2 of 2). The session's own
  reading of the same change had missed it. New with PR #484: in no release.
- **Severity:** Low (as the scan rated it). It can freeze the game with someone else's file, as SEC-040 could, but only once for each click, and the player has
  to open a macro whose line is visibly nothing but `/3 /3 /3 ...` and change that line. Nothing is sent, and no key is pressed.
  **Where:** `src/ChatLine.cpp:271` (`ChatLine::SetSubgroup`, its loop for **Whole squad**), also reached through `SetBroadcast` and `SetChannel`.
- **Finding:** a line's message from a file has no length limit of its own (up to 4 MB from an export, 1 MB from a pack, 256 KB from a share code). The loop takes
  one `/3 ` at a time off the front, and each time the rest of the message is moved, so the time grows with the square of the length. It runs on the render
  thread when the player unticks **Broadcast**, picks **Whole squad** or picks another channel.
- **Checked (2027-01-02):** timed with the real `ChatLine.cpp` (clang -O2), on a line of only `/3 `: 50 ms for 125 KB, 187 ms for 250 KB, 854 ms for 500 KB and
  4.3 s for 1 MB. By that growth a 4 MB line takes over a minute (worked out, not timed).
- **Proposed fix (not applied):** find where the last stacked subgroup ends first, then cut once: call `TargetIn` on the 4 bytes at a moving place (`/15 ` is the
  longest subgroup) until there's none, then one `erase(0, end)`. Tried in the same program: 3 ms for 1 MB, and the same result for the four long lines and
  12 short ones. With a test in `tests/ChatLineTests.cpp` with a line of several MB, like SEC-040's.
- **Decision (2027-01-02):** the owner chose to fix it before the release, as proposed.
- **Status:** Fixed: PR #488, commit `4181b75`, build `d37968c`, with tests (a line of 4 MB of `/3 /15 `, and eight short ones). In no release before it; the fix was released in 2027.01.02.1817.

### SEC-096

- **Found:** 2027-01-02 07:15 UTC (approx.), by the session that ran area B's scan, reading what a file can do with a broadcast. Older than that scan's range
  (in `cc37d73` too), and in area D's file. By reading only, not tried in the addon.
- **Severity:** Low. A broadcast still needs the player's click or hotkey, and only goes out as one for the commander (or a player who ticked the lieutenant
  setting). **Where:** `src/Ui.cpp:998` (`DrawLinePreview`), used by the import preview's and the library's hover text, among others.
- **Finding:** it draws `ChatLine::TypedText`, which is `/d text` with and without **Broadcast**. So a macro in an export, a pack, a share code or a pasted list
  (`/d ! text`) can hold a broadcast that the import preview shows as plain squad chat. With a subgroup it shows `/d /3 text`, without the word broadcast.
  The macro's editor does show it: the ticked **Broadcast** box, and "(broadcast)" under "Will send".
- **Proposed fix (not applied):** let `DrawLinePreview` add "(broadcast)" or "(broadcast to subgroup 3)", the texts the editor already has, so there's nothing new to
  translate.
- **Decision (2027-01-02):** the owner chose to fix it before the release, as proposed.
- **Status:** Fixed: PR #488, commit `5d48092`, build `d37968c`. The words are in front of the line, in the library's, the quick menu's, the on-screen buttons' and the import
  preview's hover text. Tried with the real DLL in `DocPictures.exe`, on a pasted list and an on-screen button. In releases up to 2027.01.01.0000; the fix was released in 2027.01.02.1817.

### SEC-097

- **Found:** 2027-01-02 07:40 UTC (approx.), by the session preparing area A's scan for the next release, reading `7ab941f`..`25652b0`. Not by
  claude-security: that scan hadn't run yet.
- **Severity:** Low. The player has to open a file made for this in the Import window. The game gets very slow but goes on, and closing the window ends it.
  Nothing is sent or changed. **Where:** `src/Exchange.cpp`, `HasTooLong` (new, the length check for pasted lists) and `UsesRemoved` (older), both called for
  each macro by `BuildPlan`, which `Ui.cpp`'s `DrawImportWindow` runs every frame.
- **Finding:** each check reads the whole message. Both ask `MacroTree::MessageOf`, so a stage with "same message" reads its chain's first message again: up to
  20 times for each chain. A line's message has no length limit of its own (up to 4 MB from an export).
- **Checked (2027-01-02):** timed with the real sources (clang -O2), on messages of 3.8 MB of `{time}` and of `{a}`. One macro: `BuildPlan` took 32 ms. A schedule
  chain of 20 stages with that message: 637 and 686 ms, of which the older check took 279 and 312 ms, and the new one 353 and 356 ms. Not tried in the game.
- **Proposed fix (not applied):** work out the two answers once for each macro when the text is read, keep them with the package (a stage that repeats a message
  takes the answer of the one it repeats), and let `BuildPlan` only look them up. With a test on a chain of 20 such stages.
- **Decision (2027-01-02):** the owner chose to fix it, as proposed.
- **Status:** Fixed: PR #489, commit `fab8855`. `Exchange::CheckMessages` reads each message once, when the
  Import window takes the package, and `BuildPlan` looks the answers up. With a test of a chain of 20 such stages. The same two files now take 28 and 30 ms
  once, and less than 0.01 ms a frame. Not tried in the game. The new check was in no release before the fix; the older one is in releases up to 2027.01.01.0000. The fix was released in 2027.01.02.1817. Area A's
  scan (`7ab941f`..`2cdae94`) includes it; its part in `Ui.cpp` is area D's.

### SEC-098

- **Found:** 2027-01-02 16:42 UTC (approx.), by the session running area D's scan for the next release, reading `ffadf83`..`75c8740`. Not by claude-security:
  that scan read the same file and proposed nothing.
- **Severity:** Low. It takes a library made for this: an import with **Advanced options** on and **Keep hotkeys** ticked (packs never keep them), or a
  `macros.json` from someone else, and then the player opens the **Hotkeys** window. It ends when the window is closed. Nothing is sent or changed.
  **Where:** `src/HotkeyList.cpp`, `Build` and `SharedWith`, run on the render thread by `RefreshHotkeyRows` in `Ui.cpp`.
- **Finding:** for each macro, `SharedWith` goes through all macros on the same hotkey and asks `MacroTree::FiltersOverlap`, which works out both macros' maps
  again, up to the top folder. It stops after 10 names, but macros that never overlap (each for another map) give no name, so all pairs are compared. The rows
  are built again every 0.5 s (`kCacheRefreshSec`) also when nothing changed, so once a build takes longer than that, every frame builds them.
- **Checked (2027-01-02):** timed with the real sources (MSVC, /O2), every macro on Ctrl+F1 and for maps of its own. One map each: 500 macros 51 ms, 1,000
  244 ms, 2,000 1.0 s, 5,000 (the most one import takes) 7.3 s. With 20 maps each: 500 macros 0.4 s, 1,000 1.7 s. 100 macros: 2 ms. Not tried in the game.
- **Older code with the same comparison:** **Check my setup** (`GatherSetupFacts`) does it once for each check, not again and again.
- **Proposed fix (not applied):** work out each macro's maps and modes once for each build; compare a macro with at most a fixed number of others on its hotkey
  (for example 200), and say so when there are more; and build the rows again only when something they show changed, not every 0.5 s. The limit in
  `SharedWith` covers **Check my setup** too. With a test on 5,000 such macros.
- **Decision (2027-01-02):** the owner chose to fix it before the release.
- **Status:** Fixed: PR #490, commits `2055f02` and `5130139`. Not with a limit, as proposed: `HotkeyList::SameKey` sorts the macros on one hotkey by game modes and map
  once for each build, and each macro then looks up the ones it meets, so the answer stays complete. A test compares it with comparing all pairs on 160 made-up
  macros, and another builds the rows of 5,000 on one hotkey. **Check my setup** uses it too. The rows are built again at once when something changes, and else
  every 2 s instead of 0.5 s, to ask about Windows shortcuts again. Timed the same way: 5,000 macros for one map each 24 ms (was 7.3 s), 1,000 for 20 maps
  each 18 ms (was 1.7 s). The code review (medium) found that macros which share many maps were still slow, and `5130139` fixes that: 5,000 with 50 of the same
  1,000 maps took 0.87 s and now take 0.17 s. The slowest case timed, 5,000 macros with 50 maps of their own each, still takes about 0.4 s every 2 s while the
  window is open: left as it is.
  Not tried in the game. The **Hotkeys** window (PR #481) was in no release before the fix. First build: `ebd2d6d`; released in 2027.01.02.1817. The fix was scanned on its own
  (`75c8740`..`ebd2d6d`): no findings.

## Scan log

Every claude-security scan, for planning the next one ([security-audit.md](security-audit.md),
"The full audit"). Areas: **A** untrusted files, **B** input path, **C** network, **D**
everything else. **Usage** is the session's tokens and the share of the Pro plan's usage window
(`/usage` before and after), and how long it ran. The clang part isn't logged here: CI runs it
on every pull request that changes code.

| Date (UTC) | Area | Kind | Commit | Effort | Usage | Findings |
|---|---|---|---|---|---|---|
| 2026-11-22 01:59 | A-D (before the split) | whole | `028549c` | medium | not recorded | SEC-008 to SEC-026 |
| 2026-11-24 04:33 | A (with `Backups`, `PathText`) | whole | `be4c6e8` | high | $1.22 → $30.12 session cost (about $28.90; 33 agents, about 2.74M subagent tokens); weekly 73% → 85%; the 5-hour window reset during the run, so its share wasn't measured; 27 min (04:33-05:01) | SEC-034 |
| 2026-11-24 12:34 | B (with `Hotkey`) | whole | `cd2868b` | high | $0.44 → $18.05 session cost (about $17.60; 21 agents, about 1.48M subagent tokens); 5-hour window 13% → 70%; weekly 87% → 94%; 23 min (12:34-12:58) | SEC-035 |
| 2026-11-24 22:04 | C | whole | `cac1442` | medium | $0.40 → $6.31 session cost (about $5.90; 13 agents, about 0.56M subagent tokens); 5-hour window 0% → 19%; weekly 0% → 3% (just after the weekly reset); 8 min (22:04-22:12) | none (2 candidates rejected by the panel as not security issues; recorded as SEC-036 at the owner's request) |
| 2026-11-24 22:41 | D (`Ui`, `entry`, the other `src/` modules, `tests/`, `tools/`, `.github/workflows/`; 56 files) | whole | `0a13ef7` | low | $0.53 → $4.90 session cost (about $4.40; 1 agent, about 0.23M subagent tokens); 5-hour window 27% → 41%; weekly 4% → 6%; 8 min (22:41-22:49) | none (the researcher proposed no candidates) |
| 2026-12-07 20:10 | B (`Sender`, `SendPlan`, `Hotkeys`, `Hotkey`, `Placeholders`, `ChatLine`, `ChatWait`; 12 changed files, 946 lines, 274 commits; `Placeholders` unchanged) | changes-only (`cd2868b`..`e005818`) | `e005818` | high | 9 agents, about 0.60M subagent tokens (session cost not shown in this app); 5-hour window 11% → 37%; weekly 82% → 86%; 14 min with setup (20:06-20:20), the scan itself 9.5 min | SEC-040 (1 candidate, confirmed 2 of 2) |
| 2026-12-07 22:01 | C (`Http`, `MapNames`, `MapCatalog`; 4 changed files, 280 lines, 270 commits; `Http` unchanged) | changes-only (`cac1442`..`a5730ea`) | `a5730ea` | medium | 4 agents (2 researchers, 1 context reader, the report's credential check), about 0.08M subagent tokens (session cost not shown in this app); 5-hour window 54% → 58%; weekly 88% → 88%; 4 min with setup (22:00-22:04), the scan itself under 1 min | none (the researchers proposed no candidates) |
| 2026-12-08 00:50 | D (`Ui`, `entry`, the other `src/` modules, `tests/` without `tests/samples/`, `tools/`, `.github/workflows/`; areas A-C's modules left out; 89 changed files, 15,583 lines, 266 commits) | changes-only (`0a13ef7`..`3acef0c`) | `3acef0c` | low | 2 agents (1 researcher, the report's credential check), about 0.09M subagent tokens for the researcher (session cost not shown in this app); 5-hour window 11% → 15%; weekly 90% → 91%; 5 min with setup (00:50-00:55), the scan itself 2 min. The tool notes the change is bigger than a low-effort review reads closely (one researcher for about 15,600 lines, mostly `Ui.cpp`) | none (the researcher proposed no candidates) |
| 2026-12-08 22:02 | A (`Exchange`, `LinkSync`, `Storage`, `MacroTree`, `Localization`, `Languages`, `Backups`, `PathText`, `LiteDb`, `ChatShorts`, `GameBinds`, `KeyFiles`, `PieTheme`, `PieUi`; 22 changed files, 3,312 lines, 287 commits; `Backups`, `LinkSync`, `PathText` unchanged) | changes-only (`be4c6e8`..`aa0e5ba`) | `aa0e5ba` | high | Scan: 15 agents (5 researchers, the panel, the report's credential check), about 1.18M subagent tokens (session cost not shown in this app); 5-hour window 7% → 54%; weekly 1% → 8%; 13 min with setup (22:02-22:15), the scan itself 11 min. Patch drafts (3 agents, about 0.34M subagent tokens) then took the 5-hour window to 74% and weekly to 10%, and their panel review (6 agents, about 0.55M) to 97% and 13%. After the 5-hour reset, F1's (SEC-041's) revision round (3 agents, about 0.45M) took the new window 5% → 34% and weekly 14% → 18%; all three patches passed | SEC-041, SEC-042, SEC-043 (4 candidates, 3 confirmed 2 of 2, 1 left out by the panel) |
| 2026-12-09 05:38 | A (PR #178's fixes: `ChatShorts`, `LiteDb` and their tests; 5 changed files, 280 lines, 16 commits; `src/ChatLine.cpp` left to area B) | changes-only (`aa0e5ba`..`861032a`) | `861032a` | medium | 4 agents (2 researchers, 1 context reader, the report's credential check), about 0.10M subagent tokens (session cost not shown in this app); 5-hour window 73% → 78%; weekly 23% → 24%; 3 min with setup (05:37-05:40), the scan itself about 1 min | none (the researchers proposed no candidates) |
| 2026-12-09 05:38 | B (`ChatLine`: PR #178's SEC-040 fix, scoped to `src/ChatLine.cpp` and `tests/ChatLineTests.cpp`; 2 changed files, 89 lines, 22 commits; area A's files in the same commits left to area A's scan) | changes-only (`e005818`..`861032a`) | `861032a` | medium | 4 agents (2 researchers, 1 context reader, the report's credential check), about 0.06M subagent tokens for the scan (session cost not shown in this app); 5-hour window 73% → 78%, weekly 23% → 24% (shared with area A's rescan above, run at the same time, so the two rows show the same change); 3 min with setup (05:37-05:40), the scan itself 1 min | none (the researchers proposed no candidates) |
| 2026-12-09 19:28 | B (`Sender`, `SendPlan`, `CodePage`, `Hotkeys`, `Hotkey`, `Placeholders`, `ChatLine`, `ChatWait` and their tests; PR #185's SEC-045 fix and PR #186's licence line; 22 changed files, 453 lines, 23 commits) | changes-only (`861032a`..`ace5c7c`) | `ace5c7c` | high | 5 agents (5 researchers: one working outward from the change, four lenses), about 0.30M subagent tokens, plus the report's credential check (session cost not shown in this app); 5-hour window 17% → 33%, weekly 33% → 36% (area D's scan ran in another session at the same time, so these may include some of its use); 6 min with setup (19:26-19:32), the scan itself under 3 min | none (the researchers proposed no candidates) |
| 2026-12-09 19:28 | D for the next release (`Ui`, `entry`, the other `src/` modules, `tests/` without `tests/samples/`, `tools/`, `.github/workflows/`; areas A-C's modules left out; 111 changed files, 431 lines, 41 commits: PRs #177-#186, mostly the SPDX line, plus `Ui.cpp`'s SEC-045 red line and the new tests; no workflow changed) | changes-only (`3acef0c`..`ace5c7c`) | `ace5c7c` | low | 2 agents (1 researcher, the report's credential check), about 0.06M subagent tokens (session cost not shown in this app); 5-hour window 19% → 29%, weekly 34% → 35% (area B's scan ran at the same time, so this includes some of its use); 5 min with setup (19:27-19:32), the scan itself 1.5 min. The tool notes the change is bigger than a low-effort review reads closely (one researcher for 111 files) | none (the researcher proposed no candidates) |
| 2026-12-10 15:16 | A for the next release (`Exchange`, `LinkSync`, `Storage`, `MacroTree`, `Localization`, `Languages`, `Backups`, `PathText`, `LiteDb`, `ChatShorts`, `GameBinds`, `KeyFiles`, `PieTheme`, `PieUi`, and the new `SettingsFile` with its test; 33 changed files, 292 lines, 39 commits: PR #194's settings.json recovery (`Storage`, `SettingsFile`) and PR #186's SPDX line in the rest) | changes-only (`861032a`..`e815085`) | `e815085` | medium | 3 researchers (one per group of changed files, one working outward from the change), about 0.08M subagent tokens, plus the report's credential check (session cost not shown in this app); 5-hour window 23% → 29%, weekly 42% → 43% (area D's scan ran in another session at the same time, so these may include some of its use); 3 min with setup (15:15-15:18), the scan itself under 1.5 min | none (the researchers proposed no candidates) |
| 2026-12-10 15:16 | D for the next release (PR #194's area D part: `Ui.cpp`'s settings load note through `ShowError`, `tests/SettingsFileTests.cpp`, `tests/SearchTests.cpp`'s test fix, `tests/TestMain.cpp`, `tools/run_tests.ps1`, the `.vcxproj`; plus PR #191's numbers-only version in `Globals.h`, `Version.h` and `tools/set_version.ps1`; 9 changed files, 152 lines, 16 commits; `SettingsFile`/`Storage` left to area A; no workflow changed) | changes-only (`ace5c7c`..`e815085`) | `e815085` | low | 2 agents (1 researcher, the report's credential check), about 0.04M subagent tokens (session cost not shown in this app); 5-hour window 23% → 29%, weekly 42% → 43% (area A's scan ran in another session at the same time, so this includes some of its use); 3 min with setup (15:15-15:18), the scan itself under 1 min | none (the researcher proposed no candidates) |
| 2026-12-13 19:44 | B for the next release (`Sender`, `SendPlan`, `PasteRules`, `Clipboard`, `TextInput`, `TextQueue`, `Hotkeys`, `Hotkey`, `CodePage`, `Placeholders`, `ChatLine`, `ChatWait`, and the local-only `CharLab` and `CharLabRun`, with their tests; 22 changed files, 3,325 lines, 82 commits: PR #213's paste path (the guarded `SendInput` Ctrl+V), PR #218's AJ9 fix (Ctrl+V checked in a fresh key-file read at every send), PR #216's `TextInput`/`TextQueue` typing fix, PRs #202 and #206's character lab; `Hotkey`, `Placeholders`, `ChatLine` and `ChatWait` unchanged) | changes-only (`ace5c7c`..`917780b`) | `917780b` | high | 5 researchers (one working outward from the change, four lenses), about 0.67M subagent tokens, plus the report's credential check; session cost $0.68 → $8.20 (about $7.50); 5-hour window 15% → 37%; weekly 84% → 87%; 10 min with setup (19:43-19:53), the scan itself 7 min (431 s) | none (the researchers proposed no candidates) |
| 2026-12-13 20:05 | A for the next release (`GameBinds`, `KeyFiles` and `tests/GameBindsTests.cpp`: PR #218's AJ9 fix; 4 changed files, 77 lines, 68 commits; no other area A module changed, and `SettingsFile`'s test didn't change in the range; `Sender`'s use of them left to area B's scan) | changes-only (`e815085`..`8bd53a9`) | `8bd53a9` | medium (the area's table says high; medium chosen for this small change with weekly usage at 88%) | 2 researchers (one on the changed files, one working outward from the change), about 0.04M subagent tokens, plus the report's credential check; session cost $0.72 → $1.77 (about $1.05, the whole session so far); 5-hour window 44% → 47%; weekly 88% → 89%; 14 min with setup (19:57-20:11, including a timed-out confirmation), the scan itself 31 s | none (the researchers proposed no candidates) |
| 2026-12-13 20:14 | D for the next release (`Ui.cpp`'s Help (?) menu through `Storage::OpenWebPage` and the replace-with-space question, `entry.cpp`, `Checklist.*`, the local-only `CharLabUi.*`, `Version.h`, `build.yml`, `release.yml`, `check_no_recorder.ps1`, `run_tests.ps1`, `tests/ChecklistTests.cpp`, `tests/TestMain.cpp`, the `.vcxproj`; 14 changed files, 540 lines, 70 commits; areas A-C's modules and their tests left out) | changes-only (`e815085`..`79c0578`) | `79c0578` | low | 1 researcher, about 0.04M subagent tokens, plus the report's credential check; session cost $0.72 → $1.83 (about $1.10, the whole session so far); 5-hour window 48% → 48%; weekly 89% → 89%; 3 min with setup (20:13-20:16), the scan itself 33 s | none (the researcher proposed no candidates) |
| 2026-12-15 23:06 | A-D (an outside remediation report's 22 findings, triaged against the code) | triage (no scan: the report's own claims, checked by hand; the plugin's triage only takes SARIF or its own reports) | `3ffea07` | by hand, on Opus (no agents) | 5-hour window 10% → 15%; weekly 2% → 2%; session cost $990.14 → $990.14 (the app's whole-session figure didn't move, so it doesn't show this triage); 18 min (23:06-23:24), including the check against the SARIF copy | SEC-047 to SEC-068: 1 Medium (SEC-048), 5 Low (SEC-047, 052, 056, 057, 059) and 2 Info (SEC-050, 062) open; 2 Info accepted (SEC-067, 068); 12 not a bug |
| 2026-12-17 19:01 | D for the next release (`Ui.*`, `entry.cpp`, `Advanced`, `ButtonPicker.*`, `ChainSteps.*`, `Checklist`, `Examples.*`, `LabelText.*`, `OnScreenButtons.*`, `PerfRecorder`, `QuickLists.*`, `QuickWindow.*`, `Search.*`, `SendLog.*`, `SetupCheck`, `Version.h`, `Welcome.*`, their tests, `tests/TestMain.cpp`, `tools/compile_commands.ps1`, `run_audit.ps1`, `run_tests.ps1`, `test_guard_hook.py`, the `.vcxproj` and `.claude/hooks/guard_testing_results.py`; 44 changed files, 5,866 lines, 118 commits: PRs #237-#241's area D fixes, Pin to Favourites, the quick menu window, on-screen buttons, the New button, chains parts 1-2, the chain window's layout and keybinds (#243-#261); areas A-C's modules and their tests left out; no workflow changed) | changes-only (`79c0578`..`082d24d`) | `082d24d` | low | 1 researcher, about 0.07M subagent tokens, plus the report's credential check; 5-hour window 53% → 58%; weekly 59% → 59%; 3 min with setup (19:00-19:03), the scan itself 2 min (117 s). The tool notes the change is bigger than a low-effort review reads closely (one researcher for 44 files, mostly `Ui.cpp`) | none (the researcher proposed no candidates) |
| 2026-12-17 19:07 | B for the next release (`CharLabRun.cpp`: SEC-069's fix, local builds only; `ChatWait.h`'s new `ESource::Button`; comment-only changes in `CharLab.h` and `PasteRules.h`; 4 changed files, 15 lines, 122 commits; no other area B file changed) | changes-only (`917780b`..`082d24d`) | `082d24d` | medium (the area's table says high; medium chosen for this 15-line change) | 2 researchers (one on the changed files, one working outward from the change), about 0.06M subagent tokens, plus the report's credential check; 5-hour window 58% → 61%; weekly 59% → 60%; 2 min with setup (19:07-19:08), the scan itself 57 s | none (the researchers proposed no candidates) |
| 2026-12-17 19:11 | A for the next release (`Exchange`, `LinkSync`, `MacroTree`, `PieTheme`, `Storage` and their tests `ChainTests`, `ExchangeTests`, `FormatTests`, `LinkSyncTests`, `MacroTreeTests`, `PieThemeTests`, plus `tests/samples/macros_format2.json`; 17 changed files, 1,634 lines, 120 commits: PRs #237-#241's `PieTheme` and link-file fixes, `"pinned"` (#243), `"chains"` and format 2 (#252, #253); no other area A module changed) | changes-only (`8bd53a9`..`082d24d`) | `082d24d` | high | 5 researchers (one working outward from the change, four lenses), about 0.75M subagent tokens, plus the report's credential check; 5-hour window 62% → 87%; weekly 60% → 63%; 6 min with setup (19:11-19:17), the scan itself 5 min (313 s) | none (the researchers proposed no candidates) |
| 2026-12-24 04:16 | B for the next release (`Clipboard.*`, `Hotkeys.*`, `PasteRules.*`, `Sender.*` and their tests `ClipboardTests`, `PasteRulesTests`; 10 changed files, 573 lines, 167 commits: PR #272's counted presses, PR #290's clearing of a picture or file off the clipboard, PR #304's fixes for SEC-079 to SEC-083; no other area B file changed) | changes-only (`082d24d`..`11a9624`) | `11a9624` | high | 5 researchers (one working outward from the change, four lenses), about 0.60M subagent tokens, plus the report's credential check; 5-hour window 37% → 45%; weekly 32% → 33%; 2 min with setup (04:16-04:18), the scan itself 114 s. The usage includes this session's own reading of the changed code | none (the researchers proposed no candidates) |
| 2026-12-24 04:21 | A for the next release (`Exchange.*`, `MacroTree.*`, `Storage.*`, the new `ShareCode.*` and `ReportForm.*`, and the tests `ChainTests`, `PackTests`, `ReportFormTests`, `SchemaTests`, `ShareCodeTests`; 15 changed files, 2,119 lines, 167 commits: PR #289's chain notes, PR #296's list of saved fields for the schema, PR #299's share codes, PR #309's demo folder (local builds only), PR #311's reports from the game; no other area A file changed) | changes-only (`082d24d`..`11a9624`) | `11a9624` | high | 5 researchers (one working outward from the change, four lenses), about 0.87M subagent tokens, plus the report's credential check; 5-hour window 46% → 57%; weekly 34% → 35%; 3 min with setup (04:21-04:24), the scan itself 132 s. The usage includes this session's own reading of the changed code | none (the researchers proposed no candidates) |
| 2026-12-24 04:32 | D for the next release (`Ui.*`, `entry.cpp`, `Advanced.*`, `CharLabUi.h`, the new `CharPicker.*`, `CharTable.cpp`, `SymbolFont.*`, `ChatLook.*`, `LibraryOrder.*`, `FolderDialog.*` and `ScreenshotMode.*` (the last two local builds only), `Checklist.*`, `ErrorReport.*`, `QuickWindow.*`, `Search.cpp`, `SetupCheck.*`, `UiFont.*`, `Welcome.cpp`, `Version.h`, `resource.h`, the `.rc`, their tests, `tests/TestMain.cpp`, `tools/build_symbol_font.py`, `check_doc_places.ps1`, `check_no_recorder.ps1`, `check_schema.ps1`, `meta_pack/`, `run_tests.ps1`, the `.vcxproj`, `build.yml` and `.github/ISSUE_TEMPLATE/`; 57 changed files, 8,464 lines, 167 commits: among them the A-Z library order (#268), the lists read from a folder (#291), the screenshot mode (#309), reports from the game (#311), the character picker (#312), the preview in the chat look (#315) and the licence notices (#322); areas A-C's modules and their tests, and `tests/samples/`, left out; `release.yml` didn't change) | changes-only (`082d24d`..`11a9624`) | `11a9624` | medium (the area's table says low; the owner chose medium for this large change) | 4 researchers (one per group of files, one working outward from the change), about 0.94M subagent tokens, plus the report's credential check; 5-hour window 61% → 73%; weekly 36% → 37%; 3 min with setup (04:32-04:35), the scan itself 151 s. The usage includes this session's own reading of the changed code | none (the researchers proposed no candidates) |
| 2026-12-26 01:24 | A for the next release (`Exchange.*`, `MacroTree.*`, `Storage.h`, the new `Schedule.*` and `tools/pack_check/`, and the tests `ChainTests`, `ExchangeTests`, `FormatTests`, `MacroTreeTests`, `PackCheckTests`, `PackTests`, `ScheduleTests`, `ScheduledTests`, `SchemaTests`, `ShareCodeTests`; 23 changed files, 3,190 lines, 93 commits: PR #331's scheduled macros (format 3), PR #333's boxes and PR #346's pack check; no other area A file changed) | changes-only (`11a9624`..`cc37d73`) | `cc37d73` | high | 5 researchers (one working outward from the change, four lenses), about 1.23M subagent tokens, plus the report's credential check; 5-hour window 28% → 42%; weekly 16% → 17%; 3 min with setup (01:24-01:27), the scan itself 125 s. The usage includes this session's own reading for the release | none (the researchers proposed no candidates) |
| 2026-12-26 01:27 | D for the next release, with area B's one changed file (`ChatWait.h`: two new `ESource` values and a comment) (`Ui.cpp`, the new `ScheduleBoxes.*`, `Advanced.cpp`, `ButtonPicker.*`, `Checklist.*`, `EditorLayout.*`, `LibraryOrder.*`, `OnScreenButtons.*`, `ScreenshotMode.cpp`, `Search.*`, `SendLog.*`, `SetupCheck.cpp`, `Version.h`, their tests, `tests/TestMain.cpp`, `check_schema.ps1`, `compile_commands.ps1`, `run_audit.ps1`, `run_tests.ps1`, `meta_pack/`'s scripts, the `.vcxproj` and `build.yml`; 41 changed files, 5,952 lines, 93 commits: among them the scheduled macros' boxes (#333) and the `Ui.cpp` cleanup (#334); area A's modules and their tests, and the data files, left out) | changes-only (`11a9624`..`cc37d73`) | `cc37d73` | medium (the area's table says low; medium as last time, for this large change) | 3 researchers (one per group of files, one working outward from the change), about 0.73M subagent tokens, plus the report's credential check; 5-hour window 42% → 51%; weekly 17% → 19%; 3 min with setup (01:27-01:30), the scan itself 89 s | none (the researchers proposed no candidates) |
| 2026-12-28 20:52 | A for the next release (`Exchange.*`, `MacroTree.*`, `Schedule.*`, `Storage.*`, the new `Sound.*`, `SoundPlayer.*`, `PackMark.*`, `PackUpdate.*` and `PackConnect.*`, `tools/pack_check/`, and the tests `ExchangeTests`, `FormatTests`, `MacroTreeTests`, `PackCheckTests`, `PackConnectTests`, `PackMarkTests`, `PackUpdateTests`, `ScheduleTests`, `ScheduledTests`, `SchemaTests`, `ShareCodeTests`, `SoundPlayerTests`, `SoundTests`, `TrashTests`; 34 changed files, 5,381 lines, 189 commits: the macro pack library (#359, #362), its updates (#365), the scheduled macros' sounds (#370, #371), the player's own sound files (#376) and the pack check's exit codes (#397); no other area A file changed) | changes-only (`cc37d73`..`9ea52a3`) | `9ea52a3` | high | 9 researchers (one working outward from the change, four lenses for each of two groups of files) and 1 context reader, about 1.74M subagent tokens, plus the report's credential check (about 0.01M); 5-hour window 20% → 43%; weekly 73% → 77%; 7 min with setup (20:51-20:58), the scan itself 248 s. The usage includes this session's own reading of the changed code, and perhaps some of another session that was open at the same time | none (the researchers proposed no candidates); SEC-087 came from the session's own reading |
| 2026-12-28 21:02 | C for the next release (`Http.*`, `MapNames.cpp`, the new `PackFetch.*`, `PackLibrary.*` and `Sha256.*`, the **Get packs** window, "Update a pack" and the Import window's pack mode in `Ui.cpp`, and the tests `HttpTests`, `PackFetchTests`, `PackLibraryTests`; 13 changed files, 5,297 lines (2,092 of them all of `Ui.cpp`'s changes, whose other parts are area D's), 189 commits: the macro pack library's list and downloads (#359), its window (#362), its updates (#365) and a fix to the download tests (#399); no other area C file changed) | changes-only (`cc37d73`..`9ea52a3`; run on `1eeb0dc`, which adds only a change to `docs/todo.md`) | `9ea52a3` | medium | 2 researchers (one reading the changed files, one working outward from the change) and 1 context reader, about 0.50M subagent tokens, plus the report's credential check (about 0.01M); 5-hour window 46% → 53%; weekly 77% → 78%; 4 min with setup (21:02-21:06), the scan itself 141 s. The session's own reading before the scan took the 5-hour window from 44% to 46% | none (the researchers proposed no candidates) |
| 2026-12-28 21:34 | D for the next release (`Ui.cpp`, `entry.cpp`, `Checklist.*`, `ScheduleBoxes.*`, `ScreenshotMode.cpp`, `UiFont.*`, `Version.h`, the tests `ChecklistTests`, `PerfTests`, `ScheduleBoxesTests` and `TestMain`, `run_audit.ps1`, `run_tests.ps1`, `build.yml`, the `.vcxproj`, and the picture tool's code in `tools/doc_pictures/` (local only, never in the DLL); 28 changed files, 4,836 lines (2,092 of them all of `Ui.cpp`'s changes, whose pack parts area C's scan read), 189 commits: among them the faster clang audit (#361), the picture tool (#366), the name box's focus (#368), the scheduled macros' sounds in the settings and the editor (#370, #371), the player's own sound files (#376), the Restore tab's dates (#385), **Show in library** (#393), **Discord Post** (#411) and the checklists' priority labels (#413); areas A and C's modules and their tests, the picture tool's scripts and sample files, and the other data files left out) | changes-only (`cc37d73`..`9ea52a3`; run on `1eeb0dc`, which adds only a change to `docs/todo.md`) | `9ea52a3` | medium (the area's table says low; medium as last time, for this large change) | 3 researchers (one per group of files, one working outward from the change), 1 context reader and 3 verifiers, about 0.99M subagent tokens, plus the report's credential check (about 0.02M); 5-hour window 55% → 68%; weekly 78% → 80%; 5 min with setup (21:34-21:39), the scan itself 252 s. The session's own reading before the scan took the 5-hour window from 53% to 55% | SEC-088 (1 candidate, confirmed 2 of 2) |
| 2026-12-31 04:13 | A for the next release (`Exchange.*`, `MacroTree.*`, `PackUpdate.cpp`, `Schedule.*`, `Sound.*`, `SoundPlayer.*`, `Storage.*`, the new `PackShare.*` and `ScheduleChain.*`, `tools/pack_check/`, and the tests `ChainTests`, `ExchangeTests`, `FormatTests`, `MacroTreeTests`, `PackCheckTests`, `PackConnectTests`, `PackShareTests`, `PackUpdateTests`, `ScheduleChainTests`, `ScheduledTests`, `SchemaTests`, `SeriesTests`, `ShareCodeTests`, `SoundPlayerTests`, `SoundTests`, `TrashTests`; 35 changed files, 3,412 lines, 123 commits: SEC-087's fix (#423), schedule chains' core and format 4 with SEC-090's fix (#427), sharing a pack (#432), schedule chains in the library, imports and exports (#433) and the addresses for pack ratings (#434); no other area A file changed) | changes-only (`9ea52a3`..`1d6beb7`) | `1d6beb7` | high | 9 researchers (one working outward from the change, four lenses for each of two groups of files) and 1 context reader, about 2.00M subagent tokens, plus the report's credential check (about 0.01M); 5-hour window 20% → 45%; weekly 28% → 32%; 4 min with setup (04:13-04:17), the scan itself 195 s. The usage includes this session's own reading of the changed code | none (the researchers proposed no candidates); SEC-091 came from the session's own reading |
| 2026-12-31 05:01 | A for the next release: SEC-091's fix (PR #451: `Exchange.cpp` and `tests/ShareCodeTests.cpp`; 2 changed files, 25 lines, 4 commits; no other area A file changed) | changes-only (`1d6beb7`..`7ab941f`) | `7ab941f` | medium (the area's table says high; medium for this small fix) | 2 researchers (one on the changed files, one working outward from the change) and 1 context reader, about 0.18M subagent tokens, plus the report's credential check; 5-hour window 47% → 50%; weekly 32% → 32%; 2 min with setup (05:01-05:03), the scan itself 36 s | none (the researchers proposed no candidates) |
| 2026-12-31 05:22 | C for the next release (`PackLibrary.*`, the **Get packs** window, "Update a pack" and the Import window's pack mode in `Ui.cpp`, and the test `PackLibraryTests`; 4 changed files, 2,698 lines (2,492 of them all of `Ui.cpp`'s changes, whose other parts are area D's), 129 commits: the **Get packs** button and **Only packs I don't have** (#425), schedule chains refused in a pack (#427), and pack ratings (#434); no other area C file changed) | changes-only (`9ea52a3`..`c9ff301`) | `c9ff301` | medium | 2 researchers (one reading the changed files, one working outward from the change) and 1 context reader, about 0.52M subagent tokens, plus the report's credential check; 5-hour window 53% → 60%; weekly 33% → 34%; 2 min with setup (05:22-05:24), the scan itself 110 s. The usage includes this session's own reading of the changed code | none (the researchers proposed no candidates) |
| 2026-12-31 05:39 | D for the next release (`Ui.cpp`, `ScheduleBoxes.*`, the new `AlertText.*`, `Advanced.cpp`, `ButtonPicker.*`, `EditorLayout.*`, `LibraryOrder.cpp`, `ScreenshotMode.cpp`, `Search.cpp`, `SetupCheck.cpp`, `UiFont.*`, `Version.h`, `Welcome.cpp`, the tests `AdvancedTests`, `AlertTextTests`, `ButtonPickerTests`, `EditorLayoutTests`, `LibraryOrderTests`, `ScheduleBoxesTests`, `ScreenshotModeTests`, `SearchTests`, `SeriesBoxesTests`, `SetupCheckTests` and `TestMain`, `run_tests.ps1`, the `.vcxproj`, and the picture tool's code in `tools/doc_pictures/` (local only, never in the DLL); 35 changed files, 4,900 lines (2,492 of them all of `Ui.cpp`'s changes, whose pack library parts area C's scan read too), 131 commits: among them the line breaks in on-screen alerts (#424), the remembered headings and box places (#430), the window to share a pack (#432), schedule chains in the library (#433), their boxes (#436) and the stage preview (#448); areas A and C's modules and their tests, the picture tool's scripts and sample files, and the other data files left out) | changes-only (`9ea52a3`..`ffadf83`) | `ffadf83` | medium (the area's table says low; the owner chose medium) | 3 researchers (one per group of files, one working outward from the change) and 1 context reader, about 0.73M subagent tokens, plus the report's credential check; 5-hour window 65% → 75%; weekly 34% → 36%; 3 min with setup (05:39-05:42), the scan itself 136 s. The usage includes this session's own reading of the changed code; its preparation before the scan took the 5-hour window from 63% to 65% | none (the researchers proposed no candidates) |
| 2027-01-02 06:59 | B for the next release (`ChatLine.*`, `PasteRules.*`, `Placeholders.*`, `SendPlan.*`, `Sender.*` and the tests `ChatLineTests`, `PasteRulesTests`, `PlaceholderTests`, `SendPlanTests`; 14 changed files, 561 lines, 453 commits: pasted lists' length checks (#482, #483), and broadcasts to a subgroup and as a lieutenant (#484); no other area B file changed) | changes-only (`cc37d73`..`25652b0`) | `25652b0` | high | 5 researchers (one working outward from the change, four lenses), 1 context reader and 3 verifiers, about 1.00M subagent tokens, plus the report's credential check (about 0.02M); 5-hour window 12% → 26%; weekly 79% → 81%; 5 min with setup (06:59-07:04), the scan itself 245 s. The session's own reading before the scan took the 5-hour window from 9% to 12%. The usage includes this session's own reading during the scan, and perhaps some of another session that was open at the same time | SEC-095 (1 candidate, confirmed 2 of 2); SEC-096 came from the session's own reading |
| 2027-01-02 14:57 | B, the fix of SEC-095 (`ChatLine.cpp`; 1 file, 7 lines: PR #488's only change to an area B source file; its test was left out of the scope) | changes-only (`25652b0`..`a75a0fa`) | `a75a0fa` | high | 5 researchers (one working outward from the change, four lenses) and 1 context reader, about 0.22M subagent tokens, plus the report's credential check (about 0.01M); no candidate, so no panel; 5-hour window 6% → 9% and weekly 83% → 84%, with the high code review of PR #488 in the same time; 4.5 min with setup (267 s), the scan itself 45 s | none |
| 2027-01-02 15:59 | A for the next release (`BoxSymbolTable.cpp`, `BoxSymbols.*`, `ButtonBoxes.*`, `CustomColour.*`, `Exchange.*`, `Languages.cpp`, `MacroTree.*`, `SavedPlace.h`, `tools/pack_check/`, and the tests `BoxSymbolsTests`, `ButtonBoxesTests`, `ChainTests`, `CustomColourTests`, `ExchangeTests`, `FormatTests`, `LocalizationTests`, `MacroTreeTests`, `PackCheckTests`, `PackTests`, `ScheduledTests`, `SchemaTests`, `SeriesTests`; 29 changed files, 3,682 lines, 153 commits: button boxes and their symbols, custom colours, pasted lists, favourites in every section, Brazilian Portuguese and SEC-097's fix; no other area A source file changed) | changes-only (`7ab941f`..`2cdae94`) | `2cdae94` | high | 9 researchers (one working outward from the change, four lenses for each of two groups of files), about 1.37M subagent tokens, plus the report's credential check (about 0.01M); 5-hour window 13% → 29%; weekly 84% → 86%; 4 min with setup (15:59-16:03), the scan itself 188 s. The session's own reading and the fix of SEC-097 came before it | none (the researchers proposed no candidates); SEC-097 came from the session's own reading |
| 2027-01-02 16:39 | D for the next release (`Ui.cpp`, `entry.cpp`, `ChatLook.cpp`, the new `EmbeddedFont.*`, `HotkeyList.*` and `IconFont.*`, `FolderColours.*`, `OnScreenButtons.*`, `QuickLists.*`, `RandomLine.cpp`, `ScheduleBoxes.*`, `SetupCheck.*`, `SymbolFont.cpp`, `Version.h`, `resource.h`, the `.rc`, the tests `CharPickerTests`, `ChatLookTests`, `FontFile.h`, `HotkeyListTests`, `LicencesTests`, `OnScreenButtonsTests`, `QuickListsTests`, `RandomLineTests`, `ScheduleBoxesTests`, `SeriesBoxesTests`, `SetupCheckTests`, `TestCheck.h` and `TestMain`, `build_icon_font.py`, `run_tests.ps1`, `meta_pack/`'s scripts, the `.vcxproj`, and the picture tool's code in `tools/doc_pictures/` (local only, never in the DLL); 46 changed files, 5,154 lines, 151 commits: among them the undo fix (#465), button boxes (#464, #468, #469), pinned chains and scheduled macros (#473), custom colours (#477), the **Hotkeys** window (#481), **Paste a list** (#482, #483), broadcast targets (#484) and the `Ui.cpp` parts of SEC-096's and SEC-097's fixes (#488, #489); areas A and B's modules and their tests, the picture tool's scripts and sample files, and the other data files left out) | changes-only (`ffadf83`..`75c8740`) | `75c8740` | medium (the area's table says low; the owner chose medium for the last scans of this area, and this change is large too) | 3 researchers (one per group of files, one working outward from the change), about 0.76M subagent tokens, plus the report's credential check (about 0.01M); 5-hour window 34% → 45%; weekly 87% → 88%; 4 min with setup (16:39-16:43), the scan itself 165 s. The usage includes this session's own reading of the changed code during the scan; its preparation took the 5-hour window from 32% to 34% | none (the researchers proposed no candidates); SEC-098 came from the session's own reading |
| 2027-01-02 18:09 | D, the fix of SEC-098 (`HotkeyList.*`, `Ui.cpp` and the test `HotkeyListTests`; 4 files, 177 lines: everything PR #490 changed in `src/` and `tests/`) | changes-only (`75c8740`..`ebd2d6d`) | `ebd2d6d` | medium | 2 researchers (one for the changed files, one working outward from the change), about 0.16M subagent tokens, plus the report's credential check (about 0.01M); no candidate, so no panel; 5-hour window 53% → 53%; weekly 90% → 90%; 1 min with setup (59 s), the scan itself 39 s | none |

The first release needs a whole-repository scan of every area, so the 2026-11-22 scan doesn't
cover it: it ran before `{txt}`/`{json}` were removed and before PR #45.

With the D scan, every area (A-D) has a whole-repository scan for the first release: A at
`be4c6e8`, B at `cd2868b`, C at `cac1442`, D at `0a13ef7`. Their findings (SEC-034, SEC-035,
SEC-036) are fixed. The only later changes to A-C's files are those fixes: `7389e5d` (SEC-034,
A), `7f3167e` (SEC-035, A and B) and `134714d` (SEC-036, B and C).

Since then `feature/blish-import` added a new untrusted input to area A (Chat Shorts'
`macros.db`: `src/LiteDb.*`, `src/ChatShorts.*`, `Exchange::FromChatShorts`), so the first
release also needs a changes-only scan of area A from `0a13ef7`.

With the A scan of 2026-12-08, every area (A-D) has its changes-only scan for the first
release, each since its whole scan: A `be4c6e8`..`aa0e5ba`, B `cd2868b`..`e005818`, C
`cac1442`..`a5730ea`, D `0a13ef7`..`3acef0c`. Their open findings (SEC-040 from B; SEC-041,
SEC-042 and SEC-043 from A; SEC-044, found by hand while checking them) must be fixed or
accepted before the release.

All five were fixed in PR #178 (2026-12-09, first build `90a959c`), with a high code review and
the quick audit (clean). That PR changed files of area A (`ChatShorts`, `LiteDb`) and area B
(`ChatLine`) after their scans, so by the rule above those two areas aren't covered for the
release until a changes-only scan of PR #178's changes (A from `aa0e5ba`, B from `e005818`).

Area A's scan of them (2026-12-09, `aa0e5ba`..`861032a`) and area B's (2026-12-09,
`e005818`..`861032a`) found nothing, so both are covered for the release at `861032a`, and
every area (A-D) is covered.

**The second release, 2026.12.09.1951 (published 2026-12-09):** PR #185 (SEC-045) changed the
input path, so it was a major release and needed a changes-only scan of each area since its last
scan. Area B's (2026-12-09, `861032a`..`ace5c7c`, high; PR #190) and area D's (2026-12-09,
`3acef0c`..`ace5c7c`, low; PR #189) found nothing. **Owner's decision (2026-12-09):** areas A and
C were **not scanned** for this release. Their only change since their last scans (A at
`861032a`; C at `a5730ea`, with no change to its files up to `861032a`) is PR #186's SPDX
licence comment line at the top of each file. So every area was covered at `ace5c7c`, except A
and C, skipped by the owner for that one comment line.

**The next release (after 2026.12.10.1514):** PRs #213, #216 and #218 changed the input path (the paste path's `SendInput` Ctrl+V, the `TextInput` queue), so it's a major release and needs the full audit: a changes-only scan of areas A, B and D since their last scans (C's only change since `a5730ea` is PR #186's SPDX comment line, which the owner skipped for the last release). Area B's (2026-12-13, `ace5c7c`..`917780b`, high) found nothing, so B is covered at `917780b`. Area A's (2026-12-13, `e815085`..`8bd53a9`, medium) found nothing, so A is covered at `8bd53a9`. Area D's (2026-12-13, `e815085`..`79c0578`, low) found nothing, so D is covered at `79c0578`. Every required area (A, B, D) is now covered. **Owner's decision (2026-12-13):** area C was **not scanned** for this release. Its only change since its last scan (`a5730ea`) is PR #186's SPDX licence comment line, one line in each of `Http.*`, `MapNames.*`, `MapCatalog.*` and `tests/MapCatalogTests.cpp`. The full audit for this release is complete: B `ace5c7c`..`917780b` (PR #220), A `e815085`..`8bd53a9` (PR #221) and D `e815085`..`79c0578` (PR #222) found nothing, and C was skipped by the owner for that one comment line. SEC-046 was fixed before it reached `main` and is released in 2026.12.13.2018.

**The release after 2026.12.13.2018:** the fixes from the outside report (PRs #237 to #241, 2026-12-15/16) changed area A (`PieTheme`; `LinkSync`/`MacroTree`: how a loaded `link_file` is checked, an untrusted input), area B (`CharLabRun.cpp`, local builds only: SEC-069) and area D (`Ui`, `Storage`, the new `LabelText`, `Checklist`, `PerfRecorder`, `tools/`, the hook). An untrusted input changed, so by the table in [security-audit.md](security-audit.md) it is a major release: changes-only scans of A (from `8bd53a9`), B (from `917780b`, only `CharLabRun.cpp`) and D (from `79c0578`). Area C's files are unchanged. PR #243 (Pin to Favourites, 2026-12-16) added to areas A (`MacroTree` reads the new `"pinned"` list from `macros.json`, backups and import files) and D (`Ui`, `QuickLists`); the same scans, from the same commits, cover it. PR #245 (the quick menu window, 2026-12-16) added to area D only (`Ui`, and the new `QuickWindow`, which reads four values from `settings.json`, a file a player may hand-edit: they're checked and clamped there); area D's scan from `79c0578` covers it. Its quick audit found SEC-071, fixed before the merge. PR #247 (on-screen buttons, 2026-12-16) added to area D only (`Ui`, `entry`, and the new `OnScreenButtons`, which reads the `"screen_buttons"` list from `settings.json`: ids, a 50-button cap and finite, bounded places checked there); area D's scan from `79c0578` covers it. Its quick audit found nothing. PR #252 (chained macros, part 1: the library, 2026-12-16) adds to area A (`MacroTree` reads the new `"chains"` section from `macros.json`, backups and import files; `Exchange` exports and imports chains) and area D (`Ui`, `Search`, `Advanced`, `SetupCheck`, the tests); the same scans, from the same commits, cover it. Its quick audit found SEC-072 and SEC-073 (Info, clang), fixed before the merge. PR #253 (2026-12-16) saves a library or export with chains as format 2 (`MacroTree`, `Exchange`, `Storage`: area A; a missing `"format"` still reads as 1), covered by the same area A scan. Its quick audit found nothing. PR #255 (chained macros, part 2: sending, 2026-12-17) adds to area D only (`Ui`, `OnScreenButtons`, `ButtonPicker`, `Examples`, and the new `ChainSteps`, which reads the `"chain_positions"` setting from `settings.json`: ids, steps and the entry count checked and capped there); area D's scan from `79c0578` covers it. Its quick audit found SEC-074 (Info, clang), fixed before the merge. PR #257 (the chain window's layout, 2026-12-17) adds to area D only (`Ui`, and `OnScreenButtons::ChainLayout`, a pure width rule; no new input); area D's scan from `79c0578` covers it. Its quick audit (clang on the changed files, `/security-review`) found nothing; the code review's fix gives Prev, Next and Start over fixed ImGui ids, so a language file that gives two of them the same text can't make one click count for the other. PR #261 (the chain window's Prev/Next keybinds and dragging by its title row, 2026-12-17) adds to area D only (`Ui`, `entry`'s two new Nexus InputBinds, `ChainSteps::KeyTarget`; nothing saved); area D's scan from `79c0578` covers it. Its quick audit was skipped by the owner. The scans (2026-12-17, all at `082d24d`): area D's (`79c0578`..`082d24d`, low), area B's (`917780b`..`082d24d`, medium) and area A's (`8bd53a9`..`082d24d`, high) found nothing, so A, B and D are covered at `082d24d`. **Owner's decision (2026-12-17):** area C was **not scanned** for this release. Its only change since its last scan (`a5730ea`) is still PR #186's SPDX licence comment line, skipped by the owner for the last two releases too. No finding is open, so the full audit for this release is complete: A `8bd53a9`..`082d24d`, B `917780b`..`082d24d` and D `79c0578`..`082d24d` (PR #263) found nothing, and C was skipped by the owner for that one comment line.

**The release after 2026.12.17.1920:** the library's A-Z order (todo 1e, 2026-12-17) adds to area D only (`Ui`, and the new `LibraryOrder`, which reads the `"manual_sorting"` bool from `settings.json`, type-checked there, and sorts the names read from `macros.json`; no new file, path or parse). Its quick audit (clang on the changed files, `/security-review`, 2026-12-18 01:20 UTC approx.) found nothing; the code review's two fixes (sort only after the backup is written; no order decision after a failed load) are data-safety, not security. PR #290 (clearing a picture or a file off the clipboard, todo 1g, 2026-12-23) changes **area B** (`Sender`, `PasteRules`, `Clipboard`: the input path) and area D (`Ui`, `Advanced`, which reads the `"clear_clipboard"` bool from `settings.json`, type-checked there). The input path changed, so by the table in [security-audit.md](security-audit.md) this release is a major one: changes-only scans of B (from `082d24d`) and D are needed. The PR's quick audit (2026-12-23 00:42-00:50 UTC; `origin/main` `7ccce66`..`6f8f841`; clang on the changed files, and `/security-review` with 1 agent, about 0.15M subagent tokens; 5-hour window 24% → 31%, weekly 4% → 4%, the session's code review and builds included) found SEC-075 to SEC-083: 075 to 077 are in the new code and fixed before the merge; 078 is in the new code and accepted (Info); 079 to 083 are older. PR #304 (2026-12-23) fixes 079 to 083: area B (`Sender`, `Clipboard`, `PasteRules`) and area D (`Ui`'s `SendMacro`, the new `tests/ClipboardTests.cpp`); the same scans, from the same commits, cover it if they run after it's merged. Its quick audit (clang on the changed files, and `/security-review` with 1 agent, about 0.17M subagent tokens, recorded 2026-12-23 14:28 UTC; `origin/main` `f6d7934`..`4445b4d`; usage windows not noted) found nothing. It noted one harmless leftover, not changed: a macro started in the few frames between `Sender::Stop` and the end of the drawing is never sent, and stays in memory until the DLL is unloaded. Its code review (high) found two things, both fixed on the branch: the stop signal at unload, and test runs sharing the test clipboard. **The rest of what's merged since** (added 2026-12-24): *Area A:* PR #289 (a chain's `"note"` read from `macros.json` and import files, no random line in chains: `MacroTree`, `Exchange`; no quick audit), PR #296 (`MacroTree`'s list of saved fields for the JSON Schema, and the schema check in `tools/` and CI; no quick audit), PR #299 (**share codes**, a new untrusted input: `ShareCode`, `Exchange`; quick audit found nothing), PR #309 (`Storage` picks the screenshot mode's demo folder, local builds only; quick audit with #310 found nothing) and PR #311 (reports from the game: `ReportForm`, `Storage::OpenReportForm`; quick audit found nothing). *Area B:* PR #272 (`Hotkeys` counts the mouse presses and Escapes that reach the hook; no quick audit), besides #290 and #304. *Area D only:* PRs #270, #288, #307, #317 and #319 (no quick audit), #310, #312 (the special character window and its font) and #315 (Preview's look) (quick audits found nothing), and the PR that builds the licence notices in (`Ui`, the `.rc`). **Owner's decisions (2026-12-23), for this release:** changes-only scans of B (from `082d24d`, high), A (from `082d24d`, high, with `ReportForm` and `Storage::OpenReportForm`) and D (from `082d24d`, medium, since its change is large), all on one commit after the last code PR. **Area C is skipped again:** its only change since its last scan (`a5730ea`) is still PR #186's SPDX licence comment line. **The scans (2026-12-24, all at `11a9624`):** area B's, area A's and area D's found nothing, so A, B and D are covered at `11a9624` and, with C skipped, the full audit for this release is complete and no finding is open. Every changed code file was in one of the three scans; the changed data files (`tests/samples/`, `localization/`, `packs/`, the font and its licences) weren't. Released as 2026.12.24.1435 (2026-12-24, commit `728260e`): the only addon code changed after the scans is `Version.h`, and the workflow's path list (PR #326) wasn't scanned again. The next release's scans start from `11a9624`.

**The release after 2026.12.24.1435** (scheduled macros): PRs #331 and #333 add two untrusted inputs, the `"scheduled"` section of `macros.json`, exports and share codes (format 3) and `"scheduled_boxes"` in `settings.json`, so by the table in [security-audit.md](security-audit.md) it's a major release and needs the full audit since `11a9624`. **Owner's decisions (2026-12-26):** changes-only scans of A and D, one after the other in one session. Area B gets no scan of its own: its only change is `ChatWait.h`'s two new `ESource` values and a comment, scanned with D, where its callers are. **Area C is skipped again:** its only change since its last scan (`a5730ea`) is still PR #186's SPDX licence comment line. **The scans (2026-12-26, both at `cc37d73`):** area A's and area D's found nothing, so A, B and D are covered at `cc37d73` and, with C skipped, the full audit for this release is complete and no finding is open. The changed data files (`tests/samples/`, `localization/`, `tools/meta_pack/`'s texts) weren't scanned. Released as 2026.12.26.0130 (2026-12-26, commit `2bddd0b`): the only addon code changed after the scans is `Version.h`. **VirusTotal:** 1 of 70 engines flagged the DLL, Microsoft's, as `Trojan:Win32/Wacatac.B!ml`, a machine learning verdict; the five releases before it had none. It's likely a false positive, though that isn't proven: GitHub built the DLL from the merged code, the published file is the one that was scanned, and the scans above found nothing. **Owner's decision (2026-12-26):** it stays a full release, with a note in the release text, and the owner reports the file to Microsoft. The next release's scans start from `cc37d73`. **Microsoft's answer (2026-12-26):** not malware, detection removed: a false positive (submission `0a331578-168e-4e17-94ee-e52024c0c912`; the record is in [virustotal.md](virustotal.md), "Past flags").

**The release after 2026.12.26.0130** (Get packs): the macro pack library's list, ratings, pack files and the `"pack"` mark are new untrusted inputs, so by the table in [security-audit.md](security-audit.md) it's a major release and needs the full audit since `cc37d73`, area C included. The quick audit of the window's pull request (`feature/get-packs-window`, 2026-12-26 22:00 UTC approx., `ac3bd75`..`3b1ebac`; clang on the changed files, and `/security-review` with this project's rules, by the session that wrote the code, without other agents; usage not noted) found nothing to fix. clang-tidy's one line, the padding of `PacksWindow`, is accepted with a `NOLINT`: there's one such object. **Owner's decision (2026-12-27):** the scheduled macros' sounds (todo 3h and 3i, two pull requests) ship in this same release, so its full audit waits until both are merged and covers them too: area A (`Sound`: the names in macros, exports, share codes, packs and settings, and the WAV reader; `SoundPlayer`: the player's `sounds` folder and its files, moved here from area D on 2026-12-27, owner; `Schedule`, `MacroTree`, `PackUpdate`, `tools/pack_check/`) and area D (`Ui`, `entry`). The names and the WAV files are new untrusted inputs. **Owner's decision (2026-12-28):** the audit starts once the 14 in-game checks this release waits for have been run (`docs/in-game-tests.md`, "What to run next"), and until the release only fixes go in. Areas A, C and D need a changes-only scan; area B has no change since `cc37d73`. **The scans (2026-12-28, all `cc37d73`..`9ea52a3`, each in a session of its own):** area A (high) and area C (medium) found nothing, and area D (medium) found SEC-088, in the local picture tool. Area A's session also looked at two places the notes named in `SoundPlayer`: the `sounds` folder may itself be a link, which is not a bug (only the player, or a program already running as them, can make it one; `docs/design.md` says so), and the wait at unload is SEC-087. **Owner's decisions (2026-12-28):** area D at medium effort, as for the last releases; both findings accepted. Area C's range starts at `cc37d73`, not at its last logged scan (`a5730ea`): between the two its files changed only by PR #186's SPDX comment line, skipped by the owner before. So A, C and D are covered at `9ea52a3`, B is covered at `cc37d73` and unchanged since, no finding is open, and the full audit for this release is complete. The changed data files (`tests/samples/`, `localization/`, `tools/meta_pack/`'s texts, the picture tool's scripts and sample files) weren't scanned. Released as 2026.12.28.2303 (2026-12-28, commit `69dc3d9`): the only addon code changed after the scans is `Version.h`. **VirusTotal:** 0 of 69 engines flagged the DLL. The next release's scans start from `9ea52a3`.

**The release after 2026.12.28.2303** (sharing and rating packs, schedule chains): it has new untrusted inputs, `"schedule_chain_boxes"` in `settings.json` among them, so by the table in [security-audit.md](security-audit.md) it's a major release and needs the full audit since `9ea52a3`. **Owner's decision (2026-12-30):** changes-only scans, all from `9ea52a3`, one session each in this order: area A (high), area C (medium) and area D (medium, though the area's table says low). Area B isn't scanned, because none of its files changed since `cc37d73`. Only fixes go into `main` until the release. **The scans:** area A's (2026-12-31, at `1d6beb7`) found nothing; its session found SEC-091 by its own reading. The owner chose to fix it before the release (2026-12-31), in PR #451, and a scan of that fix (medium, `1d6beb7`..`7ab941f`) found nothing. So A is covered at `7ab941f`. Area C's (2026-12-31, at `c9ff301`) found nothing, and neither did its session's own reading of the changed pack library code, so C is covered at `c9ff301`. Area D's (2026-12-31, at `ffadf83`) found nothing, and neither did its session's own reading of the changed code (the open boxes, the open boxes of schedule chains, the boxes' places, **Go to stage** and the window to share a pack above all), so D is covered at `ffadf83`. **The audit is complete:** every area is covered for the release and no finding is open, as long as no code changes before it; a fix that does needs a scan of that change. The changed data files (`tests/samples/`, and the picture tool's scripts and sample files) weren't scanned. The quick audit of schedule chains' third pull request (`feature/schedule-chains-box`, 2026-12-30 05:35 UTC approx., `974e50f`..`05858e1`; clang on the changed files, and `/security-review` with this project's rules by one agent that hadn't written the code, reading only; usage about 234,000 tokens) found nothing to fix. It read `src/`, `en.json` and the picture tool's code, not the new tests, the other languages' texts or the picture scripts. Released as 2026.12.31.0551 (2026-12-31, commit `535b846`): the only addon code changed after the scans is `Version.h`. **VirusTotal:** 0 of 70 engines flagged the DLL. The next release's scans start from `ffadf83`.

**The release after 2026.12.31.0551** (the undo crash only): it's made on `feature/undo-crash-release`, from the tag 2026.12.31.0551 (`535b846`), so that the button boxes in `main` aren't in it. The only addon code changed is `Ui.cpp` (area D): the fix for SEC-093 and SEC-094, line for line as in PR #465. It changes no untrusted input and not the input path, so by the table in [security-audit.md](security-audit.md) it needs the quick audit. **The quick audit** (2026-12-31 23:58 UTC approx., `535b846`..`acc8287`; clang on the changed files, and a review of the diff with this project's rules, by the session that made the branch, without other agents; usage not noted) found nothing to fix. The review also checked that every text and number box in `Ui.cpp` goes through the undo check. **The button boxes aren't covered by it:** they're a new untrusted input, so the release that has them still needs the full audit, with scans from `ffadf83`. **Released** as 2027.01.01.0000 (2027-01-01 00:56 UTC, tag on `74e80b2`, build 00:45 UTC), with in-game check AK6 not run (owner's OK). VirusTotal: 1 of 63 engines flagged the DLL, Microsoft (`Trojan:Win32/Wacatac.B!ml`); SHA-256 `1dac640706c0f31606f3ded6769a09bdc41c4026a25c628286f865a9dbb4a57f`. Microsoft answered on 2027-01-01 that it isn't malware and removed the detection; a new VirusTotal scan that day had 0 of 64 ([virustotal.md](virustotal.md), "Past flags").

**The release after 2027.01.01.0000** (custom colours): a colour key `rgb-3fa9f5` is now read from `macros.json`, import files and packs, and from the button boxes and `"recent_colours"` in `settings.json`. They are untrusted inputs, so by the table in [security-audit.md](security-audit.md) the release is a major one and needs the full audit (changes only), as the button boxes already do. **The quick audit** of custom colours (2027-01-01 22:00 UTC approx., `2ecec28`..`22ddea1`; clang on all files, and a review of the diff with this project's rules, by the session that wrote the code, without other agents; usage not noted) found nothing to fix. An earlier clang run had found three narrowing conversions in `CustomColour.cpp`, made explicit in `22ddea1`. The review followed each key from its file to where it's drawn: only `rgb-` and six of `0-9a-f` counts, the recent colours stop at 8 kept and 100 looked at, and the picker's text and number boxes go through the undo check (SEC-093, SEC-094). **The quick audit** of the Hotkeys window (PR #481, 2027-01-02 01:23 UTC; clang on the changed files, and a review of the diff with this project's rules, by the session that wrote the code, without other agents; usage not noted) found nothing to fix. It adds to area D only, and no untrusted input: the window reads the library, the key files and the Windows shortcut answers that were already read. The review checked that names and keybinds from files are only drawn as text, never as a format or an ImGui id, that the copied text has no whisper name, and that nothing in the window sends, presses a key or changes a macro. **The full audit** (owner's go-ahead, 2027-01-02): changes-only scans, one session per area, one after the other: area B (high), then area A, then area D. Only fixes go into `main` until the release. The owner also decided that the new in-game checks can wait until after it, so this code hasn't been tried in the game. Area C gets no scan: its own files (`Http`, `MapNames`, `MapCatalog`, `PackFetch`, `PackLibrary`, `Sha256`) have no changes since its last scan (`c9ff301`); the pack parts of `Ui.cpp` are checked with area D. **Area B's scan** (2027-01-02, `cc37d73`..`25652b0`; the clang part is CI's "Clang audit" on PR #484's last commit, `1c17c1c`, whose files are the same as `4fdc8a0`'s, clean) found SEC-095. The owner chose to fix it and SEC-096 (below) before the release (PR #488). The fix of SEC-095 changes `ChatLine.cpp`, so that change was scanned too (`25652b0`..`a75a0fa`, nothing found): **area B is covered up to `a75a0fa`**. SEC-096's is in area D's file, whose scan covers it. The session also read the whole change against the input safety rules, and found nothing else in area B's files: no new `SendInput`, every check before the Ctrl+V is as it was, the squad broadcast box still opens only with a bound key and only for the commander or a player who ticked the lieutenant setting (never saved), a pasted broadcast can't start with `/` after its subgroup, a placeholder's value can't make a subgroup or a command, and a line that can't be broadcast goes to squad chat without its subgroup. A file, a pack or a pasted list can have a broadcast line, as before, but its preview didn't say it's a broadcast: SEC-096 (older, in `Ui.cpp`). **Known and not tested:** what the broadcast key does for a player who ticked the setting but is no lieutenant. If it opened ordinary chat, the line would go to the channel chat is on (`docs/design.md`, "Broadcast as a lieutenant"; in-game check E5). **Area A's scan** (2027-01-02, `7ab941f`..`2cdae94`, high; clang-tidy and clangd clean on the files SEC-097's fix changed, and CI's "Clang audit" on PR #484's last commit for the rest) found nothing. The session's own reading found SEC-097 before the scan. The owner chose to fix it before the release (PR #489), and the scan includes the fix: **area A is covered up to `2cdae94`**. The fix also changes `Ui.cpp`, which area D's scan covers. The reading followed button boxes, symbols, colour keys and pasted lists from the file or the text to where they're used: ids, counts, sizes and places are bounded, and lists of about 260 KB, made to be slow, are read in under 20 ms. `SavedPlace.h` is new, and now in area A's row of the table. **Area D's scan** (2027-01-02, `ffadf83`..`75c8740`, medium; the clang part is CI's "Clang audit" on PR #489's last commit, `8fdbbc5`, whose files are the same as `75c8740`'s, clean) found nothing. The session's own reading found SEC-098 (Low, in the new **Hotkeys** window), fixed in PR #490. The range has the undo fix of 2027.01.01.0000 too (SEC-093, SEC-094, through PR #465). The reading went through all of `Ui.cpp`'s changes and found nothing else: a square that's dragged past the threshold never counts as a click, also when it's let go of on itself (in a locked button box nothing can be dragged, so there that is a click); a box that opens by itself takes no clicks until it has settled (beside a button box it also opens behind our other windows), and the half second before its button works starts again when it moves or changes; a schedule's square only opens, tucks away or points out its box; pinned chains and scheduled macros in the quick menu do what their rows lower in the menu do; the text and number boxes go through the undo check or have no undo; names and keys from files are drawn as text, and are never a format or an ImGui id; the import preview says when a line is a broadcast (SEC-096), and its message checks are made again whenever the package is replaced (SEC-097); and the new caches that point into the library are built again after every change to it. **Area C** has no scan: git shows no change to its own files and tests since its last scan (`c9ff301`), and the 61 functions of `Ui.cpp` with "Pack" in their name (**Get packs**, "Update a pack", sharing) are the same as then. What changed in the Import window, which pack imports use too, was read with area D: **area C is covered**. So every area has been scanned or checked for this release, at `75c8740` at the latest, and no finding is open. SEC-098's fix (`2055f02` and `5130139`: `HotkeyList.*`, its test and a few lines of `Ui.cpp`, all area D) came after that scan and got its own: medium, `75c8740`..`ebd2d6d`, no findings (the clang part: CI's "Clang audit" on PR #490, clean). **The full audit for this release is complete, up to `ebd2d6d`.** Code that changes after that needs the audit its area asks for. The changed data files (`localization/`, `tests/samples/`, `tools/meta_pack/`'s texts, the fonts, the picture tool's scripts and sample files) weren't scanned. **Released** as 2027.01.02.1817 (2027-01-02 18:57 UTC, tag on `655b58e`, build 18:50 UTC): the only addon code changed after the scans is `Version.h`. The new in-game checks weren't run first (owner's decision, 2027-01-02). VirusTotal: 1 of 70 engines flagged the DLL, Microsoft (`Trojan:Win32/Wacatac.B!ml`); SHA-256 `30efd00896a9b291bfd5e50e7fcf019f6d69a90785bae8aeb2e55d9be0305e5c`. It's likely a false positive, as the same detection was for 2026.12.26.0130 and 2027.01.01.0000, though that isn't proven; the owner reported it to Microsoft ([virustotal.md](virustotal.md), "Past flags"). The next release's scans start from `ebd2d6d`.

## Tuning decisions (checks turned off)

Checks turned off in `.clang-tidy` because they only produced noise here. They're kept here so
the decision can be revisited.

| Decided (UTC) | Check | Hits | Reason |
|---|---|---|---|
| 2026-11-21 19:55 (approx.) | `bugprone-easily-swappable-parameters` | many | Flags every function with two string parameters |
| 2026-11-21 19:55 (approx.) | `bugprone-implicit-widening-of-multiplication-result` | 3 | Our size constants (`4 * 1024 * 1024`) |
| 2026-11-21 19:55 (approx.) | `clang-analyzer-optin.core.EnumCastOutOfRange` | 2 | Inside Microsoft's `<filesystem>` header |
| 2026-11-21 20:10 (approx.) | `bugprone-signed-bitwise` | 55 | Win32 and ImGui flags are signed ints combined with `\|` |
| 2026-11-21 20:10 (approx.) | `bugprone-throwing-static-initialization` | 18 | File-level containers and colours; their constructors don't throw in practice |
| 2026-12-17 03:55 | clangd `--check`'s per-location self-tests (`--check-locations=false` in `run_audit.ps1`) | 0 (always left out as `tweak:` lines) | About 10 minutes on `Ui.cpp`, so CI's audit passed its 30-minute limit (PR #255); clangd still parses every file and reports its errors |

## Adding a finding

Give it the next `SEC-` number, a row in the summary and an entry below with: when it was found
(UTC) and by what (`run_audit.ps1`, claude-security, `/security-review`, a report), the
severity, where, what's wrong, the decision with its date, and the status. When it's fixed,
name the PR, the commit and the first build; when a release ships it, add the release version.
