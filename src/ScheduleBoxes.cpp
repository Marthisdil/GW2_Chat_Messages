// SPDX-License-Identifier: LGPL-3.0-only
#include "ScheduleBoxes.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <utility>

#include <nlohmann/json.hpp>

#include "Localization.h"

using nlohmann::json;
using Schedule::EDays;
using Schedule::EKind;
using Schedule::kDayMinutes;
using Schedule::Setting;

namespace ScheduleBoxes
{
    namespace
    {
        constexpr int64_t kDaySec   = 86400;
        constexpr double  kMaxCoord = 1.0e6; // a saved number beyond this is no screen position

        int64_t FloorDiv(int64_t a, int64_t b) { return a / b - (a % b != 0 && (a < 0) != (b < 0) ? 1 : 0); }

        bool ParseId(const std::string& s, uint64_t& aOut)
        {
            if (s.size() != 16) return false;
            uint64_t v = 0;
            for (const char c : s)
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

        bool ReadNumber(const json& aObj, const char* aKey, float& aOut)
        {
            const auto it = aObj.find(aKey);
            if (it == aObj.end() || !it->is_number()) return false;
            const double v = it->get<double>();
            if (!std::isfinite(v) || std::fabs(v) > kMaxCoord) return false;
            aOut = static_cast<float>(v);
            return true;
        }

        Spot ReadPlace(const json& aObj)
        {
            Spot r;
            if (!ReadNumber(aObj, "x", r.X) || !ReadNumber(aObj, "y", r.Y) || !ReadNumber(aObj, "screen_w", r.ScreenW) ||
                !ReadNumber(aObj, "screen_h", r.ScreenH))
                return Spot{};
            if (r.ScreenW <= 0.0f || r.ScreenH <= 0.0f) return Spot{};
            r.Valid = true;
            return r;
        }

        void WritePlace(json& aObj, const Spot& aPlace)
        {
            aObj["x"]        = aPlace.X;
            aObj["y"]        = aPlace.Y;
            aObj["screen_w"] = aPlace.ScreenW;
            aObj["screen_h"] = aPlace.ScreenH;
        }

        bool SamePlace(const Spot& a, const Spot& b)
        {
            return a.Valid == b.Valid && a.X == b.X && a.Y == b.Y && a.ScreenW == b.ScreenW && a.ScreenH == b.ScreenH;
        }

        bool ReadBool(const json& aObj, const char* aKey)
        {
            const auto it = aObj.find(aKey);
            return it != aObj.end() && it->is_boolean() && it->get<bool>();
        }

        // "2026-12-24", a real date.
        bool ReadDay(const json& aObj, int64_t& aOut)
        {
            const auto it = aObj.find("day");
            if (it == aObj.end() || !it->is_string()) return false;
            const std::string& s = it->get_ref<const std::string&>();
            if (s.size() != 10 || s[4] != '-' || s[7] != '-') return false;
            for (const size_t i : {0, 1, 2, 3, 5, 6, 8, 9})
                if (s[i] < '0' || s[i] > '9') return false;
            const auto two = [&s](size_t i) { return (s[i] - '0') * 10 + (s[i + 1] - '0'); };
            const int y = two(0) * 100 + two(2), m = two(5), d = two(8);
            if (y < 1970 || m < 1 || m > 12 || d < 1 || d > 31) return false;
            const int64_t day = DayOf(y, m, d);
            int y2, m2, d2;
            DateOf(day, y2, m2, d2);
            if (y2 != y || m2 != m || d2 != d) return false; // 31 February
            aOut = day;
            return true;
        }

        // The count of a run that had begun, 0 when there's none.
        int ReadTurns(const json& aObj)
        {
            const auto it = aObj.find("turns");
            if (it == aObj.end() || !it->is_number_integer()) return 0;
            if (it->is_number_unsigned())
            {
                const uint64_t v = it->get<uint64_t>();
                return v <= static_cast<uint64_t>(kMaxTurnCount) ? static_cast<int>(v) : 0;
            }
            const int64_t v = it->get<int64_t>();
            return v >= 1 && v <= kMaxTurnCount ? static_cast<int>(v) : 0;
        }

        std::string DateText(int64_t aDay)
        {
            int y, m, d;
            DateOf(aDay, y, m, d);
            char buf[32];
            std::snprintf(buf, sizeof(buf), "%04d-%02d-%02d", y, m, d);
            return buf;
        }

        const char* DayWord(int64_t aDay) { return Localization::Translate(Schedule::DayName(WeekdayOf(aDay))); }

        // "7:30 pm", or "Thu 7:30 pm" when it isn't today.
        std::string ClockOn(int64_t aDay, int aMinute, int64_t aToday, bool a12Hours)
        {
            const std::string clock = Schedule::Clock(aMinute, a12Hours);
            return aDay == aToday ? clock : std::string(DayWord(aDay)) + " " + clock;
        }
    }

