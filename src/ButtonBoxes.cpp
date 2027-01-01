// SPDX-License-Identifier: LGPL-3.0-only
#include "ButtonBoxes.h"

#include <algorithm>
#include <cmath>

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

    // --- A square's look ----------------------------------------------------------------------------

    namespace
    {
        // Unicode's private characters: the game symbols' numbers, and another font's own characters.
        bool IsPrivate(uint32_t cp) { return cp >= 0xE000 && cp <= 0xF8FF; }
        bool IsSpace(uint32_t cp) { return cp == ' ' || cp == 0xA0 || cp == 0x3000 || IsControl(cp); }
        // A sign rather than a letter, a digit or a symbol: "(", ":", "-" ...
        bool IsSign(uint32_t cp)
        {
            return cp < 0x80 && !(cp >= '0' && cp <= '9') && !(cp >= 'A' && cp <= 'Z') && !(cp >= 'a' && cp <= 'z');
        }
    }

    std::string DefaultLabel(const std::string& aName, const CanDraw& aCanDraw)
    {
        std::vector<std::vector<uint32_t>> words(1); // what can be drawn of each word, without its signs
        std::vector<uint32_t> signs;
        for (uint32_t cp : Characters(aName))
        {
            if (IsSpace(cp))
            {
                if (!words.back().empty()) words.emplace_back();
            }
            else if (IsInvisible(cp) || IsPrivate(cp) || !aCanDraw(cp)) continue;
            else (IsSign(cp) ? signs : words.back()).push_back(cp);
        }
        if (words.back().empty()) words.pop_back();
        std::vector<uint32_t> out;
        if (words.size() >= 2) out = {words[0][0], words[1][0]};
        else out = words.empty() ? signs : words[0];
        if (out.size() > 2) out.resize(2);
        if (out.empty()) out.push_back(aCanDraw(0x2022) ? 0x2022 : '.');
        return Text(out);
    }

    std::string LabelOf(const Square& aSquare, const std::string& aName, const CanDraw& aCanDraw)
    {
        std::vector<uint32_t> out;
        bool seen = false; // more than spaces
        for (uint32_t cp : Characters(CleanLabel(aSquare.Label)))
        {
            if (!IsSpace(cp) && !aCanDraw(cp)) continue;
            out.push_back(cp);
            seen = seen || !IsSpace(cp);
        }
        return seen ? Text(out) : DefaultLabel(aName, aCanDraw);
    }

    bool DarkText(float aR, float aG, float aB)
    {
        const float light = CustomColour::Luminance(aR, aG, aB);
        return CustomColour::Contrast(light, 0.0f) > CustomColour::Contrast(light, 1.0f);
    }

    CustomColour::Rgb LabelColour(const std::string& aInk, bool aOwnColour, float aR, float aG, float aB)
    {
        constexpr CustomColour::Rgb kBlack{0, 0, 0}, kWhite{255, 255, 255};
        CustomColour::Rgb own;
        if (aOwnColour && aInk == kInkWhite) return kWhite;
        if (aOwnColour && aInk == kInkBlack) return kBlack;
        if (aOwnColour && CustomColour::FromKey(aInk, own)) return own;
        return DarkText(aR, aG, aB) ? kBlack : kWhite;
    }

    // --- A schedule's square ------------------------------------------------------------------------

    void Follow(SquareBox& aState, const List& aList, uint64_t aItem, const TurnFacts& aFacts)
    {
        if (aList.HostOf(aItem, 0) == 0)
        {
            aState = {};
            return;
        }
        if (aState.Host == 0) aState.Out = aFacts.Awaits;
        else
        {
            if (aFacts.Answered != aState.Answered) aState.Out = false;
            if (aFacts.Alert) aState.Out = true;
        }
        aState.Host     = aList.HostOf(aItem, aState.Out ? aState.Host : 0);
        aState.Answered = aFacts.Answered;
    }

    EBoxClick Click(SquareBox& aState, uint64_t aBox, unsigned aAnswered)
    {
        if (aState.Out && aState.Host != aBox) return EBoxClick::PointOut;
        aState.Out      = !aState.Out;
        aState.Host     = aBox;
        aState.Answered = aAnswered;
        return aState.Out ? EBoxClick::Out : EBoxClick::Tucked;
    }

    ScheduleLook LookOf(const ScheduleFacts& f, int aSquarePx)
    {
        ScheduleLook l;
        if (!f.Exists || (!f.On && !f.CanOpen)) l.Greyed = true;
        else if (!f.On) l.Dimmed = l.BrightMark = true;
        else
        {
            l.Gold      = f.Awaits;
            l.Countdown = f.Waiting && aSquarePx >= kCountdownSquare;
        }
        return l;
    }

    // --- The grid -----------------------------------------------------------------------------------

    Grid MakeGrid(size_t aCount, int aColumns, float aSquare, float aGap, float aMaxWidth, float aMaxHeight)
    {
        Grid g;
        g.Square = aSquare;
        g.Gap    = aGap;
        const int   count = std::max(1, static_cast<int>(aCount));
        const float step  = std::max(1.0f, aSquare + aGap);
        const auto  fits  = [&](float aRoom) { return std::max(1, static_cast<int>(std::min(1000.0f, (aRoom + aGap) / step))); };
        const int   rows  = fits(aMaxHeight);
        const int   tall  = (count + rows - 1) / rows; // the fewest columns that aren't too tall
        g.Columns = std::max(1, std::min({std::max(aColumns, tall), count, fits(aMaxWidth)}));
        g.Rows    = (count + g.Columns - 1) / g.Columns;
        g.Size    = {static_cast<float>(g.Columns) * step - aGap, static_cast<float>(g.Rows) * step - aGap};
        return g;
    }

    Rect SquareRect(const Grid& aGrid, size_t aIndex)
    {
        const size_t columns = static_cast<size_t>(aGrid.Columns);
        const float  step    = aGrid.Square + aGrid.Gap;
        const size_t row     = aIndex / columns;
        const Vec    at{static_cast<float>(aIndex % columns) * step, static_cast<float>(row) * step};
        return {at, {at.X + aGrid.Square, at.Y + aGrid.Square}};
    }

    size_t GapAt(const Grid& aGrid, size_t aCount, Vec aPoint)
    {
        if (aPoint.Y >= aGrid.Size.Y) return aCount;
        const float step = aGrid.Square + aGrid.Gap;
        const int   row  = std::clamp(static_cast<int>(aPoint.Y / step), 0, aGrid.Rows - 1);
        int         in   = 0; // the squares of that row whose middle is left of the point
        while (in < aGrid.Columns && static_cast<float>(in) * step + aGrid.Square * 0.5f < aPoint.X) in++;
        return std::min(static_cast<size_t>(row * aGrid.Columns + in), aCount);
    }

    // --- Windows beside a box -----------------------------------------------------------------------

    namespace
    {
        bool Overlap(const Rect& a, const Rect& b) { return a.Min.X < b.Max.X && a.Max.X > b.Min.X && a.Min.Y < b.Max.Y && a.Max.Y > b.Min.Y; }
        Rect RectAt(Vec aPos, Vec aSize) { return {aPos, {aPos.X + aSize.X, aPos.Y + aSize.Y}}; }

        // The first free place at aX, from aTop down, that's on the screen. False: the column is full,
        // and aNext is where the next one out can begin (past the windows in the way).
        bool FreeInColumn(float aX, float aTop, Vec aSize, const std::vector<Rect>& aOpen, Vec aScreen, float aGap, bool aRight,
                          float& aY, float& aNext)
        {
            aY    = std::max(0.0f, std::min(aTop, aScreen.Y - aSize.Y));
            aNext = aX;
            for (size_t tries = 0; tries <= aOpen.size(); tries++) // each window is passed once at most
            {
                const auto hit = std::find_if(aOpen.begin(), aOpen.end(), [&](const Rect& r) { return Overlap(r, RectAt({aX, aY}, aSize)); });
                if (hit == aOpen.end()) return true;
                const float beyond = aRight ? hit->Max.X + aGap : hit->Min.X - aGap - aSize.X;
                aNext = aRight ? std::max(aNext, beyond) : std::min(aNext, beyond);
                aY    = hit->Max.Y + aGap;
                if (aY + aSize.Y > aScreen.Y) return false;
            }
            return false;
        }
    }

    Vec BesidePos(const Rect& aBox, float aRowTop, Vec aTallest, const std::vector<Rect>& aOpen, Vec aScreen, float aGap)
    {
        const float right     = aBox.Max.X + aGap;
        const float left      = aBox.Min.X - aGap - aTallest.X;
        const bool  fitsRight = right + aTallest.X <= aScreen.X;
        const bool  fitsLeft  = left >= 0.0f;
        const bool  first     = fitsRight || (!fitsLeft && aScreen.X - aBox.Max.X >= aBox.Min.X); // the right side
        for (const bool onRight : {first, !first})
        {
            float x = onRight ? right : left;
            while (x >= 0.0f && x + aTallest.X <= aScreen.X)
            {
                float y = 0.0f, next = x;
                if (FreeInColumn(x, aRowTop, aTallest, aOpen, aScreen, aGap, onRight, y, next)) return {x, y};
                if (next == x) break;
                x = next;
            }
        }
        return QuickWindow::Clamp({first ? right : left, aRowTop}, aTallest, aScreen); // no free place: over something
    }

    Beside KeepBeside(const Rect& aBox, Vec aPos, Vec aSize)
    {
        Beside b;
        b.Placed   = true;
        b.OnLeft   = aPos.X < aBox.Min.X;
        b.Over     = Overlap(aBox, RectAt(aPos, aSize));
        b.Offset.X = b.OnLeft ? aPos.X + aSize.X - aBox.Min.X : aPos.X - aBox.Max.X;
        b.Offset.Y = aPos.Y - aBox.Min.Y;
        return b;
    }

    Vec BesideNow(const Beside& b, const Rect& aBox, Vec aSize, Vec aScreen)
    {
        const float x = b.OnLeft ? aBox.Min.X + b.Offset.X - aSize.X : aBox.Max.X + b.Offset.X;
        return QuickWindow::Clamp({x, aBox.Min.Y + b.Offset.Y}, aSize, aScreen);
    }

    bool NeedsNewPlace(const Beside& b, const Rect& aBox, Vec aPos, Vec aSize) { return !b.Over && Overlap(aBox, RectAt(aPos, aSize)); }

    // --- Dragging -----------------------------------------------------------------------------------

    uint64_t DropTarget(const std::vector<WindowAt>& aWindows)
    {
        for (const WindowAt& w : aWindows)
            if (!w.Dragged) return w.Box;
        return 0;
    }

    EDrag DragGoesOn(const DragFacts& f)
    {
        if (!f.Drawn || !f.ItemThere || f.Locked || !f.Pointer) return EDrag::Cancelled;
        return f.ButtonDown ? EDrag::GoesOn : EDrag::LetGo;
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
                    s.Ink = ReadText(js, "symbol_colour");
                    if (!MacroTree::ValidColourKey(s.Ink)) s.Ink.clear();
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
                if (!s.Ink.empty()) js["symbol_colour"] = s.Ink;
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

    size_t List::CountWithout(const std::vector<uint64_t>& aItems) const
    {
        return static_cast<size_t>(std::count_if(aItems.begin(), aItems.end(), [&](uint64_t id) { return !HasItem(id); }));
    }

    uint64_t List::HostOf(uint64_t aItem, uint64_t aKeep) const
    {
        uint64_t first = 0;
        for (const Box& b : m_Boxes)
        {
            if (!b.Shown || !FindIn(b, aItem)) continue;
            if (b.Id == aKeep) return aKeep;
            if (first == 0) first = b.Id;
        }
        return first;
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

    EAdd List::MoveTo(uint64_t aBox, uint64_t aItem, uint64_t aToBox, size_t aAt)
    {
        Box* from = FindMutable(aBox);
        Box* to   = FindMutable(aToBox);
        const Square* s = from ? FindIn(*from, aItem) : nullptr;
        if (!s || !to) return EAdd::NoBox;
        if (from->Locked || to->Locked) return EAdd::Locked;
        if (FindIn(*to, aItem)) return EAdd::AlreadyThere;
        to->Squares.insert(to->Squares.begin() + static_cast<std::ptrdiff_t>(std::min(aAt, to->Squares.size())), *s);
        from->Squares.erase(from->Squares.begin() + (s - from->Squares.data()));
        m_Gen++;
        return EAdd::Added;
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

    bool List::SetLook(uint64_t aBox, uint64_t aItem, const std::string& aLabel, const std::string& aColour, const std::string& aInk)
    {
        Square* s = const_cast<Square*>(FindSquare(aBox, aItem));
        const std::string label = CleanLabel(aLabel);
        const std::string colour = MacroTree::ValidColourKey(aColour) ? aColour : std::string();
        const std::string ink = MacroTree::ValidColourKey(aInk) ? aInk : std::string();
        if (!s || (s->Label == label && s->Colour == colour && s->Ink == ink)) return false;
        s->Label  = label;
        s->Colour = colour;
        s->Ink    = ink;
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
