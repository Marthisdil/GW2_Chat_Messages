// SPDX-License-Identifier: LGPL-3.0-only
#include "QuickLists.h"

#include <algorithm>
#include <cstdio>
#include <string>

#include <nlohmann/json.hpp>

static_assert(QuickLists::kMaxFavourites == static_cast<int>(MacroTree::kMaxPinned), "the two limits go together");

namespace
{
    bool ParseId(const std::string& s, uint64_t& aOut)
    {
        if (s.size() != 16) return false;
        uint64_t v = 0;
        for (char c : s)
        {
            int d;
            if (c >= '0' && c <= '9') d = c - '0';
            else if (c >= 'a' && c <= 'f') d = c - 'a' + 10;
            else if (c >= 'A' && c <= 'F') d = c - 'A' + 10;
            else return false;
            v = (v << 4) | static_cast<uint64_t>(d);
        }
        if (v == 0) return false;
        aOut = v;
        return true;
    }

    using ActiveFn = std::function<bool(const MacroTree::Node&)>;

    struct Collected
    {
        const std::vector<uint64_t>&          PinnedIds;
        std::vector<QuickLists::Favourite>    Pinned;   // indexed like PinnedIds; Item null = not found
        std::vector<QuickLists::Favourite>    Others;   // the unpinned favourites, tree order, capped
        size_t                                FoundPinned = 0;
        explicit Collected(const std::vector<uint64_t>& aIds) : PinnedIds(aIds), Pinned(aIds.size()) {}
        bool Done() const
        {
            return FoundPinned >= PinnedIds.size() && Others.size() >= static_cast<size_t>(QuickLists::kMaxFavourites);
        }
    };

    // The trees, in the order the unpinned favourites are listed in.
    constexpr MacroTree::ESection kOrder[] = {MacroTree::ESection::Library, MacroTree::ESection::Chains,
                                              MacroTree::ESection::ScheduleChains, MacroTree::ESection::Scheduled};

    void CollectFavourites(const MacroTree::Node& aFolder, MacroTree::ESection aSection, const ActiveFn& aActive, Collected& aOut)
    {
        for (const auto& c : aFolder.Children)
        {
            if (aOut.Done()) return;
            if (c->Favourite && MacroTree::CanBeFavourite(aSection, *c))
            {
                const auto at = std::find(aOut.PinnedIds.begin(), aOut.PinnedIds.end(), c->Id);
                const bool pinned = c->Id != 0 && at != aOut.PinnedIds.end();
                if (pinned || aOut.Others.size() < static_cast<size_t>(QuickLists::kMaxFavourites))
                {
                    const bool active = c->IsFolder() ? QuickLists::HasActive(*c, aActive) : (!aActive || aActive(*c));
                    QuickLists::Favourite f{c.get(), active, pinned};
                    if (pinned)
                    {
                        QuickLists::Favourite& slot = aOut.Pinned[static_cast<size_t>(at - aOut.PinnedIds.begin())];
                        if (!slot.Item) { slot = f; aOut.FoundPinned++; }
                    }
                    else aOut.Others.push_back(f);
                }
            }
            if (c->IsFolder()) CollectFavourites(*c, aSection, aActive, aOut); // a favourite inside a favourite folder too
        }
    }

    size_t CountIn(const MacroTree::Node& aFolder, MacroTree::ESection aSection)
    {
        size_t n = 0;
        for (const auto& c : aFolder.Children)
        {
            if (c->Favourite && MacroTree::CanBeFavourite(aSection, *c)) ++n;
            if (c->IsFolder()) n += CountIn(*c, aSection);
        }
        return n;
    }
}

void QuickLists::Recent::Sent(uint64_t aId)
{
    if (aId == 0) return;
    m_Ids.erase(std::remove(m_Ids.begin(), m_Ids.end(), aId), m_Ids.end());
    m_Ids.insert(m_Ids.begin(), aId);
    if (m_Ids.size() > static_cast<size_t>(kMaxRecent)) m_Ids.resize(kMaxRecent);
}

void QuickLists::Recent::FromJson(const nlohmann::json& aJson)
{
    m_Ids.clear();
    if (!aJson.is_array()) return;
    for (const nlohmann::json& j : aJson)
    {
        if (m_Ids.size() >= static_cast<size_t>(kMaxRecent)) break;
        uint64_t id = 0;
        if (!j.is_string() || !ParseId(j.get<std::string>(), id)) continue;
        if (std::find(m_Ids.begin(), m_Ids.end(), id) == m_Ids.end()) m_Ids.push_back(id);
    }
}

nlohmann::json QuickLists::Recent::ToJson() const
{
    nlohmann::json out = nlohmann::json::array();
    for (uint64_t id : m_Ids)
    {
        char buf[17];
        std::snprintf(buf, sizeof(buf), "%016llx", static_cast<unsigned long long>(id));
        out.push_back(buf);
    }
    return out;
}

int QuickLists::CountFromJson(const nlohmann::json& aJson)
{
    if (!aJson.is_number_integer()) return kDefaultRecent;
    if (aJson.is_number_unsigned())
    {
        const uint64_t v = aJson.get<uint64_t>();
        return v <= static_cast<uint64_t>(kMaxRecent) ? static_cast<int>(v) : kDefaultRecent;
    }
    const int64_t v = aJson.get<int64_t>();
    return v >= 0 && v <= kMaxRecent ? static_cast<int>(v) : kDefaultRecent;
}

size_t QuickLists::CountFavourites(const MacroTree::Tree& aTree)
{
    size_t n = 0;
    for (const MacroTree::ESection s : kOrder) n += CountIn(aTree.Top(s), s);
    return n;
}

bool QuickLists::CanAddFavourite(const MacroTree::Tree& aTree)
{
    return CountFavourites(aTree) < static_cast<size_t>(kMaxFavourites);
}

bool QuickLists::CanPin(const MacroTree::Tree& aTree, const MacroTree::Node& aNode)
{
    return aNode.Favourite || CanAddFavourite(aTree);
}

bool QuickLists::HasActive(const MacroTree::Node& aFolder, const std::function<bool(const MacroTree::Node&)>& aActive)
{
    for (const auto& c : aFolder.Children)
        if (c->IsMacro() ? (!aActive || aActive(*c)) : HasActive(*c, aActive)) return true;
    return false;
}

QuickLists::Lists QuickLists::Build(const MacroTree::Tree& aTree, const Recent& aRecent, int aRecentCount,
                                    const std::function<bool(const MacroTree::Node&)>& aActive)
{
    Lists out;
    Collected got(aTree.Pinned());
    for (const MacroTree::ESection s : kOrder) CollectFavourites(aTree.Top(s), s, aActive, got);
    for (const Favourite& f : got.Pinned)
        if (f.Item && out.Favourites.size() < static_cast<size_t>(kMaxFavourites)) out.Favourites.push_back(f);
    for (const Favourite& f : got.Others)
        if (out.Favourites.size() < static_cast<size_t>(kMaxFavourites)) out.Favourites.push_back(f);
    const size_t count = static_cast<size_t>(std::clamp(aRecentCount, 0, kMaxRecent));
    for (uint64_t id : aRecent.Ids())
    {
        if (out.Recent.size() >= count) break;
        const MacroTree::Node* n = aTree.Find(id);
        if (!n || !n->IsMacro() || n->Favourite || MacroTree::SectionOf(*n) != MacroTree::ESection::Library) continue;
        if (aActive && !aActive(*n)) continue;
        out.Recent.push_back(n);
    }
    return out;
}
