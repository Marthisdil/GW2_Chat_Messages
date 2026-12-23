// SPDX-License-Identifier: LGPL-3.0-only
#pragma once

// The macro library window: folder tree (left) and details of the selected item (right).
// Owns the in-memory library and saves it (debounced) after every change.
// All functions run on the render thread.
namespace Ui
{
    constexpr const char* kMainWindowName = "Chat Messages";
    // The settings gear's texture (IDB_GEAR), loaded by AddonLoad; drawn by the library's toolbar.
    constexpr const char* kGearTextureId  = "ICON_CHATMSG_GEAR";

    // The special character picker: exactly its window's name, for GUI_RegisterCloseOnEscape.
    constexpr const char* kCharPickerWindowName = "###chatmsg_charpicker";

    void  Init();     // loads the library; call in AddonLoad before registering render callbacks
    void  Shutdown(); // saves pending changes; call in AddonUnload after deregistering renders

    void  Render();        // RT_Render
    void  RenderOptions(); // RT_OptionsRender (Nexus' addon options page)

    void  RenderQuickAccessMenu(); // QuickAccess_AddContextMenu callback: the library as nested menus
    void  ToggleQuickMenu();       // opens (at the mouse, or its remembered spot) or closes the quick menu window
    void  ToggleScreenButtons();   // shows or hides every on-screen button (its keybind, the Quick Access menu)
    void  ChainKey(int aDir);      // the "Chained macros: previous/next step" keybinds: -1 or +1, applied in the next frame

    void  ToggleMainWindow();
    void  ToggleSettingsWindow(); // our own Settings window: the options page's settings, one click away
    bool* MainWindowOpenFlag(); // for GUI_RegisterCloseOnEscape
    bool* CharPickerOpenFlag(); // the same, for the special character picker
}
