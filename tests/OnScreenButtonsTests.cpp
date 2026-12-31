// SPDX-License-Identifier: LGPL-3.0-only
// Tests for OnScreenButtons (the on-screen buttons: the saved list, placement, states, clicks,
// when the folder window closes, the label).

#include <cmath>
#include <limits>
#include <string>

#include <nlohmann/json.hpp>

#include "OnScreenButtons.h"
#include "TestCheck.h"

using namespace OnScreenButtons;
using nlohmann::json;

static bool Near(float a, float b) { return std::fabs(a - b) < 0.01f; }

static void TestListJson()
{
    List l;
    l.FromJson(json::parse(R"([
        {"id": "00000000000000a1", "x": 100, "y": 50, "screen_w": 1920, "screen_h": 1080, "locked": true, "shown": true},
        {"id": "00000000000000A2", "shown": false},
        {"id": "00000000000000a1"},
        {"id": "nothex0000000000"},
        {"id": "0000000000000000"},
        {"id": 5},
        "00000000000000a3",
        {"id": "00000000000000a4", "x": "left", "y": 1, "screen_w": 1, "screen_h": 1, "locked": "yes", "shown": 0},
        {"id": "00000000000000a5", "x": 1, "y": 1, "screen_w": 0, "screen_h": 1080}
    ])"));
    CHECK(l.Entries().size() == 4); // a1, a2, a4, a5: the repeat, bad ids and non-objects are skipped
    const Entry* a1 = l.Find(0xa1);
    CHECK(a1 && a1->Locked && a1->Shown && a1->Place.Valid && Near(a1->Place.X, 100.0f) && Near(a1->Place.ScreenH, 1080.0f));
    const Entry* a2 = l.Find(0xa2);
    CHECK(a2 && !a2->Shown && !a2->Locked && !a2->Place.Valid);
    const Entry* a4 = l.Find(0xa4);
    CHECK(a4 && !a4->Place.Valid && !a4->Locked && a4->Shown); // wrong types: the defaults
    const Entry* a5 = l.Find(0xa5);
    CHECK(a5 && !a5->Place.Valid); // a zero screen size is no place
    CHECK(l.CountShown() == 3 && l.IsShown(0xa1) && !l.IsShown(0xa2) && !l.IsShown(0x99));

    // Written back and read again: the same.
    List back;
    back.FromJson(l.ToJson());
    CHECK(back.Entries().size() == 4);
    const Entry* b1 = back.Find(0xa1);
    CHECK(b1 && b1->Locked && b1->Place.Valid && Near(b1->Place.Y, 50.0f));
    CHECK(back.ToJson()[0]["id"] == "00000000000000a1");
    CHECK(!back.ToJson()[1].contains("x")); // no place: none written

    // Not a list: empty.
    List none;
    none.FromJson(json::object());
    CHECK(none.Entries().empty());
    none.FromJson(json());
    CHECK(none.Entries().empty());
}

static void TestListLimit()
{
    json many = json::array();
    for (int i = 1; i <= static_cast<int>(kMaxButtons) + 5; i++)
    {
        char buf[17];
        std::snprintf(buf, sizeof(buf), "%016x", i);
        many.push_back(json{{"id", buf}});
    }
    List l;
    l.FromJson(many);
    CHECK(l.Entries().size() == kMaxButtons);
    // Full: a new one is refused, an existing one can still change.
    CHECK(l.SetShown(0xffff, true) == ESet::Full);
    CHECK(l.SetShown(1, false) == ESet::Changed);
    CHECK(l.SetShown(1, true) == ESet::Changed);
    CHECK(l.SetShown(0xffff, false) == ESet::Unchanged); // unticking one with no entry adds nothing
    // Only what's shown takes a place: with the list full, the oldest hidden entry makes room.
    CHECK(l.SetShown(7, false) == ESet::Changed && l.SetShown(5, false) == ESet::Changed);
    CHECK(l.SetShown(0xffff, true) == ESet::Changed && !l.Find(5) && l.Find(7) && l.Entries().size() == kMaxButtons);
    // One that comes back needs a place too.
    CHECK(l.SetShown(7, true, 1) == ESet::Full && !l.IsShown(7) && l.SetShown(7, true) == ESet::Changed);
}

