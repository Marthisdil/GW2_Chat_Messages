// SPDX-License-Identifier: LGPL-3.0-only
#include "ScreenshotMode.h"

// Only in builds made on the owner's PC, and the unit tests (ScreenshotMode.h).
#if defined(CHATMSG_PERF_RECORDER) || defined(CHATMSG_UNIT_TESTS)

#include <algorithm>
#include <cwctype>
#include <initializer_list>

#include "Advanced.h"
#include "Backups.h"
#include "ChainSteps.h"
#include "CharPicker.h"
#include "ChatWait.h"
#include "EditorLayout.h"
#include "Examples.h"
#include "Hotkey.h"
#include "LibraryOrder.h"
#include "LinkSync.h"
#include "Localization.h"
#include "OnScreenButtons.h"
#include "PieTheme.h"
#include "QuickLists.h"
#include "QuickWindow.h"
#include "ReleaseNotes.h"
#include "ScheduleBoxes.h"
#include "SettingsFile.h"
#include "TextSize.h"
#include "Welcome.h"

namespace fs = std::filesystem;

namespace ScreenshotMode
{
    const char kMarker[] = "CHATMSG-SCREENSHOT-MODE: built locally";

    namespace
    {
        using MacroTree::EChannel;
        using MacroTree::Line;
        using MacroTree::Node;
        using MacroTree::Tree;
        using nlohmann::json;

        constexpr int    kMaxCoord  = 32767; // ImGui keeps window places as 16-bit numbers
        constexpr size_t kMaxPlaces = 64;

        // The titles of the groups the code names. The tests check them against the real list.
        constexpr const char* kFirstRun  = "1. First run and updates";
        constexpr const char* kLibrary   = "2. The library window";
        constexpr const char* kEditor    = "3. The macro editor";
        constexpr const char* kEditorAdv = "4. The macro editor with Advanced options on";
        constexpr const char* kSending   = "5. Sending in game";
        constexpr const char* kQuickMenu = "6. The quick menu";
        constexpr const char* kExchange  = "7. Import and export";
        constexpr const char* kOptions   = "8. The options page in Nexus";
        constexpr const char* kLanguage  = "9. Another language";
        constexpr const char* kPieUi     = "10. Pie UI's colours";

        constexpr int kDivinitysReach = 18;

        bool Is(const GroupSetup& aGroup, const char* aTitle) { return std::string(aGroup.Title) == aTitle; }

        bool ReadCoord(const json& aObj, const char* aKey, int aMin, int& aOut)
        {
            const auto it = aObj.find(aKey);
            if (it == aObj.end() || !it->is_number_integer()) return false;
            const int64_t v = it->is_number_unsigned() ? static_cast<int64_t>(std::min<uint64_t>(it->get<uint64_t>(), kMaxCoord + 1ull))
                                                       : it->get<int64_t>();
            if (v < aMin || v > kMaxCoord) return false;
            aOut = static_cast<int>(v);
            return true;
        }

        std::wstring Folded(const fs::path& aPart)
        {
            std::wstring s = aPart.wstring();
            for (wchar_t& c : s) c = static_cast<wchar_t>(std::towlower(c));
            return s;
        }

        std::vector<std::wstring> Parts(const fs::path& aPath)
        {
            std::vector<std::wstring> out;
            for (const fs::path& p : aPath.lexically_normal())
                if (!p.empty()) out.push_back(Folded(p)); // a trailing slash gives an empty last part
            return out;
        }
    }

    // --- The switch ----------------------------------------------------------------------------

    Switch ParseSwitch(const std::string& aText)
    {
        json j;
        if (aText.size() > kMaxSwitchFile || !SettingsFile::Parse(aText, j)) return {};
        const auto format = j.find("format");
        if (format == j.end() || !format->is_number_integer() || *format != kFormat) return {};
        const auto mode = j.find("mode");
        if (mode == j.end() || !mode->is_string()) return {};
        Switch s;
        if (*mode == "on") s.Mode = EMode::On;
        else if (*mode == "running") s.Mode = EMode::Running;
        else if (*mode == "back") s.Mode = EMode::Back;
        else return {};
        const auto windows = j.find("windows");
        if (windows == j.end() || !windows->is_array()) return s;
        for (const json& w : *windows)
        {
            if (s.Places.size() >= kMaxPlaces) break;
            if (!w.is_object()) continue;
            const auto name = w.find("name");
            if (name == w.end() || !name->is_string()) continue;
            Place p;
            for (const Window& known : Windows())
                if (*name == known.Name) p.Window = known.Name;
            if (p.Window.empty()) continue;
            // A place that isn't whole counts as none: never half of one.
            p.Known = ReadCoord(w, "x", -kMaxCoord, p.X) && ReadCoord(w, "y", -kMaxCoord, p.Y) &&
                      ReadCoord(w, "w", 1, p.W) && ReadCoord(w, "h", 1, p.H);
            s.Places.push_back(std::move(p));
        }
        return s;
    }

