// SPDX-License-Identifier: LGPL-3.0-only
#pragma once

// The special character picker's rules (docs/design.md, "Special character picker"): the table of
// characters it offers (CharTable.cpp), how each gets into chat on this PC (typed, pasted, or not
// at all), its Alt code, the Recent row, and where a click puts a character in a message.
//
// Clicking in the picker takes the keyboard from the message box, so the place is remembered
// (Caret) while the box has it, and only used for the same macro, the same line and the same text:
// after anything else changed the message, a character goes to the end instead of a wrong place.
//
// No Nexus or ImGui dependency. Tested by tests/CharPickerTests.cpp. Ui.cpp draws the window; the
// font it draws with: SymbolFont.*.

#include <cstddef>
#include <cstdint>
#include <functional>
#include <string>
#include <vector>

#include <nlohmann/json_fwd.hpp>

namespace CharPicker
{
    // --- The table (CharTable.cpp) --------------------------------------------------------------

    struct Char
    {
        uint32_t    Cp;   // always one UTF-16 unit: one of a line's 199
        const char* Name; // English, not translated for now
    };
    struct Group
    {
        const char* Label; // TX text
        const Char* Chars;
        size_t      Count;
    };
    struct Tab
    {
        const char*  Label; // TX text
        const Group* Groups;
        size_t       Count;
    };
    const Tab* Tabs();
    size_t     TabCount();

    // The table's entry; nullptr for a character that isn't in it.
    const Char* Find(uint32_t aCp);

    // --- How a character gets into chat ---------------------------------------------------------

    enum class EHow
    {
        Typed,  // it's in the code page (CodePage::CanType)
        Pasted, // it isn't, but it's on the paste path's list (PasteRules::Allowed)
        No,     // neither: SendPlan would refuse the line, so it can't be clicked
    };
    EHow HowSent(uint32_t aCp, unsigned aCodePage);

    // The number to type on the number pad while Alt is held ("0169"), for a character that's one
    // byte from 128 up in the code page. "" for any other: it has no Alt code that works in game.
    std::string AltCode(uint32_t aCp, unsigned aCodePage);

    std::string Utf8(uint32_t aCp);

    // --- What the window shows ------------------------------------------------------------------

    // Built once per code page and font, never per frame.
    struct Cell
    {
        const Char* What = nullptr;
        EHow        How  = EHow::No;
        std::string Text; // UTF-8
        std::string Alt;  // AltCode
    };
    struct ViewGroup
    {
        const char*       Label = nullptr;
        std::vector<Cell> Cells;
    };
    struct ViewTab
    {
        const char*            Label = nullptr;
        std::vector<ViewGroup> Groups;
    };
    struct View
    {
        std::vector<ViewTab>  Tabs;    // only those with something this PC can send
        std::vector<uint32_t> Lacking; // characters the font lacks: hidden, for the log
    };
    // aHasGlyph: whether our font can draw a character.
    View Build(unsigned aCodePage, const std::function<bool(uint32_t)>& aHasGlyph);
    // The cell of a character shown in aView; nullptr when it isn't.
    const Cell* FindCell(const View& aView, uint32_t aCp);

    // --- The Recent row -------------------------------------------------------------------------

    constexpr const char* kRecentSetting = "recent_characters"; // settings.json: ["\u2605", ...]
    constexpr size_t      kMaxRecent     = 16;

    class Recent
    {
    public:
        void Picked(uint32_t aCp); // to the front, once; a character that isn't in the table is ignored
        const std::vector<uint32_t>& Chars() const { return m_Chars; }

        // Untrusted: anything that isn't a list of single characters of the table is skipped.
        void FromJson(const nlohmann::json& aJson);
        nlohmann::json ToJson() const;

    private:
        std::vector<uint32_t> m_Chars; // newest first
    };

    // --- Where a character goes -----------------------------------------------------------------

    // A place in a message, in bytes; Start < End is a selection, which a character replaces.
    struct Range
    {
        size_t Start = 0;
        size_t End   = 0;
    };
    // In order, inside the text, and never inside a UTF-8 character (moved to its start).
    Range Snap(const std::string& aText, size_t aFrom, size_t aTo);

    // Puts aCp there (replacing a selection); the place right after it.
    Range Insert(std::string& aText, const Range& aAt, uint32_t aCp);

    // The text cursor of the message box that had the keyboard last.
    class Caret
    {
    public:
        // Every frame that a message box has the keyboard, with its text of that moment.
        void Note(uint64_t aMacro, int aLine, const std::string& aText, size_t aFrom, size_t aTo);
        void Forget() { m_Known = false; }
        // The remembered place is in this message, and its text is still the same.
        bool IsFor(uint64_t aMacro, int aLine, const std::string& aText) const;

        // Where a character goes in this message: the remembered place if it's for this macro and
        // line and the text is still the same, else the end.
        Range In(uint64_t aMacro, int aLine, const std::string& aText) const;

    private:
        bool        m_Known = false;
        uint64_t    m_Macro = 0;
        int         m_Line  = 0;
        std::string m_Text;
        Range       m_At;
    };
}
