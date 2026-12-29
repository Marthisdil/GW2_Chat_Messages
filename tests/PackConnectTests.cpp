// SPDX-License-Identifier: LGPL-3.0-only
// Tests for src/PackConnect.* (folders that came from a pack, but have no mark).

#include <fstream>
#include <initializer_list>
#include <iterator>
#include <memory>
#include <string>
#include <vector>

#include "MacroTree.h"
#include "PackConnect.h"
#include "PackLibrary.h"
#include "PackMark.h"
#include "TestCheck.h"

namespace
{
    using MacroTree::ESection;
    using MacroTree::Node;
    using MacroTree::Tree;
    using PackLibrary::EKind;

    // A pack of the list, by its names: "f Folder", "c Chain", "m Macro", indented by its level.
    PackLibrary::Pack PackOf(const char* aId, ESection aSection, std::initializer_list<const char*> aNames)
    {
        PackLibrary::Pack p;
        p.Id = p.Name = aId;
        p.Version = 1;
        for (const char* n : aNames)
        {
            uint8_t level = 0;
            for (; *n == ' '; n++) level++;
            p.Names.push_back({n + 2, *n == 'f' ? EKind::Folder : *n == 'c' ? EKind::Chain : EKind::Macro, level, aSection});
        }
        return p;
    }

    // Puts a pack's names from aSection into the library, below aParent. Its top folder, or null.
    Node* Put(Tree& aTree, const PackLibrary::Pack& aPack, Node* aParent, ESection aSection = ESection::Chains)
    {
        std::vector<Node*> at{aParent};
        for (const PackLibrary::Name& n : aPack.Names)
        {
            if (n.Section != aSection) continue;
            at.resize(n.Level + 1u);
            Node* made = n.Kind == EKind::Folder ? aTree.AddFolder(at.back(), n.Text).Target
                       : n.Kind == EKind::Chain  ? aTree.AddChain(at.back(), n.Text).Target
                                                 : aTree.AddMacro(at.back(), n.Text).Target;
            at.push_back(made);
        }
        return at.size() > 1 ? at[1] : nullptr;
    }

    const PackLibrary::Pack& Eod()
    {
        static const PackLibrary::Pack s_Pack = PackOf("eod", ESection::Chains, {"f End of Dragons", " c Gang War", "  m Formup", "  m Outposts",
                                                       " c Soo-Won", "  m Formup", "  m Tails"});
        return s_Pack;
    }
    const PackLibrary::Pack& EodDe()
    {
        static const PackLibrary::Pack s_Pack = PackOf("eod-de", ESection::Chains, {"f End of Dragons (DE)", " c Bandenkrieg", "  m Formup",
                                                       "  m Aussenposten", " c Soo-Won", "  m Formup", "  m Schwaenze"});
        return s_Pack;
    }

    bool Rename(Tree& aTree, Node* aNode, const char* aName) { return aNode && aTree.Rename(*aNode, aName).Ok; }

    std::string Found(const Tree& aTree, std::initializer_list<PackLibrary::Pack> aPacks)
    {
        PackLibrary::List list;
        list.Packs = aPacks;
        PackConnect::NameIndex index;
        index.Build(list);
        std::string out;
        for (const PackConnect::Fit& f : PackConnect::Find(aTree, list, index))
        {
            const Node* n = aTree.Find(f.Folder);
            out += (out.empty() ? "" : ", ") + (n ? n->Name : std::string("?")) + "=" + f.Pack;
        }
        return out;
    }
}

static void TestFindByNames()
{
    Tree tree;
    Node* mine = Put(tree, Eod(), &tree.Chains());
    CHECK(mine);
    if (!mine) return;
    CHECK(Found(tree, {Eod(), EodDe()}) == "End of Dragons=eod");
    CHECK(Found(tree, {}).empty());
    CHECK(Rename(tree, mine, "My metas")); // the folder's own name doesn't matter
    CHECK(Found(tree, {EodDe(), Eod()}) == "My metas=eod");

    // Exactly half of the macros is enough, less isn't. Upper and lower case don't matter.
    Node* war = mine->Children[0].get();
    CHECK(Rename(tree, war, "gang war"));
    CHECK(Found(tree, {Eod()}) == "My metas=eod");
    CHECK(tree.Delete(*mine->Children[1]).Ok);
    CHECK(Found(tree, {Eod()}) == "My metas=eod");
    CHECK(tree.Delete(*war->Children[0]).Ok);
    CHECK(Found(tree, {Eod()}).empty());
}

