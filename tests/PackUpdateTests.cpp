// SPDX-License-Identifier: LGPL-3.0-only
// Tests for src/PackUpdate.* (updating a pack of the macro pack library without losing the player's own changes).

#include <algorithm>
#include <ctime>
#include <functional>
#include <initializer_list>
#include <map>
#include <memory>
#include <set>
#include <string>
#include <utility>
#include <vector>

#include <nlohmann/json.hpp>

#include "Exchange.h"
#include "MacroTree.h"
#include "PackLibrary.h"
#include "PackMark.h"
#include "PackUpdate.h"
#include "TestCheck.h"

namespace
{
    using MacroTree::EChannel;
    using MacroTree::Node;
    using MacroTree::Tree;
    using PackUpdate::SameContent;
    using PackUpdate::SameNote;

    const std::string& SourceLine()
    {
        static const std::string s_Line = Exchange::SourceNoteLine(Exchange::ESource::PackLibrary, 1798279200);
        return s_Line;
    }

    void TestSameNote()
    {
        const std::string  p    = "The camp's champions.\nStart at the north gate.";
        const std::string& line = SourceLine();
        CHECK(SameNote(p, p) && SameNote("", ""));
        CHECK(SameNote(line + "\n" + p, p) && SameNote(line, ""));
        CHECK(!SameNote(line + "\nmine", p) && !SameNote("mine", p) && !SameNote("", p) && !SameNote(p, ""));
        // The addon's language changed since: IsSourceLine doesn't know the line any more.
        const std::string german = "Importiert 2026-12-26 10:00 UTC aus der Makropaket-Bibliothek.";
        CHECK(!Exchange::IsSourceLine(german));
        CHECK(SameNote(german + "\n" + p, p) && SameNote(german, ""));
        CHECK(!SameNote(german + "\n" + p + "!", p));
        // A first line of the player's own.
        CHECK(!SameNote("Meet at the camp\n" + p, p));
        CHECK(!SameNote("Meet at the camp", ""));
        // Accepted: one with a time in exactly that form can't be told from ours.
        CHECK(SameNote("Raid 2026-12-26 10:00 UTC\n" + p, p));
        CHECK(!SameNote("Raid 2026-12-26 10:00\n" + p, p));
        // The note was cut to make room for the line.
        const std::string longNote(MacroTree::kMaxNoteLength, 'x');
        CHECK(Exchange::NoteWithSource(longNote, line) != line + "\n" + longNote);
        CHECK(SameNote(Exchange::NoteWithSource(longNote, line), longNote));
        CHECK(SameNote("a\nb", "a\r\nb  ")); // the pack's is cleaned as an import's is
    }

    void TestHasSourceTime()
    {
        using Exchange::HasSourceTime;
        CHECK(HasSourceTime(SourceLine()) && HasSourceTime("2026-12-26 10:00 UTC") && HasSourceTime("x2026-12-26 10:00 UTCx"));
        CHECK(!HasSourceTime("") && !HasSourceTime("2026-12-26 10:00") && !HasSourceTime("2026-1-26 10:00 UTC"));
        CHECK(!HasSourceTime(std::string(Exchange::kMaxSourceLineBytes, 'x') + " 2026-12-26 10:00 UTC"));
    }

    // Whether a macro is still the pack's after aEdit.
    bool SameAfter(const std::function<void(Node&)>& aEdit)
    {
        Tree  tree;
        Node& pack = *tree.AddMacro(nullptr, "Formup").Target;
        pack.Lines  = {{EChannel::Squad, "Form up!", "", true}, {EChannel::Whisper, "Now", "Bob", false}};
        pack.MapIds = {15, 50};
        pack.Note   = "The pack's";
        Node& mine  = *tree.Duplicate(pack).Target;
        CHECK(SameContent(mine, pack));
        aEdit(mine);
        const bool same = SameContent(mine, pack);
        CHECK(same == SameContent(pack, mine) || mine.Note != pack.Note);
        return same;
    }

    void TestSameContent()
    {
        // Always the player's: not a change.
        CHECK(SameAfter([](Node& m) { m.Hotkey.Key = 'K'; }));
        CHECK(SameAfter([](Node& m) { m.Favourite = true; }));
        CHECK(SameAfter([](Node& m) { m.Colour = "blue"; }));
        CHECK(SameAfter([](Node& m) { m.Name = "Mine"; }));
        CHECK(SameAfter([](Node& m) { m.CooldownSec = 30; }));
        CHECK(SameAfter([](Node& m) { m.Schedule.EveryMin = 45; }));
        CHECK(SameAfter([](Node& m) { m.LinkFile = "a.txt"; }));
        CHECK(SameAfter([](Node& m) { m.Note = SourceLine() + "\nThe pack's"; }));
        CHECK(SameAfter([](Node& m) { std::reverse(m.MapIds.begin(), m.MapIds.end()); }));
        CHECK(SameAfter([](Node& m) { m.GameModes = MacroTree::GM_None; })); // no mode ticked: every mode
        // Fields a line's channel doesn't use.
        CHECK(SameAfter([](Node& m) { m.Lines[0].WhisperTo = "Bob"; m.Lines[1].SquadBroadcast = true; }));

        CHECK(!SameAfter([](Node& m) { m.Lines[0].Message = "Form up?"; }));
        CHECK(!SameAfter([](Node& m) { m.Lines[0].Channel = EChannel::Party; }));
        CHECK(!SameAfter([](Node& m) { m.Lines[0].UnknownChannel = "newer"; }));
        CHECK(!SameAfter([](Node& m) { m.Lines[1].WhisperTo = "Bobby"; }));
        CHECK(!SameAfter([](Node& m) { m.Lines[0].SquadBroadcast = false; }));
        CHECK(!SameAfter([](Node& m) { std::swap(m.Lines[0], m.Lines[1]); }));
        CHECK(!SameAfter([](Node& m) { m.Lines.pop_back(); }));
        CHECK(!SameAfter([](Node& m) { m.MapIds.push_back(18); }));
        CHECK(!SameAfter([](Node& m) { m.MapIds.clear(); }));
        CHECK(!SameAfter([](Node& m) { m.GameModes = MacroTree::GM_WvW; }));
        CHECK(!SameAfter([](Node& m) { m.RandomLine = true; }));
        CHECK(!SameAfter([](Node& m) { m.Note = "Mine"; }));

        // A folder: its filter. A chain: its note too. Not what's inside.
        Tree  tree;
        Node& a = *tree.AddFolder(nullptr, "A").Target;
        Node& b = *tree.AddFolder(nullptr, "B").Target;
        tree.AddMacro(&a, "Only in A");
        a.Colour = "red";
        CHECK(SameContent(a, b));
        a.GameModes = MacroTree::GM_PvE;
        CHECK(!SameContent(a, b));
        Node& c = *tree.AddChain(nullptr, "C").Target;
        Node& d = *tree.AddChain(nullptr, "D").Target;
        CHECK(SameContent(c, d));
        c.Note = "Bring blockers";
        CHECK(!SameContent(c, d));
        // Different kinds of item are never the same.
        CHECK(!SameContent(b, d) && !SameContent(b, *a.Children[0]));
    }

    // --- Compare and apply ---

    using MacroTree::ESection;
    using PackUpdate::EKind;
    using PackUpdate::Plan;
    using PackUpdate::Row;
    using PackUpdate::Top;
    using Keys  = std::vector<std::string>;
    using Fill  = std::function<void(Tree&)>;
    using Files = std::map<int, PackLibrary::PackagePtr>;

    constexpr const char* kId    = "end-of-dragons";
    constexpr const char* kWhen  = "2026-12-26T10:00:00Z";
    constexpr const char* kChain = "End of Dragons>Gang War";

