// SPDX-License-Identifier: LGPL-3.0-only
// DocPictures.exe: takes the wiki's pictures and makes its clips without the game. It runs a script
// (tools\doc_pictures\scripts) on the real addon DLL, with FakeNexus in Nexus' place and the
// screenshot mode's made-up library. README.md in this folder has the script's commands.
//
// Usage: DocPictures.exe <script> <addon dll> <nexus dll> <work folder> <output folder>

#include <windows.h>
#include <dbghelp.h>

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <ctime>
#include <filesystem>
#include <fstream>
#include <functional>
#include <map>
#include <sstream>
#include <stdexcept>
#include <string>
#include <thread>
#include <vector>

#include <nlohmann/json.hpp>

#include "imgui.h"
#include "imgui_internal.h"

#include "Backups.h"
#include "FakeNexus.h"
#include "ReleaseNotes.h"
#include "Renderer.h"
#include "ScheduleBoxes.h"
#include "ScreenText.h"
#include "ScreenshotMode.h"
#include "Version.h"

namespace fs = std::filesystem;
using nlohmann::json;
using Clock = std::chrono::steady_clock;
using Words = std::vector<std::string>;

namespace
{
    constexpr int kFps = 30; // a clip's

    fs::path           s_Work, s_Out;
    FakeNexus::Options s_Options;
    std::string        s_Group;     // the screenshot mode's set-up
    std::string        s_DueMacro;  // its box is about to be due
    bool               s_DueSoon = true; // when the next minute begins; false: in just under 15 minutes
    std::string        s_Clock;     // the time of the day it is for the addon, like "19:45"; none: the PC's
    json               s_Settings = json::object(); // put over the set-up's
    std::vector<Words> s_ButtonBoxes; // each `buttonbox` line
    std::map<std::string, float> s_Sounds; // the player's own sound files: their seconds
    std::map<std::string, std::string> s_Files; // more files in the addon's folder: where, and what's in them
    json               s_MapIds;    // every map's id, instead of the few MakeHome names
    bool               s_SavedKeys = false; // the player has saved their game keys
    bool               s_WantsGameFolder = false; // the addon's folder where anyone may see its path
    fs::path           s_GameFolder;        // that folder, once we made it: deleted at the end
    bool               s_MadeGames = false; // and the one it's in
    Renderer::Texture  s_Background;
    std::string        s_BackgroundFile;
    bool               s_Loaded  = false;
    bool               s_IconMenuWanted = false; // the menu on our icon opens with the next frame
    bool               s_PlayMark = false;    // over everything: this picture links to a video
    bool               s_OptionsOpen = false; // our page of Nexus' options
    bool               s_Pointer = false; // drawn in pictures too (always in a clip)
    ImVec2             s_Mouse{-1000.0f, -1000.0f};
    std::string        s_Caption;
    fs::path           s_VideoFile;
    Renderer::Video    s_Video;
    bool               s_Paused = false; // the clip leaves out what happens now
    int                s_Frames = 0; // of the clip
    struct View { float X = 0.0f, Y = 0.0f, Zoom = 1.0f; };
    View               s_View; // the part of the screen a clip shows
    struct Card
    {
        std::vector<std::string> Lines; // the title first; none: no card
        std::string       Small;
        bool              Icon = false;
    };
    Card               s_Card; // over everything
    Clock::time_point  s_NextFrame;

    [[noreturn]] void Fail(const std::string& aText) { throw std::runtime_error(aText); }

    // --- The addon folder for this run -------------------------------------------------------------

    void WriteJson(const fs::path& aFile, const json& aValue)
    {
        std::ofstream out(aFile, std::ios::binary);
        out << aValue.dump(1, '\t');
        if (!out) Fail("Can't write " + aFile.u8string());
    }

    MacroTree::Node* FindMacro(MacroTree::Node& aFolder, const std::string& aName)
    {
        for (const auto& c : aFolder.Children)
        {
            if (c->Name == aName) return c.get();
            if (MacroTree::Node* n = FindMacro(*c, aName)) return n;
        }
        return nullptr;
    }

    // A scheduled macro's run began earlier today, as if the game was closed since. `due`: it sends every
    // minute, so its box is due when the next one begins. `started`: every 15, from this minute, so its
    // box counts down. Nothing is ever sent (FakeNexus.h).
    // A schedule chain with a start time, every day. `started`: it begins this minute, so its box can be
    // started. `due`: its second stage's first turn is due when the next minute begins.
    void MakeSeriesDue(ScreenshotMode::Demo& aDemo, MacroTree::Node& aSeries, std::time_t aNow)
    {
        const std::vector<ScheduleChain::Between> times = ScheduleChain::Times(MacroTree::PlanOf(aSeries));
        if (times.size() < 2) Fail(s_DueMacro + " needs two stages");
        const std::time_t minute = aNow / 60 * 60, start = s_DueSoon ? minute + 60 - times[1].From * 60 : minute;
        std::tm local{};
        localtime_s(&local, &start);
        aSeries.Start.At   = local.tm_hour * 60 + local.tm_min;
        aSeries.Start.Days = Schedule::EDays::Daily;
        char id[17], stage[17], day[16];
        std::snprintf(id, sizeof(id), "%016llx", static_cast<unsigned long long>(aSeries.Id));
        std::snprintf(stage, sizeof(stage), "%016llx", static_cast<unsigned long long>(aSeries.Children[1]->Id));
        std::snprintf(day, sizeof(day), "%04d-%02d-%02d", local.tm_year + 1900, local.tm_mon + 1, local.tm_mday);
        json box{{"id", id}, {"day", day}};
        if (s_DueSoon) box["turn"] = {{"stage", stage}, {"number", 1}, {"at", static_cast<int64_t>(minute + 60)}};
        aDemo.Settings[ScheduleBoxes::kSeriesSetting] = json::array({box});
    }

    // clock "19:45": the PC's time zone is one in which it's that time now, for the addon and for us.
    void SetLocalTime(const std::string& aText)
    {
        int hour = -1, minute = -1;
        if (sscanf_s(aText.c_str(), "%d:%d", &hour, &minute) != 2 || hour < 0 || hour > 23 || minute < 0 || minute > 59) Fail("clock needs a time like 19:45");
        // Early in a minute, so a box that's due at the next one can be seen counting down first.
        while (std::time(nullptr) % 60 >= 40) std::this_thread::sleep_for(std::chrono::milliseconds(200));
        int ahead = hour * 60 + minute - static_cast<int>(std::time(nullptr) / 60 % (24 * 60)); // of UTC
        ahead += ahead <= -12 * 60 ? 24 * 60 : ahead > 12 * 60 ? -24 * 60 : 0;
        char zone[32]; // the C runtime counts it the other way round
        std::snprintf(zone, sizeof(zone), "TZ=DOC%c%02d:%02d", ahead > 0 ? '-' : '+', std::abs(ahead) / 60, std::abs(ahead) % 60);
        _putenv(zone);
        _tzset();
        s_Options.ZoneSec  = ahead * 60;
        s_Options.FakeZone = true;
    }

