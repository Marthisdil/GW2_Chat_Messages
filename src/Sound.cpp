// SPDX-License-Identifier: LGPL-3.0-only
#include "Sound.h"

#include <algorithm>
#include <cstring>

#include <nlohmann/json.hpp>

#include "ChatLine.h"
#include "Localization.h"

using nlohmann::json;

namespace Sound
{
    namespace
    {
        bool ValidId(const std::string& aName)
        {
            return !aName.empty() && aName.size() <= kMaxIdLen && std::all_of(aName.begin(), aName.end(), [](char c) {
                return (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '_' || c == '-';
            });
        }

        // A plain file name: nothing that Windows reads as a folder, a drive, a stream or a wildcard.
        bool ValidFile(const std::string& aFile)
        {
            if (aFile.size() > kMaxFileName) return false;
            for (const char c : aFile)
            {
                const auto u = static_cast<unsigned char>(c);
                if (u < 0x20 || u == 0x7F || std::string("\\/:*?\"<>|").find(c) != std::string::npos) return false;
            }
            std::string text = aFile;
            return IsWav(aFile) && !ChatLine::RepairUtf8(text);
        }
    }

    const std::vector<WindowsSound>& WindowsSounds()
    {
        static const std::vector<WindowsSound> sounds = {
            {"chimes", TX("Chimes"), "chimes.wav"},
            {"ding", TX("Ding"), "ding.wav"},
            {"tada", TX("Tada"), "tada.wav"},
            {"notify", TX("Notify"), "notify.wav"},
            {"calendar", TX("Calendar"), "Windows Notify Calendar.wav"},
            {"message", TX("Message"), "Windows Notify Messaging.wav"},
            {"alarm", TX("Alarm"), "Alarm01.wav"},
            {"ring", TX("Ring"), "Ring06.wav"},
        };
        return sounds;
    }

    const WindowsSound* FindWindows(const std::string& aName)
    {
        for (const WindowsSound& s : WindowsSounds())
            if (aName == s.Id) return &s;
        return nullptr;
    }

    bool IsFile(const std::string& aName) { return aName.rfind(kFilePrefix, 0) == 0; }

    bool IsWav(const std::string& aFile)
    {
        constexpr size_t kEnding = 4; // ".wav"
        if (aFile.size() <= kEnding) return false;
        std::string ending = aFile.substr(aFile.size() - kEnding);
        for (char& c : ending)
            if (c >= 'A' && c <= 'Z') c = static_cast<char>(c - 'A' + 'a');
        return ending == ".wav";
    }

    bool ValidName(const std::string& aName)
    {
        if (IsFile(aName)) return ValidFile(aName.substr(std::string(kFilePrefix).size()));
        return ValidId(aName) && aName != kOff && aName != kDefault;
    }

    bool IsNewer(const std::string& aName)
    {
        return ValidName(aName) && !IsFile(aName) && aName != kWindows && !FindWindows(aName);
    }

    bool Same(const Choice& a, const Choice& b) { return a.Use == b.Use && (a.Use != EUse::On || a.Name == b.Name); }

    Choice FromJson(const json& aValue, bool& aProblem)
    {
        aProblem = false;
        if (aValue.is_string())
        {
            const std::string& name = aValue.get_ref<const std::string&>();
            if (name == kOff) return {EUse::Off, kDefault};
            if (name == kDefault || ValidName(name)) return {EUse::On, name};
        }
        aProblem = true;
        return {};
    }

    json ToJson(const Choice& aChoice)
    {
        switch (aChoice.Use)
        {
        case EUse::AsGeneral: break;
        case EUse::Off:       return kOff;
        case EUse::On:        return aChoice.Name;
        }
        return json();
    }

    General FromSettings(const json& aSettings)
    {
        General g;
        if (!aSettings.is_object()) return g;
        if (const auto on = aSettings.find(kOnSetting); on != aSettings.end() && on->is_boolean()) g.On = on->get<bool>();
        if (const auto name = aSettings.find(kNameSetting); name != aSettings.end() && name->is_string())
            if (const std::string& s = name->get_ref<const std::string&>(); ValidName(s)) g.Name = s;
        if (const auto volume = aSettings.find(kVolumeSetting); volume != aSettings.end() && volume->is_number_integer())
        {
            // Never narrowed before it's checked: a number too big for int64_t reads as unsigned.
            const bool fits = !volume->is_number_unsigned() || volume->get<uint64_t>() <= 100;
            if (const int64_t v = fits ? volume->get<int64_t>() : -1; v >= 0 && v <= 100) g.Volume = static_cast<int>(v);
        }
        return g;
    }

    std::string Resolve(const Choice& aChoice, const General& aGeneral)
    {
        if (aGeneral.Volume <= 0 || aChoice.Use == EUse::Off) return {};
        if (aChoice.Use == EUse::AsGeneral) return aGeneral.On ? aGeneral.Name : std::string();
        return aChoice.Name == kDefault ? aGeneral.Name : aChoice.Name;
    }

