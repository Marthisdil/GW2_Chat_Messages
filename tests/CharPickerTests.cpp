// SPDX-License-Identifier: LGPL-3.0-only
// Standalone tests for src/CharPicker.cpp and its table, src/CharTable.cpp (docs/design.md,
// "Special character picker"). Code pages are given explicitly.

#include <cstdint>
#include <cstring>
#include <fstream>
#include <iterator>
#include <set>
#include <string>
#include <vector>

#include <nlohmann/json.hpp>

#include "CharPicker.h"
#include "ChatLine.h"
#include "CodePage.h"
#include "PasteRules.h"
#include "SendPlan.h"
#include "TestCheck.h"

using CharPicker::Caret;
using CharPicker::EHow;
using CharPicker::Range;

namespace
{
    // Western, Central European, Cyrillic, Greek, Turkish, Baltic, Japanese, Chinese, Korean, UTF-8.
    constexpr unsigned kPages[] = {1252, 1250, 1251, 1253, 1254, 1257, 932, 936, 949, 65001};

    template <class F>
    void EachChar(F&& aDo)
    {
        for (size_t t = 0; t < CharPicker::TabCount(); t++)
            for (size_t g = 0; g < CharPicker::Tabs()[t].Count; g++)
                for (size_t c = 0; c < CharPicker::Tabs()[t].Groups[g].Count; c++)
                    aDo(CharPicker::Tabs()[t].Groups[g].Chars[c]);
    }

    bool All(uint32_t) { return true; }

    bool Is(const Range& aRange, size_t aStart, size_t aEnd) { return aRange.Start == aStart && aRange.End == aEnd; }
}

static void TestTable()
{
    std::set<uint32_t> seen;
    EachChar([&](const CharPicker::Char& c) {
        CHECK(seen.insert(c.Cp).second); // no character twice
        // Seen in chat in game: typed on a Western PC (session AE) or pasted (session AG).
        CHECK(CodePage::CanType(c.Cp, 1252) || PasteRules::Allowed(c.Cp));
        // Never control or invisible characters, variation selectors, or more than one UTF-16 unit.
        CHECK(c.Cp > 0xA0 && c.Cp != 0xAD && c.Cp < 0x10000);
        CHECK(!ChatLine::IsSpaceLike(c.Cp));
        CHECK(!(c.Cp >= 0x2000 && c.Cp <= 0x200F) && !(c.Cp >= 0x2028 && c.Cp <= 0x202F) && !(c.Cp >= 0x2060 && c.Cp <= 0x206F));
        CHECK(!(c.Cp >= 0xD800 && c.Cp <= 0xF8FF) && !(c.Cp >= 0xFE00 && c.Cp <= 0xFE0F));
        CHECK(ChatLine::Utf16Length(CharPicker::Utf8(c.Cp)) == 1);
        // The name: plain English.
        CHECK(c.Name && *c.Name);
        for (const char* p = c.Name; *p; p++) CHECK(*p >= 0x20 && *p < 0x7F);
        CHECK(CharPicker::Find(c.Cp) == &c);
    });
    CHECK(seen.size() > 600);

    // The seven that Windows-1252 has but chat draws blank.
    for (uint32_t cp : {0x02C6u, 0x02DCu, 0x00A4u, 0x00B7u, 0x00B8u, 0x0192u, 0x00FFu}) CHECK(!CharPicker::Find(cp));
    // Political and religious symbols (owner, 2026-12-23): ankh, crosses, crescent, Farsi symbol,
    // khanda, hammer and sickle, the I Ching trigrams, the wheel of dharma. The peace sign and
    // yin yang stay.
    for (uint32_t cp = 0x2625; cp <= 0x262D; cp++) CHECK(!CharPicker::Find(cp));
    for (uint32_t cp = 0x2630; cp <= 0x2638; cp++) CHECK(!CharPicker::Find(cp));
    CHECK(CharPicker::Find(0x262E) && CharPicker::Find(0x262F));
    // Every other character a Western PC types above ASCII is offered.
    for (uint32_t cp = 0xA1; cp <= 0xFE; cp++)
        CHECK((CharPicker::Find(cp) != nullptr) == (cp != 0xA4 && cp != 0xAD && cp != 0xB7 && cp != 0xB8));

    CHECK(CharPicker::Find(0x2665) && std::strcmp(CharPicker::Find(0x2665)->Name, "Black heart suit") == 0);
    CHECK(!CharPicker::Find('A') && !CharPicker::Find(0) && !CharPicker::Find(0x1F600));
}

