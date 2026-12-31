// SPDX-License-Identifier: LGPL-3.0-only
#include "OnScreenButtons.h"

#include <algorithm>

#include <nlohmann/json.hpp>

#include "SavedPlace.h"

namespace OnScreenButtons
{
    namespace
    {
        bool IsContinuation(unsigned char c) { return (c & 0xC0) == 0x80; }
    }

    // --- The saved list ---------------------------------------------------------------------------

    void List::FromJson(const nlohmann::json& aJson)
    {
        m_Entries.clear();
        m_Gen++;
        if (!aJson.is_array()) return;
        for (const nlohmann::json& j : aJson)
        {
            if (m_Entries.size() >= kMaxButtons) break;
            if (!j.is_object()) continue;
            Entry e;
            if (!SavedPlace::ReadId(j, e.Id)) continue;
            if (Find(e.Id)) continue;
            e.Place  = SavedPlace::ReadPlace(j);
            e.Locked = SavedPlace::ReadBool(j, "locked", false);
            e.Shown  = SavedPlace::ReadBool(j, "shown", true);
            m_Entries.push_back(e);
        }
    }

    nlohmann::json List::ToJson() const
    {
        nlohmann::json out = nlohmann::json::array();
        for (const Entry& e : m_Entries)
        {
            nlohmann::json j{{"id", SavedPlace::IdText(e.Id)}, {"locked", e.Locked}, {"shown", e.Shown}};
            SavedPlace::WritePlace(j, e.Place);
            out.push_back(std::move(j));
        }
        return out;
    }

    const Entry* List::Find(uint64_t aId) const
    {
        for (const Entry& e : m_Entries)
            if (e.Id == aId) return &e;
        return nullptr;
    }

    Entry* List::FindMutable(uint64_t aId)
    {
        for (Entry& e : m_Entries)
            if (e.Id == aId) return &e;
        return nullptr;
    }

    bool List::IsShown(uint64_t aId) const
    {
        const Entry* e = Find(aId);
        return e && e->Shown;
    }

    size_t List::CountShown() const
    {
        return static_cast<size_t>(std::count_if(m_Entries.begin(), m_Entries.end(), [](const Entry& e) { return e.Shown; }));
    }

    ESet List::SetShown(uint64_t aId, bool aOn, size_t aOthers)
    {
        if (aId == 0) return ESet::Unchanged;
        Entry* e = FindMutable(aId);
        if (e ? e->Shown == aOn : !aOn) return ESet::Unchanged;
        if (aOn && CountShown() + aOthers >= kMaxButtons) return ESet::Full;
        if (e) e->Shown = aOn;
        else
        {
            // Every entry is kept, but one is hidden: the oldest of those makes room (its place is lost).
            if (m_Entries.size() >= kMaxButtons)
                m_Entries.erase(std::find_if(m_Entries.begin(), m_Entries.end(), [](const Entry& x) { return !x.Shown; }));
            Entry added;
            added.Id = aId;
            m_Entries.push_back(added);
        }
        m_Gen++;
        return ESet::Changed;
    }

    bool List::SetLocked(uint64_t aId, bool aOn)
    {
        Entry* e = FindMutable(aId);
        if (!e || e->Locked == aOn) return false;
        e->Locked = aOn;
        m_Gen++;
        return true;
    }

    bool List::SetPlace(uint64_t aId, const Spot& aPlace)
    {
        Entry* e = FindMutable(aId);
        if (!e || !aPlace.Valid) return false;
        e->Place = aPlace;
        m_Gen++;
        return true;
    }

    bool List::Remove(uint64_t aId)
    {
        const auto it = std::find_if(m_Entries.begin(), m_Entries.end(), [&](const Entry& e) { return e.Id == aId; });
        if (it == m_Entries.end()) return false;
        m_Entries.erase(it);
        m_Gen++;
        return true;
    }

    bool ShownFromSettings(const nlohmann::json& aSettings)
    {
        if (!aSettings.is_object()) return true;
        const auto it = aSettings.find(kShownSetting);
        return it == aSettings.end() || !it->is_boolean() || it->get<bool>();
    }

    bool Visible(bool aAllShown, bool aEntryShown, bool aInGameplay) { return aAllShown && aEntryShown && aInGameplay; }

    // --- Placement --------------------------------------------------------------------------------

    Vec DefaultPos(size_t aIndex, Vec aSize, Vec aScreen, float aStep)
    {
        const float step = static_cast<float>(aIndex % 10) * std::max(0.0f, aStep); // ten, then from the top again
        const Vec p{aScreen.X * 0.4f + step, aScreen.Y * 0.35f + step};
        return QuickWindow::Clamp(p, aSize, aScreen);
    }

