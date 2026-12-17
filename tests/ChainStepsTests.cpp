// SPDX-License-Identifier: LGPL-3.0-only
// Tests for ChainSteps (chained macros: the current step, Prev/Next/Start over, the saved places
// and what a library change does to them).

#include <string>
#include <vector>

#include <nlohmann/json.hpp>

#include "ChainSteps.h"
#include "OnScreenButtons.h"
#include "TestCheck.h"

using namespace ChainSteps;
using nlohmann::json;

static void TestResolve()
{
    const std::vector<uint64_t> steps{0xa, 0xb, 0xc, 0xd};
    CHECK(Resolve(steps, nullptr) == 0);                        // never moved: the first step
    CHECK(Resolve({}, nullptr) == -1);                          // empty chain
    const Pos onC{0xc, 2};
    CHECK(Resolve(steps, &onC) == 2);
    const Pos moved{0xc, 0};                                    // reordered: the macro wins
    CHECK(Resolve(steps, &moved) == 2);
    const Pos gone{0xe, 1};                                     // its macro left: the one now in its place
    CHECK(Resolve(steps, &gone) == 1);
    const Pos goneLast{0xe, 4};                                 // it was the last: the new last
    CHECK(Resolve(steps, &goneLast) == 3);
    const Pos negative{0xe, -3};
    CHECK(Resolve(steps, &negative) == 0);
}

static void TestMoves()
{
    const std::vector<uint64_t> steps{0xa, 0xb, 0xc};
    CHECK(At(steps, 1) == (Pos{0xb, 1}));
    CHECK(At(steps, 9) == (Pos{0xc, 2}));
    CHECK(At(steps, -1) == (Pos{0xa, 0}));
    CHECK(At({}, 0) == Pos{});

    CHECK(!HasPrev(0, 3) && HasPrev(1, 3) && HasPrev(2, 3));
    CHECK(HasNext(0, 3) && HasNext(1, 3) && !HasNext(2, 3));
    CHECK(!AtLast(0, 3) && AtLast(2, 3));
    CHECK(AtLast(0, 1) && !HasPrev(0, 1) && !HasNext(0, 1)); // one step: Prev and Next greyed
    CHECK(!HasPrev(-1, 0) && !HasNext(-1, 0) && !AtLast(-1, 0));

    CHECK(Counter(1, 4) == "2/4");
    CHECK(Counter(0, 1) == "1/1");
    CHECK(Counter(-1, 0) == "0/0");
}

static void TestJson()
{
    Positions p;
    p.FromJson(json::parse(R"({
        "00000000000000a1": {"macro": "00000000000000b1", "step": 2},
        "00000000000000A2": {"macro": "00000000000000B2", "step": 0},
        "nothex0000000000": {"macro": "00000000000000b3", "step": 0},
        "00000000000000a4": {"macro": "0000000000000000", "step": 0},
        "00000000000000a5": {"macro": "00000000000000b5", "step": -1},
        "00000000000000a6": {"macro": "00000000000000b6", "step": 1.5},
        "00000000000000a7": {"macro": "00000000000000b7"},
        "00000000000000a8": "00000000000000b8",
        "00000000000000a9": {"macro": "00000000000000b9", "step": 100001}
    })"));
    CHECK(p.Size() == 2);
    CHECK(p.Get(0xa1) && *p.Get(0xa1) == (Pos{0xb1, 2}));
    CHECK(p.Get(0xa2) && *p.Get(0xa2) == (Pos{0xb2, 0}));
    CHECK(!p.Get(0xa5) && !p.Get(0xa9));

    // Round trip.
    Positions q;
    q.FromJson(p.ToJson());
    CHECK(q.Size() == 2 && q.Get(0xa1) && *q.Get(0xa1) == (Pos{0xb1, 2}));
    CHECK(p.ToJson()["00000000000000a1"]["macro"] == "00000000000000b1");

    // Anything but an object: nothing.
    Positions r;
    r.FromJson(json::array({1, 2}));
    CHECK(r.Size() == 0);

    // Set and Remove count their changes.
    const uint64_t gen = p.Gen();
    CHECK(!p.Set(0xa1, Pos{0xb1, 2}) && p.Gen() == gen); // unchanged
    CHECK(p.Set(0xa1, Pos{0xb9, 3}) && p.Gen() != gen);
    CHECK(!p.Set(0, Pos{0xb9, 3}));
    CHECK(p.Remove(0xa1) && !p.Remove(0xa1) && p.Size() == 1);

    // At most kMaxEntries.
    json many = json::object();
    char key[17];
    for (size_t i = 1; i <= kMaxEntries + 5; i++)
    {
        std::snprintf(key, sizeof(key), "%016zx", i);
        many[key] = {{"macro", "00000000000000b1"}, {"step", 0}};
    }
    Positions big;
    big.FromJson(many);
    CHECK(big.Size() == kMaxEntries);
    CHECK(!big.Set(0xfffffff, Pos{0xb1, 0})); // full: a new chain isn't added
}