    // --- Local time ---------------------------------------------------------------------------

    // Days from and to a date of the Gregorian calendar: years counted from 1 March, in eras of 400.
    int64_t DayOf(int aYear, int aMonth, int aDay)
    {
        const int64_t y   = static_cast<int64_t>(aYear) - (aMonth <= 2 ? 1 : 0);
        const int64_t era = FloorDiv(y, 400);
        const int64_t yoe = y - era * 400;
        const int64_t doy = (153 * (aMonth + (aMonth > 2 ? -3 : 9)) + 2) / 5 + aDay - 1;
        const int64_t doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
        return era * 146097 + doe - 719468;
    }

    void DateOf(int64_t aDay, int& aYear, int& aMonth, int& aDayOfMonth)
    {
        const int64_t z   = aDay + 719468;
        const int64_t era = FloorDiv(z, 146097);
        const int64_t doe = z - era * 146097;
        const int64_t yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365;
        const int64_t doy = doe - (365 * yoe + yoe / 4 - yoe / 100);
        const int64_t mp  = (5 * doy + 2) / 153;
        aDayOfMonth = static_cast<int>(doy - (153 * mp + 2) / 5 + 1);
        aMonth      = static_cast<int>(mp < 10 ? mp + 3 : mp - 9);
        aYear       = static_cast<int>(yoe + era * 400 + (aMonth <= 2 ? 1 : 0));
    }

    int WeekdayOf(int64_t aDay)
    {
        const int64_t w = (aDay + 3) % 7; // day 0 was a Thursday
        return static_cast<int>(w < 0 ? w + 7 : w);
    }

    int64_t MomentOf(int64_t aDay, int aMinute, const OffsetFn& aOffset)
    {
        const int64_t local  = aDay * kDaySec + static_cast<int64_t>(aMinute) * 60;
        const int64_t before = aOffset(local - kDaySec), after = aOffset(local + kDaySec);
        const int64_t a = local - before, b = local - after;
        if (before == after) return a;
        const bool aReal = aOffset(a) == before, bReal = aOffset(b) == after;
        if (aReal && bReal) return std::min(a, b); // comes twice: the first
        if (bReal) return b;
        return a; // there, or skipped: counted from before the change, which is that much later after it
    }

    Window WindowOf(const Setting& aSetting, int64_t aDay, const OffsetFn& aOffset)
    {
        Window w;
        if (aSetting.Kind == EKind::At)
        {
            w.Start = MomentOf(aDay, aSetting.At, aOffset);
            w.End   = w.Start + kLastTurnSec;
            return w;
        }
        const int length = aSetting.To > aSetting.From ? aSetting.To - aSetting.From : aSetting.To + kDayMinutes - aSetting.From;
        w.Start = MomentOf(aDay, aSetting.From, aOffset);
        w.End   = MomentOf(aDay, aSetting.From + length, aOffset);
        // Only when the clocks skip the start: the hours keep their length.
        if (w.End <= w.Start) w.End = w.Start + static_cast<int64_t>(length) * 60;

        // Away from a clock change (nearly always) the marks are plain steps. Near one, each is
        // looked up; the zone is then asked a handful of times per mark, on that day only.
        const int  every = std::max(aSetting.EveryMin, Schedule::kMinEvery);
        const bool plain = aOffset(w.Start - 2 * kDaySec) == aOffset(w.End + 2 * kDaySec);
        w.Marks.reserve(static_cast<size_t>(length / every) + 1);
        for (int m = 0; m <= length; m += every)
        {
            const int64_t t = plain ? w.Start + static_cast<int64_t>(m) * 60 : MomentOf(aDay, aSetting.From + m, aOffset);
            if (t >= w.Start && t <= w.End) w.Marks.push_back(t);
        }
        std::sort(w.Marks.begin(), w.Marks.end());
        w.Marks.erase(std::unique(w.Marks.begin(), w.Marks.end()), w.Marks.end());
        return w;
    }

    // --- A box ----------------------------------------------------------------------------------

    bool CanSend(const Box& b) { return !b.Busy && (b.State == EState::Ready || b.State == EState::Due); }

    bool CanSkip(const Box& b) { return !b.Busy && HasSkip(b); }

    bool HasSkip(const Box& b)
    {
        if (b.State == EState::Waiting || b.State == EState::Due) return true;
        return b.Times.UsesDays() && b.Times.Days != EDays::Once;
    }

