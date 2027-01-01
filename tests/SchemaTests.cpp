// SPDX-License-Identifier: LGPL-3.0-only
// Keeps docs/macros.schema.json in step with the code: every field MacroTree saves is in the
// schema and the other way round, the limits and lists are the same, and files with every field
// set are written to build/tests/schema/, where tools/check_schema.ps1 (run after these tests)
// validates them. The schema's own checks (good and bad samples) are in that script.

#include <filesystem>
#include <fstream>
#include <regex>
#include <set>
#include <sstream>
#include <string>

#include <nlohmann/json.hpp>

#include "ChatLine.h"
#include "Cooldown.h"
#include "CustomColour.h"
#include "Examples.h"
#include "Exchange.h"
#include "FolderColours.h"
#include "Hotkey.h"
#include "MacroTree.h"
#include "Schedule.h"
#include "TestCheck.h"

using namespace MacroTree;
using nlohmann::json;
namespace fs = std::filesystem;

namespace
{
    using Names = std::set<std::string>;

    std::string ReadAll(const char* aPath)
    {
        std::ifstream f(aPath, std::ios::binary);
        std::stringstream ss;
        ss << f.rdbuf();
        return ss.str();
    }

    Names SetOf(const std::vector<std::string>& aList) { return {aList.begin(), aList.end()}; }

    // Adds the names in aSchema's "properties".
    void AddProperties(const json& aSchema, Names& aOut)
    {
        if (!aSchema.contains("properties")) return;
        for (auto it = aSchema["properties"].begin(); it != aSchema["properties"].end(); ++it) aOut.insert(it.key());
    }

    // Prints what differs: the CHECK alone wouldn't say which field was forgotten.
    bool Same(const char* aWhat, const Names& aCode, const Names& aSchema)
    {
        for (const std::string& n : aCode)
            if (!aSchema.count(n)) std::printf("  %s: \"%s\" is in the code but not in docs/macros.schema.json\n", aWhat, n.c_str());
        for (const std::string& n : aSchema)
            if (!aCode.count(n)) std::printf("  %s: \"%s\" is in docs/macros.schema.json but not in the code\n", aWhat, n.c_str());
        return aCode == aSchema;
    }

    void TestFields(const json& s)
    {
        const json& d = s["definitions"];
        const auto check = [](const char* aWhat, ESavedObject aObject, std::initializer_list<const json*> aSchemas)
        {
            Names in;
            for (const json* j : aSchemas) AddProperties(*j, in);
            CHECK(Same(aWhat, SetOf(SavedFields(aObject)), in));
        };
        check("file", ESavedObject::File, {&s});
        check("root", ESavedObject::Root, {&s["properties"]["root"]});
        check("chains", ESavedObject::Chains, {&s["properties"]["chains"]});
        check("item", ESavedObject::Item,
              {&d["item"], &d["folder"], &d["chainFolder"], &d["chain"], &d["macro"], &d["chainStep"], &d["libraryMacro"],
               &d["scheduledFolder"], &d["scheduledMacro"],
               &d["scheduleChainFolder"], &d["scheduleChain"], &d["scheduleStage"]});
        check("schedule chains", ESavedObject::ScheduleChains, {&s["properties"]["schedule_chains"]});
        check("stage", ESavedObject::Stage, {&d["stageTimer"]});
        check("start", ESavedObject::Start, {&d["scheduleStart"], &d["startTime"]});
        check("scheduled", ESavedObject::Scheduled, {&s["properties"]["scheduled"]});
        check("schedule", ESavedObject::Schedule, {&d["schedule"], &d["scheduleTimes"]});
        check("line", ESavedObject::Line, {&d["line"]});
        check("pack", ESavedObject::Pack, {&d["packMark"]});
        check("trash item", ESavedObject::TrashItem, {&d["trashEntry"]});
    }