static void TestCheck()
{
    const std::vector<uint64_t> steps{0xa, 0xb, 0xc};
    // The chain is gone for good: dropped; in the bin: kept as it was.
    CHECK(Check(nullptr, false, Pos{0xb, 1}).Act == EFix::Drop);
    CHECK(Check(nullptr, true, Pos{0xb, 1}).Act == EFix::Keep);
    // Unchanged.
    CHECK(Check(&steps, false, Pos{0xb, 1}).Act == EFix::Keep);
    // Reordered: the step number follows its macro.
    Fix f = Check(&steps, false, Pos{0xb, 0});
    CHECK(f.Act == EFix::Update && f.To == (Pos{0xb, 1}));
    // The current macro was deleted (it was step 2 of 4: b): the next one is in its place.
    const std::vector<uint64_t> afterDelete{0xa, 0xc, 0xd};
    f = Check(&afterDelete, false, Pos{0xb, 1});
    CHECK(f.Act == EFix::Update && f.To == (Pos{0xc, 1}));
    // The last one went: the new last.
    const std::vector<uint64_t> shorter{0xa, 0xb};
    f = Check(&shorter, false, Pos{0xc, 2});
    CHECK(f.Act == EFix::Update && f.To == (Pos{0xb, 1}));
    // An empty chain keeps its entry.
    const std::vector<uint64_t> none;
    CHECK(Check(&none, false, Pos{0xb, 1}).Act == EFix::Keep);
}

static void TestChainButtonState()
{
    using namespace OnScreenButtons;
    Facts f;
    f.Exists  = true;
    f.IsChain = true;
    CHECK(StateOf(f) == EState::Empty); // no steps: dimmed
    f.HasSteps   = true;
    f.ActiveHere = true;
    CHECK(StateOf(f) == EState::Ready);
    f.ActiveHere = false;
    CHECK(StateOf(f) == EState::Inactive); // the current macro isn't set for this map
    f.Blocked = true;
    CHECK(StateOf(f) == EState::Blocked);
    f.InTrash = true;
    f.Exists  = false;
    CHECK(StateOf(f) == EState::Trashed);
}

static void TestKeyTarget()
{
    using ChainSteps::KeyTarget;
    CHECK(KeyTarget(0, {}) == 0);                 // no chain window shown
    CHECK(KeyTarget(0xa, {}) == 0);               // the last-used one isn't shown
    CHECK(KeyTarget(0, {0xa}) == 0xa);            // the only one shown
    CHECK(KeyTarget(0xb, {0xa}) == 0xa);          // the last-used one is hidden: the only one shown
    CHECK(KeyTarget(0, {0xa, 0xb}) == 0);         // several, none used yet: nothing moves
    CHECK(KeyTarget(0xc, {0xa, 0xb}) == 0);       // several, the last-used one hidden: nothing
    CHECK(KeyTarget(0xb, {0xa, 0xb}) == 0xb);     // several: the last used
    CHECK(KeyTarget(0xa, {0xa, 0xb, 0xc}) == 0xa);
}

void RunChainStepsTests()
{
    TestKeyTarget();
    TestResolve();
    TestMoves();
    TestJson();
    TestCheck();
    TestChainButtonState();
}
