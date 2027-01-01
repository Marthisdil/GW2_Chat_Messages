// SPDX-License-Identifier: LGPL-3.0-only
// Tests for ButtonBoxes (the button boxes: the saved list, the limits, adding and moving squares,
// labels, the grid, the places beside a box, drags).

#include <cmath>
#include <cstdio>
#include <string>
#include <vector>

#include <nlohmann/json.hpp>

#include "ButtonBoxes.h"
#include "CustomColour.h"
#include "FolderColours.h"
#include "OnScreenButtons.h"
#include "TestCheck.h"

using namespace ButtonBoxes;
using nlohmann::json;

namespace
{
    std::string Hex(uint64_t aId)
    {
        char buf[17];
        std::snprintf(buf, sizeof(buf), "%016llx", static_cast<unsigned long long>(aId));
        return buf;
    }

    // One box (id 1) read from aFields, an object's text without its braces.
    Box ReadOne(const std::string& aFields)
    {
        List l;
        l.FromJson(json::parse(R"([{"id": "0000000000000001", )" + aFields + "}]"));
        return l.Boxes().empty() ? Box{} : l.Boxes()[0];
    }

    // The ids of box aBox's squares, in order.
    std::vector<uint64_t> Ids(const List& aList, uint64_t aBox)
    {
        std::vector<uint64_t> out;
        if (const Box* b = aList.Find(aBox))
            for (const Square& s : b->Squares) out.push_back(s.Id);
        return out;
    }

    using IdList = std::vector<uint64_t>;

    // Box 1 with squares 0xA, 0xB and 0xC.
    List Abc()
    {
        List l;
        l.AddBox(1, "WvW");
        for (uint64_t id : {0xAull, 0xBull, 0xCull}) l.Add(1, id, 99, 0);
        return l;
    }
}

static void TestRoundTrip()
{
    const json saved = json::parse(R"([
        {"id": "00000000000000b1", "name": "WvW", "shown": true, "locked": false, "show_name": true,
         "columns": 4, "square": 40, "x": 1200.0, "y": 300.0, "screen_w": 2560.0, "screen_h": 1440.0,
         "squares": [{"id": "00000000000000a1", "label": "WP", "colour": "blue", "symbol_colour": "white"}, {"id": "00000000000000a2"}]},
        {"id": "00000000000000b2", "name": "Raids", "shown": false, "locked": true, "show_name": false,
         "columns": 10, "square": 56, "squares": []}
    ])");
    List l;
    l.FromJson(saved);
    CHECK(l.ToJson() == saved);
    CHECK(l.Boxes().size() == 2 && l.CountSquares() == 2 && l.HasItem(0xa2) && !l.HasItem(0xa3));
    const Box* b = l.Find(0xb1);
    CHECK(b && b->Place.Valid && b->Place.X == 1200.0f && b->Squares[0].Label == "WP" && b->Squares[1].Colour.empty());
    CHECK(b && b->Squares[0].Ink == kInkWhite && b->Squares[1].Ink.empty());
}

static void TestWrongJson()
{
    for (const char* text : {"null", "{}", "\"x\"", "5"})
    {
        List l;
        l.AddBox(1, "Old");
        l.FromJson(json::parse(text));
        CHECK(l.Boxes().empty()); // and what was there is gone
    }
    json many = json::parse(R"([7, {}, {"id": "zz"}, {"id": "0000000000000000"}, {"id": 5}])");
    for (uint64_t i = 1; i <= 12; i++) many.push_back(json{{"id", Hex(i)}});
    many.insert(many.begin() + 6, json{{"id", Hex(1)}, {"name", "Again"}});
    List l;
    l.FromJson(many);
    CHECK(l.Boxes().size() == kMaxBoxes && l.Find(1) && l.Find(10) && !l.Find(11));
    CHECK(l.Boxes()[0].Name == "Button box"); // the first one with the id, without a name

    CHECK(ReadOne(R"("name": 5)").Name == "Button box");
    CHECK(ReadOne(R"("name": " \n ")").Name == "Button box");
    CHECK(ReadOne(R"("name": " WvW ")").Name == "WvW");
    for (const char* v : {"0", "11", "4.5", "\"4\"", "-1", "1e300", "18446744073709551615", "null"})
        CHECK(ReadOne(std::string("\"columns\": ") + v).Columns == kDefaultColumns);
    CHECK(ReadOne("\"columns\": 1").Columns == 1 && ReadOne("\"columns\": 10").Columns == 10);
    for (const char* v : {"27", "57", "null"}) CHECK(ReadOne(std::string("\"square\": ") + v).SquarePx == kDefaultSquare);
    CHECK(ReadOne("\"square\": 28").SquarePx == 28 && ReadOne("\"square\": 56").SquarePx == 56);
    const Box b = ReadOne(R"("shown": 1, "locked": "yes", "show_name": 0, "x": 1e300, "y": 1, "screen_w": 1, "screen_h": 1)");
    CHECK(b.Shown && !b.Locked && b.ShowName && !b.Place.Valid);
}

