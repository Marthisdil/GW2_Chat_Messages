// SPDX-License-Identifier: LGPL-3.0-only
// Custom colours (src/CustomColour.*): keys, typed codes, contrast, the open picker's draft and the
// recent colours.

#include "CustomColour.h"

#include <cmath>
#include <string>
#include <vector>

#include <nlohmann/json.hpp>

#include "FolderColours.h"
#include "MacroTree.h"
#include "TestCheck.h"

using nlohmann::json;
using namespace CustomColour;

static Rgb Make(int aR, int aG, int aB)
{
    return {static_cast<uint8_t>(aR), static_cast<uint8_t>(aG), static_cast<uint8_t>(aB)};
}

static bool Near(float aValue, float aWanted) { return std::fabs(aValue - aWanted) < 0.001f; }

// What the three HSV boxes show.
static std::string Shown(const Draft& aDraft)
{
    const Hsv& c = aDraft.NowHsv();
    return std::to_string(std::lround(c.H * 360.0f)) + " " + std::to_string(std::lround(c.S * 100.0f)) + " " +
           std::to_string(std::lround(c.V * 100.0f));
}

static void TestKeys()
{
    CHECK(KeyOf({0x3F, 0xA9, 0xF5}) == "rgb-3fa9f5" && KeyOf({0, 0, 0}) == "rgb-000000");
    Rgb c{1, 2, 3};
    for (const std::string& bad : {std::string(""), std::string("blue"), std::string("rgb-"), std::string("rgb-3fa9f"), std::string("rgb-3fa9f5a"),
                                   std::string("rgb-3FA9F5"), std::string("RGB-3fa9f5"), std::string("rgb-3fa9fg"), std::string("rgb- 3fa9f"),
                                   std::string("rgb-3fa9f5\0", 11)})
        CHECK(!FromKey(bad, c) && c == Rgb{1, 2, 3});
    CHECK(FromKey("rgb-3fa9f5", c) && c == Rgb{0x3F, 0xA9, 0xF5});
    CHECK(MacroTree::ValidColourKey(KeyOf(c))); // older versions keep it
    for (size_t i = 0; i < FolderColours::Count(); i++) CHECK(std::string(FolderColours::Palette()[i].Key).rfind("rgb-", 0) != 0);
}

static void TestHex()
{
    Rgb c;
    for (const char* good : {"#3FA9F5", "3FA9F5", "#3fa9f5", "  3fA9f5 "})
    {
        c = {};
        CHECK(FromHex(good, false, c) && c == Rgb{0x3F, 0xA9, 0xF5});
    }
    CHECK(!FromHex("#3AF", false, c) && FromHex("#3AF", true, c) && c == Rgb{0x33, 0xAA, 0xFF});
    c = {1, 2, 3};
    for (const char* bad : {"", "#", "##3FA9F5", "#3FA9F", "#3FA9F5FF", "#GGGGGG", "3FA 9F5", "0x3FA9F5", "-3FA9F", "blue"})
        CHECK(!FromHex(bad, true, c) && c == Rgb{1, 2, 3});
    CHECK(HexOf({0x3F, 0xA9, 0xF5}) == "#3FA9F5");
}

static void TestHsv()
{
    for (int r = 0; r <= 255; r += 5)
        for (int g = 0; g <= 255; g += 5)
            for (int b = 0; b <= 255; b += 5)
            {
                const Rgb c = Make(r, g, b);
                CHECK(ToRgb(ToHsv(c)) == c);
            }
    for (int v = 0; v <= 255; v++) CHECK(ToRgb(ToHsv(Make(v, v, v))) == Make(v, v, v));
    CHECK(FromUnit(0.48f, 0.68f, 0.99f) == Rgb{122, 173, 252} && FromUnit(-1.0f, 2.0f, NAN) == Rgb{0, 255, 0});
    CHECK(ToRgb({1.0f, 1.0f, 1.0f}) == Rgb{255, 0, 0});            // 360 degrees is 0
    CHECK(ToRgb({-5.0f, 9.0f, NAN}) == ToRgb({0.0f, 1.0f, 0.0f})); // never undefined
}

