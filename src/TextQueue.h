// SPDX-License-Identifier: LGPL-3.0-only
#pragma once
// The typed-character queue for our own text fields (docs/design.md, "Typing in our text
// fields"). Nexus (v2026.12.8.1165 and older) hands each WM_CHAR to ImGui on the game's window
// thread while the render thread draws the frame, and ImGui's EndFrame then empties the queue:
// a key typed after our text field read the queue, but before the frame ended, was lost. While
// one of our text fields has the keyboard, our WndProc hook takes WM_CHAR into this queue instead
// (Nexus would stop the message there anyway), and the render thread hands it to ImGui at the
// start of our render callback, before any of our fields is drawn.
//
// The rules only: no Nexus, ImGui or windows.h dependency. Tested by tests/TextQueueTests.cpp.
// src/TextInput.* is the Windows and ImGui side.

#include <atomic>
#include <cstddef>
#include <cstdint>

namespace TextQueue
{
    // The window messages the rules look at (the windows.h values; TextInput.cpp checks them).
    constexpr uint32_t kMsgKillFocus    = 0x0008; // WM_KILLFOCUS
    constexpr uint32_t kMsgActivateApp  = 0x001C; // WM_ACTIVATEAPP
    constexpr uint32_t kMsgChar         = 0x0102; // WM_CHAR
    constexpr uint32_t kMsgLButtonDown  = 0x0201; // WM_LBUTTONDOWN
    constexpr uint32_t kMsgLButtonDbl   = 0x0203; // WM_LBUTTONDBLCLK
    constexpr uint32_t kMsgRButtonDown  = 0x0204; // WM_RBUTTONDOWN
    constexpr uint32_t kMsgRButtonDbl   = 0x0206; // WM_RBUTTONDBLCLK
    constexpr uint32_t kMsgMButtonDown  = 0x0207; // WM_MBUTTONDOWN
    constexpr uint32_t kMsgMButtonDbl   = 0x0209; // WM_MBUTTONDBLCLK
    constexpr uint32_t kMsgXButtonDown  = 0x020B; // WM_XBUTTONDOWN
    constexpr uint32_t kMsgXButtonDbl   = 0x020D; // WM_XBUTTONDBLCLK

    // What the hook does with a message.
    enum class EAction
    {
        PassOn, // not ours: passed on unchanged (everything but the two below)
        Take,   // WM_CHAR while one of our text fields has the keyboard: queued, not passed on
        Stop,   // passed on, and nothing more is taken until a frame sees our field active again
    };

    // aTaking: Taking(). Only WM_CHAR with a UTF-16 unit (1..0xFFFF, as Nexus accepts) is ever
    // taken. A mouse button press (which can move the keyboard elsewhere) and the game losing
    // focus stop the taking at once. Keys don't: Enter or Tab in a multiline field keeps it
    // active, and a character that went the other way meanwhile would overtake the queued ones
    // (Nexus keeps eating WM_CHAR for a frame after a field ends anyway; the next frame closes the
    // gate when the field is gone).
    EAction Decide(bool aTaking, uint32_t aMsg, uint64_t aWParam);

    // Our render callback ran this recently: past it, nothing drains the queue (Nexus' UI hidden,
    // the game minimised), so nothing is taken.
    constexpr uint64_t kFreshMs = 250;

    // Window thread: whether WM_CHAR is taken now. While characters still wait in the queue they
    // keep being taken even with the gate closed, so they never overtake each other and only the
    // render thread ever hands characters to ImGui (Nexus does it from the window thread,
    // without a lock).
    bool Taking(bool aGateOpen, bool aQueued, uint64_t aNowMs, uint64_t aLastFrameMs);

    // Whether one of our text fields had the keyboard during one of our draws (render thread):
    // the item ImGui keeps active (aActiveId) was drawn during that draw (alive after it, not
    // before it) and is a text field (ImGui's text state belongs to it).
    bool OursDuringDraw(uint32_t aActiveId, uint32_t aAliveBefore, uint32_t aAliveAfter, uint32_t aTextStateId);

    // Whether the hook takes WM_CHAR. The window thread stops it (Stop); the render thread opens
    // it once a frame (Publish) from what it saw while drawing. A stop counts up a generation, so
    // a frame that saw our field before the stop can't open the gate again after it.
    class Gate
    {
    public:
        bool     Taking() const;           // window thread: take WM_CHAR now?
        void     Stop();                   // window thread
        uint32_t Mark() const;             // render thread: the generation a frame's look starts in
        // Render thread: open the gate if aOurs and no stop came since aMark, else close it.
        void     Publish(uint32_t aMark, bool aOurs);

    private:
        std::atomic<uint32_t> m_State{0}; // bit 0: taking; the rest: the stop generation
    };

    // A single-producer, single-consumer queue of UTF-16 units: the window thread pushes, the
    // render thread pops. Never blocks, never allocates.
    constexpr size_t kCapacity = 256; // a power of two; more than anyone types in a frame

    class Ring
    {
    public:
        bool Push(uint16_t aUnit); // false when full (the message is then passed on as usual)
        bool Pop(uint16_t& aUnit); // false when empty
        bool Queued() const;       // any unit waiting (either thread)

    private:
        uint16_t              m_Units[kCapacity] = {};
        std::atomic<uint32_t> m_Write{0};
        std::atomic<uint32_t> m_Read{0};
    };
}
