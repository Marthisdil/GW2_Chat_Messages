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
#include <vector>

#include <nlohmann/json_fwd.hpp>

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

    // --- What's saved ---------------------------------------------------------------------------

    constexpr const char* kSetting   = "button_box_symbols"; // settings.json: {"recent": ["\u2605"], "folded": ["other", "shapes"]}
    constexpr size_t      kMaxRecent = 10;

    // The last symbols picked, and which groups are folded.
    class Saved
    {
    public:
        Saved();
        void Picked(uint32_t aCp); // to the front, once; one that isn't in the list is ignored
        const std::vector<uint32_t>& Recent() const { return m_Recent; } // newest first

        bool Folded(const char* aKey) const;
        void SetFolded(const char* aKey, bool aOn); // an unknown group: ignored

        // Untrusted: what isn't a symbol of the list or a group's key is skipped. Without a readable
        // "folded" the groups are as at the start.
        void FromJson(const nlohmann::json& aJson);
        nlohmann::json ToJson() const;

    private:
        std::vector<uint32_t> m_Recent;
        std::vector<bool>     m_Folded; // one a group
    };

    // --- What the list shows --------------------------------------------------------------------

    struct ViewPart
    {
        const char*                Label = nullptr;
        std::vector<const Symbol*> Symbols; // never empty
    };
    struct ViewGroup
    {
        const Group*          What = nullptr;
        bool                  Open = false;
        std::vector<ViewPart> Parts; // none when it's folded
    };
    // Without a search every group, the folded ones closed. With one, only the symbols with it in their
    // name (case and accents ignored), in every group, folded or not; empty: there's none.
    // Built when the search or a fold changes, never per frame.
    std::vector<ViewGroup> Build(const std::string& aSearch, const Saved& aSaved);
}