static void TestWrongSquares()
{
    CHECK(ReadOne(R"("squares": {})").Squares.empty());
    CHECK(ReadOne(R"("squares": "x")").Squares.empty());
    const Box b = ReadOne(R"("squares": [5, {}, {"id": "zz"}, {"id": "00000000000000a1", "label": 7, "colour": [], "symbol_colour": 1},
                             {"id": "00000000000000a1", "label": "X"}, {"id": "00000000000000a2", "colour": "NOT A KEY", "symbol_colour": "NOT A KEY"}])");
    CHECK(b.Squares.size() == 2 && b.Squares[0].Label.empty() && b.Squares[0].Colour.empty() && b.Squares[1].Colour.empty());
    CHECK(b.Squares.size() == 2 && b.Squares[0].Ink.empty() && b.Squares[1].Ink.empty());

    json boxes = json::array();
    for (uint64_t box = 1; box <= 2; box++)
    {
        json squares = json::array();
        for (uint64_t i = 1; i <= 30; i++) squares.push_back(json{{"id", Hex(box * 100 + i)}});
        boxes.push_back(json{{"id", Hex(box)}, {"squares", squares}});
    }
    List l;
    l.FromJson(boxes);
    CHECK(l.CountSquares() == 50 && l.Boxes()[0].Squares.size() == 30 && l.Boxes()[1].Squares.size() == 20);
}

static void TestLabels()
{
    CHECK(CleanLabel("WP") == "WP" && CleanLabel("").empty());
    CHECK(CleanLabel("ABCDE") == "ABC");
    CHECK(CleanLabel("A\nB\x7F") == "AB");
    CHECK(CleanLabel("\u200BA\u200D\u202EB\uFEFF\uFE0F") == "AB"); // zero-width, direction and variation marks
    CHECK(CleanLabel("\uE005") == "\uE005");                         // a game symbol's number (part 1b)
    CHECK(CleanLabel("\u00E9\u00E8\u00EA\u00EB") == "\u00E9\u00E8\u00EA");
    CHECK(CleanLabel("\xC3") == "" && CleanLabel("A\xFF\xE2\x82") == "A"); // broken UTF-8
    // A colour this version doesn't know is kept.
    List l;
    l.FromJson(json::parse(R"([{"id": "0000000000000001", "squares": [{"id": "00000000000000a1", "label": "ABCDE", "colour": "mauve", "symbol_colour": "gold"}]}])"));
    CHECK(l.Boxes()[0].Squares[0].Label == "ABC" && l.ToJson()[0]["squares"][0]["colour"] == "mauve");
    CHECK(l.ToJson()[0]["squares"][0]["symbol_colour"] == "gold"); // nor a symbol colour
    // Custom colours.
    l.FromJson(json::parse(R"([{"id": "0000000000000001", "squares": [{"id": "00000000000000a1", "colour": "rgb-3fa9f5", "symbol_colour": "rgb-112233"}]}])"));
    const json square = l.ToJson()[0]["squares"][0];
    CHECK(square["colour"] == "rgb-3fa9f5" && square["symbol_colour"] == "rgb-112233");
}

static void TestNames()
{
    CHECK(CleanName("  WvW\n") == "WvW" && CleanName(" \t ").empty());
    CHECK(CleanName("A\nB") == "A B");
    std::string longName;
    for (int i = 0; i < 45; i++) longName += "\u00E9"; // 2 bytes each: 40 characters are 80 bytes
    CHECK(CleanName(longName).size() == 80);
    CHECK(CleanName("A\xFF") == "A");
}

