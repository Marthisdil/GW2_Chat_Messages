// SPDX-License-Identifier: LGPL-3.0-only
#pragma once

// Button boxes (docs/design.md, "Button boxes"): a small window of ours on the screen that holds
// many on-screen buttons as coloured squares. These are the rules: the saved list of boxes and their
// squares ("button_boxes" in settings.json, an untrusted input), the limits, adding, moving and
// taking out, a square's label, the grid, where a window beside a box goes, when a schedule's box is out
// beside it, and when a drag ends. Ui.cpp draws them. A square is only an item's id and its look: nothing
// here opens, sends or changes the item, and nothing turns a schedule off. No Nexus or ImGui dependency.
// Tested by tests/ButtonBoxesTests.cpp.

#include <cstddef>
#include <cstdint>
#include <functional>
#include <string>
#include <vector>

#include <nlohmann/json_fwd.hpp>

#include "CustomColour.h"
#include "QuickWindow.h"

namespace ButtonBoxes
{
    using QuickWindow::Spot;
    using QuickWindow::Vec;

    constexpr const char* kSetting = "button_boxes";

    constexpr size_t kMaxBoxes = 10;
    constexpr size_t kMaxName  = 40; // characters, not bytes
    constexpr size_t kMaxLabel = 3;  // characters, not bytes
    constexpr int    kMinColumns = 1, kMaxColumns = 10, kDefaultColumns = 4;
    constexpr int    kMinSquare = 28, kMaxSquare = 56, kDefaultSquare = 40; // px at the base text size

    // One square: the item it stands for (a macro, folder or chain) and its look in this box.
    struct Square
    {
        uint64_t    Id = 0;
        std::string Label;  // 1 to kMaxLabel characters; empty: Default (made from the name)
        std::string Colour; // a FolderColours or CustomColour key, also one this version doesn't know; empty: Default
        std::string Ink;    // kInkWhite, kInkBlack, a CustomColour key or a newer version's; empty: Automatic (LabelColour)
    };

    struct Box
    {
        uint64_t            Id = 0;
        std::string         Name;
        bool                Shown    = true;
        bool                Locked   = false;
        bool                ShowName = true;
        int                 Columns  = kDefaultColumns;
        int                 SquarePx = kDefaultSquare;
        Spot                Place; // not valid: never moved
        std::vector<Square> Squares;
    };

    enum class EAdd
    {
        Added,
        AlreadyThere, // the item has a square in this box
        Full,         // every place is taken (OnScreenButtons::kMaxButtons, shared)
        Locked,
        NoBox,        // no such box, or no item
    };

    // One line, trimmed, at most kMaxName characters; empty when nothing is left.
    std::string CleanName(const std::string& aName);
    // At most kMaxLabel characters, without control or invisible ones. The game symbols' private
    // characters (U+E000 on, part 1b) are kept.
    std::string CleanLabel(const std::string& aLabel);

    // The button boxes, in the order they were made.
    class List
    {
    public:
        // Boxes and squares that aren't objects, have no valid id, repeat one, or come after the
        // limits are skipped; every other wrong field gets its start value.
        void FromJson(const nlohmann::json& aJson);
        nlohmann::json ToJson() const;

        const std::vector<Box>& Boxes() const { return m_Boxes; }
        const Box* Find(uint64_t aBox) const;
        const Square* FindSquare(uint64_t aBox, uint64_t aItem) const;
        size_t CountSquares() const; // hidden boxes' too
        bool   HasItem(uint64_t aItem) const;
        // How many of them have no square in any box, hidden ones included: an open schedule box that has
        // one takes no place of its own.
        size_t CountWithout(const std::vector<uint64_t>& aItems) const;
        // The shown box an item's schedule box is beside: aKeep while that one has it, else the first. 0: none.
        uint64_t HostOf(uint64_t aItem, uint64_t aKeep) const;

        // False: kMaxBoxes already, an id that's 0 or taken, or a name with nothing in it.
        bool AddBox(uint64_t aNewId, const std::string& aName);
        bool RemoveBox(uint64_t aBox);

