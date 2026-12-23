// SPDX-License-Identifier: LGPL-3.0-only
#include "SymbolFont.h"

#include <windows.h>

#include <atomic>
#include <cfloat>
#include <string>
#include <vector>

#include "CharPicker.h"
#include "Globals.h"
#include "resource.h"

namespace
{
    constexpr const char* kFontId = "FONT_CHATMSG_SYMBOLS";
    constexpr const char* kTextId = "CHATMSG_SYMBOLS"; // see Init
    // One size, scaled when drawn: big enough for the tooltip's large character, and its share of
    // Nexus' font texture stays small.
    constexpr float kSizePx = 40.0f;

    std::atomic<ImFont*>  s_Font{nullptr};
    std::atomic<unsigned> s_Gen{0};
    std::vector<ImWchar>  s_Ranges; // Nexus' copy of the config points here: kept until the font is released

    HMODULE ThisModule()
    {
        HMODULE module = nullptr;
        GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                           reinterpret_cast<LPCWSTR>(&ThisModule), &module);
        return module;
    }

    // Nexus calls it with null before its fonts are rebuilt and with the new font after.
    void OnFont(const char*, void* aFont)
    {
        s_Font = static_cast<ImFont*>(aFont);
        ++s_Gen;
    }
}

void SymbolFont::Init()
{
    s_Font = nullptr;
    const HMODULE module = ThisModule();
    HRSRC res = module ? FindResourceW(module, MAKEINTRESOURCEW(IDR_SYMBOL_FONT), L"TTF") : nullptr;
    HGLOBAL data = res ? LoadResource(module, res) : nullptr;
    void* bytes = data ? LockResource(data) : nullptr;
    if (!bytes)
    {
        LogF(LOGL_WARNING, "The special characters' font isn't in the DLL: the character picker can't be used.");
        return;
    }

    std::string all;
    s_Ranges.clear();
    for (size_t t = 0; t < CharPicker::TabCount(); t++)
        for (size_t g = 0; g < CharPicker::Tabs()[t].Count; g++)
        {
            const CharPicker::Group& group = CharPicker::Tabs()[t].Groups[g];
            for (size_t c = 0; c < group.Count; c++)
            {
                all += CharPicker::Utf8(group.Chars[c].Cp);
                s_Ranges.push_back(static_cast<ImWchar>(group.Chars[c].Cp));
                s_Ranges.push_back(static_cast<ImWchar>(group.Chars[c].Cp));
            }
        }
    s_Ranges.push_back(0);

    ImFontConfig config;
    config.OversampleH = 1; // drawn at many sizes anyway: a third of the texture
    config.OversampleV = 1;
    config.PixelSnapH  = true;
    config.GlyphRanges = s_Ranges.data();
    // Nexus copies the data and the config.
    g_Api->Fonts_AddFromMemory(kFontId, kSizePx, bytes, SizeofResource(module, res), OnFont, &config);
    // Released Nexus (2026.12.8) ignores the ranges: a font gets the Latin letters and every
    // character in the texts Nexus knows. So the characters are one of its texts, never shown.
    g_Api->Localization_Set(kTextId, "en", all.c_str());
}

void SymbolFont::Shutdown()
{
    g_Api->Fonts_Release(kFontId, OnFont);
    g_Api->Localization_Set(kTextId, "en", ""); // no other font needs them any more
    s_Font = nullptr;
    ++s_Gen;
    // s_Ranges stays: Nexus' fonts are only rebuilt without ours on its next frame.
}

ImFont* SymbolFont::Get()
{
    ImFont* f = s_Font;
    return f && f->IsLoaded() ? f : nullptr;
}

unsigned SymbolFont::Gen() { return s_Gen; }

bool SymbolFont::Has(uint32_t aCp)
{
    const ImFont* f = Get();
    return f && aCp <= 0xFFFF && f->FindGlyphNoFallback(static_cast<ImWchar>(aCp)) != nullptr;
}

void SymbolFont::Draw(ImDrawList* aList, const ImVec2& aPos, float aSize, ImU32 aColour, const char* aText, const char* aTextEnd)
{
    ImFont* f = Get();
    if (!f) return;
    // Its own texture: today every Nexus font shares one, but that's Nexus' to change.
    aList->PushTextureID(f->ContainerAtlas->TexID);
    aList->AddText(f, aSize, aPos, aColour, aText, aTextEnd);
    aList->PopTextureID();
}

ImVec2 SymbolFont::Measure(float aSize, const char* aText, const char* aTextEnd)
{
    ImFont* f = Get();
    return f ? f->CalcTextSizeA(aSize, FLT_MAX, 0.0f, aText, aTextEnd) : ImVec2(0.0f, 0.0f);
}