static void TestFindNested()
{
    // A folder around the pack's folder isn't offered, the inner one is; with two copies both are.
    Tree tree;
    Node* around = tree.AddFolder(&tree.Chains(), "Metas").Target;
    Node* inner = Put(tree, Eod(), tree.AddFolder(around, "Cantha").Target);
    CHECK(Found(tree, {Eod()}) == "End of Dragons=eod");
    Node* second = Put(tree, Eod(), around);
    CHECK(second && Rename(tree, second, "Copy"));
    CHECK(Found(tree, {Eod()}) == "End of Dragons=eod, Copy=eod");

    // Each copy lost another macro, so the folder around them has more of the pack than either.
    if (!inner || !second) return;
    CHECK(tree.Delete(*inner->Children[0]->Children[0]).Ok);
    CHECK(tree.Delete(*second->Children[1]->Children[1]).Ok);
    CHECK(Found(tree, {Eod()}) == "End of Dragons=eod, Copy=eod");

    // Never a marked folder or what's inside it. What's marked doesn't count for a folder around it either.
    inner->Pack = std::make_shared<const PackMark::Mark>(PackMark::Mark{"other", 1, "Other", "Someone"});
    CHECK(Found(tree, {Eod()}) == "Copy=eod");
    around->Pack = std::make_shared<const PackMark::Mark>(PackMark::Mark{"other", 1, "Other", "Someone"});
    CHECK(Found(tree, {Eod()}).empty());

    // A folder of the pack that holds most or all of its macros isn't taken for the pack's folder.
    const PackLibrary::Pack deep = PackOf("deep", ESection::Chains, {"f Raids", " f Wing 1", "  c Vale Guardian", "   m Green", "   m Blue"});
    const PackLibrary::Pack most = PackOf("most", ESection::Chains, {"f Fractals", " f Tier 4", "  c Nightmare", "   m One", "   m Two", " c Daily", "  m Three"});
    Tree other;
    Put(other, deep, &other.Chains());
    Put(other, most, &other.Chains());
    CHECK(Found(other, {deep, most}) == "Raids=deep, Fractals=most");
}

static void TestFindBest()
{
    // Names that many packs have fit nothing by themselves.
    const PackLibrary::Pack a = PackOf("a", ESection::Chains, {"f A", " c One", "  m Formup", "  m Thanks"});
    Tree tree;
    Node* chain = tree.AddChain(tree.AddFolder(&tree.Chains(), "Mine").Target, "Other").Target;
    tree.AddMacro(chain, "Formup");
    tree.AddMacro(chain, "Thanks");
    CHECK(Found(tree, {a, Eod()}).empty());

    // The German pack's folder fits the German one better, though they share a chain's name and a macro's.
    Tree de;
    Put(de, EodDe(), &de.Chains());
    CHECK(Found(de, {Eod(), EodDe()}) == "End of Dragons (DE)=eod-de");

    // The largest share first, then the most macros, then the first id.
    const PackLibrary::Pack half = PackOf("half", ESection::Chains, {"f H", " c One", "  m Formup", "  m Thanks", "  m Third", "  m Fourth"});
    const PackLibrary::Pack more = PackOf("more", ESection::Chains, {"f M", " c One", "  m Formup", "  m Thanks", " c Two", "  m Last"});
    const PackLibrary::Pack same = PackOf("aa", ESection::Chains, {"f B", " c One", "  m Formup", "  m Thanks"});
    Tree both;
    Put(both, a, &both.Chains());
    CHECK(Found(both, {half, same, a}) == "A=a");
    Tree all;
    Put(all, more, &all.Chains());
    CHECK(Found(all, {a, more}) == "M=more");
}

