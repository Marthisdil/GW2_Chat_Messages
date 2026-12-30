// SPDX-License-Identifier: LGPL-3.0-only
// Tests for ButtonPicker (the library's New > Button picker: its rows and what a pick does).

#include <string>
#include <vector>

#include "ButtonPicker.h"
#include "MacroTree.h"
#include "Search.h"
#include "TestCheck.h"

using namespace MacroTree;

static void TestBuildWhole()
{
    Tree t;
    Node* raids = t.AddFolder(nullptr, "Raids").Target;
    Node* w3    = t.AddFolder(raids, "Wing 3").Target;
    Node* gors  = t.AddMacro(w3, "Gorseval").Target;
    Node* ready = t.AddMacro(raids, "Ready check").Target;
    Node* hi    = t.AddMacro(nullptr, "Hello").Target;
    raids->Colour = "blue";

    Search::Result r;
    Search::Run(t.Root(), "", r); // no search: everything, every folder open
    std::vector<ButtonPicker::Row> rows;
    rows.push_back({}); // cleared first
    ButtonPicker::Build(t.Root(), r, rows);
    CHECK(rows.size() == 5);
    if (rows.size() == 5)
    {
        CHECK(rows[0].Id == raids->Id && rows[0].Folder && rows[0].Depth == 0 && rows[0].Name == "Raids" && rows[0].Colour == "blue");
        CHECK(rows[1].Id == w3->Id && rows[1].Folder && rows[1].Depth == 1 && rows[1].Colour.empty());
        CHECK(rows[2].Id == gors->Id && !rows[2].Folder && rows[2].Depth == 2);
        CHECK(rows[3].Id == ready->Id && rows[3].Depth == 1);
        CHECK(rows[4].Id == hi->Id && rows[4].Depth == 0);
        for (const auto& row : rows) CHECK(!row.Match); // nothing highlighted without a search
    }
}

static void TestBuildSearch()
{
    Tree t;
    Node* raids = t.AddFolder(nullptr, "Raids").Target;
    Node* w3    = t.AddFolder(raids, "Wing 3").Target;
    Node* gors  = t.AddMacro(w3, "Gorseval").Target;
    t.AddMacro(raids, "Ready check");
    Node* wvw   = t.AddFolder(nullptr, "WvW").Target;
    Node* tag   = t.AddMacro(wvw, "Tag up").Target;

    // A macro matches: it and the folders above it, nothing else.
    Search::Result r;
    Search::Run(t.Root(), "gors", r);
    std::vector<ButtonPicker::Row> rows;
    ButtonPicker::Build(t.Root(), r, rows);
    CHECK(rows.size() == 3);
    if (rows.size() == 3)
    {
        CHECK(rows[0].Id == raids->Id && !rows[0].Match);
        CHECK(rows[1].Id == w3->Id && !rows[1].Match);
        CHECK(rows[2].Id == gors->Id && rows[2].Match && rows[2].Depth == 2);
    }

    // A folder matches: it and what's inside it.
    Search::Run(t.Root(), "wvw", r);
    ButtonPicker::Build(t.Root(), r, rows);
    CHECK(rows.size() == 2);
    if (rows.size() == 2)
    {
        CHECK(rows[0].Id == wvw->Id && rows[0].Match && rows[0].Folder);
        CHECK(rows[1].Id == tag->Id && !rows[1].Match && rows[1].Depth == 1);
    }

    // No match: no rows.
    Search::Run(t.Root(), "nothing like it", r);
    ButtonPicker::Build(t.Root(), r, rows);
    CHECK(rows.empty());
}

static void TestBuildLeavesOutTrash()
{
    Tree t;
    Node* keep = t.AddMacro(nullptr, "Keep").Target;
    Node* gone = t.AddMacro(nullptr, "Gone").Target;
    CHECK(t.MoveToTrash(*gone, "2026-12-16 10:00").Ok);
    Search::Result r;
    Search::Run(t.Root(), "", r);
    std::vector<ButtonPicker::Row> rows;
    ButtonPicker::Build(t.Root(), r, rows);
    CHECK(rows.size() == 1 && rows[0].Id == keep->Id);
    Search::Run(t.Root(), "gone", r); // the trash bin isn't searched either
    ButtonPicker::Build(t.Root(), r, rows);
    CHECK(rows.empty());
}