    void TestLimitsAndLists(const json& s)
    {
        const json& d = s["definitions"];
        const json& item = d["item"]["properties"];
        const json& macro = d["macro"]["properties"];
        const json& line = d["line"]["properties"];
        CHECK(s["properties"]["format"]["maximum"] == kFormatVersion);
        CHECK(s["properties"]["pinned"]["maxItems"] == kMaxPinned);
        CHECK(item["name"]["maxLength"] == kMaxNameLength);
        CHECK(item["map_ids"]["maxItems"] == kMaxMapIds);
        CHECK(macro["lines"]["maxItems"] == kMaxLines);
        CHECK(macro["cooldown_sec"]["maximum"] == Cooldown::kMaxSec);
        CHECK(d["noteText"]["maxLength"] == kMaxNoteLength);
        const json& schedule = d["scheduleTimes"]["properties"];
        CHECK(schedule["every_min"]["minimum"] == Schedule::kMinEvery && schedule["every_min"]["maximum"] == Schedule::kMaxEvery);
        CHECK(schedule["times"]["minimum"] == Schedule::kMinTimes && schedule["times"]["maximum"] == Schedule::kMaxTimes);
        const json& timer = d["stageTimer"]["properties"];
        CHECK(timer["every_min"]["minimum"] == Schedule::kMinEvery && timer["every_min"]["maximum"] == Schedule::kMaxEvery);
        CHECK(timer["times"]["minimum"] == Schedule::kMinTimes && timer["times"]["maximum"] == Schedule::kMaxTimes);
        CHECK(d["scheduleChain"]["properties"]["children"]["maxItems"] == ScheduleChain::kMaxStages);
        CHECK(d["scheduleStart"]["properties"]["kind"]["pattern"] == d["schedule"]["properties"]["kind"]["pattern"]);
        const std::regex kind(d["schedule"]["properties"]["kind"]["pattern"].get<std::string>());
        CHECK(std::regex_match(std::string(Schedule::kMaxKindLen, 'a'), kind) && !std::regex_match(std::string(Schedule::kMaxKindLen + 1, 'a'), kind));
        const std::regex sound(d["soundName"]["pattern"].get<std::string>());
        Names sounds = {Sound::kOff, Sound::kDefault, Sound::kWindows, "file:horn.wav"};
        for (const Sound::WindowsSound& w : Sound::WindowsSounds()) sounds.insert(w.Id);
        CHECK(Same("sound", sounds, d["soundName"]["examples"].get<Names>()));
        CHECK(d["soundName"]["maxLength"] == std::string(Sound::kFilePrefix).size() + Sound::kMaxFileName);
        for (const Names& names : {sounds, Names{"file:a b.WAV", std::string(Sound::kMaxIdLen, 'a')}})
            for (const std::string& ok : names) CHECK(std::regex_match(ok, sound));
        for (const char* bad : {"", "Chimes", "file:.wav", "file:a.mp3", "file:..\\a.wav", "file:a/b.wav", "file:C:a.wav", "file:a\n.wav", "a b"})
            CHECK(!std::regex_match(std::string(bad), sound) && !Sound::ValidName(bad));
        CHECK(!std::regex_match(std::string(Sound::kMaxIdLen + 1, 'a'), sound));
        const std::regex clock(d["clockTime"]["pattern"].get<std::string>());
        for (int m = 0; m < Schedule::kDayMinutes; m++) CHECK(std::regex_match(Schedule::TimeToText(m), clock));
        for (const char* bad : {"24:00", "7:15", "07:60", "07:15 "}) CHECK(!std::regex_match(std::string(bad), clock));
        CHECK(line["channel"]["maxLength"] == kMaxChannelKeyLen);
        CHECK(line["whisper_to"]["maxLength"] == ChatLine::kMaxRecipientLength);

        Names channels, colours;
        for (size_t i = 0; i < static_cast<size_t>(EChannel::Count); i++) channels.insert(ChannelKey(static_cast<EChannel>(i)));
        CHECK(Same("channel", channels, d["knownChannel"]["enum"].get<Names>()));
        for (size_t i = 0; i < FolderColours::Count(); i++) colours.insert(FolderColours::Palette()[i].Key);
        colours.insert(CustomColour::KeyOf({0x3F, 0xA9, 0xF5}));
        CHECK(Same("colour", colours, item["colour"]["examples"].get<Names>()));

        // A library pack's id: the pattern can't say "no -v and digits at the end" for the addon, but
        // it must never refuse a valid one.
        const json& pack = d["packMark"]["properties"];
        CHECK(pack["version"]["maximum"] == PackMark::kMaxVersion);
        CHECK(pack["id"]["minLength"] == PackMark::kMinIdBytes && pack["id"]["maxLength"] == PackMark::kMaxIdBytes);
        const std::regex packId(pack["id"]["pattern"].get<std::string>());
        CHECK(std::regex_match(std::string("end-of-dragons-de"), packId) && std::regex_match(std::string("a1b"), packId));
        for (const char* bad : {"End", "-ab", "ab-", "a--b", "a b"}) CHECK(!std::regex_match(std::string(bad), packId));

        const std::regex note(d["noteText"]["pattern"].get<std::string>());
        std::string lines = "1";
        for (size_t i = 1; i < kMaxNoteLines; i++) lines += "\n1";
        CHECK(std::regex_match(lines, note) && !std::regex_match(lines + "\n1", note));

        const std::regex colour(item["colour"]["pattern"].get<std::string>());
        CHECK(std::regex_match(std::string(kMaxColourKeyLen, 'a'), colour));
        CHECK(!std::regex_match(std::string(kMaxColourKeyLen + 1, 'a'), colour));
        CHECK(std::regex_match(CustomColour::KeyOf({0x3F, 0xA9, 0xF5}), colour));

        // Every hotkey the addon can save.
        const std::regex hotkey(macro["hotkey"]["pattern"].get<std::string>());
        for (int key = 1; key < 0xFF; key++)
        {
            Hotkey::Combo c;
            c.Key = static_cast<uint16_t>(key);
            CHECK(std::regex_match(Hotkey::ToString(c), hotkey));
            c.Ctrl = c.Alt = c.Shift = true;
            CHECK(std::regex_match(Hotkey::ToString(c), hotkey));
        }
        CHECK(!std::regex_match(std::string("Ctrl+"), hotkey) && !std::regex_match(std::string("Shift+Ctrl+A"), hotkey));
    }

