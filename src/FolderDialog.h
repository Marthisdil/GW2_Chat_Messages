// SPDX-License-Identifier: LGPL-3.0-only
#pragma once

// The standard Windows "choose a folder" dialog, for the test checklists' folder (docs/design.md,
// "Test checklists"). Only in builds made on the owner's PC (CHATMSG_PERF_RECORDER), like the
// checklists: no published release has it (tools\check_no_recorder.ps1 looks for its marker).
//
// The dialog runs on a thread of its own and has no owner window: an owner in the game would be
// disabled while it's open and would share its input with the dialog's thread. The game sees it
// as any other window coming to the front. The render thread only starts it and asks
// whether it has ended (no waiting); the dialog's thread never calls Nexus, ImGui or the addon's other modules.

#ifdef CHATMSG_PERF_RECORDER

#include <string>

namespace FolderDialog
{
    // In the DLL's text, so tools\check_no_recorder.ps1 can tell a build has the dialog.
    // Keep it the same as in that script.
    extern const char kMarker[];

    // Opens the dialog in aStartIn ("" or a folder that's gone: Windows' own choice). False if it
    // couldn't be started, or one is open already. Render thread.
    bool Open(const std::string& aTitle, const std::string& aStartIn);
    bool IsOpen();
    void ToFront(); // the open dialog in front of the game again

    enum class EResult { None, Picked, Cancelled, Failed };
    // How the last dialog ended, once: None while it's open or after it was taken. aFolder: the
    // folder picked; aError: Windows' error code as text ("0x80004005"). Render thread.
    EResult Take(std::string& aFolder, std::string& aError);

    // Unload: closes an open dialog and waits for its thread (at most 5 s; then the DLL stays
    // loaded until the game closes, so the thread's code never goes away under it).
    void Shutdown();
}

#endif
