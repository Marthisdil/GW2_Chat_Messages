// SPDX-License-Identifier: LGPL-3.0-only
#include "CharPicker.h"

#include <algorithm>
#include <utility>

#include <nlohmann/json.hpp>

#include "ChatLine.h"
#include "CodePage.h"
#include "PasteRules.h"

namespace CharPicker
{
    const Char* Find(uint32_t aCp)
    {
        for (size_t t = 0; t < TabCount(); t++)
            for (size_t g = 0; g < Tabs()[t].Count; g++)
            {
                const Group& group = Tabs()[t].Groups[g];
                for (size_t c = 0; c < group.Count; c++)
                    if (group.Chars[c].Cp == aCp) return &group.Chars[c];
            }
        return nullptr;
    }

    EHow HowSent(uint32_t aCp, unsigned aCodePage)
    {
        // As SendPlan decides: typed when the code page has it, else pasted when it's allowed.
        if (CodePage::CanType(aCp, aCodePage)) return EHow::Typed;
        return PasteRules::Allowed(aCp) ? EHow::Pasted : EHow::No;
    }

    std::string Utf8(uint32_t aCp)
    {
        // Only the table's characters: below U+10000 and never a surrogate.
        std::string s;
        if (aCp < 0x80) s += static_cast<char>(aCp);
        else if (aCp < 0x800)
        {
            s += static_cast<char>(0xC0 | (aCp >> 6));
            s += static_cast<char>(0x80 | (aCp & 0x3F));
        }
        else
        {
            s += static_cast<char>(0xE0 | ((aCp >> 12) & 0x0F));
            s += static_cast<char>(0x80 | ((aCp >> 6) & 0x3F));
            s += static_cast<char>(0x80 | (aCp & 0x3F));
        }
        return s;
    }

    std::string AltCode(uint32_t aCp, unsigned aCodePage)
    {
        std::string bytes;
        if (!CodePage::ToBytes(Utf8(aCp), aCodePage, bytes) || bytes.size() != 1) return {};
        const unsigned byte = static_cast<unsigned char>(bytes[0]);
        return byte >= 128 ? "0" + std::to_string(byte) : std::string();
    }

    View Build(unsigned aCodePage, const std::function<bool(uint32_t)>& aHasGlyph)
    {
        View view;
        for (size_t t = 0; t < TabCount(); t++)
        {
            ViewTab tab;
            tab.Label = Tabs()[t].Label;
            bool any = false; // something this PC can send
            for (size_t g = 0; g < Tabs()[t].Count; g++)
            {
                const Group& from = Tabs()[t].Groups[g];
                ViewGroup group;
                group.Label = from.Label;
                for (size_t c = 0; c < from.Count; c++)
                {
                    const Char& ch = from.Chars[c];
                    if (!aHasGlyph(ch.Cp))
                    {
                        view.Lacking.push_back(ch.Cp);
                        continue;
                    }
                    Cell cell;
                    cell.What = &ch;
                    cell.How  = HowSent(ch.Cp, aCodePage);
                    cell.Text = Utf8(ch.Cp);
                    if (cell.How == EHow::Typed) cell.Alt = AltCode(ch.Cp, aCodePage);
                    any = any || cell.How != EHow::No;
                    group.Cells.push_back(std::move(cell));
                }
                if (!group.Cells.empty()) tab.Groups.push_back(std::move(group));
            }
            if (any) view.Tabs.push_back(std::move(tab));
        }
        std::sort(view.Lacking.begin(), view.Lacking.end());
        return view;
    }

    const Cell* FindCell(const View& aView, uint32_t aCp)
    {
        for (const ViewTab& t : aView.Tabs)
            for (const ViewGroup& g : t.Groups)
                for (const Cell& c : g.Cells)
                    if (c.What->Cp == aCp) return &c;
        return nullptr;
    }

    void Recent::Picked(uint32_t aCp)
    {
        if (!Find(aCp)) return;
        m_Chars.erase(std::remove(m_Chars.begin(), m_Chars.end(), aCp), m_Chars.end());
        m_Chars.insert(m_Chars.begin(), aCp);
        if (m_Chars.size() > kMaxRecent) m_Chars.resize(kMaxRecent);
    }

    void Recent::FromJson(const nlohmann::json& aJson)
    {
        m_Chars.clear();
        if (!aJson.is_array()) return;
        constexpr size_t kMaxLooked = kMaxRecent * 4; // the rest of a long list isn't ours
        size_t looked = 0;
        for (const nlohmann::json& j : aJson)
        {
            if (m_Chars.size() >= kMaxRecent || ++looked > kMaxLooked) break;
            if (!j.is_string()) continue;
            const std::string& s = j.get_ref<const std::string&>();
            if (s.empty() || s.size() > 4) continue;
            uint32_t cp = 0;
            if (ChatLine::CodePointAt(s, 0, cp) != s.size() || !Find(cp)) continue;
            if (std::find(m_Chars.begin(), m_Chars.end(), cp) == m_Chars.end()) m_Chars.push_back(cp);
        }
    }

    nlohmann::json Recent::ToJson() const
    {
        nlohmann::json list = nlohmann::json::array();
        for (uint32_t cp : m_Chars) list.push_back(Utf8(cp));
        return list;
    }

    Range Snap(const std::string& aText, size_t aFrom, size_t aTo)
    {
        auto snap = [&aText](size_t aAt) {
            if (aAt >= aText.size()) return aText.size();
            // A UTF-8 character has at most three bytes after its first one.
            for (size_t back = 0; back <= 3 && back <= aAt; back++)
            {
                uint32_t cp = 0;
                const size_t start = aAt - back;
                if ((static_cast<unsigned char>(aText[start]) & 0xC0) == 0x80) continue; // inside one
                return ChatLine::CodePointAt(aText, start, cp) > back ? start : aAt;
            }
            return aAt; // not UTF-8: every byte is a character of its own (as CodePointAt sees it)
        };
        Range r{snap(aFrom), snap(aTo)};
        if (r.Start > r.End) std::swap(r.Start, r.End);
        return r;
    }

    Range Insert(std::string& aText, const Range& aAt, uint32_t aCp)
    {
        const Range at = Snap(aText, aAt.Start, aAt.End);
        const std::string put = Utf8(aCp);
        aText.replace(at.Start, at.End - at.Start, put);
        const size_t after = at.Start + put.size();
        return {after, after};
    }

    void Caret::Note(uint64_t aMacro, int aLine, const std::string& aText, size_t aFrom, size_t aTo)
    {
        m_Known = true;
        m_Macro = aMacro;
        m_Line  = aLine;
        if (m_Text != aText) m_Text = aText; // no copy on the frames nothing was typed
        m_At    = Snap(aText, aFrom, aTo);
    }

    Range Caret::In(uint64_t aMacro, int aLine, const std::string& aText) const
    {
        if (IsFor(aMacro, aLine, aText)) return m_At;
        return {aText.size(), aText.size()};
    }

    bool Caret::IsFor(uint64_t aMacro, int aLine, const std::string& aText) const
    {
        return m_Known && m_Macro == aMacro && m_Line == aLine && m_Text == aText;
    }
}
