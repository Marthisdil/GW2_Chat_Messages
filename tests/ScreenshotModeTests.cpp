// SPDX-License-Identifier: LGPL-3.0-only
// Tests for ScreenshotMode (the screenshot mode, local builds only). They also read the real
// docs/screenshots.md: a covered group whose heading changes, or a new group nobody decided
// about, fails here.

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <functional>
#include <iterator>
#include <set>
#include <string>

#include <nlohmann/json.hpp>

#include "Backups.h"
#include "ChainSteps.h"
#include "ChatLine.h"
#include "Checklist.h"
#include "Examples.h"
#include "LinkSync.h"
#include "OnScreenButtons.h"
#include "QuickLists.h"
#include "QuickWindow.h"
#include "ScheduleBoxes.h"
#include "ScreenshotMode.h"
#include "TestCheck.h"
#include "Welcome.h"

using namespace ScreenshotMode;
using MacroTree::Node;
using MacroTree::Tree;
using nlohmann::json;
namespace fs = std::filesystem;

namespace
{
    constexpr std::time_t kNow = 1798000000; // December 2026

    std::string ReadFile(const std::string& aPath)
    {
        std::ifstream in(aPath, std::ios::binary);
        return std::string(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>());
    }

    void Walk(const Node& aNode, const std::function<void(const Node&)>& aFn)
    {
        aFn(aNode);
        for (const auto& c : aNode.Children) Walk(*c, aFn);
    }

    Demo BuildFor(const char* aTitle)
    {
        const GroupSetup* g = FindGroup(aTitle);
        CHECK(g != nullptr);
        return Build(*g, 1920.0f, 1080.0f, kNow);
    }

    const Node* Named(const Tree& aTree, const char* aName)
    {
        const Node* found = nullptr;
        const auto look = [&](const Node& n) { if (!found && n.Name == aName) found = &n; };
        Walk(aTree.Root(), look);
        Walk(aTree.Chains(), look);
        Walk(aTree.Scheduled(), look);
        Walk(aTree.ScheduleChains(), look);
        return found;
    }
}

static void TestSwitchFile()
{
    Switch s;
    s.Mode = EMode::On;
    Place lib;
    lib.Window = kLibraryWindow;
    lib.Known  = true;
    lib.X = -8; lib.Y = 31; lib.W = 820; lib.H = 500;
    Place settings;
    settings.Window = kSettingsWindow;
    s.Places = {lib, settings};
    for (const EMode m : {EMode::On, EMode::Running, EMode::Back})
    {
        s.Mode = m;
        const Switch r = ParseSwitch(SwitchText(s));
        CHECK(r.Mode == m);
        CHECK(r.Places.size() == 2);
        CHECK(r.Places[0].Window == kLibraryWindow && r.Places[0].Known);
        CHECK(r.Places[0].X == -8 && r.Places[0].Y == 31 && r.Places[0].W == 820 && r.Places[0].H == 500);
        CHECK(r.Places[1].Window == kSettingsWindow && !r.Places[1].Known);
    }
    s.Mode = EMode::Off;
    CHECK(ParseSwitch(SwitchText(s)).Mode == EMode::Off);

    // Anything else is the player's own library.
    for (const char* bad : {"", "{", "[]", "null", "{}", "{\"mode\": \"on\"}", "{\"format\": 2, \"mode\": \"on\"}",
                            "{\"format\": \"1\", \"mode\": \"on\"}", "{\"format\": 1}", "{\"format\": 1, \"mode\": true}",
                            "{\"format\": 1, \"mode\": \"ON\"}", "{\"format\": 1, \"mode\": \"on\""})
        CHECK(ParseSwitch(bad).Mode == EMode::Off);
    CHECK(ParseSwitch("{\"format\": 1, \"mode\": \"on\"}" + std::string(kMaxSwitchFile, ' ')).Mode == EMode::Off);

    // Damaged places: unknown windows are left out, a place that isn't whole counts as none.
    const Switch d = ParseSwitch(R"({"format": 1, "mode": "back", "windows": [
        {"name": "Nexus", "x": 1, "y": 1, "w": 5, "h": 5}, 7, {"x": 1},
        {"name": "Chat Messages", "x": 1, "y": 2, "w": 0, "h": 5},
        {"name": "###chatmsg_export", "x": 99999999999, "y": 2, "w": 5, "h": 5},
        {"name": "###chatmsg_import", "x": 18446744073709551615, "y": 2, "w": 5, "h": 5},
        {"name": "###chatmsg_settings", "x": 1.5, "y": 2, "w": 5, "h": 5}]})");
    CHECK(d.Mode == EMode::Back);
    CHECK(d.Places.size() == 4);
    for (const Place& p : d.Places) CHECK(!p.Known);
}