    std::string SwitchText(const Switch& aSwitch)
    {
        json j;
        j["format"] = kFormat;
        j["mode"]   = aSwitch.Mode == EMode::On        ? "on"
                      : aSwitch.Mode == EMode::Running ? "running"
                      : aSwitch.Mode == EMode::Back    ? "back"
                                                       : "off";
        j["windows"] = json::array();
        for (const Place& p : aSwitch.Places)
        {
            json w{{"name", p.Window}};
            if (p.Known)
            {
                w["x"] = p.X;
                w["y"] = p.Y;
                w["w"] = p.W;
                w["h"] = p.H;
            }
            j["windows"].push_back(std::move(w));
        }
        return j.dump(2, ' ', false, json::error_handler_t::replace);
    }

    Start Decide(EMode aSaved, bool aDemoUsable)
    {
        switch (aSaved)
        {
        case EMode::On:
            if (aDemoUsable) return {true, EMode::Running, ENote::None};
            return {false, EMode::Back, ENote::NoDemo};
        case EMode::Running: return {false, EMode::Back, ENote::NotEnded};
        case EMode::Back:    return {false, EMode::Back, ENote::None};
        case EMode::Off:     break;
        }
        return {};
    }

    EMode AfterUnload(EMode aMode) { return aMode == EMode::Running ? EMode::On : aMode; }

    bool DemoUsable(const std::string& aLibrary, const std::string& aSettings)
    {
        json settings;
        if (!SettingsFile::Parse(aSettings, settings)) return false;
        json library;
        if (!SettingsFile::Parse(aLibrary, library)) return false;
        Tree tree;
        return tree.FromJson(library) && !tree.FromNewerVersion();
    }

    bool MayWrite(const fs::path& aHome, const fs::path& aTarget)
    {
        if (aHome.empty() || !aTarget.is_absolute()) return false;
        const std::vector<std::wstring> home = Parts(aHome), target = Parts(aTarget);
        if (target.size() < home.size() || !std::equal(home.begin(), home.end(), target.begin())) return true; // outside
        const size_t inside = target.size() - home.size();
        if (inside == 0) return false;
        const std::wstring& first = target[home.size()];
        if (inside > 1) return first == Folded(fs::path(kDemoFolder));
        for (const char* name : {"checklist.json", "checklist_report.txt", kSwitchFile})
            if (first == Folded(fs::path(name))) return true;
        return false;
    }

    // --- Windows -------------------------------------------------------------------------------

    const std::vector<Window>& Windows()
    {
        static const std::vector<Window> s_Windows = {
            {kLibraryWindow, 820.0f, 500.0f},        {kSettingsWindow, 620.0f, 640.0f},
            {kExportWindow, 520.0f, 560.0f},         {kImportWindow, 640.0f, 600.0f},
            {kMoveToWindow, 420.0f, 460.0f},         {kSendLogWindow, 640.0f, 380.0f},
            {"###chatmsg_tests", 620.0f, 700.0f},    {"###chatmsg_shots", 560.0f, 640.0f},
            {"###chatmsg_charlab", 600.0f, 700.0f},  {"###chatmsg_chatwait", 0.0f, 0.0f}, // sizes itself
            {kReportWindow, 560.0f, 640.0f},          {"###chatmsg_packs", 760.0f, 560.0f},
            {"###chatmsg_packupdate", 660.0f, 480.0f}, {"###chatmsg_packshare", 540.0f, 560.0f},
        };
        return s_Windows;
    }