    std::shared_ptr<Exchange::Package> PackOf(const Fill& aFill)
    {
        auto p = std::make_shared<Exchange::Package>();
        aFill(p->Items);
        return p;
    }

    PackMark::Mark MarkOf(int aVersion, const char* aId = kId) { return {aId, aVersion, "End of Dragons", "Chat Messages"}; }

    // Imports the pack as Get this pack does: into new folders, with the mark.
    void Import(Tree& aTree, const Fill& aFill, int aVersion, bool aNote = true, const char* aId = kId)
    {
        const auto p = PackOf(aFill);
        for (const ESection s : {ESection::Library, ESection::Chains, ESection::Scheduled})
            for (const auto& top : p->Items.Top(s).Children) top->Pack = std::make_shared<const PackMark::Mark>(MarkOf(aVersion, aId));
        Exchange::Options o;
        o.FolderConflict = Exchange::EChoice::Rename;
        if (aNote) o.SourceNote = SourceLine();
        const Exchange::Plan plan = Exchange::BuildPlan(aTree, aTree.Root(), p->Items, o);
        Exchange::Apply(aTree, aTree.Root(), plan, o);
    }

    // The first item at "A>B>C" in a section; null when there's none.
    Node* At(Tree& aTree, ESection aSection, const std::string& aPath)
    {
        Node* n = &aTree.Top(aSection);
        for (size_t from = 0; n && from <= aPath.size();)
        {
            const size_t to = std::min(aPath.find('>', from), aPath.size());
            Node* next = nullptr;
            for (const auto& c : n->Children)
                if (!next && c->Name == aPath.substr(from, to - from)) next = c.get();
            n = next;
            from = to + 1;
        }
        return n;
    }
    Node* InChains(Tree& aTree, const std::string& aPath) { return At(aTree, ESection::Chains, aPath); }

    Keys NamesIn(const Node* aFolder)
    {
        Keys out;
        if (aFolder)
            for (const auto& c : aFolder->Children) out.push_back(c->Name);
        return out;
    }

    Node* Macro(Tree& aTree, Node* aParent, const char* aName, const char* aText, const char* aNote = "")
    {
        Node* m = aTree.AddMacro(aParent, aName).Target;
        if (!m) return nullptr;
        m->Lines = {{EChannel::Squad, aText, "", false}};
        m->Note  = aNote;
        return m;
    }

    // A pack with one chain, "Gang War", of these macros: "Name=text".
    Fill ChainPack(const Keys& aMacros, const std::string& aNote = "")
    {
        return [macros = aMacros, note = aNote](Tree& t)
        {
            Node* chain = t.AddChain(t.AddFolder(&t.Chains(), "End of Dragons").Target, "Gang War").Target;
            if (!chain) return;
            chain->Note = note;
            for (const std::string& m : macros) Macro(t, chain, m.substr(0, m.find('=')).c_str(), m.substr(m.find('=') + 1).c_str());
        };
    }

    size_t RowAt(const Top& aTop, const std::string& aPath, bool aOrder = false)
    {
        for (size_t i = 0; i < aTop.Rows.size(); i++)
        {
            std::string path;
            for (const std::string& name : aTop.Rows[i].Path) path += (path.empty() ? "" : ">") + name;
            if (path == aPath && (aTop.Rows[i].Kind == EKind::Order) == aOrder) return i;
        }
        return aTop.Rows.size();
    }

    bool Is(const Top& aTop, const std::string& aPath, EKind aKind, bool aTicked)
    {
        const size_t i = RowAt(aTop, aPath, aKind == EKind::Order);
        return i < aTop.Rows.size() && aTop.Rows[i].Kind == aKind && aTop.Rows[i].Ticked == aTicked;
    }
    bool Listed(const Top& aTop, const std::string& aPath) { return RowAt(aTop, aPath) < aTop.Rows.size(); }

    void Tick(Top& aTop, const std::string& aPath, bool aOn, bool aOrder = false)
    {
        const size_t i = RowAt(aTop, aPath, aOrder);
        CHECK(i < aTop.Rows.size());
        if (i < aTop.Rows.size()) SetTick(aTop, i, aOn);
    }

    Plan CompareTo(const Tree& aTree, int aTo, const Files& aFiles, bool aBin = true) { return PackUpdate::Compare(aTree, kId, aTo, aFiles, aBin); }

    PackUpdate::Done Run(Tree& aTree, const Plan& aPlan, bool aBin = true)
    {
        return PackUpdate::Apply(aTree, aPlan, MarkOf(aPlan.To), SourceLine(), kWhen, aBin);
    }

    std::string TextOf(const Node* aMacro) { return aMacro && !aMacro->Lines.empty() ? aMacro->Lines[0].Message : std::string("-"); }
    int VersionOf(const Node* aFolder) { return aFolder && aFolder->Pack ? aFolder->Pack->Version : 0; }

    // The table of docs/design.md, "Updates", row by row.
    void TestTable()
    {
        const Fill v1 = ChainPack({"Same=1", "Updated=1", "Changed=1", "Both=1", "OnlyMine=1", "Deleted=1", "Out=1", "OutChanged=1", "Added=1"});
        const Fill v2 = ChainPack({"Same=1", "Updated=2", "Changed=2", "Both=2", "OnlyMine=1", "Deleted=1", "Clash=2", "Equal=2", "New=2"});
        const auto library = [&](Tree& t)
        {
            Import(t, v1, 1);
            for (const auto& edit : {std::pair("Changed", "mine"), std::pair("Both", "2"), std::pair("OnlyMine", "mine"), std::pair("OutChanged", "mine")})
                if (Node* m = InChains(t, std::string(kChain) + ">" + edit.first)) m->Lines[0].Message = edit.second;
            if (Node* m = InChains(t, std::string(kChain) + ">Deleted")) t.Delete(*m);
            Node* chain = InChains(t, kChain);
            Macro(t, chain, "Clash", "mine");
            Macro(t, chain, "Equal", "2");
            Macro(t, chain, "Mine", "mine");
        };
        for (const bool bin : {true, false})
        {
            Tree t;
            library(t);
            const Files files{{1, PackOf(v1)}, {2, PackOf(v2)}};
            const Plan p = CompareTo(t, 2, files, bin);
            CHECK(p.Id == kId && p.To == 2 && p.Tops.size() == 1);
            if (p.Tops.size() != 1) return;
            const Top& top = p.Tops[0];
            CHECK(top.Section == ESection::Chains && top.From == 1 && top.HadOld && top.Pack);
            CHECK(Is(top, "Gang War>Updated", EKind::Updated, true));
            CHECK(Is(top, "Gang War>Changed", EKind::YouChanged, false));
            CHECK(Is(top, "Gang War>Clash", EKind::YouChanged, false)); // both have one the old version hadn't
            CHECK(Is(top, "Gang War>New", EKind::New, true));
            CHECK(Is(top, "Gang War>Deleted", EKind::YouDeleted, false));
            CHECK(Is(top, "Gang War>Out", EKind::TakenOut, bin));
            CHECK(Is(top, "Gang War>Added", EKind::TakenOut, bin));
            CHECK(Is(top, "Gang War>OutChanged", EKind::TakenOutChanged, false));
            // Nothing to do: the same, the same change as the pack's, only the player changed it, their own.
            for (const char* none : {"Same", "Both", "OnlyMine", "Equal", "Mine"}) CHECK(!Listed(top, std::string("Gang War>") + none));
            CHECK(!Listed(top, "") && !Listed(top, "Gang War"));
            CHECK(top.Rows.size() == 8);

            // Without the old version nothing is known about what the player did.
            const Plan blind = CompareTo(t, 2, {{2, files.at(2)}}, bin);
            CHECK(blind.Tops.size() == 1);
            if (blind.Tops.size() != 1) return;
            const Top& b = blind.Tops[0];
            CHECK(!b.HadOld && b.From == 1);
            for (const char* differs : {"Updated", "Changed", "Clash", "OnlyMine"}) CHECK(Is(b, std::string("Gang War>") + differs, EKind::YouChanged, false));
            for (const char* missing : {"New", "Deleted"}) CHECK(Is(b, std::string("Gang War>") + missing, EKind::New, false));
            CHECK(b.Rows.size() == 6);
        }
    }