    Vec ButtonPos(const Entry& aEntry, size_t aIndex, Vec aSize, Vec aScreen, float aStep)
    {
        if (!aEntry.Place.Valid) return DefaultPos(aIndex, aSize, aScreen, aStep);
        return QuickWindow::AtSpot(aEntry.Place, aSize, aScreen, DefaultPos(aIndex, aSize, aScreen, aStep));
    }

    Vec FolderWindowPos(Vec aButtonMin, Vec aButtonMax, Vec aSize, Vec aScreen, float aGap)
    {
        const float right     = aButtonMax.X + aGap;
        const float left      = aButtonMin.X - aGap - aSize.X;
        const bool  fitsRight = right + aSize.X <= aScreen.X;
        const bool  fitsLeft  = left >= 0.0f;
        float x;
        if (fitsRight) x = right;
        else if (fitsLeft) x = left;
        else x = (aScreen.X - aButtonMax.X) >= aButtonMin.X ? right : left; // the side with more room
        return QuickWindow::Clamp({x, aButtonMin.Y}, aSize, aScreen);
    }

    float FolderMaxHeight(float aScreenH) { return QuickWindow::MaxHeight(aScreenH); }

    bool PressStartedIn(Vec aPress, Vec aMin, Vec aMax)
    {
        // ImRect::Contains: min inclusive, max exclusive. A press never seen is far off (-FLT_MAX).
        return aPress.X >= aMin.X && aPress.Y >= aMin.Y && aPress.X < aMax.X && aPress.Y < aMax.Y;
    }

    // --- States -----------------------------------------------------------------------------------

    EState StateOf(const Facts& f)
    {
        if (f.InTrash) return EState::Trashed;
        if (!f.Exists) return EState::Missing;
        if (f.IsChain && !f.HasSteps) return EState::Empty;
        if (f.IsFolder && !f.IsChain) return f.HasActive ? EState::Ready : EState::Empty;
        if (f.Blocked) return EState::Blocked;
        return f.ActiveHere ? EState::Ready : EState::Inactive;
    }

    bool Acts(EState aState) { return aState == EState::Ready; }

    bool Greyed(EState aState) { return aState == EState::Missing || aState == EState::Trashed || aState == EState::Blocked; }

    bool Dimmed(EState aState) { return aState == EState::Inactive || aState == EState::Empty; }

    EClose Decide(const CloseFacts& f)
    {
        if (f.Toggled) return EClose::Toggle;
        if (f.Sent) return EClose::Sent;
        if (f.ButtonGone) return EClose::ButtonGone;
        if (!f.InGameplay) return EClose::NotGameplay;
        if (f.MapChanged) return EClose::MapChanged;
        if (!f.GameFocused) return EClose::FocusLost;
        if (f.ClickedOutside) return EClose::ClickOutside;
        return EClose::None;
    }

    // --- The label --------------------------------------------------------------------------------

    std::string FitLabel(const std::string& aText, float aMaxW, const std::function<float(const std::string&)>& aWidth)
    {
        if (aWidth(aText) <= aMaxW) return aText;
        static const std::string kDots = "...";
        // Byte lengths that end on a whole character, shortest first.
        std::vector<size_t> cuts;
        for (size_t i = 1; i <= aText.size(); i++)
            if (i == aText.size() || !IsContinuation(static_cast<unsigned char>(aText[i]))) cuts.push_back(i);
        // The longest prefix that fits with the dots: widths only grow with length.
        size_t lo = 0, hi = cuts.size(); // answer in [0, hi): count of cuts that fit
        while (lo < hi)
        {
            const size_t mid = (lo + hi + 1) / 2; // try the mid-th cut (1-based)
            if (aWidth(aText.substr(0, cuts[mid - 1]) + kDots) <= aMaxW) lo = mid;
            else hi = mid - 1;
        }
        if (lo == 0) return kDots;
        std::string out = aText.substr(0, cuts[lo - 1]);
        while (!out.empty() && out.back() == ' ') out.pop_back(); // "A much..." rather than "A much ..."
        return out + kDots;
    }

    // --- A chain's window -------------------------------------------------------------------------

    ChainRows ChainLayout(const ChainWidths& aW)
    {
        const auto pos = [](float v) { return v > 0.0f ? v : 0.0f; };
        const float prev = pos(aW.Prev), next = pos(aW.Next), over = pos(aW.StartOver), gap = pos(aW.Spacing);
        const float bottom = prev + gap + next + (over > 0.0f ? over + gap : 0.0f);
        ChainRows r;
        r.Width = std::max({pos(aW.Title), pos(aW.Step), bottom});
        r.NextX = r.Width - next;
        // Start over centred, but never over Prev or Next (they can differ in width).
        const float lo = prev + gap, hi = r.NextX - gap - over;
        r.StartOverX = std::min(std::max((r.Width - over) * 0.5f, lo), hi);
        return r;
    }
}
