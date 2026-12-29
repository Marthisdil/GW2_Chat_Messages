// SPDX-License-Identifier: LGPL-3.0-only
#pragma once

// The library's New > Button picker (docs/design.md, "The New button"): a search box above the
// library's folders and macros (every folder open, the trash bin left out); picking one puts a
// button on the screen for it, exactly as ticking its "Show a button on the screen" box does.
// These are the rules: the rows shown for a search (Build) and what a pick does (Decide). Ui.cpp
// draws the picker, builds the rows once per search or library change (never per frame) and
// does what Decide says through the box's own code.
// No Nexus or ImGui dependency. Tested by tests/ButtonPickerTests.cpp.

#include <cstdint>
#include <string>
#include <vector>

#include "MacroTree.h"
#include "Search.h"

namespace ButtonPicker
{
    // One row: a copy of what's drawn, so the list holds no pointer into the library.
    struct Row
    {
        uint64_t    Id     = 0;
        std::string Name;
        bool        Folder = false;
        int         Depth  = 0;     // 0 at the top level
        bool        Match  = false; // matches the search text (highlighted)
        std::string Colour;         // a folder's colour key (Node::Colour), drawn in that colour
        bool        Chain   = false; // a chain (its window goes on the screen)
        bool        Scheduled = false; // in Scheduled: a macro (picking it opens its box), a folder or the heading
        bool        Series  = false;   // a schedule chain (picking it opens its box)
        bool        Heading = false; // the "Chains" or "Scheduled" heading: not a pick (Id 0)
        bool        Pickable = true; // false: a heading, and a folder outside the library
    };

    // The tree under aRoot in the library's order, every folder open (the root itself isn't a
    // row). With a search (aResult.Active) only what it shows: matches, the folders above them
    // and what's inside a matched folder. The trash bin isn't in the tree, so never listed.
    // aOut is cleared first.
    void Build(const MacroTree::Node& aRoot, const Search::Result& aResult, std::vector<Row>& aOut);

    // Then the chains (docs/design.md, "Chained macros"): a "Chains" heading row and, under it, the
    // folders of chains and the chains in aChains (the Chains node) that aResult shows; a chain's
    // macros aren't listed (they're sent from their chain). Nothing, not even the heading, when no
    // chain is shown. Appended to aOut.
    void AddChains(const MacroTree::Node& aChains, const Search::Result& aResult, std::vector<Row>& aOut);

    // Last the scheduled macros (docs/design.md, "Scheduled macros"), the same way: a "Scheduled"
    // heading, the folders and the macros in aScheduled that aResult shows. Picking a macro opens its
    // box, which never sends; a folder can't be picked.
    void AddScheduled(const MacroTree::Node& aScheduled, const Search::Result& aResult, std::vector<Row>& aOut);

    // The same with the schedule chains (docs/design.md, "Schedule chains") after the scheduled macros, under
    // the same heading: the folders and schedule chains in aScheduleChains that aResult shows. A schedule
    // chain can be picked (it opens its box, which never sends); its stages aren't listed.
    void AddScheduled(const MacroTree::Node& aScheduled, const MacroTree::Node& aScheduleChains, const Search::Result& aResult,
                      std::vector<Row>& aOut);

    // What picking an item does.
    enum class EPick
    {
        Tick,    // its box isn't ticked: tick it (the library box's own code, its default place)
        ShowAll, // it has a button, but every button is hidden: show them again
        Nothing, // it has a button and it's shown: just select it
    };

    // aHasButton: its "Show a button on the screen" box is ticked. aAllShown: the "Show/hide
    // on-screen buttons" switch is on. Never a second button for the same item: there's one per
    // macro or folder, and a ticked box is never ticked again.
    EPick Decide(bool aHasButton, bool aAllShown);
}