    void MakeDue(ScreenshotMode::Demo& aDemo, std::time_t aNow)
    {
        if (MacroTree::Node* series = FindMacro(aDemo.Library.ScheduleChains(), s_DueMacro); series && series->IsSeries())
            return MakeSeriesDue(aDemo, *series, aNow);
        MacroTree::Node* macro = FindMacro(aDemo.Library.Scheduled(), s_DueMacro);
        if (!macro) Fail("No scheduled macro called " + s_DueMacro);
        std::tm local{};
        localtime_s(&local, &aNow);
        const int minute = local.tm_hour * 60 + local.tm_min;
        if (minute < 20 || minute > 23 * 60) Fail("\"due\" and \"started\" don't work around midnight: try again later");
        macro->Schedule = Schedule::Setting();
        macro->Schedule.Kind     = Schedule::EKind::Every;
        macro->Schedule.EveryMin = s_DueSoon ? 1 : 15;
        macro->Schedule.Hours    = true;
        macro->Schedule.From     = s_DueSoon ? minute - 15 : minute;
        macro->Schedule.To       = minute + 45;
        char id[17], day[16];
        std::snprintf(id, sizeof(id), "%016llx", static_cast<unsigned long long>(macro->Id));
        std::snprintf(day, sizeof(day), "%04d-%02d-%02d", local.tm_year + 1900, local.tm_mon + 1, local.tm_mday);
        for (json& box : aDemo.Settings[ScheduleBoxes::kSetting])
            if (box.value("id", "") == id)
            {
                box["day"]   = day;
                box["turns"] = 1;
                return;
            }
        Fail(s_DueMacro + " has no box in this set-up");
    }

    // The work folder's path has the user's name in it. This one can be in a picture.
    void MakeGameFolder()
    {
        const wchar_t* shared = _wgetenv(L"PUBLIC");
        if (!shared || !*shared) Fail("Windows has no public folder here");
        const fs::path games = fs::path(shared) / "Games", game = games / "Guild Wars 2";
        if (fs::exists(game)) Fail(game.u8string() + " is there already. If a run that was stopped left it, delete it");
        s_MadeGames  = fs::create_directory(games);
        s_GameFolder = fs::create_directory(game) ? game : fs::path();
        if (s_GameFolder.empty()) Fail("Can't make " + game.u8string());
        s_Options.Home = game / "addons" / "GW2_Chat_Messages";
    }

    // Only what MakeGameFolder made. Something else may have a file of it open for a moment.
    void DeleteGameFolder()
    {
        if (s_GameFolder.empty()) return;
        std::error_code error;
        for (int i = 0; i < 40 && (fs::remove_all(s_GameFolder, error), error); ++i) std::this_thread::sleep_for(std::chrono::milliseconds(250));
        if (error) Fail("Can't delete " + s_GameFolder.u8string());
        if (s_MadeGames) fs::remove(s_GameFolder.parent_path(), error); // stays if it isn't empty
    }

    std::string ReadFile(const fs::path& aFile)
    {
        std::ifstream in(aFile, std::ios::binary);
        if (!in) Fail("Can't read " + aFile.filename().u8string());
        return {std::istreambuf_iterator<char>(in), {}};
    }

    // buttonbox "NAME" X Y COLUMNS SQUARE "ITEM[|LABEL[|COLOUR]]"...: button boxes that are there from the start.
    void MakeButtonBoxes(ScreenshotMode::Demo& aDemo)
    {
        if (s_ButtonBoxes.empty()) return;
        const auto hex = [](uint64_t aId) { char id[17]; std::snprintf(id, sizeof(id), "%016llx", static_cast<unsigned long long>(aId)); return std::string(id); };
        json boxes = json::array();
        for (const Words& w : s_ButtonBoxes)
        {
            json squares = json::array();
            for (size_t i = 6; i < w.size(); i++)
            {
                std::stringstream parts(w[i]);
                std::string name, label, colour;
                std::getline(parts, name, '|');
                std::getline(parts, label, '|');
                std::getline(parts, colour, '|');
                MacroTree::Node* n = nullptr;
                for (MacroTree::Node* top : {&aDemo.Library.Root(), &aDemo.Library.Chains(), &aDemo.Library.Scheduled(), &aDemo.Library.ScheduleChains()})
                    if (!n) n = FindMacro(*top, name);
                if (!n) Fail("Nothing called " + name);
                json square{{"id", hex(n->Id)}};
                if (!label.empty()) square["label"] = label;
                if (!colour.empty()) square["colour"] = colour;
                squares.push_back(square);
            }
            boxes.push_back({{"id", hex(0xB0C5000000000001ull + boxes.size())}, {"name", w[1]}, {"shown", true}, {"locked", false}, {"show_name", true},
                             {"columns", std::stoi(w[4])}, {"square", std::stoi(w[5])}, {"x", std::stof(w[2]) * s_Options.Scale}, {"y", std::stof(w[3]) * s_Options.Scale},
                             {"screen_w", s_Options.Width}, {"screen_h", s_Options.Height}, {"squares", squares}});
        }
        aDemo.Settings["button_boxes"] = boxes;
    }

    // A silent WAV file (8,000 Hz, mono, 16 bit) in the player's sounds folder.
    void MakeSound(const fs::path& aDir, const std::string& aName, float aSeconds)
    {
        const auto data = static_cast<uint32_t>(aSeconds * 8000.0f) * 2;
        fs::create_directories(aDir);
        std::ofstream out(aDir / fs::u8path(aName), std::ios::binary);
        const auto put = [&out](uint32_t aValue, int aBytes) {
            for (int i = 0; i < aBytes; i++) out.put(static_cast<char>(aValue >> (8 * i)));
        };
        out << "RIFF";
        put(36 + data, 4);
        out << "WAVEfmt ";
        put(16, 4);
        put(1, 2);
        put(1, 2);
        put(8000, 4);
        put(16000, 4);
        put(2, 2);
        put(16, 2);
        out << "data";
        put(data, 4);
        out << std::string(data, '\0');
    }