static void TestListChanges()
{
    List l;
    const uint64_t g0 = l.Gen();
    CHECK(l.SetShown(7, true) == ESet::Changed);
    CHECK(l.Gen() != g0);
    CHECK(l.IsShown(7) && !l.Find(7)->Place.Valid && !l.Find(7)->Locked);
    CHECK(l.SetShown(7, true) == ESet::Unchanged);
    CHECK(l.SetShown(0, true) == ESet::Unchanged); // no id
    // Open boxes of scheduled macros take places too.
    CHECK(l.SetShown(9, true, kMaxButtons - 1) == ESet::Full && l.SetShown(9, true, kMaxButtons - 2) == ESet::Changed && l.Remove(9));
    CHECK(l.SetShown(7, false) == ESet::Changed && l.SetShown(7, true, kMaxButtons) == ESet::Full && !l.IsShown(7));
    CHECK(l.SetShown(7, true) == ESet::Changed);
    // Unticked keeps the entry and its place, for when it's ticked again.
    CHECK(l.SetPlace(7, QuickWindow::SpotFor({10.0f, 20.0f}, {800.0f, 600.0f})));
    CHECK(l.SetShown(7, false) == ESet::Changed);
    CHECK(l.Find(7) && l.Find(7)->Place.Valid && !l.IsShown(7));
    CHECK(l.SetShown(7, true) == ESet::Changed && Near(l.Find(7)->Place.X, 10.0f));
    // Lock.
    CHECK(l.SetLocked(7, true) && l.Find(7)->Locked);
    CHECK(!l.SetLocked(7, true));
    CHECK(!l.SetLocked(8, true)); // no such button
    // An invalid place is ignored.
    CHECK(!l.SetPlace(7, Spot{}));
    // Remove.
    CHECK(l.Remove(7) && !l.Find(7) && !l.Remove(7));
}

static void TestSettings()
{
    CHECK(ShownFromSettings(json::object()));
    CHECK(ShownFromSettings(json{{kShownSetting, true}}));
    CHECK(!ShownFromSettings(json{{kShownSetting, false}}));
    CHECK(ShownFromSettings(json{{kShownSetting, "no"}})); // not a boolean: the default
    CHECK(ShownFromSettings(json::array()));
    CHECK(Visible(true, true, true));
    CHECK(!Visible(false, true, true));
    CHECK(!Visible(true, false, true));
    CHECK(!Visible(true, true, false)); // a loading screen or cutscene
}

static void TestPlacement()
{
    const Vec screen{1920.0f, 1080.0f};
    const Vec size{160.0f, 30.0f};
    // Never moved: near the middle, each next one a step further.
    Vec a = DefaultPos(0, size, screen, 30.0f);
    Vec b = DefaultPos(1, size, screen, 30.0f);
    CHECK(Near(a.X, 768.0f) && Near(a.Y, 378.0f));
    CHECK(Near(b.X - a.X, 30.0f) && Near(b.Y - a.Y, 30.0f));
    CHECK(Near(DefaultPos(10, size, screen, 30.0f).X, a.X)); // after ten, from the start again
    // A tiny screen: still fully on it.
    Vec t = DefaultPos(9, size, {200.0f, 100.0f}, 30.0f);
    CHECK(t.X + size.X <= 200.01f && t.Y + size.Y <= 100.01f && t.X >= 0.0f && t.Y >= 0.0f);
    // Moved: its place, scaled to another screen and clamped.
    Entry e;
    e.Place = QuickWindow::SpotFor({1800.0f, 540.0f}, screen);
    Vec p = ButtonPos(e, 0, size, screen, 30.0f);
    CHECK(Near(p.X, 1760.0f) && Near(p.Y, 540.0f)); // pulled in from the right edge
    p = ButtonPos(e, 0, size, {3840.0f, 2160.0f}, 30.0f);
    CHECK(Near(p.X, 3600.0f) && Near(p.Y, 1080.0f));
    Entry none;
    p = ButtonPos(none, 0, size, screen, 30.0f);
    CHECK(Near(p.X, a.X) && Near(p.Y, a.Y));
}

