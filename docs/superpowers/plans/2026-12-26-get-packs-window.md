# Get Packs Window Implementation Plan (macro pack library, part 2)

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** A window in the addon that finds packs in the macro pack library, imports them through the
normal preview, and updates them without losing the player's own changes.

**Architecture:** The rules are in small modules without Nexus or ImGui, each with unit tests:
the list and the search (`PackLibrary`), the mark (`PackMark`), updates (`PackUpdate`) and connecting
(`PackConnect`). `PackFetch` does all downloads and parsing on one thread of its own and hands results to
the render thread. `Ui.cpp` only draws and applies.

**Tech Stack:** C++17, MSVC, WinHTTP (asynchronous), Windows CNG (SHA-256), nlohmann json, Dear ImGui 1.80.

**Spec:** `docs/design.md`, "Macro pack library": "The Get packs window", "Updates", "Connecting a folder
without a mark", "Rules for the window" and "Checks".

**Three pull requests**, each on its own branch, in its own session on Opus, in this order:

| PR | Branch | Tasks | Players see |
|---|---|---|---|
| 1 | `feature/pack-library-core` | 1 to 5 | Nothing |
| 2 | `feature/get-packs-window` | 6 to 10 | The window, **Get this pack**, the credit |
| 3 | `feature/pack-updates` | 11 to 16 | **Check for updates**, **Update...**, **Connect** |

## Global Constraints

- x64, C++17, builds with v143 and v145. ImGui stays 1.80. No new submodule.
- Nothing is sent to chat by any of this, and none of the input path's files change.
- **Render thread:** no disk, network or parsing there, and no lock held during such work. Searches and
  comparisons are kept and made again only when what they depend on changes. Closed, the window costs nothing.
- Online only: the first time the window opens in a session, **Check for updates**, **Get this pack**,
  **Update...**, and **Yes** to connecting. Never at start, never by itself.
- Built-in addresses only: `https://marthisdil.github.io/GW2_Chat_Messages_Macro_Packs/packs.json` and
  `.../ratings.json`, and
  `https://github.com/Marthisdil/GW2_Chat_Messages_Macro_Packs/releases/download/<id>-v<version>/<id>.json`.
- Limits: list and ratings 8 MB each (8,388,608 bytes), 5,000 packs, a pack 1 MB (1,048,576 bytes).
- Not behind Advanced options. Everything works the same with the box off and on.
- Every text goes through `T`, `TX` or `TR`; `tools\localization.ps1 -Write`, then German, French and Spanish in the same PR.
- `Ui.cpp`: sizes through `Px()` or measured text; names from packs only as `%s` arguments or through `LabelText::Label`.
- Every new file starts with `SPDX-License-Identifier: LGPL-3.0-only` and is added to
  `GW2_Chat_Messages.vcxproj`, `tools/run_tests.ps1` (with its test) and `tests/TestMain.cpp`.
- Test: `powershell -NoProfile -ExecutionPolicy Bypass -File tools\run_tests.ps1`, called "the tests" below.
  It must end with exit code 0. "Fails" in a first step means the build stops on the missing header or function, or
  the named `CHECK` fails.

## Review Focus

What the design implies but doesn't say, most likely first. Each has a test in the task named.

