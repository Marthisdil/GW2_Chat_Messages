// SPDX-License-Identifier: LGPL-3.0-only
#pragma once

// The hotkey quick menu as a window of ours (docs/design.md, "Quick menu window"): where it opens
// (at the pointer, or at the remembered spot with "Keep it here" ticked), always fully on the
// screen; how tall it may get; when it closes (the key again, a send, the idle timer, a map
// change, the game losing focus, and with "Keep the quick menu open" off a click outside it or
// Escape); and its settings in settings.json. Ui.cpp draws it. Positions and sizes are screen
// pixels (ImGui's display size); times are seconds on any steady clock (ImGui::GetTime()).
// No Nexus or ImGui dependency. Tested by tests/QuickWindowTests.cpp.

#include <nlohmann/json_fwd.hpp>

namespace QuickWindow
{
    constexpr const char* kKeepOpenSetting = "quick_menu_keep_open"; // true or false (true when missing)
    constexpr const char* kIdleSetting     = "quick_menu_idle_sec";  // whole seconds, 0 = never
    constexpr const char* kLockSetting     = "quick_menu_lock";      // "Keep it here": true or false
    constexpr const char* kPosSetting      = "quick_menu_pos";       // {"x", "y", "screen_w", "screen_h"}

    constexpr int   kMaxIdleSec     = 120;
    constexpr float kMaxHeightShare = 0.6f; // the whole menu: at most this share of the screen's height

    struct Vec
    {
        float X = 0.0f;
        float Y = 0.0f;
    };

    // The remembered spot: the window's top-left and the screen size it was saved at.
    struct Spot
    {
        bool  Valid   = false;
        float X       = 0.0f;
        float Y       = 0.0f;
        float ScreenW = 0.0f;
        float ScreenH = 0.0f;
    };

    // The settings as saved: keep-open on unless saved as false; the idle seconds clamped to
    // 0..kMaxIdleSec (0 when missing or not a whole number); the lock off unless saved as true;
    // the spot invalid unless every field is a finite number and the screen size is positive.
    bool KeepOpenFromSettings(const nlohmann::json& aSettings);
    int  IdleFromSettings(const nlohmann::json& aSettings);
    bool LockFromSettings(const nlohmann::json& aSettings);
    Spot SpotFromSettings(const nlohmann::json& aSettings);
    nlohmann::json SpotToJson(const Spot& aSpot);

    int ClampIdle(int aSec);

    // aPos moved so a window of aSize at it is fully on a screen of aScreen: pulled left and up as
    // far as needed, never past the left or top edge (a window bigger than the screen sits at 0).
    Vec Clamp(Vec aPos, Vec aSize, Vec aScreen);
    // Where it opens at the pointer: its top-left at the pointer, then Clamp.
    Vec AtPointer(Vec aPointer, Vec aSize, Vec aScreen);
    // The spot for a window at aPos on aScreen.
    Spot SpotFor(Vec aPos, Vec aScreen);
    // Where it opens at the remembered spot: scaled to the screen it opens on (the same relative
    // place after a resolution or window size change), then Clamp. An invalid spot gives aFallback,
    // clamped.
    Vec AtSpot(const Spot& aSpot, Vec aSize, Vec aScreen, Vec aFallback);

    // The tallest the whole window may be on a screen aScreenH high.
    float MaxHeight(float aScreenH);
    // The tallest its scrolling list may be: MaxHeight minus what's above and below the list
    // (aOtherH), never below aMinH.
    float MaxListHeight(float aScreenH, float aOtherH, float aMinH);

    // The idle timer: on (aIdleSec > 0) and aIdleSec or more since the last use.
    bool IdleOver(double aNow, double aLastUse, int aIdleSec);

    // Why the menu closes this frame (None: it stays open).
    enum class EClose
    {
        None,
        Toggle,       // its key pressed again
        Sent,         // a macro from it started sending (or is waiting for chat)
        MapChanged,
        FocusLost,    // the game isn't the window in front any more
        Idle,         // the idle timer ran out
        ClickOutside, // keep-open off: a click outside the menu
        Escape,       // Escape while the menu has focus
    };

    // A click or an Escape counts wherever it went: ImGui's own (a click on any ImGui window, an
    // Escape in a text box of ours) or one only our WndProc hook saw (Nexus gives ImGui a click or a
    // key only while ImGui wants it, so a click on the game world or an Escape with no text box
    // active never reaches ImGui: in-game check AM4 with 05e35d1). Neither is ever stopped.
    struct Facts
    {
        bool KeepOpen       = true;
        bool Toggled        = false;
        bool Sent           = false;
        bool MapChanged     = false;
        bool GameFocused    = true;
        bool IdleOver       = false;
        bool ClickedOutside = false;
        bool Escape         = false; // Escape pressed this frame
        bool HasFocus       = false; // the menu has focus (FocusAfter): only then does Escape close it
    };

    EClose Decide(const Facts& aFacts);

    // The menu's focus, ours (ImGui's never sees a click on the game world, so it would stay on the
    // menu): it opens without focus; a click in it gives it focus, a click anywhere else (the game,
    // the library, another window) takes it away.
    bool FocusAfter(bool aHadFocus, bool aClickedInside, bool aClickedOutside);
}
