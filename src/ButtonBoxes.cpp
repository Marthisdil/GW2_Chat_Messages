// SPDX-License-Identifier: LGPL-3.0-only
#include "ButtonBoxes.h"

#include <algorithm>

#include <nlohmann/json.hpp>

#include "Localization.h"
#include "MacroTree.h"
#include "OnScreenButtons.h"
#include "PathText.h"
#include "SavedPlace.h"

namespace ButtonBoxes
{
    namespace
    {
        // The text's characters. Broken UTF-8 is left out.
        std::vector<uint32_t> Characters(const std::string& aText)
        {
            const std::wstring wide = PathText::ToWide(aText); // a bad sequence becomes U+FFFD
            std::vector<uint32_t> out;
            out.reserve(wide.size());
            for (size_t i = 0; i < wide.size(); i++)
            {
                uint32_t cp = static_cast<char16_t>(wide[i]);
                if (cp >= 0xD800 && cp <= 0xDBFF && i + 1 < wide.size())
                    cp = 0x10000 + ((cp - 0xD800) << 10) + (static_cast<char16_t>(wide[++i]) - 0xDC00u);
                if (cp != 0xFFFD) out.push_back(cp);
            }
            return out;
        }

        std::string Text(const std::vector<uint32_t>& aCharacters)
        {
            std::wstring wide;
            for (uint32_t cp : aCharacters)
            {
                if (cp >= 0x10000)
                {
                    wide += static_cast<wchar_t>(0xD800 + ((cp - 0x10000) >> 10));
                    wide += static_cast<wchar_t>(0xDC00 + ((cp - 0x10000) & 0x3FF));
                }
                else wide += static_cast<wchar_t>(cp);
            }
            return PathText::FromWide(wide);
        }

        bool IsControl(uint32_t cp) { return cp < 0x20 || (cp >= 0x7F && cp <= 0x9F) || cp == 0x2028 || cp == 0x2029; }

        // Characters nobody sees: zero-width ones, direction marks, fillers, variation selectors, tags.
        // Not the private ones (U+E000 on): the game symbols are saved as those.
        bool IsInvisible(uint32_t cp)
        {
            return cp == 0x00AD || cp == 0x034F || cp == 0x061C || cp == 0x115F || cp == 0x1160 || cp == 0x17B4 || cp == 0x17B5 ||
                   (cp >= 0x180B && cp <= 0x180F) || (cp >= 0x200B && cp <= 0x200F) || (cp >= 0x202A && cp <= 0x202E) ||
                   (cp >= 0x2060 && cp <= 0x206F) || cp == 0x2800 || cp == 0x3164 || (cp >= 0xFE00 && cp <= 0xFE0F) || cp == 0xFEFF ||
                   cp == 0xFFA0 || (cp >= 0xFFF9 && cp <= 0xFFFB) || cp >= 0xE0000;
        }

        int ReadInt(const nlohmann::json& aObj, const char* aKey, int aMin, int aMax, int aDefault)
        {
            const auto it = aObj.find(aKey);
            if (it == aObj.end() || !it->is_number_integer()) return aDefault;
            const int64_t v = it->get<int64_t>(); // a number too big for it comes out negative
            return v >= aMin && v <= aMax ? static_cast<int>(v) : aDefault;
        }

        std::string ReadText(const nlohmann::json& aObj, const char* aKey)
        {
            const auto it = aObj.find(aKey);
            return it != aObj.end() && it->is_string() ? it->get<std::string>() : std::string();
        }

        const Square* FindIn(const Box& aBox, uint64_t aItem)
        {
            for (const Square& s : aBox.Squares)
                if (s.Id == aItem) return &s;
            return nullptr;
        }
    }

    std::string CleanName(const std::string& aName)
    {
        std::vector<uint32_t> cps = Characters(aName);
        for (uint32_t& cp : cps)
            if (IsControl(cp)) cp = ' ';
        const auto trimEnd = [&cps]() { while (!cps.empty() && cps.back() == ' ') cps.pop_back(); };
        cps.erase(cps.begin(), std::find_if(cps.begin(), cps.end(), [](uint32_t cp) { return cp != ' '; }));
        if (cps.size() > kMaxName) cps.resize(kMaxName);
        trimEnd();
        return Text(cps);
    }

