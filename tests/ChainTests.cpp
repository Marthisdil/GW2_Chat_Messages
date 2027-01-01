// SPDX-License-Identifier: LGPL-3.0-only
// Standalone tests for chained macros' library side (docs/design.md, "Chained macros"): the Chains
// tree's rules in src/MacroTree.cpp (where chains, folders and macros may go, moving and copying
// macros in and out, "Make a chain from this folder", sorting, filters), the trash bin, the saved
// "chains" section, the tree copier, export and import (src/Exchange.cpp) and the library search
// (src/Search.cpp).

#include <fstream>
#include <sstream>
#include <string>
#include <vector>

#include <nlohmann/json.hpp>

#include "Advanced.h"
#include "Exchange.h"
#include "MacroTree.h"
#include "Search.h"
#include "SetupCheck.h"
#include "TestCheck.h"

using namespace MacroTree;
using nlohmann::json;

namespace
{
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

    // Library: Raids > (Ready macro with a hotkey, cooldown, favourite and pin; Wing 3 > Gors).
    // Chains: Metas (folder) > Formups (chain) > (A, B); Solo (chain, empty).
    struct Lib
    {
        Tree  t;
        Node* raids  = nullptr;
        Node* ready  = nullptr;
        Node* wing   = nullptr;
        Node* gors   = nullptr;
        Node* metas  = nullptr;
        Node* formup = nullptr;
        Node* a      = nullptr;
        Node* b      = nullptr;
        Node* solo   = nullptr;
        Lib()
        {
            raids = t.AddFolder(nullptr, "Raids").Target;
            ready = t.AddMacro(raids, "Ready").Target;
            ready->Hotkey      = Hotkey::FromString("Ctrl+F1");
            ready->CooldownSec = 30;
            ready->Favourite   = true;
            ready->Lines.push_back({EChannel::Squad, "Ready?", "", false});
            t.Pin(ready->Id);
            wing   = t.AddFolder(raids, "Wing 3").Target;
            gors   = t.AddMacro(wing, "Gors").Target;
            metas  = t.AddFolder(&t.Chains(), "Metas").Target;
            formup = t.AddChain(metas, "Formups").Target;
            a      = t.AddMacro(formup, "A").Target;
            b      = t.AddMacro(formup, "B").Target;
            solo   = t.AddChain(nullptr, "Solo").Target;
        }
    };

    void TestPlaces()
    {
        Lib l;
        CHECK(l.metas && l.formup && l.a && l.b && l.solo);
        CHECK(l.t.Find(kChainsNodeId) == &l.t.Chains() && l.t.Chains().Parent == nullptr);
        CHECK(l.formup->IsChain() && l.formup->IsFolder() && !l.metas->IsChain());
        CHECK(InChains(*l.a) && InChains(*l.metas) && InChains(l.t.Chains()) && !InChains(*l.gors) && !InChains(l.t.Root()));
        CHECK(ChainOf(*l.a) == l.formup && ChainOf(*l.gors) == nullptr && ChainOf(*l.formup) == nullptr);
        CHECK(l.t.Find(l.a->Id) == l.a); // Find looks in both trees
        CHECK(l.t.HasChains());
        // The Chains node isn't a level: its folders are level 1, the chain inside one level 2.
        CHECK(Tree::FolderLevel(*l.metas) == 1 && Tree::FolderLevel(*l.formup) == 2 && Tree::FolderLevel(*l.a) == 2);

        CHECK(!l.t.AddMacro(&l.t.Chains(), "Loose").Ok);    // a macro must be in a chain
        CHECK(!l.t.AddMacro(l.metas, "Loose").Ok);
        CHECK(!l.t.AddFolder(l.formup, "Inside").Ok);       // nothing but macros in a chain
        CHECK(!l.t.AddChain(l.formup, "Nested").Ok);
        CHECK(!l.t.AddChain(l.raids, "Lost").Ok);            // chains only in the Chains tree
        CHECK(!l.t.AddKnownFree(&l.t.Root(), ENodeType::Folder, "Lost", EGroup::Chain).Ok);
        CHECK(l.t.AddChain(l.metas, "Second").Ok);
        CHECK(!l.t.AddChain(l.metas, "formups").Ok);         // names are unique among siblings
        CHECK(!l.t.AddFolder(l.metas, "Formups").Ok);        // a chain and a folder share names

        // Six levels in all, the chain counting as one.
        Node* f = l.metas;
        for (int i = 2; i <= 5; i++) f = l.t.AddFolder(f, "L" + std::to_string(i)).Target;
        CHECK(f && Tree::FolderLevel(*f) == 5);
        Result deep = l.t.AddChain(f, "Deepest");
        CHECK(deep.Ok && Tree::FolderLevel(*deep.Target) == 6);
        Node* six = l.t.AddFolder(f, "L6").Target;
        CHECK(six && !l.t.AddChain(six, "Too deep").Ok);
        CHECK(l.t.AddMacro(deep.Target, "Fine").Ok);         // a macro in a level-6 chain
    }

