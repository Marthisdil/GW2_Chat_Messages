// SPDX-License-Identifier: LGPL-3.0-only
#include "BoxSymbols.h"

#include "ChatLine.h"

namespace BoxSymbols
{
    const Symbol* Find(uint32_t aCp)
    {
        for (size_t g = 0; g < GroupCount(); g++)
            for (size_t p = 0; p < Groups()[g].Count; p++)
            {
                const Part& part = Groups()[g].Parts[p];
                for (size_t s = 0; s < part.Count; s++)
                    if (part.Symbols[s].Cp == aCp) return &part.Symbols[s];
            }
        return nullptr;
    }

    bool IsIcon(uint32_t aCp)
    {
        const Symbol* s = Find(aCp);
        return s && s->Icon;
    }

    uint32_t SymbolOf(const std::string& aLabel)
    {
        if (aLabel.empty()) return 0;
        uint32_t cp = 0;
        return ChatLine::CodePointAt(aLabel, 0, cp) == aLabel.size() && Find(cp) ? cp : 0;
    }
}