    void MakeHome()
    {
        const ScreenshotMode::GroupSetup* group = ScreenshotMode::FindGroup(s_Group);
        if (!group) Fail("No set-up called \"" + s_Group + "\" (a group's heading in docs/screenshots.md)");
        const std::time_t now = std::time(nullptr);
        ScreenshotMode::Demo demo =
            ScreenshotMode::Build(*group, static_cast<float>(s_Options.Width), static_cast<float>(s_Options.Height), now);
        if (!s_DueMacro.empty()) MakeDue(demo, now);
        MakeButtonBoxes(demo);
        if (!ScreenshotMode::WantsNotes(*group)) demo.Settings[ReleaseNotes::kSeenSetting] = CHATMSG_VER_TEXT; // no What's new
        for (const auto& kv : s_Settings.items()) demo.Settings[kv.key()] = kv.value();

        s_Options.Home = s_Work / "addon";
        if (s_WantsGameFolder) MakeGameFolder();
        // Ours, from the run before. Something else may have a file of it open for a moment.
        std::error_code error;
        for (int i = 0; i < 40 && (fs::remove_all(s_Options.Home, error), error); ++i) std::this_thread::sleep_for(std::chrono::milliseconds(250));
        if (error) Fail("The work folder from the run before can't be deleted");
        fs::create_directories(s_Options.Home / "no_documents");
        if (s_SavedKeys) // what the game's Save Bindings writes: only what isn't as the game starts with
        {
            const fs::path folder = s_Options.Home / "no_documents" / "Guild Wars 2" / "InputBinds";
            fs::create_directories(folder);
            std::ofstream out(folder / "My keys.xml", std::ios::binary);
            out << "<InputBindings>\n    <action name=\"Autorun\" id=\"7\" device=\"Keyboard\" button=\"4\" mod=\"6\"/>\n</InputBindings>\n";
            if (!out) Fail("Can't write the saved keys");
        }
        WriteJson(s_Options.Home / "macros.json", demo.Library.ToJson());
        WriteJson(s_Options.Home / "settings.json", demo.Settings);
        // The names of the maps the demo library uses, as the game's API gives them: there's no internet here.
        // And every one with "lion" in it, for filter-map-search.txt (from /v2/maps, 2026-12-26).
        json maps =
                  {{"format", 2}, {"lang", "en"}, {"listed", {18, 38, 50, 929, 973, 987, 1043, 1155, 1438, 1465, 1478, 1482, 1483, 1485}}, {"listed_at", static_cast<int64_t>(now)},
                   {"maps", {{{"id", 18}, {"name", "Divinity's Reach"}, {"region_name", "Kryta"}},
                             {{"id", 38}, {"name", "Eternal Battlegrounds"}, {"region_name", "World vs. World"}},
                             {{"id", 50}, {"name", "Lion's Arch"}, {"region_name", "Kryta"}},
                             {{"id", 1043}, {"name", "Auric Basin"}, {"region_name", "Heart of Maguuma"}},
                             {{"id", 1438}, {"name", "New Kaineng City"}, {"region_name", "Cantha"}},
                             {{"id", 929}, {"name", "The Crown Pavilion"}, {"region_name", "Kryta"}},
                             {{"id", 973}, {"name", "The Evacuation of Lion's Arch"}, {"region_name", "Kryta"}},
                             {{"id", 987}, {"name", "Lion's Arch: Honored Guests"}, {"region_name", "Kryta"}},
                             {{"id", 1155}, {"name", "Lion's Arch Aerodrome"}, {"region_name", "Kryta"}},
                             {{"id", 1465}, {"name", "Thousand Seas Pavilion"}, {"region_name", "Cantha"}},
                             {{"id", 1478}, {"name", "The Battle for Lion's Arch (Private Squad)"}, {"region_name", "Kryta"}},
                             {{"id", 1482}, {"name", "The Battle For Lion's Arch (Public)"}, {"region_name", "Kryta"}},
                             {{"id", 1483}, {"name", "Memory of Old Lion's Arch"}, {"region_name", "Kryta"}},
                             {{"id", 1485}, {"name", "Old Lion's Court"}, {"region_name", "Kryta"}}}}};
        if (!s_MapIds.is_null()) maps["listed"] = s_MapIds;
        WriteJson(s_Options.Home / "maps.json", maps);
        if (ScreenshotMode::WantsBackups(*group)) // as Ui.cpp's ScreenshotStep does
        {
            fs::create_directories(s_Options.Home / "backups");
            for (const std::string& name : ScreenshotMode::BackupNames(now)) WriteJson(s_Options.Home / "backups" / name, demo.Library.ToJson());
        }
        for (const auto& [name, seconds] : s_Sounds) MakeSound(s_Options.Home / "sounds", name, seconds);
        for (const auto& [where, what] : s_Files)
        {
            const fs::path file = s_Options.Home / fs::u8path(where);
            fs::create_directories(file.parent_path());
            std::ofstream(file, std::ios::binary) << what;
        }
        if (!demo.LinkFile.empty())
        {
            fs::create_directories(s_Options.Home / "links");
            std::ofstream(s_Options.Home / "links" / fs::u8path(demo.LinkFile), std::ios::binary) << demo.LinkText;
        }
    }

    // --- Frames --------------------------------------------------------------------------------------

    void DrawBackground()
    {
        ImDrawList* list = ImGui::GetBackgroundDrawList();
        const ImVec2 screen = ImGui::GetIO().DisplaySize;
        if (!s_Background.View)
        {
            list->AddRectFilledMultiColor({0, 0}, screen, IM_COL32(74, 96, 112, 255), IM_COL32(92, 104, 108, 255),
                                          IM_COL32(44, 48, 46, 255), IM_COL32(34, 46, 52, 255));
            return;
        }
        // Fills the screen, cut at the sides that are too long.
        const float w = static_cast<float>(s_Background.Width), h = static_cast<float>(s_Background.Height);
        const float scale = std::max(screen.x / w, screen.y / h);
        const float u = (1.0f - screen.x / (w * scale)) * 0.5f, v = (1.0f - screen.y / (h * scale)) * 0.5f;
        list->AddImage(s_Background.View, {0, 0}, screen, {u, v}, {1.0f - u, 1.0f - v});
    }

    void DrawPointer()
    {
        const float s = s_Options.Scale;
        const ImVec2 shape[] = {{0, 0}, {0, 17}, {4, 13.2f}, {6.8f, 19.4f}, {9.6f, 18.2f}, {6.9f, 12.2f}, {12.2f, 12.2f}};
        ImVec2 p[IM_ARRAYSIZE(shape)];
        for (int i = 0; i < IM_ARRAYSIZE(shape); ++i) p[i] = {s_Mouse.x + shape[i].x * s, s_Mouse.y + shape[i].y * s};
        ImDrawList* list = ImGui::GetForegroundDrawList();
        list->AddTriangleFilled(p[0], p[1], p[2], IM_COL32_WHITE); // an arrow in convex pieces
        list->AddTriangleFilled(p[0], p[2], p[6], IM_COL32_WHITE);
        list->AddQuadFilled(p[2], p[3], p[4], p[5], IM_COL32_WHITE);
        list->AddPolyline(p, IM_ARRAYSIZE(p), IM_COL32(0, 0, 0, 255), true, 1.3f * s);
    }

    void DrawCaption()
    {
        if (s_Caption.empty()) return;
        ImFont* font = FakeNexus::CaptionFont();
        // As big in a closer view, and in the same place: only what's behind it comes closer.
        const View  view = s_Video.IsOpen() ? s_View : View();
        const float s = s_Options.Scale / view.Zoom, high = font->FontSize / view.Zoom;
        const ImVec2 screen = ImGui::GetIO().DisplaySize;
        const ImVec2 size = font->CalcTextSizeA(font->FontSize, FLT_MAX, 0.0f, s_Caption.c_str());
        const ImVec2 at{view.X + std::floor((screen.x - size.x) * 0.5f) / view.Zoom,
                        view.Y + std::floor(screen.y - size.y - 36.0f * s_Options.Scale) / view.Zoom};
        ImDrawList* list = ImGui::GetForegroundDrawList();
        list->AddRectFilled({at.x - 20 * s, at.y - 10 * s}, {at.x + size.x / view.Zoom + 20 * s, at.y + high + 10 * s}, IM_COL32(12, 14, 18, 235), 8.0f * s);
        list->AddRect({at.x - 20 * s, at.y - 10 * s}, {at.x + size.x / view.Zoom + 20 * s, at.y + high + 10 * s}, IM_COL32(150, 170, 185, 255), 8.0f * s, ImDrawCornerFlags_All, 1.5f * s);
        list->AddText(font, high, at, IM_COL32_WHITE, s_Caption.c_str());
    }

