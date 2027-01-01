// SPDX-License-Identifier: LGPL-3.0-only
// Standalone tests for scheduled macros' library side (docs/design.md, "Scheduled macros"): the
// Scheduled tree's rules in src/MacroTree.cpp (every way into and out of it), the trash bin, the
// saved "scheduled" section and format 3, a hostile file, the tree copier, export, import and share
// codes (src/Exchange.cpp), the library search and the A-Z order. The schedule itself:
// tests/ScheduleTests.cpp.

#include <fstream>
#include <functional>
#include <sstream>
#include <string>
#include <vector>

#include <nlohmann/json.hpp>

#include "Advanced.h"
#include "Exchange.h"
#include "LibraryOrder.h"
#include "MacroTree.h"
#include "QuickLists.h"
#include "Search.h"
#include "SetupCheck.h"
#include "ShareCode.h"
#include "TestCheck.h"

using namespace MacroTree;
using nlohmann::json;
using Schedule::EKind;

namespace
{
    std::string ReadSample(const char* aName)
    {
        std::ifstream f(std::string("tests\\samples\\") + aName, std::ios::binary);
        std::stringstream ss;
        ss << f.rdbuf();
        return ss.str();
    }

    Node* Child(Node& aParent, const char* aName)
    {
        for (const auto& c : aParent.Children)
            if (c->Name == aName) return c.get();
        return nullptr;
    }
    const Node* Child(const Node& aParent, const char* aName) { return Child(const_cast<Node&>(aParent), aName); }

    // Nothing a scheduled macro can't have, on every macro in Scheduled; and no schedule anywhere else.
    bool Clean(const Tree& aTree)
    {
        bool ok = true;
        const std::function<void(const Node&, ESection)> walk = [&](const Node& n, ESection s) {
            if (SectionOf(n) != s) ok = false;
            if (n.IsMacro() && s == ESection::Scheduled && (!n.Hotkey.Empty() || n.CooldownSec != 0))
                ok = false;
            if ((n.IsFolder() || s != ESection::Scheduled) && n.Schedule.Kind != EKind::NotSet) ok = false;
            if (s == ESection::Scheduled && (n.IsChain() || (n.IsFolder() && n.Favourite))) ok = false;
            if (n.Favourite && !CanBeFavourite(n)) ok = false;
            for (const auto& c : n.Children) walk(*c, s);
        };
        for (const ESection s : {ESection::Library, ESection::Chains, ESection::Scheduled}) walk(aTree.Top(s), s);
        return ok;
    }

    // Library: Raids > (Ready: hotkey, cooldown, favourite, pin, random line, text file; Wing 3).
    // Chains: Solo > Step. Scheduled: Rallies > (A: at 19:15 on Mondays, B: every 15 min); Loose.
    struct Lib
    {
        Tree  t;
        Node* raids   = nullptr;
        Node* ready   = nullptr;
        Node* wing    = nullptr;
        Node* solo    = nullptr;
        Node* step    = nullptr;
        Node* rallies = nullptr;
        Node* a       = nullptr;
        Node* b       = nullptr;
        Node* loose   = nullptr;
        Lib()
        {
            raids = t.AddFolder(nullptr, "Raids").Target;
            ready = t.AddMacro(raids, "Ready").Target;
            ready->Hotkey      = Hotkey::FromString("Ctrl+F1");
            ready->CooldownSec = 30;
            ready->Favourite   = true;
            ready->RandomLine  = true;
            ready->LinkFile    = "ready.txt";
            ready->Note        = "Before each boss";
            ready->Lines.push_back({EChannel::Squad, "Ready?", "", false});
            t.Pin(ready->Id);
            wing    = t.AddFolder(raids, "Wing 3").Target;
            solo    = t.AddChain(nullptr, "Solo").Target;
            step    = t.AddMacro(solo, "Step").Target;
            rallies = t.AddFolder(&t.Scheduled(), "Rallies").Target;
            a       = t.AddMacro(rallies, "A").Target;
            b       = t.AddMacro(rallies, "B").Target;
            loose   = t.AddMacro(&t.Scheduled(), "Loose").Target;
            a->Schedule.Kind    = EKind::At;
            a->Schedule.At      = 1155;
            a->Schedule.Days    = Schedule::EDays::Chosen;
            a->Schedule.DayMask = Schedule::D_Mon;
        }
    };

