// SPDX-License-Identifier: LGPL-3.0-only
#pragma once

// The font the special character picker draws with (docs/design.md, "Special character picker"):
// resources/fonts/symbols.ttf, built into the DLL and loaded through Nexus' font API. It holds the
// picker's characters and nothing else (tools/build_symbol_font.py).
//
// Nexus owns the font. It sends null while it rebuilds its fonts and the new one after, both on the
// render thread; Get only answers between those calls, so ask every time it's drawn with and never
// keep the pointer.

#include <cstdint>

#include "imgui.h"

namespace SymbolFont
{
    void Init();     // AddonLoad
    void Shutdown(); // AddonUnload, after the last frame

    // Render thread. Null while Nexus rebuilds its fonts, and when it couldn't be loaded.
    ImFont* Get();
    // One more each time the font changes: what was worked out from it is out of date.
    unsigned Gen();
    // The font is there and has the character (never ImGui's "?" instead).
    bool Has(uint32_t aCp);

    // Draws one character (UTF-8) at a size in pixels, its line box starting at aPos. Nothing when
    // the font isn't there.
    void Draw(ImDrawList* aList, const ImVec2& aPos, float aSize, ImU32 aColour, const char* aText, const char* aTextEnd = nullptr);
    ImVec2 Measure(float aSize, const char* aText, const char* aTextEnd = nullptr);
}