    Box Fit(const Box& aDesign, float aScale, float aScreenW, float aScreenH)
    {
        const float scale = aScale > 0.0f ? aScale : 1.0f;
        Box b{aDesign.X * scale, aDesign.Y * scale, aDesign.W * scale, aDesign.H * scale};
        if (aScreenW > 0.0f)
        {
            b.W = std::min(b.W, aScreenW * 0.9f);
            b.X = std::max(0.0f, std::min(b.X, aScreenW - b.W));
        }
        if (aScreenH > 0.0f)
        {
            b.H = std::min(b.H, aScreenH * 0.9f);
            b.Y = std::max(0.0f, std::min(b.Y, aScreenH - b.H));
        }
        return b;
    }

    // --- The groups' set-ups -------------------------------------------------------------------

    const std::vector<GroupSetup>& Groups()
    {
        // Side by side on a 1920 x 1080 screen; on a smaller one Fit moves them over each other.
        static const Box kMain{40.0f, 60.0f, 960.0f, 700.0f};
        static const Box kBeside{1020.0f, 60.0f, 640.0f, 640.0f};
        static const std::vector<GroupSetup> s_Groups = {
            {kFirstRun, false, "en",
             "The library is the Examples alone, with the welcome in front. What's new opens once you've answered it: "
             "the newest release's notes, whatever this build's version.",
             {{kLibraryWindow, kMain, true}}},
            {kLibrary, false, "en",
             "Arrange the library by hand and channel tags are off: tick them (gear > Library) for the rows that ask for "
             "it. The macro to move into a chain or to Scheduled is Ready check (tick its on-screen button first). Take "
             "text-size.png last.",
             {{kLibraryWindow, kMain, true}, {kSettingsWindow, kBeside, false}, {kMoveToWindow, {1020.0f, 60.0f, 420.0f, 460.0f}, false}}},
            {kEditor, false, "en",
             "Boss pull is the macro for most rows; Greetings has the random line, Guild ad the long line and Stars the "
             "special characters: its icon opens their window, with some already in Recent. Ctrl+F1 is on both Boss pull and Stack up, so it sends nothing. The game keys pop-up shows "
             "again at the first Set... Save your bindings in the game for the key rows.",
             {{kLibraryWindow, kMain, true}}},
            {kEditorAdv, true, "en",
             "Boss pull is linked to demo\\links\\Boss pull.txt, with a 10 s cooldown. Its hotkey, Ctrl+F1, sends it for "
             "real. Untick Advanced options for advanced-off-macro.png.",
             {{kLibraryWindow, kMain, true}, {kSettingsWindow, kBeside, false}}},
            {kQuickMenu, false, "en",
             "Set a key for the quick menu in Nexus. Stand on the map each row names. The example chain is on step 2: use "
             "Next for the last-step picture. The buttons are on the right of the screen, the scheduled macros' boxes left "
             "of them. For scheduled-box-due.png set Squad advert to every 1 minute (it sends for real, to map chat: "
             "change its line's channel to Party first).",
             {{kLibraryWindow, kMain, false}}},
            {kExchange, true, "en",
             "Untick Advanced options for import-blish.png. The Import window's files go in demo\\imports (in-game check J10).",
             {{kLibraryWindow, kMain, true}, {kExportWindow, {1020.0f, 60.0f, 520.0f, 620.0f}, false},
              {kImportWindow, {1020.0f, 60.0f, 720.0f, 760.0f}, false}}},
            {kOptions, false, "en",
             "Tick Advanced options for options-map-list.png and clear-clipboard-setting.png. A language file of your own "
             "goes in demo\\localization. Open Nexus' options by hand.",
             {{kLibraryWindow, kMain, true}, {kSettingsWindow, {1020.0f, 60.0f, 640.0f, 480.0f}, true}}},
            {kLanguage, false, "de", "Set up another group (or pick English) to go back to English.",
             {{kLibraryWindow, kMain, true}}},
        };
        return s_Groups;
    }

    const GroupSetup* FindGroup(const std::string& aTitle)
    {
        for (const GroupSetup& g : Groups())
            if (aTitle == g.Title) return &g;
        return nullptr;
    }

    bool ByHandGroup(const std::string& aTitle) { return aTitle == kSending || aTitle == kPieUi; }
    bool WantsBackups(const GroupSetup& aGroup) { return Is(aGroup, kOptions); }
    bool WantsNotes(const GroupSetup& aGroup) { return Is(aGroup, kFirstRun); }

    // --- The demo library ----------------------------------------------------------------------

    namespace
    {
        // A made-up whisper recipient: no character can have a digit in its name.
        constexpr const char* kWhisperTo = "Guild Friend 1";