    void TestNoNewer()
    {
        const Fill v1 = ChainPack({"A=1"}), v2 = ChainPack({"A=2"});
        Tree t;
        Import(t, v2, 2);
        const Files files{{1, PackOf(v1)}, {2, PackOf(v2)}};
        CHECK(CompareTo(t, 1, files).Tops.empty()); // never an older version
        CHECK(CompareTo(t, 2, files).Tops.empty()); // it has this one
        CHECK(CompareTo(t, 3, files).Tops.empty()); // the new version isn't there
        CHECK(PackUpdate::Compare(t, "heart-of-thorns", 3, {{3, PackOf(v2)}}, true).Tops.empty()); // not theirs
        Import(t, v1, 1);
        CHECK(CompareTo(t, 2, files).Tops.size() == 1); // only the older of two copies
    }

    // A pack in all three sections, with a cooldown and a schedule.
    Fill ThreePack(const char* aText, int aCooldown, int aEvery, bool aScheduled = true)
    {
        return [=](Tree& t)
        {
            Node* lib = t.AddFolder(nullptr, "End of Dragons").Target;
            if (Node* m = Macro(t, lib, "Hello", aText, "The pack's note")) m->CooldownSec = aCooldown;
            Macro(t, t.AddChain(t.AddFolder(&t.Chains(), "End of Dragons").Target, "Gang War").Target, "Formup", aText);
            if (!aScheduled) return;
            Node* f = t.AddFolder(&t.Scheduled(), "End of Dragons").Target;
            if (Node* m = Macro(t, f, "Reminder", aText)) m->Schedule.EveryMin = aEvery;
        };
    }

    void TestAlwaysTheirs()
    {
        const Fill v1 = ThreePack("1", 10, 15), v2 = ThreePack("2", 20, 30);
        const Files files{{1, PackOf(v1)}, {2, PackOf(v2)}};
        for (const bool changed : {false, true}) // Updated, and a ticked YouChanged
            for (const bool bin : {true, false})
            {
                Tree t;
                Import(t, v1, 1);
                Node* hello = At(t, ESection::Library, "End of Dragons>Hello");
                Node* timer = At(t, ESection::Scheduled, "End of Dragons>Reminder");
                CHECK(hello && timer);
                if (!hello || !timer) return;
                Macro(t, &t.Root(), "Above", "x");
                const uint64_t id = hello->Id;
                hello->Hotkey.Key = 'K';
                hello->Favourite  = true;
                hello->Colour     = "blue";
                hello->Name       = "HELLO"; // the same name for matching
                t.Pin(id);
                if (changed) hello->Lines[0].Message = timer->Lines[0].Message = "mine";
                Plan p = CompareTo(t, 2, files, bin);
                CHECK(p.Tops.size() == 3);
                if (p.Tops.size() != 3) return;
                if (changed)
                    for (Top& top : p.Tops)
                        for (size_t i = 0; i < top.Rows.size(); i++) SetTick(top, i, true);
                const PackUpdate::Done d = Run(t, p, bin);
                CHECK(d.Ok && d.Count == 3 && d.Changed.size() == 3);
                CHECK(std::find(d.Changed.begin(), d.Changed.end(), id) != d.Changed.end());
                const Node* now = t.Find(id);
                CHECK(now && now == hello && TextOf(now) == "2" && now->Hotkey.Key == 'K' && now->Favourite && now->Colour == "blue");
                CHECK(now && now->Name == "HELLO" && t.IsPinned(id) && now->Parent == At(t, ESection::Library, "End of Dragons"));
                CHECK(hello->CooldownSec == 20 && timer->Schedule.EveryMin == 30); // the player hadn't changed them
                CHECK(hello->Note == SourceLine() + "\nThe pack's note" && timer->Note == SourceLine());
                for (const ESection s : {ESection::Library, ESection::Chains, ESection::Scheduled}) CHECK(VersionOf(At(t, s, "End of Dragons")) == 2);
                // What the player had changed is in the bin, without what could clash.
                CHECK(t.Trash().size() == (changed && bin ? 2u : 0u));
                for (const MacroTree::TrashItem& item : t.Trash())
                {
                    CHECK(TextOf(item.Item.get()) == "mine" && item.DeletedAt == kWhen && item.FromNames == Keys{"End of Dragons"});
                    CHECK(item.Item->Hotkey.Empty() && !item.Item->Favourite && item.Item->LinkFile.empty() && item.Item->Id != id);
                }
            }
    }

    void TestCooldownAndSchedule()
    {
        const Fill v1 = ThreePack("1", 10, 15), v2 = ThreePack("2", 20, 30), sameText = ThreePack("1", 20, 30);
        Tree t;
        const auto start = [&]
        {
            t = Tree();
            Import(t, v1, 1);
        };
        const auto hello = [&] { return At(t, ESection::Library, "End of Dragons>Hello"); };
        const auto timer = [&] { return At(t, ESection::Scheduled, "End of Dragons>Reminder"); };

        // Changed by the player: theirs stay, the rest is updated.
        start();
        if (!hello() || !timer()) return;
        hello()->CooldownSec = 99;
        timer()->Schedule.EveryMin = 45;
        CHECK(Run(t, CompareTo(t, 2, {{1, PackOf(v1)}, {2, PackOf(v2)}})).Count == 3);
        CHECK(TextOf(hello()) == "2" && hello()->CooldownSec == 99 && TextOf(timer()) == "2" && timer()->Schedule.EveryMin == 45);

        // Only they changed in the pack: still an update, unless the player set their own.
        start();
        CHECK(Run(t, CompareTo(t, 2, {{1, PackOf(v1)}, {2, PackOf(sameText)}})).Count == 2);
        CHECK(hello()->CooldownSec == 20 && timer()->Schedule.EveryMin == 30);
        start();
        hello()->CooldownSec = 99;
        timer()->Schedule.EveryMin = 45;
        Plan p = CompareTo(t, 2, {{1, PackOf(v1)}, {2, PackOf(sameText)}});
        CHECK(p.Tops.size() == 3);
        for (const Top& top : p.Tops) CHECK(top.Rows.empty());

        // The old version couldn't be had: the player's.
        start();
        p = CompareTo(t, 2, {{2, PackOf(v2)}});
        for (Top& top : p.Tops)
            for (size_t i = 0; i < top.Rows.size(); i++) SetTick(top, i, true);
        CHECK(Run(t, p).Count == 3);
        CHECK(TextOf(hello()) == "2" && hello()->CooldownSec == 10 && timer()->Schedule.EveryMin == 15);
    }