static void TestDecide()
{
    // The demo folder only when asked for and usable.
    CHECK(Decide(EMode::On, true).UseDemo);
    CHECK(Decide(EMode::On, true).Next == EMode::Running);
    for (const bool usable : {false, true})
        for (const EMode m : {EMode::Off, EMode::Running, EMode::Back}) CHECK(!Decide(m, usable).UseDemo);
    CHECK(!Decide(EMode::On, false).UseDemo);

    // Missing or broken demo, or a crash: the player's own library, and their windows put back.
    CHECK(Decide(EMode::On, false).Next == EMode::Back && Decide(EMode::On, false).Note == ENote::NoDemo);
    CHECK(Decide(EMode::Running, true).Next == EMode::Back && Decide(EMode::Running, true).Note == ENote::NotEnded);
    CHECK(Decide(EMode::Back, true).Next == EMode::Back && Decide(EMode::Back, true).Note == ENote::None);
    CHECK(Decide(EMode::Off, true).Next == EMode::Off);

    // A clean reload keeps the demo until Back is asked for.
    CHECK(AfterUnload(EMode::Running) == EMode::On);
    CHECK(AfterUnload(EMode::Back) == EMode::Back);
    CHECK(AfterUnload(EMode::Off) == EMode::Off);
}

static void TestDemoUsable()
{
    const std::string library = Tree().ToJson().dump();
    CHECK(DemoUsable(library, "{}"));
    CHECK(!DemoUsable("", "{}"));
    CHECK(!DemoUsable(library, ""));
    CHECK(!DemoUsable("{\"root\": ", "{}"));
    CHECK(!DemoUsable("[]", "{}"));
    CHECK(!DemoUsable(library, "[]"));
    json newer = Tree().ToJson();
    newer["format"] = MacroTree::kFormatVersion + 1;
    CHECK(!DemoUsable(newer.dump(), "{}"));
}

// A demo run can never write the player's two files, however the path is written.
static void TestMayWrite()
{
    const fs::path home = L"C:\\Games\\Guild Wars 2\\addons\\GW2_Chat_Messages";
    for (const wchar_t* name : {L"macros.json", L"settings.json", L"MACROS.JSON", L"macros.json.bak", L"macros.json.tmp",
                                L"macros.json.v1.bak", L"settings.json.bak", L"settings.json.tmp", L"maps.json",
                                L"backups\\macros_backup_2026-12-23_10-00-00_UTC.json", L"exports\\a.json", L"links\\a.txt",
                                L"perf\\a.csv", L"demo\\..\\macros.json", L"demo\\..\\settings.json", L".\\macros.json",
                                L"demo\\x\\..\\..\\macros.json", L"demo2\\macros.json", L"demo.\\macros.json", L"demo",
                                L"checklist.json\\x", L""})
        CHECK(!MayWrite(home, home / name));
    CHECK(!MayWrite(home, L"c:\\games\\GUILD WARS 2\\addons\\gw2_chat_messages\\macros.json"));
    CHECK(!MayWrite(home, L"C:/Games/Guild Wars 2/addons/GW2_Chat_Messages/settings.json"));
    CHECK(!MayWrite(home, L"macros.json")); // relative: no telling where
    CHECK(!MayWrite(home, fs::path()));
    CHECK(!MayWrite(fs::path(), home / "demo" / "macros.json"));

    for (const wchar_t* name : {L"demo\\macros.json", L"demo\\settings.json", L"DEMO\\links\\a.txt", L"demo\\backups\\b.json",
                                L"checklist.json", L"checklist_report.txt", L"screenshot_mode.json"})
        CHECK(MayWrite(home, home / name));
    CHECK(MayWrite(home, L"D:\\texts\\macro.txt")); // a file linked by hand
    CHECK(std::string(kSwitchFile) == "screenshot_mode.json");
    CHECK(std::string(Checklist::kResultsFile) == "checklist.json" && std::string(Checklist::kReportFile) == "checklist_report.txt");
}

