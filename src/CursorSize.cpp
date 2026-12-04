#include "CursorSize.h"

#include <algorithm>

namespace CursorSize
{
    Extent Measure(const std::vector<uint8_t>& aVisible, int aWidth, int aHeight, int aHotX, int aHotY)
    {
        Extent e;
        if (aWidth <= 0 || aHeight <= 0 || aVisible.size() < static_cast<size_t>(aWidth) * static_cast<size_t>(aHeight))
            return e;
        for (int y = 0; y < aHeight; y++)
            for (int x = 0; x < aWidth; x++)
            {
                if (!aVisible[static_cast<size_t>(y) * static_cast<size_t>(aWidth) + static_cast<size_t>(x)]) continue;
                if (x >= aHotX) e.Right = std::max(e.Right, x - aHotX + 1);
                if (y >= aHotY) e.Down = std::max(e.Down, y - aHotY + 1);
            }
        return e;
    }

    std::vector<uint8_t> VisibleFromColour(const std::vector<uint32_t>& aColour, const std::vector<uint32_t>& aAndMask)
    {
        std::vector<uint8_t> out(aColour.size(), 0);
        const bool hasAlpha = std::any_of(aColour.begin(), aColour.end(), [](uint32_t p) { return (p >> 24) != 0; });
        for (size_t i = 0; i < aColour.size(); i++)
        {
            if (hasAlpha) out[i] = (aColour[i] >> 24) != 0;
            else out[i] = i < aAndMask.size() ? (aAndMask[i] & 0x00FFFFFFu) == 0 : 1;
        }
        return out;
    }

    std::vector<uint8_t> VisibleFromMono(const std::vector<uint32_t>& aAnd, const std::vector<uint32_t>& aXor)
    {
        const size_t n = std::min(aAnd.size(), aXor.size());
        std::vector<uint8_t> out(n, 0);
        for (size_t i = 0; i < n; i++)
        {
            const bool andWhite = (aAnd[i] & 0x00FFFFFFu) != 0;
            const bool xorBlack = (aXor[i] & 0x00FFFFFFu) == 0;
            out[i] = !(andWhite && xorBlack);
        }
        return out;
    }

    float ScaleFor(Extent aExtent)
    {
        const int reach = std::min(std::max(aExtent.Right, aExtent.Down), kMaxPx);
        if (reach <= 0) return 1.0f;
        return std::max(1.0f, static_cast<float>(reach + kGapPx) / kImGuiCursorPx);
    }
}