    // The sound goes on its own: new times never replace the player's.
    void TestSounds()
    {
        const auto pack = [](const char* aText, int aEvery, Sound::Choice aSound) -> Fill {
            return [aText, aEvery, sound = std::move(aSound)](Tree& t) {
                Node* f = t.AddFolder(&t.Scheduled(), "End of Dragons").Target;
                if (Node* m = Macro(t, f, "Reminder", aText))
                {
                    m->Schedule.EveryMin = aEvery;
                    m->Schedule.Sound    = sound;
                }
            };
        };
        const Sound::Choice general, chimes{Sound::EUse::On, "chimes"}, tada{Sound::EUse::On, "tada"}, off{Sound::EUse::Off, "tada"};
        struct Case
        {
            Sound::Choice Old, Mine, New, After;
            size_t        Rows = 0; // while only the sound can change
        };
        for (const Case& c : {Case{general, chimes, general, chimes, 0}, {general, off, chimes, off, 0}, {general, general, chimes, chimes, 1},
                              {chimes, chimes, off, off, 1}, {chimes, chimes, general, general, 1}, {chimes, tada, off, tada, 0}, {chimes, chimes, chimes, chimes, 0}})
            for (const int every : {15, 30})
            {
                const Fill v1 = pack("1", 15, c.Old), v2 = pack("1", every, c.New);
                Tree t;
                Import(t, v1, 1);
                Node* timer = At(t, ESection::Scheduled, "End of Dragons>Reminder");
                CHECK(timer);
                if (!timer) return;
                timer->Schedule.Sound = c.Mine;
                const Plan p = CompareTo(t, 2, {{1, PackOf(v1)}, {2, PackOf(v2)}});
                CHECK(p.Tops.size() == 1 && p.Tops[0].Rows.size() == (every != 15 ? 1 : c.Rows));
                if (p.Tops.size() == 1 && !p.Tops[0].Rows.empty()) CHECK(p.Tops[0].Rows[0].Kind == EKind::Updated && p.Tops[0].Rows[0].Ticked);
                const PackUpdate::Done d = Run(t, p);
                CHECK(d.Changed.size() == (every != 15 ? 1u : 0u)); // only the sound: its open box goes on
                CHECK(timer->Schedule.EveryMin == every && Sound::Same(timer->Schedule.Sound, c.After) && VersionOf(At(t, ESection::Scheduled, "End of Dragons")) == 2);
            }
    }

    void TestNotes()
    {
        const Fill v1 = ThreePack("1", 0, 15), v2 = ThreePack("2", 0, 15);
        // Imported without the line: updated without it, and new macros come without it too.
        const Fill more = [&](Tree& t)
        {
            v2(t);
            Macro(t, At(t, ESection::Library, "End of Dragons"), "Another", "2", "Its note");
        };
        for (const bool line : {true, false})
        {
            Tree t;
            Import(t, v1, 1, line);
            Run(t, CompareTo(t, 2, {{1, PackOf(v1)}, {2, PackOf(more)}}));
            const Node* hello = At(t, ESection::Library, "End of Dragons>Hello");
            const Node* other = At(t, ESection::Library, "End of Dragons>Another");
            CHECK(hello && TextOf(hello) == "2" && hello->Note == (line ? SourceLine() + "\n" : std::string()) + "The pack's note");
            CHECK(other && other->Note == (line ? SourceLine() + "\n" : std::string()) + "Its note");
        }
    }

    void TestFoldersOwnFields()
    {
        const auto pack = [](const char* aNote, int aMap, int aTopMap)
        {
            return [=](Tree& t)
            {
                ChainPack({"A=1"}, aNote)(t);
                if (Node* c = InChains(t, kChain)) c->MapIds = {aMap};
                if (Node* f = InChains(t, "End of Dragons")) f->MapIds = {aTopMap};
            };
        };
        const Fill v1 = pack("one", 1, 5), v2 = pack("two", 2, 6);
        const Files files{{1, PackOf(v1)}, {2, PackOf(v2)}};
        Tree t;
        Import(t, v1, 1);
        Node* chain = InChains(t, kChain);
        CHECK(chain);
        if (!chain) return;
        Plan p = CompareTo(t, 2, files);
        CHECK(p.Tops.size() == 1 && Is(p.Tops[0], "", EKind::Updated, true) && Is(p.Tops[0], "Gang War", EKind::Updated, true) && p.Tops[0].Rows.size() == 2);
        chain->Colour = "red";
        CHECK(Run(t, p).Count == 2 && t.Trash().empty());
        CHECK(chain->Note == "two" && chain->MapIds == std::vector<int>{2} && chain->Colour == "red" && NamesIn(chain) == Keys{"A"});
        CHECK(InChains(t, "End of Dragons") && InChains(t, "End of Dragons")->MapIds == std::vector<int>{6});

        t = Tree();
        Import(t, v1, 1);
        chain = InChains(t, kChain);
        if (!chain) return;
        chain->Note = "mine";
        p = CompareTo(t, 2, files);
        CHECK(p.Tops.size() == 1 && Is(p.Tops[0], "Gang War", EKind::YouChanged, false));
        if (p.Tops.size() != 1) return;
        Tick(p.Tops[0], "Gang War", true);
        CHECK(PackUpdate::Lost(p) == Keys{"Gang War"});
        Run(t, p);
        CHECK(chain->Note == "two" && NamesIn(chain) == Keys{"A"});
        // The copy in the bin is the chain itself: what's in it is still there.
        CHECK(t.Trash().size() == 1 && t.Trash()[0].Item->Note == "mine" && t.Trash()[0].Item->Children.empty() && t.Trash()[0].Item->IsChain());
    }

    void TestLost()
    {
        const Fill v1 = ChainPack({"Updated=1", "Changed=1", "Kept=1", "Out=1", "OutChanged=1", "Gone=1"});
        const Fill v2 = ChainPack({"Updated=2", "Changed=2", "Kept=2", "Gone=1", "New=2"});
        Tree t;
        Import(t, v1, 1);
        for (const char* name : {"Changed", "Kept", "OutChanged"})
            if (Node* m = InChains(t, std::string(kChain) + ">" + name)) m->Lines[0].Message = "mine";
        if (Node* m = InChains(t, std::string(kChain) + ">Gone")) t.Delete(*m);
        Plan p = CompareTo(t, 2, {{1, PackOf(v1)}, {2, PackOf(v2)}}, false);
        CHECK(p.Tops.size() == 1 && PackUpdate::Lost(p).empty()); // nothing at first
        if (p.Tops.size() != 1) return;
        for (const char* name : {"Changed", "Out", "OutChanged", "Gone"}) Tick(p.Tops[0], std::string("Gang War>") + name, true);
        CHECK(PackUpdate::Lost(p) == (Keys{"Changed", "Out", "OutChanged"}));
        CHECK(Run(t, p, false).Ok && t.Trash().empty());
        CHECK(NamesIn(InChains(t, kChain)) == (Keys{"Updated", "Changed", "Kept", "Gone", "New"}));
        CHECK(TextOf(InChains(t, std::string(kChain) + ">Kept")) == "mine");
    }

    // What Update... downloads to compare with: each version the player's folders have, below the new one.
    void TestOldVersions()
    {
        const Fill v = ChainPack({"A=1"});
        Tree t;
        CHECK(PackUpdate::OldVersions(t, kId, 9).empty());
        Import(t, v, 3);
        Import(t, v, 1);
        Import(t, v, 3);
        Import(t, v, 9);
        Import(t, v, 12);
        Import(t, v, 2, true, "another-pack");
        CHECK((PackUpdate::OldVersions(t, kId, 9) == std::set<int>{1, 3}));
        // One in another folder, and one in the trash bin.
        Node* mine = InChains(t, "End of Dragons (2)");
        Node* deep = t.AddFolder(&t.Chains(), "Deep").Target;
        CHECK(mine && deep);
        if (mine && deep) CHECK(t.Move(*mine, *deep, MacroTree::EDrop::Into).Ok);
        CHECK((PackUpdate::OldVersions(t, kId, 9) == std::set<int>{1, 3}));
        if (mine) t.MoveToTrash(*mine, kWhen);
        CHECK((PackUpdate::OldVersions(t, kId, 9) == std::set<int>{3}));
        // Packs have no schedule chains yet: a mark that got there anyway counts for nothing.
        Node* f = t.AddFolder(&t.ScheduleChains(), "End of Dragons").Target;
        CHECK(f && t.AddSeries(f, "Rally").Ok);
        if (f) f->Pack = std::make_shared<const PackMark::Mark>(PackMark::Mark{kId, 2});
        CHECK((PackUpdate::OldVersions(t, kId, 9) == std::set<int>{3}));
        // A made-up library can't ask for hundreds of downloads: the newest few.
        for (int i = 20; i < 60; i++) Import(t, v, i);
        const std::set<int> many = PackUpdate::OldVersions(t, kId, 100);
        CHECK(many.size() == PackUpdate::kMaxOldVersions && !many.empty() && *many.rbegin() == 59 && *many.begin() == 60 - static_cast<int>(many.size()));
    }

