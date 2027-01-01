// SPDX-License-Identifier: LGPL-3.0-only
// The symbols of button boxes (src/BoxSymbols.*): the list against docs/reference/button-box-symbols.md
// and the two fonts, the search, and what's saved.

#include "BoxSymbols.h"

#include <cstdio>
#include <cstring>
#include <fstream>
#include <functional>
#include <set>
#include <string>
#include <vector>

#include <nlohmann/json.hpp>

#include "CharPicker.h"
#include "FontFile.h"
#include "TestCheck.h"

using BoxSymbols::Group;
using BoxSymbols::Part;
using BoxSymbols::Saved;
using BoxSymbols::Symbol;

static void EachSymbol(const std::function<void(const Group&, const Part&, const Symbol&)>& aDo)
{
    for (size_t g = 0; g < BoxSymbols::GroupCount(); g++)
        for (size_t p = 0; p < BoxSymbols::Groups()[g].Count; p++)
            for (size_t s = 0; s < BoxSymbols::Groups()[g].Parts[p].Count; s++)
                aDo(BoxSymbols::Groups()[g], BoxSymbols::Groups()[g].Parts[p], BoxSymbols::Groups()[g].Parts[p].Symbols[s]);
}

static void TestTable()
{
    const std::vector<std::string> keys = {"calls",    "messages", "wvw",         "pvp",      "pve",   "raids",
                                           "fractals", "roleplaying", "fighting", "other", "shapes"};
    CHECK(BoxSymbols::GroupCount() == keys.size());
    size_t game = 0, other = 0, shapes = 0;
    for (size_t g = 0; g < BoxSymbols::GroupCount() && g < keys.size(); g++)
    {
        const Group& group = BoxSymbols::Groups()[g];
        CHECK(group.Key == keys[g]);
        CHECK(group.StartsFolded == (g >= 9));
        CHECK(group.Count == (g == 9 ? 7u : g == 1 ? 4u : 1u));
        size_t n = 0;
        for (size_t p = 0; p < group.Count; p++)
        {
            n += group.Parts[p].Count;
            CHECK((group.Parts[p].Label != nullptr) == (g == 1 || g == 9));
        }
        (g < 9 ? game : g == 9 ? other : shapes) += n;
    }
    CHECK(game == 157);
    CHECK(other == 132);
    CHECK(shapes == 49);

    std::set<uint32_t>    numbers;
    std::set<std::string> names, icons;
    EachSymbol([&](const Group& g, const Part&, const Symbol& s) {
        CHECK(numbers.insert(s.Cp).second);
        CHECK(names.insert(s.Name).second);
        CHECK(s.Name[0] != 0);
        for (const char* c = s.Name; *c; c++) CHECK(*c >= 0x20 && *c < 0x7F);
        CHECK(BoxSymbols::Find(s.Cp) == &s);
        const bool shape = std::strcmp(g.Key, "shapes") == 0;
        CHECK((s.Icon == nullptr) == shape);
        CHECK((s.Artist == nullptr) == shape);
        CHECK(BoxSymbols::IsIcon(s.Cp) == !shape);
        if (shape) return;
        CHECK(s.Cp >= 0xE000 && s.Cp < 0xE121);
        CHECK(icons.insert(std::string(s.Artist) + "/" + s.Icon).second); // two artists drew a "fairy"
    });
    CHECK(icons.size() == 0xE121 - 0xE000); // no number is left out
    CHECK(!BoxSymbols::Find('A') && !BoxSymbols::Find(0xE121) && !BoxSymbols::Find(0) && !BoxSymbols::IsIcon(0xE121));
}

// Saved labels hold these numbers: a change of any breaks them.
static void TestPinned()
{
    auto is = [](uint32_t aCp, const char* aName) {
        const Symbol* s = BoxSymbols::Find(aCp);
        return s && std::strcmp(s->Name, aName) == 0;
    };
    CHECK(is(0xE000, "Flag"));
    CHECK(is(0xE00C, "Castle"));
    CHECK(is(0xE06F, "Wolf"));
    CHECK(is(0xE0F8, "Exit"));
    CHECK(is(0xE0B9, "Bell")); // moved to another group with its number
    CHECK(is(0xE0F9, "Speech"));
    CHECK(is(0xE120, "Vote"));
}

