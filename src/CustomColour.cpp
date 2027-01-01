// SPDX-License-Identifier: LGPL-3.0-only
#include "CustomColour.h"

#include <algorithm>
#include <cmath>

#include <nlohmann/json.hpp>

namespace CustomColour
{
    namespace
    {
        constexpr const char* kPrefix    = "rgb-";
        constexpr size_t      kPrefixLen = 4;

        // 0..15, or -1. Character by character: strtoul would take signs, spaces and "0x".
        int Digit(char aCh)
        {
            if (aCh >= '0' && aCh <= '9') return aCh - '0';
            if (aCh >= 'a' && aCh <= 'f') return aCh - 'a' + 10;
            if (aCh >= 'A' && aCh <= 'F') return aCh - 'A' + 10;
            return -1;
        }

        // Six digits, or three that each count twice ("3AF": "33AAFF").
        bool ReadDigits(const char* aText, size_t aCount, Rgb& aOut)
        {
            if (aCount != 6 && aCount != 3) return false;
            int parts[3] = {};
            for (size_t i = 0; i < 3; i++)
            {
                const int high = Digit(aText[aCount == 6 ? i * 2 : i]);
                const int low  = aCount == 6 ? Digit(aText[i * 2 + 1]) : high;
                if (high < 0 || low < 0) return false;
                parts[i] = high * 16 + low;
            }
            aOut = {static_cast<uint8_t>(parts[0]), static_cast<uint8_t>(parts[1]), static_cast<uint8_t>(parts[2])};
            return true;
        }

        std::string Digits(const Rgb& aColour, const char* aAlphabet)
        {
            std::string out;
            for (const uint8_t part : {aColour.R, aColour.G, aColour.B})
            {
                out += aAlphabet[part >> 4];
                out += aAlphabet[part & 15];
            }
            return out;
        }

        // 0..1; what isn't a number is 0.
        float Unit(float aValue) { return aValue > 0.0f ? std::min(aValue, 1.0f) : 0.0f; }

        uint8_t Byte(float aUnit) { return static_cast<uint8_t>(std::lround(Unit(aUnit) * 255.0f)); }
    }

    // --- Keys and codes -----------------------------------------------------------------------------

    std::string KeyOf(const Rgb& aColour) { return kPrefix + Digits(aColour, "0123456789abcdef"); }

    bool FromKey(const std::string& aKey, Rgb& aOut)
    {
        if (aKey.size() != kPrefixLen + 6 || aKey.compare(0, kPrefixLen, kPrefix) != 0) return false;
        // Only one way to write a colour, so two keys are the same colour only when they're equal.
        for (size_t i = kPrefixLen; i < aKey.size(); i++)
            if (aKey[i] >= 'A' && aKey[i] <= 'F') return false;
        return ReadDigits(aKey.data() + kPrefixLen, 6, aOut);
    }

    std::string HexOf(const Rgb& aColour) { return "#" + Digits(aColour, "0123456789ABCDEF"); }

    bool FromHex(const std::string& aText, bool aFinished, Rgb& aOut)
    {
        size_t first = aText.find_first_not_of(" \t");
        if (first == std::string::npos) return false;
        const size_t end = aText.find_last_not_of(" \t") + 1;
        if (aText[first] == '#') first++;
        const size_t count = end - first;
        if (count == 3 && !aFinished) return false;
        return ReadDigits(aText.data() + first, count, aOut);
    }

    Rgb FromUnit(float aR, float aG, float aB) { return {Byte(aR), Byte(aG), Byte(aB)}; }

    Hsv ToHsv(const Rgb& aColour)
    {
        const float r = static_cast<float>(aColour.R) / 255.0f, g = static_cast<float>(aColour.G) / 255.0f, b = static_cast<float>(aColour.B) / 255.0f;
        const float high = std::max({r, g, b}), range = high - std::min({r, g, b});
        Hsv out;
        out.V = high;
        if (range <= 0.0f) return out; // grey: no hue, no saturation
        out.S = range / high;
        float sixth = 0.0f;
        if (high == r)      sixth = (g - b) / range;
        else if (high == g) sixth = 2.0f + (b - r) / range;
        else                sixth = 4.0f + (r - g) / range;
        out.H = (sixth < 0.0f ? sixth + 6.0f : sixth) / 6.0f;
        return out;
    }