        // A position is a gap: 0 is before the first square, the number of squares (or more) after the
        // last. aOthers: the places taken outside the button boxes.
        EAdd Add(uint64_t aBox, uint64_t aItem, size_t aAt, size_t aOthers);
        bool Move(uint64_t aBox, uint64_t aItem, size_t aGap); // false when locked or nothing changes
        bool Take(uint64_t aBox, uint64_t aItem);              // false when locked or not there
        // To another box, with its look; it needs no place more. Nothing changes unless it's Added.
        EAdd MoveTo(uint64_t aBox, uint64_t aItem, uint64_t aToBox, size_t aAt);
        bool RemoveItem(uint64_t aItem);                       // from every box, locked or not

        // Each is false when nothing changed.
        bool SetLook(uint64_t aBox, uint64_t aItem, const std::string& aLabel, const std::string& aColour, const std::string& aInk);
        bool Rename(uint64_t aBox, const std::string& aName);
        bool SetShown(uint64_t aBox, bool aOn);
        bool SetLocked(uint64_t aBox, bool aOn);
        bool SetShowName(uint64_t aBox, bool aOn);
        bool SetColumns(uint64_t aBox, int aColumns);   // brought within the limits
        bool SetSquarePx(uint64_t aBox, int aSquarePx); // brought within the limits
        bool SetPlace(uint64_t aBox, const Spot& aPlace);

        // Counts the changes, for Ui's caches.
        uint64_t Gen() const { return m_Gen; }

    private:
        Box* FindMutable(uint64_t aBox);
        template <typename T>
        bool Set(uint64_t aBox, T Box::*aField, const T& aValue);

        std::vector<Box> m_Boxes;
        uint64_t         m_Gen = 1;
    };

    // --- A square's look ----------------------------------------------------------------------------

    using CanDraw = std::function<bool(uint32_t)>; // a font has this character

    // Made from the name: the first letters of its first two words ("WvW Rally": "WR"), or the first
    // two characters of a single word ("Heal": "He"). What can't be drawn is left out, and so is a game
    // symbol's number, which means nothing in a name; with nothing left, a dot.
    std::string DefaultLabel(const std::string& aName, const CanDraw& aCanDraw);
    // The chosen label's characters that can be drawn, else the default one.
    std::string LabelOf(const Square& aSquare, const std::string& aName, const CanDraw& aCanDraw);
    // Black reads better than white on this colour (0..1; WCAG's contrast).
    bool DarkText(float aR, float aG, float aB);

    // "Symbol colour" (Square::Ink, saved as "symbol_colour"): what a square's symbol, letters, countdown and
    // corner mark are drawn in.
    constexpr const char* kInkWhite = "white";
    constexpr const char* kInkBlack = "black";
    // What they're drawn in on this colour: white, black or the custom colour that was chosen, and with any
    // other key black or white, the one that reads better. aOwnColour: the square has its own colour now, so
    // it isn't gold or greyed. On those it's always the one that reads better: a turn that waits must never
    // be hard to see.
    CustomColour::Rgb LabelColour(const std::string& aInk, bool aOwnColour, float aR, float aG, float aB);

    // --- A schedule's square ------------------------------------------------------------------------
    // The open box of a scheduled macro or schedule chain (ScheduleBoxes) that has a square in a shown
    // button box is beside that one, and only while it's out. It goes on counting either way.

    constexpr int kCountdownSquare = 36; // px at the base text size: from here up a countdown fits

    struct TurnFacts
    {
        bool     Awaits   = false; // ScheduleBoxes::Awaits
        bool     Alert    = false; // Box::Alert: a turn has just come
        unsigned Answered = 0;     // Box::Answered
    };
    struct SquareBox // not saved
    {
        uint64_t Host     = 0; // the button box it belongs to; 0: none, it's on the screen by itself
        bool     Out      = false;
        unsigned Answered = 0;
    };
    // Once a frame for each open box: a turn that comes takes it out, and one that's answered, skipped or
    // missed tucks it away. Seen for the first time it's out only when a turn is there.
    void Follow(SquareBox& aState, const List& aList, uint64_t aItem, const TurnFacts& aFacts);

