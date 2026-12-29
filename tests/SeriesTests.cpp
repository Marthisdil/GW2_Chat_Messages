// SPDX-License-Identifier: LGPL-3.0-only
// Standalone tests for schedule chains' library side (docs/design.md, "Schedule chains"; a "series" in the
// code): the Schedule Chains tree's rules in src/MacroTree.cpp (every way into and out of it), the trash bin,
// the saved "schedule_chains" section and format 4, a hostile file and the tree copier. The turns:
// tests/ScheduleChainTests.cpp.

#include <fstream>
#include <functional>
#include <sstream>
#include <string>
#include <vector>

#include <nlohmann/json.hpp>

#include "Exchange.h"
#include "MacroTree.h"
#include "TestCheck.h"

using namespace MacroTree;
using nlohmann::json;
using ScheduleChain::EStart;
using Schedule::EKind;

namespace
{
    constexpr ESection kAll[] = {ESection::Library, ESection::Chains, ESection::Scheduled, ESection::ScheduleChains};

    std::string ReadSample(const char* aName)
    {
        std::ifstream f(std::string("tests\\samples\\") + aName, std::ios::binary);
        std::stringstream ss;
        ss << f.rdbuf();
        return ss.str();
    }

    const Node* Child(const Node& aParent, const char* aName)
    {
        for (const auto& c : aParent.Children)
            if (c->Name == aName) return c.get();
        return nullptr;
    }

    Node* Child(Node& aParent, const char* aName)
    {
        for (const auto& c : aParent.Children)
            if (c->Name == aName) return c.get();
        return nullptr;
    }

    // Each kind of node only where it may be, with nothing it can't have there.
    bool Clean(const Tree& aTree)
    {
        bool ok = true;
        const std::function<void(const Node&, ESection)> walk = [&](const Node& n, ESection s) {
            const bool stage = s == ESection::ScheduleChains && n.IsMacro();
            if (SectionOf(n) != s) ok = false;
            if (n.IsSeries() && (s != ESection::ScheduleChains || n.IsChain() || n.IsPlainFolder() || n.Children.size() > ScheduleChain::kMaxStages)) ok = false;
            if (!n.IsSeries() && (n.Start.Kind != EStart::None || n.SeriesSound.Use != Sound::EUse::AsGeneral)) ok = false;
            if (!stage && (n.Stage.Set || n.SameMessage)) ok = false;
            if (s == ESection::ScheduleChains && (n.IsChain() || n.Favourite || n.Pack || !n.Hotkey.Empty() || n.CooldownSec != 0 || n.Schedule.Kind != EKind::NotSet)) ok = false;
            if (stage && (!n.Parent->IsSeries() || SeriesOf(n) != n.Parent)) ok = false;
            if (n.SameMessage && (n.Parent->Children.front().get() == &n || !n.Lines.empty() || !n.LinkFile.empty() || n.RandomLine)) ok = false;
            if (n.IsFolder() && n.Parent && n.Parent->IsSeries()) ok = false;
            for (const auto& c : n.Children) walk(*c, s);
        };
        for (const ESection s : kAll) walk(aTree.Top(s), s);
        return ok;
    }

    std::string Order(const Node& aFolder)
    {
        std::string s;
        for (const auto& c : aFolder.Children) s += (s.empty() ? "" : ", ") + c->Name;
        return s;
    }

    std::string Timer(const Node& aStage)
    {
        return aStage.Stage.Set ? std::to_string(aStage.Stage.EveryMin) + "x" + std::to_string(aStage.Stage.Times) : "not set";
    }

    // Library: Raids > Ready (hotkey, cooldown, favourite, pin, random line, text file). Chains: Solo > Step.
    // Scheduled: Often (every 10, 6 times), Every (every 10), Meeting (at 19:15).
    // Schedule Chains: Commander > WvW Rally (19:45, Tue Thu, a sound) > Form Up 3x6, 1st Hour 10x6, 2nd Hour 15x2.
    struct Lib
    {
        Tree  t;
        Node* raids = t.AddFolder(nullptr, "Raids").Target;
        Node* ready = t.AddMacro(raids, "Ready").Target;
        Node* solo  = t.AddChain(nullptr, "Solo").Target;
        Node* step  = t.AddMacro(solo, "Step").Target;
        Node* often = t.AddMacro(&t.Scheduled(), "Often").Target;
        Node* every = t.AddMacro(&t.Scheduled(), "Every").Target;
        Node* meeting = t.AddMacro(&t.Scheduled(), "Meeting").Target;
        Node* group = t.AddFolder(&t.ScheduleChains(), "Commander").Target;
        Node* rally = t.AddSeries(group, "WvW Rally").Target;
        Node* form  = t.AddMacro(rally, "Form Up").Target;
        Node* first = nullptr;
        Node* second = nullptr;
        Lib()
        {
            ready->Hotkey      = Hotkey::FromString("Ctrl+F1");
            ready->CooldownSec = 30;
            ready->Favourite   = true;
            ready->RandomLine  = true;
            ready->LinkFile    = "ready.txt";
            ready->Note        = "Before each boss";
            ready->Lines.push_back({EChannel::Squad, "Ready?", "", false, "", nullptr});
            t.Pin(ready->Id);
            often->Schedule.EveryMin = every->Schedule.EveryMin = 10;
            often->Schedule.Times    = 6;
            often->Schedule.Sound.Use  = Sound::EUse::On;
            often->Schedule.Sound.Name = "chimes";
            meeting->Schedule.Kind = EKind::At;
            rally->Start.Kind    = EStart::At;
            rally->Start.At      = 19 * 60 + 45;
            rally->Start.Days    = Schedule::EDays::Chosen;
            rally->Start.DayMask = Schedule::D_Tue | Schedule::D_Thu;
            rally->SeriesSound.Use  = Sound::EUse::On;
            rally->SeriesSound.Name = "chimes";
            rally->Note = "The evening";
            form->Stage = {true, 3, 6, nullptr};
            form->Lines.push_back({EChannel::Guild, "Form up", "", false, "", nullptr});
            first = t.AddMacro(rally, "1st Hour").Target;
            first->Stage = {true, 10, 6, nullptr};
            second = t.AddMacro(rally, "2nd Hour").Target;
            second->Stage = {true, 15, 2, nullptr};
        }
    };

