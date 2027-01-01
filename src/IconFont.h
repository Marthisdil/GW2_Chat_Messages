// SPDX-License-Identifier: LGPL-3.0-only
#pragma once

// The font a button box's squares draw their icons with (docs/design.md, "Button boxes", "Game
// symbols"): resources/fonts/game-icons.ttf, built into the DLL and loaded through Nexus' font API. It
// holds the icons of BoxSymbols and nothing else (tools/build_icon_font.py), and isn't under the
// addon's licence: CC BY 3.0, with its credits in THIRD-PARTY-NOTICES.txt.
//
// An icon fills its line box exactly, so at a size of 20 it's in a square of 20 by 20 pixels.
// Nexus owns the font: see EmbeddedFont.h. Never keep the pointer.

#include <cstdint>

#include "imgui.h"

namespace IconFont
{
    void Init();     // AddonLoad
    void Shutdown(); // AddonUnload, after the last frame

    // As SymbolFont's.
    ImFont*  Get();
    unsigned Gen();
    bool     Has(uint32_t aCp);
    void     Draw(ImDrawList* aList, const ImVec2& aPos, float aSize, ImU32 aColour, const char* aText, const char* aTextEnd = nullptr);
    ImVec2   Measure(float aSize, const char* aText, const char* aTextEnd = nullptr);
}
