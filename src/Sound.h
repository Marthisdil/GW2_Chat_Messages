// SPDX-License-Identifier: LGPL-3.0-only
#pragma once

// The sounds of scheduled macros (docs/design.md, "Sounds for scheduled macros"): the names a sound is saved
// under, a macro's own choice and General's default, which sound plays, the reader for WAV files (an untrusted
// input) and the volume. A name is never a path: Windows' sounds come from a fixed table, and a player's file is
// only looked up in a list that was made first. Nothing here sends anything.
// No Nexus, ImGui or windows.h dependency. Tested by tests/SoundTests.cpp. src/SoundPlayer.* plays them.

#include <cstddef>
#include <cstdint>
#include <functional>
#include <string>
#include <vector>

#include <nlohmann/json_fwd.hpp>

namespace Sound
{
    // --- Names ------------------------------------------------------------------------------------
    // "windows" (the default sound set in Windows), one of WindowsSounds, a newer version's id, or
    // "file:" and the name of one of the player's files. These never change: they're in saved files.

    constexpr const char* kField      = "sound";   // in a macro's "schedule"
    constexpr const char* kOff        = "off";     // a choice, not a sound
    constexpr const char* kDefault    = "default"; // General's sound; a choice, not a sound
    constexpr const char* kWindows    = "windows";
    constexpr const char* kFilePrefix = "file:";

    constexpr size_t kMaxIdLen    = 32;
    constexpr size_t kMaxFileName = 120; // bytes

    struct WindowsSound
    {
        const char* Id;
        const char* Label; // a TX text
        const char* File;  // in Windows' Media folder
    };
    const std::vector<WindowsSound>& WindowsSounds();
    const WindowsSound* FindWindows(const std::string& aName); // null when it's none of them

    // Whether aName can be a sound's: never "off" or "default".
    bool ValidName(const std::string& aName);
    bool IsFile(const std::string& aName);
    bool IsNewer(const std::string& aName); // an id this version doesn't know

    // --- A macro's own choice -----------------------------------------------------------------------

    enum class EUse : uint8_t
    {
        AsGeneral, // whatever General says
        On,        // Name, also when General's is off
        Off,       // none, also when General's is on
    };

    struct Choice
    {
        EUse        Use  = EUse::AsGeneral;
        std::string Name = kDefault; // On: a sound, or kDefault. Off: the one picked before, in memory only
    };

    bool Same(const Choice& aA, const Choice& aB); // as they're saved

    // Reads the field (untrusted). Anything that isn't one gives AsGeneral with aProblem.
    Choice FromJson(const nlohmann::json& aValue, bool& aProblem);
    nlohmann::json ToJson(const Choice& aChoice); // null for AsGeneral: the field is left out

    // --- General's settings (settings.json) ----------------------------------------------------------

    constexpr const char* kOnSetting     = "scheduled_sound"; // "Play a sound when a scheduled macro is due" (false when missing)
    constexpr const char* kNameSetting   = "scheduled_sound_name";
    constexpr const char* kVolumeSetting = "scheduled_sound_volume";

    struct General
    {
        bool        On     = false;
        std::string Name   = kWindows;
        int         Volume = 100; // percent
    };
    General FromSettings(const nlohmann::json& aSettings); // anything wrong is its default

    // The sound a box plays when it becomes ready or due; empty: none.
    std::string Resolve(const Choice& aChoice, const General& aGeneral);

    // Boxes that become due together make one sound: false within a second of the last one it allowed.
    class Spacing
    {
    public:
        bool Allow(double aNow);

    private:
        double m_Last = -1.0e9;
    };
}