    bool Spacing::Allow(double aNow)
    {
        if (aNow >= m_Last && aNow - m_Last < 1.0) return false;
        m_Last = aNow;
        return true;
    }

    // --- WAV files ----------------------------------------------------------------------------------

    namespace
    {
        uint16_t Get16(const uint8_t* p) { return static_cast<uint16_t>(p[0] | (p[1] << 8)); }
        uint32_t Get32(const uint8_t* p) { return Get16(p) | (static_cast<uint32_t>(Get16(p + 2)) << 16); }

        constexpr size_t kFmtBytes        = 16; // the least a "fmt " chunk has
        constexpr size_t kExtensibleBytes = 40;

        // Whether a "fmt " chunk (aSize bytes, at least kFmtBytes) is one this plays.
        EProblem ReadFmt(const uint8_t* aFmt, size_t aSize, Format& aOut)
        {
            uint16_t tag = Get16(aFmt);
            if (tag == 0xFFFE) // extensible: the real tag begins its subtype, and the rest of that never changes
            {
                static const uint8_t kRest[14] = {0, 0, 0, 0, 0x10, 0, 0x80, 0, 0, 0xAA, 0, 0x38, 0x9B, 0x71};
                if (aSize < kExtensibleBytes) return EProblem::Damaged;
                tag = std::memcmp(aFmt + 26, kRest, sizeof(kRest)) == 0 ? Get16(aFmt + 24) : uint16_t{0};
            }
            aOut.Channels = Get16(aFmt + 2);
            aOut.Rate     = Get32(aFmt + 4);
            aOut.Bits     = Get16(aFmt + 14);
            if (tag != 1 || (aOut.Bits != 16 && aOut.Bits != 24)) return EProblem::Format;
            if (aOut.Channels > 2) return EProblem::Channels;
            if (aOut.Rate < static_cast<uint32_t>(kMinRate) || aOut.Rate > static_cast<uint32_t>(kMaxRate)) return EProblem::Rate;
            if (aOut.Channels == 0 || Get16(aFmt + 12) != aOut.Channels * (aOut.Bits / 8)) return EProblem::Damaged;
            return EProblem::None;
        }
    }

    Check ReadFormat(const ReadAt& aRead, uint64_t aFileSize, Format& aOut)
    {
        aOut = {};
        if (aFileSize > kMaxFileBytes) return {EProblem::TooBig};
        if (aFileSize == 0) return {EProblem::Damaged};
        uint8_t head[12];
        if (aFileSize < sizeof(head)) return {EProblem::NotWav};
        if (!aRead(0, head, sizeof(head))) return {EProblem::CantOpen};
        if (std::memcmp(head, "RIFF", 4) != 0 || std::memcmp(head + 8, "WAVE", 4) != 0) return {EProblem::NotWav};

        // Positions are 64 bit and the file is small, so no size in it can overflow one. Every size is
        // checked against the bytes there are, never against what RIFF says.
        bool     known = false;
        uint64_t at    = sizeof(head);
        for (int n = 0; n < kMaxChunks && at + 8 <= aFileSize; n++)
        {
            uint8_t chunk[8];
            if (!aRead(at, chunk, sizeof(chunk))) return {EProblem::CantOpen};
            const uint64_t size = Get32(chunk + 4), body = at + sizeof(chunk), left = aFileSize - body;
            if (!known && std::memcmp(chunk, "fmt ", 4) == 0)
            {
                uint8_t fmt[kExtensibleBytes] = {};
                const auto have = static_cast<size_t>(std::min<uint64_t>({size, left, sizeof(fmt)}));
                if (have < kFmtBytes) return {EProblem::Damaged};
                if (!aRead(body, fmt, have)) return {EProblem::CantOpen};
                if (const EProblem p = ReadFmt(fmt, have, aOut); p != EProblem::None) return {p};
                known = true;
            }
            else if (std::memcmp(chunk, "data", 4) == 0)
            {
                if (!known) return {EProblem::Damaged};
                aOut.DataAt = body;
                aOut.Frames = std::min(size, left) / (aOut.Channels * (aOut.Bits / 8u)); // up to the end when it says more
                if (aOut.Frames == 0) return {EProblem::Damaged};
                if (aOut.Frames > uint64_t{aOut.Rate} * kMaxSeconds)
                    return {EProblem::TooLong, static_cast<int>((aOut.Frames + aOut.Rate - 1) / aOut.Rate)};
                return {};
            }
            at = body + size + (size & 1); // chunks begin on even positions
        }
        return {EProblem::Damaged};
    }

