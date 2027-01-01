// SPDX-License-Identifier: LGPL-3.0-only
#pragma once
// Custom colours (docs/design.md, "Custom colours"): any colour for a folder, chain, schedule chain or
// button box square, saved as a key of its own ("rgb-3fa9f5") in the fields that hold a palette key
// (FolderColours). Here are the keys, the typed codes, the contrast of two colours, the colour in the
// open picker (Draft) and the recent colours. Ui.cpp draws the picker.
// No Nexus or ImGui dependency. Tested by tests/CustomColourTests.cpp.

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

#include <nlohmann/json_fwd.hpp>

namespace CustomColour
{
    struct Rgb
    {
        uint8_t R = 0, G = 0, B = 0;
        bool operator==(const Rgb& aOther) const { return R == aOther.R && G == aOther.G && B == aOther.B; }
        bool operator!=(const Rgb& aOther) const { return !(*this == aOther); }
    };
    struct Hsv { float H = 0.0f, S = 0.0f, V = 0.0f; }; // each 0..1

    // --- Keys and codes -----------------------------------------------------------------------------

    // "rgb-" and exactly six of 0-9a-f. Saved: never change the form. No palette key starts with "rgb-".
    std::string KeyOf(const Rgb& aColour);
    bool        FromKey(const std::string& aKey, Rgb& aOut); // untrusted; false: aOut is left alone

    std::string HexOf(const Rgb& aColour); // "#3FA9F5"
    // What the player typed: "#3FA9F5" or "3fa9f5", spaces around it. The short "#3AF" counts only when
    // aFinished (Enter, or the box was left), as it's also the start of a long one. False: aOut is left alone.
    bool        FromHex(const std::string& aText, bool aFinished, Rgb& aOut);

    Rgb FromUnit(float aR, float aG, float aB); // from 0..1 each; rounded, out of range is clamped
    Hsv ToHsv(const Rgb& aColour);
    Rgb ToRgb(const Hsv& aColour); // rounded; out of range is clamped

    // --- Contrast -----------------------------------------------------------------------------------

    constexpr float kReadable = 3.0f; // a name with less contrast gets the "hard to read" line
    float Luminance(float aR, float aG, float aB);  // WCAG's, 0..1 in and out
    float Contrast(float aLuminance, float aOther); // 1..21, in either order

    // --- The open picker ----------------------------------------------------------------------------

    // The colour in an open picker. Nothing is saved from it until the picker closes. It keeps the exact
    // bytes that were typed, and a hue and saturation of its own, which grey and black don't have.
    class Draft
    {
    public:
        void Start(const std::string& aKey, const Rgb& aShown); // the saved key ("": the default) and how it looks now
        void SetRgb(const Rgb& aColour);        // the same colour as now: no change
        void SetHsv(const Hsv& aColour);        // from the wheel; the same as now: no change
        void SetRgbPart(int aPart, int aValue); // 0 R, 1 G, 2 B; clamped to 0..255
        void SetHsvPart(int aPart, int aValue); // 0 H (0..360), 1 S, 2 V (0..100); clamped; the other two stay exact
        void UseBefore();

        const Rgb& Now() const { return m_Now; }
        const Rgb& Before() const { return m_Before; }
        const Hsv& NowHsv() const { return m_Hsv; }
        const std::string& Key() const { return m_Key; }     // what to save: the key it started with while it's the first colour
        bool Changed() const { return m_Key != m_StartKey; } // false: there's nothing to save

    private:
        void TakeBytes(const Rgb& aColour); // and the key, when they're other ones

        std::string m_StartKey, m_Key;
        Rgb         m_Before, m_Now;
        Hsv         m_Hsv;
    };

    // --- The recent colours -------------------------------------------------------------------------

    constexpr const char* kRecentSetting = "recent_colours"; // settings.json; never exported
    constexpr size_t      kMaxRecent     = 8;

    class Recent
    {
    public:
        void Picked(const std::string& aKey); // to the front, once; not a custom key: ignored
        const std::vector<std::string>& Keys() const { return m_Keys; } // newest first

        void FromJson(const nlohmann::json& aJson); // untrusted: what isn't a custom key, or repeats one, is skipped
        nlohmann::json ToJson() const;

    private:
        std::vector<std::string> m_Keys;
    };
}