    void TestPlaces()
    {
        Lib l;
        CHECK(l.group && l.rally && l.form && l.first && l.second && Clean(l.t));
        Node& top = l.t.ScheduleChains();
        CHECK(l.t.Find(kScheduleChainsNodeId) == &top && !top.Parent && l.t.Find(l.form->Id) == l.form && &l.t.Top(ESection::ScheduleChains) == &top);
        CHECK(InScheduleChains(*l.form) && InScheduleChains(*l.group) && InScheduleChains(top) && !InScheduleChains(l.t.Scheduled()) && !InScheduleChains(*l.ready));
        CHECK(!InScheduled(*l.form) && !InChains(*l.rally));
        CHECK(l.rally->IsSeries() && l.rally->IsFolder() && !l.rally->IsChain() && !l.rally->IsPlainFolder());
        CHECK(l.group->IsPlainFolder() && !l.group->IsSeries() && !l.solo->IsPlainFolder() && !l.solo->IsSeries() && !l.form->IsPlainFolder());
        CHECK(SeriesOf(*l.form) == l.rally && !SeriesOf(*l.rally) && !SeriesOf(*l.step) && !ChainOf(*l.form));

        // What can't be there, or anywhere else.
        CHECK(!l.t.AddMacro(&top, "No").Ok && !l.t.AddMacro(l.group, "No").Ok && !l.t.AddFolder(l.rally, "No").Ok && !l.t.AddSeries(l.rally, "No").Ok);
        CHECK(!l.t.AddChain(&top, "No").Ok && !l.t.AddChain(l.rally, "No").Ok);
        for (Node* place : {&l.t.Root(), l.raids, &l.t.Chains(), l.solo, &l.t.Scheduled()}) CHECK(!l.t.AddSeries(place, "No").Ok);
        CHECK(!l.t.AddSeries(l.group, "wvw rally").Ok && !l.t.AddFolder(l.group, "WvW Rally").Ok); // names as anywhere
        CHECK(l.t.AddSeries(nullptr, "At the top").Target->Parent == &top);
        // Its top can't be renamed, moved, deleted or binned.
        CHECK(!l.t.Rename(top, "X").Ok && !l.t.Delete(top).Ok && !l.t.MoveToTrash(top, "x").Ok && !l.t.CanMove(top, *l.raids, EDrop::Into).Ok);
        CHECK(!l.t.ClaimReservedId(*l.group) && !l.t.MakeChainFromFolder(*l.group, nullptr).Ok && !l.t.MakeChainFromFolder(*l.rally, nullptr).Ok);
        // Six levels, the schedule chain counted.
        Node* f = l.group;
        for (int i = 2; i <= 5; i++) f = l.t.AddFolder(f, "L" + std::to_string(i)).Target;
        CHECK(l.t.AddSeries(f, "Deep").Ok && !l.t.AddSeries(l.t.AddFolder(f, "L6").Target, "Too deep").Ok);

        // A new stage starts like the one before it, the first one with the default.
        Node* s = l.t.AddSeries(nullptr, "New").Target;
        Node* one = l.t.AddMacro(s, "Stage 1").Target;
        CHECK(Timer(*one) == "15x4" && !one->SameMessage);
        one->Stage.EveryMin = 7;
        one->Stage.Extra    = std::make_shared<const json>(json{{"x", 1}});
        Node* two = l.t.AddMacro(s, "Stage 2").Target;
        CHECK(Timer(*two) == "7x4" && !two->Stage.Extra);
        two->Stage.Set = false;
        CHECK(Timer(*l.t.AddMacro(s, "Stage 3").Target) == "15x4");
        for (size_t i = 4; i <= ScheduleChain::kMaxStages; i++) CHECK(l.t.AddMacro(s, "Stage " + std::to_string(i)).Ok);
        // Full: nothing more goes in, by any way, but its stages still move.
        CHECK(!l.t.AddMacro(s, "Stage 21").Ok && !l.t.CanMove(*l.ready, *s, EDrop::Into).Ok && !l.t.CopyToSeries(*l.ready, *s).Ok && !l.t.Duplicate(*one).Ok);
        CHECK(l.t.Move(*one, *s, EDrop::Into).Ok && l.t.MoveToTrash(*one, "2026-12-28T10:00:00Z").Ok && l.t.AddMacro(s, "Stage 21").Ok);
        CHECK(!l.t.Restore(0, ERestoreTo::Original).Ok && l.t.Trash().size() == 1 && l.t.Restore(0, ERestoreTo::TopLevel).Ok && Clean(l.t));
    }

    void TestMoves()
    {
        Lib l;
        // In: the hotkey, cooldown, favourite mark, pin and schedule go. The timer: a scheduled macro's minutes and
        // count, else the one of the stage before.
        CHECK(l.t.Move(*l.ready, *l.first, EDrop::After).Ok && Order(*l.rally) == "Form Up, 1st Hour, Ready, 2nd Hour");
        CHECK(Timer(*l.ready) == "10x6" && l.ready->RandomLine && l.ready->Note == "Before each boss" && l.ready->LinkFile == "ready.txt" && Clean(l.t));
        CHECK(!l.t.IsPinned(l.ready->Id));
        CHECK(l.t.Move(*l.often, *l.form, EDrop::Before).Ok && Timer(*l.often) == "10x6" && Clean(l.t));
        CHECK(l.t.Move(*l.every, *l.rally, EDrop::Into).Ok && Timer(*l.every) == "10x4" && Clean(l.t));
        CHECK(l.t.Move(*l.meeting, *l.often, EDrop::Before).Ok && Timer(*l.meeting) == "15x4" && Clean(l.t)); // first: the default
        CHECK(l.t.Move(*l.step, *l.form, EDrop::After).Ok && Timer(*l.step) == "3x6" && Clean(l.t));
        // Within, and to another one: it keeps its own.
        CHECK(l.t.Move(*l.second, *l.form, EDrop::Before).Ok && Timer(*l.second) == "15x2");
        Node* other = l.t.AddSeries(nullptr, "Other").Target;
        CHECK(l.t.Move(*l.second, *other, EDrop::Into).Ok && Timer(*l.second) == "15x2" && Clean(l.t));
        // Out: the timer goes, and Scheduled gives a schedule.
        CHECK(l.t.Move(*l.ready, *l.raids, EDrop::Into).Ok && Clean(l.t));
        CHECK(l.t.Move(*l.step, *l.solo, EDrop::Into).Ok && Clean(l.t));
        CHECK(l.t.Move(*l.often, l.t.Scheduled(), EDrop::Into).Ok && l.often->Schedule.Kind == EKind::Every && l.often->Schedule.EveryMin == 15 && Clean(l.t));

        // Folders, chains and schedule chains stay in their own tree, and a macro never lies loose.
        Node* group2 = l.t.AddFolder(&l.t.Scheduled(), "Group").Target;
        Node* chains = l.t.AddFolder(&l.t.Chains(), "Chain group").Target;
        for (Node* folder : {l.raids, chains, group2, l.solo})
            CHECK(!l.t.CanMove(*folder, l.t.ScheduleChains(), EDrop::Into).Ok && !l.t.CanMove(*folder, *l.group, EDrop::Into).Ok && !l.t.CanMove(*folder, *l.rally, EDrop::Into).Ok);
        for (Node* mine : {l.group, l.rally})
            for (Node* place : {&l.t.Root(), l.raids, &l.t.Chains(), l.solo, &l.t.Scheduled(), group2}) CHECK(!l.t.CanMove(*mine, *place, EDrop::Into).Ok);
        CHECK(!l.t.CanMove(*l.rally, *other, EDrop::Into).Ok && !l.t.CanMove(*l.group, *other, EDrop::Into).Ok);
        CHECK(!l.t.CanMove(*l.ready, l.t.ScheduleChains(), EDrop::Into).Ok && !l.t.CanMove(*l.ready, *l.rally, EDrop::Before).Ok);
        CHECK(l.t.Move(*other, *l.group, EDrop::Into).Ok && Clean(l.t));

        // Move up / Move down never leave the schedule chain, sorting never touches its order.
        Node* a = l.rally->Children.front().get();
        CHECK(!l.t.Step(*a, -1).Target && l.t.Step(*a, 1).Target == a && l.rally->Children[1].get() == a);
        const std::string before = Order(*l.rally);
        l.t.AddFolder(l.group, "Aaa");
        l.t.SortChildren(l.t.ScheduleChains(), true);
        l.t.SortChildren(*l.rally, true);
        CHECK(Order(*l.rally) == before && l.group->Children.front()->Name == "Aaa" && Clean(l.t));
    }