static void TestFolderWindowPos()
{
    const Vec screen{1920.0f, 1080.0f};
    const Vec win{300.0f, 400.0f};
    // Room on the right: there, top level with the button.
    Vec p = FolderWindowPos({100.0f, 200.0f}, {260.0f, 230.0f}, win, screen, 4.0f);
    CHECK(Near(p.X, 264.0f) && Near(p.Y, 200.0f));
    // At the right edge: on the left.
    p = FolderWindowPos({1700.0f, 200.0f}, {1900.0f, 230.0f}, win, screen, 4.0f);
    CHECK(Near(p.X, 1396.0f) && Near(p.Y, 200.0f));
    // Near the bottom: pulled up so all of it shows.
    p = FolderWindowPos({100.0f, 1000.0f}, {260.0f, 1030.0f}, win, screen, 4.0f);
    CHECK(Near(p.X, 264.0f) && Near(p.Y, 680.0f));
    // Fits on neither side: the side with more room, then clamped onto the screen.
    p = FolderWindowPos({500.0f, 0.0f}, {700.0f, 30.0f}, {1500.0f, 400.0f}, screen, 4.0f);
    CHECK(Near(p.X, 420.0f) && Near(p.Y, 0.0f)); // right had more room: pulled left to fit
    p = FolderWindowPos({1300.0f, 0.0f}, {1500.0f, 30.0f}, {1500.0f, 400.0f}, screen, 4.0f);
    CHECK(Near(p.X, 0.0f)); // left had more room: clamped at the left edge
    CHECK(p.X + 1500.0f <= 1920.01f);
    CHECK(Near(FolderMaxHeight(1000.0f), 600.0f));
}

static void TestPressStarted()
{
    const Vec mn{100.0f, 100.0f}, mx{200.0f, 130.0f};
    CHECK(PressStartedIn({150.0f, 110.0f}, mn, mx));
    CHECK(PressStartedIn({100.0f, 100.0f}, mn, mx));
    CHECK(!PressStartedIn({200.0f, 110.0f}, mn, mx)); // the far edge is outside, as ImGui counts it
    CHECK(!PressStartedIn({500.0f, 500.0f}, mn, mx)); // a camera drag that began on the game
    const float far = -std::numeric_limits<float>::max(); // ImGui's "no press yet"
    CHECK(!PressStartedIn({far, far}, mn, mx));
}

static void TestStates()
{
    Facts f;
    CHECK(StateOf(f) == EState::Missing);
    f.InTrash = true;
    CHECK(StateOf(f) == EState::Trashed);
    f = {};
    f.Exists = true;
    CHECK(StateOf(f) == EState::Inactive);
    f.ActiveHere = true;
    CHECK(StateOf(f) == EState::Ready);
    f.Blocked = true;
    CHECK(StateOf(f) == EState::Blocked); // blocked wins over active
    f = {};
    f.Exists = f.IsFolder = true;
    CHECK(StateOf(f) == EState::Empty);
    f.HasActive = true;
    CHECK(StateOf(f) == EState::Ready);
    f.Blocked = true; // a folder is never blocked itself (its macros show it)
    CHECK(StateOf(f) == EState::Ready);

    CHECK(Acts(EState::Ready));
    for (EState s : {EState::Missing, EState::Trashed, EState::Blocked, EState::Inactive, EState::Empty}) CHECK(!Acts(s));
    CHECK(Greyed(EState::Missing) && Greyed(EState::Trashed) && Greyed(EState::Blocked));
    CHECK(!Greyed(EState::Inactive) && !Greyed(EState::Ready));
    CHECK(Dimmed(EState::Inactive) && Dimmed(EState::Empty) && !Dimmed(EState::Ready) && !Dimmed(EState::Blocked));
}

static void TestDecide()
{
    CloseFacts f;
    CHECK(Decide(f) == EClose::None);
    f.ClickedOutside = true;
    CHECK(Decide(f) == EClose::ClickOutside);
    f.GameFocused = false;
    CHECK(Decide(f) == EClose::FocusLost);
    f.MapChanged = true;
    CHECK(Decide(f) == EClose::MapChanged);
    f.InGameplay = false;
    CHECK(Decide(f) == EClose::NotGameplay);
    f.ButtonGone = true;
    CHECK(Decide(f) == EClose::ButtonGone);
    f.Sent = true;
    CHECK(Decide(f) == EClose::Sent);
    f.Toggled = true;
    CHECK(Decide(f) == EClose::Toggle);
}