    void TestPlaces()
    {
        Lib l;
        CHECK(l.rallies && l.a && l.b && l.loose && Clean(l.t));
        CHECK(l.t.Find(kScheduledNodeId) == &l.t.Scheduled() && !l.t.Scheduled().Parent && l.t.Find(l.a->Id) == l.a);
        CHECK(InScheduled(*l.a) && InScheduled(*l.rallies) && InScheduled(l.t.Scheduled()));
        CHECK(!InScheduled(*l.ready) && !InScheduled(l.t.Root()) && !InScheduled(*l.step) && !InScheduled(l.t.Chains()));
        CHECK(!InChains(*l.a) && SectionOf(*l.a) == ESection::Scheduled && &l.t.Top(ESection::Scheduled) == &l.t.Scheduled());
        CHECK(l.b->Schedule.Kind == EKind::Every && l.b->Schedule.EveryMin == 15); // a new one: every 15 minutes
        CHECK(l.t.AddMacro(l.raids, "Plain").Target->Schedule.Kind == EKind::NotSet);
        CHECK(!l.t.AddChain(&l.t.Scheduled(), "No").Ok && !l.t.AddChain(l.rallies, "No").Ok);
        CHECK(!l.t.AddFolder(&l.t.Scheduled(), "rallies").Ok); // names are unique among siblings
        // Six levels of folders, the Scheduled node not counted.
        Node* f = l.rallies;
        for (int i = 2; i <= 6; i++) f = l.t.AddFolder(f, "L" + std::to_string(i)).Target;
        CHECK(f && Tree::FolderLevel(*f) == 6 && !l.t.AddFolder(f, "L7").Ok && l.t.AddMacro(f, "Deep").Ok);
        // The Scheduled node itself can't be renamed, moved, deleted or binned.
        CHECK(!l.t.Rename(l.t.Scheduled(), "X").Ok && !l.t.Delete(l.t.Scheduled()).Ok && !l.t.MoveToTrash(l.t.Scheduled(), "x").Ok);
        CHECK(!l.t.CanMove(l.t.Scheduled(), *l.raids, EDrop::Into).Ok && !l.t.Step(l.t.Scheduled(), 1).Target);
        // Never "Make a chain" of a folder there, and the Examples id stays with the library.
        CHECK(!l.t.MakeChainFromFolder(*l.rallies, nullptr).Ok && !l.t.MakeChainFromFolder(l.t.Scheduled(), nullptr).Ok);
        CHECK(!l.t.ClaimReservedId(*l.rallies));
    }

    // Moving is what dragging, "Move to" and "Move to Scheduled..." all do.
    void TestMoves()
    {
        Lib l;
        // In: the hotkey and cooldown go, the favourite mark, the pin and "one at random" stay, and it gets a schedule.
        CHECK(l.t.CanMove(*l.ready, l.t.Scheduled(), EDrop::Into).Ok);
        CHECK(l.t.Move(*l.ready, *l.a, EDrop::After).Ok && l.ready->Parent == l.rallies && l.rallies->Children[1].get() == l.ready);
        CHECK(l.ready->Hotkey.Empty() && l.ready->CooldownSec == 0 && l.ready->Favourite && l.t.IsPinned(l.ready->Id));
        CHECK(l.ready->RandomLine && l.ready->Lines.size() == 1 && l.ready->Note == "Before each boss");
        CHECK(l.ready->Schedule.Kind == EKind::Every && l.ready->Schedule.EveryMin == 15 && Clean(l.t));
        // Inside Scheduled: the schedule stays.
        CHECK(l.t.Move(*l.a, l.t.Scheduled(), EDrop::Into).Ok && l.a->Schedule.Kind == EKind::At && l.a->Schedule.At == 1155);
        CHECK(l.t.Move(*l.a, *l.rallies, EDrop::Into).Ok && l.a->Schedule.Kind == EKind::At && Clean(l.t));
        // Out to the library: nothing comes back, and the schedule goes.
        CHECK(l.t.Move(*l.a, *l.raids, EDrop::Into).Ok && l.a->Schedule.Kind == EKind::NotSet && Clean(l.t));
        // Out with its mark, and in again: it keeps it.
        CHECK(l.t.Move(*l.ready, *l.raids, EDrop::Into).Ok && l.ready->Favourite && l.t.IsPinned(l.ready->Id));
        CHECK(l.t.Move(*l.ready, *l.rallies, EDrop::Into).Ok && l.ready->Favourite && l.t.IsPinned(l.ready->Id));
        // To a chain: its schedule, "one at random", mark and pin go. And from a chain in.
        CHECK(l.t.Move(*l.ready, *l.solo, EDrop::Into).Ok && !l.ready->RandomLine && l.ready->Schedule.Kind == EKind::NotSet && Clean(l.t));
        CHECK(!l.ready->Favourite && !l.t.IsPinned(l.ready->Id));
        CHECK(l.t.Move(*l.step, *l.rallies, EDrop::Into).Ok && l.step->Schedule.Kind == EKind::Every && Clean(l.t));
        // Back in with an old one: always a new schedule.
        CHECK(l.t.Move(*l.a, l.t.Scheduled(), EDrop::Into).Ok && l.a->Schedule.Kind == EKind::Every && Clean(l.t));

        // Folders and chains stay in their own tree.
        CHECK(!l.t.CanMove(*l.wing, l.t.Scheduled(), EDrop::Into).Ok && !l.t.CanMove(*l.wing, *l.rallies, EDrop::Before).Ok);
        CHECK(!l.t.CanMove(*l.rallies, l.t.Root(), EDrop::Into).Ok && !l.t.CanMove(*l.rallies, l.t.Chains(), EDrop::Into).Ok);
        CHECK(!l.t.CanMove(*l.solo, l.t.Scheduled(), EDrop::Into).Ok && !l.t.CanMove(*l.solo, *l.rallies, EDrop::Into).Ok);
        Node* group = l.t.AddFolder(&l.t.Chains(), "Group").Target;
        CHECK(!l.t.CanMove(*group, l.t.Scheduled(), EDrop::Into).Ok && !l.t.CanMove(*l.a, *group, EDrop::Into).Ok);
        CHECK(!l.t.Move(*l.wing, l.t.Scheduled(), EDrop::Into).Ok && l.wing->Parent == l.raids);
        CHECK(!l.t.CanMove(*l.loose, l.t.Scheduled(), EDrop::Before).Ok); // nothing beside the node
        // Move up / Move down leave a folder but never the tree.
        Node* first = l.t.Scheduled().Children.front().get();
        const Result r = l.t.Step(*first, -1);
        CHECK(r.Ok && !r.Target && first->Parent == &l.t.Scheduled());
        CHECK(l.t.Step(*l.rallies->Children.front(), -1).Ok && Clean(l.t));
    }

