// SPDX-License-Identifier: LGPL-3.0-only
// Tests for QuickLists (favourites and recently sent in the quick menu) and the favourite mark.

#include <cstdio>
#include <fstream>
#include <iterator>
#include <memory>
#include <string>
#include <vector>

#include <nlohmann/json.hpp>

#include "Exchange.h"
#include "MacroTree.h"
#include "QuickLists.h"
#include "TestCheck.h"

using namespace MacroTree;
using namespace QuickLists;

namespace
{
    struct Lib
    {
        Tree  t;
        Node* raid = nullptr;
        Node* a = nullptr; // top level
        Node* b = nullptr; // in Raid
        Node* c = nullptr; // in Raid
        Node* d = nullptr; // top level
        Lib()
        {
            a    = t.AddMacro(nullptr, "A").Target;
            raid = t.AddFolder(nullptr, "Raid").Target;
            b    = t.AddMacro(raid, "B").Target;
            c    = t.AddMacro(raid, "C").Target;
            d    = t.AddMacro(nullptr, "D").Target;
        }
    };
}

static std::string IdText(uint64_t aId)
{
    char buf[17];
    std::snprintf(buf, sizeof(buf), "%016llx", static_cast<unsigned long long>(aId));
    return buf;
}

static void TestRecent()
{
    Recent r;
    r.Sent(1);
    r.Sent(2);
    r.Sent(1); // moves to the front, once
    CHECK(r.Ids().size() == 2 && r.Ids()[0] == 1 && r.Ids()[1] == 2);
    r.Sent(0); // never an id
    CHECK(r.Ids().size() == 2);
    for (uint64_t i = 10; i < 30; i++) r.Sent(i);
    CHECK(r.Ids().size() == static_cast<size_t>(kMaxRecent) && r.Ids()[0] == 29);

    Recent back;
    back.FromJson(r.ToJson());
    CHECK(back.Ids() == r.Ids());
    CHECK(r.ToJson()[0] == "000000000000001d");

    // Anything that isn't a 16-digit hex id is skipped; duplicates and extras too.
    nlohmann::json j = nlohmann::json::array({"000000000000000a", 5, "zz", "", "0000000000000000", "000000000000000A",
                                              "00000000000000001", "00000000000000ff"});
    back.FromJson(j);
    CHECK(back.Ids().size() == 2 && back.Ids()[0] == 10 && back.Ids()[1] == 255);
    back.FromJson(nlohmann::json::object());
    CHECK(back.Ids().empty());
    nlohmann::json many = nlohmann::json::array();
    for (int i = 1; i <= 50; i++)
    {
        char buf[17];
        std::snprintf(buf, sizeof(buf), "%016x", i);
        many.push_back(buf);
    }
    back.FromJson(many);
    CHECK(back.Ids().size() == static_cast<size_t>(kMaxRecent));
}

static void TestCount()
{
    CHECK(CountFromJson(nlohmann::json()) == kDefaultRecent);
    CHECK(CountFromJson(nlohmann::json(0)) == 0);
    CHECK(CountFromJson(nlohmann::json(10)) == 10);
    CHECK(CountFromJson(nlohmann::json(11)) == kDefaultRecent);
    CHECK(CountFromJson(nlohmann::json(-1)) == kDefaultRecent);
    CHECK(CountFromJson(nlohmann::json(3.0)) == kDefaultRecent);
    CHECK(CountFromJson(nlohmann::json("3")) == kDefaultRecent);
    CHECK(CountFromJson(nlohmann::json::parse("18446744073709551615")) == kDefaultRecent);
    CHECK(CountFromJson(nlohmann::json::parse("7")) == 7);
}