    // Every field name used in aJson (at any depth).
    void CollectNames(const json& aJson, Names& aOut)
    {
        if (aJson.is_object())
            for (auto it = aJson.begin(); it != aJson.end(); ++it) aOut.insert(it.key());
        if (aJson.is_structured())
            for (const json& c : aJson) CollectNames(c, aOut);
    }

    // A library with every field set, as the addon writes it.
    void FillLibrary(Tree& t)
    {
        Node* folder = t.AddFolder(nullptr, "Raids").Target;
        folder->Colour = "blue";
        folder->Pack = std::make_shared<const PackMark::Mark>(
            PackMark::Mark{"end-of-dragons", PackMark::kMaxVersion, "End of Dragons", "Chat Messages"});
        folder->GameModes = GM_PvE | GM_WvW;
        folder->MapIds = {1062};
        Node* m = t.AddMacro(folder, "Ready check").Target;
        m->GameModes = GM_PvP;
        m->Favourite = true;
        m->Hotkey = Hotkey::FromString("Ctrl+Alt+R");
        m->CooldownSec = Cooldown::kMaxSec;
        m->Note = "Before each boss\nNeeds a tag";
        m->RandomLine = true;
        m->LinkFile = "ready.txt";
        for (size_t i = 0; i < static_cast<size_t>(EChannel::Count); i++)
        {
            Line l;
            l.Channel = static_cast<EChannel>(i);
            l.Message = "\xE2\x98\x85 {map}";
            if (l.Channel == EChannel::Whisper) l.WhisperTo = "Some Name.1234";
            l.SquadBroadcast = l.Channel == EChannel::Squad;
            m->Lines.push_back(l);
        }
        CHECK(t.Pin(m->Id));
        CHECK(t.MoveToTrash(*t.AddMacro(folder, "Old").Target, UtcStamp(0)).Ok);
        CHECK(t.MoveToTrash(*t.AddFolder(nullptr, "Old folder").Target, UtcStamp(0)).Ok);

        Node* metas = t.AddFolder(&t.Chains(), "Metas").Target;
        Node* chain = t.AddChain(metas, "Auric Basin").Target;
        chain->Note = "Starts at 01:00 UTC";
        CHECK(t.CopyToChain(*m, *chain).Ok);
        Node* old = t.CopyToChain(*m, *chain).Target;
        CHECK(old && t.MoveToTrash(*old, UtcStamp(0)).Ok);
        CHECK(t.MoveToTrash(*t.AddChain(nullptr, "Old chain").Target, UtcStamp(0)).Ok);
        CHECK(t.MoveToTrash(*t.AddFolder(&t.Chains(), "Old chains").Target, UtcStamp(0)).Ok);

        // Every kind of schedule, and one that isn't set.
        Node* rallies = t.AddFolder(&t.Scheduled(), "Rallies").Target;
        Node* every = t.CopyToScheduled(*m, rallies).Target;
        every->Schedule.Times   = Schedule::kMaxTimes;
        every->Schedule.Sound   = {Sound::EUse::On, "chimes"};
        every->Schedule.Hours   = true;
        every->Schedule.Days    = Schedule::EDays::Chosen;
        every->Schedule.DayMask = Schedule::D_Mon | Schedule::D_Sun;
        CHECK(t.CopyToScheduled(*m, nullptr).Ok); // every 15 minutes
        Node* at = t.CopyToScheduled(*m, nullptr).Target;
        at->Schedule.Kind = Schedule::EKind::At;
        at->Schedule.Days = Schedule::EDays::Once;
        at->Schedule.Sound = {Sound::EUse::On, "file:H\xC3\xB6rn 1.wav"};
        t.CopyToScheduled(*m, nullptr).Target->Schedule.Kind = Schedule::EKind::NotSet;
        CHECK(t.MoveToTrash(*t.CopyToScheduled(*m, rallies).Target, UtcStamp(0)).Ok);
        CHECK(t.MoveToTrash(*t.AddFolder(&t.Scheduled(), "Old rallies").Target, UtcStamp(0)).Ok);

        // A schedule chain with every field, one without a start time and one that isn't set.
        Node* events = t.AddFolder(&t.ScheduleChains(), "Events").Target;
        Node* rally  = t.AddSeries(events, "WvW Rally").Target;
        rally->Note          = "Reset nights";
        rally->GameModes     = GM_WvW;
        rally->SeriesSound   = {Sound::EUse::On, "chimes"};
        rally->Start.Kind    = ScheduleChain::EStart::At;
        rally->Start.Days    = Schedule::EDays::Chosen;
        rally->Start.DayMask = Schedule::D_Tue | Schedule::D_Thu;
        CHECK(t.CopyToSeries(*m, *rally).Ok);
        Node* again = t.AddMacro(rally, "Again").Target;
        again->SameMessage = true;
        CHECK(t.MoveToTrash(*t.CopyToSeries(*m, *rally).Target, UtcStamp(0)).Ok);
        CHECK(t.AddSeries(nullptr, "No start time").Ok);
        Node* unset = t.AddSeries(nullptr, "Not set").Target;
        unset->Start.Kind = ScheduleChain::EStart::NotSet;
        t.AddMacro(unset, "Stage 1").Target->Stage.Set = false;
        CHECK(t.MoveToTrash(*t.AddSeries(nullptr, "Old event").Target, UtcStamp(0)).Ok);
    }