    void TestCopies()
    {
        Lib l;
        Result r = l.t.CopyToSeries(*l.ready, *l.rally);
        CHECK(r.Ok && r.Target && r.Target == l.rally->Children.back().get() && r.Note.empty() && Clean(l.t));
        if (!r.Target) return;
        CHECK(r.Target->Id != l.ready->Id && Timer(*r.Target) == "15x2" && r.Target->RandomLine && r.Target->LinkFile.empty() && r.Target->Note == "Before each boss");
        CHECK(l.ready->Favourite && !l.ready->Hotkey.Empty() && l.t.IsPinned(l.ready->Id)); // the macro isn't changed
        r = l.t.CopyToSeries(*l.ready, *l.rally);
        CHECK(r.Ok && r.Target->Name == "Ready (2)" && !r.Note.empty());
        CHECK(Timer(*l.t.CopyToSeries(*l.often, *l.rally).Target) == "10x6" && Timer(*l.t.CopyToSeries(*l.every, *l.rally).Target) == "10x4");
        CHECK(Timer(*l.t.CopyToSeries(*l.form, *l.rally).Target) == "3x6"); // a stage: its own
        l.step->RandomLine = true; // a stale one on a chain's macro isn't used
        CHECK(!l.t.CopyToSeries(*l.step, *l.rally).Target->RandomLine);
        CHECK(!l.t.CopyToSeries(*l.raids, *l.rally).Ok && !l.t.CopyToSeries(*l.ready, *l.group).Ok && !l.t.CopyToSeries(*l.ready, *l.solo).Ok);
        // Out, and within.
        CHECK(l.t.CopyToChain(*l.form, *l.solo).Ok && l.t.CopyToScheduled(*l.form, nullptr).Target->Schedule.Kind == EKind::Every && Clean(l.t));
        r = l.t.Duplicate(*l.form);
        CHECK(r.Ok && l.rally->Children[1].get() == r.Target && r.Target->Name == "Form Up (3)" && Timer(*r.Target) == "3x6" && Clean(l.t));
        // What a box runs.
        const ScheduleChain::Plan p = PlanOf(*l.rally);
        CHECK(p.Stages.size() == l.rally->Children.size() && p.Stages[0].Id == l.form->Id && p.Stages[0].Time.EveryMin == 3 && ScheduleChain::SameStart(p.Begin, l.rally->Start));
    }

    void TestTrash()
    {
        Lib l;
        const char* when = "2026-12-28T10:00:00Z";
        const uint64_t firstId = l.first->Id, rallyId = l.rally->Id;
        CHECK(l.t.MoveToTrash(*l.first, when).Ok && l.t.Trash()[0].From == ESection::ScheduleChains);
        CHECK(Tree::FromPathText(l.t.Trash()[0]) == "Schedule Chains > Commander > WvW Rally" && l.t.OriginalFolderExists(0));
        Result r = l.t.Restore(0, ERestoreTo::Original);
        CHECK(r.Ok && Order(*l.rally) == "Form Up, 1st Hour, 2nd Hour" && Timer(*r.Target) == "10x6" && Clean(l.t));
        // To the top level: the library's, without its timer.
        CHECK(l.t.MoveToTrash(*l.t.Find(firstId), when).Ok);
        r = l.t.Restore(0, ERestoreTo::TopLevel);
        CHECK(r.Ok && r.Target->Parent == &l.t.Root() && Clean(l.t));
        // Its chain gone: made again, as a schedule chain in its folder.
        CHECK(l.t.Move(*r.Target, *l.rally, EDrop::Into).Ok && l.t.MoveToTrash(*l.t.Find(firstId), when).Ok && l.t.MoveToTrash(*l.rally, when).Ok);
        CHECK(!l.t.OriginalFolderExists(1) && !l.t.Restore(1, ERestoreTo::Original).Ok);
        r = l.t.Restore(1, ERestoreTo::RecreateFolders);
        CHECK(r.Ok && r.Target->Parent->IsSeries() && r.Target->Parent->Name == "WvW Rally" && r.Target->Parent->Parent == l.group && Clean(l.t));
        // The chain itself, whole.
        r = l.t.Restore(0, ERestoreTo::Original);
        CHECK(r.Ok && r.Target->Id == rallyId && r.Target->Name == "WvW Rally (2)" && r.Target->Start.At == 1185 && r.Target->Children.size() == 2 && Clean(l.t));
        CHECK(l.t.MoveToTrash(*r.Target, when).Ok && l.t.Restore(0, ERestoreTo::TopLevel).Target->Parent == &l.t.ScheduleChains() && Clean(l.t));
        CHECK(l.t.MoveToTrash(*l.t.Find(rallyId), when).Ok && Tree::FromPathText(l.t.Trash()[0]) == "the top of Schedule Chains" && l.t.OriginalFolderExists(0));
    }