// The chains: a heading, folders of chains and chains, never a chain's macros; a folder of chains
// without a chain is left out; no heading when no chain shows.
static void TestChains()
{
    Tree t;
    t.AddMacro(nullptr, "Hello");
    Node* metas = t.AddFolder(&t.Chains(), "Metas").Target;
    Node* empty = t.AddFolder(&t.Chains(), "Empty folder").Target;
    Node* tarir = t.AddChain(metas, "Tarir").Target;
    Node* formup = t.AddMacro(tarir, "Formup").Target;
    Node* top = t.AddChain(nullptr, "Top chain").Target;
    CHECK(metas && empty && tarir && formup && top);

    Search::Result r;
    Search::Run(t.Root(), &t.Chains(), "", Search::Where{}, r);
    std::vector<ButtonPicker::Row> rows;
    ButtonPicker::Build(t.Root(), r, rows);
    ButtonPicker::AddChains(t.Chains(), r, rows);
    CHECK(rows.size() == 5); // Hello, the heading, Metas, Tarir, Top chain
    if (rows.size() == 5)
    {
        CHECK(rows[1].Heading && rows[1].Id == 0);
        CHECK(rows[2].Id == metas->Id && rows[2].Folder && !rows[2].Chain && rows[2].Depth == 1 && !rows[2].Pickable);
        CHECK(rows[3].Id == tarir->Id && rows[3].Chain && !rows[3].Folder && rows[3].Depth == 2 && rows[3].Pickable);
        CHECK(rows[0].Pickable && !rows[1].Pickable);
        CHECK(rows[4].Id == top->Id && rows[4].Chain);
    }

    // A search for a chain's macro shows its chain (not the macro).
    Search::Run(t.Root(), &t.Chains(), "formup", Search::Where{}, r);
    ButtonPicker::Build(t.Root(), r, rows);
    ButtonPicker::AddChains(t.Chains(), r, rows);
    CHECK(rows.size() == 3 && rows[0].Heading && rows[1].Id == metas->Id && rows[2].Id == tarir->Id);

    // Nothing in Chains matches: no heading.
    Search::Run(t.Root(), &t.Chains(), "hello", Search::Where{}, r);
    ButtonPicker::Build(t.Root(), r, rows);
    ButtonPicker::AddChains(t.Chains(), r, rows);
    CHECK(rows.size() == 1 && !rows[0].Heading);
}

// The scheduled macros: a heading, folders (not pickable) and macros (picking one opens its box).
static void TestScheduled()
{
    Tree t;
    t.AddMacro(nullptr, "Hello");
    Node* guild = t.AddFolder(&t.Scheduled(), "Guild").Target;
    Node* empty = t.AddFolder(&t.Scheduled(), "Empty folder").Target;
    Node* rally = t.AddMacro(guild, "Rally").Target;
    Node* advert = t.AddMacro(&t.Scheduled(), "Advert").Target;
    CHECK(guild && empty && rally && advert);

    Search::Result r; // no search: everything shows
    std::vector<ButtonPicker::Row> rows;
    ButtonPicker::Build(t.Root(), r, rows);
    ButtonPicker::AddChains(t.Chains(), r, rows);
    ButtonPicker::AddScheduled(t.Scheduled(), t.ScheduleChains(), r, rows);
    CHECK(rows.size() == 5); // Hello, the heading, Guild, Rally, Advert
    if (rows.size() == 5)
    {
        CHECK(rows[1].Heading && rows[1].Scheduled && rows[1].Id == 0 && !rows[1].Pickable);
        CHECK(rows[2].Id == guild->Id && rows[2].Folder && !rows[2].Pickable && rows[2].Depth == 1);
        CHECK(rows[3].Id == rally->Id && rows[3].Scheduled && rows[3].Pickable && !rows[3].Folder && rows[3].Depth == 2);
        CHECK(rows[4].Id == advert->Id && rows[4].Pickable);
    }
    // Nothing there: no heading.
    Tree none;
    rows.clear();
    ButtonPicker::AddScheduled(none.Scheduled(), none.ScheduleChains(), r, rows);
    CHECK(rows.empty());
    // Schedule chains after the scheduled macros, under the same heading, without their stages.
    Node* events = t.AddFolder(&t.ScheduleChains(), "Events").Target;
    Node* rally2 = t.AddSeries(events, "WvW Rally").Target;
    rally2->Colour = "blue";
    t.AddMacro(rally2, "Form up");
    t.AddFolder(&t.ScheduleChains(), "Empty");
    rows.clear();
    ButtonPicker::AddScheduled(t.Scheduled(), t.ScheduleChains(), r, rows);
    CHECK(rows.size() == 6); // the heading, Guild, Rally, Advert, Events, WvW Rally
    if (rows.size() == 6)
    {
        CHECK(rows[4].Id == events->Id && rows[4].Folder && !rows[4].Pickable && !rows[4].Series);
        CHECK(rows[5].Id == rally2->Id && rows[5].Series && rows[5].Scheduled && rows[5].Pickable && !rows[5].Folder && rows[5].Depth == 2 && rows[5].Colour == "blue");
    }
    rows.clear();
    ButtonPicker::AddScheduled(none.Scheduled(), t.ScheduleChains(), r, rows);
    CHECK(rows.size() == 3); // no scheduled macro: the heading comes for the schedule chain
    rows.clear();
    ButtonPicker::AddScheduled(none.Scheduled(), none.ScheduleChains(), r, rows);
    CHECK(rows.empty());
}

static void TestDecide()
{
    using ButtonPicker::EPick;
    CHECK(ButtonPicker::Decide(false, true) == EPick::Tick);
    CHECK(ButtonPicker::Decide(false, false) == EPick::Tick);   // ticking shows them all again too (the box's code)
    CHECK(ButtonPicker::Decide(true, false) == EPick::ShowAll); // hidden by the switch: shown again, no new button
    CHECK(ButtonPicker::Decide(true, true) == EPick::Nothing);  // never a second button
}

void RunButtonPickerTests()
{
    TestBuildWhole();
    TestBuildSearch();
    TestBuildLeavesOutTrash();
    TestDecide();
    TestChains();
    TestScheduled();
}