    bool ShowsNow(const Box& b)
    {
        return !b.HideUntilDue || b.Busy || b.State == EState::Ready || b.State == EState::Due;
    }

    int TurnShown(const Box& b)
    {
        if (b.Times.Kind != EKind::Every || b.Times.Times <= 0) return 0;
        const bool running = b.State == EState::Waiting || b.State == EState::Due;
        return running ? std::min(b.Turns + 1, b.Times.Times) : 1;
    }

    std::string Detail(const Event& e, bool a12Hours)
    {
        const std::string at = ClockOn(e.Day, e.Minute, e.Today, a12Hours);
        switch (e.Why)
        {
        case EWhy::Turn:
            return Localization::Fmt(e.Kind == EEvent::Missed ? TR("Due %s, not answered.") : TR("The turn at %s."), at.c_str());
        case EWhy::Run:
            if (e.Kind == EEvent::Missed)
                return Localization::Fmt(TR("Not started between %s and %s."), at.c_str(),
                                         Schedule::Clock(e.Until, a12Hours).c_str());
            return Localization::Fmt(TR("The run starting %s."), at.c_str());
        case EWhy::WhileClosed: return TR("Its time passed while the game was closed.");
        case EWhy::ByUser:      return TR("Its box was closed.");
        case EWhy::AllByUser:   return TR("Every box was closed.");
        case EWhy::Changed:     return TR("Its schedule was changed.");
        case EWhy::Gone:        return TR("The macro isn't in Scheduled any more.");
        }
        return {};
    }

    // --- The open boxes -----------------------------------------------------------------------------

    const Box* List::Find(uint64_t aId) const
    {
        for (const Box& b : m_Boxes)
            if (b.Id == aId) return &b;
        return nullptr;
    }

    Box* List::FindMutable(uint64_t aId)
    {
        for (Box& b : m_Boxes)
            if (b.Id == aId) return &b;
        return nullptr;
    }

    void List::Changed(bool aSaved)
    {
        m_Gen++;
        if (aSaved) m_Unsaved = true;
    }

    void List::Erase(uint64_t aId)
    {
        const auto it = std::find_if(m_Boxes.begin(), m_Boxes.end(), [aId](const Box& b) { return b.Id == aId; });
        if (it == m_Boxes.end()) return;
        m_Boxes.erase(it);
        Changed();
    }

    double List::Clock(const Box& b, const Now& aNow) const
    {
        return b.Times.UsesDays() ? static_cast<double>(aNow.Utc) : aNow.Steady;
    }

    int64_t List::DayAt(int64_t aUtc) const { return FloorDiv(aUtc + m_Offset(aUtc), kDaySec); }

    void List::LocalTurn(const Box& b, const Now& aNow, int64_t& aDay, int& aMinute) const
    {
        int64_t at;
        if (!b.Times.UsesDays()) at = aNow.Utc + static_cast<int64_t>(std::llround(b.Turn - aNow.Steady));
        else if (b.State == EState::Waiting || b.State == EState::Due) at = static_cast<int64_t>(b.Turn);
        else at = b.Hours.Start;
        const int64_t local = at + m_Offset(at);
        aDay    = FloorDiv(local, kDaySec);
        aMinute = static_cast<int>((local - aDay * kDaySec) / 60);
    }

    bool List::Allowed(const Box& b, int64_t aDay) const
    {
        return b.Times.Days != EDays::Chosen || (b.Times.DayMask & (1u << WeekdayOf(aDay))) != 0;
    }

    // Hours are over at their end, a set time once it has come.
    bool List::Over(const Box& b, const Window& w, int64_t aUtc) const
    {
        return b.Times.Kind == EKind::At ? w.Start < aUtc : w.End <= aUtc;
    }

    int64_t List::NextDay(const Box& b, int64_t aAfter, const Now& aNow) const
    {
        // From yesterday: hours past midnight belong to the day they began on.
        const int64_t first = std::max(DayAt(aNow.Utc) - 1, aAfter + 1);
        for (int64_t d = first; d < first + 16; d++)
            if (Allowed(b, d) && !Over(b, WindowOf(b.Times, d, m_Offset), aNow.Utc)) return d;
        return first + 1; // never: a set schedule has a day in every week
    }

    void List::SetDay(Box& b, int64_t aDay)
    {
        b.Day         = aDay;
        b.Hours       = WindowOf(b.Times, aDay, m_Offset);
        b.OffsetStart = m_Offset(b.Hours.Start);
        b.OffsetEnd   = m_Offset(b.Hours.End);
    }

