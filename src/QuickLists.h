// SPDX-License-Identifier: LGPL-3.0-only
#pragma once
// The quick menu's top lists (docs/design.md, "Favourites and recently sent", "Favourite chains and
// scheduled macros"): the favourites (shown wherever you are), and the library's macros sent last. What may
// be a favourite: MacroTree::CanBeFavourite. No Nexus or ImGui dependency. Tested by
// tests/QuickListsTests.cpp.

#include <cstdint>
#include <functional>
#include <vector>

#include <nlohmann/json_fwd.hpp>

#include "MacroTree.h"

namespace QuickLists
{
    constexpr int kMaxRecent     = 10; // how many sent macros are remembered (and may be shown)
    constexpr int kDefaultRecent = 5;  // shown by default
    constexpr int kMaxFavourites = 10; // favourites of all kinds together, at most

    // The library's macros sent last, newest first, by id. Kept in settings.json "recently_sent" (from before
    // 2027 it can hold a chain's steps, stages and scheduled macros too: Build skips them).
    class Recent
    {
    public:
        // A send of the macro started: it goes to the front (once).
        void Sent(uint64_t aId);
        void Clear() { m_Ids.clear(); }
        const std::vector<uint64_t>& Ids() const { return m_Ids; }

        // A list of ids as 16-digit hex strings, like macros.json. Anything else is skipped.
        void FromJson(const nlohmann::json& aJson);
        nlohmann::json ToJson() const;

    private:
        std::vector<uint64_t> m_Ids;
    };

    // How many recently sent macros to show: 0 (off) to kMaxRecent; anything else is the default.
    int CountFromJson(const nlohmann::json& aJson);

    // Everything marked as a favourite, in all four trees (not the trash bin).
    size_t CountFavourites(const MacroTree::Tree& aTree);
    // Whether one more may be marked (fewer than kMaxFavourites now).
    bool CanAddFavourite(const MacroTree::Tree& aTree);

    // Whether aNode may be pinned: it's already a favourite (pinning needs no extra room), or one
    // more favourite fits (pinning ticks Favourite too). Pinned items are always favourites.
    bool CanPin(const MacroTree::Tree& aTree, const MacroTree::Node& aNode);

    // Whether a folder has a macro, at any depth, that aActive accepts.
    bool HasActive(const MacroTree::Node& aFolder, const std::function<bool(const MacroTree::Node&)>& aActive);

    struct Favourite
    {
        const MacroTree::Node* Item = nullptr; // a folder, a macro (scheduled or not), a chain or a schedule chain
        bool Active = true; // a macro active here, or a folder or chain with one inside (else shown dimmed)
        bool Pinned = false; // in the order you chose, above the others
    };

    struct Lists
    {
        // The pinned ones first, in the order you chose; then the other favourites in tree order: the
        // library, Chains, Schedule Chains, Scheduled.
        // At most kMaxFavourites together.
        std::vector<Favourite>              Favourites;
        std::vector<const MacroTree::Node*> Recent;     // newest first, without favourite macros
    };

    // What the quick menu shows at its top: every favourite, wherever you are
    // (aActive only marks which are active here), then up to aRecentCount of the recently sent
    // macros that aActive accepts and aren't favourites. Ids that are gone (deleted, in the trash
    // bin) or aren't the library's (any more) are skipped. A file with more than kMaxFavourites marked shows the first ones in tree
    // order, but never leaves out a pinned favourite for an unpinned one. A pinned id that isn't a
    // favourite (any more) is ignored.
    Lists Build(const MacroTree::Tree& aTree, const Recent& aRecent, int aRecentCount,
                const std::function<bool(const MacroTree::Node&)>& aActive);
}