static void TestBuild()
{
    Lib l;
    l.c->Favourite = true;
    l.a->Favourite = true;
    Recent r;
    r.Sent(l.d->Id);
    r.Sent(l.c->Id); // a favourite: not repeated under Recently sent
    r.Sent(l.b->Id);
    r.Sent(l.raid->Id); // a folder id never shows
    r.Sent(12345);      // gone

    Lists ls = Build(l.t, r, 5, nullptr);
    CHECK(ls.Favourites.size() == 2 && ls.Favourites[0].Item == l.a && ls.Favourites[1].Item == l.c); // tree order
    CHECK(ls.Favourites[0].Active && ls.Favourites[1].Active);
    CHECK(ls.Recent.size() == 2 && ls.Recent[0] == l.b && ls.Recent[1] == l.d);                        // newest first

    ls = Build(l.t, r, 1, nullptr);
    CHECK(ls.Recent.size() == 1 && ls.Recent[0] == l.b);
    ls = Build(l.t, r, 0, nullptr);
    CHECK(ls.Recent.empty() && ls.Favourites.size() == 2);

    // Favourites show wherever you are (only marked inactive); recently sent follows the filter.
    ls = Build(l.t, r, 5, [&](const Node& n) { return &n != l.a && &n != l.b; });
    CHECK(ls.Favourites.size() == 2 && ls.Favourites[0].Item == l.a && !ls.Favourites[0].Active);
    CHECK(ls.Favourites[1].Item == l.c && ls.Favourites[1].Active);
    CHECK(ls.Recent.size() == 1 && ls.Recent[0] == l.d);

    // A macro in the trash bin is gone from both.
    CHECK(l.t.MoveToTrash(*l.a, "2026-11-23 23:00").Ok);
    CHECK(l.t.MoveToTrash(*l.d, "2026-11-23 23:00").Ok);
    ls = Build(l.t, r, 5, nullptr);
    CHECK(ls.Favourites.size() == 1 && ls.Favourites[0].Item == l.c);
    CHECK(ls.Recent.size() == 1 && ls.Recent[0] == l.b);
}

static void TestFavouriteFolders()
{
    Lib l;
    l.raid->Favourite = true;
    l.c->Favourite = true; // a favourite inside a favourite folder: listed too, after it
    CHECK(CountFavourites(l.t) == 2);
    Lists ls = Build(l.t, Recent(), 5, nullptr);
    CHECK(ls.Favourites.size() == 2 && ls.Favourites[0].Item == l.raid && ls.Favourites[1].Item == l.c);
    CHECK(ls.Favourites[0].Active);
    // A folder is active when a macro inside it is; otherwise it's still listed, dimmed.
    ls = Build(l.t, Recent(), 5, [&](const Node& n) { return &n == l.c; });
    CHECK(ls.Favourites[0].Active);
    ls = Build(l.t, Recent(), 5, [&](const Node&) { return false; });
    CHECK(ls.Favourites.size() == 2 && !ls.Favourites[0].Active && !ls.Favourites[1].Active);
    CHECK(HasActive(*l.raid, nullptr) && !HasActive(*l.raid, [](const Node&) { return false; }));
    // Macros inside a favourite folder still show under Recently sent (only marked ones don't).
    Recent r;
    r.Sent(l.b->Id);
    CHECK(Build(l.t, r, 5, nullptr).Recent.size() == 1);
    // An empty favourite folder is listed too.
    Node* empty = l.t.AddFolder(nullptr, "Empty").Target;
    empty->Favourite = true;
    CHECK(Build(l.t, Recent(), 5, nullptr).Favourites.size() == 3);
    CHECK(!Build(l.t, Recent(), 5, nullptr).Favourites[2].Active);
}