        struct Ids
        {
            uint64_t BossPull = 0, StackUp = 0, ReadyCheck = 0, GuildHello = 0, Missions = 0, Greetings = 0;
            uint64_t SiegeUp = 0, Raids = 0, Rally = 0, Tonight = 0, Advert = 0, Formups = 0, FormupStep = 0, Tarir = 0, TarirStep = 0;
        };

        Node* Folder(Tree& aTree, Node* aParent, const char* aName, const char* aColour, bool aOpen)
        {
            Node* f = aTree.AddFolder(aParent, aName).Target;
            f->Colour   = aColour;
            f->Expanded = aOpen;
            return f;
        }

        Node* Macro(Tree& aTree, Node* aParent, const char* aName, std::initializer_list<Line> aLines)
        {
            Node* m = aTree.AddMacro(aParent, aName).Target;
            m->Lines.assign(aLines);
            return m;
        }

        Line To(EChannel aChannel, const char* aText) { return Line{aChannel, aText, "", false}; }
        Line Broadcast(const char* aText) { return Line{EChannel::Squad, aText, "", true}; }

        Node* ByName(Node& aFolder, const char* aName)
        {
            for (const auto& c : aFolder.Children)
            {
                if (c->Name == aName) return c.get();
                if (c->IsFolder())
                    if (Node* n = ByName(*c, aName)) return n;
            }
            return nullptr;
        }