    // The addon's own icon (docs/icon-suggestions/10-quick-bubble.svg), sharp at any size.
    void DrawIcon(ImDrawList* aList, const ImVec2& aAt, float aSize)
    {
        const auto at = [&](float aX, float aY) { return ImVec2(aAt.x + aX * aSize / 64.0f, aAt.y + aY * aSize / 64.0f); };
        const ImU32 light = IM_COL32(0xD6, 0xD4, 0xAA, 255), dark = IM_COL32(0x1E, 0x1E, 0x1A, 255);
        aList->AddRectFilled(at(8, 10), at(56, 44), light, 8.0f * aSize / 64.0f);
        aList->AddTriangleFilled(at(20, 43), at(31, 43), at(20, 54), light);
        aList->AddQuadFilled(at(35, 14), at(23, 30), at(31, 30), at(33, 24), dark);
        aList->AddTriangleFilled(at(33, 24), at(27, 41), at(41, 24), dark);
        aList->AddTriangleFilled(at(33, 24), at(30.5f, 30), at(29, 38), dark);
    }

    // A title or an end card: an icon, the title, the lines and the small print, in the middle.
    void DrawCard()
    {
        if (s_Card.Lines.empty()) return;
        const float  s = s_Options.Scale;
        const ImVec2 screen = ImGui::GetIO().DisplaySize;
        ImDrawList*  list = ImGui::GetForegroundDrawList();
        list->AddRectFilledMultiColor({0, 0}, screen, IM_COL32(32, 48, 60, 255), IM_COL32(38, 50, 58, 255), IM_COL32(16, 20, 24, 255), IM_COL32(14, 20, 26, 255));

        struct Row { ImFont* Font; float Size; ImU32 Colour; std::string Text; float Below; };
        std::vector<Row> rows;
        for (const std::string& text : s_Card.Lines)
        {
            ImFont* font = rows.empty() ? FakeNexus::TitleFont() : FakeNexus::CaptionFont();
            rows.push_back({font, font->FontSize, rows.empty() ? IM_COL32_WHITE : IM_COL32(200, 214, 224, 255), text, 12.0f * s});
        }
        if (!s_Card.Small.empty())
        {
            ImFont* font = FakeNexus::CaptionFont();
            const float size = 15.0f * s;
            rows.back().Below = 34.0f * s;
            for (const char *at = s_Card.Small.c_str(), *end = at + s_Card.Small.size(); at < end;)
            {
                const char* stop = font->CalcWordWrapPositionA(size / font->FontSize, at, end, 760.0f * s);
                rows.push_back({font, size, IM_COL32(150, 164, 174, 255), std::string(at, stop), 4.0f * s});
                for (at = stop; at < end && *at == ' ';) ++at;
            }
        }
        const float icon = s_Card.Icon ? 96.0f * s : 0.0f;
        float high = icon > 0.0f ? icon + 20.0f * s : 0.0f;
        for (const Row& r : rows) high += r.Size + r.Below;
        float y = std::floor((screen.y - high) * 0.5f);
        if (icon > 0.0f)
        {
            DrawIcon(list, {std::floor((screen.x - icon) * 0.5f), y}, icon);
            y += icon + 20.0f * s;
        }
        for (const Row& r : rows)
        {
            const float wide = r.Font->CalcTextSizeA(r.Size, FLT_MAX, 0.0f, r.Text.c_str()).x;
            if (wide > screen.x) throw std::runtime_error("Too long for a card: " + r.Text);
            list->AddText(r.Font, r.Size, {std::floor((screen.x - wide) * 0.5f), y}, r.Colour, r.Text.c_str());
            y = std::floor(y + r.Size + r.Below);
        }
    }

    // A plain play mark of our own, never a video site's.
    void DrawPlayMark()
    {
        if (!s_PlayMark) return;
        const float  s    = s_Options.Scale;
        const ImVec2 at   = {ImGui::GetIO().DisplaySize.x * 0.5f, ImGui::GetIO().DisplaySize.y * 0.5f};
        ImDrawList*  list = ImGui::GetForegroundDrawList();
        list->AddCircleFilled(at, 52.0f * s, IM_COL32(12, 16, 22, 225), 96);
        list->AddCircle(at, 52.0f * s, IM_COL32(236, 240, 243, 255), 96, 3.0f * s);
        list->AddTriangleFilled({at.x - 15.0f * s, at.y - 26.0f * s}, {at.x + 30.0f * s, at.y}, {at.x - 15.0f * s, at.y + 26.0f * s}, IM_COL32(236, 240, 243, 255));
    }

    // Only what the addon draws, in a plain window without a title: nothing around it may look like Nexus'.
    void DrawOptionsPage()
    {
        const float s = s_Options.Scale;
        ImGui::SetNextWindowPos({40 * s, 40 * s}, ImGuiCond_FirstUseEver);
        ImGui::SetNextWindowSize({640 * s, 520 * s}, ImGuiCond_FirstUseEver);
        if (ImGui::Begin("##options_page", nullptr, ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoCollapse))
            FakeNexus::DrawOptions();
        ImGui::End();
    }

    // The menu a right-click on the addon's icon opens, where the mouse is. The icon and its bar are Nexus'.
    void DrawIconMenu()
    {
        if (s_IconMenuWanted) ImGui::OpenPopup("##icon_menu");
        s_IconMenuWanted = false;
        if (!ImGui::BeginPopup("##icon_menu")) return;
        FakeNexus::DrawIconMenu();
        ImGui::EndPopup();
    }

    void Frame()
    {
        const bool clip = s_Video.IsOpen();
        FakeNexus::BeforeFrame();
        ImGuiIO& io    = ImGui::GetIO();
        io.DisplaySize = {static_cast<float>(s_Options.Width), static_cast<float>(s_Options.Height)};
        io.DeltaTime   = clip ? 1.0f / kFps : 1.0f / 60.0f;
        io.MousePos    = s_Mouse;
        ImGui::NewFrame();
        DrawBackground();
        FakeNexus::DrawAddon();
        if (s_OptionsOpen) DrawOptionsPage();
        DrawIconMenu();
        if ((clip || s_Pointer) && s_Card.Lines.empty()) DrawPointer();
        DrawCard();
        DrawCaption();
        DrawPlayMark();
        ImGui::Render();
        // The addon has clocks and threads of its own, so time passes as fast here as in the game.
        const auto now = Clock::now();
        if (s_NextFrame > now) std::this_thread::sleep_for(s_NextFrame - now);
        s_NextFrame = std::max(s_NextFrame, now - std::chrono::milliseconds(200)) + std::chrono::microseconds(1000000 / (clip ? kFps : 60));
        if (!clip || s_Paused) return;
        Renderer::Draw(s_View.X, s_View.Y, s_View.Zoom);
        s_Video.Add(Renderer::Read());
        ++s_Frames;
    }