    std::string CleanLabel(const std::string& aLabel)
    {
        std::vector<uint32_t> out;
        for (uint32_t cp : Characters(aLabel))
        {
            if (IsControl(cp) || IsInvisible(cp)) continue;
            if (out.size() >= kMaxLabel) break;
            out.push_back(cp);
        }
        return Text(out);
    }

    // --- The saved list ---------------------------------------------------------------------------

    void List::FromJson(const nlohmann::json& aJson)
    {
        m_Boxes.clear();
        m_Gen++;
        if (!aJson.is_array()) return;
        size_t places = 0;
        for (const nlohmann::json& j : aJson)
        {
            if (m_Boxes.size() >= kMaxBoxes) break;
            Box b;
            if (!j.is_object() || !SavedPlace::ReadId(j, b.Id) || Find(b.Id)) continue;
            b.Name = CleanName(ReadText(j, "name"));
            if (b.Name.empty()) b.Name = TR("Button box");
            b.Shown    = SavedPlace::ReadBool(j, "shown", true);
            b.Locked   = SavedPlace::ReadBool(j, "locked", false);
            b.ShowName = SavedPlace::ReadBool(j, "show_name", true);
            b.Columns  = ReadInt(j, "columns", kMinColumns, kMaxColumns, kDefaultColumns);
            b.SquarePx = ReadInt(j, "square", kMinSquare, kMaxSquare, kDefaultSquare);
            b.Place    = SavedPlace::ReadPlace(j);
            const auto squares = j.find("squares");
            if (squares != j.end() && squares->is_array())
                for (const nlohmann::json& js : *squares)
                {
                    if (places >= OnScreenButtons::kMaxButtons) break;
                    Square s;
                    if (!js.is_object() || !SavedPlace::ReadId(js, s.Id) || FindIn(b, s.Id)) continue;
                    s.Label  = CleanLabel(ReadText(js, "label"));
                    s.Colour = ReadText(js, "colour");
                    if (!MacroTree::ValidColourKey(s.Colour)) s.Colour.clear();
                    b.Squares.push_back(std::move(s));
                    places++;
                }
            m_Boxes.push_back(std::move(b));
        }
    }

    nlohmann::json List::ToJson() const
    {
        nlohmann::json out = nlohmann::json::array();
        for (const Box& b : m_Boxes)
        {
            nlohmann::json squares = nlohmann::json::array();
            for (const Square& s : b.Squares)
            {
                nlohmann::json js{{"id", SavedPlace::IdText(s.Id)}};
                if (!s.Label.empty()) js["label"] = s.Label;
                if (!s.Colour.empty()) js["colour"] = s.Colour;
                squares.push_back(std::move(js));
            }
            nlohmann::json j{{"id", SavedPlace::IdText(b.Id)}, {"name", b.Name}, {"shown", b.Shown}, {"locked", b.Locked},
                             {"show_name", b.ShowName}, {"columns", b.Columns}, {"square", b.SquarePx}};
            j["squares"] = std::move(squares);
            SavedPlace::WritePlace(j, b.Place);
            out.push_back(std::move(j));
        }
        return out;
    }

    const Box* List::Find(uint64_t aBox) const
    {
        for (const Box& b : m_Boxes)
            if (b.Id == aBox) return &b;
        return nullptr;
    }

    Box* List::FindMutable(uint64_t aBox) { return const_cast<Box*>(Find(aBox)); }

    const Square* List::FindSquare(uint64_t aBox, uint64_t aItem) const
    {
        const Box* b = Find(aBox);
        return b ? FindIn(*b, aItem) : nullptr;
    }

    size_t List::CountSquares() const
    {
        size_t n = 0;
        for (const Box& b : m_Boxes) n += b.Squares.size();
        return n;
    }

    bool List::HasItem(uint64_t aItem) const
    {
        return std::any_of(m_Boxes.begin(), m_Boxes.end(), [&](const Box& b) { return FindIn(b, aItem) != nullptr; });
    }

    // --- Changes ----------------------------------------------------------------------------------

    bool List::AddBox(uint64_t aNewId, const std::string& aName)
    {
        Box b;
        b.Id   = aNewId;
        b.Name = CleanName(aName);
        if (aNewId == 0 || b.Name.empty() || m_Boxes.size() >= kMaxBoxes || Find(aNewId)) return false;
        m_Boxes.push_back(std::move(b));
        m_Gen++;
        return true;
    }