1. **The player changed the addon's language after importing.** The note's first line ("Imported ... from
   ...") is then in a language `IsSourceLine` no longer knows, and every macro would look changed by the
   player. It must still count as unchanged (task 11).
2. **The player types in the library while the update preview is open.** Ticks stay, rows follow the library,
   and nothing points at a freed item (task 12).
3. **Version 1 of our 48 packs has no mark in its file** (checked 2026-12-26). It must still work as an old
   version to compare with, while a file marked as another pack or version is refused (task 5).
4. **A pack's folder moved deep into other folders:** a new version's extra folder would be a seventh level.
   Those rows can't be ticked and say why; the rest updates (task 12).
5. **The game closes or the addon is unloaded during a download**, also one that hangs. Unloading must not
   wait for the time limit, and no WinHTTP callback may arrive after the DLL is gone (task 1).

## Decisions this plan adds to the design

Small ones, all Claude's calls. The PR that builds each one also writes it into `docs/design.md`.

- **`min_addon`:** the list now carries it for packs with scheduled macros (since 2026-12-26). **Needs a
  newer addon** shows when `export_format` is above `MacroTree::kFormatVersion` or `min_addon` is above this version.
- **Connecting comes in the third pull request**, not the second: finding the version needs the update's comparison.
- **The update has a window of its own**, not the Import window, and its button is called **Update**.
- **A new order of a chain is a row with a tick** ("new order of its macros"), so nothing changes that isn't
  listed. It's on when the player kept the old order, and not offered when they made their own.
- **A chain or folder whose whole contents go** is moved to the trash bin as one item, so it can be
  restored as one.
- **A copy put into the trash bin** has no hotkey, favourite mark or link file, so restoring it can't clash.
- **Type, language and sorting are remembered. The two ticks aren't:** otherwise the window could open
  nearly empty weeks later.
- **Closing the window cancels** a pack being fetched, so no preview pops up later. The list still finishes.
- **Whole-download limit: 60 seconds**, and 10 seconds for each step. The map names get a 30-second limit too.
- **A pack file must have at most one top item per section, a plain folder.** The library's check already makes them so.
- **A mark that isn't valid is dropped without a warning:** PackCheck refuses files with warnings.

## Files

| File | What it does | PR |
|---|---|---|
| `src/Http.*` | Whole time limit, stop, https only | 1 |
| `src/PackMark.*` | A pack's id, version, name and author: what's valid, cleaned text, JSON | 1 |
| `src/Sha256.*` | SHA-256 of a text, through Windows | 1 |
| `src/PackLibrary.*` | The list: reading it, search, filters, sorting, addresses, checking a file, settings | 1, 2 |
| `src/PackFetch.*` | The download thread and its results | 1, 3 |
| `src/MacroTree.*`, `src/Exchange.*` | The mark on folders, import and export | 2 |
| `tools/pack_check/*` | Leaves the mark out, without a word | 2 |
| `src/Ui.cpp` | The window, the import preview, entry points, the update window | 2, 3 |
| `src/PackUpdate.*` | Compare three versions, the rows, the order, applying | 3 |
| `src/PackConnect.*` | Which folders fit which pack, and which version | 3 |
| `src/ScheduleBoxes.*` | `Restart`: a box begins again where it is | 3 |

---

# Pull request 1: the list, search and downloads

### Task 1: Downloads that end in time and can be stopped

**Files:** Modify `src/Http.h`, `src/Http.cpp`, `src/MapNames.cpp`. Create `tests/HttpTests.cpp`.

**Interfaces, produces:**

```cpp
namespace Http
{
    struct Options
    {
        int    StepMs    = 3000;             // each step (connecting, one read...)
        int    TotalMs   = 30000;            // the whole download, redirects included
        size_t MaxBytes  = kDefaultMaxBytes;
        bool   HttpsOnly = false;            // refuse an http:// address
        std::function<bool()> Stopped;       // asked at least every 50 ms, on the caller's thread
    };
    // Response gets: bool Cancelled = false; (Stopped said so; Error is set too)
    Response Get(const std::string& aUrl, const Options& aOptions = {});
}
```

The old signature goes; `MapNames`' two calls pass `Stopped` = its `s_Stop`. `Http.cpp` takes the version from
`Version.h` instead of `Globals.h`, so the tests can compile it.

- [x] **Step 1: Write the failing tests** in `RunHttpTests()`, against a small Winsock server on `127.0.0.1` (port
  0, one thread, a mode per test). The test file has `#pragma comment(lib, "winhttp.lib")` and `"ws2_32.lib"`.

```cpp
CHECK(Get(ok).Body == "hello" && Get(ok).Status == 200);
CHECK(!Get(missing).Ok() && Get(missing).Status == 404);
CHECK(Get(tenBytes, max(9)).Body.size() <= 9 && !Get(tenBytes, max(9)).Ok());
CHECK(Get(tenBytes, max(10)).Ok());
CHECK(Get(redirectToOk).Body == "hello");
// One byte every 100 ms never breaks a step's limit: only TotalMs = 500 ends it.
CHECK(!drip.Ok() && !drip.Cancelled && dripMs < 3000);
// The server accepts and never answers; Stopped turns true after 200 ms, TotalMs is 60000.
CHECK(stopped.Cancelled && !stopped.Ok() && stoppedMs < 2000);
CHECK(!Get("http://127.0.0.1/", httpsOnly).Ok());   // refused before connecting: the server saw nothing
CHECK(!Get("ftp://x/").Ok() && !Get("").Ok());
```

- [x] **Step 2: Run the tests.** Expected: fails (`Http::Options`).
- [x] **Step 3: Implement with asynchronous WinHTTP** (`WINHTTP_FLAG_ASYNC`). Closing a synchronous request from
  another thread is a race by Microsoft's own documentation, so the old way can't be stopped. The rules:
  - One heap-allocated context per request holds the handle, an event, the last status and the read buffer. The
    status callback only fills it in and sets the event. `Get` waits in slices of at most 50 ms and checks
    `Stopped` and the deadline after each.
  - On every way out: close the request handle, then wait for `WINHTTP_CALLBACK_STATUS_HANDLE_CLOSING` before
    the context is freed. If it doesn't come within 5 seconds, keep the DLL loaded
    (`GetModuleHandleExW` with `GET_MODULE_HANDLE_EX_FLAG_PIN | GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS`) and leak
    the context: a late callback must never reach freed code.
  - `HANDLE_CLOSING` only comes when the handle has a context (`WINHTTP_OPTION_CONTEXT_VALUE`) and the callback
    was set with `WINHTTP_CALLBACK_FLAG_HANDLES`. `WinHttpReadData`'s count must be null in asynchronous mode.
  - The tests' server sends a big answer in pieces of 16 KB: one `send` of 300 KB stalls now and then on
    loopback, with the old synchronous client too.
  - Set `WINHTTP_OPTION_REDIRECT_POLICY` to `WINHTTP_OPTION_REDIRECT_POLICY_DISALLOW_HTTPS_TO_HTTP`. A release file
    is one redirect away, at `release-assets.githubusercontent.com`.
- [x] **Step 4: Run the tests.** Expected: pass, three times in a row (they use time).
- [x] **Step 5: Build Release** (command in `CLAUDE.md`). Expected: 0 errors, 0 new warnings.
- [x] **Step 6: Commit** "Give downloads a whole time limit and a way to stop".

### Task 2: The mark, SHA-256 and ids on any thread

**Files:** Create `src/PackMark.h/.cpp`, `src/Sha256.h/.cpp`, `tests/PackMarkTests.cpp`. Modify `src/MacroTree.cpp`
(`NewId`), `tools/pack_check/build.ps1` (add `PackMark` to its list).

**Interfaces, produces:**

```cpp
namespace PackMark
{
    constexpr int    kMaxVersion     = 999999999;
    constexpr size_t kMaxNameBytes   = 240; // 60 characters
    constexpr size_t kMaxAuthorBytes = 240;
    struct Mark { std::string Id; int Version = 0; std::string Name, Author; };
    bool ValidId(const std::string& aId);
    // Valid UTF-8 on one line without control, direction-changing and invisible characters (a
    // zero-width joiner stays: emoji need it), trimmed, at most aMaxBytes and never cut inside a character.
    std::string CleanText(const std::string& aText, size_t aMaxBytes);
    std::shared_ptr<const Mark> FromJson(const nlohmann::json& aJson); // null when id or version isn't valid
    nlohmann::json ToJson(const Mark& aMark);                          // id, version, name, author
}
namespace Sha256 { std::string Hex(const std::string& aData); } // 64 lower-case digits, "" if Windows can't
```

An id is 3 to 60 characters of `[a-z0-9]+(-[a-z0-9]+)*`, not ending in `-v` and digits, and not one of Windows'
device names (`con prn aux nul com1-9 lpt1-9`): the same rule as the packs repository's `valid_id`.

- [x] **Step 1: Write the failing tests.**

```cpp
for (const char* id : {"end-of-dragons", "abc", "a-1-b", "v2-fast"}) CHECK(ValidId(id));
for (const char* id : {"", "ab", "-abc", "abc-", "a--b", "Abc", "a_b", "../x", "abc-v2", "con", "lpt1", "a/b", "a b"}) CHECK(!ValidId(id));
CHECK(ValidId(std::string(60, 'a')) && !ValidId(std::string(61, 'a')));
CHECK(FromJson(good) && FromJson(good)->Version == 2 && FromJson(ToJson(*FromJson(good)))->Name == "End of Dragons");
CHECK(!FromJson(version(0)) && !FromJson(version(-1)) && !FromJson(version(1.5)) && !FromJson(version("2")) && !FromJson(version(1000000000)));
CHECK(!FromJson(json::array()) && !FromJson(json("x")) && !FromJson(withoutId));
CHECK(FromJson(nameIsANumber)->Name.empty());      // the id is enough
CHECK(CleanText("a\xE2\x80\xAE" "b\nc", 240) == "ab c");
CHECK(Sha256::Hex("") == "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855");
CHECK(Sha256::Hex("abc") == "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad");
// Four threads each read an export without ids 50 times, while this one adds macros to its own tree:
CHECK(everyTreeHasUniqueNonZeroIds);
```

- [x] **Step 2: Run the tests.** Expected: fails (no `PackMark.h`).
- [x] **Step 3: Implement.** `Sha256` uses `BCryptHash` with `BCRYPT_SHA256_ALG_HANDLE` and
  `#pragma comment(lib, "bcrypt.lib")`. In `Tree::NewId`, `static std::mt19937_64 rng` becomes `thread_local`:
  published packs have no ids, so reading one on the download thread asks for one per item while the render
  thread may do the same. The test can't show the old generator's race (4 runs passed with it):
  `thread_local` is right by reasoning, and the test only guards the outcome.
  `CleanText` also joins white space and drops private-use characters, as the packs repository does.
- [x] **Step 4: Run the tests**, then `tools\pack_check\build.ps1 -Test`. Expected: both pass.
- [x] **Step 5: Commit** "Add the pack mark, SHA-256 and ids safe on any thread".

### Task 3: Read the list

**Files:** Create `src/PackLibrary.h/.cpp`, `tests/PackLibraryTests.cpp`, `tests/samples/packs_list.json` and
`packs_ratings.json` (from the live files: `end-of-dragons`, `end-of-dragons-de` and `world-bosses`, plus a made-up
pack with a `scheduled` section and `min_addon`).

**Interfaces, produces:**

```cpp
namespace PackLibrary
{
    constexpr int    kListFormat    = 1;
    constexpr size_t kMaxListBytes  = 8 * 1024 * 1024, kMaxPacks = 5000, kMaxPackBytes = 1024 * 1024;
    constexpr size_t kMaxNamesBytes = 64 * 1024; // of one pack (the library allows 32 KB, counted its own way)
    constexpr size_t kMaxTags = 15, kMaxMaps = 300;

    enum class EKind : uint8_t { Folder, Chain, Macro };
    struct Name { std::string Text; EKind Kind; uint8_t Level; MacroTree::ESection Section; }; // in order, Level from 0
    struct MapRef { uint32_t Id = 0; std::string Name; };
    struct Pack
    {
        std::string Id, Name, Description, Type, Language, Author, Sha256, MinAddon;
        std::vector<std::string> Tags;
        int Version = 0, ExportFormat = 0;
        size_t Size = 0, Folders = 0, Chains = 0, Macros = 0, Downloads = 0;
        std::time_t Added = 0, Updated = 0;
        bool Official = false, MachineTranslated = false, NeedsAdvanced = false;
        std::vector<MapRef> Maps;
        std::vector<Name>   Names;
    };
    struct List { std::time_t Updated = 0; std::vector<Pack> Packs; size_t LeftOut = 0; std::string Error; };
    // aRatings may be empty or unreadable: every download count is then 0.
    List ReadList(const std::string& aPacks, const std::string& aRatings);

    const char* TypeName(const std::string& aKey);     // TX; a key it doesn't know is "Other"
    const char* LanguageName(const std::string& aKey); // the same
    const std::vector<std::string>& TypeKeys();        // metas raids fractals dungeons wvw pvp squad guild roleplay fun other
    const std::vector<std::string>& LanguageKeys();    // en de fr es zh other
    bool NeedsNewerAddon(const Pack& aPack, const std::string& aVersion); // aVersion: CHATMSG_VER_TEXT
    std::string FileUrl(const std::string& aId, int aVersion); // "" when either isn't valid
    std::string ReportUrl(const std::string& aId);             // the same
}
```

`ReportUrl` is `https://github.com/Marthisdil/GW2_Chat_Messages_Macro_Packs/issues/new?template=report-a-pack.yml&pack=<id>`.

- [x] **Step 1: Write the failing tests.**

```cpp
CHECK(l.Error.empty() && l.Packs.size() == 4 && l.LeftOut == 0);
CHECK(eod.Version == 2 && eod.Macros == 37 && eod.Downloads == 10 && eod.Official && eod.Maps.size() == 6);
CHECK(eod.Names[0].Text == "End of Dragons" && eod.Names[1].Kind == EKind::Chain && eod.Names[2].Level == 2);
// Each of these entries is left out alone, the other packs stay (LeftOut == 1):
//   bad id, no name, version 0, size 0, size over 1 MB, a sha256 of 63 digits or in capitals, a tree that isn't
//   an object, a node in it that is neither a name nor ["f" or "c", name, [...]], names over kMaxNamesBytes, folders nested 7 deep, the same id a second time (the first one stays).
// These keep the entry: an unknown type and language, a tag that isn't text, dates that aren't dates (0), no maps.
CHECK(ReadList(format2, "").Error == TR("The list needs a newer version of the addon. Update the addon to see it."));
CHECK(!ReadList("nonsense", "").Error.empty() && !ReadList("[]", "").Error.empty());
CHECK(ReadList(good, "nonsense").Packs[0].Downloads == 0 && ReadList(good, "nonsense").Error.empty());
CHECK(ReadList(packs5001, "").Packs.size() == 5000);
CHECK(NeedsNewerAddon(format99, v) && NeedsNewerAddon(minAddon("2999.01.01.0000"), v));
CHECK(!NeedsNewerAddon(minAddon("2026.12.26.0130"), "2026.12.26.0130") && !NeedsNewerAddon(minAddon("soon"), v));
CHECK(FileUrl("end-of-dragons", 2) == "https://github.com/Marthisdil/GW2_Chat_Messages_Macro_Packs/releases/download/end-of-dragons-v2/end-of-dragons.json");
CHECK(FileUrl("../x", 2).empty() && FileUrl("abc", 0).empty() && ReportUrl("a&b").empty());
```

- [x] **Step 2: Run the tests.** Expected: fails (no `PackLibrary.h`).
- [x] **Step 3: Implement.** Texts go through `PackMark::CleanText`: name and author 240 bytes, description 1,200,
  a tag 120, a map name 200, an item name 100. Read the parsed JSON in place, never copy it (`Parser` in
  `MacroTree.cpp` says why), and stop at level 6. Everything that can throw is caught and becomes `Error`.
  `Folders`, `Chains` and `Macros` are counted from the names, not taken from the list. An unknown type or language is
  kept as `other`.
- [x] **Step 4: Run the tests.** Expected: pass.
- [x] **Step 5: Commit** "Read the pack library's list".

### Task 4: Search, filters and sorting

**Files:** Modify `src/PackLibrary.h/.cpp`, `tests/PackLibraryTests.cpp`, `tests/PerfTests.cpp`.

**Interfaces, produces:**

```cpp
enum class ESort : uint8_t { Downloads, Newest, Name };
enum class EWhy : uint8_t { Map, Chain, Macro, Folder, Tag, Author, Type, Description };
struct Why { EWhy Kind; std::string Text; }; // the text as shown, not folded
using LocalMaps = std::unordered_map<uint32_t, std::string>; // map names in the addon's language
// Each pack's texts folded once (Search::Fold). Built on the download thread; the local map names and the
// translated type names are added on the render thread when they or the language change.
class Index { public: void Build(const List& aList); void SetLocal(const List& aList, const LocalMaps& aMaps); };
struct Filter
{
    std::string Query, Type, Language;      // Type, Language: a key, or "" for all
    uint32_t MapId = 0;                     // "Only for the map I'm on"; 0: off
    const std::map<std::string, int>* Mine = nullptr; // "Only my packs": pack id -> the oldest version they have
    ESort Sort = ESort::Downloads;
};
struct Row { size_t Pack = 0; std::vector<Why> Reasons; };
std::vector<Row> Find(const List& aList, const Index& aIndex, const Filter& aFilter);
bool IsNew(const Pack& aPack, std::time_t aNow); // added in the last 30 days
```

- [x] **Step 1: Write the failing tests.**

```cpp
CHECK(Ids(find("soo-won")) has "end-of-dragons" && reason(0) is {EWhy::Macro or EWhy::Tag, "Soo-Won"});
CHECK(Ids(find("JADE dragons")) == Ids(find("dragons jade")));   // any order, any case
CHECK(find("dragons xyzzy").empty() && find("  ").size() == 4);
CHECK(find("end of dragons")[0].Reasons.empty());                // in the name: no reason shown
CHECK(find("drachensturz") finds a pack only through SetLocal's German map name, and gives EWhy::Map);
CHECK(find("elegie") finds "Élégie");
CHECK(filter(Language "de") == {"end-of-dragons-de"} && filter(Type "other") includes the pack of unknown type);
CHECK(filter(MapId 1422) == the two End of Dragons packs);
CHECK(filter(Mine {{"world-bosses", 2}, {"end-of-dragons", 1}}) == {"end-of-dragons", "world-bosses"}); // newer version first
CHECK(sort(Downloads), then A-Z between equals; sort(Newest) by Added; sort(Name) "Boss 2" before "Boss 10");
CHECK(IsNew(added 29 days ago) && !IsNew(added 31 days ago) && !IsNew(Added 0) && IsNew(added in an hour));
```

  In `PerfTests.cpp`: print the time of one `Find` over 48 packs and over 5,000 packs of 1 KB of names (no
  limit in the test; both go into the PR body).
- [x] **Step 2: Run the tests.** Expected: fails (no `Find`).
- [x] **Step 3: Implement.** A pack matches when every word is somewhere in it. The reasons follow the website's
  `site/search.js`: the first text that has all the words missing from the name, else one text per word, at most
  three, in the order of `EWhy`. A map or type found in the addon's language comes before the English one. `Name` sorts with `LibraryOrder::CompareKeys`.
- [x] **Step 4: Run the tests.** Expected: pass.
- [x] **Step 5: Commit** "Search, filter and sort the pack list".

### Task 5: The download thread

**Files:** Create `src/PackFetch.h/.cpp`, `tests/PackFetchTests.cpp`. Modify `src/PackLibrary.*` (`CheckFile`),
`src/entry.cpp` (`PackFetch::Shutdown()` right before `MapNames::Shutdown()`), `docs/security-audit.md` (area C:
`PackFetch`, `PackLibrary`, `Sha256`; area A: `PackMark`), `docs/performance.md` (rule 1: `PackFetch`' own thread too),
`docs/design.md` (`min_addon` in the list, and this PR's decisions). Create `.claude/rules/pack-library.md` for the
new files, and name it in `CLAUDE.md`'s list.

**Interfaces, produces:**

```cpp
namespace PackLibrary
{
    using PackagePtr = std::shared_ptr<const Exchange::Package>;
    // The one top folder of a section, or null.
    const MacroTree::Node* TopFolder(const Exchange::Package& aPack, MacroTree::ESection aSection);
    // Reads a downloaded file into aOut. "" or why it's refused. aSize 0 and aSha256 "": an old version, which
    // the list has neither for.
    std::string CheckFile(const std::string& aText, const std::string& aId, int aVersion, size_t aSize,
                          const std::string& aSha256, Exchange::Package& aOut);
}
namespace PackFetch
{
    using PackLibrary::PackagePtr;
    struct ListAnswer { std::shared_ptr<const PackLibrary::List> List; std::shared_ptr<PackLibrary::Index> Index; std::string Error; };
    struct PackAnswer { uint64_t Ask = 0; PackLibrary::Pack Pack; std::map<int, PackagePtr> Versions; std::string Error; };

    void LoadList();                       // nothing while one is on its way
    bool ListBusy();
    // The newest version (checked against the list) and these older ones. One that can't be had is left out of
    // Versions; without the newest, Error is set. Replaces an ask still running. Returns its number.
    uint64_t GetPack(const PackLibrary::Pack& aPack, const std::set<int>& aOlder = {});
    bool PackBusy();
    void Cancel();                         // the pack being fetched, never the list
    std::optional<ListAnswer> TakeList();  // render thread: a short lock, no waiting
    std::optional<PackAnswer> TakePack();
    void Shutdown();                       // stops a download at once and joins the thread
    void SetGetter(std::function<Http::Response(const std::string&, const Http::Options&)> aGet); // tests only
}
```

- [x] **Step 1: Write the failing tests**, with a made-up getter that records the addresses. `eodV1` is an export with one
  chain folder and no mark; `eodV2` is the same with the top-level mark of version 2. The test makes both.

```cpp
CHECK(CheckFile(eodV2, "end-of-dragons", 2, size, sha, out).empty() && TopFolder(out, ESection::Chains));
CHECK(refused: one byte changed; size + 1; not JSON; marked as another id; marked as version 3; "kind": "library";
      two folders at the top; a macro at the top; a chain at the top);
CHECK(CheckFile(eodV1, "end-of-dragons", 1, 0, "", out).empty());        // no mark at all, as our version 1
CHECK(CheckFile(eodV2, "end-of-dragons", 1, 0, "", out) is refused);     // marked as version 2
CHECK(nothing was asked for before LoadList; then exactly the two addresses, with HttpsOnly, TotalMs 60000, MaxBytes 8 MB);
CHECK(ratings.json answering 404 still gives a list; packs.json failing gives its Error);
CHECK(GetPack(eod, {1}) asks for v2 and v1; v1 answering 404: Versions has only 2, Error is empty);
CHECK(GetPack twice: only the second ask's answer is taken);
CHECK(Cancel: TakePack stays empty and PackBusy is false; Shutdown during a getter that waits for Stopped ends within 1 s);
CHECK(LoadList after Shutdown works again);                              // the addon was loaded again
CHECK(a getter that throws gives an Error, and the next ask works);
```

- [x] **Step 2: Run the tests.** Expected: fails (no `PackFetch.h`).
- [x] **Step 3: Implement.** The thread starts with the first ask, not at load. Reading the list, building the
  `Index`, hashing and `Exchange::FromJsonText` all run on it. Nothing leaves the thread as an exception. Steps
  10 s, the whole 60 s. The refusals, for the player: "The file isn't the one in the list. Click Check for
  updates and try again." (size or SHA-256), "This pack isn't in the library any more. Click Check for updates."
  (404), and "The file isn't a pack this version can read." (the rest). A file of a newer format is
  refused too, and so is the newest version when the list has no SHA-256 for it (`ReadList` lets none through).
- [x] **Step 4: Run the tests**, then `tools\run_audit.ps1 -Tests`. Expected: pass, no new findings.
- [x] **Step 5: Build Release and commit** "Fetch the list and packs on their own thread".
- [ ] **Step 6: Open the PR.** The body says: Wiki: no change (nothing to see yet). Saved files: none.
  Render-thread budget: no change. Then ask about code review and quick audit, as `CLAUDE.md` says.

---

# Pull request 2: the window and Get this pack

### Task 6: The mark on folders

**As built:** a file's top-level mark goes on a section's top folder only when that's the section's one item. `ESavedObject::Pack` and
`PackMark::Fields` were added for the schema test.

**Files:** Modify `src/MacroTree.h/.cpp`, `src/Exchange.h/.cpp`, `docs/macros.schema.json`,
`tools/pack_check/PackCheck.cpp`; tests in `MacroTreeTests`, `ExchangeTests`, `ShareCodeTests`, `PackCheckTests`,
`FormatTests`, `SchemaTests`.

**Interfaces, produces:** `std::shared_ptr<const PackMark::Mark> MacroTree::Node::Pack` (plain folders only, null for
none; saved as `"pack"`), and `Exchange::ESource::PackLibrary` with the sentence `"Imported %s from the macro pack library."`

- [x] **Step 1: Write the failing tests.**

```cpp
// Saved files
CHECK(a marked folder is the same after ToJson/FromJson, in all three sections, after TreeCopier, and through the bin and back);
CHECK(a mark on a chain or a macro, or with a bad id or version, is dropped: no warning, no HasNewerData, the item stays);
CHECK(a folder that 2026.12.26.0130 kept "pack" on as an unknown field now has the mark);
// Import
CHECK(a file's top-level mark goes on its top folder in each section, over a mark that folder had);
CHECK(an invalid top-level mark: no mark, no warning, everything imported);
CHECK(New, Renamed and Replaced folders get the mark; a folder that was merged into keeps its own state);
CHECK(a mark on a folder further down comes along);
// Export
CHECK(ExportJson and ExportPickedJson keep it; ShareCodeText leaves it out; Duplicate and MakeChainFromFolder give none);
// PackCheck
CHECK(Run(markedAtTheTop).Ok() && Cleaned.empty() && Points.empty() && PackJson has no "pack");
CHECK(Run(markedOnAFolder): the same);
CHECK(NoteWithSource replaces a "from the macro pack library" line like the other source lines);
```

- [x] **Step 2: Run the tests.** Expected: fails (`Node::Pack`).
- [x] **Step 3: Implement.** `"pack"` joins `kNodeKeys` and `kTopKeys`. The top-level mark is read in
  `Exchange::FromJsonText`. `ApplyItems` copies `Pack` where it copies `Colour`; `CopyFields` too. `SlimForCode`
  erases it. `PackCheck`'s `Clean` resets it without a word.
- [x] **Step 4: Run the tests** and `tools\pack_check\build.ps1 -Test`. Expected: both pass, the schema check too.
- [x] **Step 5: Commit** "Mark a folder with the library pack it came from".

### Task 7: The window

**As built:** `PackLibrary` also has `LanguageFor`, `Owned`/`OwnedIn`/`VersionsOf`, `NotListed` and `NameRows`/`OpenAtFirst`,
with tests; the plan had them in `Ui.cpp`. A row's marks are explained in one tooltip. The buttons are at the top of the
details. "Newer version" isn't there yet (task 13). **Import and export > Get packs...** (task 9) came in this task.

**Files:** Modify `src/Ui.cpp`, `src/PackLibrary.*` (settings), `src/Storage.*` (`bool OpenPackReport(const std::string& aId)`,
which opens `ReportUrl` and nothing else), `tests/PackLibraryTests.cpp`.

**Interfaces, produces:**

```cpp
// settings.json, one object "packs": {"type": "", "language": "", "sort": "downloads"}
struct Settings { std::string Type; std::optional<std::string> Language; ESort Sort = ESort::Downloads; };
Settings SettingsFromJson(const nlohmann::json& aSettings);
nlohmann::json ToJson(const Settings& aSettings);
```

`Language` not set means the addon's language when it's one of `LanguageKeys()`, else English; "" is All.
In `Ui.cpp`: `void OpenPacks(const std::string& aPackId = {})`, `void DrawPacksWindow()`.

- [x] **Step 1: Write the failing settings tests:** a round trip; a wrong type, an unknown key and a number as the
  sorting give the defaults; `"language": ""` stays All.
- [x] **Step 2: Run, implement, run.** Expected: fails, then passes.
- [x] **Step 3: Draw the window** (`T("Get packs###chatmsg_packs")`, 760 x 560, at least 520 x 360) as the design's sketch
  shows it. Under `Px(640)` wide, the details go below the list instead of beside it.
  - **Left:** a clipped list, two or three lines a pack: name and marks, downloads, why it matched. **Right:** the
    details, and the names as a tree (the first chain open).
  - **Marks:** Official, New, Machine-translated, Uses Advanced options, Needs a newer addon, Added. **Newer
    version** comes with task 13. Each has a tooltip with one sentence.
  - **Empty states:** loading; the error with **Try again**; "No pack has all of that." with **Show all languages**
    when the language alone hides matches (count them); no pack of yours yet.
  - **A pack of yours that isn't in the list** is a row made from its mark: "No longer in the library".
  - The bottom line: "%zu of %zu packs. List from %s." in local time, with the list's `LeftOut` in its tooltip.
- [x] **Step 4: Keep it cheap.** `Find` runs again only when the filter, the list, the language, the map or
  `s_TreeGen` changes, and for `s_TreeGen` at most every `kCacheRefreshSec`. Which packs the player has is one walk of
  the tree under the same rule. `SetLocal` runs when `MapNames`' list or the language changes.
- [x] **Step 5: Unload.** `Ui::Shutdown` drops the list, the rows and the selection, like the caches there.
- [x] **Step 6: Build Release and look at it in game** (or ask the owner to): both layouts, smallest and biggest text
  size, Advanced options off and on. Commit "Add the Get packs window".

### Task 8: Get this pack, and lines in every import preview

**As built:** `PackLibrary::ForImport` puts the mark on, with a test. There's no `LinesTooltip`: the quick menu's
`MacroPreviewTooltip` already shows the same, so tasks 13 and 15 use that.

**Files:** Modify `src/Ui.cpp`.

**Interfaces, consumes:** `PackFetch::GetPack`, `TakePack`; `LoadImport`; `DrawPlanItems`. **Produces:**
`EImportMode::Pack`, and `void LinesTooltip(const Node& aMacro)` for tasks 13 and 15.

- [x] **Step 1: Pack mode of the Import window.** On the answer: put the mark (id, version, name and author from the
  **list**, not the file) on every top folder, set `Kind = ESource::PackLibrary`, and open the preview. In this mode there
  is no source to choose, no target, no "when a name is taken", no per-item choice, no **Keep hotkeys** (always off) and no
  too-deep option. `FolderConflict` is `Rename`. A taken name says: "You already have a folder called \"%s\": this one becomes
  \"%s\"."
- [x] **Step 2: When the button isn't offered:** a read-only library, and a pack that needs a newer addon, each with its
  reason as tooltip. A pack the player has shows **Show in library** instead (`s_OpenInLibraryId`, the first folder found).
- [x] **Step 3: While it downloads,** the button reads "Getting it..." and **Cancel** is next to it. An error is shown in
  the details, not in the error window. Closing the window calls `PackFetch::Cancel()`.
- [x] **Step 4: Lines on hover, for every import:** pointing at a macro's row in `DrawPlanItems` shows its lines (channel,
  recipient, message, at most `kPreviewLines`, then "...and %zu more"), "sends one line at random" and its note. It
  replaces the row's "Import this macro." tooltip; the tick box keeps its own.
- [x] **Step 5: Build Release, check by hand:** get a pack, import it, **Undo import**; get it with a folder of that name
  there; with no internet; with the window closed during the download. Commit "Get a pack from the library".

### Task 9: Where players find it, and the credit

**As built:** **Show in Get packs** is a small button below the credit.

**Files:** Modify `src/Ui.cpp`.

- [x] **Step 1: Entry points:** **Import and export > Get packs...** as the first item; **Chains > Get packs...** in the
  Chains node's menu; and a line in the first-run welcome: "Want ready-made macros? Import and export > Get packs... has
  chains for meta events and world bosses, and packs from other players."
- [x] **Step 2: The credit** in a marked folder's details: `T("From the macro pack library: %s by %s, version %d (CC BY 4.0)")`,
  with **Show in Get packs** next to it. Without a name or author in the mark, the id and "unknown" are shown.
- [x] **Step 3: Build Release, check both, commit** "Open Get packs from the menus and credit the pack".

### Task 10: Texts, docs and the pull request

**Files:** `localization/*.json`, `CHANGELOG.md`, `README.md`, `docs/design.md`, `docs/todo.md`, `docs/security-review.md`,
`docs/security-audit.md`, `.claude/rules/{ui,library,import-export,chain-packs,pack-library}.md`, `docs/in-game-tests.md`,
`docs/screenshots.md`, `docs/wiki/` (`Get-Packs.md` new, `_Sidebar.md`, `Home.md`, `Files-and-Data.md`, `Chain-Packs.md`,
`Import-and-Export.md`, `The-Macro-Library.md`, `FAQ.md`).

- [x] **Step 1: Translate** the new texts (German, French, Spanish).
- [x] **Step 2: The wiki.** `Get-Packs`: finding, getting, what the marks mean, when it goes online, the credit and licence.
  It comes right before **Meta chain packs** in both `Home.md` and `_Sidebar.md`. **`Files-and-Data`, "Internet use",
  says the addon only goes online for map names: add the library** (GitHub, when, and that nothing about the player is sent
  except what any download shows, such as the IP address).
- [x] **Step 3: `docs/security-review.md`:** the list, the ratings, the packs and the mark as untrusted inputs, with the
  limits above. Item 3 ("only the GW2 API's map names") is corrected.
- [x] **Step 4: In-game checks**, a new session **AW. Get packs**, priority 2 (setup: a backup, internet): opening and
  search; the filters and remembered choices; get, import, undo; a taken name; a file from the website is known as the pack;
  no internet; closing the game during a download; the welcome line; the frame rate with the window open; text sizes.
  J gets a check for the lines on hover, and W's welcome check is a re-test.
- [x] **Step 5: Screenshots:** #114 `get-packs.png` and #115 `get-packs-preview.png` (import preview with the lines), with
  their placeholders. The welcome's row (#44) names the new line.
- [x] **Step 6: Run the tests, the audit and a Release build**, commit, open the PR. Its body: Wiki pages changed. Saved
  files: **additive** (`"pack"` on folders, `"packs"` in `settings.json`; an older version keeps the folder's field and shows
  **NEWER VERSION**). Render-thread budget with the times from task 4. Advanced options: no, as the design says.

---

# Pull request 3: updates and connecting

### Task 11: When is a macro changed?

**Files:** Create `src/PackUpdate.h/.cpp`, `tests/PackUpdateTests.cpp`.

**Interfaces, produces:**

```cpp
namespace PackUpdate
{
    // aMine's note is the pack's, as it came or with a line on top that says where it came from.
    bool SameNote(const std::string& aMine, const std::string& aPack);
    // What the player can change: lines, filters, "Send one line at random", note. A folder: its filter, and a
    // chain's note. Not: names, colours, hotkeys, favourites, cooldowns, schedules.
    bool SameContent(const MacroTree::Node& aMine, const MacroTree::Node& aPack);
}
```

- [x] **Step 1: Write the failing tests.**

```cpp
CHECK(SameNote(p, p) && SameNote(line + "\n" + p, p) && SameNote(line, "") && !SameNote(line + "\nmine", p));
CHECK(SameNote("Importiert 2026-12-26 10:00 UTC aus der ....\n" + p, p));   // the addon's language changed since
CHECK(!SameNote("Meet at the camp\n" + p, p));                              // a line of the player's own
CHECK(SameNote("Raid 2026-12-26 10:00 UTC\n" + p, p));                      // accepted: it can't be told from ours
CHECK(SameNote(NoteWithSource(longNote, line), longNote));                  // the note was cut to make room
CHECK(SameContent: a hotkey, favourite, colour, name, cooldown or schedule doesn't matter);
CHECK(!SameContent: one letter, a channel, a recipient, the broadcast tick, the order of lines, a map, a mode, random line);
CHECK(SameContent: map ids in another order);
```

- [x] **Step 2: Run the tests.** Expected: fails (no `PackUpdate.h`).
- [x] **Step 3: Implement.** `SameNote`: equal to `Tree::CleanNote(aPack)`; or the first line has a time as `SourceNoteLine`
  writes it, in whatever words, and `aMine == Exchange::NoteWithSource(aPack, thatLine)`. `Exchange` gets
  `bool HasSourceTime(const std::string& aLine)` for it. The price: a player's own first line with a time in exactly that form is taken for ours.
- [x] **Step 4: Run the tests, commit** "Tell a player's changes from a pack's".

### Task 12: Compare, order and apply

**As built:** `Plan` keeps the new version alive itself (`Next`), since the rows point into it; `Lost` takes only the plan. Added: `SetTick`
(a folder's tick takes what's inside along), `ByKey`, and later `OldVersions` and `SameRows`. Folders already at the new version aren't in the plan. When the
macros both have come in the same order, the new version's order is used without a row: nothing the player has moves.

**Files:** Modify `src/PackUpdate.*`, `src/MacroTree.*` (`Result Tree::CopyToTrash(const Node& aNode, const std::string& aWhen)`),
`tests/PackUpdateTests.cpp`, `tests/TrashTests.cpp`.

**Interfaces, produces:**

```cpp
enum class EKind : uint8_t
{
    Updated,         // the pack changed it, you didn't
    YouChanged,      // you changed it, and the pack's is different
    New,             // new in this version
    YouDeleted,      // you deleted it
    TakenOut,        // taken out of the pack, you hadn't changed it
    TakenOutChanged, // taken out of the pack, but you changed it
    Order,           // a chain's macros come in a new order
};
struct Row
{
    EKind Kind;
    MacroTree::ENodeType Type; bool Chain;      // a folder's or chain's row: its own filter and note (or Order)
    std::string Key;                            // its place in the pack: names in lower case (ASCII), '\x1f' between
    std::vector<std::string> Path;              // as shown
    uint64_t Mine = 0;                          // the player's item, 0 when there's none
    const MacroTree::Node* Pack = nullptr;      // in the new version
    bool Ticked = false, LinkFile = false, TooDeep = false;
};
struct Top { uint64_t Folder = 0; MacroTree::ESection Section; int From = 0; bool HadOld = false; std::vector<Row> Rows; };
struct Plan { std::string Id; int To = 0; std::vector<Top> Tops; };

Plan Compare(const MacroTree::Tree& aTree, const std::string& aId, int aTo, const std::map<int, PackLibrary::PackagePtr>& aVersions, bool aTrashOn);
void KeepTicks(const Plan& aFrom, Plan& aTo);   // by folder and Key; a row whose Kind changed starts as it should
std::vector<std::string> Lost(const MacroTree::Tree& aTree, const Plan& aPlan); // names gone for good without a bin
// The keys of a chain after the update. aUseNext: the new version's order; else the player's.
std::vector<std::string> MergeOrder(const std::vector<std::string>& aMine, const std::vector<std::string>& aNext, bool aUseNext);
struct Done { std::vector<uint64_t> Changed; size_t Count = 0; bool Ok = true; };
Done Apply(MacroTree::Tree& aTree, const Plan& aPlan, const PackMark::Mark& aNew, const std::string& aSourceNote, const std::string& aWhen, bool aTrashOn);
```

`O` is the version the folder is marked with, `N` the new one, `M` the player's. `=` is `SameContent`; for `O = N` cooldown and
schedule count too:

| In | Row | Ticked |
|---|---|---|
| M, N, `O = N` | none | |
| M, O, N, `M = O` | Updated | on |
| M, O, N, `M ≠ O` | YouChanged | off |
| M, N, not in O | none if `M = N`, else YouChanged | off |
| N only | New | on |
| O, N | YouDeleted | off |
| M, O, `M = O` | TakenOut | on, off without a trash bin |
| M, O, `M ≠ O` | TakenOutChanged | off |
| M only | none | |
| **O couldn't be had:** M, N | none if `M = N`, else YouChanged | off |
| **O couldn't be had:** N only | New | off |

A row that would change nothing (every field equal after applying) isn't listed. `LinkFile` and `TooDeep` start off, and
`TooDeep` can't be ticked.

- [x] **Step 1: Write the failing tests.** One per line of the table, each with the bin on and off, plus:

```cpp
CHECK(a hotkey, favourite, id, colour, name and place are the same after Updated and after a ticked YouChanged);
CHECK(cooldown and schedule: the pack's when the player had O's, the player's when changed or when O couldn't be had);
CHECK(an applied note: the pack's new note with aSourceNote if the old one had such a line, without it if not);
CHECK(ticked YouChanged: the bin gets a copy of the player's with no hotkey, favourite or link file; none with the bin off);
CHECK(Lost: exactly the ticked YouChanged, TakenOut and TakenOutChanged rows);
CHECK(two marked folders of versions 1 and 2, and one in Scheduled: three Tops, each against its own version);
CHECK(only folders marked with this id are touched; one marked with another pack inside it is left alone, with its contents);
CHECK(the pack gains a Scheduled part: a Top with Folder 0, ticked, made as a new marked folder; " (2)" when the name is taken);
CHECK(the player had deleted that part: YouDeleted, off);
CHECK(a renamed pack folder still matches; a macro the player renamed is YouDeleted, and theirs isn't listed);
CHECK(a new macro in a new chain, ticked alone, makes the chain with its filter, note and colour);
CHECK(a chain gone from the pack with everything ticked is one item in the bin, and Restore brings it back whole);
CHECK(a folder at level 5 and a new folder two levels down: TooDeep, not ticked, the rest applies);
CHECK(with nothing ticked, Apply changes only the marks, on every Top);
CHECK(ToJson before, Apply, FromJson of the first: the library is as it was);
CHECK(KeepTicks: after the player edits one macro its row changes Kind, every other tick stays);
// Order: a b c -> the new version is c a x b
CHECK(MergeOrder({a,b,c}, {c,a,x,b}, true) == {c,a,x,b});
CHECK(MergeOrder({a,mine,b,c}, {c,a,x,b}, true) == {c,a,mine,x,b});          // behind the step it followed
CHECK(MergeOrder({mine,a,b}, {b,a}, true) == {mine,b,a});                    // it followed nothing: first
CHECK(MergeOrder({b,a}, {a,x,b}, false) == {b,a,x});                         // the player's order; x behind a
CHECK(an Order row only when O is there, the player kept O's order, and the new one differs);
CHECK(all of this on tests/samples/official: a real pack against itself gives no rows);
```

- [x] **Step 2: Run the tests.** Expected: fails (no `Compare`).
- [x] **Step 3: Implement.** Match by `Key` below the marked folder. In `Apply`, look items up by id again, never by a kept
  pointer. A new chain's or folder's children go through the same checks as an import's (`AddKnownFree`, " (2)" when a name
  is taken after all). `Changed` holds the ids whose contents changed.
- [x] **Step 4: Run the tests, commit** "Compare and apply a pack's new version".

### Task 13: Check for updates, and the update window

**As built:** at most ten old versions are asked for. The plan is made again at most every `kCacheRefreshSec`, and **Update** applies it only
while it says what was shown (`SameRows`). The pop-up says "%zu item(s) will be replaced or deleted for good", since a row can be a folder or a macro
taken out. **Show them** was added next to the count: the language filter hid an English pack from a player with a Spanish game. The check by hand
ran the built addon off screen with a made-up getter and a made-up pack (19 cases), not in the game.

**Files:** Modify `src/Ui.cpp`, `src/ScheduleBoxes.h/.cpp`, `tests/ScheduleBoxesTests.cpp`.

**Interfaces, produces:** `void ScheduleBoxes::List::Restart(uint64_t aId, const Schedule::Setting& aSetting, const Now& aNow)`:
as just opened, with its `Place`, `Locked` and `HideUntilDue` kept, and no event for the send log.

- [x] **Step 1: Test and build `Restart`:** a waiting box is `Ready` again in the same place; one that was being sent ignores the
  `SendEnded` that follows; an id without a box does nothing.
- [x] **Step 2: Check for updates:** in the window for all packs ("%zu of your %zu packs have a newer version."), in the details
  of a pack the player has ("You have the newest version (%d)." or **Update...**), and on a marked folder's right-click menu,
  which opens the window at that pack and checks. An update is offered only when the list's version is **higher** than a
  marked folder's. The **Newer version** mark, and those packs first in **Only my packs**.
- [x] **Step 3: Update...** asks `GetPack` for the new version and every version the marked folders have. Then the window
  `T("Update a pack###chatmsg_packupdate")`: one top row per marked folder with its path and version, the rows below it, each with
  its tick, what happens (the texts of the design's table) and, on hover, the player's lines and the pack's. The plan is made
  again when `s_TreeGen` changes, with `KeepTicks`. When an old version couldn't be had, a line says so and why nothing is
  ticked.
- [x] **Step 4: Update** (always offered, also with nothing ticked). With the bin off and `Lost` not empty, a window asks
  first, with the design's words and its three buttons; **Turn on the trash bin and update** saves the setting, as the
  options page does. Then, as an import does: keep the library for **Undo import**, `Apply`, all or nothing on an exception,
  `s_RawForId = 0`, `CancelCapture()`, `MarkDirty()`, and `Restart` for every id in `Changed` with an open box.
- [x] **Step 5: Build Release and check by hand** with a pack imported from its version 1 (a file made by editing the mark),
  bin on and off. Commit "Update packs from the library".

### Task 14: Which folders fit, and which version

**As built:** of folders inside each other the one with more macros at the pack's own place is taken, then with more macros, then the innermost: the
innermost alone took a pack's own subfolder. `Connect` takes a copy of the folder (`MacroTree::CopyOf`), not a package read back from an export, which would be
JSON work in a frame. When there's no answer at all from the network it stops and connects nothing; only a 404 or a refused file is skipped.

**Files:** Create `src/PackConnect.h/.cpp`, `tests/PackConnectTests.cpp`,
`tests/samples/packs_list_full.json` (the live list, 93 KB). Modify `src/PackFetch.*`, `tests/PackFetchTests.cpp`.

**Interfaces, produces:**

```cpp
namespace PackConnect
{
    class NameIndex { public: void Build(const PackLibrary::List& aList); }; // "chain > macro" -> packs; on the download thread
    struct Fit { uint64_t Folder = 0; std::string Pack; };
    std::vector<Fit> Find(const MacroTree::Tree& aTree, const PackLibrary::List& aList, const NameIndex& aIndex);
    struct Match { size_t Same = 0; bool Exact = false; };
    Match Compare(const MacroTree::Node& aMine, const MacroTree::Node& aPack); // PackUpdate::SameContent, by Key
}
// PackFetch: the newest version and up to five older ones, at most ten numbers tried, stopping at an exact match.
// aMine: a copy of the folder, read back from its export, so the thread never touches the library.
uint64_t Connect(const PackLibrary::Pack& aPack, MacroTree::ESection aSection, PackagePtr aMine);
```

`PackAnswer` gets `int Best = 0` (the version that fits, 0 when none could be had), and `ListAnswer` gets
`std::shared_ptr<const PackConnect::NameIndex> Names`.

- [x] **Step 1: Write the failing tests.**

```cpp
CHECK(Find: a renamed folder, one moved into another folder, one with exactly half of the macros; not one with less);
CHECK(Find: "Formup" and "Thanks" alone fit nothing; the German pack's folder fits the German pack, not the English one);
CHECK(Find: a folder around the pack's folder isn't offered, the inner one is; a marked folder and what's inside it never are);
CHECK(Find: a pack's folder in Scheduled is compared with Scheduled's part only);
CHECK(Connect: the version most macros match; the newest of two equal ones; an exact match stops the asking);
CHECK(Connect: versions 7 6 _ 4 with a gap: 5 answers 404 and isn't an error; never more than ten addresses);
CHECK(Connect: no answer at all: Best is 0 and Error says why; versions without a mark in the file count);
CHECK(no two of the 48 packs' folders are offered for each other);   // tests/samples/packs_list_full.json: the live list
```

  `PerfTests.cpp` prints the time of one `Find` over 1,046 macros and the 48 packs.
- [x] **Step 2: Run, implement, run.** Expected: fails, then passes. A folder that fits several packs gets the one with the
  largest share, then the most macros in common, then the first id.
- [x] **Step 3: Commit** "Find folders that came from a pack".

### Task 15: Connect in the window

**As built:** the folder is shown with its path, since a pack's parts often have the same name. The first click on **Get this pack** downloads nothing
while a folder is offered; after a **No** it gets the pack as before. Not offered for a pack that needs a newer addon. Checked off screen like task 13 (7 more cases).

**Files:** Modify `src/Ui.cpp`, `src/PackLibrary.*` (settings), `tests/PackLibraryTests.cpp`.

- [x] **Step 1: The No list.** `"packs"` gets `"not_connected": [{"folder": "<id>", "pack": "<id>"}]`: at most 200, invalid
  entries skipped, folders that are gone left out when saving. Test the round trip and the limits.
- [x] **Step 2: The line** in a pack's details, one per folder that fits: `T("Your folder \"%s\" looks like this pack. Connect it, so it can be updated?")`
  with **Yes** and **No**. After **No**, a small **Connect** button stays. Not in a read-only library. `Find` runs when the list
  or the library changes, at most every `kCacheRefreshSec`, and only while the window is open.
- [x] **Step 3: Yes** calls `PackFetch::Connect` with a copy of the folder. The answer puts the mark on the folder, if it's still
  there and has none, and nothing else; `MarkDirty()`. Then the details show it as any other pack of theirs.
- [x] **Step 4: Get this pack** for a pack with such a folder shows the same line first, with **Get a new copy** as the third button.
- [x] **Step 5: Build Release, check by hand, commit** "Connect a folder to its pack".

### Task 16: Texts, docs, the pull request, and the audit

**As built:** the update's rows can't be checked in the game yet: versions 1 and 2 of all 48 packs have the same messages. Checks AW15 to AW17 and
screenshot #116 wait for a pack with a version that changed some.

- [x] **Step 1: Translate** the new texts (German, French, Spanish).
- [x] **Step 2: The wiki:** `Get-Packs` gets updating, **the design's table**, the trash bin's part, connecting, and what's always
  the player's. `Backups-and-Restore`, `Files-and-Data` ("Internet use": updating and connecting) and `FAQ` ("Do I lose my changes
  when a pack is updated?").
- [x] **Step 3: In-game checks** in session AW: each row of the table; the bin off with its pop-up; a chain's order; undo; an open
  box; a linked macro; a folder without a mark (Yes, No, the small button); no internet; updating while a macro is being sent.
  **Screenshot** #116 `pack-update.png`.
- [x] **Step 4: Docs:** `docs/design.md` (built; this PR's decisions), `docs/todo.md` (1a, a, part 2), `CHANGELOG.md`,
  `docs/security-audit.md` (area A: `PackUpdate`, `PackConnect`), `docs/security-review.md`, `.claude/rules/pack-library.md` and
  `chains-scheduled.md`.
- [ ] **Step 5: Run the tests, the audit and a Release build**, commit, open the PR. Saved files: **additive** (`"not_connected"`).
- [ ] **Step 6: Before the Rel release:** the full audit is required, changes only since `cc37d73`, one area per session: A
  (`PackMark`, `PackUpdate`, `PackConnect`, `MacroTree`, `Exchange`, PackCheck), C (`Http`, `PackFetch`, `PackLibrary`, `Sha256`),
  D (`Ui` and the rest), and B only if its files changed. After the release, the packs repository moves its PackCheck pin.

## Not in this plan

Ratings, **Best rated**, **Read comments** and **Share to the pack library...** are part 3 and have their own plan.
No Rel release is planned between the three pull requests. If one is needed after the second, it works, but it needs the full audit
too, and its packs can't be updated until the next one.
