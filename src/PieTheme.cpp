// SPDX-License-Identifier: LGPL-3.0-only
#include "PieTheme.h"

#include <algorithm>
#include <cstddef>
#include <cstring>

#include <nlohmann/json.hpp>

namespace PieTheme
{
    bool Copy(const void* aPayload, size_t aOurCount, Theme& aOut)
    {
        if (!aPayload) return false;
        // The version first: only a kVersion payload is known to be a whole Payload.
        uint32_t version = 0;
        std::memcpy(&version, aPayload, sizeof(version));
        if (version != kVersion) return false;
        // Then the 12-byte header, and only as many colours as its Count says (SEC-047): a sender
        // may hold no more than that, so the whole 396-byte Payload is never read.
        constexpr size_t kHeader = offsetof(Payload, Colors);
        uint8_t header[kHeader];
        std::memcpy(header, aPayload, kHeader);
        uint32_t count = 0;
        std::memcpy(&count, header + offsetof(Payload, Count), sizeof(count));
        if (count == 0 || count > kMaxColors) return false;
        const uint32_t n = static_cast<uint32_t>(std::min<size_t>({count, aOurCount, kMaxColors}));
        if (n == 0) return false;
        uint32_t colors[kMaxColors] = {};
        std::memcpy(colors, static_cast<const uint8_t*>(aPayload) + kHeader, n * sizeof(uint32_t));
        aOut.Count = n;
        aOut.Colors.fill(0);
        std::copy(colors, colors + n, aOut.Colors.begin());
        return true;
    }

    bool FromSettings(const nlohmann::json& aSettings)
    {
        if (!aSettings.is_object()) return false;
        auto it = aSettings.find(kSetting);
        return it != aSettings.end() && it->is_boolean() && it->get<bool>();
    }
}