    void List::Begin(Box& b, const Now& aNow)
    {
        b.Begun = b.Busy = b.Alert = b.SkippedAhead = false;
        b.Turns = b.Done = 0;
        b.DoneDay = -1;
        b.Turn    = 0.0;
        if (!b.Times.UsesDays())
        {
            b.State = EState::Ready;
            return;
        }
        SetDay(b, NextDay(b, -1, aNow));
        b.State = EState::Before;
        Step(b, aNow);   // within the hours: Ready at once
        b.Alert = false; // the player has just opened it
    }

    // The first turn after aAfter, if the run has one.
    bool List::NextTurn(const Box& b, double aAfter, double& aOut) const
    {
        if (b.Times.Kind != EKind::Every) return false;
        if (b.Times.Times > 0 && b.Turns >= b.Times.Times) return false;
        if (!b.Times.Hours)
        {
            aOut = b.RunStart + static_cast<double>(b.Turns) * b.Times.EveryMin * 60.0;
            return true;
        }
        const auto it = std::upper_bound(b.Hours.Marks.begin(), b.Hours.Marks.end(), static_cast<int64_t>(aAfter));
        if (it == b.Hours.Marks.end()) return false;
        aOut = static_cast<double>(*it);
        return true;
    }

    // The turn in b.Turn was sent, skipped or missed: on to the next one.
    bool List::UseTurn(Box& b, const Now& aNow)
    {
        b.Turns++;
        b.Alert = false;
        double next;
        if (!NextTurn(b, b.Turn, next)) return RunOver(b, aNow);
        b.Turn  = next;
        b.State = EState::Waiting;
        Changed();
        return true;
    }

    bool List::RunOver(Box& b, const Now& aNow)
    {
        const int turns = b.Turns;
        b.Begun = false;
        b.Turns = 0;
        b.Alert = false;
        Changed();
        if (!b.Times.UsesDays())
        {
            b.Done  = turns;
            b.State = EState::Ready;
            return true;
        }
        if (b.Times.Days == EDays::Once) return false;
        b.DoneDay      = b.Day;
        b.SkippedAhead = false;
        SetDay(b, NextDay(b, b.Day, aNow));
        b.State = EState::Before;
        return true;
    }

    // The zone changed or the clock was set back: the moments are worked out again. A turn that
    // was answered stays answered, and nothing is counted as missed by it.
    bool List::FollowClock(Box& b, const Now& aNow, bool aSetBack)
    {
        if (!b.Times.UsesDays()) return true;
        const bool zone = m_Offset(b.Hours.Start) != b.OffsetStart || m_Offset(b.Hours.End) != b.OffsetEnd;
        if (!zone && !aSetBack) return true;
        if (zone)
        {
            SetDay(b, b.Day);
            Changed(false);
            if (b.State == EState::Due && b.Times.Kind == EKind::At) b.Turn = static_cast<double>(b.Hours.Start);
            const auto& marks = b.Hours.Marks;
            if (b.State == EState::Waiting && !std::binary_search(marks.begin(), marks.end(), static_cast<int64_t>(b.Turn)))
            {
                double next;
                if (!NextTurn(b, static_cast<double>(aNow.Utc), next)) return RunOver(b, aNow); // none left
                b.Turn = next;
            }
        }
        if (b.Begun || b.State == EState::Due) return true;
        // Not started: today's may be ahead again, or already be over in the new zone. A day the
        // player skipped to stays, unless it's over.
        if (b.SkippedAhead && !Over(b, b.Hours, aNow.Utc)) return true;
        const int64_t today = DayAt(aNow.Utc);
        const int64_t after = b.SkippedAhead ? b.Day : (b.DoneDay <= today ? b.DoneDay : -1);
        const int64_t day   = NextDay(b, after, aNow);
        if (day == b.Day) return true;
        SetDay(b, day);
        b.State = EState::Before;
        b.Alert = false;
        Changed();
        return true;
    }

