// SPDX-License-Identifier: LGPL-3.0-only
#include "HotkeyList.h"

#include <algorithm>
#include <unordered_map>
#include <unordered_set>

#include "LibraryOrder.h"
#include "Localization.h"
#include "SendLog.h"

namespace HotkeyList
{
    using Localization::Fmt;
    using MacroTree::Node;

    namespace
    {
        void Collect(const Node& aNode, std::vector<const Node*>& aOut)
        {
            if (aNode.IsMacro())
            {
                if (!aNode.Hotkey.Empty()) aOut.push_back(&aNode);
                return;
            }
            for (const auto& child : aNode.Children) Collect(*child, aOut);
        }

        std::string FolderOf(const Node& aNode)
        {
            std::string path;
            for (const Node* p = aNode.Parent; p && p->Parent; p = p->Parent)
                path = path.empty() ? p->Name : p->Name + " > " + path;
            return path.empty() ? std::string(TR("Top level")) : path;
        }

        const std::string& Text(const Row& aRow, EColumn aColumn)
        {
            switch (aColumn)
            {
            case EColumn::Macro:   return aRow.Macro;
            case EColumn::Folder:  return aRow.Folder;
            case EColumn::SendsTo: return aRow.SendsTo;
            case EColumn::WorksIn: return aRow.WorksIn;
            default:               return aRow.Key;
            }
        }
    }

    bool Never(EProblem aKind) { return aKind != EProblem::NexusShares && aKind != EProblem::Game; }

    std::string GameActions(const GameBinds::Table& aTable, const Hotkey::Combo& aCombo)
    {
        std::string out;
        for (const GameBinds::Use& u : GameBinds::FindGames(aTable, aCombo))
            out += (out.empty() ? "\"" : ", \"") + (u.Translated ? Localization::LookupText(u.Name) : u.Name) + "\"";
        return out;
    }

    std::vector<Problem> KeyUses(const GameBinds::Table& aTable, const Hotkey::Combo& aCombo)
    {
        std::vector<Problem> out;
        if (aCombo.Empty()) return out;
        if (const GameBinds::AddonBind* a = GameBinds::FindAddon(aTable, aCombo))
            out.push_back({a->Passthrough ? EProblem::NexusShares : EProblem::NexusKeeps, a->Identifier});
        std::string game = GameActions(aTable, aCombo);
        if (!game.empty()) out.push_back({EProblem::Game, std::move(game)});
        return out;
    }

    std::string SharedWith(const Node& aMacro, const std::vector<const Node*>& aSameKey)
    {
        std::string names;
        size_t      count = 0;
        for (const Node* n : aSameKey)
        {
            if (n == &aMacro || !MacroTree::FiltersOverlap(aMacro, *n)) continue;
            if (count++ == kMaxSharedNames) return names + ", ...";
            names += (names.empty() ? "" : ", ") + n->Name;
        }
        return names;
    }

    SameKey::SameKey(const std::vector<const Node*>& aMacros) : m_Macros(aMacros)
    {
        m_Reach.reserve(m_Macros.size());
        for (size_t i = 0; i < m_Macros.size(); i++)
        {
            m_At[m_Macros[i]] = i;
            m_Reach.push_back(MacroTree::ReachOf(*m_Macros[i]));
            const MacroTree::Reach& r = m_Reach.back();
            if (r.Never()) continue;
            const size_t modes = r.Modes & MacroTree::GM_All;
            (r.AnyMap ? m_Any : m_Limited)[modes].push_back(i);
            if (!r.AnyMap)
                for (int map : r.Maps) m_OnMap[map][modes].push_back(i);
        }
    }