static void TestLimits()
{
    List l;
    CHECK(!l.AddBox(0, "No id") && !l.AddBox(1, "  "));
    for (uint64_t i = 1; i <= kMaxBoxes; i++) CHECK(l.AddBox(i, "Box"));
    CHECK(!l.AddBox(99, "One more"));
    CHECK(l.RemoveBox(10) && !l.RemoveBox(10) && !l.AddBox(1, "Taken") && l.AddBox(10, "Again"));
    for (uint64_t i = 1; i <= 10; i++) CHECK(l.Add(1, 100 + i, 99, 0) == EAdd::Added);
    CHECK(l.Add(2, 200, 0, 40) == EAdd::Full && l.CountSquares() == 10);
    CHECK(l.Add(2, 200, 0, 39) == EAdd::Added);
    CHECK(l.Add(77, 200, 0, 0) == EAdd::NoBox && l.Add(2, 0, 0, 0) == EAdd::NoBox);
}

static void TestAddAndMove()
{
    List l = Abc();
    l.AddBox(2, "Raids");
    CHECK(l.Add(1, 0xA, 0, 0) == EAdd::AlreadyThere && Ids(l, 1) == (IdList{0xA, 0xB, 0xC}));
    CHECK(l.Add(2, 0xA, 0, 0) == EAdd::Added && l.SetLook(2, 0xA, "WPxx", "blue", ""));
    CHECK(l.Find(1)->Squares[0].Label.empty() && l.Find(2)->Squares[0].Label == "WPx");
    CHECK(!l.SetLook(2, 0xA, "WPx", "blue", "") && !l.SetLook(2, 0xF, "", "", "")); // nothing changed, no such square
    CHECK(l.Add(1, 0xD, 1, 0) == EAdd::Added && Ids(l, 1) == (IdList{0xA, 0xD, 0xB, 0xC}));
    CHECK(l.Take(1, 0xD) && !l.Take(1, 0xD));

    CHECK(l.Move(1, 0xA, 3) && Ids(l, 1) == (IdList{0xB, 0xC, 0xA}));
    l = Abc();
    const uint64_t gen = l.Gen();
    CHECK(!l.Move(1, 0xB, 1) && !l.Move(1, 0xB, 2) && !l.Move(1, 0xF, 0) && l.Gen() == gen);
    CHECK(l.Move(1, 0xC, 0) && Ids(l, 1) == (IdList{0xC, 0xA, 0xB}) && l.Gen() != gen);
    CHECK(l.Move(1, 0xC, 99) && Ids(l, 1) == (IdList{0xA, 0xB, 0xC})); // past the end: the end

    CHECK(l.RemoveItem(0xB) && !l.RemoveItem(0xB) && Ids(l, 1) == (IdList{0xA, 0xC}));
}

// A square dragged from one box onto another.
static void TestMoveToAnotherBox()
{
    List l = Abc();
    l.AddBox(2, "Raids");
    CHECK(l.Add(2, 0xF, 0, 0) == EAdd::Added && l.SetLook(1, 0xB, "WP", "blue", kInkWhite));
    CHECK(l.MoveTo(1, 0xB, 2, 0) == EAdd::Added && Ids(l, 1) == (IdList{0xA, 0xC}) && Ids(l, 2) == (IdList{0xB, 0xF}));
    CHECK(l.Find(2)->Squares[0].Label == "WP" && l.Find(2)->Squares[0].Colour == "blue" && l.Find(2)->Squares[0].Ink == kInkWhite); // it keeps its look
    CHECK(l.MoveTo(1, 0xA, 2, 99) == EAdd::Added && Ids(l, 2) == (IdList{0xB, 0xF, 0xA}));
    // It's there already, a box is locked, or something isn't there: both stay as they are.
    CHECK(l.Add(1, 0xA, 0, 0) == EAdd::Added);
    const uint64_t gen = l.Gen();
    CHECK(l.MoveTo(1, 0xA, 2, 0) == EAdd::AlreadyThere && l.MoveTo(1, 0xE, 2, 0) == EAdd::NoBox && l.MoveTo(1, 0xC, 9, 0) == EAdd::NoBox);
    CHECK(l.MoveTo(1, 0xA, 1, 0) == EAdd::AlreadyThere && l.Gen() == gen);
    CHECK(l.SetLocked(2, true) && l.MoveTo(1, 0xC, 2, 0) == EAdd::Locked && l.MoveTo(2, 0xF, 1, 0) == EAdd::Locked);
    CHECK(Ids(l, 1) == (IdList{0xA, 0xC}) && Ids(l, 2) == (IdList{0xB, 0xF, 0xA}));
    // Every place is taken: a move takes none, so it always works.
    List full;
    full.AddBox(1, "A");
    full.AddBox(2, "B");
    for (uint64_t i = 1; i <= OnScreenButtons::kMaxButtons; i++) CHECK(full.Add(1, i, 99, 0) == EAdd::Added);
    CHECK(full.Add(2, 99, 0, 0) == EAdd::Full && full.MoveTo(1, 7, 2, 0) == EAdd::Added && Ids(full, 2) == (IdList{7}));
}