    void Frames(int aCount) { while (aCount-- > 0) Frame(); }
    void Wait(int aMs)
    {
        // A clip counts its frames: when they take longer to draw than to show, it must not play too fast.
        if (s_Video.IsOpen()) return Frames(std::max(1, aMs * kFps / 1000));
        const auto until = Clock::now() + std::chrono::milliseconds(aMs);
        Frame();
        while (Clock::now() < until) Frame();
    }

    // --- The mouse and the keyboard --------------------------------------------------------------------

    void MoveTo(const ImVec2& aTo)
    {
        if (s_Video.IsOpen() && s_Mouse.x > -500.0f)
        {
            const ImVec2 from = s_Mouse;
            const float  way  = std::hypot(aTo.x - from.x, aTo.y - from.y) / s_Options.Scale;
            const int    steps = std::max(6, static_cast<int>(kFps * std::min(0.75f, 0.25f + way / 1200.0f)));
            for (int i = 1; i <= steps; ++i)
            {
                const float t = static_cast<float>(i) / static_cast<float>(steps);
                const float e = t * t * (3.0f - 2.0f * t); // slow at both ends
                s_Mouse = {from.x + (aTo.x - from.x) * e, from.y + (aTo.y - from.y) * e};
                Frame();
            }
        }
        s_Mouse = aTo;
        Frames(3);
    }

    void Button(int aButton, bool aDown)
    {
        const UINT messages[2][2] = {{WM_LBUTTONUP, WM_LBUTTONDOWN}, {WM_RBUTTONUP, WM_RBUTTONDOWN}};
        FakeNexus::Message(messages[aButton][aDown ? 1 : 0], 0);
        ImGui::GetIO().MouseDown[aButton] = aDown;
        Frames(3);
    }

    void Type(const std::string& aText)
    {
        const int size = MultiByteToWideChar(CP_UTF8, 0, aText.c_str(), -1, nullptr, 0);
        std::wstring wide(static_cast<size_t>(std::max(size, 1)), L'\0');
        MultiByteToWideChar(CP_UTF8, 0, aText.c_str(), -1, wide.data(), size);
        wide.pop_back();
        for (const wchar_t c : wide)
        {
            if (!FakeNexus::TakesCharacter(c)) ImGui::GetIO().AddInputCharacterUTF16(c);
            Frames(s_Video.IsOpen() ? 2 : 1);
        }
        Frames(2);
    }

    void Key(const std::string& aName)
    {
        ImGuiIO& io = ImGui::GetIO();
        std::string name = aName;
        const auto prefix = [&name](const char* aWhat) {
            const std::string w(aWhat);
            if (name.compare(0, w.size(), w) != 0) return false;
            name.erase(0, w.size());
            return true;
        };
        io.KeyCtrl  = prefix("ctrl+");
        io.KeyShift = prefix("shift+");
        static const std::map<std::string, int> keys = {{"enter", VK_RETURN}, {"escape", VK_ESCAPE}, {"up", VK_UP}, {"down", VK_DOWN},
                                                        {"left", VK_LEFT}, {"right", VK_RIGHT}, {"home", VK_HOME}, {"end", VK_END},
                                                        {"backspace", VK_BACK}, {"delete", VK_DELETE}, {"a", 'A'}, {"z", 'Z'}};
        const auto it = keys.find(name);
        if (it == keys.end()) Fail("Unknown key " + aName);
        io.KeysDown[it->second] = true;
        Frames(2);
        io.KeysDown[it->second] = false;
        io.KeyCtrl = io.KeyShift = false;
        Frames(2);
    }

    // A key pressed in the game's window: only the addon's hooks see it (its hotkeys), ImGui doesn't.
    void Press(const std::string& aName)
    {
        int number = 0;
        try { if (aName.size() > 1 && aName[0] == 'F') number = std::stoi(aName.substr(1)); } catch (const std::exception&) {}
        if (number < 1 || number > 12 || aName != "F" + std::to_string(number)) Fail("press needs F1 to F12, not " + aName);
        FakeNexus::Message(WM_KEYDOWN, static_cast<uint64_t>(VK_F1 + number - 1));
        Frames(2);
        FakeNexus::Message(WM_KEYUP, static_cast<uint64_t>(VK_F1 + number - 1));
        Frames(3);
    }

    // --- Scripts ------------------------------------------------------------------------------------------

    Words Split(const std::string& aLine)
    {
        Words out;
        size_t i = 0;
        while (i < aLine.size())
        {
            if (aLine[i] == ' ' || aLine[i] == '\t') { ++i; continue; }
            if (aLine[i] == '#') break;
            std::string word;
            if (aLine[i] == '"')
            {
                const size_t end = aLine.find('"', i + 1);
                if (end == std::string::npos) Fail("A quote is missing");
                word = aLine.substr(i + 1, end - i - 1);
                i = end + 1;
            }
            else
                while (i < aLine.size() && aLine[i] != ' ' && aLine[i] != '\t') word += aLine[i++];
            out.push_back(word);
        }
        return out;
    }

    float Number(const std::string& aWord)
    {
        size_t used = 0;
        float value = 0.0f;
        try { value = std::stof(aWord, &used); } catch (const std::exception&) { used = 0; }
        if (used == 0 || used != aWord.size()) Fail("Not a number: " + aWord);
        return value;
    }

    const std::string& At(const Words& aWords, size_t aIndex)
    {
        if (aIndex >= aWords.size()) Fail("Something is missing at the end of the line");
        return aWords[aIndex];
    }

    // A place on the screen: `at X Y`, or a text and then any of `in "window"`, `nth N`, `left` or
    // `right` (just beside it) and `by X Y`. The text has to be a whole one, so a click never lands on
    // something else that has the word in it; `partly` takes a part. Numbers are for scale 1.
    // Reads from aIndex on, up to `to`.
    ImVec2 Place(const Words& aWords, size_t& aIndex)
    {
        const float s = s_Options.Scale;
        if (At(aWords, aIndex) == "at")
        {
            const ImVec2 p{Number(At(aWords, aIndex + 1)) * s, Number(At(aWords, aIndex + 2)) * s};
            aIndex += 3;
            return p;
        }
        const std::string text = aWords[aIndex++];
        std::string window;
        int   nth = 0, side = 0;
        bool  part = false;
        float dx = 0.0f, dy = 0.0f;
        for (; aIndex < aWords.size() && aWords[aIndex] != "to"; ++aIndex)
        {
            const std::string& w = aWords[aIndex];
            if (w == "in") window = At(aWords, ++aIndex);
            else if (w == "nth") nth = static_cast<int>(Number(At(aWords, ++aIndex)));
            else if (w == "partly") part = true;
            else if (w == "left") side = -1;
            else if (w == "right") side = 1;
            else if (w == "by") { dx = Number(At(aWords, ++aIndex)) * s; dy = Number(At(aWords, ++aIndex)) * s; }
            else Fail("Unknown word " + w);
        }
        ScreenText::Place p;
        if (!ScreenText::Find(text, window, nth, part, false, p)) Fail("\"" + text + "\" isn't on the screen, or it's covered");
        const float high = p.Max.y - p.Min.y;
        const float x = side < 0 ? p.Min.x - high * 0.8f : side > 0 ? p.Max.x + high * 0.8f : (p.Min.x + p.Max.x) * 0.5f;
        return {std::floor(x + dx), std::floor((p.Min.y + p.Max.y) * 0.5f + dy)};
    }