    void TestCopies()
    {
        Lib l;
        Result r = l.t.CopyToScheduled(*l.ready, nullptr);
        CHECK(r.Ok && r.Target && r.Target->Parent == &l.t.Scheduled() && r.Note.empty() && Clean(l.t));
        if (!r.Target) return;
        CHECK(r.Target->Id != l.ready->Id && r.Target->RandomLine && r.Target->LinkFile.empty() && r.Target->Note == "Before each boss");
        CHECK(r.Target->Schedule.Kind == EKind::Every && !r.Target->Favourite);
        CHECK(!l.ready->Hotkey.Empty() && l.ready->Favourite && l.t.IsPinned(l.ready->Id) && l.ready->Schedule.Kind == EKind::NotSet);
        r = l.t.CopyToScheduled(*l.ready, nullptr);
        CHECK(r.Ok && r.Target->Name == "Ready (2)" && !r.Note.empty());
        CHECK(l.t.CopyToScheduled(*l.a, nullptr).Target->Schedule.Kind == EKind::At); // from Scheduled: its own
        l.step->RandomLine = true; // a stale one on a chain's macro isn't used
        CHECK(!l.t.CopyToScheduled(*l.step, l.rallies).Target->RandomLine);
        CHECK(!l.t.CopyToScheduled(*l.raids, nullptr).Ok && !l.t.CopyToScheduled(*l.ready, l.raids).Ok && !l.t.CopyToScheduled(*l.ready, l.solo).Ok);

        // Duplicate: the schedule too, never the favourite mark.
        l.a->Favourite = true;
        r = l.t.Duplicate(*l.a);
        CHECK(r.Ok && !r.Target->Favourite && !l.t.CopyToScheduled(*l.a, nullptr).Target->Favourite && r.Target->Parent == l.rallies && Schedule::ToJson(r.Target->Schedule) == Schedule::ToJson(l.a->Schedule));
        // Into a chain: without it.
        r = l.t.CopyToChain(*l.a, *l.solo);
        CHECK(r.Ok && r.Target->Schedule.Kind == EKind::NotSet && l.a->Schedule.Kind == EKind::At && Clean(l.t));
    }

    void TestTrash()
    {
        Lib l;
        const uint64_t aId = l.a->Id, folderId = l.rallies->Id;
        CHECK(l.t.MoveToTrash(*l.a, "2026-12-24T10:00:00Z").Ok);
        CHECK(l.t.Trash()[0].From == ESection::Scheduled && Tree::FromPathText(l.t.Trash()[0]) == "Scheduled > Rallies");
        Result r = l.t.Restore(0, ERestoreTo::Original);
        CHECK(r.Ok && r.Target->Id == aId && r.Target->Parent == l.rallies && r.Target->Schedule.Kind == EKind::At);
        // From the top, and "the top level" is the top of Scheduled.
        CHECK(l.t.MoveToTrash(*l.loose, "2026-12-24T10:01:00Z").Ok && Tree::FromPathText(l.t.Trash()[0]) == "the top of Scheduled");
        CHECK(l.t.OriginalFolderExists(0) && l.t.Restore(0, ERestoreTo::Original).Ok);
        CHECK(l.t.MoveToTrash(*l.t.Find(aId), "2026-12-24T10:02:00Z").Ok);
        r = l.t.Restore(0, ERestoreTo::TopLevel);
        CHECK(r.Ok && r.Target->Parent == &l.t.Scheduled() && r.Target->Schedule.Kind == EKind::At && Clean(l.t));
        // Its folder gone: recreated in Scheduled.
        CHECK(l.t.Move(*l.t.Find(aId), *l.rallies, EDrop::Into).Ok && l.t.MoveToTrash(*l.t.Find(aId), "2026-12-24T10:03:00Z").Ok);
        CHECK(l.t.MoveToTrash(*l.rallies, "2026-12-24T10:04:00Z").Ok);
        const size_t i = static_cast<size_t>(l.t.TrashIndexOf(aId));
        CHECK(!l.t.OriginalFolderExists(i) && !l.t.Restore(i, ERestoreTo::Original).Ok);
        r = l.t.Restore(i, ERestoreTo::RecreateFolders);
        CHECK(r.Ok && r.Target->Parent->Name == "Rallies" && InScheduled(*r.Target) && !r.Target->Parent->IsChain());
        r = l.t.Restore(static_cast<size_t>(l.t.TrashIndexOf(folderId)), ERestoreTo::Original);
        CHECK(r.Ok && InScheduled(*r.Target) && r.Target->Name == "Rallies (2)" && Child(*r.Target, "B") && Clean(l.t));
        // A favourite binned from the library never comes back into Scheduled, nor the other way round.
        CHECK(l.t.MoveToTrash(*l.ready, "2026-12-24T10:05:00Z").Ok);
        CHECK(l.t.Trash()[0].From == ESection::Library && l.t.Restore(0, ERestoreTo::Original).Ok && !InScheduled(*l.ready) && Clean(l.t));
    }

