// SPDX-License-Identifier: LGPL-3.0-only
#include "BoxSymbols.h"

#include <algorithm>
#include <utility>

#include <nlohmann/json.hpp>

#include "CharPicker.h"
#include "ChatLine.h"
#include "Search.h"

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

    // --- What's saved ---------------------------------------------------------------------------

    namespace
    {
        // GroupCount() for a key that isn't one.
        size_t GroupOf(const std::string& aKey)
        {
            size_t g = 0;
            while (g < GroupCount() && aKey != Groups()[g].Key) g++;
            return g;
        }
    }

    Saved::Saved()
    {
        for (size_t g = 0; g < GroupCount(); g++) m_Folded.push_back(Groups()[g].StartsFolded);
    }

    void Saved::Picked(uint32_t aCp)
    {
        if (!Find(aCp)) return;
        m_Recent.erase(std::remove(m_Recent.begin(), m_Recent.end(), aCp), m_Recent.end());
        m_Recent.insert(m_Recent.begin(), aCp);
        if (m_Recent.size() > kMaxRecent) m_Recent.resize(kMaxRecent);
    }

    bool Saved::Folded(const char* aKey) const
    {
        const size_t g = GroupOf(aKey);
        return g < m_Folded.size() && m_Folded[g];
    }

    void Saved::SetFolded(const char* aKey, bool aOn)
    {
        const size_t g = GroupOf(aKey);
        if (g < m_Folded.size()) m_Folded[g] = aOn;
    }

    void Saved::FromJson(const nlohmann::json& aJson)
    {
        *this = Saved{};
        if (!aJson.is_object()) return;
        constexpr size_t kMaxLooked = 100; // the rest of a long list isn't ours
        const auto recent = aJson.find("recent");
        if (recent != aJson.end() && recent->is_array())
        {
            size_t looked = 0;
            for (const nlohmann::json& j : *recent)
            {
                if (m_Recent.size() >= kMaxRecent || ++looked > kMaxLooked) break;
                const uint32_t cp = j.is_string() ? SymbolOf(j.get_ref<const std::string&>()) : 0;
                if (cp && std::find(m_Recent.begin(), m_Recent.end(), cp) == m_Recent.end()) m_Recent.push_back(cp);
            }
        }
        const auto folded = aJson.find("folded");
        if (folded != aJson.end() && folded->is_array())
        {
            std::fill(m_Folded.begin(), m_Folded.end(), false);
            size_t looked = 0;
            for (const nlohmann::json& j : *folded)
            {
                if (++looked > kMaxLooked) break;
                if (j.is_string()) SetFolded(j.get_ref<const std::string&>().c_str(), true);
            }
        }
    }

    nlohmann::json Saved::ToJson() const
    {
        nlohmann::json recent = nlohmann::json::array(), folded = nlohmann::json::array();
        for (uint32_t cp : m_Recent) recent.push_back(CharPicker::Utf8(cp));
        for (size_t g = 0; g < m_Folded.size(); g++)
            if (m_Folded[g]) folded.push_back(Groups()[g].Key);
        return {{"recent", std::move(recent)}, {"folded", std::move(folded)}};
    }

    // --- What the list shows --------------------------------------------------------------------

    std::vector<ViewGroup> Build(const std::string& aSearch, const Saved& aSaved)
    {
        const std::string      query = Search::Fold(Search::Trim(aSearch));
        std::vector<ViewGroup> view;
        for (size_t g = 0; g < GroupCount(); g++)
        {
            const Group& group = Groups()[g];
            ViewGroup    out;
            out.What = &group;
            out.Open = !query.empty() || !aSaved.Folded(group.Key);
            for (size_t p = 0; out.Open && p < group.Count; p++)
            {
                const Part& part = group.Parts[p];
                ViewPart    shown;
                shown.Label = part.Label;
                for (size_t s = 0; s < part.Count; s++)
                    if (query.empty() || Search::Fold(part.Symbols[s].Name).find(query) != std::string::npos) shown.Symbols.push_back(&part.Symbols[s]);
                if (!shown.Symbols.empty()) out.Parts.push_back(std::move(shown));
            }
            if (query.empty() || !out.Parts.empty()) view.push_back(std::move(out));
        }
        return view;
    }
}
