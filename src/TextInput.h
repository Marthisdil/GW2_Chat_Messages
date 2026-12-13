// SPDX-License-Identifier: LGPL-3.0-only
#pragma once
// Typing in our own text fields (docs/design.md, "Typing in our text fields"): works around
// released Nexus losing typed characters (TextQueue.h says how). The rules are in
// src/TextQueue.*, tested by tests/TextQueueTests.cpp.
//
// The WndProc hook takes only WM_CHAR, and only while one of our ImGui text fields has the
// keyboard, or characters it took still wait for the next frame (Nexus stops WM_CHAR there
// anyway: the game never gets it while any ImGui text field is typed in). Every other message, and every key, is passed on unchanged. It never presses,
// releases or sends anything, and never touches ImGui (the window thread doesn't own it).

namespace TextInput
{
    void Init();     // in AddonLoad, after Hotkeys::Init (our other hooks see every message first)
    void Shutdown(); // in AddonUnload: removes the WndProc hook first

    // Render thread, at the start of our render callback, before anything is drawn: opens or
    // closes the hook from what the last frame saw, and hands the queued characters to ImGui.
    void BeginFrame();

    // Render thread: put around each of our draws (the render callback, the options page, the
    // Quick Access menu), so a text field drawn inside it counts as ours.
    class Watch
    {
    public:
        Watch();
        ~Watch();
        Watch(const Watch&) = delete;
        Watch& operator=(const Watch&) = delete;

    private:
        unsigned int m_AliveBefore = 0; // ImGuiID
    };
}
