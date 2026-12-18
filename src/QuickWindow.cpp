// SPDX-License-Identifier: LGPL-3.0-only
#include "QuickWindow.h"

#include <algorithm>
#include <cmath>

#include <nlohmann/json.hpp>

namespace QuickWindow
{
    namespace
    {
        constexpr double kMaxCoord = 1.0e6; // a saved number beyond this is no screen position

        bool ReadNumber(const nlohmann::json& aObj, const char* aKey, float& aOut)
        {
            const auto it = aObj.find(aKey);
            if (it == aObj.end() || !it->is_number()) return false;
            const double v = it->get<double>();
            if (!std::isfinite(v) || std::fabs(v) > kMaxCoord) return false;
            aOut = static_cast<float>(v);
            return true;
        }
    }

    bool KeepOpenFromSettings(const nlohmann::json& aSettings)
    {
        if (!aSettings.is_object()) return true;
        const auto it = aSettings.find(kKeepOpenSetting);
        return it == aSettings.end() || !it->is_boolean() || it->get<bool>();
    }

    int ClampIdle(int aSec) { return std::clamp(aSec, 0, kMaxIdleSec); }

    int IdleFromSettings(const nlohmann::json& aSettings)
    {
        if (!aSettings.is_object()) return 0;
        const auto it = aSettings.find(kIdleSetting);
        if (it == aSettings.end() || !it->is_number_integer()) return 0;
        const int64_t v = it->get<int64_t>();
        return v < 0 ? 0 : v > kMaxIdleSec ? kMaxIdleSec : static_cast<int>(v);
    }

    bool LockFromSettings(const nlohmann::json& aSettings)
    {
        if (!aSettings.is_object()) return false;
        const auto it = aSettings.find(kLockSetting);
        return it != aSettings.end() && it->is_boolean() && it->get<bool>();
    }

    Spot SpotFromSettings(const nlohmann::json& aSettings)
    {
        Spot s;
        if (!aSettings.is_object()) return s;
        const auto it = aSettings.find(kPosSetting);
        if (it == aSettings.end() || !it->is_object()) return s;
        Spot r;
        if (!ReadNumber(*it, "x", r.X) || !ReadNumber(*it, "y", r.Y) || !ReadNumber(*it, "screen_w", r.ScreenW) ||
            !ReadNumber(*it, "screen_h", r.ScreenH))
            return s;
        if (r.ScreenW <= 0.0f || r.ScreenH <= 0.0f) return s;
        r.Valid = true;
        return r;
    }

    nlohmann::json SpotToJson(const Spot& aSpot)
    {
        return nlohmann::json{{"x", aSpot.X}, {"y", aSpot.Y}, {"screen_w", aSpot.ScreenW}, {"screen_h", aSpot.ScreenH}};
    }

    Vec Clamp(Vec aPos, Vec aSize, Vec aScreen)
    {
        Vec p = aPos;
        if (!std::isfinite(p.X)) p.X = 0.0f;
        if (!std::isfinite(p.Y)) p.Y = 0.0f;
        p.X = std::min(p.X, aScreen.X - aSize.X);
        p.Y = std::min(p.Y, aScreen.Y - aSize.Y);
        p.X = std::max(p.X, 0.0f); // the left and top edges win over the right and bottom ones
        p.Y = std::max(p.Y, 0.0f);
        return p;
    }

    Vec AtPointer(Vec aPointer, Vec aSize, Vec aScreen) { return Clamp(aPointer, aSize, aScreen); }

    Spot SpotFor(Vec aPos, Vec aScreen)
    {
        Spot s;
        if (!(aScreen.X > 0.0f) || !(aScreen.Y > 0.0f) || !std::isfinite(aPos.X) || !std::isfinite(aPos.Y)) return s;
        s.Valid   = true;
        s.X       = aPos.X;
        s.Y       = aPos.Y;
        s.ScreenW = aScreen.X;
        s.ScreenH = aScreen.Y;
        return s;
    }

    Vec AtSpot(const Spot& aSpot, Vec aSize, Vec aScreen, Vec aFallback)
    {
        if (!aSpot.Valid || !(aSpot.ScreenW > 0.0f) || !(aSpot.ScreenH > 0.0f)) return Clamp(aFallback, aSize, aScreen);
        const Vec scaled{aSpot.X * aScreen.X / aSpot.ScreenW, aSpot.Y * aScreen.Y / aSpot.ScreenH};
        return Clamp(scaled, aSize, aScreen);
    }

    float MaxHeight(float aScreenH) { return std::max(0.0f, aScreenH) * kMaxHeightShare; }

    float MaxListHeight(float aScreenH, float aOtherH, float aMinH)
    {
        return std::max(aMinH, MaxHeight(aScreenH) - std::max(0.0f, aOtherH));
    }

    bool IdleOver(double aNow, double aLastUse, int aIdleSec)
    {
        return aIdleSec > 0 && aNow - aLastUse >= static_cast<double>(aIdleSec);
    }

    EClose Decide(const Facts& f)
    {
        if (f.Toggled) return EClose::Toggle;
        if (f.Sent) return EClose::Sent;
        if (f.MapChanged) return EClose::MapChanged;
        if (!f.GameFocused) return EClose::FocusLost;
        if (f.IdleOver) return EClose::Idle;
        if (f.Escape && f.HasFocus) return EClose::Escape;
        if (!f.KeepOpen && f.ClickedOutside) return EClose::ClickOutside;
        return EClose::None;
    }

    bool FocusAfter(bool aHadFocus, bool aClickedInside, bool aClickedOutside)
    {
        if (aClickedInside) return true;
        if (aClickedOutside) return false;
        return aHadFocus;
    }
}
