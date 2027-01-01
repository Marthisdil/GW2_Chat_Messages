# Custom Colours: Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** A wheel button beside the colour buttons opens a picker, so a folder, chain, schedule chain or button box square can have any colour, from a wheel or a hex, RGB or HSV code.

**Architecture:** A custom colour is a key of its own (`rgb-3fa9f5`) in the fields there already are. A new module without ImGui, `CustomColour`, holds every rule: keys, codes, contrast, the open picker's draft and the recent colours.
`FolderColours::ColourOf` answers for both kinds of key, and everything that draws asks it. `Ui.cpp` draws the picker around ImGui's hue wheel and changes the library or the button box once, when it closes.

**Tech Stack:** C++17, MSVC, nlohmann json, Dear ImGui 1.80, Nexus API 6.

**Spec:** `docs/design.md`, "Custom colours" (approved by the owner 2027-01-01).

**Branch:** `feature/custom-colours`, from `main` at `ea57696`, in the worktree `.claude/worktrees/custom-colours`. One pull request.

## Decisions the design leaves open

1. **The draft is in `CustomColour` too** (`CustomColour::Draft`), not in `Ui.cpp`: the exact bytes, the kept hue and "nothing changed" are the parts that go wrong, and there they can be tested.
2. **While the picker is open, its wheel button shows the draft.** The swatches' frame stays on the saved colour until it closes.
3. **Typing exactly one of the eight colours' codes** saves the custom key, not the palette's: a later version may retune the palette, and a typed code must stay as typed.
4. **`DarkLabel` is replaced by `LabelColour`,** which returns bytes; `DarkText` stays.

## Global Constraints

- x64, C++17, builds with v143 and v145. ImGui stays 1.80. Nothing in `vendor/` is edited.
- A custom key is `rgb-` and exactly six of `0-9a-f`. No palette key may start with `rgb-`.
- Saved files: **additive**, no `kFormatVersion` change. `"recent_colours"` is new in `settings.json`, at most 8, never exported.
- The input path's files aren't touched, and `SendInput`, the clipboard code and the WndProc hook aren't either.
- Nothing is saved, and `s_TreeGen` doesn't change, while a colour is dragged or typed.
- Only **Cancel** drops the new colour. Every other way of closing keeps it.
- The warning is under a contrast of 3 to 1 with the window's background, for an item's own custom colour only.
- Not behind Advanced options. Everything works the same with the box off and on.
- Every text goes through `T` or `TX`, in all four languages, in the task that adds it (`tools\localization.ps1 -Write`; the tests fail otherwise). Sizes go through `Px()` or are measured.
- "The tests" are `tools\run_tests.ps1`, exit code 0. "The build" is the local Release build in `CLAUDE.md`, in this worktree, without new warnings. A new worktree needs `git submodule update --init` first.
- `docs/todo.md` isn't edited here (Sonnet session).

## Review Focus

1. **The colour is grey or black** and the player turns the ring or types a hue: the hue isn't lost, and the ring doesn't jump to red (task 1: the draft keeps hue and saturation).
2. **Hostile or hand-edited colour keys** (`RGB-3FA9F5`, `rgb-3fa9f`, `rgb-3fa9f5a`, `rgb-3fa9f5` with a zero byte after it) in `macros.json`, an import and `"recent_colours"`: never half read, never a crash (tasks 1 and 2).
3. **The folder or square is deleted while its picker is open,** or **Change look...** closes with it: no crash, and the colour never lands on another item (task 3: found again by id at the end; task 4: box id and item id).
4. **The same item in two button boxes:** the draft shows and is saved only in the box whose picker is open (task 4).
5. **Ctrl+Z in a code box after the wheel changed its text:** ImGui's old undo steps could write outside the text (SEC-092, SEC-093). Every code box goes through `InputString` or `InputNumber`, which call `ForgetOldUndo` (task 3).

---

### Task 1: The rules (`CustomColour`)

**Files:** Create `src/CustomColour.h`, `src/CustomColour.cpp`, `tests/CustomColourTests.cpp`. Modify `tests/TestMain.cpp`, `tools/run_tests.ps1` (both lists), `GW2_Chat_Messages.vcxproj` (`ClCompile` and `ClInclude`).

