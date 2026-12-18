// SPDX-License-Identifier: LGPL-3.0-only
// Tests for QuickWindow (the hotkey quick menu's window: placement, idle timer, closing, settings).

#include <cmath>
#include <limits>

#include <nlohmann/json.hpp>

#include "QuickWindow.h"
#include "TestCheck.h"

using namespace QuickWindow;
using nlohmann::json;

static bool Near(float a, float b) { return std::fabs(a - b) < 0.01f; }

static void TestClamp()
{
    const Vec screen{1920.0f, 1080.0f};
    const Vec size{300.0f, 400.0f};
    // Fits: unchanged.
    Vec p = AtPointer({100.0f, 200.0f}, size, screen);
    CHECK(Near(p.X, 100.0f) && Near(p.Y, 200.0f));
    // Near the right and bottom edges: pulled left and up so all of it shows.
    p = AtPointer({1800.0f, 1000.0f}, size, screen);
    CHECK(Near(p.X, 1620.0f) && Near(p.Y, 680.0f));
    // Exactly at the corner.
    p = AtPointer({1920.0f, 1080.0f}, size, screen);
    CHECK(Near(p.X + size.X, 1920.0f) && Near(p.Y + size.Y, 1080.0f));
    // Off the left or top (a drag): pulled back in.
    p = Clamp({-50.0f, -20.0f}, size, screen);
    CHECK(Near(p.X, 0.0f) && Near(p.Y, 0.0f));
    // Bigger than the screen: the top-left stays on it.
    p = Clamp({500.0f, 500.0f}, {2500.0f, 1500.0f}, screen);
    CHECK(Near(p.X, 0.0f) && Near(p.Y, 0.0f));
    // Not a number: treated as 0.
    p = Clamp({std::numeric_limits<float>::quiet_NaN(), 10.0f}, size, screen);
    CHECK(Near(p.X, 0.0f) && Near(p.Y, 10.0f));
}

static void TestSpot()
{
    const Vec size{300.0f, 400.0f};
    const Spot s = SpotFor({960.0f, 300.0f}, {1920.0f, 1080.0f});
    CHECK(s.Valid && Near(s.ScreenW, 1920.0f) && Near(s.ScreenH, 1080.0f));
    // The same screen: the same place.
    Vec p = AtSpot(s, size, {1920.0f, 1080.0f}, {0.0f, 0.0f});
    CHECK(Near(p.X, 960.0f) && Near(p.Y, 300.0f));
    // A bigger screen: the same relative place.
    p = AtSpot(s, size, {3840.0f, 2160.0f}, {0.0f, 0.0f});
    CHECK(Near(p.X, 1920.0f) && Near(p.Y, 600.0f));
    // A smaller screen: scaled, and kept fully on it.
    p = AtSpot(SpotFor({1700.0f, 900.0f}, {1920.0f, 1080.0f}), size, {1280.0f, 720.0f}, {0.0f, 0.0f});
    CHECK(Near(p.X, 980.0f) && Near(p.Y, 320.0f));
    // No spot: the fallback, clamped.
    p = AtSpot(Spot{}, size, {1920.0f, 1080.0f}, {1900.0f, 50.0f});
    CHECK(Near(p.X, 1620.0f) && Near(p.Y, 50.0f));
    // A zero screen gives no spot.
    CHECK(!SpotFor({1.0f, 1.0f}, {0.0f, 1080.0f}).Valid);
}

static void TestHeights()
{
    CHECK(Near(MaxHeight(1000.0f), 600.0f));
    CHECK(Near(MaxHeight(-5.0f), 0.0f));
    CHECK(Near(MaxListHeight(1000.0f, 150.0f, 40.0f), 450.0f));
    CHECK(Near(MaxListHeight(200.0f, 150.0f, 40.0f), 40.0f)); // a tiny screen: at least the minimum
}

static void TestIdle()
{
    CHECK(!IdleOver(1000.0, 0.0, 0)); // 0 = never
    CHECK(!IdleOver(14.9, 10.0, 5));
    CHECK(IdleOver(15.0, 10.0, 5));
    CHECK(IdleOver(200.0, 10.0, 120));
    CHECK(ClampIdle(-3) == 0 && ClampIdle(500) == kMaxIdleSec && ClampIdle(30) == 30);
}