    void TestMoves()
    {
        Lib l;
        // Into a chain: the hotkey, cooldown, favourite mark and pin go.
        CHECK(l.t.CanMove(*l.ready, *l.formup, EDrop::Into).Ok);
        Result r = l.t.Move(*l.ready, *l.a, EDrop::After);
        CHECK(r.Ok && l.ready->Parent == l.formup && l.formup->Children[1].get() == l.ready);
        CHECK(l.ready->Hotkey.Empty() && l.ready->CooldownSec == 0 && !l.ready->Favourite && !l.t.IsPinned(l.ready->Id));
        CHECK(l.ready->Lines.size() == 1); // its lines stay
        // Out again: nothing comes back.
        CHECK(l.t.Move(*l.ready, *l.raids, EDrop::Into).Ok);
        CHECK(!InChains(*l.ready) && l.ready->Hotkey.Empty() && l.ready->CooldownSec == 0);
        // To the library's top level (the empty space below the tree).
        CHECK(l.t.Move(*l.b, l.t.Root(), EDrop::Into).Ok && l.b->Parent == &l.t.Root());
        CHECK(l.t.Move(*l.b, *l.a, EDrop::Before).Ok && l.formup->Children.front().get() == l.b); // reorder

        CHECK(!l.t.CanMove(*l.a, *l.metas, EDrop::Into).Ok);       // loose in a folder of chains
        CHECK(!l.t.CanMove(*l.a, *l.formup, EDrop::Before).Ok);    // beside the chain = in its folder
        CHECK(!l.t.CanMove(*l.a, l.t.Chains(), EDrop::Into).Ok);
        CHECK(!l.t.CanMove(*l.wing, l.t.Chains(), EDrop::Into).Ok);   // a library folder stays out
        CHECK(!l.t.CanMove(*l.wing, *l.formup, EDrop::Into).Ok);
        CHECK(!l.t.CanMove(*l.formup, l.t.Root(), EDrop::Into).Ok);   // a chain stays in
        CHECK(!l.t.CanMove(*l.formup, *l.raids, EDrop::Into).Ok);
        CHECK(!l.t.CanMove(*l.metas, *l.raids, EDrop::Into).Ok);      // so does a folder of chains
        CHECK(!l.t.CanMove(*l.solo, *l.formup, EDrop::Into).Ok);      // no chain in a chain
        CHECK(l.t.CanMove(*l.solo, *l.metas, EDrop::Into).Ok);
        CHECK(l.t.Move(*l.solo, *l.formup, EDrop::After).Ok && l.solo->Parent == l.metas);
        CHECK(l.t.Move(*l.solo, l.t.Chains(), EDrop::Into).Ok && l.solo->Parent == &l.t.Chains());
        Node* gors2 = l.t.AddMacro(l.solo, "Gors").Target;
        CHECK(gors2 && !l.t.CanMove(*l.gors, *l.solo, EDrop::Into).Ok); // a name taken in the chain

        // Move up / Move down stop at a chain's ends: a chain's macro never leaves it that way.
        Node* first = l.formup->Children.front().get();
        Result step = l.t.Step(*first, -1);
        CHECK(step.Ok && !step.Target && first->Parent == l.formup);
        Node* last = l.formup->Children.back().get();
        step = l.t.Step(*last, +1);
        CHECK(step.Ok && !step.Target && last->Parent == l.formup);
        step = l.t.Step(*first, +1);
        CHECK(step.Ok && step.Target == first && l.formup->Children[1].get() == first);
    }

    void TestCopies()
    {
        Lib l;
        l.ready->LinkFile = "ready.txt";
        l.ready->Note     = "Before each boss";
        l.ready->MapIds   = {1062};
        const uint64_t id = l.ready->Id;
        Result r = l.t.CopyToChain(*l.ready, *l.solo);
        CHECK(r.Ok && r.Target && r.Note.empty() && r.Target->Parent == l.solo && l.solo->Children.size() == 1);
        const Node& c = *r.Target;
        CHECK(c.Id != id && c.Name == "Ready" && c.Lines.size() == 1 && c.Note == "Before each boss" && c.MapIds == std::vector<int>({1062}));
        CHECK(c.Hotkey.Empty() && c.CooldownSec == 0 && !c.Favourite && c.LinkFile.empty());
        CHECK(!l.ready->Hotkey.Empty() && l.ready->Favourite && l.t.IsPinned(id)); // the original is untouched
        r = l.t.CopyToChain(*l.ready, *l.solo);
        CHECK(r.Ok && r.Target->Name == "Ready (2)" && !r.Note.empty());
        CHECK(!l.t.CopyToChain(*l.ready, *l.metas).Ok); // only into a chain
        CHECK(!l.t.CopyToChain(*l.raids, *l.solo).Ok);  // only a macro

        // Duplicate in a chain stays in the chain and makes no chain.
        r = l.t.Duplicate(*l.a);
        CHECK(r.Ok && r.Target->Parent == l.formup && r.Target->Name == "A (2)" && l.formup->Children[1].get() == r.Target);
    }