        // The names docs/screenshots.md uses. A few dozen macros at most, all made up.
        Ids FillLibrary(Tree& t, bool aSharedHotkey, std::time_t aNow)
        {
            Ids ids;
            Node* raids = Folder(t, nullptr, "Raids", "red", true);
            Node* wing  = Folder(t, raids, "Wing 3", "", true);
            ids.Raids   = raids->Id;
            raids->Favourite = true;

            Node* pull = Macro(t, wing, "Boss pull",
                               {To(EChannel::Say, "Pulling the boss, stack behind it!"),
                                Line{EChannel::Whisper, "Can you take the first special action?", kWhisperTo, false},
                                Broadcast("Pull in 5 seconds, it's {time}. Stack on the tag!"),
                                To(EChannel::Party, "Food and utility on, please. The first group takes the left side, the second "
                                                    "group the right side. Break bar at 80, 60 and 40 percent: save your control "
                                                    "skills for it.")});
            pull->GameModes = MacroTree::GM_PvE;
            pull->MapIds    = {Examples::kLionsArchMapId, kDivinitysReach, Examples::kAuricBasinMapId};
            pull->Hotkey    = Hotkey::FromString("Ctrl+F1");
            pull->Favourite = true;
            pull->Note      = "Before each boss\nNeeds commander tag";
            ids.BossPull    = pull->Id;

            Node* ready = Macro(t, wing, "Ready check", {To(EChannel::Party, "Ready? Type 1 when you are.")});
            ready->Hotkey    = Hotkey::FromString("Ctrl+F3");
            ready->Favourite = true;
            ready->Note      = "Ask before every pull";
            ids.ReadyCheck   = ready->Id;

            Node* stack = Macro(t, raids, "Stack up", {To(EChannel::Party, "Stack on me, please.")});
            if (aSharedHotkey) stack->Hotkey = Hotkey::FromString("Ctrl+F1");
            ids.StackUp = stack->Id;

            Node* wvw  = Folder(t, nullptr, "WvW", "green", false);
            Node* roam = Folder(t, wvw, "Roaming", "", true);
            roam->GameModes = MacroTree::GM_WvW;
            Node* siege = Macro(t, roam, "Siege up", {To(EChannel::Team, "Enemy siege at the north gate.")});
            siege->Favourite = true;
            ids.SiegeUp      = siege->Id;
            Macro(t, wvw, "Supply check", {To(EChannel::Squad, "Supply check: who has 10 or more?")});

            Node* guild = Folder(t, nullptr, "Guild", "blue", false);
            Node* hello = Macro(t, guild, "Guild hello", {To(EChannel::Guild, "Hello everyone!")});
            hello->Favourite = true;
            ids.GuildHello   = hello->Id;
            ids.Missions = Macro(t, guild, "Guild missions", {To(EChannel::Guild, "Guild missions start in 10 minutes."),
                                                              To(EChannel::Say, "Guild missions soon, join us!")})->Id;
            Node* greet = Macro(t, guild, "Greetings", {To(EChannel::Say, "Hi there!"), To(EChannel::Say, "Good evening, all."),
                                                        To(EChannel::Say, "Welcome! Nice to see you.")});
            greet->RandomLine = true;
            ids.Greetings     = greet->Id;
            Macro(t, guild, "Guild ad", {To(EChannel::Map, "Our guild is looking for friendly players of every level. We run guild missions "
                                                           "on Sunday, raids on Tuesday and Thursday and world bosses whenever someone "
                                                           "feels like it. No requirements, just be nice. Whisper me for an invite!")});
            Macro(t, guild, "Stars", {To(EChannel::Say, "\xE2\x98\x85 ready \xE2\x99\xA5 \xE2\x86\x92"), To(EChannel::Say, "sun \xE2\x98\x80")});

            Node* la = Folder(t, nullptr, "LA", "", false);
            la->MapIds = {Examples::kLionsArchMapId};
            Macro(t, la, "Fractal run", {To(EChannel::Map, "Fractal run forming, two places left. Whisper me!")});
            Macro(t, la, "Whisper a guildmate", {Line{EChannel::Whisper, "Are you coming tonight?", kWhisperTo, false}});

            // Two items for the bin's pictures, one a folder.
            Node* oldFolder = Folder(t, nullptr, "Old raid notes", "", false);
            Macro(t, oldFolder, "Old pull", {To(EChannel::Party, "Pull!")});
            Node* oldMacro = Macro(t, guild, "Old guild ad", {To(EChannel::Map, "Join our guild!")});
            t.MoveToTrash(*oldFolder, MacroTree::UtcStamp(aNow - 2 * 24 * 3600));
            t.MoveToTrash(*oldMacro, MacroTree::UtcStamp(aNow - 3600));

            Node* trains = t.AddFolder(&t.Chains(), "Meta trains").Target;
            trains->Expanded = true;
            Node* formups = t.AddChain(trains, "Meta formups").Target;
            formups->Expanded = true;
            ids.Formups = formups->Id;
            Macro(t, formups, "Train starts", {To(EChannel::Squad, "The meta train starts in 10 minutes.")});
            ids.FormupStep = Macro(t, formups, "Auric Basin", {To(EChannel::Squad, "First stop: Auric Basin, at the camp.")})->Id;
            Node* reef = Macro(t, formups, "Lion's Arch break", {To(EChannel::Party, "Five minutes' break in Lion's Arch.")});
            reef->MapIds = {Examples::kLionsArchMapId};
            Macro(t, formups, "Thanks", {To(EChannel::Squad, "That was the last one. Thanks, everyone!")});
            Node* instructions = t.AddChain(trains, "Instructions").Target;
            instructions->Expanded = false;
            instructions->Note     = "Starts at 01:00, 03:00, 05:00 UTC\nBring a commander tag";
            Macro(t, instructions, "Groups", {To(EChannel::Squad, "Please join a subgroup, five players in each.")});
            Macro(t, instructions, "Boons", {To(EChannel::Squad, "Each subgroup needs quickness and alacrity.")});
            Macro(t, instructions, "Break bars", {To(EChannel::Squad, "Save your control skills for the break bars.")});

            // One of each kind of schedule, two in a folder.
            Node* evenings = t.AddFolder(&t.Scheduled(), "Guild evenings").Target;
            evenings->Colour   = "purple";
            evenings->Expanded = true;
            t.Scheduled().Expanded = true;
            Node* rally = Macro(t, evenings, "Guild rally", {To(EChannel::Guild, "Rally at the guild hall, everyone is welcome!")});
            rally->Schedule.Kind    = Schedule::EKind::Every;
            rally->Schedule.Hours   = true;
            rally->Schedule.From    = 19 * 60 + 30;
            rally->Schedule.To      = 22 * 60;
            rally->Schedule.Days    = Schedule::EDays::Chosen;
            rally->Schedule.DayMask = Schedule::D_Mon | Schedule::D_Thu;
            rally->Schedule.Times   = 10;
            ids.Rally = rally->Id;
            Node* missions = Macro(t, evenings, "Missions tonight", {To(EChannel::Guild, "Guild missions start in 15 minutes.")});
            missions->Schedule.Kind = Schedule::EKind::At;
            missions->Schedule.At   = 19 * 60 + 15;
            ids.Tonight = missions->Id;
            ids.Advert  = Macro(t, &t.Scheduled(), "Squad advert", {To(EChannel::Map, "Open squad for the world bosses, join in!")})->Id; // every 15 minutes

            // A schedule chain: an evening in WvW, the last stage with the message of the one before.
            Node* evening = t.AddSeries(&t.ScheduleChains(), "WvW rally").Target;
            evening->Expanded      = true;
            evening->Start.Kind    = ScheduleChain::EStart::At;
            evening->Start.At      = 19 * 60 + 45;
            evening->Start.Days    = Schedule::EDays::Chosen;
            evening->Start.DayMask = Schedule::D_Tue | Schedule::D_Thu;
            const auto stage = [](Node* aStage, int aEveryMin, int aTimes) {
                aStage->Stage.Set      = true;
                aStage->Stage.EveryMin = aEveryMin;
                aStage->Stage.Times    = aTimes;
                return aStage;
            };
            stage(Macro(t, evening, "Form Up", {To(EChannel::Guild, "WvW tonight: we form up now and start at 8. Join the squad!")}), 3, 6);
            stage(Macro(t, evening, "1st Hour", {To(EChannel::Guild, "We're out in WvW with a full squad. Come and join us!"),
                                                 To(EChannel::Team, "Our squad is open, everyone is welcome.")}), 10, 6);
            t.SetSameMessage(*stage(Macro(t, evening, "2nd Hour", {}), 15, 2), true);

            t.Pin(ids.ReadyCheck);
            t.Pin(ids.GuildHello);
            t.Pin(ids.SiegeUp);
            return ids;
        }
    }