static void TestFit()
{
    const Box b = Fit({40, 60, 960, 700}, 1.0f, 1920, 1080);
    CHECK(b.X == 40 && b.Y == 60 && b.W == 960 && b.H == 700);
    for (const float scale : {0.5f, 1.0f, 2.5f, 0.0f})
        for (const GroupSetup& g : Groups())
            for (const WindowSetup& w : g.Windows)
            {
                const Box f = Fit(w.At, scale, 1280, 720);
                CHECK(f.X >= 0 && f.Y >= 0 && f.W > 0 && f.H > 0 && f.X + f.W <= 1280.5f && f.Y + f.H <= 720.5f);
            }
}

// Every group in the real list has a set-up, or is one the owner takes by hand; and every set-up
// has its group. All the headings, so a group whose pictures are all taken counts too.
static void TestRealGroups()
{
    const std::string md = ReadFile("docs/screenshots.md");
    std::set<std::string> titles;
    const size_t from = md.find("## The list"), to = md.find("## Retakes");
    CHECK(from != std::string::npos && to != std::string::npos && from < to);
    for (size_t at = md.find("\n### ", from); at != std::string::npos && at < to; at = md.find("\n### ", at + 1))
    {
        std::string t = md.substr(at + 5, md.find('\n', at + 5) - at - 5);
        while (!t.empty() && (t.back() == '\r' || t.back() == ' ')) t.pop_back();
        titles.insert(t);
        CHECK((FindGroup(t) != nullptr) != ByHandGroup(t));
    }
    CHECK(titles.size() == Groups().size() + 2);
    for (const GroupSetup& g : Groups()) CHECK(titles.count(g.Title) == 1);

    // And as the window has them.
    std::vector<Checklist::ShotGroup> groups;
    CHECK(Checklist::TakeShots(md, groups) == Checklist::EFile::Ok);
    for (const Checklist::ShotGroup& g : groups) CHECK(FindGroup(g.Title) || ByHandGroup(g.Title));
    CHECK(FindGroup("2. Something else") == nullptr);
    CHECK(FindGroup("") == nullptr);

    // The names the list uses are in the demo library.
    const Demo d = BuildFor("2. The library window");
    for (const char* name : {"Raids", "Wing 3", "WvW", "Guild", "Roaming", "LA", "Meta trains", "Meta formups", "Instructions",
                             "Two channels", "Example: Battle in Tarir", "Guild evenings", "Guild rally", "Squad advert"})
    {
        CHECK(md.find(name) != std::string::npos);
        CHECK(Named(d.Library, name) != nullptr);
    }
}

// Every group's library loads as it was built, and holds nothing that could go wrong when sent.
static void TestLibraries()
{
    for (const GroupSetup& g : Groups())
    {
        const Demo d = Build(g, 1920.0f, 1080.0f, kNow);
        const json j = d.Library.ToJson();
        std::vector<std::string> warnings;
        Tree again;
        CHECK(again.FromJson(j, &warnings) && warnings.empty());
        CHECK(again.ToJson() == j);
        CHECK(DemoUsable(j.dump(), d.Settings.dump()));
        CHECK(d.Selected != 0 && d.Library.Find(d.Selected) != nullptr);
        size_t folders = 0, macros = 0;
        Tree::CountDescendants(d.Library.Root(), &folders, &macros);
        CHECK(macros < 60);
        Walk(d.Library.Root(), [&](const Node& n) {
            for (const MacroTree::Line& l : n.Lines)
                if (l.Channel == MacroTree::EChannel::Whisper && l.WhisperTo != "Friend Name") // the Examples' own
                    CHECK(std::any_of(l.WhisperTo.begin(), l.WhisperTo.end(), [](char c) { return c >= '0' && c <= '9'; }));
            CHECK(n.LinkFile.empty() || (LinkSync::CheckPath(n.LinkFile).empty() && !fs::path(n.LinkFile).is_absolute()));
        });
    }
}

