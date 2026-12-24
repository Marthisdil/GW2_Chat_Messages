// SPDX-License-Identifier: LGPL-3.0-only
#pragma once

// The library's order (docs/design.md, "Library order"): A-Z by default, kept so after every
// change, or the player's own order when "Arrange the library by hand" is ticked (the
// "manual_sorting" setting). A-Z means folders first, then chains (in the Chains node), then
// macros, each by name with case and
// accents ignored and numbers in number order ("Boss 2" before "Boss 10"); equal names keep their
// order. Only folders are sorted, never a chain (its order is the sending order), so a chain's
// macros, a macro's lines, the pinned favourites and the trash bin keep theirs.
// No Nexus or ImGui dependency. Tested by tests/LibraryOrderTests.cpp.

#include <cstdint>
#include <string>
#include <unordered_map>

#include <nlohmann/json.hpp>

#include "MacroTree.h"

namespace LibraryOrder
{
    // settings.json: true = arranged by hand. Missing = not decided yet (FirstStartManual).
    constexpr const char* kSetting = "manual_sorting";

    struct Setting
    {
        bool Known  = false; // the key is there (a bool)
        bool Manual = false; // arranged by hand
    };
    Setting FromSettings(const nlohmann::json& aSettings);

    // The name's sort key: folded as the search box folds it (Search::Fold).
    std::string Key(const std::string& aName);

    // Natural order of two keys: <0, 0 or >0. Runs of digits compare as numbers (leading zeros
    // ignored); everything else byte by byte.
    int CompareKeys(const std::string& aA, const std::string& aB);

    // Whether aFolder's children are put in A-Z order: a folder (the top level, the Chains and
    // Scheduled nodes and their folders), never a chain.
    bool Sortable(const MacroTree::Node& aFolder);

    // Whether aFolder's children (and, with aRecursive, every sortable folder inside) are in A-Z
    // order. aSkipInside: a folder whose own children don't count (the Examples folder, for
    // FirstStartManual); its place among its siblings still does.
    bool IsSorted(const MacroTree::Node& aFolder, bool aRecursive, const MacroTree::Node* aSkipInside = nullptr);

    // Puts aFolder's children (and, with aRecursive, every sortable folder's inside) in A-Z
    // order. Returns whether anything moved. Node pointers stay valid.
    bool Sort(MacroTree::Node& aFolder, bool aRecursive);

    // The first start of a version with the setting (the key missing): a library already in A-Z
    // order (the Examples folder's inside doesn't count), or an empty one, is sorted from now on
    // (false); any other order was made by hand, and is kept (true).
    bool FirstStartManual(const MacroTree::Tree& aTree);

    // Keeps the whole library (the top level, the Chains and Scheduled nodes, recursively) in A-Z order,
    // with each name's key cached by node id, so checking an unchanged library folds nothing.
    // Render thread only.
    class Keeper
    {
    public:
        // Sorts what's out of order; returns whether anything moved.
        bool Run(MacroTree::Tree& aTree);
        void   Clear() { m_Keys.clear(); }
        size_t Cached() const { return m_Keys.size(); } // (for the tests)
        size_t Folds() const { return m_Folds; } // keys made (for the tests)

    private:
        struct Entry
        {
            std::string Name;
            std::string Key;
        };
        const std::string& KeyOf(const MacroTree::Node& aNode);
        bool               Less(const MacroTree::Node& aA, const MacroTree::Node& aB);
        bool               RunFolder(MacroTree::Node& aFolder);
        std::unordered_map<uint64_t, Entry> m_Keys;
        size_t                              m_Folds   = 0;
        size_t                              m_Visited = 0; // nodes in the last run's sortable folders
    };
}
