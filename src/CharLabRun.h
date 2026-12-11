// SPDX-License-Identifier: LGPL-3.0-only
#pragma once

// The character lab's tries (CharLab.h; docs/in-game-tests.md, session AF). Only in builds made on
// the owner's PC (CHATMSG_CHAR_LAB); without it this header declares nothing.
//
// Every try runs on the sender's thread (Sender::StartLab), never on the render thread: it opens
// chat the way a macro does (the same checks, the user's Chat bind, leftover text cleared), then
// does its one thing on the game's window thread through Sender's WndProc hook, and stops there.
// It **never presses Enter**: the owner reads the chat box and presses Escape. It never uses
// SendInput or keybd_event and never touches the physical or async key state; E2c's change to
// the window thread's own key state and E2d's Ctrl down are undone by scope guards. Only E3
// writes the clipboard (the player's text is saved first and put back). Each try writes one line
// to the Nexus log.

#ifdef CHATMSG_CHAR_LAB

#include <cstdint>
#include <string>
#include <vector>

#include "CharLab.h"

namespace CharLabRun
{
    void Init(); // AddonLoad, after Sender::Init: says in the log that the lab is in this build

    // Starts a try (returns at once). aWay: how E3, E4 and E5 paste (one of CharLab::kWays).
    // aText: E4's or E5's text (PasteText only), which the owner has copied first.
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