    enum class EBoxClick
    {
        Out,      // it's out now, beside aBox
        Tucked,   // it was out there
        PointOut, // it's out beside another button box: nothing changed
    };
    EBoxClick Click(SquareBox& aState, uint64_t aBox, unsigned aAnswered); // on its square in aBox

    struct ScheduleFacts
    {
        bool Exists  = false; // in the library, not in the bin
        bool CanOpen = false; // its schedule is set
        bool On      = false; // its box is open
        bool Awaits  = false; // ScheduleBoxes::Awaits
        bool Waiting = false; // for the next turn
    };
    struct ScheduleLook
    {
        bool Greyed     = false; // a click does nothing
        bool Dimmed     = false; // off
        bool BrightMark = false; // its corner mark stays bright while the square is dimmed
        bool Gold       = false;
        bool Countdown  = false;
    };
    ScheduleLook LookOf(const ScheduleFacts& aFacts, int aSquarePx);

    // --- The grid -----------------------------------------------------------------------------------

    struct Rect
    {
        Vec Min, Max;
    };

    struct Grid
    {
        int   Columns = 1;
        int   Rows    = 1;
        float Square  = 0.0f;
        float Gap     = 0.0f;
        Vec   Size; // all the squares and the gaps between them; an empty box has one square's room
    };

    // aColumns, but no more than there are squares or than fit in aMaxWidth, and more when the rows
    // would be taller than aMaxHeight (as many as fit): the whole box stays on the screen.
    Grid MakeGrid(size_t aCount, int aColumns, float aSquare, float aGap, float aMaxWidth, float aMaxHeight);
    // Positions are from the grid's top left.
    Rect   SquareRect(const Grid& aGrid, size_t aIndex);
    size_t GapAt(const Grid& aGrid, size_t aCount, Vec aPoint); // the nearest gap, 0..aCount

    // --- Windows beside a box -----------------------------------------------------------------------

    // Where a window opened from a square goes: beside the box (aGap away), on the right when there's
    // room, else on the left, else on the side with more. Its top is level with the square's row
    // (aRowTop), or below the windows already open there (aOpen); a full column: the next one out.
    // Always on the screen. aTallest: the window's size at its tallest.
    Vec BesidePos(const Rect& aBox, float aRowTop, Vec aTallest, const std::vector<Rect>& aOpen, Vec aScreen, float aGap);

    // Where an open window is, from the box: it only moves with the box, or to stay on the screen.
    struct Beside
    {
        bool Placed = false;
        bool OnLeft = false; // of the box: its right edge is what stays
        bool Over   = false; // it was put over the box, as there was no other room
        Vec  Offset;
        // What its place was found for (Ui.cpp, BesideBox): the text size, its width, and the frames left in
        // which another width means another place (a new window's own size is only right after a few).
        float TextPx = 0.0f, Width = 0.0f;
        int   Fresh  = 0;
    };
    Beside KeepBeside(const Rect& aBox, Vec aPos, Vec aSize);
    Vec    BesideNow(const Beside& aBeside, const Rect& aBox, Vec aSize, Vec aScreen);
    // The screen's edge pushed it over the box, so BesidePos has to find it another place.
    bool   NeedsNewPlace(const Beside& aBeside, const Rect& aBox, Vec aPos, Vec aSize);

    // --- Dragging -----------------------------------------------------------------------------------

    // A window under the pointer. Box: 0 when it isn't a button box.
    struct WindowAt
    {
        uint64_t Box     = 0;
        bool     Dragged = false; // the one that's being dragged
    };

    // The button box a drag is over: the window in front of the others (aWindows: front to back) that
    // isn't dragged itself. 0: none, or something else is in front of it there.
    uint64_t DropTarget(const std::vector<WindowAt>& aWindows);

    struct DragFacts
    {
        bool ButtonDown = true;
        bool Drawn      = true;  // on-screen buttons are drawn this frame
        bool ItemThere  = true;  // the square or button is still there
        bool Locked     = false; // the box it's dragged from
        bool Pointer    = true;  // where the mouse is: ImGui may not know while another program is in front
    };

    enum class EDrag
    {
        GoesOn,
        LetGo,
        Cancelled, // nothing is moved
    };

    EDrag DragGoesOn(const DragFacts& aFacts);
}
