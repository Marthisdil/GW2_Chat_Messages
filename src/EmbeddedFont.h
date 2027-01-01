// SPDX-License-Identifier: LGPL-3.0-only
#pragma once

// A font of our own, built into the DLL and loaded through Nexus' font API: what SymbolFont (the
// character picker's) and IconFont (the button boxes' icons) share.
//
// Nexus owns the font. It sends null while it rebuilds its fonts and the new one after, both on the
// render thread; Get only answers between those calls, so ask every time it's drawn with and never
// keep the pointer.

#include <atomic>
#include <cstdint>
#include <vector>

#include "imgui.h"
#include "Nexus.h"

class EmbeddedFont
{
public:
    // AddonLoad. aResource: a "TTF" resource. aTextId: a Nexus text that's never shown (see the .cpp).
    // aReceive hands its font on to OnFont: Nexus wants a plain function.
    void Init(const char* aFontId, const char* aTextId, int aResource, float aSizePx, const std::vector<uint32_t>& aChars,
              FONTS_RECEIVECALLBACK aReceive);
    void Shutdown(); // AddonUnload, after the last frame
    void OnFont(void* aFont);

    // Render thread. Null while Nexus rebuilds its fonts, and when it couldn't be loaded.
    ImFont* Get() const;
    // One more each time the font changes: what was worked out from it is out of date.
    unsigned Gen() const { return m_Gen; }
    // The font is there and has the character (never ImGui's "?" instead).
    bool Has(uint32_t aCp) const;

    // Draws text at a size in pixels, its line box starting at aPos. Nothing when the font isn't there.
    void Draw(ImDrawList* aList, const ImVec2& aPos, float aSize, ImU32 aColour, const char* aText, const char* aTextEnd) const;
    ImVec2 Measure(float aSize, const char* aText, const char* aTextEnd) const;

private:
    const char*           m_FontId  = nullptr;
    const char*           m_TextId  = nullptr;
    FONTS_RECEIVECALLBACK m_Receive = nullptr;
    std::atomic<ImFont*>  m_Font{nullptr};
    std::atomic<unsigned> m_Gen{0};
    std::vector<ImWchar>  m_Ranges; // Nexus' copy of the config points here: kept until the font is released
};
