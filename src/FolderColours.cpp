// SPDX-License-Identifier: LGPL-3.0-only
#include "FolderColours.h"

#include "CustomColour.h"
#include "Localization.h"

namespace FolderColours
{
    namespace
    {
        // Keys are saved: never rename or reuse one. A new colour gets a new key at the end, never
        // one that begins with "rgb-": those are custom colours (CustomColour).
        constexpr Entry kPalette[] = {
            {"red",    TX("Red"),    0.95f, 0.45f, 0.45f},
            {"orange", TX("Orange"), 0.97f, 0.63f, 0.32f},
            {"yellow", TX("Yellow"), 0.96f, 0.88f, 0.36f},
            {"green",  TX("Green"),  0.52f, 0.86f, 0.46f},
            {"teal",   TX("Teal"),   0.36f, 0.85f, 0.80f},
            {"blue",   TX("Blue"),   0.48f, 0.68f, 0.99f},
            {"purple", TX("Purple"), 0.74f, 0.58f, 0.97f},
            {"pink",   TX("Pink"),   0.96f, 0.55f, 0.82f},
        };
    }

    const Entry* Palette() { return kPalette; }
    size_t Count() { return sizeof(kPalette) / sizeof(kPalette[0]); }

    const Entry* Find(const std::string& aKey)
    {
        if (aKey.empty()) return nullptr;
        for (const Entry& e : kPalette)
            if (aKey == e.Key) return &e;
        return nullptr;
    }

    bool ColourOf(const std::string& aKey, float& aR, float& aG, float& aB)
    {
        if (const Entry* e = Find(aKey))
        {
            aR = e->R;
            aG = e->G;
            aB = e->B;
            return true;
        }
        CustomColour::Rgb own;
        if (!CustomColour::FromKey(aKey, own)) return false;
        aR = static_cast<float>(own.R) / 255.0f;
        aG = static_cast<float>(own.G) / 255.0f;
        aB = static_cast<float>(own.B) / 255.0f;
        return true;
    }
}