    Check ReadWave(const std::vector<uint8_t>& aFile, Wave& aOut)
    {
        Format f;
        const Check check = ReadFormat(
            [&aFile](uint64_t aOffset, void* aTo, size_t aBytes) {
                if (aOffset > aFile.size() || aBytes > aFile.size() - aOffset) return false;
                std::memcpy(aTo, aFile.data() + aOffset, aBytes);
                return true;
            },
            aFile.size(), f);
        if (!check.Ok()) return check;
        aOut.Channels = f.Channels;
        aOut.Rate     = static_cast<int>(f.Rate);
        aOut.Samples.resize(static_cast<size_t>(f.Frames) * f.Channels);
        const uint8_t* p = aFile.data() + f.DataAt;
        for (int16_t& s : aOut.Samples)
        {
            if (f.Bits == 16) s = static_cast<int16_t>(Get16(p));
            else
            {
                const int32_t v = p[0] | (p[1] << 8) | (p[2] << 16);
                s = To16(v >= 0x800000 ? v - 0x1000000 : v);
            }
            p += f.Bits / 8;
        }
        return {};
    }

    int16_t To16(int32_t a24)
    {
        const int32_t up = a24 + 128; // then divided by 256 and rounded down: the nearest
        return static_cast<int16_t>(std::clamp(up >= 0 ? up / 256 : -((255 - up) / 256), -32768, 32767));
    }

    int16_t AtVolume(int16_t aSample, int aPercent)
    {
        const int     percent = std::clamp(aPercent, 0, 100);
        const int32_t scaled  = aSample * percent * percent; // at most 32768 * 10000
        return static_cast<int16_t>((scaled + (scaled < 0 ? -5000 : 5000)) / 10000);
    }

    void SetVolume(Wave& aWave, int aPercent)
    {
        if (aPercent >= 100) return;
        for (int16_t& s : aWave.Samples) s = AtVolume(s, aPercent);
    }

    std::string Why(const Check& aCheck)
    {
        switch (aCheck.Problem)
        {
        case EProblem::None:     break;
        case EProblem::NotFound: return TR("This sound isn't on this PC.");
        case EProblem::CantOpen: return TR("The file can't be opened.");
        case EProblem::TooBig:   return TR("It's bigger than 6 MB.");
        case EProblem::NotWav:   return TR("It isn't a WAV file.");
        case EProblem::Format:   return TR("It's compressed, or has a bit depth the addon can't play. It has to be uncompressed (PCM), 16 or 24 bit.");
        case EProblem::Channels: return TR("It has more than two channels. It has to be mono or stereo.");
        case EProblem::Rate:     return TR("Its sample rate has to be from 8,000 to 96,000 Hz.");
        case EProblem::TooLong:  return Localization::Fmt(TR("It's %d seconds long. The limit is 10."), aCheck.Seconds);
        case EProblem::Damaged:  return TR("It's empty or damaged.");
        case EProblem::NameTooLong: return TR("The file's name is too long.");
        case EProblem::Network:  return TR("The sounds folder is on a network drive. The addon only plays your own sounds from a drive of this PC.");
        case EProblem::Newer:    return TR("It's from a newer version of the addon.");
        }
        return {};
    }

    // --- What's on this PC, and texts -----------------------------------------------------------------

    const Entry* List::Find(const std::string& aName) const
    {
        for (const Entry& e : Items)
            if (e.Name == aName) return &e;
        if (!Fold || !IsFile(aName)) return nullptr;
        const std::string key = Fold(aName);
        for (const Entry& e : Items)
            if (!e.Key.empty() && e.Key == key) return &e;
        return nullptr;
    }

    Check StateOf(const std::string& aName, const List* aList)
    {
        if (IsNewer(aName)) return {EProblem::Newer};
        if (!aList || aName == kWindows) return {};
        if (const Entry* e = aList->Find(aName)) return e->State;
        return {aList->Network && IsFile(aName) ? EProblem::Network : EProblem::NotFound};
    }

    std::string Label(const std::string& aName)
    {
        if (IsFile(aName)) return aName.substr(std::string(kFilePrefix).size());
        if (aName == kWindows) return TR("Windows' default sound");
        if (const WindowsSound* s = FindWindows(aName)) return Localization::Translate(s->Label);
        return TR("from a newer version");
    }

    std::string Title(const std::string& aName, const List* aList)
    {
        const Check state = StateOf(aName, aList);
        if (state.Ok() || state.Problem == EProblem::Newer) return Label(aName);
        return Localization::Fmt(state.Problem == EProblem::NotFound ? TR("%s (not found)") : TR("%s (can't be used)"), Label(aName).c_str());
    }

    std::string PreviewText(const Choice& aChoice, const List* aList)
    {
        if (aChoice.Use == EUse::AsGeneral) return {};
        if (aChoice.Use == EUse::Off) return TR("no sound");
        if (aChoice.Name == kDefault) return TR("sound: Default");
        const EProblem problem = StateOf(aChoice.Name, aList).Problem;
        if (problem == EProblem::NotFound || problem == EProblem::Network)
            return Localization::Fmt(TR("sound: %s, not on this PC"), Label(aChoice.Name).c_str());
        return Localization::Fmt(TR("sound: %s"), Label(aChoice.Name).c_str());
    }
}