static void TestLockedBox()
{
    List l = Abc();
    CHECK(l.SetLocked(1, true) && !l.SetLocked(1, true));
    CHECK(l.Add(1, 0xD, 0, 0) == EAdd::Locked && !l.Move(1, 0xA, 3) && !l.Take(1, 0xA));
    CHECK(l.RemoveItem(0xA) && Ids(l, 1) == (IdList{0xB, 0xC}));
}

static void TestSettings()
{
    List l;
    l.AddBox(1, "WvW");
    CHECK(l.Rename(1, " Raids ") && l.Find(1)->Name == "Raids" && !l.Rename(1, "Raids") && !l.Rename(1, " ") && !l.Rename(2, "X"));
    CHECK(l.SetShown(1, false) && !l.SetShown(1, false) && l.SetShowName(1, false) && !l.SetShowName(1, false));
    CHECK(l.SetColumns(1, 99) && l.Find(1)->Columns == kMaxColumns && l.SetColumns(1, 0) && l.Find(1)->Columns == kMinColumns);
    CHECK(l.SetSquarePx(1, 99) && l.Find(1)->SquarePx == kMaxSquare && l.SetSquarePx(1, 1) && l.Find(1)->SquarePx == kMinSquare);
    CHECK(!l.SetPlace(1, Spot{}) && l.SetPlace(1, QuickWindow::SpotFor({10.0f, 20.0f}, {800.0f, 600.0f})) && l.Find(1)->Place.X == 10.0f);
}

// --- Looks and geometry --------------------------------------------------------------------------

// A font with Latin letters and signs, but no "?", Han characters or private ones.
static bool Latin(uint32_t aCp) { return aCp != '?' && (aCp < 0x250 || aCp == 0x2022); }
static bool Nothing(uint32_t) { return false; }

static const char* const kDot = "\u2022";

static void TestDefaultLabels()
{
    CHECK(DefaultLabel("WvW Rally", Latin) == "WR" && DefaultLabel("Heal", Latin) == "He");
    CHECK(DefaultLabel("  two  words here", Latin) == "tw" && DefaultLabel("x", Latin) == "x");
    CHECK(DefaultLabel("", Latin) == kDot && DefaultLabel("???", Latin) == kDot);
    CHECK(DefaultLabel("\u00C9t\u00E9 chaud", Latin) == "\u00C9c");
    CHECK(DefaultLabel("\u96C6\u5408 \u5730\u70B9", Latin) == kDot);
    CHECK(DefaultLabel("\u96C6\u5408 Rally", Latin) == "Ra"); // what the font lacks is left out
    CHECK(DefaultLabel("Example: (Tarir)", Latin) == "ET" && DefaultLabel("- Heal -", Latin) == "He"); // letters before signs
    CHECK(DefaultLabel("++", Latin) == "++");                                                         // but signs before a dot
    CHECK(DefaultLabel("Heal", Nothing) == "."); // not even the dot
    // A game symbol's number in a name is never drawn as the symbol, whatever the fonts have.
    const auto everything = [](uint32_t) { return true; };
    CHECK(DefaultLabel("\uE005 Rally", everything) == "Ra" && DefaultLabel("\uE005", everything) == kDot);
    CHECK(DefaultLabel("\uF8FF\uE000x", everything) == "x");
}