    std::string SameKey::SharedWith(const Node& aMacro) const
    {
        const auto self = m_At.find(&aMacro);
        if (self == m_At.end()) return {};
        const MacroTree::Reach& r = m_Reach[self->second];
        if (r.Never()) return {};
        // Only the first ones of them all, in order: the names, and one more that says there are others. Macros
        // that share many maps are in many lists, so a list is left as soon as it can't add one.
        std::vector<size_t> found;
        found.reserve(kMaxSharedNames + 2);
        const auto take = [&](const ByModes& aLists)
        {
            for (size_t modes = 1; modes < aLists.size(); modes++)
            {
                if ((modes & r.Modes) == 0) continue;
                for (size_t i : aLists[modes])
                {
                    if (i == self->second) continue;
                    if (found.size() > kMaxSharedNames && i >= found.back()) break;
                    const auto at = std::lower_bound(found.begin(), found.end(), i);
                    if (at != found.end() && *at == i) continue;
                    found.insert(at, i);
                    if (found.size() > kMaxSharedNames + 1) found.pop_back();
                }
            }
        };
        take(m_Any);
        if (r.AnyMap) take(m_Limited);
        else
            for (int map : r.Maps)
                if (const auto on = m_OnMap.find(map); on != m_OnMap.end()) take(on->second);
        std::string names;
        for (size_t n = 0; n < found.size(); n++)
        {
            if (n == kMaxSharedNames) return names + ", ...";
            names += (names.empty() ? "" : ", ") + m_Macros[found[n]]->Name;
        }
        return names;
    }

    std::vector<Problem> Problems(const Node& aMacro, const SameKey& aSameKey,
                                  const GameBinds::Table& aTable, Hotkey::EShortcut aShortcut)
    {
        std::vector<Problem> out;
        if (aMacro.Hotkey.Empty()) return out;
        if (Hotkey::NeedsModifier(aMacro.Hotkey)) return {{EProblem::NeedsModifier, ""}}; // it never fires: nothing else matters
        if (aShortcut == Hotkey::EShortcut::Taken) out.push_back({EProblem::Windows, ""});
        std::string shared = aSameKey.SharedWith(aMacro);
        if (!shared.empty()) out.push_back({EProblem::Shared, std::move(shared)});
        for (Problem& p : KeyUses(aTable, aMacro.Hotkey)) out.push_back(std::move(p));
        return out;
    }

    std::string Words(const Problem& aProblem, const Hotkey::Combo& aCombo, const Keys& aKeys)
    {
        const std::string keys = Hotkey::Display(aCombo);
        const char* what = aProblem.What.c_str();
        switch (aProblem.Kind)
        {
        case EProblem::NeedsModifier:
            return TR("This hotkey doesn't work any more: mouse buttons need Ctrl, Alt or "
                      "Shift. Click Change... to set a new one.");
        case EProblem::Windows:
            return Fmt(TR("Another program uses %s as a Windows shortcut, so the key never "
                          "reaches the game and this hotkey does nothing. Change that program's "
                          "shortcut (an overlay, a voice chat, your keyboard's or graphics card's "
                          "software), or pick another key."), keys.c_str());
        case EProblem::Shared:
            return Fmt(TR("Also set on: %s. Where both are active, this hotkey sends nothing."), what);
        case EProblem::NexusShares:
            return Fmt(TR("%s is also the Nexus keybind \"%s\", which lets the key through, so pressing it "
                          "does both."), keys.c_str(), what);
        case EProblem::NexusKeeps:
            return Fmt(TR("%s is the Nexus keybind \"%s\", which keeps the key, so this hotkey never fires. "
                          "Change it in Nexus > Options > Keybinds, or pick another key."), keys.c_str(), what);
        case EProblem::Game: break;
        }
        if (!aKeys.Table || aKeys.Table->Source == GameBinds::ESource::Defaults)
            return Fmt(TR("In GW2's default keys, %s is %s. If it's still a game key for you, pressing it "
                          "does both. Your own keys may differ."), keys.c_str(), what);
        return Fmt(TR("%s is %s in your game keys (from %s), so pressing it does both."), keys.c_str(), what,
                   aKeys.Source.c_str());
    }

    std::string ModesWords(uint8_t aModes)
    {
        std::string modes;
        if (aModes == MacroTree::GM_All) return modes;
        const auto add = [&](uint8_t aBit, const char* aName)
        {
            if (aModes & aBit) modes += (modes.empty() ? "" : ", ") + std::string(aName);
        };
        add(MacroTree::GM_PvE, TR("PvE"));
        add(MacroTree::GM_WvW, TR("WvW"));
        add(MacroTree::GM_PvP, TR("PvP"));
        return modes;
    }

