// SPDX-License-Identifier: LGPL-3.0-only
#pragma once
// Names as ImGui labels (SEC-052): ImGui reads a "##" in a label as the start of its hidden ID, so
// a macro, folder or file name like "Hello##x" would show as "Hello". Where a name is the label of
// a widget (a menu entry, a selectable, a combo's preview), it goes through Label. Names drawn
// with "%s" need nothing. Display only: the saved names never change. No Nexus or ImGui
// dependency. Tested by tests/LabelTextTests.cpp.

#include <string>
#include <string_view>

namespace LabelText
{
    // True when aText holds a "##" (a cheap check, no allocation).
    bool NeedsFix(std::string_view aText);

    // aText for use as an ImGui label: every '#' that is followed by another '#' gets a space after
    // it, so "A##B" shows as "A# #B" and "###" as "# # #". Nothing else changes (UTF-8 is
    // untouched: only the ASCII '#' is looked at). A space rather than a zero-width character,
    // because Nexus' fonts may lack that glyph (ImGui would draw a "?"); a space is always there.
    std::string Label(std::string_view aText);
}
