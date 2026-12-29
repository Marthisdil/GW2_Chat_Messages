// SPDX-License-Identifier: LGPL-3.0-only
// Standalone tests for src/LibraryOrder.cpp: the library's A-Z order (docs/design.md, "Library
// order"): the natural compare, folders first, chains never sorted, the first-start decision and
// the Keeper's cache.

#include <string>
#include <vector>

#include <nlohmann/json.hpp>

#include "Examples.h"
#include "LibraryOrder.h"
#include "MacroTree.h"
#include "TestCheck.h"

using namespace MacroTree;
using nlohmann::json;

namespace
{
    std::string Names(const Node& aFolder)
    {
        std::string out;
        for (const auto& c : aFolder.Children)
        {
            if (!out.empty()) out += ",";
            out += c->Name;
        }
        return out;
    }

    Node* Folder(Tree& aTree, Node* aParent, const char* aName) { return aTree.AddFolder(aParent, aName).Target; }
    Node* Macro(Tree& aTree, Node* aParent, const char* aName) { return aTree.AddMacro(aParent, aName).Target; }

    void TestCompare()
    {
        using LibraryOrder::CompareKeys;
        using LibraryOrder::Key;
        CHECK(CompareKeys(Key("apple"), Key("Banana")) < 0);
        CHECK(CompareKeys(Key("Apple"), Key("apple")) == 0);          // case ignored
        CHECK(CompareKeys(Key("Éclair"), Key("eclair")) == 0);        // accents ignored
        CHECK(CompareKeys(Key("Éclair"), Key("Fig")) < 0);            // É sorts with E, not after Z
        CHECK(CompareKeys(Key("Boss 2"), Key("Boss 10")) < 0);        // numbers in number order
        CHECK(CompareKeys(Key("Boss 10"), Key("Boss 9")) > 0);
        CHECK(CompareKeys(Key("Boss 02"), Key("Boss 2")) == 0);       // leading zeros ignored
        CHECK(CompareKeys(Key("Boss 007"), Key("Boss 8")) < 0);
        CHECK(CompareKeys(Key("Boss"), Key("Boss 1")) < 0);           // a start of the other comes first
        CHECK(CompareKeys(Key("1"), Key("a")) < 0);                   // digits before letters
        CHECK(CompareKeys(Key(""), Key("a")) < 0);
        CHECK(CompareKeys(Key("x99999999999999999999999"), Key("x100000000000000000000000")) < 0); // no overflow
    }

    void TestSortFoldersFirst()
    {
        Tree t;
        Node* root = &t.Root();
        Macro(t, root, "beta");
        Folder(t, root, "Zulu");
        Macro(t, root, "Alpha 10");
        Folder(t, root, "alpha");
        Macro(t, root, "Alpha 9");
        CHECK(!LibraryOrder::IsSorted(*root, false));
        CHECK(LibraryOrder::Sort(*root, false));
        CHECK(Names(*root) == "alpha,Zulu,Alpha 9,Alpha 10,beta");
        CHECK(LibraryOrder::IsSorted(*root, false));
        CHECK(!LibraryOrder::Sort(*root, false)); // nothing moves the second time
    }

    void TestRecursiveAndChains()
    {
        Tree t;
        Node* f = Folder(t, &t.Root(), "F");
        Macro(t, f, "b");
        Macro(t, f, "a");
        Node* sub = Folder(t, f, "Sub");
        Macro(t, sub, "z");
        Macro(t, sub, "y");
        CHECK(LibraryOrder::IsSorted(t.Root(), false));  // the top level alone is in order
        CHECK(!LibraryOrder::IsSorted(t.Root(), true));
        CHECK(LibraryOrder::Sort(t.Root(), true));
        CHECK(Names(*f) == "Sub,a,b");
        CHECK(Names(*sub) == "y,z");

        // The Chains node's folders and chains are sorted; a chain's macros never are.
        Node* chainsRoot = &t.Chains();
        Node* chain = t.AddChain(chainsRoot, "Meta").Target;
        CHECK(chain != nullptr);
        Folder(t, chainsRoot, "Raids");
        t.AddChain(chainsRoot, "Escort");
        Macro(t, chain, "Step 3");
        Macro(t, chain, "Step 1");
        Macro(t, chain, "Step 2");
        CHECK(!LibraryOrder::Sortable(*chain));
        CHECK(LibraryOrder::IsSorted(*chain, true)); // a chain is never out of order
        CHECK(LibraryOrder::Sort(*chainsRoot, true));
        CHECK(Names(*chainsRoot) == "Raids,Escort,Meta"); // folders first, then chains
        CHECK(Names(*chain) == "Step 3,Step 1,Step 2"); // the sending order, untouched
    }

