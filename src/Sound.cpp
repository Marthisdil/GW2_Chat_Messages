// SPDX-License-Identifier: LGPL-3.0-only
#include "Sound.h"

#include <algorithm>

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
            constexpr size_t kEnding = 4; // ".wav"
            if (aFile.size() <= kEnding || aFile.size() > kMaxFileName) return false;
            for (const char c : aFile)
            {
                const auto u = static_cast<unsigned char>(c);
                if (u < 0x20 || u == 0x7F || std::string("\\/:*?\"<>|").find(c) != std::string::npos) return false;
            }
            std::string ending = aFile.substr(aFile.size() - kEnding);
            for (char& c : ending)
                if (c >= 'A' && c <= 'Z') c = static_cast<char>(c - 'A' + 'a');
            std::string text = aFile;
            return ending == ".wav" && !ChatLine::RepairUtf8(text);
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
}