    // Brings a box to aNow. While its macro is being sent nothing changes: no turn can be missed then.
    bool List::Step(Box& b, const Now& aNow)
    {
        if (b.Busy) return true;
        const double now = Clock(b, aNow);
        for (;;)
        {
            switch (b.State)
            {
            case EState::Before:
                if (now < static_cast<double>(b.Hours.Start)) return true;
                if (now >= static_cast<double>(b.Hours.End))
                {
                    AddRunEvent(b, EEvent::Missed, aNow);
                    if (!RunOver(b, aNow)) return false;
                    break;
                }
                b.State        = b.Times.Kind == EKind::At ? EState::Due : EState::Ready;
                b.Turn         = static_cast<double>(b.Hours.Start);
                b.Alert        = true;
                b.SkippedAhead = false;
                Changed(false);
                break;

            case EState::Ready:
                if (!b.Times.UsesDays()) return true;
                if (now >= static_cast<double>(b.Hours.End))
                {
                    AddRunEvent(b, EEvent::Missed, aNow);
                    if (!RunOver(b, aNow)) return false;
                    break;
                }
                if (now < static_cast<double>(b.Hours.Start) - kJitterSec) // the clock was set back
                {
                    b.State = EState::Before;
                    b.Alert = false;
                    Changed(false);
                }
                return true;

            case EState::Waiting:
                if (now < b.Turn) return true;
                b.State = EState::Due;
                b.Alert = true;
                Changed(false);
                break;

            case EState::Due:
            {
                if (now < b.Turn - kJitterSec) // the clock was set back: it comes again
                {
                    b.State = b.Times.Kind == EKind::At ? EState::Before : EState::Waiting;
                    b.Alert = false;
                    Changed(false);
                    return true;
                }
                double next = 0.0;
                b.Turns++; // as if it were used up: is there one after it?
                const bool hasNext = NextTurn(b, b.Turn, next);
                b.Turns--;
                if (now < (hasNext ? next : b.Turn + kLastTurnSec)) return true;
                AddTurnEvent(b, EEvent::Missed, aNow);
                if (!UseTurn(b, aNow)) return false;
                break;
            }
            }
        }
    }

    void List::Add(Event e)
    {
        if (!m_Events.empty())
        {
            Event& last = m_Events.back();
            if (e.Kind == EEvent::Missed && last.Kind == e.Kind && last.Id == e.Id && last.Why == e.Why)
            {
                e.Count += last.Count;
                last = e;
                return;
            }
        }
        m_Events.push_back(e);
    }

    void List::AddTurnEvent(const Box& b, EEvent aKind, const Now& aNow)
    {
        Event e;
        e.Id   = b.Id;
        e.Kind = aKind;
        e.Why  = EWhy::Turn;
        LocalTurn(b, aNow, e.Day, e.Minute);
        e.Today = DayAt(aNow.Utc);
        Add(e);
    }

    // The whole of a run that hasn't begun; for a set time that's its one turn.
    void List::AddRunEvent(const Box& b, EEvent aKind, const Now& aNow)
    {
        Event e;
        e.Id            = b.Id;
        e.Kind          = aKind;
        e.Why           = b.Times.Kind == EKind::At ? EWhy::Turn : EWhy::Run;
        const int64_t local = b.Hours.Start + m_Offset(b.Hours.Start);
        e.Day    = FloorDiv(local, kDaySec);
        e.Minute = static_cast<int>((local - e.Day * kDaySec) / 60);
        e.Until  = b.Times.To;
        e.Today  = DayAt(aNow.Utc);
        Add(e);
    }

    EOpen List::Open(uint64_t aId, const Setting& aSetting, const Now& aNow, size_t aOthers)
    {
        if (Find(aId)) return EOpen::Already;
        if (aId == 0 || !aSetting.IsSet() || !Schedule::Valid(aSetting)) return EOpen::NotSet;
        if (m_Boxes.size() + aOthers >= kMaxBoxes) return EOpen::Full;
        Box b;
        b.Id    = aId;
        b.Times = aSetting;
        b.Times.Extra.reset();
        for (const auto& [id, place] : m_Places)
            if (id == aId) b.Place = place; // where it was left the last time
        Begin(b, aNow);
        m_Boxes.push_back(std::move(b));
        Changed();
        return EOpen::Opened;
    }

    void List::Cancel(uint64_t aId, EWhy aWhy, const Now& aNow)
    {
        if (!Find(aId)) return;
        Event e;
        e.Id    = aId;
        e.Kind  = EEvent::Cancelled;
        e.Why   = aWhy;
        e.Today = DayAt(aNow.Utc);
        Add(e);
        Erase(aId);
    }

    void List::CancelAll(const Now& aNow)
    {
        while (!m_Boxes.empty()) Cancel(m_Boxes.front().Id, EWhy::AllByUser, aNow);
    }

