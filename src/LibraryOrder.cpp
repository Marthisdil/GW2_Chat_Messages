// SPDX-License-Identifier: LGPL-3.0-only
#include "LibraryOrder.h"

#include <algorithm>
#include <vector>

#include "Search.h"

namespace LibraryOrder
{
    using MacroTree::Node;

    namespace
    {
        bool IsDigit(char c) { return c >= '0' && c <= '9'; }

        // Folders first, then chains (or schedule chains, each in their own tree), then macros.
        int Rank(const Node& aNode) { return aNode.IsPlainFolder() ? 0 : aNode.IsFolder() ? 1 : 2; }

        // By rank, then by key. Equal = not less (a stable sort keeps them in their order).
        bool LessBy(const Node& aA, const std::string& aKeyA, const Node& aB, const std::string& aKeyB)
        {
            if (Rank(aA) != Rank(aB)) return Rank(aA) < Rank(aB);
            return CompareKeys(aKeyA, aKeyB) < 0;
        }

        // The keys of one folder's children, made once for a sort or a check.
        std::vector<std::string> KeysOf(const Node& aFolder)
        {
            std::vector<std::string> keys;
            keys.reserve(aFolder.Children.size());
            for (const auto& c : aFolder.Children) keys.push_back(Key(c->Name));
            return keys;
        }

        bool InOrder(const Node& aFolder, const std::vector<std::string>& aKeys)
        {
            for (size_t i = 1; i < aFolder.Children.size(); ++i)
                if (LessBy(*aFolder.Children[i], aKeys[i], *aFolder.Children[i - 1], aKeys[i - 1])) return false;
            return true;
        }

        // Sorts one folder's children by the given keys (one per child, in the same order).
        void SortBy(Node& aFolder, const std::vector<std::string>& aKeys)
        {
            std::vector<size_t> order(aFolder.Children.size());
            for (size_t i = 0; i < order.size(); ++i) order[i] = i;
            std::stable_sort(order.begin(), order.end(), [&](size_t a, size_t b)
                             { return LessBy(*aFolder.Children[a], aKeys[a], *aFolder.Children[b], aKeys[b]); });
            std::vector<std::unique_ptr<Node>> sorted;
            sorted.reserve(order.size());
            for (size_t i : order) sorted.push_back(std::move(aFolder.Children[i]));
            aFolder.Children = std::move(sorted);
        }
    }

    Setting FromSettings(const nlohmann::json& aSettings)
    {
        Setting s;
        if (!aSettings.is_object()) return s;
        const auto it = aSettings.find(kSetting);
        if (it == aSettings.end() || !it->is_boolean()) return s;
        s.Known  = true;
        s.Manual = it->get<bool>();
        return s;
    }

    std::string Key(const std::string& aName) { return Search::Fold(aName); }

    int CompareKeys(const std::string& aA, const std::string& aB)
    {
        size_t i = 0, j = 0;
        while (i < aA.size() && j < aB.size())
        {
            if (IsDigit(aA[i]) && IsDigit(aB[j]))
            {
                // Skip leading zeros, then the longer run is the bigger number; same length: digit by digit.
                while (i < aA.size() && aA[i] == '0') ++i;
                while (j < aB.size() && aB[j] == '0') ++j;
                size_t ei = i, ej = j;
                while (ei < aA.size() && IsDigit(aA[ei])) ++ei;
                while (ej < aB.size() && IsDigit(aB[ej])) ++ej;
                if (ei - i != ej - j) return ei - i < ej - j ? -1 : 1;
                for (; i < ei; ++i, ++j)
                    if (aA[i] != aB[j]) return static_cast<unsigned char>(aA[i]) < static_cast<unsigned char>(aB[j]) ? -1 : 1;
                continue;
            }
            const unsigned char a = static_cast<unsigned char>(aA[i]);
            const unsigned char b = static_cast<unsigned char>(aB[j]);
            if (a != b) return a < b ? -1 : 1;
            ++i;
            ++j;
        }
        if (i < aA.size()) return 1;  // aB ran out first: it's a start of aA
        if (j < aB.size()) return -1;
        return 0;
    }

    bool Sortable(const Node& aFolder) { return aFolder.IsPlainFolder(); }

    bool IsSorted(const Node& aFolder, bool aRecursive, const Node* aSkipInside)
    {
        if (!Sortable(aFolder)) return true;
        if (&aFolder != aSkipInside && !InOrder(aFolder, KeysOf(aFolder))) return false;
        if (aRecursive && &aFolder != aSkipInside)
            for (const auto& c : aFolder.Children)
                if (c->IsFolder() && !IsSorted(*c, true, aSkipInside)) return false;
        return true;
    }

    bool Sort(Node& aFolder, bool aRecursive)
    {
        if (!Sortable(aFolder)) return false;
        bool moved = false;
        const std::vector<std::string> keys = KeysOf(aFolder);
        if (!InOrder(aFolder, keys))
        {
            SortBy(aFolder, keys);
            moved = true;
        }
        if (aRecursive)
            for (auto& c : aFolder.Children)
                if (c->IsFolder() && Sort(*c, true)) moved = true;
        return moved;
    }

    bool FirstStartManual(const MacroTree::Tree& aTree)
    {
        const Node* examples = nullptr;
        for (const auto& c : aTree.Root().Children)
            if (c->Id == MacroTree::kReservedExamplesId) examples = c.get();
        return !IsSorted(aTree.Root(), true, examples) || !IsSorted(aTree.Chains(), true) ||
               !IsSorted(aTree.Scheduled(), true) || !IsSorted(aTree.ScheduleChains(), true);
    }

    // --- Keeper ------------------------------------------------------------------------------

    const std::string& Keeper::KeyOf(const Node& aNode)
    {
        Entry& e = m_Keys[aNode.Id];
        if (e.Key.empty() || e.Name != aNode.Name) // a new node, or renamed (an empty name's key is made each time: rare)
        {
            e.Name = aNode.Name;
            e.Key  = Key(aNode.Name);
            ++m_Folds;
        }
        return e.Key;
    }

    bool Keeper::Less(const Node& aA, const Node& aB) { return LessBy(aA, KeyOf(aA), aB, KeyOf(aB)); }

    bool Keeper::RunFolder(Node& aFolder)
    {
        if (!Sortable(aFolder)) return false;
        m_Visited += aFolder.Children.size();
        bool moved = false;
        bool inOrder = true;
        for (size_t i = 1; i < aFolder.Children.size() && inOrder; ++i)
            if (Less(*aFolder.Children[i], *aFolder.Children[i - 1])) inOrder = false;
        if (!inOrder)
        {
            std::vector<std::string> keys;
            keys.reserve(aFolder.Children.size());
            for (const auto& c : aFolder.Children) keys.push_back(KeyOf(*c));
            SortBy(aFolder, keys);
            moved = true;
        }
        for (auto& c : aFolder.Children)
            if (c->IsFolder() && RunFolder(*c)) moved = true;
        return moved;
    }

    bool Keeper::Run(MacroTree::Tree& aTree)
    {
        m_Visited    = 0;
        const bool a = RunFolder(aTree.Root());
        const bool b = RunFolder(aTree.Chains());
        const bool c = RunFolder(aTree.Scheduled());
        const bool d = RunFolder(aTree.ScheduleChains());
        // Deleted nodes' ids stay in the cache until it's much bigger than the library: then it
        // starts again (the next run folds every name once).
        if (m_Keys.size() > 2 * m_Visited + 256) m_Keys.clear();
        return a || b || c || d;
    }
}
