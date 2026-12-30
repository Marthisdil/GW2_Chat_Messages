# Rate and Share from the Game Implementation Plan (macro pack library, part 3, the addon)

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** A **Share to the pack library...** window that copies a pack and opens GitHub's filled-in form, and
star ratings in the **Get packs** window.

**Architecture:** What's in a shared pack is `Exchange`'s, next to share codes. The form's rules and address are
a new small module, `PackShare`, built like `ReportForm`. The ratings are read, sorted and remembered by
`PackLibrary`. `Ui.cpp` only draws. The addon submits nothing.

**Tech Stack:** C++17, MSVC, nlohmann json, Dear ImGui 1.80.

**Spec:** `docs/design.md`, "Macro pack library": "Rating and sharing from the game", "Ratings", and "Reports from
the game" for the address rules.

| PR | Branch | Tasks | Players see |
|---|---|---|---|
| 1 | `feature/pack-share` | 1 to 3 | **Share to the pack library...** |
| 2 | `feature/pack-ratings` | 4 and 5 | Stars, **Best rated**, **Read comments** |

**Before the first merge,** all of these:
1. The owner has approved the design and said to start.
2. The packs repository's side is live ([its plan](2026-12-28-pack-library-codes-and-ratings.md)): the form's code
   field for PR 1, `rate-a-pack.yml` for PR 2. Its trial gave the biggest code that works: `kMaxPasteCode` below.