static void TestChosenLabels()
{
    Square s;
    CHECK(LabelOf(s, "WvW Rally", Latin) == "WR");
    s.Label = "WP";
    CHECK(LabelOf(s, "Heal", Latin) == "WP");
    s.Label = "\uE005";
    CHECK(LabelOf(s, "Heal", Latin) == "He");
    s.Label = "\u96C6";
    CHECK(LabelOf(s, "Heal", Latin) == "He");
    s.Label = "W\uE005";
    CHECK(LabelOf(s, "Heal", Latin) == "W");
    s.Label = " ";
    CHECK(LabelOf(s, "Heal", Latin) == "He"); // nothing to see in it
}

static void TestTextOnColours()
{
    for (size_t i = 0; i < FolderColours::Count(); i++)
    {
        const FolderColours::Entry& c = FolderColours::Palette()[i];
        CHECK(DarkText(c.R, c.G, c.B));
    }
    CHECK(DarkText(1.0f, 1.0f, 1.0f) && !DarkText(0.0f, 0.0f, 0.0f) && !DarkText(0.2f, 0.2f, 0.5f));
}

static void TestSymbolColour()
{
    const CustomColour::Rgb black{0, 0, 0}, white{255, 255, 255}, blue{0x3F, 0xA9, 0xF5};
    for (const float v : {0.0f, 1.0f})
    {
        const CustomColour::Rgb best = v == 1.0f ? black : white;
        CHECK(LabelColour(kInkWhite, true, v, v, v) == white && LabelColour(kInkBlack, true, v, v, v) == black);
        CHECK(LabelColour("rgb-3fa9f5", true, v, v, v) == blue);
        // Automatic, a key that means nothing here, and a gold or greyed square: what reads better.
        for (const char* ink : {"", "gold", "blue", "rgb-12"}) CHECK(LabelColour(ink, true, v, v, v) == best);
        for (const char* ink : {"", kInkWhite, kInkBlack, "rgb-3fa9f5"}) CHECK(LabelColour(ink, false, v, v, v) == best);
    }
    List l = Abc();
    const uint64_t gen = l.Gen();
    CHECK(l.SetLook(1, 0xA, "", "", kInkBlack) && l.Gen() != gen && l.FindSquare(1, 0xA)->Ink == kInkBlack);
    CHECK(!l.SetLook(1, 0xA, "", "", kInkBlack) && l.SetLook(1, 0xA, "", "", "NOT A KEY") && l.FindSquare(1, 0xA)->Ink.empty());
}

static void TestGrids()
{
    Grid g = MakeGrid(6, 4, 40.0f, 4.0f, 1000.0f, 1000.0f);
    CHECK(g.Columns == 4 && g.Rows == 2 && g.Size.X == 172.0f && g.Size.Y == 84.0f);
    CHECK(MakeGrid(50, 10, 56.0f, 4.0f, 300.0f, 9000.0f).Columns == 5); // no more fit on the screen
    CHECK(MakeGrid(6, 4, 40.0f, 4.0f, 10.0f, 9000.0f).Columns == 1);
    g = MakeGrid(0, 4, 40.0f, 4.0f, 1000.0f, 1000.0f); // an empty box: one square's room
    CHECK(g.Columns == 1 && g.Rows == 1 && g.Size.X == 40.0f && g.Size.Y == 40.0f);
    CHECK(MakeGrid(2, 4, 40.0f, 4.0f, 1000.0f, 1000.0f).Size.X == 84.0f); // no wider than its squares
    // One column of 50 is taller than the screen: as many columns as it takes, if they fit.
    g = MakeGrid(50, 1, 40.0f, 4.0f, 1000.0f, 400.0f);
    CHECK(g.Columns == 6 && g.Rows == 9 && g.Size.Y <= 400.0f);
    CHECK(MakeGrid(50, 1, 40.0f, 4.0f, 90.0f, 400.0f).Columns == 2);

    g = MakeGrid(6, 4, 40.0f, 4.0f, 1000.0f, 1000.0f);
    const Rect r = SquareRect(g, 5);
    CHECK(r.Min.X == 44.0f && r.Min.Y == 44.0f && r.Max.X == 84.0f && r.Max.Y == 84.0f);
}

