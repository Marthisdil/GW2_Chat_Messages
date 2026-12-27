// SPDX-License-Identifier: LGPL-3.0-only
#pragma once

// Folders that came from a pack of the macro pack library but have no mark: an addon from before the
// marks imported them (docs/design.md, "Macro pack library", "Connecting a folder without a mark"). Which
// folder fits which pack is told by names alone; which version it is, by comparing contents. The
// list and the packs are untrusted inputs. No Nexus or ImGui dependency. Tested by
// tests/PackConnectTests.cpp.

#include <array>
#include <cstddef>
#include <cstdint>
#include <string>
#include <unordered_map>
#include <vector>

#include "MacroTree.h"
#include "PackLibrary.h"

namespace PackConnect
{
    // Which packs have a macro of this name in a chain or folder of that name, per section. Built on the
    // download thread; Find is given the same list.
    class NameIndex
    {
    public:
        void Build(const PackLibrary::List& aList);

    private:
        friend struct Finder;
        std::unordered_map<std::string, uint32_t> m_Pairs; // "chain > macro" -> its place in m_Packs
        std::vector<std::vector<uint32_t>>        m_Packs; // for each pair the packs that have it, in List::Packs
        std::vector<std::array<uint32_t, 3>>      m_Totals; // for each pack how many pairs each section has
    };

    struct Fit
    {
        uint64_t    Folder = 0;
        std::string Pack;
    };
    // The folders without a mark that have at least half of a pack's macros (of the part of the pack in the
    // same section), each with the pack it fits best, in the library's order. The folder's own name and place
    // don't matter. Never a marked folder or one inside it. Walks the library.
    std::vector<Fit> Find(const MacroTree::Tree& aTree, const PackLibrary::List& aList, const NameIndex& aIndex);

    struct Match
    {
        size_t Same  = 0;     // the pack's macros that the player's folder has unchanged
        bool   Exact = false; // nothing is different, and neither has more
    };
    Match Compare(const MacroTree::Node& aMine, const MacroTree::Node& aPack);
}
