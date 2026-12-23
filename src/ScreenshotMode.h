// SPDX-License-Identifier: LGPL-3.0-only
#pragma once

// The screenshot mode's rules (docs/design.md, "Screenshot mode"): a demo library and settings of
// its own in <addon>\demo\, so the wiki's pictures can be set up quickly and look alike, while the
// player's own macros.json and settings.json are never opened for writing. Like the test
// checklists, it's only in builds made on the owner's PC (CHATMSG_PERF_RECORDER), plus the unit
// tests (CHATMSG_UNIT_TESTS): no published release has it. English only: it's a tool.
//
// This module decides which folder a start uses (the switch, saved in <addon>\screenshot_mode.json),
// what a demo run may write, and what's in the demo library and in each group's set-up. Storage
// does the file work and Ui.cpp the windows. No Nexus or ImGui dependency. Tested by
// tests/ScreenshotModeTests.cpp, which also reads the real docs/screenshots.md, so a renamed or
// new group there fails the tests.

#if defined(CHATMSG_PERF_RECORDER) || defined(CHATMSG_UNIT_TESTS)

#include <cstddef>
#include <cstdint>
#include <ctime>
#include <filesystem>
#include <string>
#include <vector>

#include <nlohmann/json.hpp>

#include "MacroTree.h"

namespace ScreenshotMode
{
    // In the DLL's text, so tools\check_no_recorder.ps1 can tell a build has the mode. Keep it the
    // same as in that script.
    extern const char kMarker[];

    constexpr const char* kDemoFolder = "demo";                 // in the addon folder
    constexpr const char* kSwitchFile = "screenshot_mode.json"; // in the addon folder, never in demo
    constexpr int         kFormat     = 1;
    constexpr size_t      kMaxSwitchFile = 64 * 1024;           // a bigger file counts as no switch

    // --- The switch ----------------------------------------------------------------------------

    enum class EMode
    {
        Off,     // the player's own library (no file)
        On,      // the next start uses the demo folder
        Running, // a demo run is going on. Still there at a start: that run never ended cleanly
        Back,    // the player's own library, and their windows still have to be put back
    };

    // Where one of our windows was before the mode, in whole screen pixels. Known is false for a
    // window ImGui had no place for.
    struct Place
    {
        std::string Window; // its ImGui name (Windows())
        bool        Known = false;
        int X = 0, Y = 0, W = 0, H = 0;
    };

    struct Switch
    {
        EMode              Mode = EMode::Off;
        std::vector<Place> Places;
    };

    // The file's text. Anything that isn't a switch of this format is Off: the player's own library.
    Switch      ParseSwitch(const std::string& aText);
    std::string SwitchText(const Switch& aSwitch);

    enum class ENote
    {
        None,
        NotEnded, // the last demo run didn't end cleanly (a crash)
        NoDemo,   // the demo folder is missing or can't be read
        NoSwitch, // the switch couldn't be written, so a crash couldn't have been told
    };

    // What a start does. aDemoUsable: DemoUsable said so (only asked when the mode is On).
    // Only On with a usable demo folder uses it; everything else is the player's own library.
    struct Start
    {
        bool  UseDemo = false;
        EMode Next    = EMode::Off; // the mode from here on (Running: written before the folder is used)
        ENote Note    = ENote::None;
    };
    Start Decide(EMode aSaved, bool aDemoUsable);
    // The mode a clean unload leaves: a demo run goes on at the next start unless Back was asked for.
    EMode AfterUnload(EMode aMode);

    // Whether the demo folder's two files (their texts) are a library this build may edit and a
    // settings file.
    bool DemoUsable(const std::string& aLibrary, const std::string& aSettings);

    // Whether a demo run may write aTarget. aHome: the real addon folder. Inside it only the demo
    // folder, the checklists' two files and the switch; so macros.json, settings.json and anything
    // else of the player's is refused whichever code asks. Outside it: yes (a file picked by hand).
    bool MayWrite(const std::filesystem::path& aHome, const std::filesystem::path& aTarget);

    // --- Windows -------------------------------------------------------------------------------

    // Our windows whose places are put back, with their first size at the default text size (for
    // one ImGui had no place for; 0: it's left alone).
    struct Window
    {
        const char* Name;
        float       W, H;
    };
    const std::vector<Window>& Windows();

    constexpr const char* kLibraryWindow  = "Chat Messages"; // Ui::kMainWindowName
    constexpr const char* kSettingsWindow = "###chatmsg_settings";
    constexpr const char* kExportWindow   = "###chatmsg_export";
    constexpr const char* kImportWindow   = "###chatmsg_import";
    constexpr const char* kMoveToWindow   = "###chatmsg_moveto";
    constexpr const char* kSendLogWindow  = "###chatmsg_sendlog";
    constexpr const char* kReportWindow   = "###chatmsg_reportform";

    // A place designed at the default text size, scaled to the text size and kept on the screen.
    struct Box
    {
        float X = 0.0f, Y = 0.0f, W = 0.0f, H = 0.0f;
    };
    Box Fit(const Box& aDesign, float aScale, float aScreenW, float aScreenH);

    // --- The groups' set-ups -------------------------------------------------------------------

    struct WindowSetup
    {
        const char* Name = nullptr;
        Box         At;           // at the default text size
        bool        Open = false; // the library and settings windows only; the others open by hand
    };

    struct GroupSetup
    {
        const char* Title;    // the group's heading in docs/screenshots.md ("2. The library window")
        bool        Advanced; // the Advanced options box
        const char* Language; // "en", or "de" for group 9
        const char* ByHand;   // what's left to do by hand
        std::vector<WindowSetup> Windows;
    };

    const std::vector<GroupSetup>& Groups();
    // By the whole title, so a list whose groups were renumbered never gets the wrong set-up.
    const GroupSetup* FindGroup(const std::string& aTitle);
    // The groups the owner takes entirely by hand (sending in game, Pie UI).
    bool ByHandGroup(const std::string& aTitle);

    // A group's library, made new each time, and the settings that go with it.
    struct Demo // NOLINT(bugprone-exception-escape): SEC-030, accepted (MSVC set move allocates)
    {
        MacroTree::Tree Library;
        uint64_t        Selected = 0; // the macro or folder shown in the editor (0: none)
        std::string     LinkFile;     // the linked macro's file, in demo\links ("" if none)
        std::string     LinkText;     // what to write in it
        nlohmann::json  Settings;     // every setting a set-up decides; the same keys for each group
    };
    // Texts from Examples follow the active language, so call it once the group's is in use.
    Demo Build(const GroupSetup& aGroup, float aScreenW, float aScreenH, std::time_t aNow);

    // aNow with a set-up's settings put over it (the others are kept: the lists' folder, say).
    nlohmann::json SettingsOver(nlohmann::json aNow, const nlohmann::json& aSetup);

    // The backups shown on the Restore tab (group 8): file names for three backups and a safety copy.
    std::vector<std::string> BackupNames(std::time_t aNow);
    bool WantsBackups(const GroupSetup& aGroup);
    // Group 1: What's new opens once the welcome is answered.
    bool WantsNotes(const GroupSetup& aGroup);
}

#endif