    void Write(const fs::path& aFile, const json& aJson)
    {
        std::ofstream f(aFile, std::ios::binary);
        f << aJson.dump(2);
        CHECK(f.good());
    }

    // Writes what check_schema.ps1 validates. The library must use every field there is, so a new
    // one has to be set in FillLibrary and its type is then checked against the schema too.
    void TestWritten()
    {
        Tree t;
        FillLibrary(t);
        const json library = t.ToJson();
        Names used, all;
        CollectNames(library, used);
        for (ESavedObject o : {ESavedObject::File, ESavedObject::Root, ESavedObject::Chains, ESavedObject::Scheduled,
                               ESavedObject::ScheduleChains, ESavedObject::Stage, ESavedObject::Start,
                               ESavedObject::Item, ESavedObject::Pack, ESavedObject::Schedule, ESavedObject::Line, ESavedObject::TrashItem})
            for (const std::string& f : SavedFields(o)) all.insert(f);
        for (const std::string& f : all)
            if (!used.count(f)) std::printf("  FillLibrary doesn't set \"%s\"\n", f.c_str());
        CHECK(used == all);

        Tree starter;
        CHECK(Examples::Add(starter) != nullptr);

        const fs::path dir = fs::path("build") / "tests" / "schema";
        std::error_code ec;
        fs::create_directories(dir, ec);
        Write(dir / "library.json", library);
        Write(dir / "export.json", Exchange::ExportJson({t.Root().Children[0].get(), &t.Chains(), &t.Scheduled()}, t.Format()));
        Write(dir / "starter.json", starter.ToJson());
        Write(dir / "empty.json", Tree().ToJson());
    }
}

void RunSchemaTests()
{
    const json schema = json::parse(ReadAll("docs\\macros.schema.json"), nullptr, false);
    CHECK(schema.is_object());
    if (!schema.is_object()) return;
    try
    {
        TestFields(schema);
        TestLimitsAndLists(schema);
    }
    catch (const std::exception& e) // a definition these tests look up was renamed or removed
    {
        std::printf("  docs/macros.schema.json: %s\n", e.what());
        CHECK(false);
    }
    TestWritten();
}