static void TestFavouriteLimit()
{
    Tree t;
    std::vector<Node*> m;
    for (int i = 0; i < kMaxFavourites + 3; i++) m.push_back(t.AddMacro(nullptr, "M" + std::to_string(i)).Target);
    for (int i = 0; i < kMaxFavourites - 1; i++) m[static_cast<size_t>(i)]->Favourite = true;
    CHECK(CanAddFavourite(t));
    m[static_cast<size_t>(kMaxFavourites - 1)]->Favourite = true;
    CHECK(!CanAddFavourite(t) && CountFavourites(t) == static_cast<size_t>(kMaxFavourites));
    // A file with more marked (hand-edited): all are kept, the first ones in tree order show.
    for (Node* n : m) n->Favourite = true;
    CHECK(CountFavourites(t) == m.size());
    const Lists ls = Build(t, Recent(), 5, nullptr);
    CHECK(ls.Favourites.size() == static_cast<size_t>(kMaxFavourites) && ls.Favourites[0].Item == m[0]);
    // Trashed favourites don't count.
    CHECK(t.MoveToTrash(*m[0], "2026-11-24 01:00").Ok);
    CHECK(CountFavourites(t) == m.size() - 1);
}

static void TestFavouriteJson()
{
    Lib l;
    l.b->Favourite = true;
    const nlohmann::json j = l.t.ToJson();
    Tree back;
    CHECK(back.FromJson(nlohmann::json::parse(j.dump())));
    const Node* b = back.Find(l.b->Id);
    const Node* c = back.Find(l.c->Id);
    CHECK(b && b->Favourite && c && !c->Favourite);
    CHECK(j.dump().find("\"favourite\"") != std::string::npos);

    // Folders keep the mark too.
    l.raid->Favourite = true;
    Tree withFolder;
    CHECK(withFolder.FromJson(nlohmann::json::parse(l.t.ToJson().dump())));
    CHECK(withFolder.Find(l.raid->Id)->Favourite);
    l.raid->Favourite = false;

    // Not true/false: dropped, with a warning.
    nlohmann::json bad = j;
    for (auto& top : bad["root"]["children"])
        if (top["name"] == "A") top["favourite"] = "yes";
    std::vector<std::string> warnings;
    Tree t2;
    CHECK(t2.FromJson(bad, &warnings));
    CHECK(!t2.Find(l.a->Id)->Favourite && !warnings.empty());

    // Exports leave the mark out, at every level: favourites are your own.
    l.raid->Favourite = true;
    const nlohmann::json ex = Exchange::ExportJson({l.raid});
    CHECK(ex.dump().find("favourite") == std::string::npos);
}

static std::vector<const Node*> Items(const Lists& aLs)
{
    std::vector<const Node*> out;
    for (const Favourite& f : aLs.Favourites) out.push_back(f.Item);
    return out;
}

static void TestPinOrder()
{
    Lib l;
    l.a->Favourite = l.b->Favourite = l.c->Favourite = l.d->Favourite = true;
    // Nothing pinned: tree order (A, Raid's B and C, D).
    Lists ls = Build(l.t, Recent(), 5, nullptr);
    CHECK(Items(ls) == std::vector<const Node*>({l.a, l.b, l.c, l.d}));
    CHECK(!ls.Favourites[0].Pinned);

    // Pinned ones come first, in the order they were pinned; the rest keep tree order.
    CHECK(l.t.Pin(l.d->Id) && l.t.Pin(l.b->Id));
    ls = Build(l.t, Recent(), 5, nullptr);
    CHECK(Items(ls) == std::vector<const Node*>({l.d, l.b, l.a, l.c}));
    CHECK(ls.Favourites[0].Pinned && ls.Favourites[1].Pinned && !ls.Favourites[2].Pinned);

    // Move up / down, one place; nothing at either end.
    CHECK(l.t.MovePinned(l.b->Id, -1));
    CHECK(l.t.Pinned() == std::vector<uint64_t>({l.b->Id, l.d->Id}));
    CHECK(!l.t.MovePinned(l.b->Id, -1) && !l.t.MovePinned(l.d->Id, 1) && !l.t.MovePinned(l.a->Id, 1));
    CHECK(!l.t.MovePinned(l.b->Id, 2) && !l.t.MovePinned(l.b->Id, 0));

    // A drag drops it where the other one is: down puts it after, up puts it before.
    CHECK(l.t.Pin(l.a->Id) && l.t.Pin(l.c->Id));
    CHECK(l.t.Pinned() == std::vector<uint64_t>({l.b->Id, l.d->Id, l.a->Id, l.c->Id}));
    CHECK(l.t.MovePinnedTo(l.b->Id, l.a->Id)); // down
    CHECK(l.t.Pinned() == std::vector<uint64_t>({l.d->Id, l.a->Id, l.b->Id, l.c->Id}));
    CHECK(l.t.MovePinnedTo(l.c->Id, l.d->Id)); // up
    CHECK(l.t.Pinned() == std::vector<uint64_t>({l.c->Id, l.d->Id, l.a->Id, l.b->Id}));
    CHECK(!l.t.MovePinnedTo(l.c->Id, l.c->Id) && !l.t.MovePinnedTo(l.c->Id, 999) && !l.t.MovePinnedTo(999, l.c->Id));

    // Unpinning leaves the others in order; a repeat or an id of 0 is refused.
    CHECK(l.t.Unpin(l.d->Id) && !l.t.Unpin(l.d->Id) && !l.t.Pin(0) && !l.t.Pin(l.c->Id));
    CHECK(l.t.Pinned() == std::vector<uint64_t>({l.c->Id, l.a->Id, l.b->Id}));
    CHECK(l.t.IsPinned(l.a->Id) && !l.t.IsPinned(l.d->Id) && !l.t.IsPinned(0));
}

