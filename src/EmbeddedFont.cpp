// SPDX-License-Identifier: LGPL-3.0-only
#include "EmbeddedFont.h"

#include <windows.h>

#include <cfloat>
#include <string>

#include "CharPicker.h"
#include "Globals.h"

namespace
{
    HMODULE ThisModule()
    {
        HMODULE module = nullptr;
        GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                           reinterpret_cast<LPCWSTR>(&ThisModule), &module);
        return module;
    }
}

// Nexus calls it with null before its fonts are rebuilt and with the new font after.
void EmbeddedFont::OnFont(void* aFont)
{
    m_Font = static_cast<ImFont*>(aFont);
    ++m_Gen;
}

void EmbeddedFont::Init(const char* aFontId, const char* aTextId, int aResource, float aSizePx, const std::vector<uint32_t>& aChars,
                        FONTS_RECEIVECALLBACK aReceive)
{
    m_Font    = nullptr;
    m_FontId  = aFontId;
    m_TextId  = aTextId;
    m_Receive = aReceive;
    const HMODULE module = ThisModule();
    HRSRC res = module ? FindResourceW(module, MAKEINTRESOURCEW(aResource), L"TTF") : nullptr;
    HGLOBAL data = res ? LoadResource(module, res) : nullptr;
    void* bytes = data ? LockResource(data) : nullptr;
    if (!bytes)
    {
        LogF(LOGL_WARNING, "The font %s isn't in the DLL: its characters can't be shown.", aFontId);
        return;
    }

    std::string all;
    m_Ranges.clear();
    for (uint32_t cp : aChars)
    {
        all += CharPicker::Utf8(cp);
        m_Ranges.push_back(static_cast<ImWchar>(cp));
        m_Ranges.push_back(static_cast<ImWchar>(cp));
    }
    m_Ranges.push_back(0);

    ImFontConfig config;
    config.OversampleH = 1; // drawn at many sizes anyway: a third of the texture
    config.OversampleV = 1;
    config.PixelSnapH  = true;
    config.GlyphRanges = m_Ranges.data();
    // Nexus copies the data and the config.
    g_Api->Fonts_AddFromMemory(aFontId, aSizePx, bytes, SizeofResource(module, res), aReceive, &config);
    // Released Nexus (2026.12.8) ignores the ranges: a font gets the Latin letters and every
    // character in the texts Nexus knows. So the characters are one of its texts, never shown.
    g_Api->Localization_Set(aTextId, "en", all.c_str());
}

void EmbeddedFont::Shutdown()
{
    if (!m_FontId) return;
    g_Api->Fonts_Release(m_FontId, m_Receive);
    g_Api->Localization_Set(m_TextId, "en", ""); // no other font needs them any more
    m_Font = nullptr;
    ++m_Gen;
    // m_Ranges stays: Nexus' fonts are only rebuilt without ours on its next frame.
}

ImFont* EmbeddedFont::Get() const
{
    ImFont* f = m_Font;
    return f && f->IsLoaded() ? f : nullptr;
}

bool EmbeddedFont::Has(uint32_t aCp) const
{
    const ImFont* f = Get();
    return f && aCp <= 0xFFFF && f->FindGlyphNoFallback(static_cast<ImWchar>(aCp)) != nullptr;
}

void EmbeddedFont::Draw(ImDrawList* aList, const ImVec2& aPos, float aSize, ImU32 aColour, const char* aText, const char* aTextEnd) const
{
    ImFont* f = Get();
    if (!f) return;
    // Its own texture: today every Nexus font shares one, but that's Nexus' to change.
    aList->PushTextureID(f->ContainerAtlas->TexID);
    aList->AddText(f, aSize, aPos, aColour, aText, aTextEnd);
    aList->PopTextureID();
}

ImVec2 EmbeddedFont::Measure(float aSize, const char* aText, const char* aTextEnd) const
{
    ImFont* f = Get();
    return f ? f->CalcTextSizeA(aSize, FLT_MAX, 0.0f, aText, aTextEnd) : ImVec2(0.0f, 0.0f);
}
