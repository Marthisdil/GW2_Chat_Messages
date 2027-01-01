// SPDX-License-Identifier: LGPL-3.0-only
#include "IconFont.h"

#include <vector>

#include "BoxSymbols.h"
#include "EmbeddedFont.h"
#include "resource.h"

namespace
{
    // One size, scaled when drawn: about what the biggest square needs at the base text size.
    constexpr float kSizePx = 48.0f;

    EmbeddedFont s_Font;

    void OnFont(const char*, void* aFont) { s_Font.OnFont(aFont); }
}

void IconFont::Init()
{
    std::vector<uint32_t> chars;
    for (size_t g = 0; g < BoxSymbols::GroupCount(); g++)
        for (size_t p = 0; p < BoxSymbols::Groups()[g].Count; p++)
        {
            const BoxSymbols::Part& part = BoxSymbols::Groups()[g].Parts[p];
            for (size_t s = 0; s < part.Count; s++)
                if (part.Symbols[s].Icon) chars.push_back(part.Symbols[s].Cp); // the shapes are in SymbolFont
        }
    s_Font.Init("FONT_CHATMSG_GAME_ICONS", "CHATMSG_GAME_ICONS", IDR_ICON_FONT, kSizePx, chars, OnFont);
}

void     IconFont::Shutdown() { s_Font.Shutdown(); }
ImFont*  IconFont::Get() { return s_Font.Get(); }
unsigned IconFont::Gen() { return s_Font.Gen(); }
bool     IconFont::Has(uint32_t aCp) { return s_Font.Has(aCp); }

void IconFont::Draw(ImDrawList* aList, const ImVec2& aPos, float aSize, ImU32 aColour, const char* aText, const char* aTextEnd)
{
    s_Font.Draw(aList, aPos, aSize, aColour, aText, aTextEnd);
}

ImVec2 IconFont::Measure(float aSize, const char* aText, const char* aTextEnd) { return s_Font.Measure(aSize, aText, aTextEnd); }
