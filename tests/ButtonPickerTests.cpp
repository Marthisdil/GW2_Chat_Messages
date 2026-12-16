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
}