static void TestHowSent()
{
    CHECK(CharPicker::HowSent(0x00A9, 1252) == EHow::Typed);
    CHECK(CharPicker::HowSent(0x2605, 1252) == EHow::Pasted);
    CHECK(CharPicker::HowSent(0x00F1, 1251) == EHow::No); // n with tilde on a Cyrillic PC: refused by SendPlan too
    CHECK(CharPicker::HowSent(0x2605, 932) == EHow::Typed);

    // What can be clicked is exactly what SendPlan sends, on every code page.
    for (unsigned page : kPages)
        EachChar([&](const CharPicker::Char& c) {
            MacroTree::Line l;
            l.Channel = MacroTree::EChannel::Say;
            l.Message = CharPicker::Utf8(c.Cp);
            const SendPlan::Plan plan = SendPlan::Build({l}, false, {}, page);
            const EHow how = CharPicker::HowSent(c.Cp, page);
            CHECK(plan.Error.empty() == (how != EHow::No));
            bool pasted = false;
            for (const SendPlan::Step& s : plan.Steps) pasted = pasted || s.Type == SendPlan::EStep::Paste;
            CHECK(pasted == (how == EHow::Pasted));
        });
}

static void TestAltCode()
{
    CHECK(CharPicker::AltCode(0x00A9, 1252) == "0169");
    CHECK(CharPicker::AltCode(0x2022, 1252) == "0149");
    CHECK(CharPicker::AltCode(0x20AC, 1252) == "0128");
    CHECK(CharPicker::AltCode(0x20AC, 1251) == "0136"); // every code page is different
    CHECK(CharPicker::AltCode(0x0141, 1250) == "0163");
    CHECK(CharPicker::AltCode(0x2605, 1252).empty()); // pasted
    CHECK(CharPicker::AltCode(0x2605, 932).empty());  // two bytes
    CHECK(CharPicker::AltCode(0x00A9, 65001).empty());
    CHECK(CharPicker::AltCode('A', 1252).empty());
}

static void TestView()
{
    const CharPicker::View all = CharPicker::Build(1252, All);
    CHECK(all.Tabs.size() == CharPicker::TabCount());
    CHECK(all.Lacking.empty());
    const CharPicker::Cell* heart = CharPicker::FindCell(all, 0x2665);
    CHECK(heart && heart->How == EHow::Pasted && heart->Alt.empty() && heart->Text == "\xE2\x99\xA5");
    const CharPicker::Cell* copyright = CharPicker::FindCell(all, 0x00A9);
    CHECK(copyright && copyright->How == EHow::Typed && copyright->Alt == "0169");
    CHECK(!CharPicker::FindCell(all, 'A'));

    // Dimmed, but there: its tab has others that can be sent.
    const CharPicker::View cyrillic = CharPicker::Build(1251, All);
    const CharPicker::Cell* n = CharPicker::FindCell(cyrillic, 0x00F1);
    CHECK(n && n->How == EHow::No && n->Alt.empty());

    // A character the font lacks is hidden and listed; an empty group and an empty tab go too.
    const CharPicker::View noCjk = CharPicker::Build(1252, [](uint32_t cp) { return cp < 0x3000 && cp != 0x2605; });
    CHECK(noCjk.Tabs.size() == CharPicker::TabCount() - 1);
    CHECK(!CharPicker::FindCell(noCjk, 0x2605) && CharPicker::FindCell(noCjk, 0x2606));
    CHECK(!noCjk.Lacking.empty() && noCjk.Lacking.front() == 0x2605);
    CHECK(CharPicker::Build(1252, [](uint32_t) { return false; }).Tabs.empty());

    // A tab with nothing this PC can send is hidden: here only letters the Cyrillic page lacks.
    const CharPicker::View letters = CharPicker::Build(1251, [](uint32_t cp) { return cp >= 0xC0 && cp <= 0xFE && cp != 0xD7 && cp != 0xF7; });
    CHECK(letters.Tabs.empty() && letters.Lacking.size() > 100);
    for (unsigned page : kPages)
        for (const CharPicker::ViewTab& t : CharPicker::Build(page, All).Tabs)
        {
            bool any = false;
            for (const CharPicker::ViewGroup& g : t.Groups)
            {
                CHECK(!g.Cells.empty());
                for (const CharPicker::Cell& c : g.Cells) any = any || c.How != EHow::No;
            }
            CHECK(any);
        }
}