    Rgb ToRgb(const Hsv& aColour)
    {
        const float h = Unit(aColour.H) * 6.0f, s = Unit(aColour.S), v = Unit(aColour.V);
        const int   sector = static_cast<int>(h) % 6; // 360 degrees is 0
        const float part   = h - std::floor(h);
        const float low = v * (1.0f - s), down = v * (1.0f - s * part), up = v * (1.0f - s * (1.0f - part));
        float r = v, g = up, b = low; // red to yellow
        switch (sector)
        {
            case 1: r = down; g = v;    b = low;  break;
            case 2: r = low;  g = v;    b = up;   break;
            case 3: r = low;  g = down; b = v;    break;
            case 4: r = up;   g = low;  b = v;    break;
            case 5: r = v;    g = low;  b = down; break;
            default: break;
        }
        return FromUnit(r, g, b);
    }

    // --- Contrast -----------------------------------------------------------------------------------

    float Luminance(float aR, float aG, float aB)
    {
        const auto linear = [](float v) { return v <= 0.03928f ? v / 12.92f : std::pow((v + 0.055f) / 1.055f, 2.4f); };
        return 0.2126f * linear(aR) + 0.7152f * linear(aG) + 0.0722f * linear(aB);
    }

    float Contrast(float aLuminance, float aOther)
    {
        return (std::max(aLuminance, aOther) + 0.05f) / (std::min(aLuminance, aOther) + 0.05f);
    }

    // --- The open picker ----------------------------------------------------------------------------

    void Draft::Start(const std::string& aKey, const Rgb& aShown)
    {
        m_StartKey = m_Key = aKey;
        m_Before = m_Now = aShown;
        m_Hsv = ToHsv(aShown);
    }

    void Draft::TakeBytes(const Rgb& aColour)
    {
        if (aColour == m_Now) return;
        m_Now = aColour;
        m_Key = aColour == m_Before ? m_StartKey : KeyOf(aColour); // the first colour again: as if nothing was picked
    }

    void Draft::SetRgb(const Rgb& aColour)
    {
        if (aColour == m_Now) return;
        Hsv hsv = ToHsv(aColour);
        if (hsv.S <= 0.0f) hsv.H = m_Hsv.H; // grey
        if (hsv.V <= 0.0f) hsv.S = m_Hsv.S; // black
        m_Hsv = hsv;
        TakeBytes(aColour);
    }

    void Draft::SetHsv(const Hsv& aColour)
    {
        m_Hsv = {Unit(aColour.H), Unit(aColour.S), Unit(aColour.V)};
        TakeBytes(ToRgb(m_Hsv));
    }

    void Draft::SetRgbPart(int aPart, int aValue)
    {
        Rgb           colour = m_Now;
        const uint8_t value  = static_cast<uint8_t>(std::clamp(aValue, 0, 255));
        (aPart == 0 ? colour.R : aPart == 1 ? colour.G : colour.B) = value;
        SetRgb(colour);
    }

    void Draft::SetHsvPart(int aPart, int aValue)
    {
        const int top    = aPart == 0 ? 360 : 100;
        Hsv       colour = m_Hsv;
        (aPart == 0 ? colour.H : aPart == 1 ? colour.S : colour.V) = static_cast<float>(std::clamp(aValue, 0, top)) / static_cast<float>(top);
        SetHsv(colour);
    }

    void Draft::UseBefore()
    {
        const std::string key = m_StartKey;
        Start(key, m_Before);
    }

    // --- The recent colours -------------------------------------------------------------------------

    void Recent::Picked(const std::string& aKey)
    {
        Rgb colour;
        if (!FromKey(aKey, colour)) return;
        const std::string key = aKey; // it may be one of ours
        m_Keys.erase(std::remove(m_Keys.begin(), m_Keys.end(), key), m_Keys.end());
        m_Keys.insert(m_Keys.begin(), key);
        if (m_Keys.size() > kMaxRecent) m_Keys.resize(kMaxRecent);
    }

    void Recent::FromJson(const nlohmann::json& aJson)
    {
        m_Keys.clear();
        if (!aJson.is_array()) return;
        constexpr size_t kMaxLooked = 100; // the rest of a long list isn't ours
        size_t looked = 0;
        for (const nlohmann::json& j : aJson)
        {
            if (m_Keys.size() >= kMaxRecent || ++looked > kMaxLooked) break;
            if (!j.is_string()) continue;
            const std::string& key = j.get_ref<const std::string&>();
            Rgb colour;
            if (FromKey(key, colour) && std::find(m_Keys.begin(), m_Keys.end(), key) == m_Keys.end()) m_Keys.push_back(key);
        }
    }

    nlohmann::json Recent::ToJson() const { return m_Keys; }
}