static void TestGaps()
{
    const Grid g = MakeGrid(6, 4, 40.0f, 4.0f, 1000.0f, 1000.0f);
    CHECK(GapAt(g, 6, {10.0f, 10.0f}) == 0 && GapAt(g, 6, {30.0f, 10.0f}) == 1);
    CHECK(GapAt(g, 6, {-50.0f, -50.0f}) == 0 && GapAt(g, 6, {42.0f, 10.0f}) == 1);
    CHECK(GapAt(g, 6, {500.0f, 10.0f}) == 4);                                  // right of a full row: its end
    CHECK(GapAt(g, 6, {10.0f, 50.0f}) == 4 && GapAt(g, 6, {500.0f, 50.0f}) == 6); // right of the last square
    CHECK(GapAt(g, 6, {10.0f, 200.0f}) == 6);                                  // below the last row
    CHECK(GapAt(MakeGrid(0, 4, 40.0f, 4.0f, 1000.0f, 1000.0f), 0, {30.0f, 30.0f}) == 0);
}

static bool At(Vec aPos, float aX, float aY) { return std::fabs(aPos.X - aX) < 0.01f && std::fabs(aPos.Y - aY) < 0.01f; }

static void TestBeside()
{
    const Vec screen{1000.0f, 800.0f}, win{200.0f, 100.0f};
    const Rect box{{100.0f, 50.0f}, {300.0f, 250.0f}};
    CHECK(At(BesidePos(box, 90.0f, win, {}, screen, 6.0f), 306.0f, 90.0f));
    CHECK(At(BesidePos({{790.0f, 50.0f}, {990.0f, 250.0f}}, 90.0f, win, {}, screen, 6.0f), 584.0f, 90.0f)); // no room: the left
    CHECK(At(BesidePos(box, 780.0f, win, {}, screen, 6.0f), 306.0f, 700.0f));                              // up from the bottom edge
    // Below the windows already open there.
    std::vector<Rect> open{{{306.0f, 90.0f}, {506.0f, 190.0f}}, {{306.0f, 196.0f}, {506.0f, 296.0f}}};
    CHECK(At(BesidePos(box, 90.0f, win, open, screen, 6.0f), 306.0f, 302.0f));
    // That column is full: the next one out.
    open.push_back({{306.0f, 302.0f}, {506.0f, 780.0f}});
    CHECK(At(BesidePos(box, 90.0f, win, open, screen, 6.0f), 512.0f, 90.0f));
    // Neither side has the room: the one with more, and always on the screen.
    Vec p = BesidePos({{300.0f, 0.0f}, {600.0f, 100.0f}}, 0.0f, {600.0f, 100.0f}, {}, screen, 6.0f);
    CHECK(At(p, 400.0f, 0.0f));
    p = BesidePos(box, 90.0f, {200.0f, 2000.0f}, {}, screen, 6.0f);
    CHECK(At(p, 306.0f, 0.0f));
    // Every column is taken: still on the screen.
    open = {{{0.0f, 0.0f}, {1000.0f, 800.0f}}};
    p = BesidePos(box, 90.0f, win, open, screen, 6.0f);
    CHECK(p.X >= 0.0f && p.Y >= 0.0f && p.X + win.X <= screen.X && p.Y + win.Y <= screen.Y);
}

// An open window keeps its place beside the box.
static void TestBesideKept()
{
    const Vec screen{1000.0f, 800.0f}, win{200.0f, 100.0f};
    const Rect box{{300.0f, 50.0f}, {500.0f, 250.0f}};
    const Beside right = KeepBeside(box, {506.0f, 90.0f}, win);
    CHECK(right.Placed && At(BesideNow(right, box, win, screen), 506.0f, 90.0f));
    CHECK(At(BesideNow(right, {{320.0f, 80.0f}, {520.0f, 280.0f}}, win, screen), 526.0f, 120.0f)); // moves with the box
    CHECK(At(BesideNow(right, {{300.0f, 50.0f}, {560.0f, 250.0f}}, win, screen), 566.0f, 90.0f));  // the box got wider
    CHECK(At(BesideNow(right, box, {200.0f, 750.0f}, screen), 506.0f, 50.0f));                     // it grew: still on the screen
    // On the left it's the near edge that stays, also when the window gets wider.
    const Beside left = KeepBeside(box, {94.0f, 90.0f}, win);
    CHECK(At(BesideNow(left, box, win, screen), 94.0f, 90.0f));
    CHECK(At(BesideNow(left, box, {250.0f, 100.0f}, screen), 44.0f, 90.0f));
    // Pushed over the box by the screen's edge: it needs a new place, once the box is let go of.
    const Rect edge{{790.0f, 50.0f}, {990.0f, 250.0f}};
    const Vec  pushed = BesideNow(right, edge, win, screen);
    CHECK(At(pushed, 800.0f, 90.0f));
    CHECK(NeedsNewPlace(right, edge, pushed, win));
    CHECK(!NeedsNewPlace(right, box, {506.0f, 90.0f}, win));
    // One that was put over the box, as there was no other room, stays there.
    CHECK(!NeedsNewPlace(KeepBeside(edge, pushed, win), edge, pushed, win));
}

