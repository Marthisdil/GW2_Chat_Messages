// SPDX-License-Identifier: LGPL-3.0-only
#pragma once

// The character lab's window (CharLab.h; docs/in-game-tests.md, session AF). Only in builds made
// on the owner's PC (CHATMSG_CHAR_LAB), and behind Advanced options like the frame recorder.
// Render thread only. English only: it's a test tool. Nothing runs per frame while the window is
// closed; while it's open it draws its buttons and copies the tries' log lines only when a new
// one came in.

#ifdef CHATMSG_CHAR_LAB

#include <string>

namespace CharLabUi
{
    using ShowErrorFn = void (*)(const std::string& aAction, const std::string& aMessage);

    // Settings > General > Advanced options, after the test checklists' buttons.
    void DrawButton(bool aAdvancedOn);
    // Once a frame: the window, if it's open. Advanced options turned off close it.
    void Draw(bool aAdvancedOn, ShowErrorFn aShowError);
}

#endif