    void List::Skip(uint64_t aId, const Now& aNow)
    {
        Box* b = FindMutable(aId);
        if (!b || !CanSkip(*b)) return;
        bool open = true;
        if (b->State == EState::Waiting || b->State == EState::Due)
        {
            AddTurnEvent(*b, EEvent::Skipped, aNow);
            open = UseTurn(*b, aNow);
        }
        else
        {
            const int64_t next = NextDay(*b, b->Day, aNow);
            if (next > DayAt(aNow.Utc) + kMaxDaysAhead) return;
            AddRunEvent(*b, EEvent::Skipped, aNow);
            b->DoneDay = b->Day;
            SetDay(*b, next);
            b->State        = EState::Before;
            b->Alert        = false;
            b->SkippedAhead = true;
            Changed();
        }
        if (!open || !Step(*b, aNow)) Erase(aId);
    }

    void List::SendStarted(uint64_t aId, const Now& aNow)
    {
        Box* b = FindMutable(aId);
        if (!b || !CanSend(*b)) return;
        b->Busy    = true;
        b->Clicked = aNow;
        b->Alert   = false;
        Changed(false);
    }

    void List::SendEnded(uint64_t aId, bool aSent, const Now& aNow)
    {
        Box* b = FindMutable(aId);
        if (!b || !b->Busy) return;
        b->Busy = false;
        Changed(false);
        bool open = true;
        if (aSent && b->State == EState::Due) open = UseTurn(*b, aNow);
        else if (aSent && b->State == EState::Ready)
        {
            b->Begun    = true;
            b->Turns    = 1;
            b->Done     = 0;
            b->RunStart = b->Clicked.Steady;
            // The marks go on, but one less than half an interval after Start is left out.
            const double half = b->Times.EveryMin * 30.0;
            double next;
            if (NextTurn(*b, static_cast<double>(b->Clicked.Utc) + std::ceil(half) - 1.0, next))
            {
                b->Turn  = next;
                b->State = EState::Waiting;
                Changed();
            }
            else open = RunOver(*b, aNow);
        }
        if (!open || !Step(*b, aNow)) Erase(aId);
    }

    void List::Tick(const Now& aNow)
    {
        const bool back = m_Ticked && aNow.Utc < m_LastUtc - kJitterSec;
        m_LastUtc = aNow.Utc;
        m_Ticked  = true;
        std::vector<uint64_t> closed;
        for (Box& b : m_Boxes)
        {
            if (b.Busy) continue;
            if (!FollowClock(b, aNow, back) || !Step(b, aNow)) closed.push_back(b.Id);
        }
        for (const uint64_t id : closed) Erase(id);
    }

    void List::Sync(const LookupFn& aLookup, const Now& aNow)
    {
        std::vector<uint64_t> gone;
        for (Box& b : m_Boxes)
        {
            const Setting* s = aLookup(b.Id);
            if (!s) gone.push_back(b.Id);
            else if (!Schedule::SameTimes(*s, b.Times))
            {
                if (b.Begun || !s->IsSet())
                {
                    Event e;
                    e.Id    = b.Id;
                    e.Kind  = EEvent::Cancelled;
                    e.Why   = EWhy::Changed;
                    e.Today = DayAt(aNow.Utc);
                    Add(e);
                }
                if (!s->IsSet() || !Schedule::Valid(*s))
                {
                    b.Id = 0; // erased below
                    continue;
                }
                b.Times = *s;
                b.Times.Extra.reset();
                Begin(b, aNow);
                Changed();
            }
        }
        for (const uint64_t id : gone) Cancel(id, EWhy::Gone, aNow);
        while (Find(0)) Erase(0);
    }

    void List::Restart(uint64_t aId, const Setting& aSetting, const Now& aNow)
    {
        Box* b = aId != 0 ? FindMutable(aId) : nullptr;
        if (!b || !aSetting.IsSet() || !Schedule::Valid(aSetting)) return;
        b->Times = aSetting;
        b->Times.Extra.reset();
        Begin(*b, aNow);
        Changed();
    }

    void List::SetPlace(uint64_t aId, const Spot& aPlace)
    {
        if (!Find(aId)) return;
        SetFirstPlace(aId, aPlace);
        RememberPlace(aId, aPlace);
    }

    void List::SetFirstPlace(uint64_t aId, const Spot& aPlace)
    {
        Box* b = FindMutable(aId);
        if (!b || !aPlace.Valid) return;
        b->Place  = aPlace;
        m_Unsaved = true;
    }

    void List::RememberPlace(uint64_t aId, const Spot& aPlace)
    {
        if (aId == 0 || !aPlace.Valid) return;
        const auto it = std::find_if(m_Places.begin(), m_Places.end(), [aId](const auto& p) { return p.first == aId; });
        if (it != m_Places.end())
        {
            if (SamePlace(it->second, aPlace)) return;
            m_Places.erase(it);
        }
        else if (m_Places.size() >= kMaxPlaces) m_Places.erase(m_Places.begin());
        m_Places.emplace_back(aId, aPlace);
        m_PlacesUnsaved = true;
    }

