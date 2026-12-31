// SPDX-License-Identifier: LGPL-3.0-only
#pragma once

// Button boxes (docs/design.md, "Button boxes"): a small window of ours on the screen that holds
// many on-screen buttons as coloured squares. These are the rules: the saved list of boxes and their
// squares ("button_boxes" in settings.json, an untrusted input), the limits, adding, moving and
// taking out. Ui.cpp draws them. A square is only an item's id and its look: nothing here opens,
// sends or changes the item. No Nexus or ImGui dependency. Tested by tests/ButtonBoxesTests.cpp.

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

#include <nlohmann/json_fwd.hpp>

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
        std::string Colour; // a FolderColours key, also one this version doesn't know; empty: Default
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

        // False: kMaxBoxes already, an id that's 0 or taken, or a name with nothing in it.
        bool AddBox(uint64_t aNewId, const std::string& aName);
        bool RemoveBox(uint64_t aBox);

        // A position is a gap: 0 is before the first square, the number of squares (or more) after the
        // last. aOthers: the places taken outside the button boxes.
        EAdd Add(uint64_t aBox, uint64_t aItem, size_t aAt, size_t aOthers);
        bool Move(uint64_t aBox, uint64_t aItem, size_t aGap); // false when locked or nothing changes
        bool Take(uint64_t aBox, uint64_t aItem);              // false when locked or not there
        bool RemoveItem(uint64_t aItem);                       // from every box, locked or not

        // Each is false when nothing changed.
        bool SetLook(uint64_t aBox, uint64_t aItem, const std::string& aLabel, const std::string& aColour);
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
}