static void TestGroupLibraries()
{
    // A first run: the Examples and their chain, nothing else.
    const Demo first = BuildFor("1. First run and updates");
    CHECK(first.Library.Root().Children.size() == 1 && Examples::Find(first.Library) != nullptr);
    CHECK(first.Library.Trash().empty());
    CHECK(!first.Library.HasScheduled() && first.Library.ScheduleChains().Children.empty()); // a new player's library has none
    CHECK(first.Settings[Welcome::kPendingSetting] == true && first.Settings[Welcome::kShownSetting] == false);

    const Demo lib = BuildFor("2. The library window");
    CHECK(lib.Library.Trash().size() == 2);
    const Node* formups = Named(lib.Library, "Meta formups");
    CHECK(formups && formups->IsChain() && formups->Children.size() == 4);
    CHECK(Named(lib.Library, "Instructions")->Children.size() == 3);
    CHECK(lib.Library.Pinned().size() == 3);
    const Node* rally = Named(lib.Library, "Guild rally");
    CHECK(rally && MacroTree::InScheduled(*rally) && rally->Schedule.Times == 10 && rally->Schedule.Hours);
    CHECK(Schedule::Title(Named(lib.Library, "Missions tonight")->Schedule, true) == "7:15 pm, every day");
    CHECK(Schedule::Title(Named(lib.Library, "Squad advert")->Schedule, true) == "every 15 minutes");
    const Node* evening = Named(lib.Library, "WvW rally"); // a schedule chain whose box can be opened
    CHECK(evening && evening->IsSeries() && evening->Children.size() == 3 && evening->Children[2]->SameMessage);
    CHECK(ScheduleChain::Check(MacroTree::PlanOf(*evening)) == ScheduleChain::EProblem::None);
    CHECK(ScheduleChain::StartWords(evening->Start, true) == "7:45 pm, Tue, Thu");
    CHECK(lib.Settings[ScheduleBoxes::kSeriesSetting].empty());
    ChainSteps::Positions pos;
    pos.FromJson(lib.Settings[ChainSteps::kSetting]);
    CHECK(pos.Get(formups->Id) && pos.Get(formups->Id)->Macro == formups->Children[1]->Id);
    CHECK(lib.LinkFile.empty());

    const Demo ed = BuildFor("3. The macro editor");
    const Node* pull = Named(ed.Library, "Boss pull");
    CHECK(pull && ed.Selected == pull->Id && pull->Lines.size() == 4 && !pull->Hotkey.Empty());
    CHECK(ed.Library.MacrosWithHotkey(pull->Hotkey).size() == 2);
    CHECK(ed.Settings["game_keys_asked"] == false);
    CHECK(ChatLine::Utf16Length(Named(ed.Library, "Guild ad")->Lines[0].Message) > 199);
    for (const MacroTree::Line& l : pull->Lines) CHECK(ChatLine::Utf16Length(l.Message) < 195);

    // Advanced options on: linked, with a cooldown, and its hotkey is its own.
    const Demo adv = BuildFor("4. The macro editor with Advanced options on");
    const Node* linked = Named(adv.Library, "Boss pull");
    CHECK(adv.Settings["advanced_options"] == true);
    CHECK(!linked->LinkFile.empty() && linked->LinkFile == adv.LinkFile && !adv.LinkText.empty() && linked->CooldownSec == 10);
    CHECK(adv.Library.MacrosWithHotkey(linked->Hotkey).size() == 1);

    const Demo menu = BuildFor("6. The quick menu");
    OnScreenButtons::List buttons;
    buttons.FromJson(menu.Settings[OnScreenButtons::kSetting]);
    CHECK(buttons.CountShown() == 6);
    for (const OnScreenButtons::Entry& e : buttons.Entries())
    {
        CHECK(menu.Library.Find(e.Id) != nullptr);
        CHECK(e.Place.Valid && e.Place.X < 1920 && e.Place.Y < 1000);
    }
    // The three scheduled macros' boxes are open, as just opened, whatever the date.
    for (const int64_t now : {static_cast<int64_t>(kNow), static_cast<int64_t>(kNow) + 3 * 86400 + 40000})
    {
        ScheduleBoxes::List boxes([](int64_t) { return int64_t{3600}; });
        boxes.FromJson(menu.Settings[ScheduleBoxes::kSetting], [&](uint64_t aId) -> const Schedule::Setting* {
            const Node* n = menu.Library.Find(aId);
            return n && MacroTree::InScheduled(*n) ? &n->Schedule : nullptr;
        }, {now, 0.0});
        CHECK(boxes.Boxes().size() == 3);
        for (const ScheduleBoxes::Box& b : boxes.Boxes())
            CHECK(b.Place.Valid && b.Place.X < 1920 * 0.6f && b.Place.Y < 1000 && !b.Begun && !b.Busy);
        CHECK(boxes.TakeEvents().empty());
    }
    CHECK(lib.Settings[ScheduleBoxes::kSetting].empty());
    QuickLists::Recent recent;
    recent.FromJson(menu.Settings["recently_sent"]);
    CHECK(recent.Ids().size() == 3);
    CHECK(!QuickWindow::SpotFromSettings(menu.Settings).Valid);

    const Demo options = BuildFor("8. The options page in Nexus");
    CHECK(Backups::FromJson(options.Settings["backups"]).Enabled);
    CHECK(!options.LinkFile.empty() && options.Settings["advanced_options"] == false);
    CHECK(BuildFor("9. Another language").Settings["language"] == "de");
}

