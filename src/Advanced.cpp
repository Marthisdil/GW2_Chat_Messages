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

    bool Blocks(const Node& aNode) { return aNode.IsMacro() && !MacroTree::MessageOf(aNode).LinkFile.empty(); }
    bool HasCooldown(const Node& aNode) { return aNode.IsMacro() && aNode.CooldownSec > 0; }
    bool Uses(const Node& aNode) { return Blocks(aNode) || HasCooldown(aNode); }

    bool Blocked(const Node& aNode, bool aAdvancedOn) { return !aAdvancedOn && Blocks(aNode); }
    int CooldownSec(const Node& aNode, bool aAdvancedOn) { return aAdvancedOn ? aNode.CooldownSec : 0; }

    InUse Count(const MacroTree::Tree& aTree)
    {
        InUse n;
        CountIn(aTree.Root(), n);
        CountIn(aTree.Chains(), n); // a chain's macros can be linked too (docs/design.md, "Chained macros")
        CountIn(aTree.Scheduled(), n); // and scheduled ones
        CountIn(aTree.ScheduleChains(), n); // and stages, also one that shows a linked stage's message
        return n;
    }

    bool AnyUses(const MacroTree::Tree& aTree) { return Count(aTree).Any(); }

    const std::vector<Place>& Places()
    {
        static const std::vector<Place> places = {
            {EPlace::GeneralTab, TX("Settings, General tab: clearing a picture or file from your clipboard to send a pasted line, "
                                    "in an Advanced section at the bottom.")},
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

    namespace
    {
        bool SavedAsTrue(const nlohmann::json& aSettings, const char* aKey)
        {
            if (!aSettings.is_object()) return false;
            const auto it = aSettings.find(aKey);
            return it != aSettings.end() && it->is_boolean() && it->get<bool>();
        }
    }

    bool FromSettings(const nlohmann::json& aSettings) { return SavedAsTrue(aSettings, kSetting); }

    bool ClearFromSettings(const nlohmann::json& aSettings) { return SavedAsTrue(aSettings, kClearSetting); }

    const char* ClearLabel() { return TX("Clear a picture or file from my clipboard to send a pasted line"); }

    PasteRules::EClear ClearClipboard(bool aTicked, bool aAdvancedOn)
    {
        if (!aAdvancedOn) return PasteRules::EClear::AdvancedOff;
        return aTicked ? PasteRules::EClear::On : PasteRules::EClear::Off;
    }
}