    void List::SetLocked(uint64_t aId, bool aOn)
    {
        Box* b = FindMutable(aId);
        if (!b || b->Locked == aOn) return;
        b->Locked = aOn;
        Changed();
    }

    void List::SetHideUntilDue(uint64_t aId, bool aOn)
    {
        Box* b = FindMutable(aId);
        if (!b || b->HideUntilDue == aOn) return;
        b->HideUntilDue = aOn;
        Changed();
    }

    void List::ClearAlert(uint64_t aId)
    {
        if (Box* b = FindMutable(aId)) b->Alert = false;
    }

    std::vector<Event> List::TakeEvents() { return std::exchange(m_Events, {}); }

    bool List::TakeUnsaved() { return std::exchange(m_Unsaved, false); }

    bool List::TakePlacesUnsaved() { return std::exchange(m_PlacesUnsaved, false); }

    // --- Saved ------------------------------------------------------------------------------------

    void List::FromJson(const json& aJson, const LookupFn& aLookup, const Now& aNow)
    {
        m_Boxes.clear();
        m_Events.clear();
        m_Ticked = false;
        Changed(false);
        m_Unsaved = false;
        if (!aJson.is_array()) return;
        std::vector<uint64_t> seen; // also the closed ones: a repeated id never opens twice
        const int64_t today = DayAt(aNow.Utc);
        for (const json& j : aJson)
        {
            if (seen.size() >= kMaxBoxes) break;
            if (!j.is_object()) continue;
            const auto id = j.find("id");
            Box b;
            if (id == j.end() || !id->is_string() || !ParseId(id->get_ref<const std::string&>(), b.Id)) continue;
            if (std::find(seen.begin(), seen.end(), b.Id) != seen.end()) continue;
            const Setting* s = aLookup(b.Id);
            if (!s || !s->IsSet() || !Schedule::Valid(*s)) continue;
            seen.push_back(b.Id);
            b.Times = *s;
            b.Times.Extra.reset();
            b.Place        = ReadPlace(j);
            b.Locked       = ReadBool(j, "locked");
            b.HideUntilDue = ReadBool(j, "hide_until_due");

            int64_t day = 0;
            if (!b.Times.UsesDays() || !ReadDay(j, day) || day > today + kMaxDaysAhead)
            {
                Begin(b, aNow);
                m_Boxes.push_back(std::move(b));
                continue;
            }
            const int turns = ReadTurns(j);
            SetDay(b, day);
            b.State = EState::Before;
            bool open = true;
            bool passed = Over(b, b.Hours, aNow.Utc);
            if (!passed && turns > 0 && b.Times.Kind == EKind::Every && aNow.Utc >= b.Hours.Start)
            {
                // Its run goes on at the next turn still to come.
                b.Begun = true;
                b.Turns = turns;
                b.State = EState::Waiting;
                passed  = !NextTurn(b, static_cast<double>(aNow.Utc), b.Turn);
            }
            if (passed)
            {
                if (b.Times.Days == EDays::Once)
                {
                    Event e;
                    e.Id    = b.Id;
                    e.Kind  = EEvent::Missed;
                    e.Why   = EWhy::WhileClosed;
                    e.Today = today;
                    Add(e);
                    m_Unsaved = true;
                    continue;
                }
                open = RunOver(b, aNow);
            }
            if (!b.Begun)
            {
                // A day beyond the next one was skipped to, which a Once can't be.
                const int64_t next = NextDay(b, -1, aNow);
                if (!passed && (!Allowed(b, b.Day) || (b.Times.Days == EDays::Once && b.Day > next))) SetDay(b, next);
                b.SkippedAhead = b.Day > next;
            }
            open = open && Step(b, aNow);
            b.Alert = false;
            if (open) m_Boxes.push_back(std::move(b));
        }
    }

    json List::ToJson() const
    {
        json out = json::array();
        for (const Box& b : m_Boxes)
        {
            char buf[17];
            std::snprintf(buf, sizeof(buf), "%016llx", static_cast<unsigned long long>(b.Id));
            json j{{"id", buf}, {"locked", b.Locked}, {"hide_until_due", b.HideUntilDue}};
            if (b.Place.Valid) WritePlace(j, b.Place);
            if (b.Times.UsesDays())
            {
                j["day"] = DateText(b.Day);
                if (b.Begun) j["turns"] = b.Turns;
            }
            out.push_back(std::move(j));
        }
        return out;
    }