// Every group writes the same settings, so nothing is left over from another one; each is a
// setting the code really has; the player's others are kept.
static void TestSettings()
{
    std::string source;
    for (const auto& e : fs::directory_iterator("src"))
    {
        const std::string ext = e.path().extension().string();
        if ((ext == ".h" || ext == ".cpp") && e.path().stem() != "ScreenshotMode") source += ReadFile(e.path().string());
    }
    std::set<std::string> keys;
    for (const GroupSetup& g : Groups())
    {
        const Demo d = Build(g, 1920.0f, 1080.0f, kNow);
        std::set<std::string> now;
        for (const auto& kv : d.Settings.items()) now.insert(kv.key());
        if (keys.empty()) keys = now;
        CHECK(now == keys);
        CHECK(d.Settings["advanced_options"] == g.Advanced);
    }
    for (const std::string& k : keys) CHECK(source.find("= \"" + k + "\";") != std::string::npos);

    const json over = SettingsOver({{"checklist_folder", "C:\\docs"}, {"language", "fr"}}, {{"language", "en"}});
    CHECK(over["checklist_folder"] == "C:\\docs" && over["language"] == "en" && over.size() == 2);
    CHECK(SettingsOver(json::array(), {{"a", 1}}) == json({{"a", 1}}));
}

static void TestBackupNames()
{
    int backups = 0, safety = 0;
    std::set<std::string> names;
    for (const std::string& n : BackupNames(kNow))
    {
        Backups::EKind kind;
        std::time_t when = 0;
        CHECK(Backups::ParseFileName(n, kind, when) && when < kNow);
        (kind == Backups::EKind::Safety ? safety : backups)++;
        names.insert(n);
    }
    CHECK(backups == 3 && safety == 1 && names.size() == 4);
}

void RunScreenshotModeTests()
{
    TestSwitchFile();
    TestDecide();
    TestDemoUsable();
    TestMayWrite();
    TestFit();
    TestRealGroups();
    TestLibraries();
    TestGroupLibraries();
    TestSettings();
    TestBackupNames();
}