    void TestSeveralFolders()
    {
        const Fill v1 = ChainPack({"A=1", "B=1"}), v2 = ChainPack({"A=2", "B=1"}), v3 = ChainPack({"A=3", "B=3"});
        const Fill v3All = [&](Tree& t)
        {
            v3(t);
            Macro(t, t.AddFolder(&t.Scheduled(), "End of Dragons").Target, "Reminder", "3");
        };
        Tree t;
        Import(t, v1, 1);
        Import(t, v2, 2); // "End of Dragons (2)"
        Import(t, [](Tree& p) { Macro(p, p.AddFolder(&p.Scheduled(), "End of Dragons").Target, "Reminder", "1"); }, 1);
        // Another pack's folder inside, one with the same chain, and a folder without a mark.
        Node* mine  = InChains(t, "End of Dragons");
        Import(t, ChainPack({"A=other"}), 1, true, "heart-of-thorns");
        Node* other = InChains(t, "End of Dragons (3)");
        CHECK(mine && other);
        if (!mine || !other) return;
        CHECK(t.Move(*other, *mine, MacroTree::EDrop::Into).Ok);
        Import(t, v1, 1);
        Node* unmarked = InChains(t, "End of Dragons (3)");
        CHECK(unmarked);
        if (!unmarked) return;
        unmarked->Pack = nullptr;
        const Files files{{1, PackOf([&](Tree& p) { v1(p); Macro(p, p.AddFolder(&p.Scheduled(), "End of Dragons").Target, "Reminder", "1"); })},
                          {2, PackOf(v2)}, {3, PackOf(v3All)}};
        const Plan p = CompareTo(t, 3, files);
        CHECK(p.Tops.size() == 3);
        if (p.Tops.size() != 3) return;
        CHECK(p.Tops[0].From == 1 && p.Tops[1].From == 2 && p.Tops[2].From == 1 && p.Tops[2].Section == ESection::Scheduled);
        CHECK(p.Tops[0].Rows.size() == 2 && p.Tops[1].Rows.size() == 2 && p.Tops[2].Rows.size() == 1);
        CHECK(Run(t, p).Count == 5);
        CHECK(TextOf(InChains(t, "End of Dragons>Gang War>A")) == "3" && TextOf(InChains(t, "End of Dragons (2)>Gang War>B")) == "3");
        CHECK(TextOf(InChains(t, "End of Dragons>End of Dragons (3)>Gang War>A")) == "other" && VersionOf(other) == 1);
        CHECK(TextOf(InChains(t, "End of Dragons (3)>Gang War>A")) == "1" && !unmarked->Pack);
        CHECK(VersionOf(mine) == 3 && VersionOf(InChains(t, "End of Dragons (2)")) == 3 && VersionOf(At(t, ESection::Scheduled, "End of Dragons")) == 3);
        CHECK(CompareTo(t, 3, files).Tops.empty());
    }

    void TestNewPart()
    {
        const Fill v1 = ThreePack("1", 0, 15, false), v2 = ThreePack("1", 0, 15, true);
        Tree t;
        Import(t, v1, 1);
        t.AddFolder(&t.Scheduled(), "End of Dragons"); // the player's own
        const Files files{{1, PackOf(v1)}, {2, PackOf(v2)}};
        Plan p = CompareTo(t, 2, files);
        CHECK(p.Tops.size() == 3);
        if (p.Tops.size() != 3) return;
        const Top& part = p.Tops[2];
        CHECK(part.Folder == 0 && part.Section == ESection::Scheduled && part.HadOld && part.Rows.size() == 1 && Is(part, "Reminder", EKind::New, true));
        CHECK(Run(t, p).Count == 1);
        const Node* made = At(t, ESection::Scheduled, "End of Dragons (2)");
        CHECK(made && VersionOf(made) == 2 && NamesIn(made) == Keys{"Reminder"} && made->Children[0]->Schedule.EveryMin == 15);
        CHECK(NamesIn(At(t, ESection::Scheduled, "End of Dragons")).empty());

        // Not ticked: no folder is made.
        t = Tree();
        Import(t, v1, 1);
        p = CompareTo(t, 2, files);
        if (p.Tops.size() != 3) return;
        Tick(p.Tops[2], "Reminder", false);
        CHECK(Run(t, p).Count == 0 && t.Scheduled().Children.empty() && VersionOf(InChains(t, "End of Dragons")) == 2);

        // The player had deleted that part: it stays gone.
        t = Tree();
        Import(t, v2, 1);
        if (Node* f = At(t, ESection::Scheduled, "End of Dragons")) t.Delete(*f);
        p = CompareTo(t, 2, {{1, PackOf(v2)}, {2, PackOf(v2)}});
        CHECK(p.Tops.size() == 3 && Is(p.Tops[2], "Reminder", EKind::YouDeleted, false));

        // It isn't known whether they had it.
        p = CompareTo(t, 2, {{2, PackOf(v2)}});
        CHECK(p.Tops.size() == 3 && !p.Tops[2].HadOld && Is(p.Tops[2], "Reminder", EKind::New, false));
    }

    void TestRenamed()
    {
        const Fill v1 = ChainPack({"A=1", "B=1"}), v2 = ChainPack({"A=2", "B=2"});
        Tree t;
        Import(t, v1, 1);
        if (Node* f = InChains(t, "End of Dragons")) t.Rename(*f, "My metas");
        if (Node* m = InChains(t, "My metas>Gang War>B")) t.Rename(*m, "My B");
        const Plan p = CompareTo(t, 2, {{1, PackOf(v1)}, {2, PackOf(v2)}});
        CHECK(p.Tops.size() == 1 && p.Tops[0].Rows.size() == 2);
        if (p.Tops.size() != 1) return;
        CHECK(Is(p.Tops[0], "Gang War>A", EKind::Updated, true) && Is(p.Tops[0], "Gang War>B", EKind::YouDeleted, false));
        Run(t, p);
        CHECK(NamesIn(InChains(t, "My metas>Gang War")) == (Keys{"A", "My B"}) && TextOf(InChains(t, "My metas>Gang War>My B")) == "1");
    }

    // The player deleted (or renamed) a chain: what's new in it doesn't bring it back.
    void TestDeletedChain()
    {
        const Fill v1 = ChainPack({"A=1"}), v2 = ChainPack({"A=1", "New=2"});
        Tree t;
        Import(t, v1, 1);
        if (Node* c = InChains(t, kChain)) t.Rename(*c, "Mine");
        Plan p = CompareTo(t, 2, {{1, PackOf(v1)}, {2, PackOf(v2)}});
        CHECK(p.Tops.size() == 1 && p.Tops[0].Rows.size() == 3);
        if (p.Tops.size() != 1) return;
        for (const char* path : {"Gang War", "Gang War>A", "Gang War>New"}) CHECK(Is(p.Tops[0], path, EKind::YouDeleted, false));
        // Ticked after all, it comes with its chain.
        Tick(p.Tops[0], "Gang War>New", true);
        CHECK(Is(p.Tops[0], "Gang War", EKind::YouDeleted, true) && Is(p.Tops[0], "Gang War>A", EKind::YouDeleted, false));
        Run(t, p);
        CHECK(NamesIn(InChains(t, kChain)) == Keys{"New"} && NamesIn(InChains(t, "End of Dragons>Mine")) == Keys{"A"});
    }