    bool Shown(const ImGuiWindow* aWindow) { return aWindow->Active && !aWindow->Hidden; }

    // The front window with this title, else with this in its name ("Chat Messages" is in our error
    // window's too), else with this text in it (the boxes and buttons on the screen are named after ids
    // that differ in every run).
    const ImGuiWindow* FindWindow(const std::string& aName)
    {
        const ImGuiWindow* found = nullptr;
        for (const ImGuiWindow* w : GImGui->Windows) // the front one is last
            if (Shown(w) && !(w->Flags & ImGuiWindowFlags_ChildWindow) && std::string(static_cast<const char*>(w->Name), ImGui::FindRenderedTextEnd(w->Name)) == aName) found = w;
        if (found) return found;
        for (const ImGuiWindow* w : GImGui->Windows)
            if (Shown(w) && !(w->Flags & ImGuiWindowFlags_ChildWindow) && std::string(w->Name).find(aName) != std::string::npos) found = w;
        if (found) return found;
        for (const ImGuiWindow* w : GImGui->Windows) // a part of a window ("##tree", "##details")
            if (Shown(w) && std::string(w->Name).find(aName) != std::string::npos &&
                (!found || std::strlen(w->Name) <= std::strlen(found->Name))) // not a box inside that part
                found = w;
        if (found) return found;
        for (const ScreenText::Run& r : ScreenText::Read())
            if (r.Text.find(aName) != std::string::npos)
                found = ImGui::FindWindowByName(r.Window.substr(0, r.Window.find('/')).c_str());
        if (!found) Fail("No window called " + aName);
        return found;
    }

    void SavePicture(const std::string& aFile, ImVec2 aMin, ImVec2 aMax)
    {
        Renderer::Draw();
        const int x0 = std::max(0, static_cast<int>(aMin.x)), y0 = std::max(0, static_cast<int>(aMin.y));
        const int x1 = std::min(s_Options.Width, static_cast<int>(std::ceil(aMax.x))), y1 = std::min(s_Options.Height, static_cast<int>(std::ceil(aMax.y)));
        Renderer::SavePng(Renderer::Read(), (s_Out / fs::u8path(aFile)).wstring(), x0, y0, x1 - x0, y1 - y0);
        std::printf("  %s: %d x %d\n", aFile.c_str(), x1 - x0, y1 - y0);
    }

    // view all [MS], or view X Y WIDTH [MS]: the part of the screen a clip shows, as high as its shape
    // asks for. It moves there, or starts there when the clip hasn't begun.
    void SetView(const Words& w)
    {
        const bool  all = At(w, 1) == "all";
        const float s = s_Options.Scale, width = static_cast<float>(s_Options.Width), height = static_cast<float>(s_Options.Height);
        View to;
        if (!all) to = {Number(w[1]) * s, Number(At(w, 2)) * s, width / (Number(At(w, 3)) * s)};
        if (!(to.Zoom >= 1.0f && to.Zoom <= 8.0f) || to.X < 0.0f || to.Y < 0.0f || to.X + width / to.Zoom > width + 0.5f || to.Y + height / to.Zoom > height + 0.5f)
            Fail("That view isn't inside the screen");
        const size_t time = all ? 2 : 4;
        const View   from = s_View;
        const int    steps = s_Video.IsOpen() ? std::max(1, static_cast<int>(kFps * (w.size() > time ? Number(w[time]) : 700.0f) / 1000.0f)) : 0;
        for (int i = 1; i <= steps; ++i)
        {
            const float t = static_cast<float>(i) / static_cast<float>(steps);
            const float e = t * t * (3.0f - 2.0f * t);
            // The width goes evenly, so both edges stay between where they were and where they go.
            const float part = 1.0f / from.Zoom + (1.0f / to.Zoom - 1.0f / from.Zoom) * e;
            s_View = {from.X + (to.X - from.X) * e, from.Y + (to.Y - from.Y) * e, 1.0f / part};
            Frame();
        }
        s_View = to;
    }

    // shot FILE [pad N] ["window"...]: the whole screen, or just around those windows. Or
    // shot FILE at X Y W H: that part of the screen.
    void Shot(const Words& w)
    {
        Frames(2);
        const float s = s_Options.Scale;
        if (w.size() > 2 && w[2] == "at")
        {
            const ImVec2 from{Number(At(w, 3)) * s, Number(At(w, 4)) * s};
            SavePicture(w[1], from, {from.x + Number(At(w, 5)) * s, from.y + Number(At(w, 6)) * s});
            return;
        }
        size_t i = 2;
        float pad = 0.0f;
        if (i < w.size() && w[i] == "pad") { pad = Number(At(w, i + 1)) * s; i += 2; }
        ImRect area(FLT_MAX, FLT_MAX, -FLT_MAX, -FLT_MAX);
        if (i >= w.size()) area = ImRect({0, 0}, ImGui::GetIO().DisplaySize);
        for (; i < w.size(); ++i) area.Add(FindWindow(w[i])->Rect());
        area.Expand(pad);
        SavePicture(At(w, 1), area.Min, area.Max);
    }

    void Load()
    {
        if (s_Loaded) Fail("It's loaded already");
        if (s_Options.Width <= 0) Fail("The script needs `screen W H` first");
        Renderer::Start(s_Options.Width, s_Options.Height);
        if (!s_BackgroundFile.empty()) s_Background = Renderer::LoadPng(s_BackgroundFile.data(), s_BackgroundFile.size());
        if (!s_Clock.empty()) SetLocalTime(s_Clock);
        MakeHome();
        s_NextFrame = Clock::now();
        FakeNexus::Load(s_Options);
        s_Loaded = true;
        Frames(10);
    }

