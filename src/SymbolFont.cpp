// SPDX-License-Identifier: LGPL-3.0-only
#include "SymbolFont.h"

#include <vector>

#include "CharPicker.h"
#include "EmbeddedFont.h"
#include "resource.h"

namespace
{
    // One size, scaled when drawn: big enough for the tooltip's large character, and its share of
    // Nexus' font texture stays small.
    constexpr float kSizePx = 40.0f;

    EmbeddedFont s_Font;

    void OnFont(const char*, void* aFont) { s_Font.OnFont(aFont); }
}

void SymbolFont::Init()
{
    std::vector<uint32_t> chars;
    for (size_t t = 0; t < CharPicker::TabCount(); t++)
        for (size_t g = 0; g < CharPicker::Tabs()[t].Count; g++)
        {
            const CharPicker::Group& group = CharPicker::Tabs()[t].Groups[g];
            for (size_t c = 0; c < group.Count; c++) chars.push_back(group.Chars[c].Cp);
        }
    s_Font.Init("FONT_CHATMSG_SYMBOLS", "CHATMSG_SYMBOLS", IDR_SYMBOL_FONT, kSizePx, chars, OnFont);
}

void     SymbolFont::Shutdown() { s_Font.Shutdown(); }
ImFont*  SymbolFont::Get() { return s_Font.Get(); }
unsigned SymbolFont::Gen() { return s_Font.Gen(); }
bool     SymbolFont::Has(uint32_t aCp) { return s_Font.Has(aCp); }

void SymbolFont::Draw(ImDrawList* aList, const ImVec2& aPos, float aSize, ImU32 aColour, const char* aText, const char* aTextEnd)
{
    s_Font.Draw(aList, aPos, aSize, aColour, aText, aTextEnd);
}

ImVec2 SymbolFont::Measure(float aSize, const char* aText, const char* aTextEnd) { return s_Font.Measure(aSize, aText, aTextEnd); }
