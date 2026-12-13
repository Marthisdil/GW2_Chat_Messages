// SPDX-License-Identifier: LGPL-3.0-only
#include "TextInput.h"

#include <windows.h>

#include <atomic>
#include <cstdint>

#include "imgui.h"
#include "imgui_internal.h" // ActiveId, ActiveIdIsAlive, InputTextState: which item has the keyboard

#include "Globals.h"
#include "PerfRecorder.h"
#include "TextQueue.h"

static_assert(TextQueue::kMsgKillFocus == WM_KILLFOCUS && TextQueue::kMsgActivateApp == WM_ACTIVATEAPP &&
              TextQueue::kMsgChar == WM_CHAR && TextQueue::kMsgLButtonDown == WM_LBUTTONDOWN &&
              TextQueue::kMsgLButtonDbl == WM_LBUTTONDBLCLK && TextQueue::kMsgRButtonDown == WM_RBUTTONDOWN &&
              TextQueue::kMsgRButtonDbl == WM_RBUTTONDBLCLK && TextQueue::kMsgMButtonDown == WM_MBUTTONDOWN &&
              TextQueue::kMsgMButtonDbl == WM_MBUTTONDBLCLK && TextQueue::kMsgXButtonDown == WM_XBUTTONDOWN &&
              TextQueue::kMsgXButtonDbl == WM_XBUTTONDBLCLK,
              "TextQueue's message numbers must match windows.h");
static_assert(sizeof(ImGuiID) == sizeof(unsigned int), "Watch keeps an ImGuiID");

namespace
{
    TextQueue::Gate s_Gate; // window thread: Taking, Stop; render thread: Mark, Publish
    TextQueue::Ring s_Ring; // window thread pushes, render thread pops
    std::atomic<uint64_t> s_LastFrameMs{0}; // GetTickCount64 at our last BeginFrame (0: none yet)

    // Render thread only: what this frame's draws saw.
    uint32_t s_Mark   = 0;     // the gate's generation when the frame began
    bool     s_Seen   = false; // one of our text fields had the keyboard
    ImGuiID  s_SeenId = 0;     // which one

    UINT OnWndProc(HWND hWnd, UINT uMsg, WPARAM wParam, LPARAM lParam)
    {
        (void)hWnd;
        (void)lParam;
        [[maybe_unused]] const PerfRec::WndProcTimer perf; // the frame recorder (only while recording)
        const bool taking = uMsg == WM_CHAR &&
                            TextQueue::Taking(s_Gate.Taking(), s_Ring.Queued(), GetTickCount64(), s_LastFrameMs.load());
        switch (TextQueue::Decide(taking, uMsg, static_cast<uint64_t>(wParam)))
        {
        case TextQueue::EAction::Take:
            // Full (never in practice): passed on, the way Nexus handles it without us.
            if (s_Ring.Push(static_cast<uint16_t>(wParam))) return 0;
            return uMsg;
        case TextQueue::EAction::Stop:
            s_Gate.Stop();
            return uMsg;
        default:
            return uMsg;
        }
    }
}

void TextInput::Init()
{
    s_Gate.Stop();
    s_Mark   = s_Gate.Mark();
    s_Seen   = false;
    s_SeenId = 0;
    s_LastFrameMs = 0;
    g_Api->WndProc_Register(OnWndProc);
}

void TextInput::Shutdown()
{
    g_Api->WndProc_Deregister(OnWndProc);
    s_Gate.Stop();
    s_LastFrameMs = 0;
    uint16_t unit = 0;
    while (s_Ring.Pop(unit)) {} // nothing draws any more: what's left goes nowhere
}

void TextInput::BeginFrame()
{
    // Open only if the field the last frame saw still has the keyboard (ImGui's NewFrame drops
    // an item that wasn't drawn, such as a field in a window that closed).
    ImGuiContext* g = ImGui::GetCurrentContext();
    const bool ours = g && s_Seen && s_SeenId != 0 && g->ActiveId == s_SeenId;
    s_Gate.Publish(s_Mark, ours);
    s_Mark   = s_Gate.Mark();
    s_Seen   = false;
    s_SeenId = 0;

    // Characters taken since the last frame, in the order typed (AddInputCharacterUTF16 joins
    // surrogate pairs). Here, before any of our fields is drawn, so this frame's fields read them.
    ImGuiIO& io = ImGui::GetIO();
    uint16_t unit = 0;
    while (s_Ring.Pop(unit)) io.AddInputCharacterUTF16(unit);
    s_LastFrameMs = GetTickCount64();
}

TextInput::Watch::Watch()
{
    const ImGuiContext* g = ImGui::GetCurrentContext();
    m_AliveBefore = g ? g->ActiveIdIsAlive : 0;
}

TextInput::Watch::~Watch()
{
    const ImGuiContext* g = ImGui::GetCurrentContext();
    if (!g) return;
    if (TextQueue::OursDuringDraw(g->ActiveId, m_AliveBefore, g->ActiveIdIsAlive, g->InputTextState.ID))
    {
        s_Seen   = true;
        s_SeenId = g->ActiveId;
    }
}