static void TestContrast()
{
    CHECK(Near(Contrast(Luminance(0, 0, 0), Luminance(1, 1, 1)), 21.0f) && Near(Contrast(0.5f, 0.5f), 1.0f));
    CHECK(Contrast(0.1f, 0.7f) == Contrast(0.7f, 0.1f));
    const float dark = Luminance(0.06f, 0.06f, 0.06f);
    for (size_t i = 0; i < FolderColours::Count(); i++)
    {
        const FolderColours::Entry& e = FolderColours::Palette()[i];
        CHECK(Contrast(Luminance(e.R, e.G, e.B), dark) >= kReadable);
    }
    CHECK(Contrast(Luminance(0, 0, 1), dark) < kReadable && Contrast(Luminance(0, 0, 0), dark) < kReadable);
}

static void TestDraft()
{
    Draft d;
    d.Start("blue", {122, 173, 252});
    CHECK(d.Key() == "blue" && !d.Changed());
    d.SetRgb(d.Now());
    CHECK(!d.Changed());
    d.SetHsv(d.NowHsv());
    CHECK(!d.Changed());
    d.SetRgb({0x3F, 0xA9, 0xF5});
    CHECK(d.Key() == "rgb-3fa9f5" && d.Changed() && d.Now() == Rgb{0x3F, 0xA9, 0xF5});
    CHECK(Shown(d) == "205 74 96"); // the three HSV boxes, rounded
    const Hsv was = d.NowHsv();
    d.SetHsvPart(0, 120);
    CHECK(d.NowHsv().S == was.S && d.NowHsv().V == was.V);
    d.UseBefore();
    CHECK(d.Key() == "blue" && !d.Changed() && d.Now() == d.Before());

    // Esc or Ctrl+Z in a code box puts the first bytes back: nothing to save, so Default, Automatic or Blue stays.
    for (const char* key : {"", "blue", "rgb-0000ff"})
    {
        d.Start(key, {0, 0, 255});
        d.SetRgb({1, 2, 3});
        CHECK(d.Key() == "rgb-010203" && d.Changed());
        d.SetRgb({0, 0, 255});
        CHECK(d.Key() == key && !d.Changed());
    }

    d.Start("", {0, 0, 255});
    d.SetHsvPart(1, 0); // white: the hue is still blue
    CHECK(d.Now() == Rgb{255, 255, 255});
    d.SetHsvPart(1, 100);
    CHECK(d.Now() == Rgb{0, 0, 255});
    d.SetRgb({128, 128, 128}); // typed grey, then saturation again
    d.SetHsvPart(0, 120);
    CHECK(d.Key() == "rgb-808080"); // the hue alone
    d.SetHsvPart(0, 240);
    d.SetHsvPart(1, 100);
    CHECK(d.Now() == Rgb{0, 0, 128});
    d.SetRgb({0, 0, 0});
    d.SetHsvPart(2, 100);
    CHECK(d.Now() == Rgb{0, 0, 255});
    d.SetRgbPart(0, 999);
    d.SetRgbPart(1, -4);
    CHECK(d.Now() == Rgb{255, 0, 255});
    d.SetHsvPart(0, 9999);
    CHECK(Shown(d).rfind("360 ", 0) == 0);
}

static void TestRecent()
{
    Recent r;
    for (int i = 0; i < 10; i++) r.Picked(KeyOf(Make(i, 0, 0)));
    CHECK(r.Keys().size() == kMaxRecent && r.Keys().front() == "rgb-090000");
    r.Picked("rgb-050000");
    CHECK(r.Keys().size() == kMaxRecent && r.Keys().front() == "rgb-050000");
    r.Picked("blue");
    CHECK(r.Keys().front() == "rgb-050000");
    Recent s;
    s.FromJson(r.ToJson());
    CHECK(s.Keys() == r.Keys());
    for (const char* bad : {"null", "{}", "5", "\"rgb-000000\""})
    {
        s.FromJson(json::parse(bad));
        CHECK(s.Keys().empty());
    }
    s.FromJson(json::parse(R"([5, "blue", "rgb-00000g", "rgb-000001", [], "rgb-000001", "RGB-000002", "rgb-000003"])"));
    CHECK(s.Keys() == std::vector<std::string>({"rgb-000001", "rgb-000003"}));
}

void RunCustomColourTests()
{
    TestKeys();
    TestHex();
    TestHsv();
    TestContrast();
    TestDraft();
    TestRecent();
}