// The reference list and the table say the same, in the same order.
static void TestMatchesTheList()
{
    std::vector<std::string> table;
    const Part*  lastPart  = nullptr;
    const Group* lastGroup = nullptr;
    EachSymbol([&](const Group& g, const Part& p, const Symbol& s) {
        if (!s.Icon) return;
        if (&g != lastGroup) table.push_back(std::string("## ") + g.Label);
        if (&p != lastPart && p.Label) table.push_back(std::string("### ") + p.Label);
        lastGroup = &g;
        lastPart  = &p;
        char number[16];
        std::snprintf(number, sizeof(number), "U+%04X", s.Cp);
        table.push_back(std::string("| ") + number + " | " + s.Name + " | `" + s.Icon + "` | " + s.Artist + " |");
    });

    std::vector<std::string> list;
    std::ifstream            in("docs/reference/button-box-symbols.md", std::ios::binary);
    std::string              line, heading;
    while (std::getline(in, line))
    {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (line.compare(0, 3, "## ") == 0) heading = line; // kept only with icons under it
        else if (line.compare(0, 4, "### ") == 0 || line.compare(0, 4, "| U+") == 0)
        {
            if (!heading.empty()) list.push_back(heading);
            heading.clear();
            list.push_back(line);
        }
    }
    CHECK(list.size() == 289 + 10 + 4 + 7);
    CHECK(list == table);
}

// A symbol added without running tools/build_icon_font.py again would be an empty square.
static void TestFonts()
{
    const std::string icons  = ReadFont("resources/fonts/game-icons.ttf");
    const std::string shapes = ReadFont("resources/fonts/symbols.ttf");
    CHECK(icons.size() > 10000);
    CHECK(!FontHas(icons, 'A'));
    CHECK(!FontHas(icons, 0xE121));
    EachSymbol([&](const Group&, const Part&, const Symbol& s) {
        CHECK(FontHas(s.Icon ? icons : shapes, s.Cp));
        // Never offered for chat.
        CHECK((CharPicker::Find(s.Cp) == nullptr) == (s.Icon != nullptr));
    });
}

static void TestSymbolOf()
{
    CHECK(BoxSymbols::SymbolOf("\xE2\x98\x85") == 0x2605);
    CHECK(BoxSymbols::SymbolOf("\xEE\x80\x85") == 0xE005);
    CHECK(BoxSymbols::SymbolOf("") == 0);
    CHECK(BoxSymbols::SymbolOf("A") == 0);
    CHECK(BoxSymbols::SymbolOf("\xE2\x98\x85\xE2\x98\x85") == 0);
    CHECK(BoxSymbols::SymbolOf("A\xE2\x98\x85") == 0);
    CHECK(BoxSymbols::SymbolOf("\xEE\x84\xA1") == 0); // U+E121: after the last icon
    CHECK(BoxSymbols::SymbolOf("\xE2\x98") == 0);     // cut off
}

static void TestRecents()
{
    Saved s;
    CHECK(s.Recent().empty());
    s.Picked(0x41); // not in the list
    CHECK(s.Recent().empty());
    for (uint32_t i = 0; i < 11; i++) s.Picked(0xE000 + i);
    CHECK(s.Recent().size() == BoxSymbols::kMaxRecent);
    if (s.Recent().size() != BoxSymbols::kMaxRecent) return;
    CHECK(s.Recent().front() == 0xE00A && s.Recent().back() == 0xE001);
    s.Picked(0xE005);
    CHECK(s.Recent().size() == BoxSymbols::kMaxRecent && s.Recent()[0] == 0xE005 && s.Recent()[1] == 0xE00A);
    s.Picked(0x2605);
    CHECK(s.Recent().front() == 0x2605 && s.Recent().back() == 0xE002);
}

// The folded groups' keys, in order.
static std::string Folds(const Saved& aSaved)
{
    std::string out;
    for (size_t g = 0; g < BoxSymbols::GroupCount(); g++)
        if (aSaved.Folded(BoxSymbols::Groups()[g].Key)) out += std::string(BoxSymbols::Groups()[g].Key) + " ";
    return out;
}

static void TestFolds()
{
    Saved s;
    CHECK(Folds(s) == "other shapes ");
    s.SetFolded("mauve", true);
    s.SetFolded("mauve", false);
    CHECK(Folds(s) == "other shapes " && !s.Folded("mauve"));
    s.SetFolded("other", false);
    s.SetFolded("wvw", true);
    CHECK(Folds(s) == "wvw shapes ");
}

