// SPDX-License-Identifier: LGPL-3.0-only
#pragma once
// Folder colours (docs/design.md, "Folder colours"): the palette a folder's name can be drawn in.
// A folder saves the palette's key ("blue") in macros.json, not the colour itself, so a later version
// can retune it without touching anyone's file. A custom colour has a key of its own ("rgb-3fa9f5",
// CustomColour), and ColourOf answers for both. A key this version doesn't know (a newer version's
// colour) is kept by MacroTree and drawn in the default folder colour.
// No Nexus or ImGui dependency. Tested by tests/MacroTreeTests.cpp.

#include <cstddef>
#include <string>

namespace FolderColours
{
    struct Entry
    {
        const char* Key;   // saved in macros.json ("colour"); never changes once released
        const char* Label; // TX text: the swatch's tooltip
        float R, G, B;     // 0..1, light enough to read on dark themes (Nexus' and Pie UI's)
    };

    // The palette in the order the picker shows it (after "Default").
    const Entry* Palette();
    size_t Count();

    // The palette's entry for a saved key; nullptr for "" (the default colour), a custom colour and a
    // key this version doesn't know. What draws asks ColourOf.
    const Entry* Find(const std::string& aKey);

    // How a saved key looks (0..1): one of the eight or a custom colour. False, and nothing set, for ""
    // and for a key this version doesn't know: draw the default.
    bool ColourOf(const std::string& aKey, float& aR, float& aG, float& aB);
}