    bool List::RemoveBox(uint64_t aBox)
    {
        const auto it = std::find_if(m_Boxes.begin(), m_Boxes.end(), [&](const Box& b) { return b.Id == aBox; });
        if (it == m_Boxes.end()) return false;
        m_Boxes.erase(it);
        m_Gen++;
        return true;
    }

    EAdd List::Add(uint64_t aBox, uint64_t aItem, size_t aAt, size_t aOthers)
    {
        Box* b = FindMutable(aBox);
        if (!b || aItem == 0) return EAdd::NoBox;
        if (b->Locked) return EAdd::Locked;
        if (FindIn(*b, aItem)) return EAdd::AlreadyThere;
        if (CountSquares() + aOthers >= OnScreenButtons::kMaxButtons) return EAdd::Full;
        Square s;
        s.Id = aItem;
        b->Squares.insert(b->Squares.begin() + static_cast<std::ptrdiff_t>(std::min(aAt, b->Squares.size())), std::move(s));
        m_Gen++;
        return EAdd::Added;
    }

    bool List::Move(uint64_t aBox, uint64_t aItem, size_t aGap)
    {
        Box* b = FindMutable(aBox);
        const Square* s = b && !b->Locked ? FindIn(*b, aItem) : nullptr;
        if (!s) return false;
        const size_t from = static_cast<size_t>(s - b->Squares.data());
        const size_t gap  = std::min(aGap, b->Squares.size());
        if (gap == from || gap == from + 1) return false; // the gaps beside the square itself
        const auto at = b->Squares.begin();
        const auto pos = [&](size_t i) { return at + static_cast<std::ptrdiff_t>(i); };
        if (gap > from) std::rotate(pos(from), pos(from + 1), pos(gap));
        else std::rotate(pos(gap), pos(from), pos(from + 1));
        m_Gen++;
        return true;
    }

    bool List::Take(uint64_t aBox, uint64_t aItem)
    {
        Box* b = FindMutable(aBox);
        const Square* s = b && !b->Locked ? FindIn(*b, aItem) : nullptr;
        if (!s) return false;
        b->Squares.erase(b->Squares.begin() + (s - b->Squares.data()));
        m_Gen++;
        return true;
    }

    bool List::RemoveItem(uint64_t aItem)
    {
        bool changed = false;
        for (Box& b : m_Boxes)
            if (const Square* s = FindIn(b, aItem))
            {
                b.Squares.erase(b.Squares.begin() + (s - b.Squares.data()));
                changed = true;
            }
        if (changed) m_Gen++;
        return changed;
    }

    bool List::SetLook(uint64_t aBox, uint64_t aItem, const std::string& aLabel, const std::string& aColour)
    {
        Square* s = const_cast<Square*>(FindSquare(aBox, aItem));
        const std::string label = CleanLabel(aLabel);
        const std::string colour = MacroTree::ValidColourKey(aColour) ? aColour : std::string();
        if (!s || (s->Label == label && s->Colour == colour)) return false;
        s->Label  = label;
        s->Colour = colour;
        m_Gen++;
        return true;
    }

    template <typename T>
    bool List::Set(uint64_t aBox, T Box::*aField, const T& aValue)
    {
        Box* b = FindMutable(aBox);
        if (!b || b->*aField == aValue) return false;
        b->*aField = aValue;
        m_Gen++;
        return true;
    }

    bool List::Rename(uint64_t aBox, const std::string& aName)
    {
        const std::string name = CleanName(aName);
        return !name.empty() && Set(aBox, &Box::Name, name);
    }

    bool List::SetShown(uint64_t aBox, bool aOn) { return Set(aBox, &Box::Shown, aOn); }
    bool List::SetLocked(uint64_t aBox, bool aOn) { return Set(aBox, &Box::Locked, aOn); }
    bool List::SetShowName(uint64_t aBox, bool aOn) { return Set(aBox, &Box::ShowName, aOn); }
    bool List::SetColumns(uint64_t aBox, int aColumns) { return Set(aBox, &Box::Columns, std::clamp(aColumns, kMinColumns, kMaxColumns)); }
    bool List::SetSquarePx(uint64_t aBox, int aSquarePx) { return Set(aBox, &Box::SquarePx, std::clamp(aSquarePx, kMinSquare, kMaxSquare)); }

    bool List::SetPlace(uint64_t aBox, const Spot& aPlace)
    {
        Box* b = FindMutable(aBox);
        if (!b || !aPlace.Valid) return false;
        b->Place = aPlace;
        m_Gen++;
        return true;
    }
}
