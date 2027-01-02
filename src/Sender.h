// SPDX-License-Identifier: LGPL-3.0-only
#pragma once

// Sends a macro's lines into Guild Wars 2's chat, following docs/design.md "Input safety":
//  - Chat is opened with the user's own game binds (Nexus GameBinds), never a guessed key.
//  - Text and keys go only to the game window, on the game's window thread, through
//    WndProc_SendToGameOnly, so the OS keyboard state (and the user's real Tab, Shift, Ctrl...)
//    is never touched. The one exception: a message with characters the PC's code page lacks
//    (on PasteRules' allow-list) is pasted with a SendInput Ctrl+V, under PasteRules' guards
//    (CLAUDE.md, "Input safety"; docs/design.md, "Pasting characters the code page lacks").
//  - Every step is checked against Mumble's "text box focused" flag, with short time limits.
//    On any failure chat is closed with one Escape (only if it's still open) and the rest of
//    the macro is dropped.
//  - One macro at a time, on a dedicated thread. Triggers while busy are refused.
#include <string>
#include <vector>
#ifdef CHATMSG_CHAR_LAB
#include <functional>
#endif

#include "MacroTree.h"
#include "PasteRules.h"
#include "SendPlan.h"

namespace Sender
{
    enum class EState { Idle, Sending, Done, Failed };

    struct Status
    {
        EState      State = EState::Idle;
        size_t      Line  = 0;  // 1-based line being sent (Sending)
        size_t      Lines = 0;  // lines to send in this macro
        std::string Message;    // what happened (Done / Failed)
        uint64_t    MacroId = 0;
        PasteRules::ELost Cleared = PasteRules::ELost::None; // what this macro cleared off the clipboard
        uint64_t    Seq = 0;    // goes up each time a send ends (Done or Failed), so none is missed
    };

    void Init();     // in AddonLoad, after g_Api is set
    void Stop();     // first thing in AddonUnload, while frames are still drawn: nothing more is pressed or sent
    void Shutdown(); // in AddonUnload: stops and joins the thread, removes the WndProc hook

    // Whether Ctrl+V is free in the player's key files (KeyFiles), checked on the sender thread
    // before a macro with a pasted line sends anything: refused unless it's Free.
    enum class ECtrlV { Reading, Free, Bound };
    struct CtrlV
    {
        ECtrlV      State = ECtrlV::Reading;
        std::string Bound; // ECtrlV::Bound: the action on it, for the error
    };

    // Starts sending (returns at once). False with aError set if it can't start.
    // Safe to call from any thread (render thread, keybind threads). A macro that may paste a
    // line needs KeyFiles::Refresh(now, 0) on the render thread right before: the sender waits
    // for that read and checks Ctrl+V in what it read. aClear: whether a pasted line may clear a
    // clipboard that can't be put back (Advanced::ClearClipboard), as it stands now.
    bool Start(uint64_t aMacroId, const std::vector<MacroTree::Line>& aLines, PasteRules::EClear aClear, std::string& aError);

    // Render thread, once per frame: the sender's whisper pauses count drawn frames.
    void FrameRendered();

    Status   GetStatus();
    uint64_t StatusSeq(); // GetStatus().Seq without copying the status (no lock): poll this first
    bool     IsBusy();

    // "I'm a lieutenant: broadcast too" (docs/design.md, "Broadcast as a lieutenant"): while it's on,
    // Broadcast lines go to the broadcast box as they do for the commander. Never saved, and off at
    // every start, so it can't be forgotten. Read when a send starts (and by Preview); any thread.
    void SetLieutenant(bool aOn);
    bool IsLieutenant();

    // What Send now would type, without sending anything (render thread). Placeholders are filled
    // in now, and every check of a real send runs. {map} only uses map names already known: an
    // unknown one is looked up in the background and the plan says to try again.
    SendPlan::Plan Preview(const std::vector<MacroTree::Line>& aLines);

#ifdef CHATMSG_CHAR_LAB
    // The character lab (CharLab.h; only in builds made on the owner's PC). A try runs on this
    // thread like a macro, so the two never overlap, and reaches the game the same way. Lab::*
    // may only be called from inside a try.
    namespace Lab
    {
        // A send's checks (no modifier held, the game ready, the Chat bind known), then the
        // user's Chat bind, then waits for the box. "" when it's open, else why not.
        std::string OpenChat();
        bool ChatOpen();
        // Runs aCall on the game's window thread with the game's window (an HWND) and waits for
        // it. aCall must own its data. False if it couldn't run in time.
        bool OnWindow(std::function<void(void* aHwnd)> aCall);
        // One Escape, only if we opened chat and it's still open (as after a failed send).
        void CloseChatIfOpen();
        bool Stopping(); // the addon is unloading: end the try
        void* Window();  // the game's window (an HWND), for E6's foreground check
        // Waits aMs, then until aFrames more frames are drawn. False if stopping or the frames
        // didn't come.
        bool Wait(int aMs, int aFrames);
    }
    // Starts aTry on the sender thread (returns at once). Refused while a macro or a try runs, or
    // when the game isn't ready. The sender's Status isn't touched: the try reports itself.
    bool StartLab(std::function<void()> aTry, std::string& aError);
#endif
}