static void TestFitLabel()
{
    const auto width = [](const std::string& s) { return static_cast<float>(s.size()) * 10.0f; }; // 10 px a byte
    CHECK(FitLabel("Short", 100.0f, width) == "Short");
    CHECK(FitLabel("Exactly ten", 110.0f, width) == "Exactly ten");
    CHECK(FitLabel("A much longer name", 100.0f, width) == "A much...");
    CHECK(FitLabel("Anything", 20.0f, width) == "..."); // not even one letter fits
    CHECK(FitLabel("", 0.0f, width).empty());
    // Never inside a UTF-8 character: "ééééé" is 10 bytes.
    const std::string e5 = "\xC3\xA9\xC3\xA9\xC3\xA9\xC3\xA9\xC3\xA9";
    const std::string cut = FitLabel(e5, 80.0f, width); // 8 bytes: 2 é (4 bytes) + "..." would be 70
    CHECK(cut == "\xC3\xA9\xC3\xA9...");
    const std::string cut2 = FitLabel(e5, 60.0f, width); // 6 bytes: 1 é + "..." = 50; 1.5 é not allowed
    CHECK(cut2 == "\xC3\xA9...");
}

static void TestChainLayout()
{
    ChainWidths w;
    w.Title     = 100.0f;
    w.Step      = 150.0f;
    w.Prev      = 40.0f;
    w.Next      = 40.0f;
    w.StartOver = 60.0f;
    w.Spacing   = 5.0f;
    ChainRows r = ChainLayout(w);
    CHECK(r.Width == 150.0f);     // the longest step
    CHECK(r.NextX == 110.0f);     // Next at the right edge
    CHECK(r.StartOverX == 45.0f); // centred: (150 - 60) / 2
    // The bottom row is the widest: Start over's room is kept, so the width is the same on the last step.
    w.Step = 50.0f;
    r = ChainLayout(w);
    CHECK(r.Width == 150.0f); // 40 + 5 + 60 + 5 + 40
    CHECK(r.NextX == 110.0f);
    CHECK(r.StartOverX == 45.0f);
    // The title row is the widest.
    w.Title = 300.0f;
    CHECK(ChainLayout(w).Width == 300.0f);
    // No Start over (a chain of one macro): Prev and Next only.
    w = ChainWidths();
    w.Prev    = 40.0f;
    w.Next    = 50.0f;
    w.Spacing = 5.0f;
    r = ChainLayout(w);
    CHECK(r.Width == 95.0f);
    CHECK(r.NextX == 45.0f);
    // Centring would put Start over on a wide Prev: it goes just after it instead.
    w = ChainWidths();
    w.Prev      = 100.0f;
    w.Next      = 20.0f;
    w.StartOver = 30.0f;
    w.Spacing   = 4.0f;
    r = ChainLayout(w);
    CHECK(r.Width == 158.0f);
    CHECK(r.StartOverX == 104.0f);
    CHECK(r.StartOverX + 30.0f + 4.0f <= r.NextX);
    // ...and on a wide Next: just before it.
    w.Prev = 20.0f;
    w.Next = 100.0f;
    r = ChainLayout(w);
    CHECK(r.StartOverX == 24.0f);
    CHECK(r.StartOverX + 30.0f + 4.0f == r.NextX);
    // Negative widths count as 0.
    w = ChainWidths();
    w.Title   = -5.0f;
    w.Step    = -1.0f;
    w.Spacing = -3.0f;
    r = ChainLayout(w);
    CHECK(r.Width == 0.0f);
    CHECK(r.NextX == 0.0f);
}

void RunOnScreenButtonsTests()
{
    TestListJson();
    TestListLimit();
    TestListChanges();
    TestSettings();
    TestPlacement();
    TestFolderWindowPos();
    TestPressStarted();
    TestStates();
    TestDecide();
    TestFitLabel();
    TestChainLayout();
}
