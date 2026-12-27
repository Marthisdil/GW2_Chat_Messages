// SPDX-License-Identifier: LGPL-3.0-only
#include "PackConnect.h"

#include <algorithm>
#include <map>
#include <tuple>
#include <unordered_set>
#include <utility>

#include "PackUpdate.h"

namespace PackConnect
{
    namespace
    {
        using MacroTree::ESection;
        using MacroTree::Node;
        using PackLibrary::EKind;

        constexpr char     kJoin       = '\x1f'; // no name has it
        constexpr ESection kSections[] = {ESection::Library, ESection::Chains, ESection::Scheduled};

        size_t Number(ESection aSection) { return static_cast<size_t>(aSection); }

        std::string Lower(std::string aText)
        {
            for (char& c : aText)
                if (c >= 'A' && c <= 'Z') c = static_cast<char>(c - 'A' + 'a');
            return aText;
        }

        // A macro by the name of what it's in, both in lower case; "" for one right in the pack's own folder,
        // whose name doesn't matter.
        std::string PairKey(ESection aSection, const std::string& aIn, const std::string& aMacro)
        {
            return static_cast<char>('0' + Number(aSection)) + aIn + kJoin + aMacro;
        }

        // Every macro of one section of a pack: the names on the way to it, in lower case, the pack's own folder
        // left out.
        template <typename F>
        void EachMacro(const PackLibrary::Pack& aPack, ESection aSection, const F& aDo)
        {
            std::vector<std::string> way;
            for (const PackLibrary::Name& n : aPack.Names)
            {
                if (n.Section != aSection) continue;
                way.resize(n.Level); // the names come in the order of the tree
                if (n.Kind == EKind::Macro && n.Level > 0) aDo(way, Lower(n.Text));
                way.push_back(n.Level == 0 ? std::string() : Lower(n.Text));
            }
        }
    }

    void NameIndex::Build(const PackLibrary::List& aList)
    {
        m_Pairs.clear();
        m_Packs.clear();
        m_Totals.assign(aList.Packs.size(), {});
        for (uint32_t pack = 0; pack < aList.Packs.size(); pack++)
            for (const ESection section : kSections)
                EachMacro(aList.Packs[pack], section, [&](const std::vector<std::string>& aWay, const std::string& aMacro)
                {
                    const auto added = m_Pairs.try_emplace(PairKey(section, aWay.back(), aMacro), static_cast<uint32_t>(m_Packs.size()));
                    if (added.second) m_Packs.emplace_back();
                    std::vector<uint32_t>& packs = m_Packs[added.first->second];
                    if (!packs.empty() && packs.back() == pack) return; // the same names twice in a pack count once
                    packs.push_back(pack);
                    m_Totals[pack][Number(section)]++;
                });
    }

    struct Finder
    {
        // A folder that has enough of a pack's macros.
        struct Found
        {
            const Node* Folder;
            size_t      Order;  // of the folders, from the top
            uint32_t    Pack;
            size_t      Common; // macros found by the name of what they're in
            size_t      Places; // and those at the very same place below the pack's folder
        };

        const PackLibrary::List& List;
        const NameIndex&         Index;
        ESection                 Section = ESection::Library;
        size_t                   Folders = 0;
        std::map<uint32_t, std::unordered_set<std::string>> PackPlaces; // of the packs that were needed

        bool IsTheIndex() const { return Index.m_Totals.size() == List.Packs.size(); } // made for this list

        void Add(std::vector<uint32_t>& aPairs, const std::string& aIn, const Node& aMacro) const
        {
            const auto it = Index.m_Pairs.find(PairKey(Section, aIn, Lower(aMacro.Name)));
            if (it != Index.m_Pairs.end()) aPairs.push_back(it->second);
        }

        size_t CountPlaces(const Node& aNode, const std::string& aWay, const std::unordered_set<std::string>& aPlaces) const
        {
            size_t n = 0;
            for (const auto& c : aNode.Children)
            {
                const std::string way = aWay + kJoin + Lower(c->Name);
                if (c->IsMacro()) n += aPlaces.count(way);
                else if (!c->Pack) n += CountPlaces(*c, way, aPlaces);
            }
            return n;
        }

        size_t PlacesIn(const Node& aFolder, uint32_t aPack)
        {
            const auto made = PackPlaces.try_emplace(aPack);
            if (made.second)
                EachMacro(List.Packs[aPack], Section, [&](const std::vector<std::string>& aWay, const std::string& aMacro)
                {
                    std::string way;
                    for (size_t i = 1; i < aWay.size(); i++) way += kJoin + aWay[i];
                    made.first->second.insert(way + kJoin + aMacro);
                });
            return CountPlaces(aFolder, {}, made.first->second);
        }