// Boxes 1 to 3, the item 0xA in those of aIn.
static List ItemIn(const IdList& aIn)
{
    List l;
    for (uint64_t box : {1ull, 2ull, 3ull}) l.AddBox(box, "Box");
    for (uint64_t box : aIn) l.Add(box, 0xA, 99, 0);
    return l;
}

// An open schedule box takes a place only when it has no square: the square has one already.
static void TestWithoutSquare()
{
    List l = ItemIn({1});
    l.Add(2, 0xB, 99, 0);
    l.SetShown(2, false);
    l.Add(1, 0xC, 99, 0);
    l.Add(3, 0xC, 99, 0);
    CHECK(l.CountWithout({0xA, 0xB, 0xC}) == 0 && l.CountWithout({0xA, 0xB, 0xC, 0xD}) == 1 && l.CountWithout({}) == 0);
}

// The button box a schedule's box is beside.
static void TestHosts()
{
    List l = ItemIn({2, 3});
    CHECK(l.HostOf(0xA, 0) == 2 && l.HostOf(0xA, 3) == 3 && l.HostOf(0xA, 1) == 2 && l.HostOf(0xA, 9) == 2);
    CHECK(l.HostOf(0xB, 2) == 0 && l.HostOf(0, 0) == 0);
    l.SetShown(3, false);
    CHECK(l.HostOf(0xA, 3) == 2);
    l.SetShown(3, true);
    l.SetShown(2, false);
    CHECK(l.HostOf(0xA, 0) == 3);
    l.RemoveBox(3);
    CHECK(l.HostOf(0xA, 3) == 0 && l.HostOf(0xA, 0) == 0);
}

static void TestSquareBoxFollows()
{
    const TurnFacts waiting{false, false, 4}, due{true, false, 4}, comes{true, true, 4};
    const auto      follow = [](SquareBox& s, const List& l, const TurnFacts& t) { Follow(s, l, 0xA, t); };
    List            l      = ItemIn({2, 3});
    {
        // Seen for the first time (a restart, a box dragged in): only a turn that's there is out.
        SquareBox a, b;
        follow(a, l, waiting);
        follow(b, l, due);
        CHECK(a.Host == 2 && !a.Out && b.Host == 2 && b.Out);
    }
    SquareBox s;
    follow(s, l, waiting);
    follow(s, l, comes);
    CHECK(s.Out && s.Host == 2);
    for (int i = 0; i < 3; i++) follow(s, l, due); // seen; its message is being sent, and was refused
    CHECK(s.Out);
    follow(s, l, {false, false, 5}); // sent, or skipped
    CHECK(!s.Out && s.Host == 2);
    follow(s, l, {true, true, 5});
    follow(s, l, {true, true, 6}); // missed, and the next one is due in the same second
    CHECK(s.Out);

    // Tucked away by the player while it's due: it stays away until the next turn.
    CHECK(Click(s, 2, 6) == EBoxClick::Tucked);
    for (int i = 0; i < 3; i++) follow(s, l, {true, false, 6});
    CHECK(!s.Out);
    follow(s, l, {true, true, 7});
    CHECK(s.Out);

    // Its button box is hidden: beside the other one, still out. With none it's on the screen by itself.
    l.SetShown(2, false);
    follow(s, l, {true, false, 7});
    CHECK(s.Out && s.Host == 3);
    l.SetShown(2, true);
    follow(s, l, {true, false, 7});
    CHECK(s.Out && s.Host == 3); // it doesn't jump back
    l.RemoveBox(3);
    l.SetShown(2, false);
    follow(s, l, {true, false, 7});
    CHECK(s.Host == 0 && !s.Out);
    l.SetShown(2, true); // back on the screen, as for the first time
    follow(s, l, {false, false, 7});
    CHECK(s.Host == 2 && !s.Out);

    // Tucked away it belongs to the first one.
    List two = ItemIn({2, 3});
    SquareBox t;
    CHECK(Click(t, 3, 0) == EBoxClick::Out);
    follow(t, two, {false, false, 0});
    CHECK(t.Out && t.Host == 3);
    follow(t, two, {false, false, 1});
    CHECK(!t.Out && t.Host == 2);
}