    std::string WhereWords(uint8_t aModes, bool aAnyMap, size_t aMaps)
    {
        const std::string modes = ModesWords(aModes);
        if (aAnyMap) return modes.empty() ? std::string(TR("Everywhere")) : modes;
        const std::string maps = aMaps == 1 ? std::string(TR("1 map")) : Fmt(TR("%zu maps"), aMaps);
        return modes.empty() ? Fmt(TR("On %s"), maps.c_str()) : Fmt(TR("%s on %s"), modes.c_str(), maps.c_str());
    }

    std::vector<Row> Build(const MacroTree::Tree& aTree, const Keys& aKeys,
                           const std::function<Hotkey::EShortcut(const Hotkey::Combo&)>& aShortcut)
    {
        static const GameBinds::Table kNoFiles; // GW2's defaults
        const GameBinds::Table& table = aKeys.Table ? *aKeys.Table : kNoFiles;
        std::vector<const Node*> macros;
        Collect(aTree.Root(), macros);
        std::unordered_map<uint32_t, std::vector<const Node*>> byKey; // one walk, not one per macro
        for (const Node* m : macros) byKey[m->Hotkey.Pack()].push_back(m);
        std::unordered_map<uint32_t, SameKey> sameKey;
        for (const auto& k : byKey) sameKey.try_emplace(k.first, k.second);
        std::unordered_set<uint32_t> asked;
        std::vector<Row> rows;
        rows.reserve(macros.size());
        for (const Node* m : macros)
        {
            const uint32_t packed = m->Hotkey.Pack();
            Hotkey::EShortcut taken = Hotkey::EShortcut::Unknown;
            if (aShortcut && Hotkey::Fires(m->Hotkey) && !Hotkey::IsMouseKey(m->Hotkey.Key) &&
                (asked.count(packed) || asked.size() < Hotkey::kShortcutListMax))
            {
                asked.insert(packed);
                taken = aShortcut(m->Hotkey);
            }
            const MacroTree::Reach reach = MacroTree::ReachOf(*m);
            Row r;
            r.Id      = m->Id;
            r.Key     = Hotkey::Display(m->Hotkey);
            r.Macro   = m->Name;
            r.Folder  = FolderOf(*m);
            r.SendsTo = SendLog::ChannelSummary(MacroTree::MessageOf(*m).Lines, false);
            r.WorksIn = reach.Never() ? std::string(TR("Nowhere")) : WhereWords(reach.Modes, reach.AnyMap, reach.Maps.size());
            for (const Problem& p : Problems(*m, sameKey.at(packed), table, taken))
                r.Problems.push_back({Words(p, m->Hotkey, aKeys), Never(p.Kind)});
            rows.push_back(std::move(r));
        }
        return rows;
    }

    void Sort(std::vector<Row>& aRows, EColumn aColumn, bool aDescending)
    {
        struct Keyed
        {
            std::string By, Key, Macro;
            size_t      At = 0;
        };
        std::vector<Keyed> keys(aRows.size());
        for (size_t i = 0; i < aRows.size(); i++)
            keys[i] = {LibraryOrder::Key(Text(aRows[i], aColumn)), LibraryOrder::Key(aRows[i].Key),
                       LibraryOrder::Key(aRows[i].Macro), i};
        std::stable_sort(keys.begin(), keys.end(), [aDescending](const Keyed& a, const Keyed& b)
        {
            if (const int c = LibraryOrder::CompareKeys(a.By, b.By)) return aDescending ? c > 0 : c < 0;
            if (const int c = LibraryOrder::CompareKeys(a.Key, b.Key)) return c < 0;
            return LibraryOrder::CompareKeys(a.Macro, b.Macro) < 0;
        });
        std::vector<Row> out;
        out.reserve(aRows.size());
        for (const Keyed& k : keys) out.push_back(std::move(aRows[k.At]));
        aRows = std::move(out);
    }

    std::string ToText(const std::vector<Row>& aRows, bool aOnlyProblems)
    {
        std::string out;
        for (const Row& r : aRows)
        {
            if (aOnlyProblems && r.Problems.empty()) continue;
            out += r.Key + "  " + r.Macro;
            if (!r.SendsTo.empty()) out += "  [" + r.SendsTo + "]"; // no lines yet: nothing to name
            out += "  " + r.WorksIn + "\r\n";
        }
        return out;
    }
}