    void TestFormat()
    {
        CHECK(kFormatVersion == 4 && kFormatWithScheduleChains == 4);
        Tree t;
        t.AddMacro(nullptr, "M");
        const json before = t.ToJson();
        CHECK(!t.HasScheduleChains() && t.Format() == 1 && !before.contains("schedule_chains"));
        Node* s = t.AddSeries(nullptr, "S").Target;
        CHECK(t.HasScheduleChains() && t.Format() == 4 && t.ToJson()["format"] == 4 && !t.ToJson().contains("scheduled") && !t.HasScheduled());
        CHECK(t.MoveToTrash(*s, "2026-12-28T10:00:00Z").Ok && t.Format() == 4); // still in the bin
        CHECK(t.ToJson()["schedule_chains"]["trash"].size() == 1 && !t.ToJson().contains("trash"));
        t.EmptyTrash();
        CHECK(t.Format() == 1 && t.ToJson() == before); // gone: exactly as before
        t.AddMacro(&t.Scheduled(), "S");
        CHECK(t.Format() == 3);
        Tree newer;
        CHECK(newer.FromJson(json::parse(R"({"format":5,"root":{"children":[]}})")) && newer.FromNewerVersion() && newer.Format() == 5);
        // The older formats are read and written as they were.
        for (const char* old : {"macros_format1.json", "macros_format2.json", "macros_format3.json"})
        {
            Tree o;
            CHECK(o.FromJson(json::parse(ReadSample(old))) && !o.HasScheduleChains() && o.Format() == o.FormatRead());
        }
    }

    void TestSample()
    {
        const std::string text = ReadSample("macros_format4.json");
        CHECK(!text.empty());
        if (text.empty()) return;
        Tree t;
        std::vector<std::string> w;
        CHECK(t.FromJson(json::parse(text), &w) && w.empty() && t.FormatRead() == 4 && t.Format() == 4 && !t.FromNewerVersion() && Clean(t));
        Node* group = Child(t.ScheduleChains(), "Commander");
        Node* rally = group ? Child(*group, "WvW rally") : nullptr;
        CHECK(rally && rally->IsSeries() && Order(*rally) == "Form up, 1st hour, 2nd hour");
        if (!rally) return;
        CHECK(ScheduleChain::StartWords(rally->Start, true) == "7:45 pm, Tue, Thu" && rally->SeriesSound.Name == "chimes" && rally->Note == "Reset nights");
        CHECK(Timer(*rally->Children[0]) == "3x6" && Timer(*rally->Children[2]) == "15x2" && rally->Children[2]->SameMessage && rally->Children[0]->RandomLine);
        Node* training = Child(t.ScheduleChains(), "Boss training");
        CHECK(training && training->Start.Kind == EStart::None && Timer(*training->Children[1]) == "not set");
        Node* later = Child(t.ScheduleChains(), "Every two hours");
        CHECK(later && later->Start.Kind == EStart::Unknown && HasNewerData(*later) && !HasNewerData(*training));
        CHECK(t.Trash().size() == 2 && t.Trash()[0].From == ESection::ScheduleChains && t.OriginalFolderExists(0));
        const json j = t.ToJson();
        CHECK(j["schedule_chains"] == json::parse(text)["schedule_chains"]); // written as it was read
        Tree back;
        CHECK(back.FromJson(j, &w) && w.empty() && back.ToJson() == j);
    }

