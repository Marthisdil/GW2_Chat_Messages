// SPDX-License-Identifier: LGPL-3.0-only
#include "Advanced.h"

#include <algorithm>

#include <nlohmann/json.hpp>

#include "Localization.h"

namespace Advanced
{
    using MacroTree::Node;

    namespace
    {
        void CountIn(const Node& aFolder, InUse& aOut)
        {
            for (const auto& c : aFolder.Children)
            {
                if (c->IsFolder())
                {
                    CountIn(*c, aOut);
                    continue;
                }
                if (Blocks(*c)) aOut.Linked++;
                if (HasCooldown(*c)) aOut.Cooldowns++;
            }
        }
    }

    bool Blocks(const Node& aNode) { return aNode.IsMacro() && !aNode.LinkFile.empty(); }
    bool HasCooldown(const Node& aNode) { return aNode.IsMacro() && aNode.CooldownSec > 0; }
    bool Uses(const Node& aNode) { return Blocks(aNode) || HasCooldown(aNode); }

    bool Blocked(const Node& aNode, bool aAdvancedOn) { return !aAdvancedOn && Blocks(aNode); }
    int CooldownSec(const Node& aNode, bool aAdvancedOn) { return aAdvancedOn ? aNode.CooldownSec : 0; }

    InUse Count(const MacroTree::Tree& aTree)
    {
        InUse n;
        CountIn(aTree.Root(), n);
        CountIn(aTree.Chains(), n); // a chain's macros can be linked too (docs/design.md, "Chained macros")
        return n;
    }

    bool AnyUses(const MacroTree::Tree& aTree) { return Count(aTree).Any(); }

    const std::vector<Place>& Places()
    {
        static const std::vector<Place> places = {
            {EPlace::LibraryTab, TX("Settings, Library tab: Refresh map list, in an Advanced section at the bottom.")},
            {EPlace::MacroEditor, TX("The macro editor: Raw text, the hotkey's cooldown and the text file link, in an Advanced "
                                     "section at the bottom.")},
            {EPlace::ImportWindow, TX("The Import window: A whole library, and Keep hotkeys.")},
        };
        return places;
    }

    bool Listed(EPlace aPlace)
    {
        const std::vector<Place>& all = Places();
        return std::any_of(all.begin(), all.end(), [aPlace](const Place& p) { return p.Where == aPlace; });
    }

    bool FromSettings(const nlohmann::json& aSettings)
    {
        if (!aSettings.is_object()) return false;
        const auto it = aSettings.find(kSetting);
        return it != aSettings.end() && it->is_boolean() && it->get<bool>();
    }
}