    // "No library is ever lost or damaged": format 3 only while it's needed.
    void TestFormat()
    {
        Tree t;
        t.AddMacro(nullptr, "M");
        CHECK(t.Format() == 1 && !t.HasScheduled() && !t.ToJson().contains("scheduled"));
        CHECK(kFormatWithScheduled == 3);
        const json before = t.ToJson();
        Node* s = t.AddMacro(&t.Scheduled(), "S").Target;
        CHECK(t.HasScheduled() && t.Format() == 3 && t.ToJson()["format"] == 3 && !t.ToJson().contains("chains"));
        CHECK(t.MoveToTrash(*s, "2026-12-24T10:00:00Z").Ok && t.Format() == 3); // still in the bin
        CHECK(t.ToJson()["scheduled"]["trash"].size() == 1 && !t.ToJson().contains("trash"));
        t.EmptyTrash();
        CHECK(!t.HasScheduled() && t.Format() == 1 && t.ToJson() == before); // gone: exactly as before
        // An empty folder counts; moved out for good it's 1 again; with chains it's 2.
        Node* f = t.AddFolder(&t.Scheduled(), "F").Target;
        CHECK(t.Format() == 3 && t.Delete(*f).Ok && t.Format() == 1);
        s = t.AddMacro(&t.Scheduled(), "S").Target;
        t.AddChain(nullptr, "C");
        CHECK(t.Format() == 3 && t.Move(*s, t.Root(), EDrop::Into).Ok && t.Format() == 2 && t.ToJson()["format"] == 2);
        // A newer version's file keeps its number and is read-only.
        Tree newer;
        CHECK(newer.FromJson(json::parse(R"({"format":5,"root":{"children":[]},"scheduled":{"children":[]}})")) && newer.FromNewerVersion() && newer.Format() == 5);
        // Read as 3 and left without any: what's written is 1, and the file read was 3.
        Tree three;
        CHECK(three.FromJson(json::parse(R"({"format":3,"root":{"children":[]},"scheduled":{"children":[]}})")) && !three.FromNewerVersion());
        CHECK(three.FormatRead() == 3 && three.Format() == 1);
        // Exports by the same rule.
        Lib l;
        CHECK(Exchange::ExportJson({l.raids})["format"] == 1 && Exchange::ExportJson({l.solo})["format"] == 2);
        CHECK(Exchange::ExportJson({l.rallies})["format"] == 3 && Exchange::ExportJson({l.a, l.solo})["format"] == 3);
        CHECK(Exchange::ExportJson({l.rallies}, 7)["format"] == 7);
    }

    void TestSample()
    {
        const std::string text = ReadSample("macros_format3.json");
        CHECK(!text.empty());
        if (text.empty()) return;
        Tree t;
        std::vector<std::string> w;
        CHECK(t.FromJson(json::parse(text), &w) && w.empty());
        CHECK(t.FormatRead() == 3 && !t.FromNewerVersion() && t.Format() == 3 && Clean(t));
        const Node* rallies = Child(t.Scheduled(), "Rallies");
        CHECK(rallies && rallies->Children.size() == 2 && rallies->Colour == "blue");
        const Node* wvw = rallies ? Child(*rallies, "WvW rally") : nullptr;
        CHECK(wvw && wvw->RandomLine && wvw->GameModes == GM_WvW && wvw->Note == "Reset night" && wvw->Lines.size() == 2);
        CHECK(wvw && Schedule::Title(wvw->Schedule, true) == "7:30 pm to 10:00 pm, every 15 minutes" && wvw->Schedule.Times == 10);
        const Node* late = rallies ? Child(*rallies, "Late rally") : nullptr;
        CHECK(late && late->Schedule.From == 1320 && late->Schedule.To == 60 && late->Schedule.Days == Schedule::EDays::Daily);
        const Node* missions = Child(t.Scheduled(), "Guild missions");
        CHECK(missions && missions->Schedule.Kind == EKind::At && missions->Schedule.Days == Schedule::EDays::Once);
        CHECK(Child(t.Scheduled(), "Not set yet") && !Child(t.Scheduled(), "Not set yet")->Schedule.IsSet());
        const Node* weekly = Child(t.Scheduled(), "Weekly reset");
        CHECK(weekly && weekly->Schedule.Kind == EKind::Unknown && HasNewerData(*weekly) && !HasNewerData(*missions));
        // The bin, merged newest first.
        CHECK(t.Trash().size() == 2 && t.Trash()[0].From == ESection::Scheduled && t.Trash()[1].From == ESection::Library);
        CHECK(t.OriginalFolderExists(0));
        // Written and read again: the same file.
        const json j = t.ToJson();
        CHECK(j["format"] == 3);
        const json& row = j["scheduled"]["children"][3]["schedule"];
        CHECK(row == json::parse(R"({"kind":"weekly_reset","before_min":15})")); // a newer kind: as it was
        CHECK(j["scheduled"]["children"][0]["children"][0]["schedule"] == json::parse(text)["scheduled"]["children"][0]["children"][0]["schedule"]);
        CHECK(!j["scheduled"]["children"][2].contains("schedule"));
        Tree back;
        CHECK(back.FromJson(j, &w) && w.empty() && back.ToJson() == j);
        // The first two formats are still read and written as they were.
        for (const char* old : {"macros_format1.json", "macros_format2.json"})
        {
            Tree o;
            CHECK(o.FromJson(json::parse(ReadSample(old))) && !o.HasScheduled() && o.Format() == o.FormatRead());
        }
    }

