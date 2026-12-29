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
    constexpr size_t kMaxFiles    = 200; // of the player's, in the list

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
    bool IsWav(const std::string& aFile); // whether a file's name ends in ".wav" (or ".WAV")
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

    // --- WAV files (untrusted: Windows' own may have been replaced) ----------------------------------------
    // Uncompressed PCM, 16 or 24 bit, mono or stereo. One outside the limits is refused, never cut.

    constexpr uint64_t kMaxFileBytes = 6 * 1024 * 1024;
    constexpr int      kMinRate      = 8000;
    constexpr int      kMaxRate      = 96000;
    constexpr int      kMaxSeconds   = 10;
    constexpr int      kMaxChunks    = 1000; // without it, empty ones could be a hundred thousand reads

    enum class EProblem : uint8_t
    {
        None,
        NotFound, // not on this PC
        CantOpen,
        TooBig,
        NotWav,
        Format,   // compressed, or neither 16 nor 24 bit
        Channels, // more than two
        Rate,
        TooLong,
        Damaged,  // or empty
        NameTooLong, // more than kMaxFileName: it couldn't be saved
        Network,  // the player's folder is on a network drive: nothing in it is looked at
        Newer,    // a newer version's sound
    };

    struct Check
    {
        EProblem Problem = EProblem::None;
        int      Seconds = 0; // TooLong: its length, rounded up
        bool Ok() const { return Problem == EProblem::None; }
    };

    struct Format
    {
        uint16_t Channels = 0;
        uint16_t Bits     = 0;
        uint32_t Rate     = 0;
        uint64_t DataAt   = 0; // where its samples begin in the file
        uint64_t Frames   = 0; // a frame is one sample for each channel
    };

    // Reads aBytes at aOffset; false when it can't give all of them.
    using ReadAt = std::function<bool(uint64_t aOffset, void* aOut, size_t aBytes)>;
    // Only the headers: whether a file can be played, without reading its samples.
    Check ReadFormat(const ReadAt& aRead, uint64_t aFileSize, Format& aOut);

    struct Wave
    {
        int                  Channels = 0;
        int                  Rate     = 0;
        std::vector<int16_t> Samples;
        double Seconds() const { return Rate > 0 && Channels > 0 ? static_cast<double>(Samples.size()) / Channels / Rate : 0.0; }
    };
    Check ReadWave(const std::vector<uint8_t>& aFile, Wave& aOut); // aOut only when it's Ok, and then never empty

    int16_t To16(int32_t a24);                       // a 24-bit sample, rounded
    int16_t AtVolume(int16_t aSample, int aPercent); // squared (50% is a quarter): about how loud it sounds
    void    SetVolume(Wave& aWave, int aPercent);

    std::string Why(const Check& aCheck); // one sentence (TR); empty when it's Ok

    // --- What's on this PC, and texts (TR, any thread) ------------------------------------------------------

    struct Entry
    {
        std::string Name;
        Check       State;
        std::string Key; // a file's: its name as List::Fold gives it
    };
    struct List // kWindows, Windows' sounds that are there, then the player's files (A to Z)
    {
        std::vector<Entry> Items;
        bool               More    = false; // there are more files than kMaxFiles
        bool               Network = false; // the player's folder is on a network drive: none of its files are here
        std::string (*Fold)(const std::string& aName) = nullptr; // upper and lower case alike, as Windows' file names are
        // A file's name is looked up as it's written first, then without regard to case.
        const Entry* Find(const std::string& aName) const;
    };

    // Whether aName can be played here; Ok while there's no list yet (null).
    Check StateOf(const std::string& aName, const List* aList);

    std::string Label(const std::string& aName);                    // "Chimes", "horn.wav", "from a newer version"
    std::string Title(const std::string& aName, const List* aList); // the same with "(not found)" or "(can't be used)"
    // A macro's own choice, for the import preview: "sound: Chimes", "no sound"; empty: as in General.
    std::string PreviewText(const Choice& aChoice, const List* aList);
}
