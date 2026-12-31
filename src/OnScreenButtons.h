// SPDX-License-Identifier: LGPL-3.0-only
#pragma once

// On-screen buttons (docs/design.md, "On-screen buttons"): a small window of ours with one button
// for a macro (a click sends it) or a folder (a click opens a window beside it listing the
// folder's contents, as the quick menu window does). These are the rules: the saved list of
// buttons ("screen_buttons" in settings.json: which macro or folder, where, locked, shown), the
// "show all" switch, where a button and its folder window go (always fully on the screen), what
// state a button is in (ready, dimmed, greyed with a reason), when a click counts (only a press
// that also started on it: SEC-071), when the folder window closes, and a label cut to fit.
// Ui.cpp draws them. Positions and sizes are screen pixels (ImGui's display size).
//
// A chain (docs/design.md, "Chained macros") uses the same window: its kind is EKind::Chain, its
// window adds the step counter and Prev/Next under the main button, and its entry in this list is
// the chain's id. Its step's rules are in ChainSteps.*.
// No Nexus or ImGui dependency. Tested by tests/OnScreenButtonsTests.cpp.

#include <cstddef>
#include <cstdint>
#include <functional>
#include <string>
#include <vector>

#include <nlohmann/json_fwd.hpp>

#include "QuickWindow.h"

namespace OnScreenButtons
{
    using QuickWindow::Spot;
    using QuickWindow::Vec;

    constexpr const char* kSetting      = "screen_buttons";       // the list of buttons
    constexpr const char* kShownSetting = "screen_buttons_shown"; // show/hide all: true or false (true when missing)

    constexpr size_t kMaxButtons     = 50;   // shown buttons, squares in button boxes and scheduled macros' open boxes; also the entries kept
    constexpr int    kAppearFrames   = 2;    // a window is drawn unseen (and takes no clicks) while its size settles
    constexpr float  kMaxLabelBasePx = 200.0f; // the longest label at the base text size (times the text size's scale)

    // What a button points at (docs/design.md, "On-screen buttons", "Chained macros"). The kind
    // isn't saved: it's found from the id.
    enum class EKind
    {
        Macro,
        Folder,
        Chain, // its window adds the step counter and Prev / Next under the main button
    };

    // One button. Id is the macro's or folder's id (a rename, move or reorder keeps it). No spot:
    // never moved, so it sits at DefaultPos. Shown: the editor's "Show a button on the screen" box
    // (a hidden one keeps its place for when it's shown again).
    struct Entry
    {
        uint64_t Id     = 0;
        Spot     Place;
        bool     Locked = false;
        bool     Shown  = true;
    };

    // "Show a button on the screen" for a node that has no entry yet, with every place taken.
    enum class ESet
    {
        Changed,
        Unchanged,
        Full,
    };

    class List
    {
    public:
        // Entries that aren't objects, have no valid 16-digit hex id, repeat an id, or come after
        // kMaxButtons are skipped; a broken place is dropped (the button goes to DefaultPos);
        // "locked" is false and "shown" true unless saved as a boolean.
        void FromJson(const nlohmann::json& aJson);
        nlohmann::json ToJson() const;

        const std::vector<Entry>& Entries() const { return m_Entries; }
        const Entry* Find(uint64_t aId) const;
        bool IsShown(uint64_t aId) const;
        size_t CountShown() const;

        // Ticks or unticks the box: adds an entry when there's none. Full when the shown buttons and
        // aOthers (squares in button boxes, scheduled macros' open boxes) take every place. Unticking
        // keeps the entry (and its place) until kMaxButtons are kept: then the oldest hidden one goes
        // to make room for a new one.
        ESet SetShown(uint64_t aId, bool aOn, size_t aOthers = 0);
        bool SetLocked(uint64_t aId, bool aOn);
        bool SetPlace(uint64_t aId, const Spot& aPlace);
        bool Remove(uint64_t aId);

        // Counts the changes, for Ui's cache of what each entry points at.
        uint64_t Gen() const { return m_Gen; }

    private:
        Entry* FindMutable(uint64_t aId);
        std::vector<Entry> m_Entries;
        uint64_t           m_Gen = 1;
    };

    // The "show all" switch: true unless saved as false.
    bool ShownFromSettings(const nlohmann::json& aSettings);

    // A button is drawn when every button is shown, its own box is ticked and the game is in
    // gameplay (not a loading screen, character select or cutscene).
    bool Visible(bool aAllShown, bool aEntryShown, bool aInGameplay);