static void TestSquareBoxClicks()
{
    const List l = ItemIn({2, 3});
    SquareBox  s;
    Follow(s, l, 0xA, {false, false, 1});
    CHECK(Click(s, 3, 1) == EBoxClick::Out && s.Out && s.Host == 3);
    CHECK(Click(s, 2, 1) == EBoxClick::PointOut && s.Out && s.Host == 3);
    CHECK(Click(s, 3, 1) == EBoxClick::Tucked && !s.Out);
    CHECK(Click(s, 2, 1) == EBoxClick::Out && s.Host == 2);
    Follow(s, l, 0xA, {false, false, 1}); // waiting: it stays open
    CHECK(s.Out);
    Follow(s, l, 0xA, {false, false, 2});
    CHECK(!s.Out);
}

static void TestScheduleLooks()
{
    const auto text = [](const ScheduleFacts& f, int aPx) {
        const ScheduleLook k = LookOf(f, aPx);
        return std::string(k.Greyed ? "grey " : "") + (k.Dimmed ? "dim " : "") + (k.BrightMark ? "mark " : "") + (k.Gold ? "gold " : "") +
               (k.Countdown ? "time " : "");
    };
    CHECK(text({false, false, false, false, false}, 40) == "grey ");
    CHECK(text({true, false, false, false, false}, 40) == "grey ");    // no schedule yet
    CHECK(text({true, true, false, false, false}, 40) == "dim mark "); // off
    CHECK(text({true, true, true, false, true}, 36) == "time " && text({true, true, true, false, true}, 35).empty());
    CHECK(text({true, true, true, true, false}, 56) == "gold ");
    CHECK(text({true, true, true, false, false}, 56).empty()); // on, before its time
    CHECK(text({true, false, true, false, true}, 56) == "time "); // it runs on, though it couldn't be opened now
}

static void TestDrops()
{
    const WindowAt dragged{0, true}, box{5, false}, other{0, false};
    CHECK(DropTarget({dragged, box}) == 5);
    CHECK(DropTarget({dragged, other, box}) == 0); // another window of ours is in front of it
    CHECK(DropTarget({dragged}) == 0 && DropTarget({}) == 0);
    CHECK(DropTarget({WindowAt{7, true}, box}) == 5);
}

static void TestDrags()
{
    DragFacts f;
    CHECK(DragGoesOn(f) == EDrag::GoesOn);
    f.ButtonDown = false;
    CHECK(DragGoesOn(f) == EDrag::LetGo);
    for (const bool down : {true, false})
    {
        CHECK(DragGoesOn({down, false, true, false}) == EDrag::Cancelled); // hidden, or a loading screen
        CHECK(DragGoesOn({down, true, false, false}) == EDrag::Cancelled); // the square is gone
        CHECK(DragGoesOn({down, true, true, true}) == EDrag::Cancelled);   // locked
        CHECK(DragGoesOn({down, true, true, false, false}) == EDrag::Cancelled); // another program in front: nowhere to let go
    }
}

void RunButtonBoxesTests()
{
    TestRoundTrip();
    TestWrongJson();
    TestWrongSquares();
    TestLabels();
    TestNames();
    TestLimits();
    TestAddAndMove();
    TestMoveToAnotherBox();
    TestLockedBox();
    TestSettings();
    TestDefaultLabels();
    TestChosenLabels();
    TestTextOnColours();
    TestSymbolColour();
    TestGrids();
    TestGaps();
    TestBeside();
    TestBesideKept();
    TestDrops();
    TestDrags();
    TestWithoutSquare();
    TestHosts();
    TestSquareBoxFollows();
    TestSquareBoxClicks();
    TestScheduleLooks();
}
