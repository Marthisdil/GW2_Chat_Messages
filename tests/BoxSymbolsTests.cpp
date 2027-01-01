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

#include "CharPicker.h"
#include "FontFile.h"
#include "TestCheck.h"

using BoxSymbols::Group;
using BoxSymbols::Part;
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
    const std::vector<std::string> keys = {"calls",    "wvw",         "pvp",      "pve",   "raids",
                                           "fractals", "roleplaying", "fighting", "other", "shapes"};
    CHECK(BoxSymbols::GroupCount() == keys.size());
    size_t game = 0, other = 0, shapes = 0;
    for (size_t g = 0; g < BoxSymbols::GroupCount() && g < keys.size(); g++)
    {
        const Group& group = BoxSymbols::Groups()[g];
        CHECK(group.Key == keys[g]);
        CHECK(group.StartsFolded == (g >= 8));
        CHECK(group.Count == (g == 8 ? 7u : 1u));
        size_t n = 0;
        for (size_t p = 0; p < group.Count; p++)
        {
            n += group.Parts[p].Count;
            CHECK((group.Parts[p].Label != nullptr) == (g == 8));
        }
        (g < 8 ? game : g == 8 ? other : shapes) += n;
    }
    CHECK(game == 111);
    CHECK(other == 138);
    CHECK(shapes == 49);

    uint32_t              next = 0xE000;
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
        CHECK(s.Cp == next++);
        CHECK(icons.insert(std::string(s.Artist) + "/" + s.Icon).second); // two artists drew a "fairy"
    });
    CHECK(next == 0xE0F9);
    CHECK(!BoxSymbols::Find('A') && !BoxSymbols::Find(0xE0F9) && !BoxSymbols::Find(0) && !BoxSymbols::IsIcon(0xE0F9));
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
        else if (line.compare(0, 4, "### ") == 0)
        {
            if (!heading.empty()) list.push_back(heading);
            heading.clear();
            list.push_back(line);
        }
        else if (line.compare(0, 4, "| U+") == 0)
        {
            if (!heading.empty()) list.push_back(heading);
            heading.clear();
            list.push_back(line);
        }
    }
    CHECK(list.size() == 249 + 9 + 7);
    CHECK(list == table);
}

// A symbol added without running tools/build_icon_font.py again would be an empty square.
static void TestFonts()
{
    const std::string icons  = ReadFont("resources/fonts/game-icons.ttf");
    const std::string shapes = ReadFont("resources/fonts/symbols.ttf");
    CHECK(icons.size() > 10000);
    CHECK(!FontHas(icons, 'A'));
    CHECK(!FontHas(icons, 0xE0F9));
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
    CHECK(BoxSymbols::SymbolOf("\xEE\x83\xB9") == 0); // U+E0F9: after the last icon
    CHECK(BoxSymbols::SymbolOf("\xE2\x98") == 0);     // cut off
}

void RunBoxSymbolsTests()
{
    TestTable();
    TestPinned();
    TestMatchesTheList();
    TestFonts();
    TestSymbolOf();
}