    // Where a never-moved button goes: a little left of the screen's middle, each next one
    // (aIndex) a step lower and to the right, then clamped.
    Vec DefaultPos(size_t aIndex, Vec aSize, Vec aScreen, float aStep);
    // Where a button goes this frame: its place scaled to this screen (QuickWindow::AtSpot), or
    // DefaultPos; always fully on the screen.
    Vec ButtonPos(const Entry& aEntry, size_t aIndex, Vec aSize, Vec aScreen, float aStep);

    // Where a folder button's window goes: beside the button (aGap away), on the right when it
    // fits there, else on the left when it fits there, else on the side with more room; its top
    // level with the button's; then fully on the screen (QuickWindow::Clamp).
    Vec FolderWindowPos(Vec aButtonMin, Vec aButtonMax, Vec aSize, Vec aScreen, float aGap);
    // The tallest a folder window may be (then its list scrolls): QuickWindow::MaxHeight.
    float FolderMaxHeight(float aScreenH);

    // SEC-071: a release over a button or a row only acts when the press also started on it, so a
    // drag on the game (turning the camera) that ends over it never sends.
    bool PressStartedIn(Vec aPress, Vec aMin, Vec aMax);

    // What a button can do now.
    enum class EState
    {
        Ready,    // a click sends the macro, or opens the folder's window
        Missing,  // the macro or folder is gone (greyed, the reason on hover)
        Trashed,  // it's in the trash bin (greyed)
        Blocked,  // a macro using an advanced option while Advanced options is off (greyed)
        Inactive, // a macro that isn't active on this map (dimmed; a click does nothing)
        Empty,    // a folder with nothing active on this map, or a chain with no macros (dimmed; a click does nothing)
    };

    struct Facts
    {
        bool Exists     = false; // in the library (not the trash bin)
        bool InTrash    = false;
        bool IsFolder   = false;
        bool Blocked    = false; // a macro: Advanced::Blocked
        bool ActiveHere = false; // a macro: its filters and its folders' match this map
        bool HasActive  = false; // a folder: an active macro somewhere inside
        bool IsChain    = false; // a chain: Blocked and ActiveHere are its current macro's
        bool HasSteps   = false; // a chain: it has a macro
    };

    EState StateOf(const Facts& aFacts);
    bool   Acts(EState aState);   // a click does something: Ready only
    bool   Greyed(EState aState); // Missing, Trashed, Blocked
    bool   Dimmed(EState aState); // Inactive, Empty

    // Why a folder button's window closes this frame (None: it stays open).
    enum class EClose
    {
        None,
        Toggle,       // its button clicked again (or another folder button opened its window)
        Sent,         // a macro in it started sending (or is waiting for chat)
        ButtonGone,   // its button is hidden, every button is hidden, or its folder can't open now
        NotGameplay,  // a loading screen, character select or cutscene
        MapChanged,
        FocusLost,    // the game isn't the window in front any more
        ClickOutside, // a click on neither the window, a pop-up of it, nor its own button
    };

    struct CloseFacts
    {
        bool Toggled        = false;
        bool Sent           = false;
        bool ButtonGone     = false;
        bool InGameplay     = true;
        bool MapChanged     = false;
        bool GameFocused    = true;
        bool ClickedOutside = false;
    };

    EClose Decide(const CloseFacts& aFacts);

    // aText cut to fit aMaxW (as aWidth measures it), ending in "..." when cut, never inside a
    // UTF-8 character. Fits already: unchanged. Even "..." doesn't fit: "...".
    std::string FitLabel(const std::string& aText, float aMaxW, const std::function<float(const std::string&)>& aWidth);

    // --- A chain's window (docs/design.md, "Chained macros") ---------------------------------------
    // Its rows: the title row, the step button across the whole width, then Prev at the left,
    // Start over in the middle (only on the last step) and Next at the right. The width fits the
    // widest of the title row, the chain's longest step and the bottom row, Start over's room
    // included (StartOver 0 for a chain that never shows it), so it stays the same while the
    // chain steps. Widths are what the caller measured; a negative one counts as 0.
    struct ChainWidths
    {
        float Title     = 0.0f; // the whole title row, the grip included
        float Step      = 0.0f; // the widest step button
        float Prev      = 0.0f;
        float StartOver = 0.0f;
        float Next      = 0.0f;
        float Spacing   = 0.0f; // between the bottom row's buttons
    };

    struct ChainRows
    {
        float Width      = 0.0f; // the step button's width, and the bottom row's
        float StartOverX = 0.0f; // from the row's left edge
        float NextX      = 0.0f;
    };

    ChainRows ChainLayout(const ChainWidths& aW);
}
