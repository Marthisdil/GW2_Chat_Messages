// SPDX-License-Identifier: LGPL-3.0-only
// Standalone tests for src/EditorLayout.cpp (the macro editor's folding sections and note summary).

#include <string>

#include <nlohmann/json.hpp>

#include "EditorLayout.h"
#include "TestCheck.h"

using namespace EditorLayout;

static void TestSections()
{
    const Sections def;
    CHECK(!def.Where && def.Hotkey && def.Note && !def.Advanced && def.Schedule);

    // Round trip.
    Sections s;
    s.Where = true;
    s.Note = false;
    s.Advanced = true;
    CHECK(FromJson(ToJson(s)) == s);
    CHECK(ToJson(s).dump() == R"({"advanced":true,"hotkey":true,"note":false,"schedule":true,"where":true})");

    // Missing, wrong types and unknown keys keep the defaults.
    CHECK(FromJson(nlohmann::json()) == def);
    CHECK(FromJson(nlohmann::json::array({1, 2})) == def);
    CHECK(FromJson(nlohmann::json::parse(R"({"where":"yes","hotkey":0,"note":null})")) == def);
    const Sections partial = FromJson(nlohmann::json::parse(R"({"where":true,"timing":true})"));
    CHECK(partial.Where && partial.Hotkey && partial.Note && !partial.Advanced);
}

static void TestHeadings()
{
    const Headings def;
    CHECK(def.Chains && def.Scheduled && def.ScheduleChains && !def.Trash); // as before they were saved

    Headings h;
    h.Chains    = false;
    h.Scheduled = false;
    h.Trash     = true;
    Headings inner = h;
    inner.ScheduleChains = false;
    CHECK(inner != h && HeadingsFromJson(ToJson(inner)) == inner);
    CHECK(HeadingsFromJson(ToJson(h)) == h);
    CHECK(ToJson(h).dump() == R"({"chains":false,"schedule_chains":true,"scheduled":false,"trash":true})");
    CHECK(h != def);

    // Missing, wrong types and unknown keys keep the defaults.
    CHECK(HeadingsFromJson(nlohmann::json()) == def);
    CHECK(HeadingsFromJson(nlohmann::json::array({false})) == def);
    CHECK(HeadingsFromJson(nlohmann::json::parse(R"({"chains":0,"scheduled":"no","schedule_chains":1,"trash":null})")) == def);
    const Headings partial = HeadingsFromJson(nlohmann::json::parse(R"({"chains":false,"later":true})"));
    CHECK(!partial.Chains && partial.Scheduled && partial.ScheduleChains && !partial.Trash); // a version before schedule chains wrote no key
}

static void TestShortNote()
{
    CHECK(ShortNote("") == "");
    CHECK(ShortNote("Before each boss") == "Before each boss");
    CHECK(ShortNote("Before each boss\nNeeds a tag") == "Before each boss...");
    CHECK(ShortNote("abcdefghij", 4) == "abcd...");
    CHECK(ShortNote("ab   cdef", 4) == "ab...");             // no spaces before the dots
    CHECK(ShortNote("\xC3\xA4\xC3\xA4\xC3\xA4", 3) == "\xC3\xA4..."); // never inside a character
    CHECK(ShortNote("1234", 4) == "1234");
    CHECK(ShortNote("\nsecond", 10) == "...");
}

void RunEditorLayoutTests()
{
    TestSections();
    TestHeadings();
    TestShortNote();
}