    // What a newer version adds is kept and written back.
    void TestUnknownFields()
    {
        const json j = json::parse(R"({"format":4,"root":{"children":[]},"schedule_chains":{"layout":"grid","children":[
            {"type":"schedule_chain","id":"0000000000000001","name":"C","expanded":true,"icon":"bell","sound":"bell",
             "start":{"kind":"at","at":"19:45","days":"daily","zone":"home"},"children":[
              {"type":"macro","id":"0000000000000002","name":"S","lines":[],"glow":1,"stage":{"every_min":3,"times":6,"after":"boss"}}]},
            {"type":"schedule_chain","id":"0000000000000003","name":"D","expanded":true,"start":{"kind":"utc","at":7,"every_min":120},"children":[]},
            {"type":"schedule_chain","id":"0000000000000004","name":"E","expanded":true,"start":{"kind":"unset"},"children":[]}]}})");
        Tree t;
        std::vector<std::string> w;
        CHECK(t.FromJson(j, &w) && w.empty() && t.ToJson()["schedule_chains"] == j["schedule_chains"]);
        CHECK(HasNewerData(*t.Find(1)) && HasNewerData(*t.Find(2)) && HasNewerData(*t.Find(3)) && !HasNewerData(*t.Find(4)));
        CHECK(t.Find(4)->Start.Kind == EStart::NotSet);
        CHECK(t.Duplicate(*t.Find(2)).Target->Stage.Extra && t.ToJson()["schedule_chains"]["children"][0]["children"][1]["stage"]["after"] == "boss");
        // The section's own field alone keeps the section.
        Tree only;
        CHECK(only.FromJson(json::parse(R"({"format":4,"root":{"children":[]},"schedule_chains":{"children":[],"layout":"grid"}})")) && only.Format() == 4);
    }

    // A hand-edited or hostile file: never a crash, never a lost message because of a timer or start time.
    void TestHostile()
    {
        const json j = json::parse(R"({"format":4,
            "root":{"children":[
              {"type":"schedule_chain","id":"0000000000000001","name":"In the library","children":[]},
              {"type":"macro","id":"53434843484E3031","name":"Takes the id","lines":[],"stage":{"every_min":3,"times":6},"same_message":true},
              {"type":"folder","id":"0000000000000002","name":"F","start":{"kind":"at","at":"19:45","days":"daily"},"sound":"chimes","children":[]}]},
            "chains":{"children":[{"type":"schedule_chain","name":"In Chains","children":[]},
              {"type":"chain","id":"0000000000000003","name":"C","children":[{"type":"macro","name":"Step","lines":[],"stage":{"every_min":3,"times":6}}]}]},
            "scheduled":{"children":[{"type":"schedule_chain","name":"In Scheduled","children":[]},
              {"type":"macro","name":"M","lines":[],"stage":{"every_min":3,"times":6},"schedule":{"kind":"every","every_min":15}}]},
            "schedule_chains":{"children":[
              {"type":"chain","name":"A chain","children":[]},
              {"type":"macro","name":"Loose","lines":[]},
              {"type":"folder","id":"4558414D504C4531","name":"Takes Examples","favourite":true,"pack":{"id":"some-pack","version":1},"children":[{"type":"macro","name":"Loose too","lines":[]}]},
              {"type":"schedule_chain","id":"0000000000000010","name":"Bad start","favourite":true,"start":{"kind":"at","at":"7:45","days":"daily"},"sound":7,"children":[
                {"type":"schedule_chain","name":"Inside","children":[]}, {"type":"folder","name":"Folder inside","children":[]}, 42,
                {"type":"macro","id":"0000000000000011","name":"First","same_message":true,"hotkey":"Ctrl+F2","cooldown_sec":10,"favourite":true,
                 "lines":[{"channel":"say","message":"kept"}],"stage":{"every_min":0,"times":6},"schedule":{"kind":"every","every_min":15}},
                {"type":"macro","id":"0000000000000012","name":"Ticked","same_message":true,"random_line":true,"link_file":"x.txt",
                 "lines":[{"channel":"say","message":"ignored"}],"stage":[1]},
                {"type":"macro","id":"0000000000000013","name":"Not a tick","same_message":"yes","lines":[{"channel":"say","message":"own"}],"stage":{"every_min":5,"times":2}}]},
              {"type":"schedule_chain","id":"0000000000000014","name":"No start","start":null,"children":[]}]}})");
        Tree t;
        std::vector<std::string> w;
        CHECK(t.FromJson(j, &w) && Clean(t));
        const auto said = [&w](const char* aText) {
            size_t n = 0;
            for (const std::string& s : w) n += s.find(aText) != std::string::npos;
            return n;
        };
        CHECK(said("Skipped a schedule chain outside the Schedule Chains section.") == 3 && said("Skipped a schedule chain inside another one.") == 1);
        CHECK(said("Skipped a folder inside a schedule chain.") == 1 && said("that isn't in a schedule chain.") == 2 && said("Skipped a chain outside the Chains section.") == 1);
        CHECK(said("its start time isn't valid") == 2 && said("its timer isn't valid") == 2 && said("its sound isn't valid") == 1);
        CHECK(said("\"First\": it's the first stage") == 1 && said("\"Not a tick\"") == 1 && said("hotkey was removed") == 1);
        CHECK(said("only a schedule chain and its stages") == 4 && said("its schedule was removed") == 1);
        CHECK(t.Root().Children.size() == 2 && t.Root().Children[0]->Id != kScheduleChainsNodeId && t.Find(kScheduleChainsNodeId) == &t.ScheduleChains());
        CHECK(Order(t.ScheduleChains()) == "Takes Examples, Bad start, No start" && t.ScheduleChains().Children[0]->Id != kReservedExamplesId);
        const Node* bad = t.Find(0x10);
        CHECK(bad && bad->Start.Kind == EStart::NotSet && t.Find(0x14)->Start.Kind == EStart::NotSet && Order(*bad) == "First, Ticked, Not a tick");
        CHECK(t.Find(0x11)->Lines.size() == 1 && !t.Find(0x11)->SameMessage && Timer(*t.Find(0x11)) == "not set");
        CHECK(t.Find(0x12)->SameMessage && Timer(*t.Find(0x12)) == "not set" && !t.Find(0x13)->SameMessage && t.Find(0x13)->Lines.size() == 1);
        // Saved again it's clean, and a start time that couldn't be read never becomes "no start time".
        Tree back;
        w.clear();
        CHECK(back.FromJson(t.ToJson(), &w) && w.empty() && Clean(back) && back.Find(0x10)->Start.Kind == EStart::NotSet);

        // 25 stages: the first 20, said once.
        json many = json::array();
        for (int i = 1; i <= 25; i++) many.push_back({{"type", "macro"}, {"name", "S" + std::to_string(i)}, {"lines", json::array()}});
        const json big{{"format", 4}, {"root", {{"children", json::array()}}},
                       {"schedule_chains", {{"children", json::array({{{"type", "schedule_chain"}, {"id", "0000000000000001"}, {"name", "Big"}, {"children", many}}})}}}};
        Tree tb;
        w.clear();
        CHECK(tb.FromJson(big, &w) && tb.Find(1)->Children.size() == 20 && tb.Find(1)->Children.back()->Name == "S20" && said("\"Big\" has more than 20 stages") == 1);
        // The section itself.
        for (const char* wrong : {"[]", "null", "3", "\"x\"", "true"})
        {
            Tree b;
            w.clear();
            CHECK(b.FromJson(json{{"format", 4}, {"root", {{"children", json::array()}}}, {"schedule_chains", json::parse(wrong)}}, &w) && w.size() == 1 && !b.HasScheduleChains());
        }
        // Its bin: a macro there came from a schedule chain, and a tick has nothing to point at.
        Tree bin;
        CHECK(bin.FromJson(json::parse(R"({"format":4,"root":{"children":[]},"schedule_chains":{"children":7,"trash":[
            {"item":{"type":"chain","name":"C","children":[]}}, 5, {"item":7},
            {"item":{"type":"macro","id":"0000000000000002","name":"M","hotkey":"Ctrl+F2","same_message":true,"lines":[{"channel":"say","message":"hi"}],"stage":{"every_min":3,"times":6}},
             "from_ids":["0000000000000009"],"from_names":["X"],"from_index":3,"deleted_at":"2026-12-28T10:00:00Z"}]}})")));
        CHECK(bin.Trash().size() == 1 && bin.Trash()[0].Item->Hotkey.Empty() && !bin.Trash()[0].Item->SameMessage && bin.Trash()[0].Item->Lines.size() == 1);
        CHECK(bin.Restore(0, ERestoreTo::RecreateFolders).Ok && Clean(bin) && bin.ScheduleChains().Children[0]->IsSeries());
    }

    Line Say(const char* aText) { return {EChannel::Say, aText, "", false, "", nullptr}; }

    std::string TextOf(const Node& aStage)
    {
        const Node& m = MessageOf(aStage);
        return m.Lines.empty() ? "" : m.Lines[0].Message;
    }

    // Each stage's name, whether it's ticked (*) and what it says: "A:a, B*:a".
    std::string Said(const Node& aSeries)
    {
        std::string s;
        for (const auto& c : aSeries.Children) s += (s.empty() ? "" : ", ") + c->Name + (c->SameMessage ? "*:" : ":") + TextOf(*c);
        return s;
    }

    // A (own "a"), B and C (ticked), D (own "d", one line at random), E (ticked).
    struct Msg
    {
        Tree  t;
        Node* s = t.AddSeries(nullptr, "S").Target;
        Node* a = Own("A", "a");
        Node* b = Ticked("B");
        Node* c = Ticked("C");
        Node* d = Own("D", "d");
        Node* e = Ticked("E");
        Msg() { d->RandomLine = true; }
        Node* Own(const char* aName, const char* aText)
        {
            Node* n = t.AddMacro(s, aName).Target;
            n->Lines.push_back(Say(aText));
            return n;
        }
        Node* Ticked(const char* aName)
        {
            Node* n = t.AddMacro(s, aName).Target;
            CHECK(t.SetSameMessage(*n, true).Ok);
            return n;
        }
    };

    void TestSameMessage()
    {
        Msg m;
        CHECK(Said(*m.s) == "A:a, B*:a, C*:a, D:d, E*:d" && Clean(m.t));
        CHECK(&MessageOf(*m.c) == m.a && &MessageOf(*m.e) == m.d && &MessageOf(*m.a) == m.a && &MessageOf(*m.s) == m.s);
        CHECK(SendsRandomLine(*m.e) && !SendsRandomLine(*m.b));
        // An edit of A made on the node itself, as a link file does it.
        m.a->Lines = {Say("new")};
        CHECK(Said(*m.s) == "A:new, B*:new, C*:new, D:d, E*:d");
        m.a->Lines[0].UnknownChannel = "carrier_pigeon";
        CHECK(HasUnknownChannel(*m.c) && !HasUnknownChannel(*m.e));
        m.a->Lines = {Say("a")};
        // Off: the text stays, and C follows B. On again: its own text goes, and so does what E follows.
        CHECK(m.t.SetSameMessage(*m.b, false).Ok && !m.b->SameMessage && &MessageOf(*m.c) == m.b && Said(*m.s) == "A:a, B:a, C*:a, D:d, E*:d");
        CHECK(m.t.SetSameMessage(*m.e, false).Ok && m.e->RandomLine && m.t.SetSameMessage(*m.e, true).Ok && !m.e->RandomLine);
        m.d->LinkFile = "d.txt";
        CHECK(m.t.SetSameMessage(*m.d, true).Ok && m.d->Lines.empty() && m.d->LinkFile.empty() && !m.d->RandomLine && TextOf(*m.e) == "a" && Clean(m.t));
        // Never the first stage, a chain, or a macro anywhere else.
        CHECK(!m.t.SetSameMessage(*m.a, true).Ok && !m.t.SetSameMessage(*m.s, true).Ok && !m.t.SetSameMessage(*m.t.AddMacro(nullptr, "X").Target, true).Ok);
        CHECK(m.t.SetSameMessage(*m.a, false).Ok && TextOf(*m.a) == "a");
    }

    // No stage's text changes when stages are moved, deleted, added or copied in.
    void TestTextsStay()
    {
        const char* when = "2026-12-28T10:00:00Z";
        {
            Msg m;
            CHECK(m.t.Delete(*m.a).Ok && Said(*m.s) == "B:a, C*:a, D:d, E*:d" && Clean(m.t));
        }
        {
            Msg m;
            CHECK(m.t.Move(*m.d, *m.b, EDrop::Before).Ok && Said(*m.s) == "A:a, D:d, B:a, C*:a, E:d" && m.e->RandomLine && Clean(m.t));
        }
        {
            Msg m;
            CHECK(m.t.Move(*m.e, *m.a, EDrop::Before).Ok && Said(*m.s) == "E:d, A:a, B*:a, C*:a, D:d" && Clean(m.t));
        }
        {
            Msg m;
            CHECK(m.t.Shift(*m.a, 1) && Said(*m.s) == "B:a, A:a, C*:a, D:d, E*:d" && m.t.Step(*m.d, 1).Ok && Said(*m.s) == "B:a, A:a, C*:a, E:d, D:d" && Clean(m.t));
        }
        {
            Msg m; // the bin, and back at its old place
            const uint64_t id = m.a->Id;
            CHECK(m.t.MoveToTrash(*m.a, when).Ok && Said(*m.s) == "B:a, C*:a, D:d, E*:d");
            CHECK(m.t.Restore(0, ERestoreTo::Original).Ok && Said(*m.s) == "A:a, B:a, C*:a, D:d, E*:d" && m.t.Find(id));
            CHECK(m.t.MoveToTrash(*m.e, when).Ok && Said(*m.s) == "A:a, B:a, C*:a, D:d"); // the last: no tick changes
            CHECK(!m.t.Trash()[0].Item->SameMessage && m.t.Trash()[0].Item->Lines.size() == 1 && m.t.Trash()[0].Item->RandomLine);
            CHECK(m.t.CopyToTrash(*m.c, when).Ok && !m.t.Trash()[0].Item->SameMessage && m.t.Trash()[0].Item->Lines.size() == 1 && m.c->SameMessage);
            CHECK(m.t.Restore(0, ERestoreTo::Original).Ok && Clean(m.t));
        }
        {
            Msg m; // a restored stage between a ticked one and its message
            CHECK(m.t.MoveToTrash(*m.d, when).Ok && Said(*m.s) == "A:a, B*:a, C*:a, E:d");
            CHECK(m.t.SetSameMessage(*m.e, true).Ok && Said(*m.s) == "A:a, B*:a, C*:a, E*:a");
            CHECK(m.t.Restore(0, ERestoreTo::Original).Ok && Said(*m.s) == "A:a, B*:a, C*:a, D:d, E:a" && Clean(m.t));
        }
        {
            Msg m; // in, out and duplicated
            Node* lib = m.t.AddMacro(nullptr, "Lib").Target;
            lib->Lines.push_back(Say("lib"));
            CHECK(m.t.Move(*lib, *m.a, EDrop::After).Ok && Said(*m.s) == "A:a, Lib:lib, B:a, C*:a, D:d, E*:d");
            CHECK(m.t.CopyToSeries(*m.c, *m.s).Ok && Said(*m.s) == "A:a, Lib:lib, B:a, C*:a, D:d, E*:d, C (2):a");
            CHECK(m.t.Duplicate(*m.c).Ok && m.t.Duplicate(*m.d).Ok && Said(*m.s) == "A:a, Lib:lib, B:a, C*:a, C (3)*:a, D:d, D (2):d, E*:d, C (2):a");
            CHECK(m.t.Move(*m.c, m.t.Root(), EDrop::Into).Ok && !m.c->SameMessage && TextOf(*m.c) == "a" && Clean(m.t));
        }
        {
            Msg m; // each place a ticked stage can go to
            Node* chain = m.t.AddChain(nullptr, "Chain").Target;
            Node* other = m.t.AddSeries(nullptr, "Other").Target;
            m.d->LinkFile = "d.txt";
            CHECK(TextOf(*m.t.CopyToChain(*m.b, *chain).Target) == "a" && TextOf(*m.t.CopyToScheduled(*m.b, nullptr).Target) == "a");
            const Node* copy = m.t.CopyToSeries(*m.e, *other).Target;
            CHECK(TextOf(*copy) == "d" && copy->RandomLine && copy->LinkFile.empty() && !copy->SameMessage);
            CHECK(m.t.Move(*m.e, *other, EDrop::Into).Ok == false); // its copy has the name
            for (Node* n : {chain, other}) CHECK(m.t.Rename(*n->Children[0], "Copy").Ok);
            CHECK(m.t.Move(*m.b, *chain, EDrop::Into).Ok && TextOf(*m.b) == "a" && m.t.Move(*m.c, m.t.Scheduled(), EDrop::Into).Ok && TextOf(*m.c) == "a");
            CHECK(m.t.Move(*m.e, *other, EDrop::Into).Ok && TextOf(*m.e) == "d" && !m.e->SameMessage && m.e->LinkFile.empty() && Clean(m.t));
        }
        {
            Msg m; // saved without a text, and the same once read
            const json j = m.t.ToJson();
            const json& b = j["schedule_chains"]["children"][0]["children"][1];
            CHECK(b["same_message"] == true && !b.contains("lines") && !b.contains("random_line") && !b.contains("link_file"));
            Tree back;
            std::vector<std::string> w;
            CHECK(back.FromJson(j, &w) && w.empty() && Said(*back.Find(m.s->Id)) == Said(*m.s) && SendsRandomLine(*back.Find(m.e->Id)));
        }
    }

    void TestExchange()
    {
        Msg m;
        m.s->Note         = "Every week";
        m.s->Start.Kind   = EStart::At;
        m.s->SeriesSound  = {Sound::EUse::On, "chimes"};
        m.a->LinkFile     = "a.txt";
        m.a->Note         = "First";
        m.a->Stage        = {true, 3, 6, nullptr};
        Node* group = m.t.AddFolder(&m.t.ScheduleChains(), "Group").Target;
        m.t.AddSeries(group, "Inner");
        m.t.AddMacro(nullptr, "Lib");
        const std::string said = Said(*m.s);

        // Out and in: whole, with new ids, at the top of Schedule Chains, never merged.
        const json e = Exchange::ExportJson({&m.t.ScheduleChains()}, m.t.Format());
        CHECK(e["format"] == 4 && e["kind"] == "export" && e["root"]["children"].empty() && e["schedule_chains"]["children"].size() == 2 && !e["schedule_chains"].contains("trash"));
        CHECK(e.dump().find("a.txt") == std::string::npos);
        const Exchange::Package p = Exchange::FromJsonText(e.dump());
        CHECK(p.Ok() && p.Warnings.empty() && Clean(p.Items));
        Tree mine;
        Node* target = mine.AddFolder(nullptr, "Target").Target;
        Exchange::Options o;
        o.FolderConflict = o.MacroConflict = Exchange::EChoice::Merge;
        Exchange::Plan plan = Exchange::BuildPlan(mine, *target, p.Items, o);
        CHECK(plan.Items.empty() && plan.ScheduleChainItems.size() == 2 && plan.NewMacros == 5 && plan.NewFolders == 3);
        CHECK(!Exchange::CanMerge(*plan.ScheduleChainItems[0].Src) && !Exchange::CanMerge(*plan.ScheduleChainItems[1].Src));
        CHECK(Exchange::Apply(mine, *target, plan, o) == 8 && target->Children.empty() && Clean(mine));
        Node* s = Child(mine.ScheduleChains(), "S");
        CHECK(s && s->Id != m.s->Id && Said(*s) == said && s->Note == "Every week" && ScheduleChain::SameStart(s->Start, m.s->Start) && s->SeriesSound.Name == "chimes");
        CHECK(s && Timer(*s->Children[0]) == "3x6" && s->Children[0]->LinkFile.empty() && s->Children[3]->RandomLine);
        if (!s) return;
        CHECK(Exchange::Apply(mine, *target, Exchange::BuildPlan(mine, *target, p.Items, o), o) == 8);
        CHECK(Order(mine.ScheduleChains()) == "S, Group, S (2), Group (2)" && s->Children.size() == 5 && Clean(mine));
        // Replace: the import's stages, start time and sound.
        o.FolderConflict = Exchange::EChoice::Replace;
        s->Start = {};
        Exchange::Apply(mine, *target, Exchange::BuildPlan(mine, *target, p.Items, o), o);
        CHECK(s->Start.Kind == EStart::At && Said(*s) == said && Clean(mine));
        // Stage A left out: B gets the text, and C follows it.
        Tree some;
        Exchange::Options pickSome;
        Exchange::SetSelected(pickSome, *Child(*Child(p.Items.ScheduleChains(), "S"), "A"), false);
        Exchange::Apply(some, some.Root(), Exchange::BuildPlan(some, some.Root(), p.Items, pickSome), pickSome);
        CHECK(Said(*Child(some.ScheduleChains(), "S")) == "B:a, C*:a, D:d, E*:d" && Clean(some));
        Exchange::SelectAll(pickSome, p.Items, false);
        CHECK(Exchange::BuildPlan(some, some.Root(), p.Items, pickSome).Changes() == 0);

        // A share code: the same, without the notes.
        const Exchange::Package code = Exchange::FromText("x", Exchange::ShareCodeText(*m.s, m.t.Format()));
        const Node* cs = code.Ok() ? Child(code.Items.ScheduleChains(), "S") : nullptr;
        CHECK(cs && code.Warnings.empty() && Said(*cs) == said && cs->Note.empty() && cs->Children[0]->Note.empty() && cs->Start.Kind == EStart::At && Timer(*cs->Children[0]) == "3x6");

        // One stage on its own: an ordinary macro with the text it shows.
        json one = Exchange::ExportJson({m.e}, 1);
        const json& stage = one["root"]["children"][0];
        CHECK(one["format"] == 1 && !one.contains("schedule_chains") && !stage.contains("stage") && !stage.contains("same_message"));
        CHECK(stage["lines"][0]["message"] == "d" && stage["random_line"] == true);

        // The Export window's ticks.
        Exchange::Pick pick;
        Exchange::SetPicked(pick, *m.b, true);
        size_t folders = 0, macros = 0;
        Exchange::CountPicked(pick, m.t, folders, macros);
        CHECK(folders == 1 && macros == 1 && Exchange::IsPartlyPicked(pick, *m.s));
        json some1 = Exchange::ExportPickedJson(m.t, pick);
        const json& only = some1["schedule_chains"]["children"][0]["children"];
        CHECK(some1["format"] == 4 && only.size() == 1 && only[0]["lines"][0]["message"] == "a" && !only[0].contains("same_message") && only[0].contains("stage"));
        for (Node* n : {m.c, m.e}) Exchange::SetPicked(pick, *n, true);
        CHECK(Said(*Child(Exchange::FromJsonText(Exchange::ExportPickedText(m.t, pick)).Items.ScheduleChains(), "S")) == "B:a, C*:a, E:d");
        Exchange::PickAll(pick, m.t, true);
        CHECK(Exchange::IsPicked(pick, *m.e) && Exchange::ExportPickedJson(m.t, pick)["schedule_chains"]["children"] == e["schedule_chains"]["children"]);

        // A whole library: into a folder of its own, without its trash bin.
        m.t.MoveToTrash(*m.d, "2026-12-28T10:00:00Z");
        Exchange::Package lib = Exchange::FromJsonText(m.t.ToJson().dump());
        const Node* wrapped = Exchange::WrapInFolder(lib, "From Alex");
        CHECK(lib.Ok() && lib.Items.Trash().empty() && wrapped && wrapped == lib.Items.Root().Children[0].get());
        CHECK(Order(lib.Items.ScheduleChains()) == "From Alex" && Child(*lib.Items.ScheduleChains().Children[0], "S") && Clean(lib.Items));
        Exchange::Package bare = Exchange::FromJsonText(e.dump());
        wrapped = Exchange::WrapInFolder(bare, "Bare");
        CHECK(wrapped && wrapped == bare.Items.ScheduleChains().Children[0].get());

        // Wrong or newer: said, and nothing lost beside it.
        json odd = e;
        odd["schedule_chains"]["children"][0]["start"]["at"] = "7:45";
        odd["schedule_chains"]["children"][0]["children"][0]["stage"]["times"] = 100;
        const Exchange::Package w = Exchange::FromJsonText(odd.dump());
        CHECK(w.Ok() && w.Warnings.size() == 2 && Said(*w.Items.ScheduleChains().Children[0]) == said);
        odd = e;
        odd["schedule_chains"]["children"][0]["start"] = {{"kind", "utc"}, {"every_min", 120}};
        const Exchange::Package newer = Exchange::FromJsonText(odd.dump());
        plan = Exchange::BuildPlan(some, some.Root(), newer.Items, {});
        CHECK(newer.Ok() && plan.FromNewer == 1 && plan.ScheduleChainItems[0].FromNewer);

        // A pack's mark never goes on, or stays on, a folder there.
        json marked = Exchange::ExportJson({group, m.t.Root().Children[0].get()}, 1);
        marked["pack"] = {{"id", "some-pack"}, {"version", 1}};
        marked["schedule_chains"]["children"][0]["pack"] = marked["pack"];
        const Exchange::Package pk = Exchange::FromJsonText(marked.dump());
        CHECK(pk.Ok() && pk.Items.ScheduleChains().Children.size() == 1 && !pk.Items.ScheduleChains().Children[0]->Pack);
    }

    // Too deep for the library: left out whole and said, never taken apart. Its stages can't be anywhere else.
    void TestImportTooDeep()
    {
        for (const bool chain : {false, true})
        {
            Tree from;
            Node* at = chain ? &from.Chains() : &from.ScheduleChains();
            for (int i = 1; i < kMaxFolderDepth; i++) at = from.AddFolder(at, "L" + std::to_string(i)).Target;
            Node* deep = chain ? from.AddChain(at, "Deep").Target : from.AddSeries(at, "Deep").Target;
            from.AddMacro(deep, "One");
            from.AddMacro(deep, "Two");
            Exchange::Package lib = Exchange::FromJsonText(from.ToJson().dump());
            Exchange::WrapInFolder(lib, "From Alex"); // one level more
            for (const bool flatten : {false, true})
            {
                Tree to;
                Exchange::Options o;
                o.Flatten = flatten;
                const Exchange::Plan plan = Exchange::BuildPlan(to, to.Root(), lib.Items, o);
                CHECK(plan.TooDeep == 3 && plan.NewMacros == 0 && plan.NewFolders == static_cast<size_t>(kMaxFolderDepth));
                CHECK(Exchange::Apply(to, to.Root(), plan, o) == plan.Changes() && Clean(to));
            }
        }
    }

    // Until the preview shows them they're taken out of an import, and that's said.
    void TestLeftOut()
    {
        Msg m;
        Node* loose = m.t.AddMacro(nullptr, "Loose").Target;
        Exchange::Package both = Exchange::FromJsonText(Exchange::ExportJson({loose, m.s}).dump());
        CHECK(both.Ok() && both.Warnings.empty());
        Exchange::LeaveOutScheduleChains(both);
        CHECK(both.Ok() && !both.Items.HasScheduleChains() && both.Items.Root().Children.size() == 1 && both.Warnings.size() == 1);
        Exchange::LeaveOutScheduleChains(both);
        CHECK(both.Ok() && both.Warnings.size() == 1); // nothing left to take out
        Exchange::Package only = Exchange::FromJsonText(Exchange::ExportJson({m.s}).dump());
        Exchange::LeaveOutScheduleChains(only);
        CHECK(!only.Ok()); // nothing else in it
        Exchange::Package bad = Exchange::FromJsonText("{");
        const std::string error = bad.Error;
        Exchange::LeaveOutScheduleChains(bad);
        CHECK(!bad.Ok() && bad.Error == error);
        // A stage as text has the message it shows.
        CHECK(Exchange::ExportText(*m.b) == Exchange::ExportText(*m.a) && !Exchange::ExportText(*m.b).empty());
    }

    void TestCopier()
    {
        Lib l;
        l.t.MoveToTrash(*l.second, "2026-12-28T10:00:00Z");
        l.t.MoveToTrash(*l.meeting, "2026-12-28T10:01:00Z");
        for (const size_t slice : {size_t{1}, size_t{2}, size_t{1000}})
        {
            TreeCopier c;
            c.Start(l.t);
            while (!c.Step(slice)) {}
            const auto copy = c.Take();
            CHECK(copy && copy->ToJson() == l.t.ToJson() && copy->Format() == 4 && Clean(*copy));
            CHECK(copy && copy->Find(l.form->Id) && copy->Find(l.form->Id) != l.form && InScheduleChains(*copy->Find(l.form->Id)));
        }
        const auto one = CopyOf(*l.rally);
        CHECK(one->IsSeries() && one->Start.At == 1185 && one->SeriesSound.Name == "chimes" && Timer(*one->Children[0]) == "3x6");
    }
}

void RunSeriesTests()
{
    TestPlaces();
    TestMoves();
    TestCopies();
    TestTrash();
    TestFormat();
    TestSample();
    TestUnknownFields();
    TestHostile();
    TestSameMessage();
    TestTextsStay();
    TestExchange();
    TestImportTooDeep();
    TestLeftOut();
    TestCopier();
}