static void TestRecent()
{
    CharPicker::Recent r;
    r.Picked(0x2605);
    r.Picked(0x2665);
    r.Picked(0x2605); // again: to the front, once
    r.Picked('A');    // not in the table
    CHECK((r.Chars() == std::vector<uint32_t>{0x2605, 0x2665}));
    CHECK(r.ToJson().dump() == "[\"\xE2\x98\x85\",\"\xE2\x99\xA5\"]");
    CharPicker::Recent back;
    back.FromJson(r.ToJson());
    CHECK(back.Chars() == r.Chars());

    for (uint32_t cp = 0x2190; cp < 0x2190 + 30; cp++) r.Picked(cp);
    CHECK(r.Chars().size() == CharPicker::kMaxRecent);

    // settings.json is untrusted: anything else is skipped, and what was there is replaced.
    using nlohmann::json;
    for (const json& bad : {json(nullptr), json("x"), json(5), json::object(), json{{"a", 1}}})
    {
        r.FromJson(bad);
        CHECK(r.Chars().empty());
        r.Picked(0x2605);
    }
    r.FromJson(json::array({1, nullptr, "", "A", "\xE2\x98\x85x", "\xE2\x98", "\xF0\x9F\x98\x80", "\xE2\x98\xAD",
                            "\xE2\x98\x85", "\xE2\x98\x85", json::array({"\xE2\x99\xA5"}), "\xE2\x99\xA5"}));
    CHECK((r.Chars() == std::vector<uint32_t>{0x2605, 0x2665}));
    json many = json::array();
    for (uint32_t cp = 0x2190; cp < 0x2190 + 90; cp++) many.push_back(CharPicker::Utf8(cp));
    r.FromJson(many);
    CHECK(r.Chars().size() == CharPicker::kMaxRecent && r.Chars().front() == 0x2190);
    json huge = json::array();
    for (int i = 0; i < 5000; i++) huge.push_back("nothing");
    huge.push_back("\xE2\x98\x85");
    r.FromJson(huge); // only the start of a long list is looked at
    CHECK(r.Chars().empty());
}

static void TestInsert()
{
    const std::string star = "\xE2\x98\x85";
    std::string s = "Stack here";
    CHECK(Is(CharPicker::Insert(s, {5, 5}, 0x2605), 8, 8) && s == "Stack" + star + " here");
    s = "Stack here";
    CHECK(Is(CharPicker::Insert(s, {6, 10}, 0x2605), 9, 9) && s == "Stack " + star); // replaces a selection
    s.clear();
    CHECK(Is(CharPicker::Insert(s, {0, 0}, 0x00E9), 2, 2) && s == "\xC3\xA9");
    s = "ab";
    CHECK(Is(CharPicker::Insert(s, {99, 99}, 0x2605), 5, 5) && s == "ab" + star); // past the end: the end
    s = "abc";
    CHECK(Is(CharPicker::Insert(s, {2, 1}, 0x2605), 4, 4) && s == "a" + star + "c"); // backwards

    // Never inside a character: moved to its start.
    s = star + star;
    CHECK(Is(CharPicker::Snap(s, 1, 1), 0, 0));
    CHECK(Is(CharPicker::Snap(s, 5, 2), 0, 3));
    CHECK(Is(CharPicker::Snap(s, 3, 6), 3, 6));
    const std::string smile = "\xF0\x9F\x98\x80";
    for (size_t i = 0; i < 4; i++) CHECK(Is(CharPicker::Snap(smile, i, i), 0, 0));
    CHECK(Is(CharPicker::Snap(smile, 4, 4), 4, 4));
    for (size_t from = 0; from <= 7; from++)
        for (size_t to = 0; to <= 7; to++)
        {
            std::string t = star + star;
            CharPicker::Insert(t, {from, to}, 0x00E9);
            for (size_t i = 0; i < t.size();)
            {
                uint32_t cp = 0;
                i += ChatLine::CodePointAt(t, i, cp);
                CHECK(cp == 0x2605 || cp == 0x00E9);
            }
        }
    // Broken UTF-8 (a hand-edited file) never crashes it or loops.
    s = "\x98\x85\xE2";
    CharPicker::Insert(s, {1, 2}, 0x2605);
    CHECK(s.find(star) != std::string::npos);
}

