// SPDX-License-Identifier: LGPL-3.0-only
#pragma once

// Reading the ids, numbers and places the on-screen buttons and the button boxes keep in
// settings.json (OnScreenButtons.cpp, ButtonBoxes.cpp). Untrusted: a wrong value never throws, it
// gives the default. No Nexus or ImGui dependency. Tested through both lists' tests.

#include <cmath>
#include <cstdint>
#include <cstdio>
#include <string>

#include <nlohmann/json.hpp>

#include "QuickWindow.h"

namespace SavedPlace
{
    constexpr double kMaxCoord = 1.0e6; // a saved number beyond this is no screen position

    // 16 hex digits, not all 0.
    inline bool ParseId(const std::string& s, uint64_t& aOut)
    {
        if (s.size() != 16) return false;
        uint64_t v = 0;
        for (char c : s)
        {
            int d;
            if (c >= '0' && c <= '9') d = c - '0';
            else if (c >= 'a' && c <= 'f') d = c - 'a' + 10;
            else if (c >= 'A' && c <= 'F') d = c - 'A' + 10;
            else return false;
            v = (v << 4) | static_cast<uint64_t>(d);
        }
        if (v == 0) return false;
        aOut = v;
        return true;
    }

    // aObj's "id"; aObj must be an object.
    inline bool ReadId(const nlohmann::json& aObj, uint64_t& aOut)
    {
        const auto it = aObj.find("id");
        return it != aObj.end() && it->is_string() && ParseId(it->get_ref<const std::string&>(), aOut);
    }

    inline std::string IdText(uint64_t aId)
    {
        char buf[17];
        std::snprintf(buf, sizeof(buf), "%016llx", static_cast<unsigned long long>(aId));
        return buf;
    }

    inline bool ReadNumber(const nlohmann::json& aObj, const char* aKey, float& aOut)
    {
        const auto it = aObj.find(aKey);
        if (it == aObj.end() || !it->is_number()) return false;
        const double v = it->get<double>();
        if (!std::isfinite(v) || std::fabs(v) > kMaxCoord) return false;
        aOut = static_cast<float>(v);
        return true;
    }

    inline bool ReadBool(const nlohmann::json& aObj, const char* aKey, bool aDefault)
    {
        const auto it = aObj.find(aKey);
        return it != aObj.end() && it->is_boolean() ? it->get<bool>() : aDefault;
    }

    // "x", "y", "screen_w" and "screen_h"; not valid when one is missing or wrong.
    inline QuickWindow::Spot ReadPlace(const nlohmann::json& aObj)
    {
        QuickWindow::Spot r;
        if (!ReadNumber(aObj, "x", r.X) || !ReadNumber(aObj, "y", r.Y) || !ReadNumber(aObj, "screen_w", r.ScreenW) ||
            !ReadNumber(aObj, "screen_h", r.ScreenH))
            return {};
        if (r.ScreenW <= 0.0f || r.ScreenH <= 0.0f) return {};
        r.Valid = true;
        return r;
    }

    // Writes nothing for a place that isn't valid.
    inline void WritePlace(nlohmann::json& aObj, const QuickWindow::Spot& aPlace)
    {
        if (!aPlace.Valid) return;
        aObj["x"]        = aPlace.X;
        aObj["y"]        = aPlace.Y;
        aObj["screen_w"] = aPlace.ScreenW;
        aObj["screen_h"] = aPlace.ScreenH;
    }
}