static void TestPinNeedsFavourite()
{
    Lib l;
    l.a->Favourite = l.b->Favourite = true;
    l.t.Pin(l.a->Id);
    l.t.Pin(l.b->Id);
    l.t.Pin(l.d->Id); // d isn't a favourite (a hand-edited file): not listed
    l.t.Pin(777);     // gone
    Lists ls = Build(l.t, Recent(), 5, nullptr);
    CHECK(Items(ls) == std::vector<const Node*>({l.a, l.b}));
    // Unticking Favourite hides it from the list (the UI unpins it too).
    l.a->Favourite = false;
    ls = Build(l.t, Recent(), 5, nullptr);
    CHECK(Items(ls) == std::vector<const Node*>({l.b}));
    // Pruning drops what isn't a favourite or isn't there; keeps the order of the rest.
    CHECK(l.t.PrunePinned());
    CHECK(l.t.Pinned() == std::vector<uint64_t>({l.b->Id}));
    CHECK(!l.t.PrunePinned());
    // Pinned items stay faded, not hidden, where they aren't active.
    ls = Build(l.t, Recent(), 5, [&](const Node&) { return false; });
    CHECK(ls.Favourites.size() == 1 && !ls.Favourites[0].Active && ls.Favourites[0].Pinned);
    // A pinned favourite folder and an item inside it are both listed.
    l.raid->Favourite = true;
    l.t.Pin(l.raid->Id);
    ls = Build(l.t, Recent(), 5, nullptr);
    CHECK(Items(ls) == std::vector<const Node*>({l.b, l.raid}));
}

static void TestPinLimit()
{
    Tree t;
    std::vector<Node*> m;
    for (int i = 0; i < kMaxFavourites + 2; i++) m.push_back(t.AddMacro(nullptr, "M" + std::to_string(i)).Target);
    for (int i = 0; i < kMaxFavourites; i++) { m[static_cast<size_t>(i)]->Favourite = true; CHECK(t.Pin(m[static_cast<size_t>(i)]->Id)); }
    CHECK(!t.Pin(m[kMaxFavourites]->Id) && t.Pinned().size() == static_cast<size_t>(kMaxFavourites));
    // Full: a favourite can still be pinned (it has its place), one that isn't can't be.
    CHECK(CanPin(t, *m[0]) && !CanPin(t, *m[kMaxFavourites]));
    CHECK(t.Unpin(m[0]->Id));
    m[0]->Favourite = false;
    CHECK(CanPin(t, *m[kMaxFavourites])); // one place free again
    // Pinned ones win over unpinned ones when a hand-edited file has too many favourites.
    for (Node* n : m) n->Favourite = true;
    CHECK(t.Pin(m[0]->Id) == true);
    CHECK(!t.Pin(m[kMaxFavourites]->Id));
    t.Unpin(m[1]->Id);
    t.Pin(m[kMaxFavourites + 1]->Id); // the last in tree order, pinned
    const Lists ls = Build(t, Recent(), 5, nullptr);
    CHECK(ls.Favourites.size() == static_cast<size_t>(kMaxFavourites));
    bool shown = false;
    for (const Favourite& f : ls.Favourites) shown = shown || f.Item == m[kMaxFavourites + 1];
    CHECK(shown);
}

