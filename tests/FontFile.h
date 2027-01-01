// SPDX-License-Identifier: LGPL-3.0-only
#pragma once

// Looks into the built-in fonts, for the tests that keep them in step with their tables.

#include <cstdint>
#include <fstream>
#include <iterator>
#include <string>

inline std::string ReadFont(const char* aPath)
{
    std::ifstream in(aPath, std::ios::binary);
    return std::string((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
}

// Whether the font has a glyph for a character: its cmap's format 4 table, the only kind our font
// tools write (all below U+10000).
inline bool FontHas(const std::string& aFont, uint32_t aCp)
{
    auto u16 = [&](size_t aAt) -> uint32_t {
        if (aAt + 2 > aFont.size()) return 0;
        return static_cast<uint8_t>(aFont[aAt]) << 8 | static_cast<uint8_t>(aFont[aAt + 1]);
    };
    auto u32 = [&](size_t aAt) { return static_cast<size_t>(u16(aAt)) << 16 | u16(aAt + 2); };
    size_t cmap = 0;
    for (uint32_t i = 0; i < u16(4); i++)
        if (aFont.compare(12 + i * 16, 4, "cmap") == 0) cmap = u32(12 + i * 16 + 8);
    if (cmap == 0) return false;
    for (uint32_t t = 0; t < u16(cmap + 2); t++)
    {
        const size_t sub = cmap + u32(cmap + 4 + t * 8 + 4);
        if (u16(sub) != 4) continue;
        const size_t segs = u16(sub + 6) / 2, ends = sub + 14, starts = ends + segs * 2 + 2;
        const size_t deltas = starts + segs * 2, offsets = deltas + segs * 2;
        for (size_t s = 0; s < segs; s++)
        {
            if (aCp > u16(ends + s * 2)) continue;
            const uint32_t start = u16(starts + s * 2), offset = u16(offsets + s * 2);
            if (aCp < start) break;
            uint32_t glyph = aCp;
            if (offset != 0) glyph = u16(offsets + s * 2 + offset + (aCp - start) * 2);
            if (offset != 0 && glyph == 0) break;
            return ((glyph + u16(deltas + s * 2)) & 0xFFFF) != 0;
        }
    }
    return false;
}
