// SPDX-License-Identifier: LGPL-3.0-only
#include "AlertText.h"

#include <algorithm>
#include <vector>

#include "Localization.h"

namespace
{
    using AlertText::Measure;

    // The bytes of the character that starts at aAt: a lead byte with the ones that follow it (at
    // most 4 in all, so bytes that aren't UTF-8 can't make an endless one).
    size_t CharBytes(std::string_view aText, size_t aAt)
    {
        size_t n = 1;
        while (n < 4 && aAt + n < aText.size() && (static_cast<unsigned char>(aText[aAt + n]) & 0xC0) == 0x80) n++;
        return n;
    }

    // Where the line that starts at aFrom ends: at a space, at the end of the text, or inside a word
    // wider than the line (after at least one character).
    size_t LineEnd(std::string_view aText, size_t aFrom, float aMaxWidth, const Measure& aMeasure)
    {
        size_t end = aFrom; // what fits so far
        for (size_t at = aFrom; at < aText.size();)
        {
            const size_t word = std::min(aText.find_first_not_of(' ', at), aText.size());
            const size_t next = std::min(aText.find(' ', word), aText.size());
            if (aMeasure(aText.substr(aFrom, next - aFrom)) > aMaxWidth) break;
            end = at = next;
        }
        // Only spaces fit, or nothing: the first word is too wide by itself.
        if (aText.substr(aFrom, end - aFrom).find_first_not_of(' ') != std::string_view::npos || end == aText.size()) return end;
        end = aFrom + CharBytes(aText, aFrom);
        while (end < aText.size())
        {
            const size_t next = end + CharBytes(aText, end);
            if (aMeasure(aText.substr(aFrom, next - aFrom)) > aMaxWidth) break;
            end = next;
        }
        return end;
    }

    std::vector<std::string> Lines(std::string_view aText, float aMaxWidth, const Measure& aMeasure)
    {
        std::vector<std::string> lines;
        for (size_t start = 0; start <= aText.size();)
        {
            const size_t stop = std::min(aText.find('\n', start), aText.size());
            const std::string_view part = aText.substr(start, stop - start);
            size_t from = 0;
            do
            {
                const size_t end = LineEnd(part, from, aMaxWidth, aMeasure);
                lines.emplace_back(part.substr(from, end - from));
                from = std::min(part.find_first_not_of(' ', end), part.size());
            } while (from < part.size());
            start = stop + 1;
        }
        return lines;
    }

    std::string Join(const std::vector<std::string>& aLines)
    {
        std::string text;
        for (const std::string& line : aLines)
        {
            if (&line != &aLines.front()) text += '\n';
            text += line;
        }
        return text;
    }

    // aLine with "..." at its end, shortened by whole words (or characters, in its only word) until
    // that fits.
    std::string WithDots(std::string aLine, float aMaxWidth, const Measure& aMeasure)
    {
        for (;;)
        {
            const size_t last = aLine.find_last_not_of(" .,;:");
            if (last != std::string::npos) aLine.resize(last + 1);
            if (aLine.empty() || aMeasure(aLine + "...") <= aMaxWidth) return aLine + "...";
            const size_t space = aLine.rfind(' ');
            size_t cut = space != std::string::npos && space > 0 ? space : aLine.size() - 1;
            while (cut > 0 && (static_cast<unsigned char>(aLine[cut]) & 0xC0) == 0x80) cut--;
            aLine.resize(cut);
        }
    }
}

float AlertText::MaxWidth(float aWindowWidth, float aFontHeight)
{
    return std::max(0.0f, std::min(aWindowWidth * kWindowShare, aFontHeight * kMaxFontHeights));
}

std::string AlertText::Break(std::string_view aText, float aMaxWidth, const Measure& aMeasure)
{
    if (aMaxWidth <= 0.0f) return std::string(aText);
    return Join(Lines(aText, aMaxWidth, aMeasure));
}

std::string AlertText::Fit(std::string_view aText, float aMaxWidth, const Measure& aMeasure, bool aInErrorWindow)
{
    if (aMaxWidth <= 0.0f) return std::string(aText);
    std::vector<std::string> lines = Lines(aText, aMaxWidth, aMeasure);
    if (aInErrorWindow && lines.size() > static_cast<size_t>(kMaxLines))
    {
        lines.resize(kMaxLines - 1);
        lines.back() = WithDots(std::move(lines.back()), aMaxWidth, aMeasure);
        lines.push_back(Break(TR("The rest is in the error window."), aMaxWidth, aMeasure));
    }
    return Join(lines);
}
