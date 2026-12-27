# Sounds for Scheduled Macros Implementation Plan (todo 3h and 3i)

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [x]`) syntax for tracking.

**Goal:** Each scheduled macro can have its own sound, or none, with a default for all of them in General.

**Architecture:** `Sound` holds every rule (names, the choice, the WAV reader, the volume) without Nexus, ImGui or
windows.h. `SoundPlayer` does all slow work on one thread of its own: files, the registry, `waveOut`. `Ui.cpp` draws
the choices and only posts "play", "stop" and "list again".

**Tech Stack:** C++17, MSVC, `waveOut` (`winmm.lib`), nlohmann json, Dear ImGui 1.80.

**Spec:** `docs/design.md`, "Sounds for scheduled macros".

**Two pull requests**, one straight after the other, both on Opus, no release between them:

| PR | Branch | Tasks | Players see |
|---|---|---|---|
| 1 | `feature/scheduled-sounds` | 1 to 7 | The default, a macro's own choice, Windows' sounds, **Play**, the volume |
| 2 | `feature/scheduled-sound-files` | 8 to 10 | Their own WAV files |

They ship in the same release as Get packs (owner, 2026-12-27): both PRs, fixes from the in-game checks, one full
audit since `cc37d73`, then the Rel release.

## Global Constraints

- x64, C++17, builds with v143 and v145. ImGui stays 1.80. No new submodule. Only new library: `winmm.lib`.
- None of the input path's files change. A sound never sends, starts or skips a turn.
- Nothing on the render thread touches the disk or the registry, or waits.
- A name from a macro never becomes a path: Windows' eight come from a fixed table, a `file:` name is only looked up in a list.
- Limits: PCM, 16 or 24 bit, 1 or 2 channels, 8,000 to 96,000 Hz, 10 seconds, 6 MB (6,291,456 bytes), a file name of 120 bytes.
- Saved: `"sound"` in `schedule`, `"scheduled_sound_name"`, `"scheduled_sound_volume"`. Additive: `MacroTree::kFormatVersion` stays 3.
- Not behind Advanced options. Everything works the same with the box off and on.
- Every text goes through `T`, `TX` or `TR`; `tools\localization.ps1 -Write`, then German, French and Spanish in the same PR.
- `Ui.cpp`: sizes through `Px()` or measured text. A file's name is shown only as a `%s` argument or through `LabelText::Label`.
- New files start with `SPDX-License-Identifier: LGPL-3.0-only` and go into the `.vcxproj`, `tools/run_tests.ps1`,
  `tests/TestMain.cpp`, and `chains-scheduled.md` in `.claude/rules/` (entry and `paths:`).
- "The tests" are `tools\run_tests.ps1`; exit code 0. Throwaway programs only under this checkout's `build\`.

## Review Focus

What the design implies but doesn't say, most likely first. Each has a test in the task named.

1. **A pack's update changes a macro's times after the player picked a sound for it.** Today the whole schedule is
   replaced, so their sound would be lost. It must stay (task 6).
2. **No sound device, or a headset unplugged while a sound plays.** Windows may then never report the end. **Stop** must turn
   back into **Play**, the next sound must play, and unloading must not hang (task 3).
3. **Two macros due together, the first one's sound off or missing.** Off: the second is heard, since silence isn't a sound.
   Missing: Windows' default plays for the first, and the second adds none (tasks 1 and 3).
4. **The player's own default sound in Windows is outside our limits** (long, compressed, a bare file name). Windows plays it
   with `MessageBeep`, except at volume 0, when nothing may be heard (task 3).
5. **Unloading in the middle of a sound, or with one waiting.** It ends at once and nothing waiting is played (task 3).

## Decisions this plan adds to the design

Small ones, Claude's calls. PR 1 writes them into `docs/design.md`.

- **Pack updates:** a sound counts like the cooldown. The pack's new one goes in only if the player still has the pack's old
  one. New times never replace the player's sound. A changed sound alone is an update too.
- **Packs:** a sound from a newer version is refused, like a kind of schedule from a newer version (not cleaned out silently).
- **Play is greyed together with the list** on a macro whose box isn't ticked. General's never is.
- **Use General's** also forgets the sound that was picked. Unticking doesn't.
- **A new volume counts from the next sound.** It's saved when the slider is let go.
- **Import preview:** also "no sound" for a macro that turned it off. Nothing is added for "as in General".
- **`"scheduled_sound"` moves** from `ScheduleBoxes` to `Sound` in the code. The setting's name and meaning stay.
- **A WAV with over 1,000 chunks is damaged:** 6 MB of empty ones would be 780,000 reads.
- **A sound ends for us 2 seconds after its length**, whatever the device says.
- **If Windows' default sound isn't a full path in the registry,** `MessageBeep` plays it.

## Files

| File | What it does | PR |
|---|---|---|
| `src/Sound.*`, `tests/SoundTests.cpp` | Names, the choice, `Resolve`, the one-second rule, the WAV reader, the volume, texts | 1, 2 |
| `src/SoundPlayer.*`, `tests/SoundPlayerTests.cpp` | The thread: lists, reads and plays | 1, 2 |
| `src/Schedule.*`, `src/MacroTree.cpp` | `"sound"` read, kept and written, with its own warning | 1 |
| `src/ScheduleBoxes.*`, `src/ScreenshotMode.cpp` | The setting moves to `Sound` | 1 |
| `src/PackUpdate.*`, `tools/pack_check/*` | A pack's sound | 1 |
| `src/Ui.cpp`, `src/entry.cpp` | General's settings, the macro's row, the import preview, the box; `Shutdown` | 1, 2 |
| `docs/macros.schema.json`, `tests/samples/` | The new field | 1 |

---

# Pull request 1: the choice

### Task 1: The choice and its saved form

**Files:** Create `src/Sound.h/.cpp`, `tests/SoundTests.cpp`. Modify `src/Schedule.*`, `src/MacroTree.cpp`, `src/ScheduleBoxes.*`,
`src/ScreenshotMode.cpp`, `docs/macros.schema.json`, `tests/{Schedule,Scheduled,ScheduleBoxes,Schema,Exchange,ShareCode}Tests.cpp`, `tests/samples/`,
`tools/pack_check/build.ps1` (`Sound` in its list).

**Interfaces, produces:**

```cpp
namespace Sound
{
    constexpr const char* kField = "sound"; // in "schedule"
    constexpr const char *kOff = "off", *kDefault = "default", *kWindows = "windows", *kFilePrefix = "file:";
    constexpr size_t kMaxIdLen = 32, kMaxFileName = 120;
    struct WindowsSound { const char* Id; const char* Label; const char* File; }; // Label: TX
    const std::vector<WindowsSound>& WindowsSounds(); // the design's eight, in its order

    bool ValidName(const std::string& aName); // windows, one of the eight, a newer id, "file:x.wav"; never off or default
    bool IsFile(const std::string& aName);
    bool IsNewer(const std::string& aName);

    enum class EUse : uint8_t { AsGeneral, On, Off };
    struct Choice { EUse Use = EUse::AsGeneral; std::string Name = kDefault; }; // Off keeps Name in memory only
    bool   Same(const Choice& aA, const Choice& aB); // as they're saved
    Choice FromJson(const nlohmann::json& aValue, bool& aProblem); // untrusted
    nlohmann::json ToJson(const Choice& aChoice);                  // null for AsGeneral

    constexpr const char *kOnSetting = "scheduled_sound", *kNameSetting = "scheduled_sound_name", *kVolumeSetting = "scheduled_sound_volume";
    struct General { bool On = false; std::string Name = kWindows; int Volume = 100; };
    General FromSettings(const nlohmann::json& aSettings);

    std::string Resolve(const Choice& aChoice, const General& aGeneral); // what to play; empty: nothing (off, or volume 0)
    class Spacing { public: bool Allow(double aNow); }; // false within 1 second of the last one it allowed
}
```

`Schedule::Setting` gets `Sound::Choice Sound`. `Schedule::FromJson(aJson, bool* aProblem = nullptr, bool* aSoundProblem = nullptr)`.

- [x] **Step 1: Write the failing tests.**

```cpp
// SoundTests
for (const char* ok : {"windows", "chimes", "bell_2", "file:horn.wav", "file:Hörn 1.WAV"}) CHECK(ValidName(ok));
for (const char* bad : {"", "off", "default", "Chimes", "a b", "file:", "file:.wav", "file:horn.mp3", "file:..\\horn.wav", "file:a/b.wav",
                        "file:\\\\host\\s.wav", "file:C:horn.wav", "file:a\n.wav", "file:\xFF.wav"}) CHECK(!ValidName(bad));
CHECK(ValidName(std::string(32, 'a')) && !ValidName(std::string(33, 'a')));
CHECK(ValidName("file:" + std::string(116, 'a') + ".wav") && !ValidName("file:" + std::string(117, 'a') + ".wav"));
// Read and written again: the same; as in General writes nothing; 7, null, {}, [] and "file:../x.wav" are a problem.
// Resolve: every state with General on and off; On + default follows General.Name also while General.On is false.
CHECK(Resolve({EUse::AsGeneral, kDefault}, {false, "tada", 100}).empty() && Resolve({EUse::On, kDefault}, {false, "tada", 100}) == "tada");
CHECK(Resolve({EUse::On, "ding"}, {true, "tada", 0}).empty());
CHECK(s.Allow(10.0) && !s.Allow(10.9) && s.Allow(11.0) && !s.Allow(11.5)); // from the last one allowed
// Settings: wrong types, "off", "default", -1, 101, 50.5 and a huge number give windows and 100.
// ScheduleTests
CHECK(SameTimes(every, withSound));                       // a changed sound never ends a run
CHECK(FromJson(everyWithBadSound, &p, &sp).IsSet() && !p && sp);
// ScheduledTests: a bad sound gives one warning, the schedule stays, and nothing of it is written back. "bell" is kept as written.
// A sound on an unknown kind stays in Extra. HasNewerData is true for "bell". Duplicate and CopyToScheduled keep the choice.
// ScheduleBoxesTests: Sync after a changed sound keeps Begun, Turns and State, and gives no event.
```

- [x] **Step 2: Run the tests.** Expected: fails (`Sound.h`).
- [x] **Step 3: Implement.** `"sound"` joins `Schedule::Fields()`. The tests that used it as an unknown field use `"glow"` instead.
  The warning: `TR("Macro \"%s\": its sound isn't valid and was removed. It uses the one from the settings.")`.
- [x] **Step 4: The schema:** `sound` in `scheduleTimes`, its `examples` the ids, checked against `WindowsSounds()` in `SchemaTests`. Samples:
  `FillLibrary` gets an id and a `file:` one; bad: `schedule_sound_path.json`, `schedule_sound_not_text.json`.
- [x] **Step 5: Run the tests.** Expected: pass. **Commit** "Give a schedule a sound of its own".

### Task 2: The WAV reader and the volume

**Files:** Modify `src/Sound.*`, `tests/SoundTests.cpp`.

**Interfaces, produces:**

```cpp
enum class EProblem : uint8_t { None, NotFound, CantOpen, TooBig, NotWav, Format, Channels, Rate, TooLong, Damaged, Newer };
struct Check  { EProblem Problem = EProblem::None; int Seconds = 0; bool Ok() const; }; // Seconds: TooLong, rounded up
struct Format { uint16_t Channels = 0, Bits = 0; uint32_t Rate = 0; uint64_t DataAt = 0, Frames = 0; };
using ReadAt = std::function<bool(uint64_t aOffset, void* aOut, size_t aBytes)>; // false: not all of it
Check ReadFormat(const ReadAt& aRead, uint64_t aFileSize, Format& aOut); // only the headers
struct Wave { int Channels = 0, Rate = 0; std::vector<int16_t> Samples; };
Check ReadWave(const std::vector<uint8_t>& aFile, Wave& aOut);
int16_t To16(int32_t a24);                  // rounded, never past the ends
int16_t AtVolume(int16_t aSample, int aPercent); // squared: 50 is a quarter
void  SetVolume(Wave& aWave, int aPercent);
std::string Why(const Check& aCheck);       // the reason, one sentence each (TR)
```

- [x] **Step 1: Write the failing tests,** with a builder that makes a WAV from parts: every limit on both sides (7,999, 8,000, 96,000 and 96,001 Hz;
  exactly 10 s and one frame more; 6,291,456 bytes and one more; 0 to 3 channels; 8, 16, 24 and 32 bit); tags 1, 2, 3, the extensible
  form with the PCM and the float subtype; a file cut at every length of its header (never `Ok`, never a read past the end); chunk and
  `data` sizes `0xFFFFFFFF`, `0xFFFFFFF8` and 0; an odd-sized chunk; chunks before and after `data`; no `fmt `; no `data`; `data` before `fmt `;
  a frame size that doesn't match; 1,000 and 1,001 chunks; half a frame at the end is left out.

```cpp
CHECK(To16(0x7FFFFF) == 32767 && To16(0x000080) == 1 && To16(0x00007F) == 0 && To16(0x800000) == -32768); // 24 bit, rounded
CHECK(AtVolume(32767, 100) == 32767 && AtVolume(-32768, 50) == -8192 && AtVolume(20000, 0) == 0);
// Windows' own eight: Ok, when the file is there.
```

- [x] **Step 2: Run the tests.** Expected: fails (`ReadFormat`).
- [x] **Step 3: Implement.** One walk over the chunks for both functions, positions in 64 bits. The checks in this order: size, `RIFF`/`WAVE`,
  format, channels, rate, damaged, length.
- [x] **Step 4: Run the tests.** Expected: pass. **Commit** "Read WAV files within limits".

### Task 3: The player

**Files:** Create `src/SoundPlayer.h/.cpp`, `tests/SoundPlayerTests.cpp`. Modify `src/entry.cpp`, the `.vcxproj` (`winmm.lib`).

**Interfaces, produces:**

```cpp
namespace Sound { struct Entry { std::string Name; Check State; }; struct List { std::vector<Entry> Items; const Entry* Find(const std::string&) const; }; }
namespace SoundPlayer // no ImGui; the log goes through a function, so the tests can run it
{
    uint64_t Play(const std::string& aName, int aVolume); // its number, never 0; replaces what plays or waits
    void     Stop();
    uint64_t Playing();                             // the number that waits or plays; 0: none
    void     Refresh();                             // read the list again
    std::shared_ptr<const Sound::List> Listed();    // the last one read; null: none yet
    void     Shutdown();                            // a later Play starts again
    struct Parts // tests only: what's outside. A null member: the real one
    {
        std::function<Sound::Check(const std::string&, Sound::Wave&)> Load; // "windows" too: Ok without samples is turned off in Windows
        std::function<bool(const Sound::Wave&, void* aWakeEvent)> Start;    // false: no device
        std::function<bool()> Done;
        std::function<void()> Close, Beep;
        std::function<void(const std::string&)> Log;
    };
    void SetParts(Parts aParts);
}
```

- [x] **Step 1: Write the failing tests** with made-up parts: a played sound ends and closes the device; a second `Play` replaces the first;
  of three quick ones only the last is loaded; `Stop`; `Playing` is set as soon as `Play` returns; a missing sound plays `windows` with one log line,
  and none the second time; `windows` that can't be read beeps; turned off in Windows: neither sound nor beep; volume 0: nothing at all; `Start` false: `Playing`
  is 0 again and the next one is tried; `Done` never true with a 0.1 s sound: over within 3 s; `Shutdown` during a 10 s sound: under 500 ms, and the waiting one isn't loaded.
- [x] **Step 2: Run the tests.** Expected: fails (`SoundPlayer.h`).
- [x] **Step 3: Implement.** One Win32 event wakes the thread, for a new ask and as `waveOutOpen`'s `CALLBACK_EVENT`. While playing it waits for the length
  plus 2 seconds at most. Close is always `waveOutReset`, `waveOutUnprepareHeader`, `waveOutClose`. Files: `CreateFileW` with `FILE_SHARE_READ`, ordinary
  disk files only, the size checked before reading. The eight: `GetSystemWindowsDirectoryW` + `\Media\` + the table's file. `windows`: the default value of
  `HKCU\AppEvents\Schemes\Apps\.Default\.Default\.Current`, variables expanded; empty means turned off.
  The list in this PR is `windows` and the eight that are there; a `file:` name isn't in it, so it's `NotFound`.
- [x] **Step 4: `entry.cpp`:** `SoundPlayer::Shutdown()` right after `Ui::Shutdown()`.
- [x] **Step 5: Run the tests** (three times: they use time) and build Release. Listen once with a small program under `build\`. **Commit** "Play sounds on a thread of their own".

### Task 4: General's settings, and the box plays

**Files:** Modify `src/Ui.cpp`, `src/Sound.*` (texts), `tests/SoundTests.cpp`.

**Interfaces, produces:** `Sound::Label(name)`: "Chimes", "horn.wav", "Windows' default sound", "from a newer version". `Sound::Title(name, const List*)`: the same with
"(not found)" or "(can't be used)"; a null list adds nothing. In `Ui.cpp`: `bool DrawSoundPicker(const char* aId, std::string& aName, bool aWithDefault, bool aOn)`,
the list with its **Play**, used by both places.

- [x] **Step 1: Write the failing tests** for `Label` and `Title`. Run: fails.
- [x] **Step 2: Implement** them, and in `Ui.cpp`: `Sound::General s_Sound` in place of `s_BoxSound`; `DrawScheduledSoundOption` with the box, **Default sound**, **Play** or
  **Stop**, and **Volume** (0 to 100%, never typed). Opening a list calls `Refresh`; so does the first look at a chosen sound. A missing one is yellow, with the reason and
  "Windows' default sound plays instead." on hover. **Play** at volume 0 is greyed: "The volume is 0."
- [x] **Step 3: The box** (`DrawBox`): on an alert, `Resolve` the macro's choice as it is now, then `Spacing::Allow`, then `SoundPlayer::Play`. `MessageBeep` goes from `Ui.cpp`.
- [x] **Step 4: The help text:** the default for every scheduled macro; its own choice in its **Schedule** section; 0 silences all; the game's sound sliders don't change it, the game's place in Windows' volume mixer does.
- [x] **Step 5: Tests and Release build. Commit** "Choose the scheduled macros' default sound and its volume".

### Task 5: A macro's own sound, and the import preview

**Files:** Modify `src/Ui.cpp`, `src/Sound.*`, `tests/SoundTests.cpp`.

**Interfaces, produces:** `Sound::PreviewText(choice, const List*)`: empty (as in General), "no sound", "sound: Default", "sound: Chimes", "sound: horn.wav, not on this PC".

- [x] **Step 1: Write the failing tests** for `PreviewText`. Run: fails. Implement.
- [x] **Step 2: The row** `DrawScheduleSound(Node&)`, after the schedule in words, only while the schedule `IsSet`: the box, the list starting with **Default (<General's>)**, **Play**, then grey "as in General" or
  **Use General's**. It wraps with `UiFont::Row`. Every change goes through `MarkDirty()`. The states are the design's table.
- [x] **Step 3: The import preview** (`DrawPlanItems`): the text after the schedule, yellow when it's not on this PC.
- [x] **Step 4: Tests and Release build. Commit** "Give each scheduled macro a sound choice".

### Task 6: Packs

**Files:** Modify `src/PackUpdate.*`, `src/Ui.cpp` (the row's tooltip), `tools/pack_check/PackCheck.cpp`, `tests/{PackUpdate,PackCheck}Tests.cpp`.

- [x] **Step 1: Write the failing tests.** Updates: new times and the player's own sound: the times change, the sound stays. The pack's new sound: taken when the player's is the pack's old one, else not. Only the sound changed:
  still an update. `PackCheck`: `chimes`, `off` and `default` pass and are in the file it writes; `file:horn.wav` is refused with "nobody else has it"; `bell` with "newer version"; checking again changes nothing.
- [x] **Step 2: Run them.** Expected: fails. **Step 3: Implement** `Row::TakeSound`, compared with `Sound::Same`, and "Its sound changes too: %s" in the tooltip.
- [x] **Step 4: The tests and `tools\pack_check\build.ps1 -Test`.** Expected: pass. **Commit** "Keep the player's sound when a pack is updated".

### Task 7: Texts, docs and the pull request

- [x] **Step 1: Translate** the new texts.
- [x] **Step 2: The wiki:** `Scheduled-Macros` ("A sound when it's time": both places, the three states, the list, the volume, what plays for a missing one, sharing), `Files-and-Data` (settings), `Import-and-Export` and `Share-Codes` if they list what a scheduled macro carries.
- [x] **Step 3: In-game checks,** session AV: AV12 rewritten with a re-test label; new AV22 to AV26: a macro's own sound and its three states; two boxes due together; volume 0 and the mixer; a restart and an import with sounds; unloading during **Play**.
  **Screenshots:** #113 rewritten, #106 gets the new row, new #117 `scheduled-sound-macro.png`.
- [x] **Step 4: Docs:** `docs/design.md` (built; this plan's decisions; the owner's 2026-12-27 decision), `CHANGELOG.md`, `docs/security-review.md` (the WAV files, the names), `docs/security-audit.md` (`Sound` area A, `SoundPlayer` area D), `docs/security-findings.md` (the next release's
  audit covers both), `docs/performance.md` if a rule needs it, `.claude/rules/`. `docs/todo.md` stays as it is.
- [x] **Step 5: Verify:** the tests, `run_audit.ps1 -Changed -Tests`, the Release build with 0 new warnings. Ask the owner about code review and quick audit.
- [x] **Step 6: Open the PR** with the wiki, saved files (additive), render-thread budget, Advanced options, code review and audit lines. Fill in "For pull request 2" below.

---

# Pull request 2: your own files

### Task 8: The `sounds` folder in the list

**Files:** Modify `src/SoundPlayer.*`, `src/Sound.*`, `src/Storage.*` (`SoundsDir()`, `OpenSoundsFolder()`), their tests.

- [x] **Step 1: Write the failing tests,** on a folder under `build\`: A to Z without regard to case; no subfolders, links or other endings; 200 files at most; a name over 120 bytes is listed with its reason
  (new `EProblem::NameTooLong`); each unusable file has its reason; `file:HORN.wav` finds `horn.wav`; a name that isn't in the list opens nothing.
- [x] **Step 2: Implement.** The path to open is always the listed file's, never built from a macro's name; opened with `FILE_FLAG_OPEN_REPARSE_POINT`, and refused if it's a link.
- [x] **Step 3: Tests. Commit** "List the player's own sounds".

### Task 9: Your sounds in both lists

- [x] **Step 1:** **Your sounds** after Windows' ones, unusable files greyed with the reason on hover, then **Open sounds folder**, which makes the folder (on the writer thread). The rows' texts are made when the list arrives.
- [x] **Step 2: Tests and Release build. Commit** "Pick your own sound files".

### Task 10: Texts, docs and the pull request

- [x] **Step 1:** Open each link of the design's "Where to get more sounds" again and check one file of each site against the limits. Then the wiki: the folder and its limits, the sites, MP3 to WAV, "the file's name is shared, never the file"; `Files-and-Data` (`sounds\`).
- [x] **Step 2:** Translations, changelog, in-game checks, screenshots, design, security review, rules. Both todo entries move to section 7, Completed (after the merge, in a session of its own: every todo change runs on Sonnet).
- [x] **Step 3:** Verify, ask about the reviews, and open the PR as in task 7.

## For pull request 2

- **Where the list is made:** `ReadList()` in `src/SoundPlayer.cpp`, on the player's thread. Add the folder's files after Windows'
  sounds. `Load()` is the one place that turns a name into a file: for `file:`, look the name up in a list read just then, and open the
  listed file's path. Today `WindowsPath()` gives nothing for `file:`, so it's `NotFound`.
- **`class File`** in that file opens an ordinary disk file and checks its size. It doesn't refuse links yet: `FILE_FLAG_OPEN_REPARSE_POINT`
  and the attribute check are for the player's folder only, since Windows' own files may be links.
- **The folder's path** has to come in from outside, as the log does (`SetLog`, called in `entry.cpp` before `Ui::Init`): `SoundPlayer` has no Nexus dependency.
- **`Sound::List::Find` and `StateOf`** compare exactly. A `file:` name has to match without regard to case (`HORN.WAV` finds `horn.wav`), for
  every letter and not only A to Z.
- **`EProblem::NameTooLong`** is new; add its text to `Why`. A name over 120 bytes can't be saved (`ValidName`), so it can only be listed, greyed.
- **`Ui.cpp`:** `DrawSoundPicker` draws both lists: add **Your sounds** and **Open sounds folder** there, once. Its rows' texts are made while the list is open;
  with up to 200 files, make them when `SoundPlayer::Listed()` gives another list, and clip the rows. A language change has to make them again.
  `SoundList()` asks once in a session, and opening a list asks again.
- **The device part has no test** beyond listening: a small program under `build\` that plays `windows` and `chimes` and stops one in the
  middle was enough (2026-12-27: 1.45 s, 1.31 s, and `Shutdown` took 17 ms).
- **In-game checks:** AV25 covers a missing file; its steps change when files can be found. AV12's list gets longer.
- **Texts:** `Sound::Why` has every reason but the name's length, translated.

## Not in this plan

The full audit, the release, snoozing, and sounds anywhere but the scheduled macros' boxes.