static void TestCaret()
{
    Caret c;
    CHECK(Is(c.In(1, 0, "hello"), 5, 5)); // nothing known: the end
    c.Note(1, 0, "hello", 2, 2);
    CHECK(Is(c.In(1, 0, "hello"), 2, 2));
    c.Note(1, 0, "hello", 4, 1); // a selection made backwards
    CHECK(Is(c.In(1, 0, "hello"), 1, 4));
    CHECK(Is(c.In(1, 1, "hello"), 5, 5));   // another line
    CHECK(Is(c.In(2, 0, "hello"), 5, 5));   // another macro
    CHECK(Is(c.In(1, 0, "hello!"), 6, 6));  // changed since (Raw text, a link file, the line moved)
    CHECK(Is(c.In(1, 0, ""), 0, 0));
    CHECK(c.IsFor(1, 0, "hello") && !c.IsFor(1, 0, "hell") && !c.IsFor(1, 1, "hello") && !c.IsFor(2, 0, "hello"));
    c.Forget();
    CHECK(Is(c.In(1, 0, "hello"), 5, 5) && !c.IsFor(1, 0, "hello"));

    // Several in a row, as the window does it.
    std::string s = "ab";
    c.Note(7, 3, s, 1, 1);
    for (uint32_t cp : {0x2605u, 0x2665u})
    {
        const Range at = CharPicker::Insert(s, c.In(7, 3, s), cp);
        c.Note(7, 3, s, at.Start, at.End);
    }
    CHECK(s == "a\xE2\x98\x85\xE2\x99\xA5" "b");
}

// Whether the font has a glyph for a character: its cmap's format 4 table, the only kind our font
// tool writes for these (all below U+10000).
static bool FontHas(const std::string& aFont, uint32_t aCp)
{
    auto u16 = [&](size_t aAt) -> uint32_t {
        if (aAt + 2 > aFont.size()) return 0;
        return static_cast<uint8_t>(aFont[aAt]) << 8 | static_cast<uint8_t>(aFont[aAt + 1]);
    };
    auto u32 = [&](size_t aAt) { return static_cast<size_t>(u16(aAt)) << 16 | u16(aAt + 2); };
    size_t cmap = 0;
    for (uint32_t i = 0; i < u16(4); i++)
        if (aFont.compare(12 + i * 16, 4, "cmap") == 0) cmap = u32(12 + i * 16 + 8);
    if (cmap == 0) return false;
    for (uint32_t t = 0; t < u16(cmap + 2); t++)
    {
        const size_t sub = cmap + u32(cmap + 4 + t * 8 + 4);
        if (u16(sub) != 4) continue;
        const size_t segs = u16(sub + 6) / 2, ends = sub + 14, starts = ends + segs * 2 + 2;
        const size_t deltas = starts + segs * 2, offsets = deltas + segs * 2;
        for (size_t s = 0; s < segs; s++)
        {
            if (aCp > u16(ends + s * 2)) continue;
            const uint32_t start = u16(starts + s * 2), offset = u16(offsets + s * 2);
            if (aCp < start) break;
            uint32_t glyph = aCp;
            if (offset != 0) glyph = u16(offsets + s * 2 + offset + (aCp - start) * 2);
            if (offset != 0 && glyph == 0) break;
            return ((glyph + u16(deltas + s * 2)) & 0xFFFF) != 0;
        }
    }
    return false;
}

// The built-in font (tools/build_symbol_font.py) and the table stay in step: a character added to
// the table without running the tool again would be hidden in the picker.
static void TestFont()
{
    std::ifstream in("resources/fonts/symbols.ttf", std::ios::binary);
    const std::string font((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
    CHECK(font.size() > 10000);
    CHECK(!FontHas(font, 0x2600)); // not in the table: the check can tell
    CHECK(!FontHas(font, 'A'));
    EachChar([&](const CharPicker::Char& c) { CHECK(FontHas(font, c.Cp)); });
}

void RunCharPickerTests()
{
    TestFont();
    TestTable();
    TestHowSent();
    TestAltCode();
    TestView();
    TestRecent();
    TestInsert();
    TestCaret();
}
