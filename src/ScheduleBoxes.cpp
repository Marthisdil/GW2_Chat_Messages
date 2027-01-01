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

        EDays   DaysOf(const Box& b) { return b.Series ? b.Plan.Begin.Days : b.Times.Days; }
        uint8_t MaskOf(const Box& b) { return b.Series ? b.Plan.Begin.DayMask : b.Times.DayMask; }

        const ScheduleChain::Step* StageOf(const ScheduleChain::Plan& p, uint64_t aId)
        {
            for (const ScheduleChain::Step& s : p.Stages)
                if (s.Id == aId) return &s;
            return nullptr;
        }

        // What a box runs: without a newer version's fields.
        ScheduleChain::Plan Bare(ScheduleChain::Plan p)
        {
            p.Begin.Extra.reset();
            for (ScheduleChain::Step& s : p.Stages) s.Time.Extra.reset();
            return p;
        }

        bool SamePlan(const ScheduleChain::Plan& a, const ScheduleChain::Plan& b)
        {
            return ScheduleChain::SameStart(a.Begin, b.Begin) &&
                   std::equal(a.Stages.begin(), a.Stages.end(), b.Stages.begin(), b.Stages.end(),
                              [](const ScheduleChain::Step& x, const ScheduleChain::Step& y) { return x.Id == y.Id && ScheduleChain::SameTimer(x.Time, y.Time); });
        }

        // {"stage": id, "number": n, "at": seconds, UTC}: a turn of this plan that can be the coming or due one now.
        bool ReadTurn(const json& aObj, const ScheduleChain::Plan& aPlan, int64_t aNow, ScheduleChain::Turn& aOut)
        {
            const auto it = aObj.find("turn");
            if (it == aObj.end() || !it->is_object()) return false;
            const auto stage = it->find("stage"), number = it->find("number"), at = it->find("at");
            if (stage == it->end() || !stage->is_string() || number == it->end() || !number->is_number_integer() || at == it->end() ||
                !at->is_number_integer())
                return false;
            uint64_t id = 0;
            if (!ParseId(stage->get_ref<const std::string&>(), id)) return false;
            const ScheduleChain::Step* s = StageOf(aPlan, id);
            const auto within = [](const json& j, int64_t aMin, int64_t aMax) {
                if (j.is_number_unsigned() && j.get<uint64_t>() > static_cast<uint64_t>(aMax)) return false;
                const int64_t v = j.get<int64_t>();
                return v >= aMin && v <= aMax;
            };
            // No turn is further off than the longest timer.
            if (!s || !within(*number, 1, s->Time.Times) || !within(*at, 0, aNow + Schedule::kDayMinutes * 60)) return false;
            aOut = {id, number->get<int>(), static_cast<double>(at->get<int64_t>())};
            return true;
        }

        std::string IdText(uint64_t aId)
        {
            char buf[17];
            std::snprintf(buf, sizeof(buf), "%016llx", static_cast<unsigned long long>(aId));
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
        return Dated(b) && DaysOf(b) != EDays::Once;
    }

    bool Dated(const Box& b) { return b.Series ? b.Plan.Begin.Kind == ScheduleChain::EStart::At : b.Times.UsesDays(); }

    bool Awaits(const Box& b) { return b.State == EState::Due || (b.State == EState::Ready && Dated(b)); }

    bool ShowsNow(const Box& b)
    {
        return !b.HideUntilDue || b.Busy || b.State == EState::Ready || b.State == EState::Due;
    }

    int TurnsOf(const Box& b)
    {
        if (!b.Series) return b.Times.Times;
        const ScheduleChain::Step* s = StageOf(b.Plan, b.At.Stage);
        return s ? s->Time.Times : 0;
    }

    uint64_t StageNow(const Box& b, const Now& aNow)
    {
        if (!b.Series || b.Plan.Stages.empty()) return 0;
        if (b.Busy || b.State == EState::Waiting || b.State == EState::Due) return b.At.Stage;
        if (b.State != EState::Ready || !Dated(b)) return b.Plan.Stages.front().Id;
        return ScheduleChain::Join(b.Plan, static_cast<double>(b.Hours.Start), static_cast<double>(aNow.Utc)).Answers.Stage;
    }

    int TurnShown(const Box& b)
    {
        if (b.Series) return b.State == EState::Waiting || b.State == EState::Due ? b.At.Number : 0;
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
        case EWhy::Gone:
            return e.Series ? TR("The schedule chain is gone.") : TR("The macro isn't in Scheduled any more.");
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
        return Dated(b) ? static_cast<double>(aNow.Utc) : aNow.Steady;
    }

    Window List::HoursOf(const Box& b, int64_t aDay) const
    {
        if (!b.Series) return WindowOf(b.Times, aDay, m_Offset);
        Window w;
        w.Start = MomentOf(aDay, b.Plan.Begin.At, m_Offset);
        w.End   = w.Start + static_cast<int64_t>(ScheduleChain::SpanMinutes(b.Plan)) * 60 + kLastTurnSec;
        return w;
    }

    void List::SetTurn(Box& b, const ScheduleChain::Turn& aTurn)
    {
        b.At   = aTurn;
        b.Turn = aTurn.At;
    }

    int64_t List::DayAt(int64_t aUtc) const { return FloorDiv(aUtc + m_Offset(aUtc), kDaySec); }

    void List::LocalTurn(const Box& b, const Now& aNow, int64_t& aDay, int& aMinute) const
    {
        int64_t at;
        if (!Dated(b)) at = aNow.Utc + static_cast<int64_t>(std::llround(b.Turn - aNow.Steady));
        else if (b.State == EState::Waiting || b.State == EState::Due) at = static_cast<int64_t>(b.Turn);
        else at = b.Hours.Start;
        const int64_t local = at + m_Offset(at);
        aDay    = FloorDiv(local, kDaySec);
        aMinute = static_cast<int>((local - aDay * kDaySec) / 60);
    }

    bool List::Allowed(const Box& b, int64_t aDay) const
    {
        return DaysOf(b) != EDays::Chosen || (MaskOf(b) & (1u << WeekdayOf(aDay))) != 0;
    }

    // Hours are over at their end, a set time once it has come.
    bool List::Over(const Box& b, const Window& w, int64_t aUtc) const
    {
        return !b.Series && b.Times.Kind == EKind::At ? w.Start < aUtc : w.End <= aUtc;
    }

    int64_t List::NextDay(const Box& b, int64_t aAfter, const Now& aNow) const
    {
        // From yesterday: hours past midnight belong to the day they began on.
        const int64_t first = std::max(DayAt(aNow.Utc) - 1, aAfter + 1);
        for (int64_t d = first; d < first + 16; d++)
            if (Allowed(b, d) && !Over(b, HoursOf(b, d), aNow.Utc)) return d;
        return first + 1; // never: a set schedule has a day in every week
    }

    void List::SetDay(Box& b, int64_t aDay)
    {
        b.Day         = aDay;
        b.Hours       = HoursOf(b, aDay);
        b.OffsetStart = m_Offset(b.Hours.Start);
        b.OffsetEnd   = m_Offset(b.Hours.End);
    }

    void List::Begin(Box& b, const Now& aNow)
    {
        b.Begun = b.Busy = b.Alert = b.SkippedAhead = false;
        b.Turns = b.Done = 0;
        b.DoneDay = -1;
        b.Turn    = 0.0;
        b.At      = {};
        if (!Dated(b))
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
    bool List::UseTurn(Box& b, const Now& aNow, int64_t aEnd)
    {
        b.Turns++;
        b.Alert = false;
        if (b.Series)
        {
            ScheduleChain::Turn next;
            if (!ScheduleChain::Next(b.Plan, b.At, next)) return RunOver(b, aNow, aEnd);
            SetTurn(b, next);
        }
        else
        {
            double next;
            if (!NextTurn(b, b.Turn, next)) return RunOver(b, aNow, aEnd);
            b.Turn = next;
        }
        b.State = EState::Waiting;
        Changed();
        return true;
    }

    bool List::RunOver(Box& b, const Now& aNow, int64_t aEnd)
    {
        const int turns = b.Turns;
        b.Begun = false;
        b.Turns = 0;
        b.Alert = false;
        Changed();
        // It got too long while it ran (SyncSeries): that run went on, but there's no next one.
        if (b.Series && ScheduleChain::Check(b.Plan) != ScheduleChain::EProblem::None)
        {
            AddBoxEvent(b, EEvent::Cancelled, EWhy::Changed, aNow);
            return false;
        }
        if (!Dated(b))
        {
            b.Done  = turns;
            b.State = EState::Ready;
            return true;
        }
        if (b.Series) return SeriesOver(b, aNow, aEnd);
        if (b.Times.Days == EDays::Once) return false;
        b.DoneDay      = b.Day;
        b.SkippedAhead = false;
        SetDay(b, NextDay(b, b.Day, aNow));
        b.State = EState::Before;
        return true;
    }

    // A schedule chain's run may begin early or on another day (Go to stage), so what comes next is the first start
    // from the run's end on. One that passed while the run went on is left out without an event.
    bool List::SeriesOver(Box& b, const Now& aNow, int64_t aEnd)
    {
        if (DaysOf(b) == EDays::Once)
        {
            if (b.Hours.Start < aEnd || b.DoneDay >= b.Day) return false;
            b.State = EState::Before; // a try-out: its own start is still to come
            return true;
        }
        int64_t past = DayAt(aEnd); // the last day whose start came before the end
        if (HoursOf(b, past).Start >= aEnd) past--;
        b.DoneDay         = std::max(b.DoneDay, past); // a day that was skipped stays skipped
        const int64_t day = NextDay(b, b.DoneDay, aNow);
        b.SkippedAhead    = b.SkippedAhead && day == b.Day;
        SetDay(b, day);
        b.State = EState::Before;
        return true;
    }

    // The zone changed or the clock was set back: the moments are worked out again. A turn that
    // was answered stays answered, and nothing is counted as missed by it.
    bool List::FollowClock(Box& b, const Now& aNow, bool aSetBack)
    {
        if (!Dated(b)) return true;
        const bool zone = m_Offset(b.Hours.Start) != b.OffsetStart || m_Offset(b.Hours.End) != b.OffsetEnd;
        if (!zone && !aSetBack) return true;
        if (zone)
        {
            SetDay(b, b.Day);
            Changed(false);
            if (b.Begun && b.Series) return true; // its turns are so many minutes apart, wherever the player is
            if (b.State == EState::Due && b.Times.Kind == EKind::At) b.Turn = static_cast<double>(b.Hours.Start);
            const auto& marks = b.Hours.Marks;
            if (b.State == EState::Waiting && !std::binary_search(marks.begin(), marks.end(), static_cast<int64_t>(b.Turn)))
            {
                double next;
                if (!NextTurn(b, static_cast<double>(aNow.Utc), next)) return RunOver(b, aNow, aNow.Utc); // none left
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
                    if (!RunOver(b, aNow, b.Hours.End)) return false;
                    break;
                }
                b.State        = !b.Series && b.Times.Kind == EKind::At ? EState::Due : EState::Ready;
                b.Turn         = static_cast<double>(b.Hours.Start);
                b.Alert        = true;
                b.SkippedAhead = false;
                Changed(false);
                break;

            case EState::Ready:
                if (!Dated(b)) return true;
                if (now >= static_cast<double>(b.Hours.End))
                {
                    b.Answered++;
                    AddRunEvent(b, EEvent::Missed, aNow);
                    if (!RunOver(b, aNow, b.Hours.End)) return false;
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
                    b.State = !b.Series && b.Times.Kind == EKind::At ? EState::Before : EState::Waiting;
                    b.Alert = false;
                    Changed(false);
                    return true;
                }
                double next = 0.0;
                bool   hasNext;
                if (b.Series)
                {
                    ScheduleChain::Turn after;
                    hasNext = ScheduleChain::Next(b.Plan, b.At, after);
                    next    = after.At;
                }
                else
                {
                    b.Turns++; // as if it were used up: is there one after it?
                    hasNext = NextTurn(b, b.Turn, next);
                    b.Turns--;
                }
                const double until = hasNext ? next : b.Turn + kLastTurnSec;
                if (now < until) return true;
                b.Answered++;
                AddTurnEvent(b, EEvent::Missed, aNow);
                if (!UseTurn(b, aNow, static_cast<int64_t>(until))) return false;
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
            if (e.Kind == EEvent::Missed && last.Kind == e.Kind && last.Id == e.Id && last.Why == e.Why && last.Stage == e.Stage)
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
        e.Id     = b.Id;
        e.Series = b.Series;
        e.Stage  = b.Series ? b.At.Stage : 0;
        e.Kind   = aKind;
        e.Why    = EWhy::Turn;
        LocalTurn(b, aNow, e.Day, e.Minute);
        e.Today = DayAt(aNow.Utc);
        Add(e);
    }

    // The whole of a run that hasn't begun; for a set time that's its one turn.
    void List::AddRunEvent(const Box& b, EEvent aKind, const Now& aNow)
    {
        Event e;
        e.Id            = b.Id;
        e.Series        = b.Series;
        e.Kind          = aKind;
        e.Why           = !b.Series && b.Times.Kind == EKind::At ? EWhy::Turn : EWhy::Run;
        const int64_t local = b.Hours.Start + m_Offset(b.Hours.Start);
        e.Day    = FloorDiv(local, kDaySec);
        e.Minute = static_cast<int>((local - e.Day * kDaySec) / 60);
        e.Until  = b.Series ? LastTurnMinute(b) : b.Times.To;
        e.Today  = DayAt(aNow.Utc);
        // An event of one message has no hours to name.
        if (b.Series && aKind == EEvent::Missed && ScheduleChain::Total(b.Plan) == 1) e.Why = EWhy::Turn;
        Add(e);
    }

    void List::AddBoxEvent(const Box& b, EEvent aKind, EWhy aWhy, const Now& aNow)
    {
        Event e;
        e.Id     = b.Id;
        e.Series = b.Series;
        e.Kind   = aKind;
        e.Why    = aWhy;
        e.Today  = DayAt(aNow.Utc);
        Add(e);
    }

    int List::LastTurnMinute(const Box& b) const
    {
        return MinuteAt(b.Hours.End - kLastTurnSec);
    }

    int List::MinuteAt(int64_t aUtc) const
    {
        const int64_t local = aUtc + m_Offset(aUtc);
        return static_cast<int>((local - FloorDiv(local, kDaySec) * kDaySec) / 60);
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

    EOpen List::OpenSeries(uint64_t aId, const ScheduleChain::Plan& aPlan, const Now& aNow, size_t aOthers)
    {
        if (Find(aId)) return EOpen::Already;
        if (aId == 0 || ScheduleChain::Check(aPlan) != ScheduleChain::EProblem::None) return EOpen::NotSet;
        if (m_Boxes.size() + aOthers >= kMaxBoxes) return EOpen::Full;
        Box b;
        b.Id     = aId;
        b.Series = true;
        b.Plan   = Bare(aPlan);
        for (const auto& [id, place] : m_Places)
            if (id == aId) b.Place = place; // where it was left the last time
        Begin(b, aNow);
        m_Boxes.push_back(std::move(b));
        Changed();
        return EOpen::Opened;
    }

    bool List::GoToStage(uint64_t aId, uint64_t aStage, const Now& aNow)
    {
        Box* b = FindMutable(aId);
        if (!b || !b->Series || b->Busy || !StageOf(b->Plan, aStage)) return false;
        if (b->State == EState::Due) AddTurnEvent(*b, EEvent::Skipped, aNow);
        if (!b->Begun) b->Turns = b->Done = 0;
        b->Begun = true;
        SetTurn(*b, {aStage, 1, Clock(*b, aNow)});
        b->State = EState::Due;
        b->Alert = false; // the player is looking at it
        Changed();
        return true;
    }

    void List::Cancel(uint64_t aId, EWhy aWhy, const Now& aNow)
    {
        const Box* b = Find(aId);
        if (!b) return;
        AddBoxEvent(*b, EEvent::Cancelled, aWhy, aNow);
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
            if (b->State == EState::Due) b->Answered++;
            AddTurnEvent(*b, EEvent::Skipped, aNow);
            open = UseTurn(*b, aNow, aNow.Utc);
        }
        else
        {
            const int64_t next = NextDay(*b, b->Day, aNow);
            if (next > DayAt(aNow.Utc) + kMaxDaysAhead) return;
            if (b->State == EState::Ready) b->Answered++;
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
        // Which turn a click on Start stands in for is settled now, not when the message goes out.
        if (b->Series && b->State == EState::Ready)
            SetTurn(*b, Dated(*b) ? ScheduleChain::Join(b->Plan, static_cast<double>(b->Hours.Start), static_cast<double>(aNow.Utc)).Answers
                                  : ScheduleChain::First(b->Plan, aNow.Steady));
        Changed(false);
    }

    void List::SendEnded(uint64_t aId, bool aSent, const Now& aNow)
    {
        Box* b = FindMutable(aId);
        if (!b || !b->Busy) return;
        b->Busy = false;
        if (aSent) b->Answered++;
        Changed(false);
        bool open = true;
        if (aSent && b->Series)
        {
            if (b->State == EState::Ready)
            {
                b->Begun = true;
                b->Turns = b->Done = 0;
                if (Dated(*b)) b->DoneDay = std::max(b->DoneDay, b->Day); // also when it's over in its first second
            }
            open = UseTurn(*b, aNow, b->Clicked.Utc);
        }
        else if (aSent && b->State == EState::Due) open = UseTurn(*b, aNow, aNow.Utc);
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
            else open = RunOver(*b, aNow, aNow.Utc);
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
            if (b.Series) continue;
            const Setting* s = aLookup(b.Id);
            if (!s) gone.push_back(b.Id);
            else if (!Schedule::SameTimes(*s, b.Times))
            {
                if (b.Begun || !s->IsSet()) AddBoxEvent(b, EEvent::Cancelled, EWhy::Changed, aNow);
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

    void List::SyncSeries(const PlanFn& aPlans, const Now& aNow)
    {
        using ScheduleChain::EProblem;
        std::vector<uint64_t> gone, closed;
        for (Box& b : m_Boxes)
        {
            if (!b.Series) continue;
            const ScheduleChain::Plan* p = aPlans(b.Id);
            if (!p)
            {
                gone.push_back(b.Id);
                continue;
            }
            if (SamePlan(*p, b.Plan)) continue;
            const bool     running = b.Begun || b.Busy; // it has a turn: the coming or due one, or the one Start stands in for
            const EProblem problem = ScheduleChain::Check(*p);
            const ScheduleChain::Step *was = StageOf(b.Plan, b.At.Stage), *is = StageOf(*p, b.At.Stage);
            const bool sameStart = ScheduleChain::SameStart(p->Begin, b.Plan.Begin);
            const bool goesOn    = running && sameStart && was && is && ScheduleChain::SameTimer(was->Time, is->Time);
            // An event that got too long still goes on to its end: a slip in a later stage's count mustn't end it.
            if (problem != EProblem::None && !(goesOn && problem == EProblem::TooLong))
            {
                AddBoxEvent(b, EEvent::Cancelled, EWhy::Changed, aNow);
                closed.push_back(b.Id);
                continue;
            }
            b.Plan = Bare(*p);
            Changed();
            if (goesOn || (!running && sameStart))
            {
                if (Dated(b))
                {
                    SetDay(b, b.Day); // it may end at another time now
                    if (!running && Over(b, b.Hours, aNow.Utc))
                    {
                        SetDay(b, NextDay(b, b.Day, aNow));
                        b.State = EState::Before;
                        b.Alert = false;
                    }
                }
                if (!Step(b, aNow)) closed.push_back(b.Id);
                continue;
            }
            if (b.Begun) AddBoxEvent(b, EEvent::Cancelled, EWhy::Changed, aNow);
            Begin(b, aNow);
        }
        for (const uint64_t id : gone) Cancel(id, EWhy::Gone, aNow);
        for (const uint64_t id : closed) Erase(id);
    }

    void List::Restart(uint64_t aId, const Setting& aSetting, const Now& aNow)
    {
        Box* b = aId != 0 ? FindMutable(aId) : nullptr;
        if (!b || b->Series || !aSetting.IsSet() || !Schedule::Valid(aSetting)) return;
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
        m_Boxes.erase(std::remove_if(m_Boxes.begin(), m_Boxes.end(), [](const Box& b) { return !b.Series; }), m_Boxes.end());
        m_Events.clear();
        m_Ticked = false;
        Changed(false);
        m_Unsaved = false;
        if (!aJson.is_array()) return;
        std::vector<uint64_t> seen; // also the closed ones: a repeated id never opens twice
        const int64_t today = DayAt(aNow.Utc);
        for (const json& j : aJson)
        {
            if (seen.size() >= kMaxBoxes || m_Boxes.size() >= kMaxBoxes) break;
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
                    AddBoxEvent(b, EEvent::Missed, EWhy::WhileClosed, aNow);
                    m_Unsaved = true;
                    continue;
                }
                open = RunOver(b, aNow, aNow.Utc);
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
            if (b.Series) continue;
            json j{{"id", IdText(b.Id)}, {"locked", b.Locked}, {"hide_until_due", b.HideUntilDue}};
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

    void List::SeriesFromJson(const json& aJson, const PlanFn& aPlans, const Now& aNow)
    {
        m_Boxes.erase(std::remove_if(m_Boxes.begin(), m_Boxes.end(), [](const Box& b) { return b.Series; }), m_Boxes.end());
        Changed(false);
        if (!aJson.is_array()) return;
        std::vector<uint64_t> seen; // also the closed ones
        const int64_t today = DayAt(aNow.Utc);
        for (const json& j : aJson)
        {
            if (seen.size() >= kMaxBoxes || m_Boxes.size() >= kMaxBoxes) break;
            if (!j.is_object()) continue;
            const auto id = j.find("id");
            Box b;
            if (id == j.end() || !id->is_string() || !ParseId(id->get_ref<const std::string&>(), b.Id)) continue;
            if (Find(b.Id) || std::find(seen.begin(), seen.end(), b.Id) != seen.end()) continue;
            const ScheduleChain::Plan* p = aPlans(b.Id);
            if (!p || ScheduleChain::Check(*p) != ScheduleChain::EProblem::None) continue;
            seen.push_back(b.Id);
            b.Series       = true;
            b.Plan         = Bare(*p);
            b.Place        = ReadPlace(j);
            b.Locked       = ReadBool(j, "locked");
            b.HideUntilDue = ReadBool(j, "hide_until_due");

            int64_t day = 0;
            if (!Dated(b) || !ReadDay(j, day) || day > today + kMaxDaysAhead)
            {
                Begin(b, aNow);
                m_Boxes.push_back(std::move(b));
                continue;
            }
            SetDay(b, day);
            b.State = EState::Before;
            ScheduleChain::Turn turn;
            bool    passed = false;
            int64_t end    = b.Hours.End;
            if (ReadTurn(j, b.Plan, aNow.Utc, turn))
            {
                // Its run goes on at the next turn still to come.
                b.Begun = true;
                b.State = EState::Waiting;
                SetTurn(b, turn);
                while (!passed && b.Turn <= static_cast<double>(aNow.Utc))
                {
                    ScheduleChain::Turn next;
                    if (ScheduleChain::Next(b.Plan, b.At, next)) SetTurn(b, next);
                    else passed = true;
                }
                end = static_cast<int64_t>(b.Turn);
            }
            else passed = Over(b, b.Hours, aNow.Utc);
            bool open = true;
            if (passed)
            {
                open = RunOver(b, aNow, end);
                if (!open)
                {
                    AddBoxEvent(b, EEvent::Missed, EWhy::WhileClosed, aNow);
                    m_Unsaved = true;
                    continue;
                }
            }
            if (!b.Begun)
            {
                // A day beyond the next one was skipped to or followed a run that began early, which a Once can't be.
                const int64_t next = NextDay(b, -1, aNow);
                if (!passed && (!Allowed(b, b.Day) || (DaysOf(b) == EDays::Once && b.Day > next))) SetDay(b, next);
                b.SkippedAhead = b.Day > next;
            }
            open    = Step(b, aNow);
            b.Alert = false;
            if (open) m_Boxes.push_back(std::move(b));
        }
    }

    json List::SeriesToJson() const
    {
        json out = json::array();
        for (const Box& b : m_Boxes)
        {
            if (!b.Series) continue;
            json j{{"id", IdText(b.Id)}, {"locked", b.Locked}, {"hide_until_due", b.HideUntilDue}};
            if (b.Place.Valid) WritePlace(j, b.Place);
            if (Dated(b))
            {
                j["day"] = DateText(b.Day);
                if (b.Begun) j["turn"] = {{"stage", IdText(b.At.Stage)}, {"number", b.At.Number}, {"at", static_cast<int64_t>(b.At.At)}};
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
            WritePlace(out[IdText(id)], place);
        }
        return out;
    }

    // --- Texts ------------------------------------------------------------------------------------

    int64_t SecondsLeft(const Box& b, const Now& aNow)
    {
        return static_cast<int64_t>(std::ceil(b.Turn - (Dated(b) ? static_cast<double>(aNow.Utc) : aNow.Steady)));
    }

    std::string Countdown(int64_t aSeconds)
    {
        const long long s = std::max<int64_t>(aSeconds, 0);
        char buf[48];
        if (s >= 3600) std::snprintf(buf, sizeof(buf), "%lld:%02lld:%02lld", s / 3600, s / 60 % 60, s % 60);
        else std::snprintf(buf, sizeof(buf), "%lld:%02lld", s / 60, s % 60);
        return buf;
    }

    std::string ShortCountdown(int64_t aSeconds)
    {
        return aSeconds < 3600 ? Countdown(aSeconds) : Localization::Fmt(TR("%d h"), static_cast<int>(aSeconds / 3600));
    }

    std::string When(const List& aList, const Box& b, const Now& aNow, bool a12Hours)
    {
        using Localization::Fmt;
        const std::string every = b.Series ? std::string() : Schedule::EveryText(b.Times.EveryMin, true);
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
            if (b.Series)
            {
                if (ahead <= 0) return Fmt(TR("Starts %s"), at.c_str());
                if (ahead == 1) return Fmt(TR("Starts tomorrow %s"), at.c_str());
                if (ahead < 7) return Fmt(TR("Starts %s %s"), DayWord(day), at.c_str());
                return Fmt(TR("Starts %s %s (in %d days)"), DayWord(day), at.c_str(), static_cast<int>(ahead));
            }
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
            if (b.Series)
                return Dated(b) ? Fmt(TR("Until %s"), Schedule::Clock(aList.LastTurnMinute(b), a12Hours).c_str())
                                : ScheduleChain::StageWords(b.Plan.Stages.front().Time, true);
            return b.Times.Hours ? Fmt(TR("Until %s, %s"), Schedule::Clock(b.Times.To, a12Hours).c_str(), every.c_str()) : every;
        case EState::Waiting: return Fmt(TR("next in %s"), Countdown(SecondsLeft(b, aNow)).c_str());
        case EState::Due:
            aList.LocalTurn(b, aNow, day, minute);
            return Fmt(TR("due %s"), Schedule::Clock(minute, a12Hours).c_str());
        }
        return {};
    }

    std::vector<StageTime> StageTimes(const List& aList, const Box& b, const Now& aNow)
    {
        std::vector<StageTime> out;
        if (!b.Series) return out;
        const std::vector<ScheduleChain::Between> times = ScheduleChain::Times(b.Plan);
        const uint64_t here   = StageNow(b, aNow);
        const bool     inTurn = b.State == EState::Waiting || b.State == EState::Due;
        // When the plan's minute 0 was: the start, or worked back from the current turn.
        double zero = static_cast<double>(b.Hours.Start);
        for (size_t i = 0; inTurn && i < times.size(); i++)
            if (b.Plan.Stages[i].Id == b.At.Stage)
                zero = b.Turn - (times[i].From + (b.At.Number - 1) * b.Plan.Stages[i].Time.EveryMin) * 60.0;
        if (!Dated(b)) zero += static_cast<double>(aNow.Utc) - aNow.Steady;
        const auto clock = [&](int aMinute) {
            const int64_t at = static_cast<int64_t>(std::llround(zero)) + static_cast<int64_t>(aMinute) * 60;
            return aList.MinuteAt(at);
        };
        bool passed = inTurn;
        for (size_t i = 0; i < times.size(); i++)
        {
            StageTime t;
            t.Id   = b.Plan.Stages[i].Id;
            t.Here = t.Id == here;
            if (t.Here) passed = false;
            t.Kind = passed ? EStageTime::Over : inTurn || Dated(b) ? EStageTime::Clock : EStageTime::AfterStart;
            if (t.Kind == EStageTime::Clock)
            {
                t.From = clock(times[i].From);
                t.To   = clock(times[i].To);
            }
            else if (t.Kind == EStageTime::AfterStart)
            {
                t.From = times[i].From;
                t.To   = times[i].To;
            }
            out.push_back(t);
        }
        return out;
    }

    const char* ButtonWord(const Box& b, bool aForce)
    {
        const bool start = b.State != EState::Due && (b.Series || b.Times.Kind != EKind::At);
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