    void Run(const Words& w, const fs::path& aScriptDir)
    {
        const std::string& c = w[0];
        for (const char* first : {"screen", "scale", "map", "setup", "clock", "due", "started", "setting", "buttonbox", "sound", "file", "savedkeys", "nochatkey", "opens", "maplist", "gamefolder", "background"})
            if (s_Loaded && c == first) Fail("`" + c + "` has to come before `load`");
        if (c == "screen") { s_Options.Width = static_cast<int>(Number(At(w, 1))); s_Options.Height = static_cast<int>(Number(At(w, 2))); return; }
        if (c == "scale") { s_Options.Scale = Number(At(w, 1)); return; }
        if (c == "map") { s_Options.MapId = static_cast<uint32_t>(Number(At(w, 1))); return; }
        if (c == "setup") { s_Group = At(w, 1); return; }
        if (c == "clock") { s_Clock = At(w, 1); return; }
        if (c == "due" || c == "started") { s_DueMacro = At(w, 1); s_DueSoon = c == "due"; return; }
        if (c == "setting") { s_Settings[At(w, 1)] = json::parse(At(w, 2)); return; }
        if (c == "buttonbox")
        {
            for (size_t i = 2; i < 6; i++) Number(At(w, i));
            s_ButtonBoxes.push_back(w);
            return;
        }
        if (c == "sound") { s_Sounds[At(w, 1)] = Number(At(w, 2)); return; }
        if (c == "file") // file "WHERE" "FILE"
        {
            if (At(w, 1).find("..") != std::string::npos || fs::u8path(w[1]).is_absolute()) Fail("Only into the addon's folder");
            s_Files[w[1]] = ReadFile(aScriptDir / fs::u8path(At(w, 2)));
            return;
        }
        if (c == "serve") { FakeNexus::Serve(At(w, 1), ReadFile(aScriptDir / fs::u8path(At(w, 2)))); return; }
        if (c == "maplist") { s_MapIds = json::parse(ReadFile(aScriptDir / fs::u8path(At(w, 1)))); return; }
        if (c == "savedkeys") { s_SavedKeys = true; return; }
        if (c == "nochatkey") { s_Options.ChatBound = false; return; }
        if (c == "opens") { s_Options.Opens = true; return; }
        if (c == "gamefolder") { s_WantsGameFolder = true; return; }
        if (c == "background")
        {
            s_BackgroundFile = ReadFile(aScriptDir / fs::u8path(At(w, 1)));
            return;
        }
        if (c == "load") return Load();
        if (!s_Loaded) Fail("`" + c + "` needs `load` first");

        size_t i = 1;
        if (c == "open" && At(w, 1) == "options") { s_OptionsOpen = true; Frames(8); }
        else if (c == "open" && w[1] == "iconmenu") { s_IconMenuWanted = true; Frames(8); }
        else if (c == "open")
        {
            static const std::map<std::string, const char*> binds = {{"library", "KB_CHATMSG_TOGGLE"}, {"menu", "KB_CHATMSG_QUICKMENU"}, {"settings", "KB_CHATMSG_SETTINGS"}};
            const auto it = binds.find(At(w, 1));
            if (it == binds.end()) Fail("Can't open " + w[1]);
            FakeNexus::Press(it->second);
            Frames(8);
        }
        else if (c == "place") // place "window" X Y [W H]
        {
            const float s = s_Options.Scale;
            const std::string name = FindWindow(At(w, 1))->Name;
            ImGui::SetWindowPos(name.c_str(), {Number(At(w, 2)) * s, Number(At(w, 3)) * s});
            if (w.size() > 4) ImGui::SetWindowSize(name.c_str(), {Number(At(w, 4)) * s, Number(At(w, 5)) * s});
            Frames(4);
        }
        else if (c == "move") MoveTo(Place(w, i));
        else if (c == "click" || c == "rightclick")
        {
            const int button = c == "click" ? 0 : 1;
            MoveTo(Place(w, i));
            Button(button, true);
            Button(button, false);
        }
        else if (c == "drop") Button(0, false);
        else if (c == "drag" || c == "hold") // hold: the button stays down until `drop`
        {
            const ImVec2 from = Place(w, i);
            if (At(w, i) != "to") Fail("drag needs `to`");
            const ImVec2 to = Place(w, ++i);
            MoveTo(from);
            Button(0, true);
            MoveTo({(from.x + to.x) * 0.5f, (from.y + to.y) * 0.5f});
            MoveTo(to);
            if (c == "drag") Button(0, false);
        }
        else if (c == "park") { s_Mouse = {-1000.0f, -1000.0f}; Frames(3); }
        else if (c == "pointer") s_Pointer = At(w, 1) == "on";
        else if (c == "playmark") { s_PlayMark = true; Frame(); }
        else if (c == "wheel") { ImGui::GetIO().MouseWheel = Number(At(w, 1)); Frame(); ImGui::GetIO().MouseWheel = 0.0f; Frames(3); }
        else if (c == "type") Type(At(w, 1));
        else if (c == "clipboard") FakeNexus::SetClipboard(ReadFile(aScriptDir / fs::u8path(At(w, 1))));
        else if (c == "typetime") // typetime SECONDS: the first full minute that's at least that far away, like "7:15 pm"
        {
            const std::time_t at = (std::time(nullptr) + static_cast<int>(Number(At(w, 1))) + 59) / 60 * 60;
            std::tm local{};
            localtime_s(&local, &at);
            char text[16];
            std::snprintf(text, sizeof(text), "%d:%02d %s", (local.tm_hour + 11) % 12 + 1, local.tm_min, local.tm_hour < 12 ? "am" : "pm");
            Type(text);
        }
        else if (c == "key") Key(At(w, 1));
        else if (c == "press") Press(At(w, 1));
        else if (c == "chat") // chat open, chat closed
        {
            if (At(w, 1) != "open" && w[1] != "closed") Fail("chat is `open` or `closed`");
            FakeNexus::ChatBox(w[1] == "open");
            Frames(4);
        }
        else if (c == "wait") Wait(static_cast<int>(Number(At(w, 1))));
        else if (c == "waitfor") // waitfor "text" SECONDS
        {
            ScreenText::Place p;
            const auto until = Clock::now() + std::chrono::seconds(static_cast<int>(Number(At(w, 2))));
            while (!ScreenText::Find(w[1], "", 0, true, false, p, true))
            {
                if (Clock::now() > until) Fail("\"" + w[1] + "\" never came");
                Frame();
            }
        }
        else if (c == "expect" || c == "never")
        {
            ScreenText::Place p;
            if (ScreenText::Find(At(w, 1), "", 0, true, c == "never", p, true) != (c == "expect")) Fail("\"" + w[1] + (c == "expect" ? "\" isn't on the screen" : "\" is on the screen"));
        }
        else if (c == "caption") { s_Caption = w.size() > 1 ? w[1] : std::string(); Frame(); }
        else if (c == "shot") Shot(w);
        else if (c == "view") SetView(w);
        else if (c == "card") // card [icon] "TITLE" ["TEXT"...] [small "TEXT"], or card alone: away
        {
            s_Card = Card();
            if (w.size() > 1 && w[1] == "icon") { s_Card.Icon = true; i = 2; }
            for (; i < w.size(); ++i)
                if (w[i] == "small") s_Card.Small = At(w, ++i);
                else s_Card.Lines.push_back(w[i]);
            Frame();
        }
        else if (c == "record") // record FILE [WIDTH [smooth]]: both are for a GIF
        {
            if (s_Video.IsOpen()) Fail("The clip before this one needs `stop` first");
            if (w.size() > 3 && w[3] != "smooth") Fail("After the width only `smooth` can follow");
            s_VideoFile = s_Out / fs::u8path(At(w, 1));
            s_Video.Open(s_VideoFile.wstring(), s_Options.Width, s_Options.Height, kFps, w.size() > 2 ? static_cast<int>(Number(w[2])) : 960, w.size() > 3);
            s_Frames    = 0;
            s_Paused    = false;
            s_NextFrame = Clock::now();
        }
        else if (c == "pause" || c == "resume")
        {
            if (!s_Video.IsOpen()) Fail("`" + c + "` needs `record` first");
            s_Paused = c == "pause";
        }
        else if (c == "stop")
        {
            if (!s_Video.IsOpen()) Fail("`stop` needs `record` first");
            s_Video.Close();
            s_View = View();
            std::printf("  clip: %.1f seconds\n", static_cast<double>(s_Frames) / kFps);
        }
        else if (c == "texts") // to write a script with
        {
            for (const ScreenText::Run& r : ScreenText::Read())
                std::printf("  %5.0f %5.0f  %-40s  [%s]\n", r.Starts.front() / s_Options.Scale, r.Top / s_Options.Scale, r.Text.c_str(), r.Window.c_str());
            std::printf("  keyboard: item %08x in %s\n", GImGui->ActiveId, GImGui->ActiveIdWindow ? GImGui->ActiveIdWindow->Name : "no window");
            for (const ImGuiWindow* x : GImGui->Windows)
                if (Shown(x) && !(x->Flags & ImGuiWindowFlags_ChildWindow))
                    std::printf("  window %s: %.0f %.0f %.0f %.0f\n", x->Name, x->Pos.x / s_Options.Scale, x->Pos.y / s_Options.Scale, x->Size.x / s_Options.Scale, x->Size.y / s_Options.Scale);
        }
        else Fail("Unknown command " + c);
    }

