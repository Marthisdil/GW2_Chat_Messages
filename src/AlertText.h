// SPDX-License-Identifier: LGPL-3.0-only
#pragma once
// The lines of an on-screen alert (docs/design.md, "Alerts on the screen"). Nexus draws an alert on
// one line and never wraps it, so a long one was cut off at the sides of the game: we put the line
// breaks in before it goes to Nexus. The measuring comes in as a function. No Nexus or ImGui
// dependency. Tested by tests/AlertTextTests.cpp.

#include <functional>
#include <string>
#include <string_view>

namespace AlertText
{
    constexpr int   kMaxLines       = 3;     // when the error window has the whole text
    constexpr float kWindowShare    = 0.8f;  // of the game window's width
    constexpr float kMaxFontHeights = 40.0f; // so a line stays readable on a wide screen

    // The width of a piece of text (no line breaks in it), in pixels.
    using Measure = std::function<float(std::string_view)>;

    // How wide a line may be. 0 when the window's width isn't known.
    float MaxWidth(float aWindowWidth, float aFontHeight);

    // aText broken at spaces into lines no wider than aMaxWidth. A word wider than a line is broken
    // inside, between two UTF-8 characters. aMaxWidth 0 or less: aText as it is.
    std::string Break(std::string_view aText, float aMaxWidth, const Measure& aMeasure);

    // What an alert shows. aInErrorWindow: the error window opens with it and has the whole text, so
    // more than kMaxLines lines become the first ones, "...", and where to read the rest. Otherwise
    // it's all there, however many lines.
    std::string Fit(std::string_view aText, float aMaxWidth, const Measure& aMeasure, bool aInErrorWindow);
}
