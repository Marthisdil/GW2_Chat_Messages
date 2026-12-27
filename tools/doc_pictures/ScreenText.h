// SPDX-License-Identifier: LGPL-3.0-only
#pragma once

// Reads the text on the screen back from what ImGui drew, so a script can say "click New" and a
// picture can be taken again after the layout changed. Each glyph's place in the font texture says
// which character it is.

#include <string>
#include <vector>

#include "imgui.h"

namespace ScreenText
{
    struct Run
    {
        std::string Text;   // UTF-8
        std::string Window; // the ImGui window it's in ("Chat Messages/##tree_1A2B3C4D")
        std::vector<float> Starts; // where each byte's character begins (x), and the end at the back
        float Top = 0.0f, Bottom = 0.0f;
    };

    // The visible texts of the frame drawn last, the front window's last. Without what the stand-in
    // itself drew (the background, the pointer and the captions).
    std::vector<Run> Read();

    struct Place
    {
        ImVec2 Min, Max;
    };

    // Where a text is: a whole run with exactly this text or, with aPart, also a part of one; the one
    // drawn last (in front). aWindow: only in windows with this in their name ("": any). aNth: the
    // nth from the top instead (1 and up). aCovered: also one whose middle is behind another window.
    // aTooltips: behind a tooltip counts too (not for clicks, which go through one).
    bool Find(const std::string& aText, const std::string& aWindow, int aNth, bool aPart, bool aCovered, Place& aOut, bool aTooltips = false);
}
