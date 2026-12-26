// SPDX-License-Identifier: LGPL-3.0-only
#pragma once

// Updating a pack of the macro pack library without losing the player's own changes
// (docs/design.md, "Macro pack library", "Updates"). No Nexus or ImGui dependency. Tested by
// tests/PackUpdateTests.cpp.

#include <string>

#include "MacroTree.h"

namespace PackUpdate
{
    // aMine's note is the pack's, as it came or with a line on top that says where it came from.
    bool SameNote(const std::string& aMine, const std::string& aPack);
    // What the player can change: lines, filters, "Send one line at random", note. A folder: its filter, and a
    // chain's note. Not: names, colours, hotkeys, favourites, link files, cooldowns, schedules.
    bool SameContent(const MacroTree::Node& aMine, const MacroTree::Node& aPack);
}
