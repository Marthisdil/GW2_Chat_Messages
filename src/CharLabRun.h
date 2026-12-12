// SPDX-License-Identifier: LGPL-3.0-only
#pragma once

// The character lab's tries (CharLab.h; docs/in-game-tests.md, sessions AF and AH). Only in builds made on
// the owner's PC (CHATMSG_CHAR_LAB); without it this header declares nothing.
//
// Every try runs on the sender's thread (Sender::StartLab), never on the render thread: it opens
// chat the way a macro does (the same checks, the user's Chat bind, leftover text cleared), then
// does its one thing on the game's window thread through Sender's WndProc hook, and stops there.
// It **never presses Enter**: the owner reads the chat box and presses Escape. E1 to E5 never
// use SendInput or keybd_event and never touch the physical or async key state; E2c's change to
// the window thread's own key state and E2d's Ctrl down are undone by scope guards.
//
// E6 (the owner's exception to the input rules, 2026-12-12, for these local builds only) presses
// Ctrl+V with SendInput, and nothing else: chat still opens with the Chat bind, Enter is never
// pressed. Right before, on the sender thread: no key or mouse button physically down (read only,
// waits up to CharLab::kKeysUpWaitMs, never lets go of the player's keys), the game is the window
// in front and our chat box is focused; at the start, Ctrl+V is bound to nothing in the game's or
// Nexus' key files. Every key it pressed goes up again in a scope guard, also when SendInput
// inserted fewer events than asked. Its events carry CharLab::kInputTag.
//
// Only E3 writes the clipboard (the player's text is saved first and put back). Each try writes
// one line to the Nexus log.

#ifdef CHATMSG_CHAR_LAB

#include <cstdint>
#include <string>
#include <vector>

#include "CharLab.h"

namespace CharLabRun
{
    void Init(); // AddonLoad, after Sender::Init: says in the log that the lab is in this build

    // Starts a try (returns at once). Render thread. aWay: how E3, E4 and E5 paste (one of
    // CharLab::kWays). aText: E4's or E5's text (PasteText only), which the owner has copied first.
    // A try that uses SendInput is refused while Ctrl+V is bound in the game or in Nexus.
    bool Start(CharLab::ETry aTry, CharLab::ETry aWay, const CharLab::Text* aText, std::string& aError);

    bool Running();

    // The tries' log lines, newest last (at most 30), and a number that goes up with each.
    uint64_t Seq();
    std::vector<std::string> Lines();

    // This PC's code pages, and whether Windows' "Use Unicode UTF-8" beta setting is on (the ANSI
    // code page is then 65001). Knowledge only.
    std::string CodePageInfo();
}

#endif
