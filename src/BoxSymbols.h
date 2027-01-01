// SPDX-License-Identifier: LGPL-3.0-only
#pragma once

// The symbols a button box's square can show (docs/design.md, "Button boxes", "Game symbols" and "The
// symbol list"): 249 icons from game-icons.net and 49 shapes, arrows and numbers.
//
// A picked symbol is saved as the square's label, one character (ButtonBoxes). The icons have numbers
// in Unicode's private range and are drawn with their own font (IconFont); the shapes are the character
// picker's (SymbolFont). Nothing here is ever sent to chat.
//
// No Nexus or ImGui dependency. Tested by tests/BoxSymbolsTests.cpp. Ui.cpp draws the list.

#include <cstddef>
#include <cstdint>
#include <string>

namespace BoxSymbols
{
    // --- The table (BoxSymbolTable.cpp) ---------------------------------------------------------

    struct Symbol
    {
        uint32_t    Cp;     // saved: never changed or used again
        const char* Name;   // English, not translated for now
        const char* Icon;   // its name on game-icons.net; nullptr for a shape
        const char* Artist; // nullptr for a shape
    };
    struct Part
    {
        const char*   Label; // TX text; nullptr: no heading of its own
        const Symbol* Symbols;
        size_t        Count;
    };
    struct Group
    {
        const char* Key;   // saved: never changed
        const char* Label; // TX text
        const Part* Parts;
        size_t      Count;
        bool        StartsFolded;
    };
    const Group* Groups();
    size_t       GroupCount();

    // The list's entry; nullptr for a character that isn't in it.
    const Symbol* Find(uint32_t aCp);
    // One of the icons: drawn with IconFont.
    bool IsIcon(uint32_t aCp);
    // The symbol a label is: exactly one character, and one of the list. Else 0.
    uint32_t SymbolOf(const std::string& aLabel);
}