    // "Send one line at random" is never on in a chain (owner, 2026-12-19): every way in clears it,
    // and a send ignores one that's still set.
    void TestNoRandomLine()
    {
        Lib l;
        l.ready->RandomLine = true;
        l.gors->RandomLine  = true;
        CHECK(SendsRandomLine(*l.ready));
        Result r = l.t.CopyToChain(*l.ready, *l.solo);
        CHECK(r.Ok && !r.Target->RandomLine && l.ready->RandomLine); // the original keeps it
        r = l.t.MakeChainFromFolder(*l.raids, nullptr);
        CHECK(r.Ok && r.Target->Children.size() == 2);
        for (const auto& c : r.Target->Children) CHECK(!c->RandomLine);
        CHECK(l.ready->RandomLine && l.gors->RandomLine);
        // Moved in: off, and moved out again it stays off.
        CHECK(l.t.Move(*l.gors, *l.solo, EDrop::Into).Ok && !l.gors->RandomLine);
        CHECK(l.t.Move(*l.gors, *l.raids, EDrop::Into).Ok && !l.gors->RandomLine);
        // A stale flag on a step: the send ignores it, and it's gone after a save and a load.
        l.a->RandomLine = true;
        CHECK(!SendsRandomLine(*l.a));
        Tree back;
        std::vector<std::string> w;
        CHECK(back.FromJson(l.t.ToJson(), &w) && w.empty());
        CHECK(back.Find(l.a->Id) && !back.Find(l.a->Id)->RandomLine);
        CHECK(back.Find(l.ready->Id) && back.Find(l.ready->Id)->RandomLine); // the library's stays
        // Imported into a chain: off too.
        Exchange::Package p = Exchange::FromJsonText(R"({"format":2,"kind":"export","root":{"children":[]},
            "chains":{"children":[{"type":"chain","id":"0000000000000001","name":"R","children":[
              {"type":"macro","id":"0000000000000002","name":"S","random_line":true,"lines":[]}]}]}})");
        Tree mine;
        Exchange::Options o;
        Exchange::Apply(mine, mine.Root(), Exchange::BuildPlan(mine, mine.Root(), p.Items, o), o);
        const Node* c = Child(mine.Chains(), "R");
        CHECK(c && c->Children.size() == 1 && !c->Children[0]->RandomLine);
    }

    // A chain's own note: saved as "chain_note" (docs/design.md, "Chained macros", "A chain's note").
    void TestChainNote()
    {
        Lib l;
        CHECK(l.t.ToJson().dump().find("chain_note") == std::string::npos); // none: not written
        l.formup->Note = "Starts at 01:00 UTC\nF\xC3\xBCr alle"; // Für
        const json j = l.t.ToJson();
        const json& jc = j["chains"]["children"][0]["children"][0];
        // Not "note": a version from before this would drop that, but keeps a name it doesn't know.
        CHECK(jc.value("chain_note", "") == l.formup->Note && !jc.contains("note"));
        CHECK(j.value("format", 0) == kFormatWithChains); // additive
        Tree back;
        std::vector<std::string> w;
        CHECK(back.FromJson(j, &w) && w.empty() && back.ToJson() == j);
        CHECK(back.Find(l.formup->Id) && back.Find(l.formup->Id)->Note == l.formup->Note && !back.Find(l.formup->Id)->Extra);
        TreeCopier copier;
        copier.Start(l.t);
        while (!copier.Step(1)) {}
        CHECK(copier.Take()->ToJson() == j);

        // The library's search finds it, with and without the fold cache.
        CHECK(Search::NodeMatches(*l.formup, Search::Fold("fur alle")) && !Search::NodeMatches(*l.solo, Search::Fold("fur alle")));
        Search::FoldCache cache;
        for (Search::FoldCache* c : {static_cast<Search::FoldCache*>(nullptr), &cache})
        {
            Search::Result r;
            Search::Run(l.t.Root(), &l.t.Chains(), "01:00 utc", Search::Where{}, r, c);
            CHECK(r.Matches.count(l.formup->Id) && r.FolderMatches == 1 && r.MacroMatches == 0 && r.Visible.count(l.a->Id));
        }

        // In the bin and back.
        l.t.MoveToTrash(*l.formup, "2026-12-22T10:00:00Z");
        Tree binned;
        CHECK(binned.FromJson(l.t.ToJson()) && binned.Trash().size() == 1);
        if (binned.Trash().size() == 1)
        {
            const Result r = binned.Restore(0, ERestoreTo::Original);
            CHECK(r.Ok && r.Target->Note == "Starts at 01:00 UTC\nF\xC3\xBCr alle");
        }

        // Exported and imported as it is: "Note where it came from" is for the macros' notes only.
        Lib e;
        e.formup->Note = std::string(kMaxNoteLength, 'x');
        e.a->Note      = "step";
        Exchange::Package p = Exchange::FromJsonText(Exchange::ExportJson({e.formup}).dump());
        CHECK(p.Ok() && p.Warnings.empty());
        Tree mine;
        Exchange::Options o;
        o.SourceNote = "Imported from a test.";
        Exchange::Plan plan = Exchange::BuildPlan(mine, mine.Root(), p.Items, o);
        CHECK(plan.NotesCut == 0 && plan.FromNewer == 0);
        Exchange::Apply(mine, mine.Root(), plan, o);
        Node* got = const_cast<Node*>(Child(mine.Chains(), "Formups"));
        CHECK(got && got->Note == e.formup->Note && Child(*got, "A")->Note == "Imported from a test.\nstep");
        // Replacing a chain takes the import's note.
        if (got) got->Note = "mine";
        o.FolderConflict = Exchange::EChoice::Replace;
        Exchange::Apply(mine, mine.Root(), Exchange::BuildPlan(mine, mine.Root(), p.Items, o), o);
        CHECK(got && got->Note == e.formup->Note);

        // Untrusted: cleaned, cut with a warning, and only text; a folder of chains has none.
        json bad = json::parse(R"({"format":2,"root":{"children":[]},"chains":{"children":[
            {"type":"chain","id":"0000000000000001","name":"Long","children":[]},
            {"type":"chain","id":"0000000000000002","name":"Number","chain_note":42,"children":[]},
            {"type":"folder","id":"0000000000000003","name":"F","chain_note":"x","children":[]}]}})");
        bad["chains"]["children"][0]["chain_note"] = "tab\there " + std::string(2000, 'x');
        Tree t;
        w.clear();
        CHECK(t.FromJson(bad, &w) && w.size() == 1 && w[0].find("Long") != std::string::npos);
        CHECK(Child(t.Chains(), "Long")->Note.size() == kMaxNoteLength && Child(t.Chains(), "Long")->Note.compare(0, 9, "tab here ") == 0);
        CHECK(Child(t.Chains(), "Number")->Note.empty() && Child(t.Chains(), "F")->Note.empty());
    }

    void TestMakeChainFromFolder()
    {
        Lib l;
        l.raids->GameModes = GM_PvE;
        l.raids->Colour    = "blue";
        l.wing->MapIds     = {1062};
        l.gors->GameModes  = GM_PvE | GM_WvW;
        Node* after = l.t.AddMacro(l.raids, "After").Target;
        const size_t before = Tree::CountDescendants(l.t.Root());
        Result r = l.t.MakeChainFromFolder(*l.raids, nullptr);
        CHECK(r.Ok && r.Target && r.Target->IsChain() && r.Target->Parent == &l.t.Chains() && r.Note.empty());
        const Node& ch = *r.Target;
        CHECK(ch.Name == "Raids" && ch.GameModes == GM_PvE && ch.Colour == "blue" && ch.MapIds.empty());
        // Library order: Ready, then Wing 3's Gors, then After.
        CHECK(ch.Children.size() == 3);
        if (ch.Children.size() == 3)
        {
            CHECK(ch.Children[0]->Name == "Ready" && ch.Children[1]->Name == "Gors" && ch.Children[2]->Name == "After");
            CHECK(ch.Children[0]->Hotkey.Empty() && ch.Children[0]->CooldownSec == 0 && !ch.Children[0]->Favourite);
            // Gors keeps its own modes and takes Wing 3's map (Wing 3 isn't in the chain).
            CHECK(ch.Children[1]->GameModes == (GM_PvE | GM_WvW) && ch.Children[1]->MapIds == std::vector<int>({1062}));
            CHECK(ch.Children[2]->MapIds.empty());
            CHECK(ch.Children[0]->Id != l.ready->Id);
        }
        CHECK(Tree::CountDescendants(l.t.Root()) == before && l.ready->Parent == l.raids && !l.ready->Hotkey.Empty()); // untouched
        CHECK(after->Parent == l.raids);
        r = l.t.MakeChainFromFolder(*l.raids, nullptr);
        CHECK(r.Ok && r.Target->Name == "Raids (2)" && !r.Note.empty());
        CHECK(l.t.MakeChainFromFolder(*l.raids, l.metas).Ok);
        CHECK(!l.t.MakeChainFromFolder(*l.raids, l.formup).Ok); // not into a chain
        CHECK(!l.t.MakeChainFromFolder(*l.metas, nullptr).Ok);  // only a library folder
        CHECK(!l.t.MakeChainFromFolder(*l.ready, nullptr).Ok);
    }

    // A whole chain may be a favourite and pinned (docs/design.md, "Favourite chains and scheduled macros").
    void TestFavourite()
    {
        Lib l;
        CHECK(CanBeFavourite(*l.formup) && CanBeFavourite(*l.ready) && CanBeFavourite(*l.raids));
        CHECK(!CanBeFavourite(*l.metas) && !CanBeFavourite(*l.a) && !CanBeFavourite(l.t.Chains()) && !CanBeFavourite(l.t.Root()));
        l.formup->Favourite = true;
        l.t.Pin(l.formup->Id);
        Tree back;
        std::vector<std::string> w;
        CHECK(back.FromJson(l.t.ToJson(), &w) && w.empty());
        CHECK(back.Find(l.formup->Id)->Favourite && back.IsPinned(l.formup->Id));
        // Moved within Chains: both stay.
        CHECK(l.t.Move(*l.formup, l.t.Chains(), EDrop::Into).Ok && l.formup->Favourite && l.t.IsPinned(l.formup->Id));
        // In the bin and back: still a favourite, no longer pinned.
        CHECK(l.t.MoveToTrash(*l.formup, "2027-01-01T10:00:00Z").Ok && !l.t.IsPinned(l.formup->Id));
        CHECK(back.FromJson(l.t.ToJson(), &w) && back.Trash().size() == 1 && back.Trash()[0].Item->Favourite);
        CHECK(l.t.Restore(0, ERestoreTo::Original).Ok && l.formup->Favourite && !l.t.IsPinned(l.formup->Id));
        // Made from a favourite folder: a new chain, not a favourite.
        l.raids->Favourite = true;
        const Result made = l.t.MakeChainFromFolder(*l.raids, nullptr);
        CHECK(made.Ok && !made.Target->Favourite && l.raids->Favourite);
    }

    void TestSortAndFilters()
    {
        Lib l;
        Node* z = l.t.AddChain(l.metas, "Aardvark").Target;
        l.t.SortChildren(*l.formup, false);
        l.t.Move(*l.a, *l.b, EDrop::After); // B, A
        l.t.SortChildren(l.t.Chains(), true);
        CHECK(l.metas->Children.front().get() == z);          // the folder's chains are sorted
        CHECK(l.formup->Children.front().get() == l.b);       // a chain's macros keep their order
        l.t.SortChildren(*l.formup, false);
        CHECK(l.formup->Children.front().get() == l.b);

        // Filters add up through the folder and the chain, as in the library.
        l.metas->GameModes  = GM_PvE;
        l.formup->MapIds    = {15, 50};
        l.a->MapIds         = {50};
        CHECK(IsActive(*l.a, GM_PvE, 50) && !IsActive(*l.a, GM_PvE, 15) && !IsActive(*l.a, GM_WvW, 50));
        CHECK(IsActive(*l.b, GM_PvE, 15) && !IsActive(*l.b, GM_PvE, 99));
        l.a->GameModes = GM_WvW;
        CHECK(NeverActive(*l.a));
    }

    void TestTrash()
    {
        Lib l;
        const uint64_t chainId = l.formup->Id, aId = l.a->Id, bId = l.b->Id;
        // A chain's macro: back at its old place.
        CHECK(l.t.MoveToTrash(*l.a, "2026-12-16T10:00:00Z").Ok);
        CHECK(l.t.Trash().size() == 1 && l.t.Trash()[0].From == ESection::Chains && l.t.Trash()[0].FromIndex == 0);
        CHECK(Tree::FromPathText(l.t.Trash()[0]) == "Chains > Metas > Formups");
        CHECK(l.t.OriginalFolderExists(0));
        Result r = l.t.Restore(0, ERestoreTo::Original);
        CHECK(r.Ok && l.formup->Children.front()->Id == aId);
        // Its place gone (the chain got shorter): at the end.
        l.t.MoveToTrash(*l.t.Find(bId), "2026-12-16T10:01:00Z");
        l.t.MoveToTrash(*l.t.Find(aId), "2026-12-16T10:02:00Z");
        CHECK(l.t.Restore(static_cast<size_t>(l.t.TrashIndexOf(bId)), ERestoreTo::Original).Ok); // index 1 in an empty chain
        CHECK(l.formup->Children.size() == 1 && l.formup->Children[0]->Id == bId);
        CHECK(l.t.Restore(static_cast<size_t>(l.t.TrashIndexOf(aId)), ERestoreTo::Original).Ok);
        CHECK(l.formup->Children.size() == 2 && l.formup->Children[0]->Id == aId);

        // A whole chain: back with its macros.
        CHECK(l.t.MoveToTrash(*l.formup, "2026-12-16T10:03:00Z").Ok && !l.t.Find(aId));
        CHECK(l.t.Trash()[0].From == ESection::Chains && l.t.Trash()[0].Item->IsChain());
        r = l.t.Restore(0, ERestoreTo::Original);
        CHECK(r.Ok && r.Target && r.Target->Id == chainId && r.Target->IsChain() && r.Target->Parent == l.metas);
        const Node* backA = l.t.Find(aId);
        CHECK(backA && backA->Parent == r.Target && r.Target && r.Target->Children.size() == 2);

        // A chain's macro whose chain is gone.
        l.t.MoveToTrash(*l.t.Find(aId), "2026-12-16T10:04:00Z");
        l.t.MoveToTrash(*l.t.Find(chainId), "2026-12-16T10:05:00Z");
        const size_t ai = static_cast<size_t>(l.t.TrashIndexOf(aId));
        CHECK(!l.t.OriginalFolderExists(ai));
        CHECK(!l.t.Restore(ai, ERestoreTo::Original).Ok);
        r = l.t.Restore(ai, ERestoreTo::RecreateFolders); // the chain comes back (empty, a new one)
        CHECK(r.Ok && r.Target->Parent->IsChain() && r.Target->Parent->Name == "Formups" && r.Target->Parent->Parent == l.metas);
        CHECK(r.Target->Parent->Id == chainId || !l.t.Find(chainId) || l.t.Find(chainId) == r.Target->Parent);
        // The old chain restored now: its id may be taken, its name is: " (2)".
        const int ci = l.t.TrashIndexOf(chainId);
        if (ci >= 0)
        {
            r = l.t.Restore(static_cast<size_t>(ci), ERestoreTo::Original);
            CHECK(r.Ok && r.Target->IsChain());
        }
        // To the top level: a chain's macro goes to the library's, a chain to the top of Chains.
        Node* any = l.t.Find(aId);
        CHECK(any && l.t.MoveToTrash(*any, "2026-12-16T10:06:00Z").Ok);
        r = l.t.Restore(0, ERestoreTo::TopLevel);
        CHECK(r.Ok && r.Target->Parent == &l.t.Root() && !InChains(*r.Target));
        CHECK(l.t.MoveToTrash(*l.metas, "2026-12-16T10:07:00Z").Ok);
        r = l.t.Restore(0, ERestoreTo::TopLevel);
        CHECK(r.Ok && r.Target->Parent == &l.t.Chains());
        // A library item still restores into the library.
        CHECK(l.t.MoveToTrash(*l.gors, "2026-12-16T10:08:00Z").Ok && l.t.Trash()[0].From == ESection::Library);
        CHECK(l.t.Restore(0, ERestoreTo::Original).Ok && l.gors->Parent == l.wing);
        // A chain's macro with no chain on record can't have its folders recreated.
        Tree t;
        Node* c = t.AddChain(nullptr, "C").Target;
        Node* m = t.AddMacro(c, "M").Target;
        t.MoveToTrash(*m, "x");
        CHECK(t.OriginalFolderExists(0));
    }

    void TestSaved()
    {
        // An empty Chains tree isn't written: a library without chains looks as before.
        Tree plain;
        plain.AddFolder(nullptr, "F");
        CHECK(!plain.HasChains() && !plain.ToJson().contains("chains"));
        CHECK(plain.Format() == kFormatWithoutChains && plain.ToJson().value("format", 0) == 1); // no chains: format 1

        Lib l;
        l.t.MoveToTrash(*l.b, "2026-12-16T10:00:00Z");
        Node* gone = l.t.AddFolder(nullptr, "Gone").Target;
        l.t.MoveToTrash(*gone, "2026-12-16T11:00:00Z");
        const json j = l.t.ToJson();
        CHECK(j.value("format", 0) == kFormatWithChains && kFormatWithChains == 2); // with chains: format 2
        CHECK(j.contains("chains") && j["chains"]["children"].size() == 2);
        CHECK(j["chains"]["children"][0]["type"] == "folder" && j["chains"]["children"][0]["children"][0]["type"] == "chain");
        CHECK(j["chains"]["children"][1]["type"] == "chain");
        // The bin: the library's item under "trash", the chain's macro in the chains section's own.
        CHECK(j["trash"].size() == 1 && j["trash"][0]["item"]["name"] == "Gone");
        CHECK(j["chains"]["trash"].size() == 1 && j["chains"]["trash"][0]["item"]["name"] == "B");
        CHECK(j.dump().find("\"chain\"") != std::string::npos);
        CHECK(j["root"].dump().find("\"chain\"") == std::string::npos && j["trash"].dump().find("\"chain\"") == std::string::npos);

        Tree back;
        std::vector<std::string> w;
        CHECK(back.FromJson(j, &w) && w.empty());
        const Node* metas = Child(back.Chains(), "Metas");
        const Node* formup = metas ? Child(*metas, "Formups") : nullptr;
        CHECK(formup && formup->IsChain() && formup->Id == l.formup->Id && formup->Children.size() == 1);
        CHECK(Child(back.Chains(), "Solo") && Child(back.Chains(), "Solo")->IsChain());
        CHECK(back.Trash().size() == 2 && back.Trash()[0].Item->Name == "Gone" && back.Trash()[0].From == ESection::Library);
        CHECK(back.Trash()[1].Item->Name == "B" && back.Trash()[1].From == ESection::Chains);
        CHECK(back.ToJson() == j); // the same file again
    }

    // Format 2 only while there are chains (docs/design.md, "Saved files"): an older build opens
    // such a file read-only instead of dropping chains too big for its Extra limits.
    void TestFormat()
    {
        Lib l;
        CHECK(l.t.Format() == kFormatWithChains && l.t.ToJson().value("format", 0) == 2);
        // Exports: format 2 only when they hold chains.
        CHECK(Exchange::ExportJson({l.raids}).value("format", 0) == kFormatWithoutChains);
        CHECK(Exchange::ExportJson({l.formup}).value("format", 0) == kFormatWithChains);
        CHECK(Exchange::ExportJson({l.a}).value("format", 0) == kFormatWithoutChains); // a chain's macro alone: an ordinary macro
        CHECK(Exchange::ExportJson({l.raids}, 7).value("format", 0) == 7); // a newer version's number is kept
        // A chain item in the bin still needs format 2; with none left anywhere it's format 1 again.
        while (!l.t.Chains().Children.empty()) CHECK(l.t.MoveToTrash(*l.t.Chains().Children.front(), "2026-12-16T12:00:00Z").Ok);
        CHECK(l.t.HasChains() && l.t.Format() == kFormatWithChains);
        l.t.EmptyTrash();
        CHECK(!l.t.HasChains() && l.t.Format() == kFormatWithoutChains && l.t.ToJson().value("format", 0) == 1);
        // A newer version's file keeps its own number, chains or not.
        Tree newer;
        CHECK(newer.FromJson(json::parse(R"({"format":5,"root":{"children":[]}})")) && newer.FromNewerVersion() && newer.Format() == 5);
        // Format 2 is read by this build: not a newer version's.
        Tree two;
        CHECK(two.FromJson(json::parse(R"({"format":2,"root":{"children":[]}})")) && !two.FromNewerVersion() && two.Format() == 1);
    }

    void TestSample()
    {
        const std::string text = ReadSample("macros_format2.json");
        CHECK(!text.empty());
        if (text.empty()) return;
        Tree t;
        std::vector<std::string> w;
        CHECK(t.FromJson(json::parse(text), &w));
        CHECK(w.empty() && t.FormatRead() == 2 && !t.FromNewerVersion() && t.Format() == 2);
        // The same file saved as format 1 (by a build before format 2) reads the same, and is
        // saved as format 2 from then on.
        json asOne = json::parse(text);
        asOne["format"] = 1;
        Tree one;
        std::vector<std::string> w1;
        CHECK(one.FromJson(asOne, &w1) && w1.empty() && one.FormatRead() == 1 && !one.FromNewerVersion());
        CHECK(one.ToJson().value("format", 0) == 2 && one.Chains().Children.size() == t.Chains().Children.size());
        const Node* metas = Child(t.Chains(), "Meta trains");
        CHECK(metas && !metas->IsChain() && metas->GameModes == GM_PvE);
        const Node* formups = metas ? Child(*metas, "Meta formups") : nullptr;
        CHECK(formups && formups->IsChain() && formups->MapIds == std::vector<int>({1452}) && formups->Children.size() == 2);
        CHECK(formups && formups->Note == "Starts at 01:00 UTC\nUpdated 2026-12-22");
        if (formups && formups->Children.size() == 2)
        {
            CHECK(formups->Children[0]->Name == "Formup: Auric" && formups->Children[0]->Lines.size() == 2);
            CHECK(formups->Children[1]->Note == "Second stop");
            CHECK(IsActive(*formups->Children[0], GM_PvE, 1452) && !IsActive(*formups->Children[0], GM_PvE, 15));
        }
        const Node* inst = Child(t.Chains(), "Instructions");
        // Its "random_line" (an older file's) is dropped: a chain's step sends every line.
        CHECK(inst && inst->IsChain() && inst->Note.empty() && !inst->Expanded && inst->Children.size() == 1 && !inst->Children[0]->RandomLine);
        // The bin, newest first: the chain's macro (15th), the library's macro (14th), the old chain (13th).
        CHECK(t.Trash().size() == 3);
        if (t.Trash().size() == 3)
        {
            CHECK(t.Trash()[0].From == ESection::Chains && t.Trash()[0].Item->Name == "Formup: Dragon's Stand" && t.OriginalFolderExists(0));
            CHECK(t.Trash()[1].From == ESection::Library && t.Trash()[1].Item->Name == "Old hello");
            CHECK(t.Trash()[2].From == ESection::Chains && t.Trash()[2].Item->IsChain() && t.Trash()[2].Item->Children.size() == 1);
            CHECK(t.Restore(0, ERestoreTo::Original).Ok && formups && formups->Children.size() == 3 &&
                  formups->Children[2]->Name == "Formup: Dragon's Stand");
        }
        CHECK(Child(t.Root(), "Hello") != nullptr);
    }

    void TestParserRules()
    {
        // Only a hand-edited file breaks these; each such entry is left out with a warning.
        const json j = json::parse(R"({"format":1,"root":{"children":[
              {"type":"chain","id":"0000000000000002","name":"Lost chain","children":[]},
              {"type":"folder","id":"4558414D504C4531","name":"Examples","children":[]}]},
            "chains":{"children":[
              {"type":"macro","id":"0000000000000003","name":"Loose","lines":[]},
              {"type":"chain","id":"434841494E533031","name":"Takes the Chains id","favourite":true,"children":[
                {"type":"folder","id":"0000000000000005","name":"Folder in chain","children":[]},
                {"type":"chain","id":"0000000000000006","name":"Chain in chain","children":[]},
                {"type":"macro","id":"0000000000000007","name":"Keyed","hotkey":"Ctrl+F2","cooldown_sec":10,"favourite":true,"lines":[]}]},
              {"type":"folder","id":"0000000000000008","name":"Group","favourite":true,"children":[
                {"type":"chain","id":"0000000000000009","name":"Inner","children":[]}]}]}})");
        Tree t;
        std::vector<std::string> w;
        CHECK(t.FromJson(j, &w));
        CHECK(t.Root().Children.size() == 1 && t.Root().Children[0]->Id == kReservedExamplesId); // the chain left out
        CHECK(t.Chains().Children.size() == 2);
        const Node* c = Child(t.Chains(), "Takes the Chains id");
        CHECK(c && c->IsChain() && c->Id != kChainsNodeId && c->Children.size() == 1);
        CHECK(c && c->Favourite); // a chain may be one; its macros and the folders of chains never are
        const Node* keyed = c ? Child(*c, "Keyed") : nullptr;
        CHECK(keyed && keyed->Hotkey.Empty() && keyed->CooldownSec == 0 && !keyed->Favourite);
        const Node* group = Child(t.Chains(), "Group");
        CHECK(group && !group->Favourite && group->Children.size() == 1 && group->Children[0]->IsChain());
        CHECK(t.Find(kChainsNodeId) == &t.Chains());
        // Lost chain, loose macro, folder in chain, chain in chain, the hotkey, the new id.
        CHECK(w.size() == 6);
        // The reserved Examples id is never kept in the Chains tree.
        const json k = json::parse(R"({"format":1,"root":{"children":[]},"chains":{"children":[
              {"type":"folder","id":"4558414D504C4531","name":"Not examples","children":[]}]}})");
        Tree t2;
        CHECK(t2.FromJson(k) && t2.Chains().Children.size() == 1 && t2.Chains().Children[0]->Id != kReservedExamplesId);
        // A newer version's field on the chains section is kept and written back.
        const json n = json::parse(R"({"format":1,"root":{"children":[]},"chains":{"children":[],"layout":"grid"}})");
        Tree t3;
        CHECK(t3.FromJson(n) && t3.HasChains() && t3.ToJson()["chains"].value("layout", std::string()) == "grid");
        // A "chains" that isn't an object is left out, with a warning (never silently).
        const json bad = json::parse(R"({"format":1,"root":{"children":[]},"chains":[]})");
        Tree t4;
        std::vector<std::string> w4;
        CHECK(t4.FromJson(bad, &w4) && !t4.HasChains() && w4.size() == 1);
    }

    void TestCopier()
    {
        Lib l;
        l.t.MoveToTrash(*l.b, "2026-12-16T10:00:00Z");
        TreeCopier c;
        c.Start(l.t);
        while (!c.Step(1)) {}
        const auto copy = c.Take();
        CHECK(copy && copy->ToJson() == l.t.ToJson());
        CHECK(copy && copy->Find(l.formup->Id) && copy->Find(l.formup->Id)->IsChain());
        CHECK(copy && copy->Trash().size() == 1 && copy->Trash()[0].From == ESection::Chains);
    }

    void TestExchange()
    {
        Lib l;
        // A chain or folder of chains goes into "chains"; a chain's macro alone is an ordinary macro.
        json e = Exchange::ExportJson({l.formup});
        CHECK(e["root"]["children"].empty() && e["chains"]["children"].size() == 1 && e["chains"]["children"][0]["type"] == "chain");
        e = Exchange::ExportJson({l.a});
        CHECK(e["root"]["children"].size() == 1 && !e.contains("chains"));
        e = Exchange::ExportJson({l.raids, &l.t.Chains()}); // Export all: the library and every chain
        CHECK(e["root"]["children"].size() == 1 && e["chains"]["children"].size() == 2);
        CHECK(e.dump().find("\"hotkey\"") != std::string::npos); // the library's hotkey (kept only if ticked)

        // The Export window's ticks cover chains too.
        Exchange::Pick pick;
        Exchange::SetPicked(pick, *l.a, true); // ticks its chain and folder too
        size_t folders = 0, macros = 0;
        Exchange::CountPicked(pick, l.t, folders, macros);
        CHECK(folders == 2 && macros == 1);
        e = Exchange::ExportPickedJson(l.t, pick);
        CHECK(e["root"]["children"].empty() && e["chains"]["children"].size() == 1);
        CHECK(e["chains"]["children"][0]["children"][0]["children"].size() == 1); // only A
        Exchange::PickAll(pick, l.t, true);
        CHECK(Exchange::IsPicked(pick, *l.solo) && Exchange::IsPicked(pick, *l.b));

        // Import: chains go to the top of the Chains tree, whatever the target.
        Exchange::Package p = Exchange::FromJsonText(Exchange::ExportJson({l.raids, &l.t.Chains()}).dump());
        CHECK(p.Ok() && p.Items.Chains().Children.size() == 2 && p.Items.Root().Children.size() == 1);
        Tree mine;
        Node* target = mine.AddFolder(nullptr, "Target").Target;
        Node* mineSolo = mine.AddChain(nullptr, "Solo").Target;
        mine.AddMacro(mineSolo, "Mine");
        Exchange::Options o;
        Exchange::Plan plan = Exchange::BuildPlan(mine, *target, p.Items, o);
        CHECK(plan.Items.size() == 1 && plan.ChainItems.size() == 2);
        CHECK(plan.ChainItems[1].Conflict && plan.ChainItems[1].Outcome == Exchange::EOutcome::Renamed); // Merge: kept apart
        const size_t n = Exchange::Apply(mine, *target, plan, o);
        CHECK(n > 0 && target->Children.size() == 1 && target->Children[0]->Name == "Raids");
        const Node* imetas = Child(mine.Chains(), "Metas");
        CHECK(imetas && !imetas->IsChain() && Child(*imetas, "Formups") && Child(*imetas, "Formups")->IsChain());
        CHECK(Child(mine.Chains(), "Solo (2)") && Child(mine.Chains(), "Solo (2)")->IsChain());
        CHECK(Child(*mineSolo, "Mine") && mineSolo->Children.size() == 1);
        // Replace a chain with a chain: its macros are the import's.
        Exchange::Options rep;
        rep.FolderConflict = Exchange::EChoice::Replace;
        Exchange::Package ps = Exchange::FromJsonText(Exchange::ExportJson({l.solo}).dump());
        Node* emptySolo = mine.AddChain(nullptr, "Empty").Target;
        (void)emptySolo;
        Exchange::Plan rp = Exchange::BuildPlan(mine, mine.Root(), ps.Items, rep);
        CHECK(rp.ChainItems.size() == 1 && rp.ChainItems[0].Outcome == Exchange::EOutcome::Replaced);
        Exchange::Apply(mine, mine.Root(), rp, rep);
        CHECK(mineSolo->Children.empty() && Child(mine.Chains(), "Solo") == mineSolo); // same chain, the import's (empty) list
        // A chain clashing with a folder of chains is never merged into it.
        Exchange::Package pf = Exchange::FromJsonText(R"({"format":1,"kind":"export","root":{"children":[]},
            "chains":{"children":[{"type":"chain","id":"0000000000000001","name":"Metas","children":[]}]}})");
        Exchange::Plan fp = Exchange::BuildPlan(mine, mine.Root(), pf.Items, rep);
        CHECK(fp.ChainItems.size() == 1 && fp.ChainItems[0].Outcome == Exchange::EOutcome::Renamed);
        // Keep hotkeys never puts one on a chain's macro (the parser already took it off).
        Exchange::Package ph = Exchange::FromJsonText(R"({"format":1,"kind":"export","root":{"children":[]},
            "chains":{"children":[{"type":"chain","id":"0000000000000001","name":"K","children":[
              {"type":"macro","id":"0000000000000002","name":"Keyed","hotkey":"Ctrl+F3","lines":[]}]}]}})");
        Exchange::Options keep;
        keep.KeepHotkeys = true;
        Exchange::Apply(mine, mine.Root(), Exchange::BuildPlan(mine, mine.Root(), ph.Items, keep), keep);
        const Node* k = Child(mine.Chains(), "K");
        CHECK(k && k->Children.size() == 1 && k->Children[0]->Hotkey.Empty());

        // A whole library: their chains go into one folder of the same name at the top of Chains.
        Exchange::Package lib = Exchange::FromJsonText(l.t.ToJson().dump());
        CHECK(Exchange::WrapInFolder(lib, "From Alex"));
        CHECK(lib.Items.Root().Children.size() == 1 && lib.Items.Chains().Children.size() == 1);
        CHECK(lib.Items.Chains().Children[0]->Name == "From Alex" && !lib.Items.Chains().Children[0]->IsChain());
        // Chains only: the wrapped folder is the Chains one.
        Exchange::Package only = Exchange::FromJsonText(Exchange::ExportJson({l.formup}).dump());
        const Node* w = Exchange::WrapInFolder(only, "X");
        CHECK(w && InChains(*w) && only.Items.Root().Children.empty());
        // Raw text makes no chains.
        Exchange::Package raw = Exchange::FromRawText("T", "/s hi");
        CHECK(raw.Ok() && raw.Items.Chains().Children.empty());
    }

    void TestSearch()
    {
        Lib l;
        l.a->Lines.push_back({EChannel::Say, "Formup at the waypoint", "", false});
        Search::Result r;
        Search::Run(l.t.Root(), &l.t.Chains(), "waypoint", Search::Where{}, r);
        CHECK(r.Active && r.Matches.count(l.a->Id) && r.Visible.count(l.a->Id));
        CHECK(r.Visible.count(kChainsNodeId) && r.Open.count(kChainsNodeId) && r.Open.count(l.formup->Id));
        CHECK(!r.Visible.count(l.raids->Id) && r.MacroMatches == 1);
        Search::Run(l.t.Root(), &l.t.Chains(), "ready", Search::Where{}, r);
        CHECK(r.Visible.count(l.ready->Id) && !r.Visible.count(kChainsNodeId));
        // A chain matches by its name, and shows what's in it.
        Search::Run(l.t.Root(), &l.t.Chains(), "formups", Search::Where{}, r);
        CHECK(r.Matches.count(l.formup->Id) && r.Visible.count(l.b->Id) && r.Visible.count(kChainsNodeId));
        // The quick menu's search (one tree) doesn't see chains.
        Search::Run(l.t.Root(), "waypoint", r);
        CHECK(!r.Visible.count(l.a->Id));

        // A one-tree search that doesn't prune keeps the chains' entries in the shared fold cache
        // (the library's search, over both trees, prunes).
        Search::FoldCache cache;
        Search::Run(l.t.Root(), &l.t.Chains(), "waypoint", Search::Where{}, r, &cache);
        const size_t both = cache.Size();
        CHECK(both > 0);
        Search::Run(l.t.Root(), nullptr, "ready", Search::Where{}, r, &cache, false);
        CHECK(cache.Size() == both);
        Search::Run(l.t.Root(), nullptr, "ready", Search::Where{}, r, &cache, true);
        CHECK(cache.Size() < both); // pruned: the chains weren't looked at
    }

    // What counts macros for the settings (Advanced options, Check my setup) counts a chain's too.
    void TestCounts()
    {
        Lib l;
        CHECK(Advanced::Count(l.t).Linked == 0);
        l.a->LinkFile = "a.txt";
        CHECK(Advanced::Count(l.t).Linked == 1);
        const size_t before = SetupCheck::CountBroadcastMacros(l.t);
        l.b->Lines.push_back({EChannel::Squad, "Stack", "", true});
        CHECK(SetupCheck::CountBroadcastMacros(l.t) == before + 1);
    }
}

void RunChainTests()
{
    TestPlaces();
    TestMoves();
    TestCopies();
    TestNoRandomLine();
    TestChainNote();
    TestMakeChainFromFolder();
    TestFavourite();
    TestSortAndFilters();
    TestTrash();
    TestSaved();
    TestSample();
    TestFormat();
    TestParserRules();
    TestCopier();
    TestExchange();
    TestSearch();
    TestCounts();
}