    void List::PlacesFromJson(const json& aJson)
    {
        m_Places.clear();
        m_PlacesUnsaved = false;
        if (!aJson.is_object()) return;
        for (const auto& kv : aJson.items())
        {
            if (m_Places.size() >= kMaxPlaces) break;
            uint64_t id = 0;
            if (!kv.value().is_object() || !ParseId(kv.key(), id)) continue;
            // "00aa" and "00AA" are one id: the first counts.
            if (std::any_of(m_Places.begin(), m_Places.end(), [id](const auto& p) { return p.first == id; })) continue;
            if (const Spot place = ReadPlace(kv.value()); place.Valid) m_Places.emplace_back(id, place);
        }
    }

    json List::PlacesToJson() const
    {
        json out = json::object();
        for (const auto& [id, place] : m_Places)
        {
            char buf[17];
            std::snprintf(buf, sizeof(buf), "%016llx", static_cast<unsigned long long>(id));
            WritePlace(out[buf], place);
        }
        return out;
    }

    // --- Texts ------------------------------------------------------------------------------------

    std::string Countdown(int64_t aSeconds)
    {
        const long long s = std::max<int64_t>(aSeconds, 0);
        char buf[48];
        if (s >= 3600) std::snprintf(buf, sizeof(buf), "%lld:%02lld:%02lld", s / 3600, s / 60 % 60, s % 60);
        else std::snprintf(buf, sizeof(buf), "%lld:%02lld", s / 60, s % 60);
        return buf;
    }

    std::string When(const List& aList, const Box& b, const Now& aNow, bool a12Hours)
    {
        using Localization::Fmt;
        const std::string every = Schedule::EveryText(b.Times.EveryMin, true);
        const int64_t today = aList.DayAt(aNow.Utc);
        int64_t day    = 0;
        int     minute = 0;
        switch (b.State)
        {
        case EState::Before:
        {
            aList.LocalTurn(b, aNow, day, minute);
            const std::string at    = Schedule::Clock(minute, a12Hours);
            const long long   ahead = day - today;
            const bool        set   = b.Times.Kind == EKind::At;
            if (ahead <= 0) return set ? Fmt(TR("At %s"), at.c_str()) : Fmt(TR("Starts %s, %s"), at.c_str(), every.c_str());
            if (ahead == 1)
                return set ? Fmt(TR("Tomorrow at %s"), at.c_str()) : Fmt(TR("Starts tomorrow %s, %s"), at.c_str(), every.c_str());
            // From a week ahead the day's name alone could be the wrong one.
            const char* name = DayWord(day);
            if (ahead < 7)
                return set ? Fmt(TR("%s at %s"), name, at.c_str()) : Fmt(TR("Starts %s %s, %s"), name, at.c_str(), every.c_str());
            const int days = static_cast<int>(ahead);
            return set ? Fmt(TR("%s at %s (in %d days)"), name, at.c_str(), days)
                       : Fmt(TR("Starts %s %s (in %d days), %s"), name, at.c_str(), days, every.c_str());
        }
        case EState::Ready:
            if (b.Done > 0) return Fmt(TR("Done: %d of %d"), b.Done, b.Done);
            return b.Times.Hours ? Fmt(TR("Until %s, %s"), Schedule::Clock(b.Times.To, a12Hours).c_str(), every.c_str()) : every;
        case EState::Waiting:
        {
            const double left = b.Turn - (b.Times.UsesDays() ? static_cast<double>(aNow.Utc) : aNow.Steady);
            return Fmt(TR("next in %s"), Countdown(static_cast<int64_t>(std::ceil(left))).c_str());
        }
        case EState::Due:
            aList.LocalTurn(b, aNow, day, minute);
            return Fmt(TR("due %s"), Schedule::Clock(minute, a12Hours).c_str());
        }
        return {};
    }

    const char* ButtonWord(const Box& b, bool aForce)
    {
        const bool start = b.State != EState::Due && b.Times.Kind != EKind::At;
        if (aForce) return start ? TX("Force Start") : TX("Force Send");
        return start ? TX("Start") : TX("Send");
    }

    // --- Clicks -----------------------------------------------------------------------------------

    void PressGuard::Drawn(uint64_t aLook, Vec aPos, Vec aSize, double aNow)
    {
        const auto same = [](const Vec& a, const Vec& b) { return std::fabs(a.X - b.X) < 0.5f && std::fabs(a.Y - b.Y) < 0.5f; };
        if (m_Drawn && aLook == m_Look && same(aPos, m_Pos) && same(aSize, m_Size)) return;
        m_Drawn = true;
        m_Look  = aLook;
        m_Pos   = aPos;
        m_Size  = aSize;
        m_Since = aNow;
    }
}