    // A crash (the addon's, or ours): where, by name, so it's never silent.
    LONG WINAPI Crashed(EXCEPTION_POINTERS* aWhat)
    {
        std::printf("CRASHED (0x%08lx) at:\n", aWhat->ExceptionRecord->ExceptionCode);
        const HANDLE process = GetCurrentProcess();
        SymSetOptions(SYMOPT_LOAD_LINES | SYMOPT_UNDNAME | SYMOPT_FAIL_CRITICAL_ERRORS);
        SymInitialize(process, (s_Options.Addon.parent_path().u8string()).c_str(), TRUE);
        void* frames[40];
        const USHORT count = CaptureStackBackTrace(0, IM_ARRAYSIZE(frames), frames, nullptr);
        for (USHORT i = 0; i < count; ++i)
        {
            alignas(SYMBOL_INFO) char room[sizeof(SYMBOL_INFO) + 256] = {};
            auto* symbol = reinterpret_cast<SYMBOL_INFO*>(room);
            symbol->SizeOfStruct = sizeof(SYMBOL_INFO);
            symbol->MaxNameLen   = 255;
            IMAGEHLP_LINE64 line{};
            line.SizeOfStruct = sizeof(line);
            DWORD column = 0;
            const auto at = reinterpret_cast<DWORD64>(frames[i]);
            const bool named = SymFromAddr(process, at, nullptr, symbol) != FALSE;
            const bool lined = SymGetLineFromAddr64(process, at, &column, &line) != FALSE;
            HMODULE module = nullptr;
            char    file[MAX_PATH] = "?";
            GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT, static_cast<const char*>(frames[i]), &module);
            if (module) GetModuleFileNameA(module, file, MAX_PATH);
            const char* name = std::strrchr(file, '\\');
            std::printf("  %s+%llx %s (%s:%lu)\n", name ? name + 1 : file, at - reinterpret_cast<DWORD64>(module), named ? symbol->Name : "?",
                        lined ? line.FileName : "?", lined ? line.LineNumber : 0UL);
        }
        TerminateProcess(process, 3);
        return EXCEPTION_EXECUTE_HANDLER;
    }
}

int wmain(int argc, wchar_t** argv)
{
    SetConsoleOutputCP(CP_UTF8);
    std::setvbuf(stdout, nullptr, _IONBF, 0);
    SetUnhandledExceptionFilter(Crashed);
    if (argc != 6)
    {
        std::printf("Usage: DocPictures.exe <script> <addon dll> <nexus dll> <work folder> <output folder>\n");
        return 2;
    }
    const fs::path script = fs::absolute(argv[1]);
    int  line = 0;
    int  code = 0;
    try
    {
        s_Options.Addon = fs::absolute(argv[2]);
        s_Options.Nexus = fs::absolute(argv[3]);
        s_Work = fs::absolute(argv[4]);
        s_Out  = fs::absolute(argv[5]);
        fs::create_directories(s_Work);
        fs::create_directories(s_Out);

        ImGui::CreateContext();
        ImGuiIO& io    = ImGui::GetIO();
        io.IniFilename = nullptr;
        const int keys[][2] = {{ImGuiKey_Tab, VK_TAB}, {ImGuiKey_LeftArrow, VK_LEFT}, {ImGuiKey_RightArrow, VK_RIGHT}, {ImGuiKey_UpArrow, VK_UP},
                               {ImGuiKey_DownArrow, VK_DOWN}, {ImGuiKey_PageUp, VK_PRIOR}, {ImGuiKey_PageDown, VK_NEXT}, {ImGuiKey_Home, VK_HOME},
                               {ImGuiKey_End, VK_END}, {ImGuiKey_Insert, VK_INSERT}, {ImGuiKey_Delete, VK_DELETE}, {ImGuiKey_Backspace, VK_BACK},
                               {ImGuiKey_Space, VK_SPACE}, {ImGuiKey_Enter, VK_RETURN}, {ImGuiKey_Escape, VK_ESCAPE}, {ImGuiKey_KeyPadEnter, VK_RETURN},
                               {ImGuiKey_A, 'A'}, {ImGuiKey_C, 'C'}, {ImGuiKey_V, 'V'}, {ImGuiKey_X, 'X'}, {ImGuiKey_Y, 'Y'}, {ImGuiKey_Z, 'Z'}};
        for (const auto& k : keys) io.KeyMap[k[0]] = k[1];

        std::ifstream in(script);
        if (!in) Fail("Can't read the script");
        std::vector<Words> lines;
        for (std::string text; std::getline(in, text);)
        {
            ++line;
            if (!text.empty() && text.back() == '\r') text.pop_back();
            lines.push_back(Split(text));
        }
        // What it made the time before goes first: if it fails now, an old picture mustn't pass for a new one.
        fs::remove(s_Out / fs::u8path(script.stem().u8string() + "_failed.png"));
        for (const Words& w : lines)
            if (!w.empty() && w[0] == "card") s_Options.Title = true;
        for (const Words& w : lines)
            if (w.size() > 1 && (w[0] == "shot" || w[0] == "record")) fs::remove(s_Out / fs::u8path(w[1]));
        line = 0;
        for (const Words& w : lines)
        {
            ++line;
            if (!w.empty()) Run(w, script.parent_path());
        }
        if (s_Video.IsOpen()) Fail("The script ended without `stop`");
    }
    catch (const std::exception& e)
    {
        std::printf("FAILED, %s line %d: %s\n", script.filename().u8string().c_str(), line, e.what());
        code = 1;
        if (s_Video.IsOpen()) // half a clip is no use
        {
            try { s_Video.Close(); } catch (const std::exception&) {}
            std::error_code ignored;
            fs::remove(s_VideoFile, ignored);
        }
        if (s_Loaded)
            try { SavePicture(script.stem().u8string() + "_failed.png", {0, 0}, ImGui::GetIO().DisplaySize); }
            catch (const std::exception&) {}
    }
    try
    {
        FakeNexus::Unload();
        DeleteGameFolder();
        if (s_Loaded) Renderer::Stop();
    }
    catch (const std::exception& e)
    {
        std::printf("FAILED while closing: %s\n", e.what());
        code = 1;
    }
    return code;
}