**Interfaces (produces):**
```cpp
namespace CustomColour
{
    struct Rgb { uint8_t R = 0, G = 0, B = 0; };   // with == and !=
    struct Hsv { float H = 0.0f, S = 0.0f, V = 0.0f; }; // each 0..1

    std::string KeyOf(const Rgb& aColour);                    // "rgb-3fa9f5"
    bool        FromKey(const std::string& aKey, Rgb& aOut);  // false: aOut is left alone
    std::string HexOf(const Rgb& aColour);                    // "#3FA9F5"
    // "#3FA9F5", "3fa9f5", spaces around it; "#3AF" and "3af" only when aFinished (Enter, or the box was left).
    bool        FromHex(const std::string& aText, bool aFinished, Rgb& aOut);
    Hsv         ToHsv(const Rgb& aColour);
    Rgb         ToRgb(const Hsv& aColour);                    // rounded; out of range is clamped

    constexpr float kReadable = 3.0f;
    float Luminance(float aR, float aG, float aB);            // 0..1 in, WCAG's sum out (from ButtonBoxes::DarkText)
    float Contrast(float aLuminance, float aOther);           // 1..21, either order

    // The colour in an open picker. Nothing is saved from it until the picker closes.
    class Draft
    {
    public:
        void Start(const std::string& aKey, const Rgb& aShown); // the saved key ("" for the default) and how it looks now
        void SetRgb(const Rgb& aColour);            // the same colour as now: no change
        void SetHsv(const Hsv& aColour);            // from the wheel; the same as now: no change
        void SetRgbPart(int aPart, int aValue);     // 0 R, 1 G, 2 B; clamped to 0..255
        void SetHsvPart(int aPart, int aValue);     // 0 H (0..360), 1 S, 2 V (0..100); clamped; the other two stay exact
        void UseBefore();
        const Rgb& Now() const;
        const Rgb& Before() const;
        const Hsv& NowHsv() const;
        const std::string& Key() const;             // what to save: the key it started with until it's changed
        bool Changed() const;                       // Key() isn't the one it started with
    };

    constexpr const char* kRecentSetting = "recent_colours";
    constexpr size_t      kMaxRecent     = 8;
    class Recent
    {
    public:
        void Picked(const std::string& aKey);       // to the front, once; not a custom key: ignored
        const std::vector<std::string>& Keys() const;
        void FromJson(const nlohmann::json& aJson); // untrusted; looks at no more than 100 entries
        nlohmann::json ToJson() const;
    };
}
```
`Draft::SetRgb` takes over the old hue when the new colour is grey, and the old hue and saturation when it's black. The key changes only when the bytes do: turning the ring on a grey moves the hue alone.

- [x] **Step 1: Write the failing tests** in `tests/CustomColourTests.cpp` (`RunCustomColourTests`, called from `TestMain.cpp`):