    void TestFromSettings()
    {
        CHECK(!LibraryOrder::FromSettings(json::object()).Known);
        CHECK(!LibraryOrder::FromSettings(json{{"manual_sorting", "yes"}}).Known); // not a bool: not decided
        CHECK(!LibraryOrder::FromSettings(json::array()).Known);
        const LibraryOrder::Setting on = LibraryOrder::FromSettings(json{{"manual_sorting", true}});
        CHECK(on.Known && on.Manual);
        const LibraryOrder::Setting off = LibraryOrder::FromSettings(json{{"manual_sorting", false}});
        CHECK(off.Known && !off.Manual);
    }

    void TestFirstStart()
    {
        {
            Tree t; // empty: sorted from now on
            CHECK(!LibraryOrder::FirstStartManual(t));
        }
        {
            Tree t; // only the Examples folder, whatever its inside's order
            CHECK(Examples::Add(t) != nullptr);
            CHECK(!LibraryOrder::FirstStartManual(t));
        }
        {
            Tree t; // already A-Z (as the old Sort A-Z button left it)
            Folder(t, &t.Root(), "Raids");
            Macro(t, &t.Root(), "Hello");
            Macro(t, &t.Root(), "Thanks");
            CHECK(!LibraryOrder::FirstStartManual(t));
        }
        {
            Tree t; // made by hand: kept
            Macro(t, &t.Root(), "Thanks");
            Macro(t, &t.Root(), "Hello");
            CHECK(LibraryOrder::FirstStartManual(t));
        }
        {
            Tree t; // made by hand inside a folder
            Node* f = Folder(t, &t.Root(), "Raids");
            Macro(t, f, "b");
            Macro(t, f, "a");
            CHECK(LibraryOrder::FirstStartManual(t));
        }
        {
            Tree t; // the Examples folder's place among the player's own folders still counts
            Folder(t, &t.Root(), "Zulu");
            CHECK(Examples::Add(t) != nullptr);
            CHECK(LibraryOrder::FirstStartManual(t)); // "Zulu" above "Examples"
        }
        {
            Tree t; // made by hand in the Chains node
            t.AddChain(&t.Chains(), "B");
            t.AddChain(&t.Chains(), "A");
            CHECK(LibraryOrder::FirstStartManual(t));
        }
        {
            Tree t; // made by hand in Schedule Chains; the stages' order never counts
            Node* s = t.AddSeries(nullptr, "Rally").Target;
            Macro(t, s, "b");
            Macro(t, s, "a");
            CHECK(!LibraryOrder::FirstStartManual(t));
            t.AddSeries(nullptr, "Evening");
            CHECK(LibraryOrder::FirstStartManual(t));
            Folder(t, &t.ScheduleChains(), "Zulu");
            LibraryOrder::Keeper k;
            CHECK(k.Run(t) && Names(t.ScheduleChains()) == "Zulu,Evening,Rally" && Names(*s) == "b,a");
            CHECK(!LibraryOrder::Sortable(*s) && !LibraryOrder::Sort(*s, true) && !LibraryOrder::FirstStartManual(t));
        }
        {
            Tree t; // a chain's own order never counts
            Node* chain = t.AddChain(&t.Chains(), "Meta").Target;
            Macro(t, chain, "b");
            Macro(t, chain, "a");
            CHECK(!LibraryOrder::FirstStartManual(t));
        }
    }

    void TestKeeper()
    {
        Tree t;
        Node* f = Folder(t, &t.Root(), "F");
        Node* b = Macro(t, f, "b");
        Macro(t, f, "a");
        t.AddChain(&t.Chains(), "Z");
        t.AddChain(&t.Chains(), "Y");
        LibraryOrder::Keeper k;
        CHECK(k.Run(t));
        CHECK(Names(*f) == "a,b");
        CHECK(Names(t.Chains()) == "Y,Z");
        const size_t folds = k.Folds();
        CHECK(!k.Run(t));             // nothing changed: nothing moves
        CHECK(k.Folds() == folds);    // and nothing is folded again
        b->Name = "0 first";          // a rename is noticed by the name, not told
        CHECK(k.Run(t));
        CHECK(Names(*f) == "0 first,a");
        CHECK(k.Folds() == folds + 1);
        Macro(t, f, "1 second");      // a new node (added at the end) lands in its place
        CHECK(k.Run(t));
        CHECK(Names(*f) == "0 first,1 second,a");

        // The cache starts again when it's much bigger than the library.
        Tree big;
        for (int i = 0; i < 400; ++i) Macro(big, &big.Root(), ("m" + std::to_string(i)).c_str());
        LibraryOrder::Keeper kb;
        kb.Run(big);
        CHECK(kb.Cached() == 400);
        Tree small;
        Macro(small, &small.Root(), "b");
        Macro(small, &small.Root(), "a");
        CHECK(kb.Run(small));
        CHECK(kb.Cached() == 0);      // cleared after the run (the next one fills it again)
        CHECK(Names(small.Root()) == "a,b");
    }
}

void RunLibraryOrderTests()
{
    TestCompare();
    TestSortFoldersFirst();
    TestRecursiveAndChains();
    TestFromSettings();
    TestFirstStart();
    TestKeeper();
}