static void TestPinJson()
{
    Lib l;
    l.a->Favourite = l.b->Favourite = l.d->Favourite = true;
    l.t.Pin(l.d->Id);
    l.t.Pin(l.a->Id);
    l.t.Pin(l.c->Id); // not a favourite: left out of the file
    const nlohmann::json j = l.t.ToJson();
    CHECK(j.contains("pinned") && j["pinned"].size() == 2);
    CHECK(j["pinned"][0] == IdText(l.d->Id) && j["pinned"][1] == IdText(l.a->Id));

    Tree back;
    CHECK(back.FromJson(nlohmann::json::parse(j.dump())));
    CHECK(back.Pinned() == std::vector<uint64_t>({l.d->Id, l.a->Id}));
    // Saved and read again, the copy used for saving included.
    TreeCopier copier;
    copier.Start(l.t);
    while (!copier.Step(100)) {}
    const std::shared_ptr<Tree> copy = copier.Take();
    CHECK(copy && copy->Pinned() == l.t.Pinned());

    // Nothing pinned: no "pinned" in the file. Exports never have it.
    Lib none;
    CHECK(!none.t.ToJson().contains("pinned"));
    CHECK(!l.t.ToJson("export").contains("pinned"));
    CHECK(Exchange::ExportJson({l.d}).dump().find("pinned") == std::string::npos);

    // Untrusted: anything but 16-digit-or-shorter hex ids is skipped, repeats too, and only
    // kMaxPinned are kept. An older file has no "pinned": nothing is pinned.
    nlohmann::json bad = j;
    bad["pinned"] = nlohmann::json::array({5, "zz", "", "0000000000000000", IdText(l.a->Id), IdText(l.a->Id), nullptr});
    Tree t2;
    CHECK(t2.FromJson(bad));
    CHECK(t2.Pinned() == std::vector<uint64_t>({l.a->Id}));
    bad["pinned"] = "notalist";
    CHECK(t2.FromJson(bad) && t2.Pinned().empty());
    nlohmann::json many = nlohmann::json::array();
    for (int i = 1; i <= 50; i++) many.push_back(IdText(static_cast<uint64_t>(i)));
    bad["pinned"] = many;
    CHECK(t2.FromJson(bad) && t2.Pinned().size() == kMaxPinned);
    bad.erase("pinned");
    CHECK(t2.FromJson(bad) && t2.Pinned().empty());
    // It isn't kept as an unknown field (a copy of it would never follow the list).
    CHECK(t2.FromJson(j) && t2.ToJson()["pinned"].size() == 2);
}

static void TestPinTrashAndDuplicate()
{
    Lib l;
    l.raid->Favourite = l.b->Favourite = l.a->Favourite = true;
    l.t.Pin(l.raid->Id);
    l.t.Pin(l.b->Id);
    l.t.Pin(l.a->Id);
    // A deleted or trashed item (and what's inside a folder) is unpinned, so restoring it later
    // doesn't bring an old place back.
    CHECK(l.t.MoveToTrash(*l.raid, "2026-12-15 10:00").Ok);
    CHECK(l.t.Pinned() == std::vector<uint64_t>({l.a->Id}));
    CHECK(l.t.Delete(*l.a).Ok && l.t.Pinned().empty());
    // A copy is never a favourite, so never pinned.
    Lib l2;
    l2.a->Favourite = true;
    l2.t.Pin(l2.a->Id);
    const Result r = l2.t.Duplicate(*l2.a);
    CHECK(r.Ok && r.Target && !r.Target->Favourite && !l2.t.IsPinned(r.Target->Id));
}