```cpp
static void TestKeys()
{
    CHECK(KeyOf({0x3F, 0xA9, 0xF5}) == "rgb-3fa9f5" && KeyOf({0, 0, 0}) == "rgb-000000");
    Rgb c{1, 2, 3};
    for (const std::string& bad : {std::string(""), std::string("blue"), std::string("rgb-"), std::string("rgb-3fa9f"), std::string("rgb-3fa9f5a"),
                                   std::string("rgb-3FA9F5"), std::string("RGB-3fa9f5"), std::string("rgb-3fa9fg"), std::string("rgb- 3fa9f"),
                                   std::string("rgb-3fa9f5\0", 11)})
        CHECK(!FromKey(bad, c) && c == Rgb{1, 2, 3});
    CHECK(FromKey("rgb-3fa9f5", c) && c == Rgb{0x3F, 0xA9, 0xF5});
    CHECK(MacroTree::ValidColourKey(KeyOf(c))); // older versions keep it
    for (size_t i = 0; i < FolderColours::Count(); i++) CHECK(std::string(FolderColours::Palette()[i].Key).rfind("rgb-", 0) != 0);
}

static void TestHex()
{
    Rgb c;
    for (const char* good : {"#3FA9F5", "3FA9F5", "#3fa9f5", "  3fA9f5 "}) { c = {}; CHECK(FromHex(good, false, c) && c == Rgb{0x3F, 0xA9, 0xF5}); }
    CHECK(!FromHex("#3AF", false, c) && FromHex("#3AF", true, c) && c == Rgb{0x33, 0xAA, 0xFF});
    c = {1, 2, 3};
    for (const char* bad : {"", "#", "##3FA9F5", "#3FA9F", "#3FA9F5FF", "#GGGGGG", "3FA 9F5", "0x3FA9F5", "-3FA9F", "blue"})
        CHECK(!FromHex(bad, true, c) && c == Rgb{1, 2, 3});
    CHECK(HexOf({0x3F, 0xA9, 0xF5}) == "#3FA9F5");
}

static void TestHsv()
{
    for (int r = 0; r <= 255; r += 5)
        for (int g = 0; g <= 255; g += 5)
            for (int b = 0; b <= 255; b += 5) { const Rgb c = Make(r, g, b); CHECK(ToRgb(ToHsv(c)) == c); }
    for (int v = 0; v <= 255; v++) CHECK(ToRgb(ToHsv(Make(v, v, v))) == Make(v, v, v));
    CHECK(ToRgb({1.0f, 1.0f, 1.0f}) == Rgb{255, 0, 0});          // 360 degrees is 0
    CHECK(ToRgb({-5.0f, 9.0f, NAN}) == ToRgb({0.0f, 1.0f, 0.0f})); // never undefined
}

static void TestContrast()
{
    CHECK(Near(Contrast(Luminance(0, 0, 0), Luminance(1, 1, 1)), 21.0f) && Near(Contrast(0.5f, 0.5f), 1.0f));
    CHECK(Contrast(0.1f, 0.7f) == Contrast(0.7f, 0.1f));
    const float dark = Luminance(0.06f, 0.06f, 0.06f);
    for (size_t i = 0; i < FolderColours::Count(); i++)
        CHECK(Contrast(Luminance(FolderColours::Palette()[i].R, FolderColours::Palette()[i].G, FolderColours::Palette()[i].B), dark) >= kReadable);
    CHECK(Contrast(Luminance(0, 0, 1), dark) < kReadable && Contrast(Luminance(0, 0, 0), dark) < kReadable);
}

static void TestDraft()
{
    Draft d;
    d.Start("blue", {122, 173, 252});
    CHECK(d.Key() == "blue" && !d.Changed());
    d.SetRgb(d.Now());    CHECK(!d.Changed());
    d.SetHsv(d.NowHsv()); CHECK(!d.Changed());
    d.SetRgb({0x3F, 0xA9, 0xF5});
    CHECK(d.Key() == "rgb-3fa9f5" && d.Changed() && d.Now() == Rgb{0x3F, 0xA9, 0xF5});
    CHECK(Shown(d) == "205 74 96"); // the three HSV boxes, rounded
    const Hsv was = d.NowHsv();
    d.SetHsvPart(0, 120);
    CHECK(d.NowHsv().S == was.S && d.NowHsv().V == was.V);
    d.UseBefore();
    CHECK(d.Key() == "blue" && !d.Changed() && d.Now() == d.Before());

    d.Start("", {0, 0, 255});
    d.SetHsvPart(1, 0); // white: the hue is still blue
    CHECK(d.Now() == Rgb{255, 255, 255});
    d.SetHsvPart(1, 100);
    CHECK(d.Now() == Rgb{0, 0, 255});
    d.SetRgb({128, 128, 128}); // typed grey, then saturation again
    d.SetHsvPart(0, 120); CHECK(d.Key() == "rgb-808080"); d.SetHsvPart(0, 240); // the hue alone
    d.SetHsvPart(1, 100);
    CHECK(d.Now() == Rgb{0, 0, 128});
    d.SetRgb({0, 0, 0});
    d.SetHsvPart(2, 100);
    CHECK(d.Now() == Rgb{0, 0, 255});
    d.SetRgbPart(0, 999); d.SetRgbPart(1, -4);
    CHECK(d.Now() == Rgb{255, 0, 255});
    d.SetHsvPart(0, 9999); CHECK(Shown(d).rfind("360 ", 0) == 0);
}

static void TestRecent()
{
    Recent r;
    for (int i = 0; i < 10; i++) r.Picked(KeyOf(Make(i, 0, 0)));
    CHECK(r.Keys().size() == kMaxRecent && r.Keys().front() == "rgb-090000");
    r.Picked("rgb-050000"); CHECK(r.Keys().size() == kMaxRecent && r.Keys().front() == "rgb-050000");
    r.Picked("blue");       CHECK(r.Keys().front() == "rgb-050000");
    Recent s; s.FromJson(r.ToJson()); CHECK(s.Keys() == r.Keys());
    for (const char* bad : {"null", "{}", "5", "\"rgb-000000\""}) { s.FromJson(json::parse(bad)); CHECK(s.Keys().empty()); }
    s.FromJson(json::parse(R"([5, "blue", "rgb-00000g", "rgb-000001", [], "rgb-000001", "RGB-000002", "rgb-000003"])"));
    CHECK(s.Keys() == std::vector<std::string>({"rgb-000001", "rgb-000003"}));
}
```
  `Make`, `Near` and `Shown` (the HSV boxes' text, `lround` of H * 360, S * 100, V * 100) are helpers in this file.

- [x] **Step 2: Run the tests.** Expected: the build of the tests fails, as `CustomColour.h` has no such functions.
- [x] **Step 3: Write `src/CustomColour.*`** to the interface. Only comparisons of single characters for the hex digits (no `strtoul`, which takes signs and `0x`). No Nexus, ImGui or windows.h.
- [x] **Step 4: Run the tests.** Expected: exit code 0.
- [x] **Step 5: Commit** "Add the rules for custom colours".

### Task 2: Custom colours are known everywhere

**Files:** Modify `src/FolderColours.h/.cpp`, `src/MacroTree.cpp` (`HasUnknownColour`), `src/ButtonBoxes.h/.cpp`, `src/Ui.cpp` (the places that draw), `docs/macros.schema.json`, `tools/pack_check/build.ps1`. Test `tests/MacroTreeTests.cpp`, `tests/FormatTests.cpp`, `tests/ButtonBoxesTests.cpp`, `tests/SchemaTests.cpp`, `tests/PackCheckTests.cpp`.

**Interfaces:**
- Consumes: `CustomColour::FromKey`, `Luminance`, `Rgb`.
- Produces:
```cpp
// FolderColours.h: one of the eight or a custom colour, 0..1. False ("" and unknown keys): draw the default.
bool ColourOf(const std::string& aKey, float& aR, float& aG, float& aB);
// ButtonBoxes.h, in place of DarkLabel: what the symbol, letters, countdown and corner mark are drawn in.
CustomColour::Rgb LabelColour(const std::string& aInk, bool aOwnColour, float aR, float aG, float aB);
// Ui.cpp: false when aKey gives no colour
bool KeyColour(const std::string& aKey, ImVec4& aOut);
```

- [x] **Step 1: Write the failing tests.**
  - `MacroTreeTests`, `TestFolderColours`: `ColourOf` gives each palette entry's own numbers, `rgb-ff0000` gives 1, 0, 0, and `""`, `mauve_2`, `rgb-12` and `rgb-3fa9fg` are false. A folder with `"rgb-3fa9f5"` and one with `"rgb-12"` both survive `FromJson` and `ToJson` as they are, without a warning; `HasUnknownColour` is false for the first and true for the second.
  - `FormatTests`, beside the newer-colour check: a folder, a chain and a schedule chain with `"rgb-3fa9f5"` keep it through `ExportJson`, `FromJsonText` and `Apply` (new and Replace), and `HasNewerData` is false.
  - `ButtonBoxesTests`, `TestSymbolColour`: the `DarkLabel` checks become
```cpp
const Rgb black{0, 0, 0}, white{255, 255, 255}, blue{0x3F, 0xA9, 0xF5};
for (const float v : {0.0f, 1.0f})
{
    const Rgb best = v == 1.0f ? black : white;
    CHECK(LabelColour(kInkWhite, true, v, v, v) == white && LabelColour(kInkBlack, true, v, v, v) == black);
    CHECK(LabelColour("rgb-3fa9f5", true, v, v, v) == blue);
    for (const char* ink : {"", "gold", "blue", "rgb-12"}) CHECK(LabelColour(ink, true, v, v, v) == best);
    for (const char* ink : {"", kInkWhite, kInkBlack, "rgb-3fa9f5"}) CHECK(LabelColour(ink, false, v, v, v) == best); // gold or greyed
}
```
    and a square with `"colour": "rgb-3fa9f5", "symbol_colour": "rgb-112233"` comes out of `ToJson` unchanged.
  - `SchemaTests`: the examples are the palette's keys plus `rgb-3fa9f5`; the pattern matches it.
  - `PackCheckTests`, in the cleaning test: the outer folder's colour becomes `rgb-3fa9f5` and is in `once.PackJson`; the inner folder keeps `no-such-colour`, a second inner one gets `rgb-12`, and the message is now "2 folder colours were".
- [x] **Step 2: Run the tests.** Expected: the build of the tests fails on `ColourOf` and `LabelColour`.
- [x] **Step 3: Implement.** `HasUnknownColour` asks `ColourOf`. `DarkText` uses `CustomColour::Luminance`. In `Ui.cpp`, `KeyColour` replaces `FolderColours::Find` in `FolderColourVec`, `SquareColour` (twice), the button picker's rows (twice) and the "newer version" line of `DrawFolderColourRow`; `DrawSquare` takes `textVec` from `LabelColour` (an empty ink without `aState.Ink`). `grep -n "FolderColours::Find" src` then finds nothing outside `FolderColours.cpp`. The comment at the top of `FolderColours.h` ("never RGB") and the schema's description and examples say what's true now. `CustomColour` goes into the list in `tools/pack_check/build.ps1`.
- [x] **Step 4: Run the tests, the build and** `tools\pack_check\build.ps1 -Test`. Expected: all pass.
- [x] **Step 5: Commit** "Read and draw custom colours".

### Task 3: The picker, for folders, chains and schedule chains

**Files:** Modify `src/Ui.cpp`, `localization/*.json`.

**Interfaces:**
- Consumes: `CustomColour::Draft`, `Recent`, `KeyColour`.
- Produces (all in `Ui.cpp`):
```cpp
enum class EPick { None, Item, Square, SquareInk };
struct PickTarget { EPick What = EPick::None; uint64_t Id = 0; uint64_t Box = 0; }; // Box: 0 for an item; with ==
struct ColourPicker
{
    PickTarget               Target;             // What == None: closed
    CustomColour::Draft      Draft;
    std::vector<std::string> Recent;             // as they were when it opened
    std::string              Hex;                // the box's text while it's typed in
    bool                     OpenRequest = false, Cancelled = false;
    int                      DrawnFrame = -1;    // ImGui::GetFrameCount() when it was last drawn
};
ColourPicker         s_Picker;
CustomColour::Recent s_RecentColours;

bool Drafted(const PickTarget& aTarget, ImVec4& aOut);      // the draft's colour, while this target's picker is open
bool WheelButton(const PickTarget& aTarget, const std::string& aKey, const ImVec4& aShown); // opens the picker; draws the frame for a custom key
bool DrawColourSwatches(std::string& aKey, const ImVec4& aDefault, const PickTarget& aTarget); // now with the wheel button last
void DrawColourPicker(bool aSquares);                       // the pop-up; called at the ID level it opens on
void StepColourPicker();                                    // once a frame after every window: closes and saves
```

- [x] **Step 1: The row.** `DrawColourSwatches` ends with `row.Next(size)` and `WheelButton`. The ring is 12 short thick segments between two radii, each in its hue; the middle is filled with the colour for a custom key or an open draft. Tooltip `T("Custom colour...")`. A click calls `s_Picker.Draft.Start(aKey, aShown)`, copies the recent colours and sets `OpenRequest`.
- [x] **Step 2: The draft shows.** `FolderColourVec` first asks `Drafted({EPick::Item, aFolder.Id, 0}, ...)`.
- [x] **Step 3: The pop-up.** `DrawColourPicker(false)` is called in the library window beside `DrawPurgePopup()`, and does nothing unless the target is an item (`aSquares` false) or a square (true). `"##colour_picker"`, opaque background. In order: the wheel with **New** and **Before** beside it, the boxes, the warning's line, **Recent:**, **OK** and **Cancel**.
  - The wheel: `ImGui::ColorPicker3("##wheel", hsv, flags)` with exactly `PickerHueWheel | InputHSV | DisplayRGB | Uint8 | NoAlpha | NoInputs | NoSidePreview | NoSmallPreview | NoLabel | NoTooltip | NoOptions | NoDragDrop`. Width `Px(200.0f)`, less when the screen's height hasn't room for the rest (at least `Px(100.0f)`). A change goes to `Draft.SetHsv`.
  - **New** and **Before** are `ColorButton`s with their word above; a click on **Before** calls `UseBefore`.
  - **Hex:** `InputString("##hex", "", ...)`. While it's active its text is the player's, and each change tries `FromHex(text, false, ...)`. On Enter or when it's left, `FromHex(text, true, ...)`, then the text is `HexOf(Draft.Now())` again. While it isn't active the text is always that.
  - **RGB:** and **HSV:** three `InputNumber`s each, step 0, wide enough for "000", into `SetRgbPart` and `SetHsvPart`, only for the box that changed. Tooltips: Red, Green, Blue (there already), Hue, Saturation, Brightness.
  - The warning: `T("Hard to read on this background.")` in `kWarnColor`, or an empty line of the same height. Only for an item with a custom draft whose `Contrast` with `ImGuiCol_WindowBg` is below `kReadable`.
  - **Recent:** swatches from `s_Picker.Recent`, with the hex code as the tooltip; no row when it's empty.
  - **OK** closes the pop-up; **Cancel** sets `Cancelled` and closes it.
- [x] **Step 4: Closing.** `StepColourPicker` is called in `Ui::Render` right before `GameCursor::Pop()`. It does nothing while the picker is closed or `DrawnFrame` is this frame. Else, unless `Cancelled` or `!Draft.Changed()`: for an item, `s_Tree.Find(Id)`, and when it's there and not a macro (`!IsMacro()`), its `Colour` becomes `Draft.Key()` and `MarkDirty()` runs. If `CustomColour::FromKey` takes the key, `s_RecentColours.Picked` and a save of `"recent_colours"` with `Storage::SaveSetting`. Then `s_Picker = {}`. `"recent_colours"` is read beside `BoxSymbols::kSetting`, and both are reset in `Shutdown` beside `s_BoxSymbols`.
- [x] **Step 5: Texts.** `tools\localization.ps1 -Write`, then the new texts in `de`, `fr`, `es` and `pt-br`.
- [x] **Step 6: The tests and the build.** Expected: both pass, no new warnings.
- [x] **Step 7: Try it with the picture tool** (`tools/doc_pictures`, a throwaway script, never committed), on the setup "2. The library window": open the picker on `Raids`; drag on the ring; type `#3AF` and Enter; type 0 in all three RGB boxes (the warning shows); Ctrl+Z in the hex box after a drag; then each way of closing: **OK**, **Cancel**, a click on the tree, the library's X. Expected: the name in the tree follows at once, only **Cancel** brings the old colour back, **Recent:** has the kept ones, and the picker fits on a 1280 x 720 screen at the largest text size.
- [x] **Step 8: Commit** "Add the colour picker to folders and chains".

### Task 4: The picker for a square

**Files:** Modify `src/Ui.cpp`.

**Interfaces:**
- Consumes: everything task 3 produces.
- Produces: `ImVec4 SquareColour(const ButtonBoxes::Square& aSquare, const Node* aItem, uint64_t aBox)` (0: without a draft) and `const std::string& InkOf(uint64_t aBox, const ButtonBoxes::Square& aSquare)` (the draft's key while that square's **Symbol colour** picker is open).

- [x] **Step 1: The draft shows.** The three callers of `DrawSquare` pass their box's id to `SquareColour` and set `SquareState::Ink` from `InkOf`. The **Default** swatch (`plain`) passes 0.
- [x] **Step 2: The rows.** `DrawSquareLook` gives `DrawColourSwatches` the target `{EPick::Square, item, box}`. `DrawInkRow` gets its target and ends with `WheelButton` after **Black**, in both its one-line and its wrapped form, and `InkRowWidth` counts it. The wheel button's colour there is what the label is drawn in now. The `swatches` width counts `FolderColours::Count() + 2`.
- [x] **Step 3: The pop-up.** `DrawSquareLook` calls `DrawColourPicker(true)` right before its `EndPopup`.
- [x] **Step 4: Closing.** `StepColourPicker` for a square: `s_ButtonBoxes.FindSquare(Box, Id)`, and when it's there `SetLook` with its label and the one colour that changed, then `SaveButtonBoxes()`.
- [x] **Step 5: The tests and the build.** Expected: both pass, no new warnings.
- [x] **Step 6: Try it with the picture tool:** the same item in two button boxes, a custom colour in one of them (the other doesn't change, neither while dragging nor after); a custom **Symbol colour**, where the countdown and corner mark follow; a click outside both pop-ups (kept); **Default look** (both gone); **Change look...** in German at the largest text size (both rows fit or wrap).
- [x] **Step 7: Commit** "Add the colour picker to button box squares".

### Task 5: Docs, checks and pictures

**Files:** Modify `CHANGELOG.md`, `docs/design.md` ("Custom colours": built; "Folder colours", "Button boxes"), `docs/wiki/The-Macro-Library.md`, `docs/wiki/Button-Boxes.md`, `docs/security-review.md`, `docs/security-audit.md` (area A), `docs/in-game-tests.md`, `docs/screenshots.md`, `.claude/rules/library.md`, `.claude/rules/ui.md`. Create `tools/doc_pictures/scripts/colour-picker.txt`, `docs/images/colour-picker.png`.

- [x] **Step 1: The docs.** The wiki explains the wheel button, the codes (with "for a CMYK or Pantone colour, look up its hex code and type that"), what closes and keeps, and the warning. `security-review.md` gets `"recent_colours"` and the custom key, beside the button boxes' symbols. `library.md`'s `paths:` and text get `CustomColour`.
- [x] **Step 2: In-game checks,** with the next free numbers, in "What to run next", their sessions and the Progress table:
  - AA, P3: a folder's custom colour by wheel and by code, each way of closing, the same after a restart.
  - AA, P3: with the frame recorder, a large library open and the colour dragged for ten seconds: no more milliseconds a frame than with the picker open and untouched.
  - BA, P3: both colours of a square, also of an item in two boxes, and a schedule's square that turns gold (its symbol is black or white then).
  - J, P3: an export with a custom colour imported in release 2027.01.01.0000: **NEWER VERSION** in the preview, the default colour after it, and the custom one again when that library is opened in this build.
- [x] **Step 3: Pictures.** `colour-picker.png`, number 188: the picker over the library with `Raids` in `#3FA9F5` and three recent colours. Again, as the row has a new button: `folder-colours.png` and the six scripts that open **Change look...** or draw a colour row (`grep -l "Colour:\|Change look" tools/doc_pictures/scripts/*.txt`; their `right by` offsets to a swatch don't move). Look through `docs/images/` for other pictures with a folder's or chain's details (`chain-details`, `chain-note`, `pack-folder-details`, `schedule-chain-page`, `clip-organise.gif` ...) and run each script whose picture shows the row. Then `tools\update_screenshots.ps1`.
- [x] **Step 4: The tests** (they read the two lists). Expected: exit code 0.
- [x] **Step 5: Commit** the docs and the pictures: "Document custom colours and take their pictures".

### Task 6: Finish

- [x] **Step 1:** The screenshots script, the Release build, the tests, `tools\pack_check\build.ps1 -Test` and `tools\run_audit.ps1 -Tests`. Expected: all clean.
- [x] **Step 2:** Ask the owner: code review and quick audit, code review only, or skip. The input path isn't touched, so the review is **medium**. Fix what's real on this branch.
- [ ] **Step 3:** On the owner's OK, push and open the pull request. Its body says: additive saved files; "Render-thread budget: one short key read for each drawn folder row, 12 segments for each wheel button"; wiki pages changed; "Pictures: ..."; "Clips: none needed"; the review and audit lines; and that the release with it is a **major** one.
- [ ] **Step 4:** Tell the owner what follows the release: the packs repository's pin.