static void TestFindSections()
{
    // Each part of a pack is looked for in its own section, by that part's macros. A macro right in the
    // pack's folder counts under whatever name the player gave the folder.
    PackLibrary::Pack three = PackOf("three", ESection::Scheduled, {"f Three", " m Reminder", " m Boss"});
    for (const PackLibrary::Name& n : PackOf("", ESection::Library, {"f Three", " m Hello", " f More", "  m Bye", "  m Later", "  m Never"}).Names) three.Names.push_back(n);
    Tree tree;
    Node* scheduled = Put(tree, three, &tree.Scheduled(), ESection::Scheduled);
    CHECK(scheduled && Rename(tree, scheduled, "Boxes"));
    CHECK(Found(tree, {three}) == "Boxes=three");
    Node* library = Put(tree, three, nullptr, ESection::Library);
    CHECK(library && Rename(tree, library, "Greetings"));
    CHECK(Found(tree, {three}) == "Greetings=three, Boxes=three");

    Tree wrong; // the Scheduled part's names, but in the library
    Node* f = tree.AddFolder(nullptr, "x").Target;
    CHECK(f);
    Put(wrong, three, nullptr, ESection::Scheduled);
    CHECK(Found(wrong, {three}).empty());

    Tree chains; // the same names in Schedule Chains: packs have none yet
    Node* s = chains.AddSeries(chains.AddFolder(&chains.ScheduleChains(), "Three").Target, "Three").Target;
    CHECK(s && chains.AddMacro(s, "Reminder").Ok && chains.AddMacro(s, "Boss").Ok);
    CHECK(Found(chains, {three}).empty());
}

static void TestCompare()
{
    const auto build = [](const char* aFormup, const char* aThanks)
    {
        Tree t;
        Node* chain = t.AddChain(t.AddFolder(&t.Chains(), "Pack").Target, "Gang War").Target;
        const char* texts[] = {aFormup, aThanks};
        const char* names[] = {"Formup", "Thanks"};
        for (int i = 0; i < 2; i++)
            if (Node* m = texts[i] ? t.AddMacro(chain, names[i]).Target : nullptr)
            {
                MacroTree::Line line;
                line.Message = texts[i];
                m->Lines = {line};
            }
        return t;
    };
    const Tree mine = build("a", "b"), same = build("a", "b"), one = build("a", "c"), less = build("a", nullptr);
    const auto top = [](const Tree& t) -> const Node& { return *t.Chains().Children[0]; };
    PackConnect::Match m = PackConnect::Compare(top(mine), top(same));
    CHECK(m.Same == 2 && m.Exact);
    m = PackConnect::Compare(top(mine), top(one));
    CHECK(m.Same == 1 && !m.Exact);
    m = PackConnect::Compare(top(mine), top(less)); // the player has one more
    CHECK(m.Same == 1 && !m.Exact);
    m = PackConnect::Compare(top(less), top(mine));
    CHECK(m.Same == 1 && !m.Exact);
}

static void TestLiveList()
{
    std::ifstream in("tests/samples/packs_list_full.json", std::ios::binary);
    const std::string text{std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>()};
    const PackLibrary::List list = PackLibrary::ReadList(text, "");
    CHECK(list.Packs.size() == 48 && list.LeftOut == 0);
    PackConnect::NameIndex index;
    index.Build(list);
    // Every pack's folder, renamed: found for its own pack and no other.
    size_t right = 0;
    for (const PackLibrary::Pack& p : list.Packs)
    {
        Tree tree;
        Node* top = Put(tree, p, &tree.Chains());
        if (!top) continue;
        CHECK(Rename(tree, top, "Renamed"));
        const auto fits = PackConnect::Find(tree, list, index);
        if (fits.size() == 1 && fits[0].Folder == top->Id && fits[0].Pack == p.Id) right++;
    }
    CHECK(right == 48);
}

void RunPackConnectTests()
{
    TestFindByNames();
    TestFindNested();
    TestFindBest();
    TestFindSections();
    TestCompare();
    TestLiveList();
}
