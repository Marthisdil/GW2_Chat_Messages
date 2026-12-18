// SPDX-License-Identifier: LGPL-3.0-only
#pragma once

// Listens for macro hotkeys in the game window's messages (docs/design.md, "Hotkeys").
//  - Reads key and mouse-button presses in a Nexus WndProc hook. It never blocks or changes a
//    message: every key still reaches the game exactly as before.
//  - Ignores auto-repeat, and ignores everything while a game text box is focused (chat), while
//    an ImGui text box is being typed in (any addon), and outside gameplay.
//  - Only reports presses. The render thread matches them against the macro tree and starts the
//    sender, so the tree is never touched from the window thread.
#include "Hotkey.h"

namespace Hotkeys
{
    void Init();     // in AddonLoad
    void Shutdown(); // in AddonUnload: removes the WndProc hook

    // Render thread, every frame: whether ImGui is taking text input (ImGui::GetIO().WantTextInput).
    void SetUiTyping(bool aTyping);

    // Render thread: the next hotkey press to handle. False when there's none.
    bool PopPress(Hotkey::Combo& aOut);

    // Capturing a new hotkey: the next key or mouse-button press (with its modifiers) is recorded
    // instead of triggering anything. Escape on its own cancels.
    void StartCapture();
    void CancelCapture();
    bool IsCapturing();
    // Render thread: true once the capture ended; aCancelled says if Escape cancelled it.
    bool PopCapture(Hotkey::Combo& aOut, bool& aCancelled);
    // Render thread, every frame: true when a key was pressed in the game's window during the
    // capture but never reached the hook (Nexus or another addon took it). The capture ends and
    // aOut is that key. Only reads key states (GetAsyncKeyState): never presses anything.
    bool PopMissed(double aNow, Hotkey::Combo& aOut);

    // Render thread: whether another program holds aCombo as a Windows global shortcut, so it
    // never reaches the game (in-game check F1). Answers from a cache; a new combo, or one asked
    // Hotkey::kShortcutRecheckSec ago, is checked on the probe thread (Unknown until then). The
    // check asks Windows for the key for an instant and lets it go: it never presses anything.
    Hotkey::EShortcut WindowsShortcut(const Hotkey::Combo& aCombo, double aNow);
    // Counts the checks that came back: a list built from WindowsShortcut rebuilds when it changes.
    uint32_t ShortcutGen();

    // Presses that reached the hook, counted (the window thread counts, any thread reads; never
    // blocked or changed): left, right and middle mouse-button presses, and Escape presses (not
    // auto-repeat, not while the game's chat box is focused). Nexus gives ImGui a click or a key only
    // while ImGui wants it, so these are the ones ImGui never sees: a click on the game world, an
    // Escape with no text box of ours active. Our windows that close on them (the quick menu window,
    // an on-screen folder's window) compare the counts with the ones they last saw.
    struct Seen
    {
        uint32_t Clicks  = 0;
        uint32_t Escapes = 0;
    };
    Seen SeenPresses();
}