// Chains, schedule chains and scheduled macros as favourites, next to the library's macros and folders
// (docs/design.md, "Favourite chains and scheduled macros").
namespace
{
    struct Events
    {
        Tree  t;
        Node* macro     = t.AddMacro(nullptr, "Macro").Target;
        Node* chains    = t.AddFolder(&t.Chains(), "Metas").Target;
        Node* chain     = t.AddChain(chains, "Chain").Target;
        Node* step1     = t.AddMacro(chain, "Step 1").Target;
        Node* step2     = t.AddMacro(chain, "Step 2").Target;
        Node* series    = t.AddSeries(nullptr, "Series").Target;
        Node* stage     = t.AddMacro(series, "Stage").Target;
        Node* folder    = t.AddFolder(&t.Scheduled(), "Folder").Target;
        Node* scheduled = t.AddMacro(folder, "Scheduled").Target;
    };
}

static void TestEventItems()
{
    Events e;
    for (Node* n : {e.macro, e.chain, e.series, e.scheduled}) { CHECK(CanBeFavourite(*n)); n->Favourite = true; }
    for (const Node* n : {e.chains, e.step1, e.stage, e.folder}) CHECK(!CanBeFavourite(*n));
    for (const Node* n : {&e.t.Root(), &e.t.Chains(), &e.t.Scheduled(), &e.t.ScheduleChains()}) CHECK(!CanBeFavourite(*n));
    CHECK(CountFavourites(e.t) == 4);

    // Not pinned: the library, Chains, Schedule Chains, Scheduled. Pinned: in the order you chose.
    Lists ls = Build(e.t, Recent(), 5, nullptr);
    CHECK(Items(ls) == std::vector<const Node*>({e.macro, e.chain, e.series, e.scheduled}));
    CHECK(e.t.Pin(e.scheduled->Id) && e.t.Pin(e.chain->Id));
    ls = Build(e.t, Recent(), 5, nullptr);
    CHECK(Items(ls) == std::vector<const Node*>({e.scheduled, e.chain, e.macro, e.series}));
    CHECK(ls.Favourites[0].Pinned && ls.Favourites[1].Pinned && !ls.Favourites[2].Pinned);

    // A chain is active while any of its steps is. An empty one is still listed.
    ls = Build(e.t, Recent(), 5, [&](const Node& n) { return &n == e.step2; });
    CHECK(ls.Favourites[1].Item == e.chain && ls.Favourites[1].Active && !ls.Favourites[0].Active && !ls.Favourites[3].Active);
    Node* empty = e.t.AddChain(nullptr, "Empty").Target;
    empty->Favourite = true;
    ls = Build(e.t, Recent(), 5, nullptr);
    CHECK(ls.Favourites.size() == 5 && ls.Favourites[3].Item == empty && !ls.Favourites[3].Active);

    // A mark that got onto a step, a stage or a folder there is never listed or counted.
    e.step1->Favourite = e.stage->Favourite = e.folder->Favourite = e.chains->Favourite = true;
    CHECK(CountFavourites(e.t) == 5 && Build(e.t, Recent(), 5, nullptr).Favourites.size() == 5);
    Tree back;
    CHECK(back.FromJson(e.t.ToJson()) && CountFavourites(back) == 5 && !back.Find(e.step1->Id)->Favourite);
    CHECK(back.Pinned() == e.t.Pinned());

    // The 10 places are shared by all four.
    for (int i = 0; i < kMaxFavourites - 5; i++) e.t.AddMacro(nullptr, "M" + std::to_string(i)).Target->Favourite = true;
    Node* eleventh = e.t.AddChain(nullptr, "Eleventh").Target;
    CHECK(!CanAddFavourite(e.t) && !CanPin(e.t, *eleventh) && CanPin(e.t, *e.series));
    // Gone with the chain: its pin.
    CHECK(e.t.Delete(*e.chain).Ok && e.t.Pinned() == std::vector<uint64_t>({e.scheduled->Id}) && CanAddFavourite(e.t));
}