    void TestNewChain()
    {
        const Fill v1 = ChainPack({"A=1"});
        const Fill v2 = [&](Tree& t)
        {
            v1(t);
            Node* f = t.AddFolder(InChains(t, "End of Dragons"), "Later").Target;
            Node* c = t.AddChain(f, "The Battle").Target;
            if (!f || !c) return;
            f->MapIds = {7};
            c->Note = "Bring blockers";
            c->Colour = "blue";
            c->GameModes = MacroTree::GM_PvE;
            Macro(t, c, "One", "2");
            Macro(t, c, "Two", "2");
        };
        const Files files{{1, PackOf(v1)}, {2, PackOf(v2)}};
        Tree t;
        Import(t, v1, 1);
        Plan p = CompareTo(t, 2, files);
        CHECK(p.Tops.size() == 1 && p.Tops[0].Rows.size() == 4);
        if (p.Tops.size() != 1) return;
        Top& top = p.Tops[0];
        for (const char* path : {"Later", "Later>The Battle", "Later>The Battle>One", "Later>The Battle>Two"}) CHECK(Is(top, path, EKind::New, true));
        Tick(top, "Later", false); // takes everything in it along
        for (const Row& r : top.Rows) CHECK(!r.Ticked);
        Tick(top, "Later>The Battle>Two", true); // and one macro brings its folders back
        CHECK(Is(top, "Later", EKind::New, true) && Is(top, "Later>The Battle", EKind::New, true) && Is(top, "Later>The Battle>One", EKind::New, false));
        Tick(top, "Later>The Battle>Two", false);
        CHECK(Is(top, "Later", EKind::New, false) && Is(top, "Later>The Battle", EKind::New, false));
        Tick(top, "Later>The Battle>Two", true);
        // Also when only the macro is ticked.
        for (Row& r : top.Rows)
            if (r.Type == MacroTree::ENodeType::Folder) r.Ticked = false;
        Run(t, p);
        const Node* c = InChains(t, "End of Dragons>Later>The Battle");
        CHECK(c && c->IsChain() && c->Note == "Bring blockers" && c->Colour == "blue" && c->GameModes == MacroTree::GM_PvE && NamesIn(c) == Keys{"Two"});
        CHECK(c && c->Parent->MapIds == std::vector<int>{7} && !c->Parent->IsChain() && !c->Parent->Pack);
    }

    void TestChainTakenOut()
    {
        const Fill v2 = [](Tree& t) { Macro(t, t.AddChain(t.AddFolder(&t.Chains(), "End of Dragons").Target, "Other").Target, "X", "1"); };
        const Fill v1 = [&](Tree& t)
        {
            v2(t);
            Node* c = t.AddChain(InChains(t, "End of Dragons"), "Gang War").Target;
            Macro(t, c, "A", "1");
            Macro(t, c, "B", "1");
        };
        const Files files{{1, PackOf(v1)}, {2, PackOf(v2)}};
        Tree t;
        const auto plan = [&](const char* aChanged, bool aBin = true)
        {
            t = Tree();
            Import(t, v1, 1);
            if (Node* m = InChains(t, std::string(kChain) + ">" + aChanged)) m->Lines[0].Message = "mine";
            return CompareTo(t, 2, files, aBin);
        };
        // All of it goes: one item in the bin, which can be put back whole.
        Plan p = plan("");
        CHECK(p.Tops.size() == 1 && p.Tops[0].Rows.size() == 3);
        for (const char* path : {"Gang War", "Gang War>A", "Gang War>B"}) CHECK(Is(p.Tops.at(0), path, EKind::TakenOut, true));
        CHECK(Run(t, p).Ok && !InChains(t, kChain) && t.Trash().size() == 1);
        CHECK(!t.Trash().empty() && t.Restore(0, MacroTree::ERestoreTo::Original).Ok && NamesIn(InChains(t, kChain)) == (Keys{"A", "B"}));

        // One macro stays: so does its chain.
        p = plan("");
        Tick(p.Tops.at(0), "Gang War>B", false);
        CHECK(Is(p.Tops.at(0), "Gang War", EKind::TakenOut, false) && Is(p.Tops.at(0), "Gang War>A", EKind::TakenOut, true));
        Run(t, p);
        CHECK(NamesIn(InChains(t, kChain)) == Keys{"B"} && t.Trash().size() == 1);

        // The player changed one: ticking the chain doesn't take it along.
        p = plan("A");
        CHECK(Is(p.Tops.at(0), "Gang War>A", EKind::TakenOutChanged, false) && Is(p.Tops.at(0), "Gang War>B", EKind::TakenOut, true) && Is(p.Tops.at(0), "Gang War", EKind::TakenOut, false));
        Tick(p.Tops.at(0), "Gang War", true);
        CHECK(Is(p.Tops.at(0), "Gang War>A", EKind::TakenOutChanged, false) && Is(p.Tops.at(0), "Gang War", EKind::TakenOut, false));
        Run(t, p);
        CHECK(NamesIn(InChains(t, kChain)) == Keys{"A"} && TextOf(InChains(t, std::string(kChain) + ">A")) == "mine");
        // Ticked itself, all of it can go.
        p = plan("A");
        Tick(p.Tops.at(0), "Gang War>A", true);
        Tick(p.Tops.at(0), "Gang War", true);
        CHECK(Is(p.Tops.at(0), "Gang War", EKind::TakenOut, true) && Run(t, p).Ok && !InChains(t, kChain) && t.Trash().size() == 1);

        // The player's own macro in it: the chain isn't listed, and stays.
        t = Tree();
        Import(t, v1, 1);
        Macro(t, InChains(t, kChain), "Mine", "mine");
        p = CompareTo(t, 2, files);
        CHECK(!Listed(p.Tops.at(0), "Gang War") && Is(p.Tops.at(0), "Gang War>A", EKind::TakenOut, true));
        Run(t, p);
        CHECK(NamesIn(InChains(t, kChain)) == Keys{"Mine"} && t.Trash().size() == 2);

        // A folder the player marked away (another pack's) in a folder that's taken out.
        t = Tree();
        const Fill folders1 = [](Tree& x) { x.AddFolder(x.AddFolder(&x.Chains(), "End of Dragons").Target, "Old"); };
        const Fill folders2 = [](Tree& x) { x.AddFolder(&x.Chains(), "End of Dragons"); };
        Import(t, folders1, 1);
        if (Node* old = InChains(t, "End of Dragons>Old"))
            if (Node* f = t.AddFolder(old, "Another").Target) f->Pack = std::make_shared<const PackMark::Mark>(MarkOf(1, "heart-of-thorns"));
        p = CompareTo(t, 2, {{1, PackOf(folders1)}, {2, PackOf(folders2)}});
        CHECK(p.Tops.size() == 1 && p.Tops[0].Rows.empty());

        // Without a bin nothing of it is ticked, and what is ticked is gone.
        p = plan("", false);
        for (const Row& r : p.Tops.at(0).Rows) CHECK(!r.Ticked);
        Tick(p.Tops.at(0), "Gang War", true);
        CHECK(PackUpdate::Lost(p) == (Keys{"Gang War", "A", "B"}));
        CHECK(Run(t, p, false).Ok && !InChains(t, kChain) && t.Trash().empty());
    }