static void TestDecide()
{
    Facts f;
    CHECK(Decide(f) == EClose::None);
    // Keep-open on: a click outside doesn't close it; everything else does.
    f.ClickedOutside = true;
    CHECK(Decide(f) == EClose::None);
    f.KeepOpen = false;
    CHECK(Decide(f) == EClose::ClickOutside);
    f = Facts{};
    f.Escape = true;
    CHECK(Decide(f) == EClose::None); // no focus (a click in it first): Escape is the game's
    f.HasFocus = true;
    CHECK(Decide(f) == EClose::Escape);
    f.KeepOpen = false;
    CHECK(Decide(f) == EClose::Escape);
    f = Facts{};
    f.HasFocus = true; // focus alone closes nothing
    CHECK(Decide(f) == EClose::None);
    // AM4 (05e35d1): keep-open off, a click on the game world (seen only by the hook) closes it.
    f.KeepOpen       = false;
    f.ClickedOutside = true;
    CHECK(Decide(f) == EClose::ClickOutside);
    f = Facts{};
    f.Sent = true;
    CHECK(Decide(f) == EClose::Sent);
    f.KeepOpen = false;
    CHECK(Decide(f) == EClose::Sent);
    f = Facts{};
    f.IdleOver = true;
    CHECK(Decide(f) == EClose::Idle);
    f = Facts{};
    f.GameFocused = false;
    CHECK(Decide(f) == EClose::FocusLost);
    f = Facts{};
    f.MapChanged = true;
    CHECK(Decide(f) == EClose::MapChanged);
    // The key wins over everything.
    f.Toggled = true;
    f.Sent    = true;
    CHECK(Decide(f) == EClose::Toggle);
}

static void TestFocus()
{
    // It opens without focus; a click in it gives it focus.
    bool focus = FocusAfter(false, false, false);
    CHECK(!focus);
    focus = FocusAfter(focus, true, false);
    CHECK(focus);
    // Nothing clicked: kept.
    CHECK(FocusAfter(focus, false, false));
    // A click on the game world (or the library) takes it away; Escape then goes to the game.
    focus = FocusAfter(focus, false, true);
    CHECK(!focus);
    Facts f;
    f.Escape   = true;
    f.HasFocus = focus;
    CHECK(Decide(f) == EClose::None);
    // Clicked back in: Escape closes it.
    f.HasFocus = FocusAfter(focus, true, false);
    CHECK(Decide(f) == EClose::Escape);
    // Both in one frame (two clicks): the one in it wins.
    CHECK(FocusAfter(false, true, true));
}

static void TestSettings()
{
    // Missing: keep-open on, idle 0, lock off, no spot.
    const json empty = json::object();
    CHECK(KeepOpenFromSettings(empty));
    CHECK(IdleFromSettings(empty) == 0);
    CHECK(!LockFromSettings(empty));
    CHECK(!SpotFromSettings(empty).Valid);
    CHECK(KeepOpenFromSettings(json::array()));

    json s;
    s[kKeepOpenSetting] = false;
    s[kIdleSetting]     = 30;
    s[kLockSetting]     = true;
    s[kPosSetting]      = SpotToJson(SpotFor({12.5f, 40.0f}, {2560.0f, 1440.0f}));
    CHECK(!KeepOpenFromSettings(s));
    CHECK(IdleFromSettings(s) == 30);
    CHECK(LockFromSettings(s));
    const Spot back = SpotFromSettings(s);
    CHECK(back.Valid && Near(back.X, 12.5f) && Near(back.Y, 40.0f) && Near(back.ScreenW, 2560.0f) && Near(back.ScreenH, 1440.0f));

    // Wrong types: the defaults.
    s[kKeepOpenSetting] = "no";
    s[kIdleSetting]     = 2.5;
    s[kLockSetting]     = 1;
    CHECK(KeepOpenFromSettings(s));
    CHECK(IdleFromSettings(s) == 0);
    CHECK(!LockFromSettings(s));
    // Out of range: clamped.
    s[kIdleSetting] = 9999;
    CHECK(IdleFromSettings(s) == kMaxIdleSec);
    s[kIdleSetting] = -4;
    CHECK(IdleFromSettings(s) == 0);

    // A broken spot is ignored.
    s[kPosSetting] = json{{"x", 1}, {"y", 2}, {"screen_w", 0}, {"screen_h", 1080}};
    CHECK(!SpotFromSettings(s).Valid);
    s[kPosSetting] = json{{"x", "1"}, {"y", 2}, {"screen_w", 1920}, {"screen_h", 1080}};
    CHECK(!SpotFromSettings(s).Valid);
    s[kPosSetting] = json{{"x", 1}, {"y", 2}, {"screen_w", 1920}};
    CHECK(!SpotFromSettings(s).Valid);
    s[kPosSetting] = json{{"x", 1e30}, {"y", 2}, {"screen_w", 1920}, {"screen_h", 1080}};
    CHECK(!SpotFromSettings(s).Valid);
    s[kPosSetting] = json::array({1, 2, 3, 4});
    CHECK(!SpotFromSettings(s).Valid);
    // Extra fields are fine (a newer version).
    s[kPosSetting] = json{{"x", -10}, {"y", 2}, {"screen_w", 1920}, {"screen_h", 1080}, {"monitor", 2}};
    CHECK(SpotFromSettings(s).Valid);
}

void RunQuickWindowTests()
{
    TestClamp();
    TestSpot();
    TestHeights();
    TestIdle();
    TestDecide();
    TestFocus();
    TestSettings();
}