    void TestUnknownFields()
    {
        const json j = json::parse(R"({"format":3,"root":{"children":[]},"scheduled":{"layout":"grid","children":[
            {"type":"macro","id":"0000000000000001","name":"M","lines":[],"icon":"bell",
             "schedule":{"kind":"every","every_min":15,"glow":{"name":"bell"}}},
            {"type":"macro","id":"0000000000000002","name":"N","lines":[],
             "schedule":{"kind":"moon","every_min":"full","days":7}}]}})");
        Tree t;
        std::vector<std::string> w;
        CHECK(t.FromJson(j, &w) && w.empty());
        const json out = t.ToJson();
        CHECK(out["scheduled"]["layout"] == "grid" && out["scheduled"]["children"][0]["icon"] == "bell");
        CHECK(out["scheduled"]["children"][0]["schedule"] == j["scheduled"]["children"][0]["schedule"]);
        CHECK(out["scheduled"]["children"][1]["schedule"] == j["scheduled"]["children"][1]["schedule"]);
        CHECK(HasNewerData(*t.Find(1)) && HasNewerData(*t.Find(2)));
        // A copy of the tree (what's saved) and a duplicate keep them too.
        TreeCopier c;
        c.Start(t);
        while (!c.Step(1)) {}
        const auto copy = c.Take();
        CHECK(copy && copy->ToJson() == out);
        CHECK(Schedule::ToJson(t.Duplicate(*t.Find(2)).Target->Schedule) == json::parse(R"({"kind":"moon"})"));
        CHECK(t.ToJson()["scheduled"]["children"][2]["schedule"] == j["scheduled"]["children"][1]["schedule"]);
        // The section's own field alone keeps the section, like Chains'.
        Tree only;
        CHECK(only.FromJson(json::parse(R"({"format":3,"root":{"children":[]},"scheduled":{"children":[],"layout":"grid"}})")) && only.Format() == 3);
        // A huge unknown field isn't kept (as everywhere), and the macro stays.
        json big = j;
        big["scheduled"]["children"][0]["schedule"]["glow"] = std::vector<int>(100000, 7);
        Tree tb;
        w.clear();
        CHECK(tb.FromJson(big, &w) && !w.empty() && tb.Find(1) && tb.Find(1)->Schedule.IsSet() && tb.ToJson().dump().size() < 100000);
    }

    void TestSounds()
    {
        const json j = json::parse(R"({"format":3,"root":{"children":[]},"scheduled":{"children":[
            {"type":"macro","id":"0000000000000001","name":"Own","lines":[],"schedule":{"kind":"every","every_min":15,"sound":"file:horn.wav"}},
            {"type":"macro","id":"0000000000000002","name":"Newer","lines":[],"schedule":{"kind":"every","every_min":15,"sound":"bell"}},
            {"type":"macro","id":"0000000000000003","name":"Bad","lines":[],"schedule":{"kind":"every","every_min":15,"sound":"file:..\\\\x.wav"}},
            {"type":"macro","id":"0000000000000004","name":"Moon","lines":[],"schedule":{"kind":"moon","sound":7}}]}})");
        Tree t;
        std::vector<std::string> w;
        CHECK(t.FromJson(j, &w) && w.size() == 1 && w[0].find("Bad") != std::string::npos && t.FormatRead() == 3 && t.Format() == 3);
        const json out = t.ToJson()["scheduled"]["children"];
        const json in  = j["scheduled"]["children"];
        for (const size_t same : {0, 1, 3}) CHECK(out[same]["schedule"] == in[same]["schedule"]);
        CHECK(t.Find(3)->Schedule.IsSet() && !out[2]["schedule"].contains("sound"));
        CHECK(!HasNewerData(*t.Find(1)) && HasNewerData(*t.Find(2)) && !HasNewerData(*t.Find(3)));
        // Copies within Scheduled keep it; moving it out drops it with the schedule.
        CHECK(t.Duplicate(*t.Find(1)).Target->Schedule.Sound.Name == "file:horn.wav");
        CHECK(t.CopyToScheduled(*t.Find(1), nullptr).Target->Schedule.Sound.Name == "file:horn.wav");
        Node* own = t.Find(1);
        CHECK(t.Move(*own, t.Root(), EDrop::Into).Ok && own->Schedule.Sound.Use == Sound::EUse::AsGeneral);
    }

    // A hand-edited or hostile file: never a crash, never a lost macro because of its schedule.
    void TestHostile()
    {
        const json j = json::parse(R"({"format":3,
            "root":{"children":[
              {"type":"macro","id":"5343484544303031","name":"Takes the id","lines":[],"schedule":{"kind":"every","every_min":15}},
              {"type":"folder","id":"0000000000000002","name":"F","schedule":{"kind":"at"},"children":[]}]},
            "pinned":["0000000000000012"],
            "chains":{"children":[{"type":"chain","id":"0000000000000003","name":"C","children":[
              {"type":"macro","id":"0000000000000004","name":"Step","lines":[],"schedule":{"kind":"every","every_min":15}}]}]},
            "scheduled":{"children":[
              {"type":"chain","id":"0000000000000010","name":"Chain here","children":[]},
              {"type":"folder","id":"4558414D504C4531","name":"Takes Examples","favourite":true,"schedule":{"kind":"every","every_min":15},"children":[]},
              {"type":"macro","id":"0000000000000012","name":"Loaded","hotkey":"Ctrl+F2","cooldown_sec":10,"favourite":true,"lines":[],
               "schedule":{"kind":"every","every_min":0}},
              {"type":"macro","id":"0000000000000012","name":"Same id","lines":[],"schedule":[1,2]},
              {"type":"macro","id":"0000000000000013","name":"Null","lines":[],"schedule":null},
              {"type":"macro","id":"0000000000000014","name":"Good","lines":[{"channel":"say","message":"hi"}],"schedule":{"kind":"at","at":"07:00","days":["sat"]}},
              42, null, {"type":"party"}]}})");
        Tree t;
        std::vector<std::string> w;
        CHECK(t.FromJson(j, &w) && !w.empty());
        // A scheduled macro may be a favourite and pinned; a folder there never is.
        const QuickLists::Lists ls = QuickLists::Build(t, QuickLists::Recent(), 10, [](const Node&) { return true; });
        CHECK(ls.Favourites.size() == 1 && ls.Favourites[0].Item == Child(t.Scheduled(), "Loaded") && ls.Favourites[0].Pinned);
        CHECK(t.ToJson()["pinned"].size() == 1 && !t.PrunePinned() && Clean(t));
        CHECK(t.Root().Children.size() == 2 && t.Root().Children[0]->Id != kScheduledNodeId);
        CHECK(t.Find(kScheduledNodeId) == &t.Scheduled());
        CHECK(!Child(t.Scheduled(), "Chain here") && Child(t.Scheduled(), "Takes Examples")->Id != kReservedExamplesId);
        for (const char* kept : {"Loaded", "Same id", "Null"})
            CHECK(Child(t.Scheduled(), kept) && Child(t.Scheduled(), kept)->Schedule.Kind == EKind::NotSet);
        CHECK(Child(t.Scheduled(), "Good")->Schedule.IsSet() && Child(t.Scheduled(), "Good")->Lines.size() == 1);
        CHECK(!Schedule::ToJson(Child(t.Scheduled(), "Good")->Schedule).is_null());
        size_t schedules = 0; // one that isn't valid is always said, by the macro's name
        for (const std::string& s : w) schedules += s.find("its schedule isn't valid") != std::string::npos;
        CHECK(schedules == 3);
        CHECK(QuickLists::CountFavourites(t) == 1 && t.MacrosWithHotkey(Hotkey::FromString("Ctrl+F2")).empty());
        // Saved again, it's clean: no warning the second time.
        Tree back;
        w.clear();
        CHECK(back.FromJson(t.ToJson(), &w) && w.empty() && Clean(back));

        // The section itself: anything but an object is left out, with a warning. Its bin too.
        for (const char* bad : {"[]", "null", "3", "\"x\"", "true"})
        {
            Tree b;
            w.clear();
            CHECK(b.FromJson(json{{"format", 3}, {"root", {{"children", json::array()}}}, {"scheduled", json::parse(bad)}}, &w) && w.size() == 1 && !b.HasScheduled());
        }
        Tree bin;
        CHECK(bin.FromJson(json::parse(R"({"format":3,"root":{"children":[]},"scheduled":{"children":7,"trash":[
            {"item":{"type":"chain","id":"0000000000000001","name":"C","children":[]}}, 5, {"item":7},
            {"item":{"type":"macro","id":"0000000000000002","name":"M","hotkey":"Ctrl+F2","favourite":true,"lines":[],"schedule":7},
             "from_ids":["0000000000000009"],"from_names":["X"],"from_index":3,"deleted_at":"2026-12-24T10:00:00Z"}]}})")));
        CHECK(bin.Trash().size() == 1 && bin.Trash()[0].Item->Hotkey.Empty() && bin.Trash()[0].Item->Favourite);
        CHECK(!bin.Trash().empty() && bin.Restore(0, ERestoreTo::RecreateFolders).Ok && Clean(bin));
        // The library's own bin can't bring a schedule into the library.
        Tree lb;
        CHECK(lb.FromJson(json::parse(R"({"format":3,"root":{"children":[]},"trash":[
            {"item":{"type":"macro","id":"0000000000000002","name":"M","lines":[],"schedule":{"kind":"every","every_min":15}},"from_ids":[],"from_names":[],"from_index":0}]})")));
        CHECK(lb.Trash().size() == 1 && lb.Restore(0, ERestoreTo::Original).Ok && Clean(lb));
        // Far too many levels: the same limit as the library's.
        json deep = {{"type", "macro"}, {"id", "0000000000000001"}, {"name", "M"}, {"lines", json::array()}};
        for (int i = 0; i < 50; i++) deep = {{"type", "folder"}, {"name", "F"}, {"children", json::array({deep})}};
        Tree td;
        CHECK(td.FromJson(json{{"format", 3}, {"root", {{"children", json::array()}}}, {"scheduled", {{"children", json::array({deep})}}}}));
    }

    void TestCopier()
    {
        Lib l;
        l.t.MoveToTrash(*l.b, "2026-12-24T10:00:00Z");
        for (const size_t slice : {size_t{1}, size_t{2}, size_t{1000}})
        {
            TreeCopier c;
            c.Start(l.t);
            while (!c.Step(slice)) {}
            const auto copy = c.Take();
            CHECK(copy && copy->ToJson() == l.t.ToJson() && copy->Format() == 3 && Clean(*copy));
            CHECK(copy && copy->Trash().size() == 1 && copy->Trash()[0].From == ESection::Scheduled);
            CHECK(copy && copy->Find(l.a->Id) && copy->Find(l.a->Id) != l.a && InScheduled(*copy->Find(l.a->Id)));
        }
    }

    void TestExchange()
    {
        Lib l;
        // Out: in their own section, the schedule with them, also for one macro on its own.
        json e = Exchange::ExportJson({l.a});
        CHECK(e["root"]["children"].empty() && e["scheduled"]["children"].size() == 1 && e["scheduled"]["children"][0].contains("schedule"));
        e = Exchange::ExportJson({l.raids, &l.t.Chains(), &l.t.Scheduled()});
        CHECK(e["root"]["children"].size() == 1 && e["chains"]["children"].size() == 1 && e["scheduled"]["children"].size() == 2);
        CHECK(!e["scheduled"].contains("trash"));
        const std::string all = e.dump();

        // The Export window's ticks.
        Exchange::Pick pick;
        Exchange::SetPicked(pick, *l.a, true);
        size_t folders = 0, macros = 0;
        Exchange::CountPicked(pick, l.t, folders, macros);
        CHECK(folders == 1 && macros == 1 && Exchange::IsPartlyPicked(pick, *l.rallies));
        e = Exchange::ExportPickedJson(l.t, pick);
        CHECK(e["format"] == 3 && e["scheduled"]["children"].size() == 1 && e["scheduled"]["children"][0]["children"].size() == 1 && !e.contains("chains"));
        Exchange::PickAll(pick, l.t, true);
        CHECK(Exchange::IsPicked(pick, *l.loose) && Exchange::IsPicked(pick, *l.b));
        Exchange::SetPicked(pick, *l.rallies, false);
        Exchange::SetPicked(pick, *l.loose, false);
        CHECK(Exchange::ExportPickedJson(l.t, pick)["format"] == 2); // none ticked: no section

        // In: always to the top of Scheduled, whatever the target; Merge keeps both.
        Exchange::Package p = Exchange::FromJsonText(all);
        CHECK(p.Ok() && p.Warnings.empty() && p.Items.Scheduled().Children.size() == 2 && Clean(p.Items));
        Tree mine;
        Node* target = mine.AddFolder(nullptr, "Target").Target;
        Node* own    = mine.AddFolder(&mine.Scheduled(), "Rallies").Target;
        mine.AddMacro(own, "Mine");
        Exchange::Options o;
        o.KeepHotkeys = true;
        o.SourceNote  = "Imported from a test.";
        Exchange::Plan plan = Exchange::BuildPlan(mine, *target, p.Items, o);
        CHECK(plan.Items.size() == 1 && plan.ChainItems.size() == 1 && plan.ScheduledItems.size() == 2);
        CHECK(plan.ScheduledItems[0].Conflict && plan.ScheduledItems[0].Outcome == Exchange::EOutcome::Renamed);
        CHECK(!Exchange::CanMerge(*plan.ScheduledItems[0].Src) && !Exchange::CanMerge(*plan.ChainItems[0].Src) && Exchange::CanMerge(*plan.Items[0].Src));
        CHECK(plan.NewMacros == 5); // Ready, Step, A, B, Loose
        CHECK(Exchange::Apply(mine, *target, plan, o) > 0 && Clean(mine));
        CHECK(own->Children.size() == 1);
        const Node* rallies = Child(mine.Scheduled(), "Rallies (2)");
        const Node* a = rallies ? Child(*rallies, "A") : nullptr;
        CHECK(a && Schedule::ToJson(a->Schedule) == Schedule::ToJson(l.a->Schedule) && a->Note == "Imported from a test.");
        CHECK(Child(*target, "Raids") && Child(*Child(*target, "Raids"), "Ready")->Schedule.Kind == EKind::NotSet);
        // Replace: a macro takes the import's schedule, a folder the import's contents.
        o.MacroConflict = o.FolderConflict = Exchange::EChoice::Replace;
        Node* loose = Child(mine.Scheduled(), "Loose");
        CHECK(loose);
        if (loose) loose->Schedule = {};
        plan = Exchange::BuildPlan(mine, *target, p.Items, o);
        Exchange::Apply(mine, *target, plan, o);
        CHECK(loose && Child(mine.Scheduled(), "Loose") == loose && loose->Schedule.Kind == EKind::Every);
        CHECK(!Child(*own, "Mine") && Child(*own, "A") && Child(*own, "B") && Clean(mine));
        // Skip leaves it, and an unticked one is left out.
        o.MacroConflict = o.FolderConflict = Exchange::EChoice::Skip;
        const size_t before = Tree::CountDescendants(mine.Scheduled());
        Exchange::Apply(mine, *target, Exchange::BuildPlan(mine, *target, p.Items, o), o);
        CHECK(Tree::CountDescendants(mine.Scheduled()) == before);
        Exchange::SelectAll(o, p.Items, false);
        CHECK(Exchange::BuildPlan(mine, *target, p.Items, o).Changes() == 0);
        Exchange::SelectAll(o, p.Items, true);
        CHECK(Exchange::IsSelected(o, *p.Items.Scheduled().Children[0]));

        // A target in Scheduled is no home for library macros: they never end up there with a hotkey.
        Tree odd;
        Node* inSched = odd.AddFolder(&odd.Scheduled(), "In").Target;
        Exchange::Options keep;
        keep.KeepHotkeys = true;
        Exchange::Apply(odd, *inSched, Exchange::BuildPlan(odd, *inSched, p.Items, keep), keep);
        CHECK(Clean(odd));

        // Not valid ones in an import: the macro comes, without a schedule, and it's said.
        Exchange::Package bad = Exchange::FromJsonText(R"({"format":3,"kind":"export","root":{"children":[
              {"type":"macro","id":"0000000000000001","name":"L","lines":[],"schedule":{"kind":"every","every_min":15}}]},
            "scheduled":{"trash":[{"item":{"type":"macro","id":"0000000000000009","name":"Binned","lines":[]}}],"children":[
              {"type":"macro","id":"0000000000000002","name":"S","hotkey":"Ctrl+F2","lines":[],"schedule":{"kind":"at","at":"25:00","days":"daily"}}]}})");
        CHECK(bad.Ok() && bad.Warnings.size() >= 4 && bad.Items.Trash().empty() && Clean(bad.Items));
        Tree tb;
        Exchange::Options kb;
        kb.KeepHotkeys = true;
        CHECK(Exchange::Apply(tb, tb.Root(), Exchange::BuildPlan(tb, tb.Root(), bad.Items, kb), kb) == 2 && Clean(tb));
        CHECK(Child(tb.Scheduled(), "S") && !Child(tb.Scheduled(), "S")->Schedule.IsSet());

        // Someone's whole library: one folder of the same name in each tree.
        Exchange::Package lib = Exchange::FromJsonText(l.t.ToJson().dump());
        CHECK(Exchange::WrapInFolder(lib, "From Alex"));
        CHECK(lib.Items.Scheduled().Children.size() == 1 && lib.Items.Scheduled().Children[0]->Name == "From Alex" && Clean(lib.Items));
        CHECK(lib.Items.Scheduled().Children[0]->Children.size() == 2);
        Exchange::Package only = Exchange::FromJsonText(Exchange::ExportJson({l.a}).dump());
        const Node* w = Exchange::WrapInFolder(only, "X");
        CHECK(w && InScheduled(*w) && only.Items.Root().Children.empty() && only.Items.Chains().Children.empty());
    }

    void TestShareCode()
    {
        Lib l;
        for (const Node* n : {static_cast<const Node*>(l.a), static_cast<const Node*>(l.rallies)})
        {
            const std::string code = Exchange::ShareCodeText(*n);
            std::string text;
            CHECK(ShareCode::Decode(code, text) == ShareCode::EProblem::None);
            const json j = json::parse(text);
            CHECK(j["format"] == 3 && j.contains("scheduled") && text.find("\"id\"") == std::string::npos);
            Exchange::Package p = Exchange::FromShareCode(code);
            CHECK(p.Ok() && p.Warnings.empty() && p.Items.Scheduled().Children.size() == 1 && p.Items.Root().Children.empty() && Clean(p.Items));
            const Node* got = p.Items.Scheduled().Children.empty() ? nullptr : p.Items.Scheduled().Children[0].get();
            if (got && got->IsFolder()) got = Child(*got, "A");
            CHECK(got && Schedule::ToJson(got->Schedule) == Schedule::ToJson(l.a->Schedule));
        }
        // A library macro's code is as before: format 1, no schedule.
        std::string text;
        CHECK(ShareCode::Decode(Exchange::ShareCodeText(*l.ready), text) == ShareCode::EProblem::None);
        CHECK(json::parse(text)["format"] == 1 && text.find("schedule") == std::string::npos);
        // A made-up code: the same rules as a file.
        Exchange::Package bad = Exchange::FromShareCode(ShareCode::Encode(R"({"format":3,"scheduled":{"children":[
            {"type":"macro","name":"S","hotkey":"Ctrl+F2","favourite":true,"lines":[{"channel":"say","message":"x"}],"schedule":{"kind":"every","every_min":-1}}]}})"));
        CHECK(!bad.Ok() || (Clean(bad.Items) && !bad.Warnings.empty()));
    }

    void TestSearchAndOrder()
    {
        Lib l;
        l.a->Lines.push_back({EChannel::Say, "Rally at the waypoint", "", false});
        Search::FoldCache cache;
        Search::Result r;
        Search::Run(l.t.Root(), {&l.t.Chains(), &l.t.Scheduled()}, "waypoint", Search::Where{}, r, &cache);
        CHECK(r.Matches.count(l.a->Id) && r.Visible.count(l.rallies->Id) && r.Open.count(kScheduledNodeId) && !r.Visible.count(kChainsNodeId));
        Search::Run(l.t.Root(), {&l.t.Chains(), nullptr, &l.t.Scheduled()}, "step", Search::Where{}, r, &cache);
        CHECK(r.Matches.count(l.step->Id) && r.Visible.count(kChainsNodeId) && !r.Visible.count(kScheduledNodeId));
        Search::Run(l.t.Root(), {&l.t.Chains(), &l.t.Scheduled()}, "scheduled", Search::Where{}, r, &cache);
        CHECK(r.Matches.empty()); // the node itself never matches
        Search::Run(l.t.Root(), "waypoint", r); // the quick menu's: the library only
        CHECK(r.Matches.empty());

        // A-Z: folders first, then macros, by name.
        Node* z = l.t.AddMacro(&l.t.Scheduled(), "Alpha").Target;
        CHECK(!LibraryOrder::IsSorted(l.t.Scheduled(), true));
        CHECK(LibraryOrder::Sort(l.t.Scheduled(), true) && LibraryOrder::IsSorted(l.t.Scheduled(), true));
        CHECK(l.t.Scheduled().Children[0].get() == l.rallies && l.t.Scheduled().Children[1].get() == z);
        // The keeper covers it with the other two.
        LibraryOrder::Keeper keep;
        CHECK(l.t.Move(*z, l.t.Scheduled(), EDrop::Into).Ok);
        CHECK(keep.Run(l.t) && l.t.Scheduled().Children[1].get() == z && !keep.Run(l.t));

        // What counts macros for the settings counts these too.
        const size_t before = SetupCheck::CountBroadcastMacros(l.t);
        l.b->Lines.push_back({EChannel::Squad, "Go", "", true});
        CHECK(SetupCheck::CountBroadcastMacros(l.t) == before + 1);
        const size_t linked = Advanced::Count(l.t).Linked;
        l.b->LinkFile = "b.txt";
        CHECK(Advanced::Count(l.t).Linked == linked + 1);
    }
}

void RunScheduledTests()
{
    TestPlaces();
    TestMoves();
    TestCopies();
    TestTrash();
    TestFormat();
    TestSample();
    TestUnknownFields();
    TestSounds();
    TestHostile();
    TestCopier();
    TestExchange();
    TestShareCode();
    TestSearchAndOrder();
}