    // A folder that's a chain of the same name in the new version, and the other way round: the old one makes room first, so
    // the next update still knows it.
    void TestFolderTurnedChain()
    {
        const Fill folder = [](Tree& t) { Macro(t, t.AddChain(t.AddFolder(t.AddFolder(&t.Chains(), "End of Dragons").Target, "Gang War").Target, "Part").Target, "A", "1"); };
        for (const bool bin : {true, false})
            for (const bool toChain : {true, false})
            {
                const Fill v1 = toChain ? folder : ChainPack({"A=1"}), v2 = toChain ? ChainPack({"A=1"}) : folder;
                Tree t;
                Import(t, v1, 1);
                Plan p = CompareTo(t, 2, {{1, PackOf(v1)}, {2, PackOf(v2)}}, bin);
                CHECK(p.Tops.size() == 1);
                if (p.Tops.empty()) continue;
                for (size_t i = 0; i < p.Tops[0].Rows.size(); i++) SetTick(p.Tops[0], i, true);
                CHECK(Run(t, p, bin).Ok);
                CHECK(NamesIn(InChains(t, "End of Dragons")) == Keys{"Gang War"});
                const Node* now = InChains(t, kChain);
                CHECK(now && now->IsChain() == toChain && t.Trash().size() == (bin ? 1u : 0u));
            }
    }

    // The section's part of the pack is gone from the new version.
    void TestPartTakenOut()
    {
        const Fill v1 = ThreePack("1", 0, 15, true), v2 = ThreePack("1", 0, 15, false);
        Tree t;
        Import(t, v1, 1);
        const Plan p = CompareTo(t, 2, {{1, PackOf(v1)}, {2, PackOf(v2)}});
        CHECK(p.Tops.size() == 3 && !p.Tops[2].Pack && Is(p.Tops[2], "Reminder", EKind::TakenOut, true));
        Run(t, p);
        const Node* f = At(t, ESection::Scheduled, "End of Dragons");
        CHECK(f && f->Children.empty() && VersionOf(f) == 2 && t.Trash().size() == 1); // the folder itself is the player's
    }

    void TestTooDeep()
    {
        const Fill v1 = [](Tree& t) { Macro(t, t.AddFolder(nullptr, "End of Dragons").Target, "A", "1"); };
        const Fill v2 = [](Tree& t)
        {
            Node* top = t.AddFolder(nullptr, "End of Dragons").Target;
            Macro(t, top, "A", "2");
            Node* one = t.AddFolder(top, "One").Target;
            Macro(t, one, "Fits", "2");
            Macro(t, t.AddFolder(one, "Two").Target, "Deep", "2");
        };
        Tree t;
        Import(t, v1, 1);
        Node* parent = nullptr;
        for (const char* name : {"1", "2", "3", "4"}) parent = t.AddFolder(parent, name).Target;
        Node* folder = At(t, ESection::Library, "End of Dragons");
        CHECK(folder && parent && t.Move(*folder, *parent, MacroTree::EDrop::Into).Ok);
        Plan p = CompareTo(t, 2, {{1, PackOf(v1)}, {2, PackOf(v2)}});
        CHECK(p.Tops.size() == 1 && p.Tops[0].Rows.size() == 5);
        if (p.Tops.size() != 1) return;
        Top& top = p.Tops[0];
        CHECK(Is(top, "One", EKind::New, true) && Is(top, "One>Fits", EKind::New, true));
        for (const char* path : {"One>Two", "One>Two>Deep"})
        {
            CHECK(Is(top, path, EKind::New, false));
            if (Listed(top, path)) CHECK(top.Rows[RowAt(top, path)].TooDeep);
            Tick(top, path, true);
            CHECK(Is(top, path, EKind::New, false)); // it can't be
        }
        for (Row& r : top.Rows) r.Ticked = true; // not even by force
        const PackUpdate::Done d = Run(t, p);
        CHECK(!d.Ok && d.Count == 3);
        CHECK(TextOf(At(t, ESection::Library, "1>2>3>4>End of Dragons>A")) == "2");
        CHECK(NamesIn(At(t, ESection::Library, "1>2>3>4>End of Dragons>One")) == Keys{"Fits"});
    }

    void TestLinkedMacros()
    {
        const Fill v1 = ChainPack({"A=1", "B=1", "C=1"}), v2 = ChainPack({"A=2", "C=1"});
        Tree t;
        Import(t, v1, 1);
        for (const char* name : {"A", "B"})
            if (Node* m = InChains(t, std::string(kChain) + ">" + name)) m->LinkFile = "a.txt";
        Plan p = CompareTo(t, 2, {{1, PackOf(v1)}, {2, PackOf(v2)}});
        CHECK(p.Tops.size() == 1 && Is(p.Tops[0], "Gang War>A", EKind::Updated, false) && Is(p.Tops[0], "Gang War>B", EKind::TakenOut, false));
        for (const Top& top : p.Tops)
            for (const Row& r : top.Rows) CHECK(r.LinkFile);
        Tick(p.Tops.at(0), "Gang War>A", true);
        Run(t, p);
        const Node* a = InChains(t, std::string(kChain) + ">A");
        CHECK(a && TextOf(a) == "2" && a->LinkFile == "a.txt");
    }

    void TestNothingTicked()
    {
        const Fill v1 = ThreePack("1", 10, 15), v2 = ThreePack("2", 20, 30);
        Tree t;
        Import(t, v1, 1);
        const nlohmann::json before = t.ToJson();
        Plan p = CompareTo(t, 2, {{1, PackOf(v1)}, {2, PackOf(v2)}});
        Plan none = p;
        for (Top& top : none.Tops)
            for (Row& r : top.Rows) r.Ticked = false;
        const PackUpdate::Done d = Run(t, none);
        CHECK(d.Ok && d.Count == 0 && d.Changed.empty());
        nlohmann::json marked = before;
        for (const char* section : {"root", "chains", "scheduled"})
            for (nlohmann::json& folder : marked[section]["children"]) folder["pack"]["version"] = 2;
        CHECK(t.ToJson() == marked);

        // Undo import puts back what was there.
        Tree back;
        CHECK(back.FromJson(before));
        CHECK(Run(back, p).Count == 3 && back.ToJson() != before);
        CHECK(back.FromJson(before) && back.ToJson() == before);
    }

    // The library changed while the window was open.
    void TestKeepTicks()
    {
        const Fill v1 = ChainPack({"A=1", "B=1", "C=1", "Out=1"}), v2 = ChainPack({"C=2", "B=2", "A=2", "New=2"});
        const Files files{{1, PackOf(v1)}, {2, PackOf(v2)}};
        Tree t;
        Import(t, v1, 1);
        Plan p = CompareTo(t, 2, files);
        CHECK(p.Tops.size() == 1);
        if (p.Tops.size() != 1) return;
        for (const char* off : {"A", "B", "New", "Out"}) Tick(p.Tops[0], std::string("Gang War>") + off, false);
        CHECK(Is(p.Tops[0], "Gang War", EKind::Order, true));
        Tick(p.Tops[0], "Gang War", false, true);
        if (Node* m = InChains(t, std::string(kChain) + ">C")) m->Lines[0].Message = "mine"; // was ticked: Updated
        if (Node* m = InChains(t, std::string(kChain) + ">B")) t.Delete(*m);
        Plan now = CompareTo(t, 2, files);
        PackUpdate::KeepTicks(p, now);
        CHECK(now.Tops.size() == 1);
        if (now.Tops.size() != 1) return;
        const Top& top = now.Tops[0];
        CHECK(Is(top, "Gang War>C", EKind::YouChanged, false) && Is(top, "Gang War>B", EKind::YouDeleted, false));
        CHECK(Is(top, "Gang War>A", EKind::Updated, false) && Is(top, "Gang War>New", EKind::New, false) && Is(top, "Gang War>Out", EKind::TakenOut, false));
        CHECK(Is(top, "Gang War", EKind::Order, false));
        // The old plan applied to the changed library: found again by id, and it says what it couldn't do.
        Tick(p.Tops[0], "Gang War>B", true);
        const PackUpdate::Done d = Run(t, p);
        CHECK(!d.Ok && !InChains(t, std::string(kChain) + ">B"));
        if (Node* f = InChains(t, "End of Dragons")) t.Delete(*f);
        CHECK(!Run(t, p).Ok && t.Chains().Children.empty());
    }