static void TestRoundTrip()
{
    const nlohmann::json j = nlohmann::json::parse("{\"recent\": [\"\xE2\x98\x85\"], \"folded\": [\"other\", \"shapes\"]}");
    Saved s;
    s.FromJson(j);
    CHECK(s.Recent() == std::vector<uint32_t>{0x2605});
    CHECK(s.ToJson() == j);

    Saved a;
    a.Picked(0xE0F8);
    a.Picked(0x2460);
    a.SetFolded("other", false);
    a.SetFolded("shapes", false);
    a.SetFolded("calls", true);
    Saved b;
    b.FromJson(nlohmann::json::parse(a.ToJson().dump())); // as it's read from the file
    CHECK(b.Recent() == a.Recent() && Folds(b) == "calls ");
    CHECK(Saved().ToJson() == nlohmann::json::parse(R"({"recent": [], "folded": ["other", "shapes"]})"));
}

static void TestReadsUntrusted()
{
    for (const char* text : {"null", "5", "[]", "{}", "\"other\"", R"({"recent": 5, "folded": {}})", R"({"recent": {"a": 1}, "folded": "other"})"})
    {
        Saved s;
        s.Picked(0xE000);
        s.SetFolded("calls", true);
        s.FromJson(nlohmann::json::parse(text)); // what was there before is gone
        CHECK(s.Recent().empty() && Folds(s) == "other shapes ");
    }
    Saved s;
    s.FromJson(nlohmann::json::parse("{\"recent\": [7, \"\", \"A\", \"\xE2\x98\x85\xE2\x98\x85\", \"\xEE\x84\xA1\", null, [\"\xE2\x98\x85\"], \"\xE2\x98\x85\", "
                                     "\"\xE2\x98\x85\", \"\xEE\x80\x80\"], \"folded\": [\"mauve\", 3, null, \"pve\", \"pve\"]}"));
    CHECK((s.Recent() == std::vector<uint32_t>{0x2605, 0xE000}));
    CHECK(Folds(s) == "pve ");
    s.FromJson(nlohmann::json::parse(R"({"folded": []})"));
    CHECK(Folds(s).empty());

    nlohmann::json many = {{"recent", nlohmann::json::array()}, {"folded", nlohmann::json::array()}};
    for (int i = 0; i < 1000; i++)
    {
        many["recent"].push_back(CharPicker::Utf8(0xE000 + i % 0xF9));
        many["folded"].push_back("mauve");
    }
    many["folded"].push_back("wvw");
    s.FromJson(many);
    CHECK(s.Recent().size() == BoxSymbols::kMaxRecent && s.Recent()[0] == 0xE000 && s.Recent()[9] == 0xE009);
}

// "Crossed swords (pvp), ...": what a search shows, with its group.
static std::string Shown(const std::string& aSearch, const Saved& aSaved)
{
    std::string out;
    for (const BoxSymbols::ViewGroup& g : BoxSymbols::Build(aSearch, aSaved))
    {
        CHECK(g.Open && !g.Parts.empty());
        for (const BoxSymbols::ViewPart& p : g.Parts)
        {
            CHECK(!p.Symbols.empty());
            for (const Symbol* s : p.Symbols) out += std::string(s->Name) + " (" + g.What->Key + (p.Label ? std::string(", ") + p.Label : "") + "), ";
        }
    }
    return out;
}

static void TestSearches()
{
    Saved s;
    CHECK(Shown("sword", s) == "Crossed swords (pvp), Sword (fighting), ");
    CHECK(Shown("  WOLF ", s) == "Wolf (other, Animals), Werewolf (other, Creatures), "); // folded, and case ignored
    CHECK(Folds(s) == "other shapes ");
    CHECK(Shown("digit seven", s) == "Circled digit seven (shapes), ");
    CHECK(Shown("fairy", s) == "Fairy (other, Creatures), "); // by the name, not the icon's (Butterfly's is "fairy" too)
    CHECK(BoxSymbols::Build("zzz", s).empty());
    CHECK(BoxSymbols::Build(std::string(5000, 'a'), s).empty());

    for (const char* none : {"", "   "})
    {
        const auto view = BoxSymbols::Build(none, s);
        CHECK(view.size() == 11);
        size_t n = 0;
        for (size_t g = 0; g < view.size(); g++)
        {
            CHECK(view[g].What == &BoxSymbols::Groups()[g] && view[g].Open == (g < 9) && view[g].Parts.empty() == (g >= 9));
            for (const auto& p : view[g].Parts) n += p.Symbols.size();
        }
        CHECK(n == 157);
    }
    s.SetFolded("other", false);
    const auto open = BoxSymbols::Build("", s);
    CHECK(open.size() == 11 && open[9].Open && open[9].Parts.size() == 7);
}

void RunBoxSymbolsTests()
{
    TestTable();
    TestPinned();
    TestMatchesTheList();
    TestFonts();
    TestSymbolOf();
    TestRecents();
    TestFolds();
    TestRoundTrip();
    TestReadsUntrusted();
    TestSearches();
}