    Demo Build(const GroupSetup& aGroup, float aScreenW, float aScreenH, std::time_t aNow)
    {
        Demo d;
        const bool first  = Is(aGroup, kFirstRun);
        const bool linked = Is(aGroup, kEditorAdv) || Is(aGroup, kOptions);
        const bool menu   = Is(aGroup, kQuickMenu);

        Node* examples = Examples::Add(d.Library);
        if (examples) examples->Expanded = first || Is(aGroup, kLibrary);
        Node* twoChannels = examples ? ByName(*examples, TR("Two channels")) : nullptr;
        Ids ids;
        if (!first)
        {
            ids = FillLibrary(d.Library, Is(aGroup, kEditor), aNow);
            if (twoChannels) twoChannels->Note = "A quick hello to everyone nearby.";
        }
        for (const auto& c : d.Library.Chains().Children)
            if (c->IsChain() && c->Children.size() > 1) // the example chain, on its second step
            {
                ids.Tarir     = c->Id;
                ids.TarirStep = c->Children[1]->Id;
            }

        if (first || Is(aGroup, kLibrary)) d.Selected = twoChannels ? twoChannels->Id : 0;
        else d.Selected = ids.BossPull;

        if (linked)
        {
            Node* pull = d.Library.Find(ids.BossPull);
            pull->LinkFile    = "Boss pull.txt";
            pull->CooldownSec = 10;
            d.LinkFile = pull->LinkFile;
            d.LinkText = LinkSync::FileText(pull->Lines);
        }

        OnScreenButtons::List buttons;
        QuickLists::Recent    recent;
        ChainSteps::Positions steps;
        const auto stepTo = [&](uint64_t aChain, uint64_t aMacro, int aStep) {
            if (aChain == 0) return;
            ChainSteps::Pos p;
            p.Macro = aMacro;
            p.Step  = aStep;
            steps.Set(aChain, p);
        };
        if (!first)
        {
            stepTo(ids.Tarir, ids.TarirStep, 1);
            stepTo(ids.Formups, ids.FormupStep, 1);
            for (const uint64_t id : {ids.Greetings, ids.Missions, ids.StackUp}) recent.Sent(id);
        }
        if (menu)
        {
            float y = 0.12f; // a column on the right, clear of the library and the game's chat
            for (const uint64_t id : {ids.BossPull, ids.ReadyCheck, ids.SiegeUp, ids.Raids, ids.Tarir, ids.Formups})
            {
                if (id == 0) continue;
                buttons.SetShown(id, true);
                buttons.SetPlace(id, QuickWindow::SpotFor({aScreenW * 0.6f, aScreenH * y}, {aScreenW, aScreenH}));
                y += id == ids.Tarir ? 0.16f : 0.07f; // a chain's window is taller
            }
            buttons.SetLocked(ids.ReadyCheck, true);
        }
        // The scheduled macros' boxes, left of the buttons. Without a day saved, each opens as if just
        // opened by hand, whatever the date.
        json boxes = json::array();
        if (menu)
        {
            ScheduleBoxes::List open([](int64_t) { return int64_t{0}; });
            float y = 0.12f;
            for (const uint64_t id : {ids.Advert, ids.Tonight, ids.Rally})
            {
                const Node* n = d.Library.Find(id);
                if (!n) continue;
                open.Open(id, n->Schedule, {static_cast<int64_t>(aNow), 0.0}, 0);
                open.SetPlace(id, QuickWindow::SpotFor({aScreenW * 0.36f, aScreenH * y}, {aScreenW, aScreenH}));
                y += 0.16f;
            }
            boxes = open.ToJson();
            for (json& b : boxes) b.erase("day");
        }

        EditorLayout::Sections sections;
        sections.Where    = !Is(aGroup, kEditorAdv);
        sections.Hotkey   = true;
        sections.Note     = Is(aGroup, kEditor);
        sections.Advanced = Is(aGroup, kEditorAdv);

        Backups::Settings backups;
        backups.Enabled = WantsBackups(aGroup);

        // Every group writes every key, so nothing is left over from the group set up before.
        json& s = d.Settings;
        s = json::object();
        s[Advanced::kSetting]               = aGroup.Advanced;
        s[Advanced::kClearSetting]          = false;
        s[LibraryOrder::kSetting]           = false;
        s["channel_tags"]                   = false;
        s["active_only"]                    = false;
        s["trash_bin"]                      = true;
        s["text_size"]                      = TextSize::Key(TextSize::kStart);
        s["language"]                       = aGroup.Language;
        s[Localization::kOwnFilesSetting]   = false;
        s[PieTheme::kSetting]               = false;
        s[ChatWait::kSetting]               = Is(aGroup, kOptions); // chat-wait-setting.png shows it ticked
        s[ChatWait::kDelaySetting]          = 2;
        s[QuickWindow::kKeepOpenSetting]    = true;
        s[QuickWindow::kIdleSetting]        = 0;
        s[QuickWindow::kLockSetting]        = false;
        s[QuickWindow::kPosSetting]         = nullptr; // no spot yet: it opens at the pointer
        s["recent_count"]                   = QuickLists::kDefaultRecent;
        s["recently_sent"]                  = recent.ToJson();
        // For special-characters.png; every other group starts with none.
        CharPicker::Recent chars;
        if (Is(aGroup, kEditor))
            for (const uint32_t cp : {0x00A9u, 0x2192u, 0x266Au, 0x2660u, 0x2665u, 0x2605u}) chars.Picked(cp);
        s[CharPicker::kRecentSetting]       = chars.ToJson();
        s[OnScreenButtons::kSetting]        = buttons.ToJson();
        s[OnScreenButtons::kShownSetting]   = true;
        s[ScheduleBoxes::kSetting]          = std::move(boxes);
        s[ScheduleBoxes::kSeriesSetting]    = json::array(); // the schedule chain's box is closed
        s[Sound::kOnSetting]                = false;
        s[ChainSteps::kSetting]             = steps.ToJson();
        s[EditorLayout::kSetting]           = EditorLayout::ToJson(sections);
        s["backups"]                        = Backups::ToJson(backups);
        s["game_keys_asked"]                = !Is(aGroup, kEditor); // key-steps.png is the first ask
        s["examples_added"]                 = true;
        s[Welcome::kShownSetting]           = !first;
        s[Welcome::kPendingSetting]         = first;
        s[ReleaseNotes::kShowSetting]       = true;
        return d;
    }

    json SettingsOver(json aNow, const json& aSetup)
    {
        if (!aNow.is_object()) aNow = json::object();
        for (const auto& kv : aSetup.items()) aNow[kv.key()] = kv.value();
        return aNow;
    }

    std::vector<std::string> BackupNames(std::time_t aNow)
    {
        constexpr std::time_t kHour = 3600;
        return {Backups::FileName(Backups::EKind::Backup, aNow - 2 * kHour),
                Backups::FileName(Backups::EKind::Backup, aNow - 26 * kHour),
                Backups::FileName(Backups::EKind::Backup, aNow - 50 * kHour),
                Backups::FileName(Backups::EKind::Safety, aNow - 240 * kHour)};
    }
}

#endif
