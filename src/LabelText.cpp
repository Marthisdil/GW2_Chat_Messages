// SPDX-License-Identifier: LGPL-3.0-only
#include "LabelText.h"

namespace LabelText
{
    bool NeedsFix(std::string_view aText)
    {
        return aText.find("##") != std::string_view::npos;
    }

    std::string Label(std::string_view aText)
    {
        if (!NeedsFix(aText)) return std::string(aText);
        std::string out;
        out.reserve(aText.size() + aText.size() / 2);
        for (size_t i = 0; i < aText.size(); i++)
        {
            out += aText[i];
            if (aText[i] == '#' && i + 1 < aText.size() && aText[i + 1] == '#') out += ' ';
        }
        return out;
    }
}