static void TestRecentLibraryOnly()
{
    // Ids from before 2027 can be a step's, a stage's or a scheduled macro's: skipped, and the list is still filled.
    Events e;
    Node* two   = e.t.AddMacro(nullptr, "Two").Target;
    Node* three = e.t.AddMacro(nullptr, "Three").Target;
    Recent r;
    for (const Node* n : {three, two, e.step1, e.stage, e.macro, e.scheduled, e.chain}) r.Sent(n->Id);
    CHECK(Build(e.t, r, 3, nullptr).Recent == std::vector<const Node*>({e.macro, two, three}));
    // Moved out of the library since: no longer listed.
    CHECK(e.t.Move(*two, e.t.Scheduled(), EDrop::Into).Ok && e.t.Move(*three, *e.chain, EDrop::Into).Ok);
    CHECK(Build(e.t, r, 3, nullptr).Recent == std::vector<const Node*>({e.macro}));
}

static void TestEventItemsExported()
{
    Events e;
    for (Node* n : {e.chain, e.series, e.scheduled})
    {
        n->Favourite = true;
        e.t.Pin(n->Id);
        for (const Exchange::Package& p : {Exchange::FromJsonText(Exchange::ExportJson({n}).dump()), Exchange::FromShareCode(Exchange::ShareCodeText(*n))})
        {
            CHECK(p.Ok());
            Tree mine;
            Exchange::Options o;
            Exchange::Apply(mine, mine.Root(), Exchange::BuildPlan(mine, mine.Root(), p.Items, o), o);
            CHECK(CountFavourites(mine) == 0 && mine.Pinned().empty() && (mine.HasChains() || mine.HasScheduled() || mine.HasScheduleChains()));
        }
        CHECK(Exchange::ExportJson({n}).dump().find("favourite") == std::string::npos);
    }
    // A file made by hand can't bring one in either.
    const Exchange::Package p = Exchange::FromJsonText(R"({"format":2,"kind":"export","pinned":["0000000000000001"],"root":{"children":[]},
        "chains":{"children":[{"type":"chain","id":"0000000000000001","name":"R","favourite":true,"children":[]}]}})");
    Tree mine;
    Exchange::Options o;
    Exchange::Apply(mine, mine.Root(), Exchange::BuildPlan(mine, mine.Root(), p.Items, o), o);
    CHECK(mine.Chains().Children.size() == 1 && CountFavourites(mine) == 0 && mine.Pinned().empty());
}

static void TestEventItemsSample()
{
    std::ifstream f("tests/samples/schema/good/favourites.json", std::ios::binary);
    const nlohmann::json j = nlohmann::json::parse(std::string(std::istreambuf_iterator<char>(f), {}), nullptr, false);
    Tree t;
    std::vector<std::string> w;
    CHECK(!j.is_discarded() && t.FromJson(j, &w) && w.empty());
    CHECK(Items(Build(t, Recent(), 5, nullptr)) ==
          std::vector<const Node*>({t.Find(0xd2), t.Find(0xa1), t.Find(0xc2), t.Find(0xb2), t.Find(0xa2)}));
    CHECK(t.ToJson()["pinned"] == j["pinned"] && t.Format() == 4);
}

void RunQuickListsTests()
{
    TestEventItems();
    TestRecentLibraryOnly();
    TestEventItemsExported();
    TestEventItemsSample();
    TestPinOrder();
    TestPinNeedsFavourite();
    TestPinLimit();
    TestPinJson();
    TestPinTrashAndDuplicate();
    TestRecent();
    TestCount();
    TestBuild();
    TestFavouriteFolders();
    TestFavouriteLimit();
    TestFavouriteJson();
}