3. **Changed 2026-12-29 (owner):** both PRs go into the next release, together with what's on `main` since
   2026.12.28.2303. That release needs scans of areas A, C and D anyway (schedule chains part 1, #427), so it's
   one round of scans instead of two.
4. No other session has unmerged work in `src/Ui.cpp` (`gh pr list`); otherwise the owner says who goes first.
   **2026-12-29 (owner): pack sharing first,** then schedule chains part 2 and the remembered headings.

## Global Constraints

- x64, C++17, v143 and v145. ImGui stays 1.80. Nothing is sent to chat, and no file of the input path changes.
- **No request of its own:** both features only open a browser page, on a click. The ratings come with the list,
  which is already fetched.
- Built-in addresses only: `https://github.com/Marthisdil/GW2_Chat_Messages_Macro_Packs/issues/new?template=` with
  `share-a-pack.yml` or `rate-a-pack.yml`, and `.../issues?q=is%3Aissue+label%3A%22rated%3A<id>%22`.
- Caps: a pasted code 60,000 characters (or what the trial gave); the address 5,000, the sign-in page's 5,500
  (`ReportForm::kMaxUrl`, `kMaxLoginUrl`); a file 1 MB.
- The library's limits, in characters (code points, as Python counts them): name 3 to 60, description 300, 15 tags of
  30, credit 60.
- Not behind Advanced options. The same with the box off and on.
- Render thread: the pack's size is worked out when the window opens, when the notes tick changes and after a library
  change (at most every `kCacheRefreshSec`), never per frame. The one disk access is the file for a big pack, on
  the click, as **Save as a .json file** does.
- Texts through `T`, `TX`, `TR`; `tools\localization.ps1 -Write`; German, French and Spanish in the same PR.
- `Ui.cpp`: sizes through `Px()` or measured text; texts from outside only as `%s` arguments.
- A new file: the SPDX line, `GW2_Chat_Messages.vcxproj`, `tools/run_tests.ps1`, `tests/TestMain.cpp`, its rule file
  in `.claude/rules/`, and its area in `docs/security-audit.md`.
- The tests: `$env:CL="/MP8"`, then `powershell -NoProfile -ExecutionPolicy Bypass -File tools\run_tests.ps1`. Exit
  code 0.

## Review Focus

1. **A note with an import line in another language** than the addon shows now: the line must still be left out,
   it says when and from where the player imported (task 1).
2. **The library changes while the share window is open:** the folder is deleted, renamed or edited. What's copied is
   the folder as it is at the click; a deleted one closes the window (task 3).
3. **A name with an emoji made of several characters.** The library refuses the invisible joiner in it, so the
   address must not carry one (task 2).
4. **The same pack is in the library twice,** or the player deletes it after rating: the stars stay with the pack's id,
   and show again when it's back (tasks 4 and 5).
5. **A hostile `ratings.json`:** an average of 1e308, "4.6" as text, votes -1. No crash, no odd text, and the pack
   still has its downloads (task 4).

---

## PR 1: sharing

### Task 1: What goes into a shared pack

**Files:** Modify `src/Exchange.h`, `src/Exchange.cpp`, `tools/pack_check/PackCheck.cpp`, `tests/ShareCodeTests.cpp`, `docs/design.md` ("Share codes": one line
that the library's code exists)

**Interfaces (namespace `Exchange`):**

```cpp
// A pack to share with the macro pack library: no hotkeys, link files, favourites or ids, notes only with
// aNotes (without an import's first line), and a library pack's mark kept, for the reviewer.
std::string LibraryCode(const Node& aNode, bool aNotes, int aFormat = MacroTree::kFormatVersion); // "" over ShareCode's cap
std::string LibraryFileText(const Node& aNode, bool aNotes, int aFormat = MacroTree::kFormatVersion); // the same contents, pretty-printed

struct ShareFacts
{
    size_t Hotkeys = 0, Links = 0;  // left out
    size_t NamedWhispers = 0;       // lines that whisper to a written-out name (no placeholder in it)
    struct Note { std::string Path, Text; }; // "Chain > Macro", as it would be shared
    std::vector<Note> Notes;
};
ShareFacts FactsFor(const Node& aNode);
```

- [ ] **Step 1: Write the failing tests** in `tests/ShareCodeTests.cpp`, `LibraryCodes()`, with a folder holding a macro
  with everything (`AddFull`), a chain with a chain note, and a scheduled macro in trees of their own:
  - without notes, the decoded code has none of the keys `id`, `expanded`, `hotkey`, `note`, `chain_note`, `link_file`,
    `favourite`, `saved_by`, `kind` anywhere;
  - with notes, `note` and `chain_note` are there; a first line `Imported 2026-12-05 23:41 UTC from a file.` is gone,
    in English, German, and a language that isn't active; a note that was only that line leaves no `note`;
  - a folder with a mark keeps `pack` in both; `ShareCodeText` still leaves it out, and its output is unchanged;
  - `json::parse(LibraryFileText(...))` without `saved_by` and `kind` equals the decoded `LibraryCode`;
  - `FactsFor`: 1 hotkey, 1 link, `NamedWhispers` 1 for `Some Name.1234` and 0 for a recipient that's only a placeholder or
    empty, and the notes with their paths, without the import line;
  - the library isn't changed (`t.ToJson()` before and after).
- [ ] **Step 2: Run the tests.** Expected: the build stops on `LibraryCode`.
- [ ] **Step 3: Write them.** `SlimForCode` gets what to keep as a parameter. The import line is found with
  `HasSourceTime`, as `PackUpdate::SameNote` does, so its language doesn't matter. Move `HasWrittenName` from
  `tools/pack_check/PackCheck.cpp` to `Exchange` and let PackCheck use it there: the window and the library must agree.
- [ ] **Step 4: Run the tests, then commit.**

### Task 2: The form's rules and its address

**Files:** Create `src/PackShare.h`, `src/PackShare.cpp`, `tests/PackShareTests.cpp`. Modify `src/Storage.h`, `src/Storage.cpp`

**Interfaces (namespace `PackShare`):**

```cpp
constexpr const char* kFormUrl = "https://github.com/Marthisdil/GW2_Chat_Messages_Macro_Packs/issues/new?template=share-a-pack.yml";
constexpr size_t kMaxPasteCode = 60000; // characters: the trial in the packs repository
constexpr const char* kCreditSetting = "pack_credit"; // settings.json: the name to credit, a string

struct Form { std::string Name, Description, Tags, Author, UpdateOf; };
enum class EField : uint8_t { UpdateOf, Name, Author, Description, Tags }; // the order in which they go into the address
const char* FieldName(EField aField);       // as GitHub's form calls it, translated (TR)
std::string Clean(const std::string& aText); // one line, no hidden character, no zero-width joiner
std::string ProblemWith(const Form& aForm, EField aField); // "" when it's fine or empty; translated

struct Page { std::string Url; std::vector<EField> LeftOut; };
Page Build(const Form& aForm);              // always within both caps, always IsFormAddress
bool IsFormAddress(const std::string& aUrl);
```

  `bool Storage::OpenPackShare(const std::string& aUrl)`: opens it only if `IsFormAddress` says yes.

- [ ] **Step 1: Write the failing tests:**
  - every field at its limit in German: nothing left out, both caps kept, and the values come back when decoded;
  - 60 Chinese characters in the name and 300 in the description: `LeftOut` is exactly `{Description}`, and the tags after
    it are still in;
  - `ProblemWith`: names of 2 and 61 characters, 60 Chinese characters fine, 301 in the description, a 16th tag, a tag of
    31, a comma at the end fine, `UpdateOf` that isn't `PackMark::ValidId`; all empty: no problem;
  - `Clean`: U+200D, U+202E, line breaks and tabs;
  - `IsFormAddress` refuses another host, another template, an unknown field (`file`, `code`, `labels`, `assignees`), a
    field twice, `%0A`, a raw space, a cut escape, 5,001 characters;
  - the ids are those of the packs repository's form: `name`, `description`, `tags`, `author`, `update_of`.
- [ ] **Step 2: Run them, expect the missing header. Step 3: Write it,** with `ReportForm::Encode` and `ReportForm::Clean`.
  `ReportForm` itself isn't changed.
- [ ] **Step 4: Run the tests, then commit.**

### Task 3: The share window

**Files:** Modify `src/Ui.cpp`, the language files, `docs/security-review.md` (untrusted inputs: "The report address" gets this
one), `docs/security-audit.md` (area A: `PackShare`), `.claude/rules/pack-library.md`, `.claude/rules/ui.md`, `CHANGELOG.md`

**Interfaces:**
- Consumes: tasks 1 and 2.
- Produces: `void OpenPackShareWindow(const Node& aNode)`, `DrawPackShare()`, window id `###chatmsg_packshare`, state in
  `s_PackShare` (the node's id, the form, the notes tick, the facts, the code's size with and without notes, what's left
  to do).

- [ ] **Step 1: The menu item** **Share to the pack library...** in the right-click menu's **Export**, after **Save as a
  .json file**, for folders, chains and macros, not for the **Chains** and **Scheduled** nodes.
- [ ] **Step 2: The window** as the design draws it: the four fields with their problems below; the notes tick with
  **Show them** (a scrolling list, path and text), only when there are notes; "Left out: ..." only for what isn't 0; the
  whisper line; the new version tick or the line about naming the author, only for a folder with a mark.
- [ ] **Step 3: The button.** Fits: `ImGui::SetClipboardText(LibraryCode(...))`, then `Storage::OpenPackShare`. Too big: the
  file through the same path as `ExportToFile` (`Storage::FreeFile`, `WriteText`), `Storage::OpenFolder`, then the form.
  Afterwards the steps left to do, and a **Copy** button for each field in `LeftOut` (it takes the clipboard from the code, so
  **Copy the pack again** is next to them). Can't open the page: `ShowError` with `kFormUrl`.
- [ ] **Step 4: The credit** is saved in `settings.json` (`pack_credit`) at the click; read back it's cleaned and at most 60
  characters. Additive.
- [ ] **Step 5: Build, run the tests,** and look at the window with the picture tool: narrow, biggest text size, German,
  Advanced options off and on.
- [ ] **Step 6: Docs and pictures of PR 1** (below). Ask the owner about the code review and quick audit. Open the PR.

---

## PR 2: ratings

### Task 4: The numbers, the order and the player's stars

**Files:** Modify `src/PackLibrary.h`, `src/PackLibrary.cpp`, `src/Storage.h`, `src/Storage.cpp`, `tests/PackLibraryTests.cpp`,
`tests/samples/packs_ratings.json`

**Interfaces (namespace `PackLibrary`):**

```cpp
// in Pack; Votes 0: not rated, and the others are 0 too
size_t Votes = 0, Comments = 0;
double Average = 0.0, Score = 0.0;

enum class ESort : uint8_t { Downloads, Newest, Name, Best }; // saved as "best"
constexpr size_t kMaxMyRatings = 500;
std::map<std::string, int> Settings::MyRatings; // pack id -> 1 to 5, saved as "my_ratings"
bool SetMyRating(Settings& aSettings, const std::string& aPack, int aStars); // false: not a valid id or number, or full

std::string RateUrl(const std::string& aId, int aStars); // "" unless both are valid
std::string CommentsUrl(const std::string& aId);         // the label is "rated:" + the id, cut to 50 characters
```

  `bool Storage::OpenPackRating(const std::string& aPackId, int aStars)` and
  `bool Storage::OpenPackComments(const std::string& aPackId)`, like `OpenPackReport`.

- [ ] **Step 1: Write the failing tests:** the sample gets votes for two packs. Then, one at a time: `votes` 0, -1, 1.5, `"3"`;
  `average` 0.9, 5.1, 1e308, `"4.6"`, missing; `score` the same; `comments` above `votes`: that pack has no votes and still
  its downloads, and the others are untouched. `Best`: by score, then A-Z, unrated ones last; with **Only my packs** a newer
  version still comes first. `RateUrl("end-of-dragons", 4)` is exactly
  `https://github.com/Marthisdil/GW2_Chat_Messages_Macro_Packs/issues/new?template=rate-a-pack.yml&pack=end-of-dragons&rating=4`;
  0, 6 and `"../x"` give `""`. `CommentsUrl` with a 60-character id has a label of 50. Settings: there and back; `"my_ratings"`
  with a wrong id, 0, 6, text, 501 entries; an older settings file.
- [ ] **Step 2: Run them, expect missing members. Step 3: Write it.** `ReadDownloads` becomes `ReadNumbers`, a struct per id.
- [ ] **Step 4: Run the tests** (also `PackFetchTests`), then commit.

### Task 5: The stars in the window

**Files:** Modify `src/Ui.cpp`, the language files, `docs/security-review.md` ("The ratings"), `.claude/rules/pack-library.md`,
`.claude/rules/ui.md`, `CHANGELOG.md`

- [ ] **Step 1: `void DrawStar(ImVec2 aCentre, float aRadius, bool aFilled, ImU32 aColour)`:** ten points of a five-pointed star;
  filled as five triangles and a pentagon (it isn't convex), otherwise its outline. Its size comes from the text's height.
- [ ] **Step 2: The list row:** star, average with one decimal and votes in front of **Downloads**, only with votes. The rows
  keep their height, and the row's tooltip says it in words.
- [ ] **Step 3: The details,** below the buttons: "Rated 4.6 by 12 players" (its own text for one player) or **Not rated yet**; with
  comments, the button **Read comments (5)**. For a pack in `s_Packs.Owned`: **Your rating** and five stars, which fill up to
  the mouse. A click calls `Storage::OpenPackRating` and, if the page opened, saves the stars. The tooltip says that GitHub's form
  opens, that a GitHub account is needed, that the rating is public, and that it counts once the form is sent.
- [ ] **Step 4: Best rated** in **Sort**, last. The filter row and the toolbar are `small-ui`'s work: nothing else changes there.
- [ ] **Step 5: Build, run the tests,** look at it with the picture tool as in task 3, with made-up packs and numbers.
- [ ] **Step 6: Docs and pictures of PR 2.** `/simplify` isn't needed. Ask about the review and audit. Open the PR.

---

## Docs, checks and pictures

**Wiki** (in the PR that builds it): `Get-Packs` (rating, **Best rated**, **Read comments**), a new page `Share-a-Pack` (both ways, what's
left out, notes, a new version; in `_Sidebar.md` and `Home.md` at the same place), `Share-Codes` (the library takes one),
`Import-and-Export`, `Files-and-Data` (`pack_credit`, `my_ratings`), `Reporting-a-Problem` untouched. README: one line.

**In-game checks:** session **AX. Rating and sharing packs**, tier 2 ("imports and packs", and private details). In PR 1 AX1 to AX5, in
PR 2 AX6 to AX8, each labelled `*(new, date)*`:

| Check | Priority | What it checks |
|---|---|---|
| AX1 | P2 | Notes: off at first, **Show them** shows all, the pasted code has none; ticked, it has them without the import line. Hotkeys and link files never |
| AX2 | P2 | The form opens filled in, signed in and signed out; the code pastes with Ctrl+V. The page is closed without sending |
| AX3 | P3 | A pack too big for a code: the message, the file, its folder, no notes in the file without the tick |
| AX4 | P3 | Limits and Chinese texts: the red lines, the grey button, what didn't fit and its **Copy** |
| AX5 | P3 | A folder with a mark: the new version tick puts the id into the form; without it the line about the author |
| AX6 | P3 | A star opens the form with the pack and the number; "Your rating" is still there after a restart |
| AX7 | P3 | No stars to click for a pack you don't have; **Best rated**; **Read comments** opens the right issues |
| AX8 | P4 | Both windows at the biggest text size, in German, and with Pie UI |

  In **What to run next** they get a table of their own, "Before the release with ratings and sharing", AX1 and AX2 first, apart
  from the smaller release's. No check submits anything unless the owner wants to share or rate a real pack.

**Pictures** (`tools/doc_pictures/`, Advanced options off):

| # | File | What | PR |
|---|---|---|---|
| 160 | `pack-share.png` | The share window with a made-up chain, filled in | 1 |
| 161 | `pack-share-notes.png` | The notes ticked and **Show them** open | 1 |
| 162 | `pack-share-too-big.png` | The message for a pack too big for a code | 1 |
| 163 | `pack-share-form.png` | GitHub's form with the code pasted (the owner, in a browser, not sent) | 1 |
| 164 | `pack-rating.png` | A pack's details with its average and **Your rating** | 2 |

  Made again: `get-packs.png` (#114) and every other picture and clip that shows the window's list or the **Export** menu (search
  `docs/images/`). #165 to #169 stay free.

**Clip:** suggest `clip-share-pack.gif` to the owner for `Share-a-Pack` (right-click, fill in, the button; 20 to 25 seconds): it takes
several steps in two windows. None for the stars: one picture shows them.

**In each PR's body:** Wiki, Pictures, Clips, Saved files (additive: `pack_credit` in PR 1, `my_ratings` and the sort `best` in PR 2),
Advanced options (no), Render-thread budget, and the review and audit result.

## The release

- **The full audit is required** (`docs/security-audit.md`: a new way for untrusted data): changes-only scans since the last logged one of
  each area whose files changed: **A** (`Exchange`, `PackShare`, `Storage`), **C** (`PackLibrary` and the Get packs window) and **D** (`Ui`,
  the rest). **B** has no change here; check that nothing else changed it. One area per session. All findings fixed or accepted first.
- Then the usual: AX1 to AX7 passed, the media check, the Raidcore page's content (rating and sharing are new), `set_version.ps1`
  with `Rel`, the owner's OK for the tag.
- After it: the packs repository's pin moves to the new release.