        // The pairs of what's in aNode, for the folders around it. What fits in it goes to aOut, for one pack never two
        // folders inside each other: the one with more macros in their place, then more macros, then the inner one.
        std::vector<uint32_t> Walk(const Node& aNode, std::vector<Found>& aOut)
        {
            const size_t order = Folders++;
            const std::string name = Lower(aNode.Name);
            const bool canFit = aNode.IsFolder() && !aNode.IsChain();
            std::vector<uint32_t> around, own; // the macros right in it count under its name, or as the pack's folder's
            std::vector<Found> inside;
            for (const auto& c : aNode.Children)
            {
                if (c->IsMacro())
                {
                    Add(around, name, *c);
                    if (canFit) Add(own, {}, *c);
                }
                else if (!c->Pack)
                {
                    const std::vector<uint32_t> below = Walk(*c, inside);
                    around.insert(around.end(), below.begin(), below.end());
                    if (canFit) own.insert(own.end(), below.begin(), below.end());
                }
            }
            if (canFit) Fit(aNode, order, std::move(own), inside);
            aOut.insert(aOut.end(), inside.begin(), inside.end());
            return around;
        }

        void Fit(const Node& aFolder, size_t aOrder, std::vector<uint32_t> aPairs, std::vector<Found>& aInside)
        {
            std::sort(aPairs.begin(), aPairs.end());
            aPairs.erase(std::unique(aPairs.begin(), aPairs.end()), aPairs.end());
            std::map<uint32_t, size_t> common; // by pack
            for (const uint32_t pair : aPairs)
                for (const uint32_t pack : Index.m_Packs[pair]) common[pack]++;
            for (const auto& [pack, n] : common)
            {
                if (n * 2 < Index.m_Totals[pack][Number(Section)]) continue;
                const Found f{&aFolder, aOrder, pack, n, PlacesIn(aFolder, pack)};
                const auto innerIsBetter = [&f](const Found& i) { return i.Pack == f.Pack && std::tie(i.Places, i.Common) >= std::tie(f.Places, f.Common); };
                if (std::any_of(aInside.begin(), aInside.end(), innerIsBetter)) continue;
                aInside.erase(std::remove_if(aInside.begin(), aInside.end(), [&f](const Found& i) { return i.Pack == f.Pack; }), aInside.end());
                aInside.push_back(f);
            }
        }

        // The largest share of the pack first, then the most macros, then the first id.
        bool Better(const Found& aA, const Found& aB) const
        {
            const size_t a = aA.Common * Index.m_Totals[aB.Pack][Number(Section)], b = aB.Common * Index.m_Totals[aA.Pack][Number(Section)];
            if (a != b) return a > b;
            if (aA.Common != aB.Common) return aA.Common > aB.Common;
            return List.Packs[aA.Pack].Id < List.Packs[aB.Pack].Id;
        }

        void AddTo(std::vector<PackConnect::Fit>& aOut, const Node& aTop)
        {
            std::vector<Found> found;
            for (const auto& c : aTop.Children)
                if (!c->IsMacro() && !c->Pack) Walk(*c, found);
            std::map<size_t, Found> best; // by folder, in the library's order
            for (const Found& f : found)
                if (const auto added = best.try_emplace(f.Order, f); !added.second && Better(f, added.first->second)) added.first->second = f;
            for (const auto& b : best) aOut.push_back({b.second.Folder->Id, List.Packs[b.second.Pack].Id});
        }
    };

    std::vector<Fit> Find(const MacroTree::Tree& aTree, const PackLibrary::List& aList, const NameIndex& aIndex)
    {
        std::vector<Fit> out;
        for (const ESection section : kSections)
        {
            Finder finder{aList, aIndex, section};
            if (finder.IsTheIndex()) finder.AddTo(out, aTree.Top(section));
        }
        return out;
    }

    Match Compare(const Node& aMine, const Node& aPack)
    {
        const auto mine = PackUpdate::ByKey(aMine), pack = PackUpdate::ByKey(aPack);
        Match m;
        m.Exact = mine.size() == pack.size();
        for (const auto& [key, node] : pack)
        {
            const auto it = mine.find(key);
            const bool same = it != mine.end() && PackUpdate::SameContent(*it->second, *node);
            m.Exact = m.Exact && same;
            if (same && node->IsMacro()) m.Same++;
        }
        return m;
    }
}
