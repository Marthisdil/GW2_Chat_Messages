// SPDX-License-Identifier: LGPL-3.0-only
// Tests for TextQueue (typed characters for our own text fields, docs/design.md).

#include "TextQueue.h"
#include "TestCheck.h"

#include <thread>
#include <vector>

using namespace TextQueue;

static void TestDecideChar()
{
    // Taken only while taking, and only a UTF-16 unit (what Nexus accepts).
    CHECK(Decide(true, kMsgChar, 'a') == EAction::Take);
    CHECK(Decide(true, kMsgChar, 0xD83D) == EAction::Take); // half of a surrogate pair
    CHECK(Decide(true, kMsgChar, 0xFFFF) == EAction::Take);
    CHECK(Decide(true, kMsgChar, 0) == EAction::PassOn);
    CHECK(Decide(true, kMsgChar, 0x10000) == EAction::PassOn);
    CHECK(Decide(false, kMsgChar, 'a') == EAction::PassOn);
}

static void TestDecideStops()
{
    for (const bool taking : {true, false})
    {
        CHECK(Decide(taking, kMsgLButtonDown, 0) == EAction::Stop);
        CHECK(Decide(taking, kMsgLButtonDbl, 0) == EAction::Stop);
        CHECK(Decide(taking, kMsgRButtonDown, 0) == EAction::Stop);
        CHECK(Decide(taking, kMsgRButtonDbl, 0) == EAction::Stop);
        CHECK(Decide(taking, kMsgMButtonDown, 0) == EAction::Stop);
        CHECK(Decide(taking, kMsgMButtonDbl, 0) == EAction::Stop);
        CHECK(Decide(taking, kMsgXButtonDown, 0) == EAction::Stop);
        CHECK(Decide(taking, kMsgXButtonDbl, 0) == EAction::Stop);
        CHECK(Decide(taking, kMsgKillFocus, 0) == EAction::Stop);
        CHECK(Decide(taking, kMsgActivateApp, 0) == EAction::Stop);
    }
}

static void TestDecidePassOn()
{
    // Every key, key-up and other message goes on unchanged. Enter, Escape and Tab don't stop
    // the taking: in a multiline field Enter keeps it active, and the next characters must not
    // overtake the queued ones.
    CHECK(Decide(true, 0x0100, 0x0D) == EAction::PassOn);      // WM_KEYDOWN Enter
    CHECK(Decide(true, 0x0100, 0x1B) == EAction::PassOn);      // Escape
    CHECK(Decide(true, 0x0100, 0x09) == EAction::PassOn);      // Tab
    CHECK(Decide(true, 0x0104, 0x0D) == EAction::PassOn);      // WM_SYSKEYDOWN Alt+Enter
    CHECK(Decide(true, 0x0100, 0x08) == EAction::PassOn);      // Backspace
    CHECK(Decide(true, 0x0100, 'A') == EAction::PassOn);
    CHECK(Decide(true, 0x0101, 0x0D) == EAction::PassOn);      // WM_KEYUP
    CHECK(Decide(true, 0x0200, 0) == EAction::PassOn);         // WM_MOUSEMOVE
    CHECK(Decide(true, 0x0202, 0) == EAction::PassOn);         // WM_LBUTTONUP
    CHECK(Decide(true, 0x020A, 0) == EAction::PassOn);         // WM_MOUSEWHEEL
    CHECK(Decide(true, 0x0103, 'a') == EAction::PassOn);       // WM_DEADCHAR
    CHECK(Decide(true, 0x0106, 'a') == EAction::PassOn);       // WM_SYSCHAR
}

static void TestTaking()
{
    // Our render callback ran recently: taken while the gate is open, or while characters wait.
    CHECK(Taking(true, false, 1000, 900));
    CHECK(Taking(false, true, 1000, 900));
    CHECK(Taking(true, true, 1000, 1000));
    CHECK(!Taking(false, false, 1000, 900));
    // Not fresh: nothing drains the queue, so nothing is taken.
    CHECK(!Taking(true, true, 1000 + kFreshMs, 1000));
    CHECK(Taking(true, true, 1000 + kFreshMs - 1, 1000));
    CHECK(!Taking(true, true, 1000, 0));    // no frame yet
    CHECK(!Taking(true, true, 900, 1000));  // a clock that went back
}

static void TestOursDuringDraw()
{
    CHECK(OursDuringDraw(7, 0, 7, 7));   // drawn during our draw, a text field
    CHECK(!OursDuringDraw(0, 0, 0, 0));  // nothing active
    CHECK(!OursDuringDraw(7, 7, 7, 7));  // drawn before our draw: another addon's
    CHECK(!OursDuringDraw(7, 0, 0, 7));  // not drawn yet: drawn after ours
    CHECK(!OursDuringDraw(7, 0, 7, 9));  // ours, but not a text field (a slider being dragged)
}

static void TestGate()
{
    Gate g;
    CHECK(!g.Taking());
    uint32_t mark = g.Mark();
    g.Publish(mark, true);
    CHECK(g.Taking());
    g.Publish(g.Mark(), false);
    CHECK(!g.Taking());

    // A stop closes it at once.
    g.Publish(g.Mark(), true);
    g.Stop();
    CHECK(!g.Taking());

    // A frame that looked before a stop can't open it again.
    mark = g.Mark();
    g.Stop();
    g.Publish(mark, true);
    CHECK(!g.Taking());
    g.Publish(g.Mark(), true); // the next frame, which looked after the stop, can
    CHECK(g.Taking());

    // Stopping while closed is fine too.
    g.Publish(g.Mark(), false);
    g.Stop();
    CHECK(!g.Taking());
}

static void TestRing()
{
    Ring r;
    uint16_t u = 0;
    CHECK(!r.Pop(u) && !r.Queued());
    CHECK(r.Push('a') && r.Push('b') && r.Queued());
    CHECK(r.Pop(u) && u == 'a');
    CHECK(r.Pop(u) && u == 'b');
    CHECK(!r.Pop(u) && !r.Queued());

    // Full after kCapacity units; order kept across the wrap.
    for (size_t i = 0; i < kCapacity; i++) CHECK(r.Push(static_cast<uint16_t>(i + 1)));
    CHECK(!r.Push(0x7777));
    for (size_t i = 0; i < kCapacity; i++) CHECK(r.Pop(u) && u == static_cast<uint16_t>(i + 1));
    CHECK(!r.Pop(u));
    for (int round = 0; round < 3; round++)
    {
        for (uint16_t i = 0; i < 200; i++) CHECK(r.Push(i));
        for (uint16_t i = 0; i < 200; i++) CHECK(r.Pop(u) && u == i);
    }
}

static void TestRingThreads()
{
    // One thread pushes, another pops: every unit arrives once, in order.
    Ring r;
    static constexpr int kCount = 200000;
    std::thread producer([&r] {
        for (int i = 0; i < kCount; i++)
            while (!r.Push(static_cast<uint16_t>(i & 0xFFFF))) std::this_thread::yield();
    });
    int got = 0;
    bool inOrder = true;
    while (got < kCount)
    {
        uint16_t u = 0;
        if (!r.Pop(u)) { std::this_thread::yield(); continue; }
        if (u != static_cast<uint16_t>(got & 0xFFFF)) inOrder = false;
        got++;
    }
    producer.join();
    CHECK(inOrder);
    uint16_t u = 0;
    CHECK(!r.Pop(u));
}

void RunTextQueueTests()
{
    TestDecideChar();
    TestDecideStops();
    TestDecidePassOn();
    TestTaking();
    TestOursDuringDraw();
    TestGate();
    TestRing();
    TestRingThreads();
}