    // Update was clicked on a preview the library has moved on from: only the very same rows go ahead.
    void TestSameRows()
    {
        using PackUpdate::SameRows;
        const Fill v1 = ChainPack({"A=1", "B=1"});
        const Files files{{1, PackOf(v1)}, {2, PackOf(ChainPack({"A=2", "B=1", "C=2"}))}};
        Tree t;
        Import(t, v1, 1);
        const Plan shown = CompareTo(t, 2, files);
        CHECK(shown.Tops.size() == 1 && SameRows(shown, shown) && SameRows(Plan(), Plan()) && !SameRows(shown, Plan()));
        // Something else in the library.
        Macro(t, nullptr, "Mine", "mine");
        CHECK(SameRows(shown, CompareTo(t, 2, files)));
        // Another tick.
        Plan other = CompareTo(t, 2, files);
        if (!other.Tops.empty()) Tick(other.Tops[0], "Gang War>A", false);
        CHECK(!SameRows(shown, other));
        // The player changed a macro of the pack: another kind of row.
        Node* a = InChains(t, std::string(kChain) + ">A");
        CHECK(a);
        if (a) a->Lines[0].Message = "mine";
        CHECK(!SameRows(shown, CompareTo(t, 2, files)));
        // It was that already, but the text that would be lost is another one now: the same row.
        const Plan changed = CompareTo(t, 2, files);
        if (a) a->Lines[0].Message = "mine, too";
        CHECK(SameRows(changed, CompareTo(t, 2, files)));
        // Another copy of the pack came in, or the folder's version is another one.
        Import(t, v1, 1);
        CHECK(!SameRows(changed, CompareTo(t, 2, files)));
    }

    void TestMergeOrder()
    {
        using PackUpdate::MergeOrder;
        CHECK(MergeOrder({"a", "b", "c"}, {"c", "a", "x", "b"}, true) == (Keys{"c", "a", "x", "b"}));
        CHECK(MergeOrder({"a", "mine", "b", "c"}, {"c", "a", "x", "b"}, true) == (Keys{"c", "a", "mine", "x", "b"})); // behind the step it followed
        CHECK(MergeOrder({"a", "m1", "m2", "b"}, {"b", "a"}, true) == (Keys{"b", "a", "m1", "m2"}));
        CHECK(MergeOrder({"mine", "a", "b"}, {"b", "a"}, true) == (Keys{"mine", "b", "a"})); // it followed nothing: first
        CHECK(MergeOrder({"b", "a"}, {"a", "x", "b"}, false) == (Keys{"b", "a", "x"})); // the player's order; x behind a
        CHECK(MergeOrder({"b", "a"}, {"x", "y", "a", "b"}, false) == (Keys{"x", "y", "b", "a"}));
        CHECK(MergeOrder({}, {"a", "b"}, false) == (Keys{"a", "b"}) && MergeOrder({"a", "b"}, {}, true) == (Keys{"a", "b"}));
    }

    void TestOrder()
    {
        const Fill v1 = ChainPack({"a=1", "b=1", "c=1"}), v2 = ChainPack({"c=1", "a=1", "x=2", "b=1"}), v3 = ChainPack({"a=1", "x=2", "b=1", "c=1"});
        const Files files{{1, PackOf(v1)}, {2, PackOf(v2)}, {3, PackOf(v3)}};
        Tree t;
        const auto start = [&](std::initializer_list<const char*> aToEnd)
        {
            t = Tree();
            Import(t, v1, 1);
            Node* chain = InChains(t, kChain);
            for (const char* name : aToEnd)
                if (Node* m = InChains(t, std::string(kChain) + ">" + name); m && chain) t.Move(*m, *chain, MacroTree::EDrop::Into);
            return chain;
        };
        const auto after = [&](const Plan& aPlan)
        {
            CHECK(Run(t, aPlan).Ok);
            return NamesIn(InChains(t, kChain));
        };
        start({});
        Plan p = CompareTo(t, 2, files);
        CHECK(p.Tops.size() == 1 && Is(p.Tops[0], "Gang War", EKind::Order, true) && p.Tops[0].Rows.size() == 2);
        CHECK(after(p) == (Keys{"c", "a", "x", "b"}));
        // Unticked: the player's order, x behind a.
        start({});
        p = CompareTo(t, 2, files);
        Tick(p.Tops.at(0), "Gang War", false, true);
        CHECK(after(p) == (Keys{"a", "x", "b", "c"}));
        // Only the order.
        start({});
        p = CompareTo(t, 2, files);
        Tick(p.Tops.at(0), "Gang War>x", false);
        CHECK(after(p) == (Keys{"c", "a", "b"}));
        // The player's own order stays, and there's no row for it.
        start({"a"}); // b c a
        p = CompareTo(t, 2, files);
        CHECK(RowAt(p.Tops.at(0), "Gang War", true) == p.Tops[0].Rows.size());
        CHECK(after(p) == (Keys{"b", "c", "a", "x"}));
        // The order didn't change, or the old version isn't known: no row either.
        start({});
        p = CompareTo(t, 3, files);
        CHECK(p.Tops.at(0).Rows.size() == 1 && after(p) == (Keys{"a", "x", "b", "c"}));
        start({});
        CHECK(CompareTo(t, 2, {{2, files.at(2)}}).Tops.at(0).Rows.size() == 1);
        // The player's own step stays behind the one it followed.
        if (Node* chain = start({}))
            if (Node* mine = Macro(t, chain, "mine", "mine"); mine && InChains(t, std::string(kChain) + ">a"))
                t.Move(*mine, *InChains(t, std::string(kChain) + ">a"), MacroTree::EDrop::After);
        CHECK(NamesIn(InChains(t, kChain)) == (Keys{"a", "mine", "b", "c"}));
        CHECK(after(CompareTo(t, 3, files)) == (Keys{"a", "mine", "x", "b", "c"}));
    }

    // A real pack against itself.
    void TestOfficial()
    {
        for (const char* path : {"tests/samples/official/en/heart-of-thorns.json", "tests/samples/official/de/heart-of-thorns_de.json"})
        {
            const auto file = std::make_shared<Exchange::Package>(Exchange::FromPath(path));
            CHECK(file->Ok());
            const Fill pack = [&](Tree& t) { t = Exchange::FromPath(path).Items; };
            Tree t;
            Import(t, pack, 1);
            const Files files{{1, file}, {2, file}};
            Plan p = CompareTo(t, 2, files);
            CHECK(!p.Tops.empty());
            for (const Top& top : p.Tops) CHECK(top.HadOld && top.Rows.empty());
            p = CompareTo(t, 2, {{2, file}});
            CHECK(!p.Tops.empty());
            for (const Top& top : p.Tops) CHECK(!top.HadOld && top.Rows.empty());
        }
    }
}

void RunPackUpdateTests()
{
    TestSameNote();
    TestHasSourceTime();
    TestSameContent();
    TestTable();
    TestNoNewer();
    TestAlwaysTheirs();
    TestCooldownAndSchedule();
    TestSounds();
    TestNotes();
    TestFoldersOwnFields();
    TestLost();
    TestOldVersions();
    TestSeveralFolders();
    TestNewPart();
    TestRenamed();
    TestDeletedChain();
    TestNewChain();
    TestChainTakenOut();
    TestFolderTurnedChain();
    TestPartTakenOut();
    TestTooDeep();
    TestLinkedMacros();
    TestNothingTicked();
    TestKeepTicks();
    TestSameRows();
    TestMergeOrder();
    TestOrder();
    TestOfficial();
}
