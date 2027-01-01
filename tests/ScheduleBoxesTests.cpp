// SPDX-License-Identifier: LGPL-3.0-only
// Standalone tests for the boxes of scheduled macros (src/ScheduleBoxes.*): the turns, the states,
// what each action does, the clock (midnight, both clock changes, another time zone, the PC's clock
// set back), the saved boxes (untrusted) and when a click counts. Above all: nothing moves on
// without a click that the sender reported as sent.

#include <cstdio>
#include <map>
#include <string>
#include <vector>

#include <nlohmann/json.hpp>

#include "ScheduleBoxes.h"
#include "TestCheck.h"

using namespace ScheduleBoxes;
using nlohmann::json;
using Schedule::EDays;
using Schedule::EKind;
using Schedule::Setting;

namespace
{
    // New York in 2026: UTC-5, UTC-4 from 8 March 2:00 to 1 November 2:00.
    int64_t NewYork(int64_t aUtc)
    {
        const int64_t start = DayOf(2026, 3, 8) * 86400 + 7 * 3600, end = DayOf(2026, 11, 1) * 86400 + 6 * 3600;
        return aUtc >= start && aUtc < end ? -4 * 3600 : -5 * 3600;
    }

    // The PC: its clock, a steady clock and a zone that can change.
    struct Pc
    {
        OffsetFn Zone = NewYork;
        Now      T;
        List     Boxes{[this](int64_t u) { return Zone(u); }};
        std::map<uint64_t, Setting> Library;

        explicit Pc(int aMonth, int aDay, int aHour, int aMinute, int aSecond = 0)
        {
            T.Utc    = At(aMonth, aDay, aHour, aMinute) + aSecond;
            T.Steady = 1000.0;
        }
        int64_t At(int aMonth, int aDay, int aHour, int aMinute) const { return MomentOf(DayOf(2026, aMonth, aDay), aHour * 60 + aMinute, Zone); }

        // Time passes, the boxes looked at once a second.
        void Run(int aSeconds)
        {
            for (int i = 0; i < aSeconds; i++)
            {
                T.Utc++;
                T.Steady += 1.0;
                Boxes.Tick(T);
            }
        }
        void RunTo(int aMonth, int aDay, int aHour, int aMinute, int aSecond = 0)
        {
            Run(static_cast<int>(At(aMonth, aDay, aHour, aMinute) + aSecond - T.Utc));
        }
        // The PC slept (or the clock and the steady clock both jumped on).
        void Sleep(int64_t aSeconds)
        {
            T.Utc += aSeconds;
            T.Steady += static_cast<double>(aSeconds);
            Boxes.Tick(T);
        }
        EOpen Open(uint64_t aId, const Setting& s)
        {
            Library[aId] = s;
            return Boxes.Open(aId, s, T, 0);
        }
        void Click(uint64_t aId, bool aSent = true, int aTakes = 1)
        {
            Boxes.SendStarted(aId, T);
            Run(aTakes);
            Boxes.SendEnded(aId, aSent, T);
        }
        const Box& B(uint64_t aId = 1) const
        {
            static const Box none;
            const Box* b = Boxes.Find(aId);
            CHECK(b != nullptr);
            return b ? *b : none;
        }
        EState State(uint64_t aId = 1) const { return B(aId).State; }
        std::string When(uint64_t aId = 1) const { return ScheduleBoxes::When(Boxes, B(aId), T, true); }
        List::LookupFn Lookup() const
        {
            return [this](uint64_t id) -> const Setting* {
                const auto it = Library.find(id);
                return it == Library.end() ? nullptr : &it->second;
            };
        }
        // The addon closes and starts again aSeconds later.
        void Restart(int64_t aSeconds)
        {
            const json saved = json::parse(Boxes.ToJson().dump());
            T.Utc += aSeconds;
            T.Steady = 5.0; // another start of the PC
            Boxes.FromJson(saved, Lookup(), T);
        }
    };

    Setting Hours(int aEvery, int aFrom, int aTo, EDays aDays = EDays::Daily, int aTimes = 0, uint8_t aMask = Schedule::D_All)
    {
        Setting s;
        s.Kind     = EKind::Every;
        s.EveryMin = aEvery;
        s.Hours    = true;
        s.From     = aFrom;
        s.To       = aTo;
        s.Days     = aDays;
        s.DayMask  = aMask;
        s.Times    = aTimes;
        return s;
    }

    Setting Every(int aEvery, int aTimes = 0)
    {
        Setting s;
        s.Kind     = EKind::Every;
        s.EveryMin = aEvery;
        s.Times    = aTimes;
        return s;
    }

    Setting AtTime(int aAt, EDays aDays = EDays::Daily, uint8_t aMask = Schedule::D_All)
    {
        Setting s;
        s.Kind    = EKind::At;
        s.At      = aAt;
        s.Days    = aDays;
        s.DayMask = aMask;
        return s;
    }

    constexpr int k730pm = 19 * 60 + 30;
    constexpr int k10pm  = 22 * 60;

    std::string Text(const std::vector<Event>& aEvents)
    {
        std::string out;
        for (const Event& e : aEvents)
        {
            out += e.Kind == EEvent::Skipped ? "S" : e.Kind == EEvent::Missed ? "M" : "C";
            out += std::to_string(e.Id);
            if (e.Count > 1) out += "x" + std::to_string(e.Count);
            out += ": " + Detail(e, true) + "|";
        }
        return out;
    }

    void TestDates()
    {
        CHECK(DayOf(1970, 1, 1) == 0 && WeekdayOf(0) == 3);
        CHECK(DayOf(2026, 12, 24) == 20811 && WeekdayOf(20811) == 3); // a Thursday
        CHECK(WeekdayOf(DayOf(2024, 2, 29)) == 3 && WeekdayOf(-1) == 2);
        for (int64_t d = -200000; d < 200000; d += 37)
        {
            int y, m, dd;
            DateOf(d, y, m, dd);
            CHECK(m >= 1 && m <= 12 && dd >= 1 && dd <= 31 && DayOf(y, m, dd) == d);
        }
    }

    void TestMoments()
    {
        const int64_t day = 86400;
        // An ordinary day, both halves of the year.
        CHECK(MomentOf(DayOf(2026, 1, 10), 600, NewYork) == DayOf(2026, 1, 10) * day + 15 * 3600);
        CHECK(MomentOf(DayOf(2026, 7, 10), 600, NewYork) == DayOf(2026, 7, 10) * day + 14 * 3600);
        // Forward: 2:30 doesn't exist and moves on to 3:30; the hours around it are as they are.
        const int64_t mar = DayOf(2026, 3, 8);
        CHECK(MomentOf(mar, 119, NewYork) == mar * day + 6 * 3600 + 59 * 60);
        CHECK(MomentOf(mar, 150, NewYork) == mar * day + 7 * 3600 + 30 * 60);
        CHECK(MomentOf(mar, 150, NewYork) == MomentOf(mar, 210, NewYork));
        CHECK(MomentOf(mar, 180, NewYork) == mar * day + 7 * 3600);
        // Back: 1:30 comes twice, the first counts.
        const int64_t nov = DayOf(2026, 11, 1);
        CHECK(MomentOf(nov, 90, NewYork) == nov * day + 5 * 3600 + 30 * 60);
        CHECK(MomentOf(nov, 120, NewYork) == nov * day + 7 * 3600);
        // Past midnight of the day it began on.
        CHECK(MomentOf(DayOf(2026, 5, 1), 1440 + 60, NewYork) == MomentOf(DayOf(2026, 5, 2), 60, NewYork));
    }

    void TestWindows()
    {
        Window w = WindowOf(Hours(15, k730pm, k10pm), DayOf(2026, 5, 1), NewYork);
        CHECK(w.Marks.size() == 11 && w.Marks.front() == w.Start && w.Marks.back() == w.End); // 10:00 itself
        w = WindowOf(Hours(40, k730pm, k10pm), DayOf(2026, 5, 1), NewYork);
        CHECK(w.Marks.size() == 4 && w.Marks.back() == w.Start + 7200);
        w = WindowOf(Hours(30, 22 * 60, 60), DayOf(2026, 5, 1), NewYork); // 10 pm to 1 am
        CHECK(w.End - w.Start == 3 * 3600 && w.Marks.size() == 7);
        // Clocks forward: 1:00 to 4:00 lasts two hours, and no mark comes twice or outside.
        w = WindowOf(Hours(15, 60, 240), DayOf(2026, 3, 8), NewYork);
        CHECK(w.End - w.Start == 2 * 3600 && w.Marks.size() == 9);
        for (size_t i = 1; i < w.Marks.size(); i++) CHECK(w.Marks[i] - w.Marks[i - 1] == 900);
        // Its start is skipped: the hours keep their length.
        w = WindowOf(Hours(15, 150, 195), DayOf(2026, 3, 8), NewYork);
        CHECK(w.End - w.Start == 45 * 60 && !w.Marks.empty() && w.Marks.front() >= w.Start && w.Marks.back() <= w.End);
        // Clocks back: a time that comes twice counts once (1:00 to 1:45, then 2:00 an hour later).
        w = WindowOf(Hours(15, 60, 180), DayOf(2026, 11, 1), NewYork);
        CHECK(w.End - w.Start == 3 * 3600 && w.Marks.size() == 9);
    }

    void TestHoursRun()
    {
        Pc pc(5, 1, 19, 13);
        CHECK(pc.Open(1, Hours(15, k730pm, k10pm)) == EOpen::Opened);
        CHECK(pc.Open(1, Hours(15, k730pm, k10pm)) == EOpen::Already);
        CHECK(pc.State() == EState::Before && !CanSend(pc.B()) && CanSkip(pc.B()));
        CHECK(pc.When() == "Starts 7:30 pm, every 15 min" && std::string(ButtonWord(pc.B(), false)) == "Start");
        pc.Boxes.SendStarted(1, pc.T); // before its time a click does nothing
        CHECK(!pc.B().Busy);
        pc.RunTo(5, 1, 19, 29, 59);
        CHECK(pc.State() == EState::Before && !pc.B().Alert);
        pc.Run(1);
        CHECK(pc.State() == EState::Ready && pc.B().Alert && pc.When() == "Until 10:00 pm, every 15 min");
        // Nothing happens by itself: it's still Ready much later, with nothing used up.
        pc.RunTo(5, 1, 19, 44);
        CHECK(pc.State() == EState::Ready && pc.B().Turns == 0 && !pc.B().Begun);
        pc.Click(1);
        // Start at 7:44: 7:45 is less than half an interval away and is left out.
        CHECK(pc.State() == EState::Waiting && pc.B().Begun && pc.B().Turns == 1 && pc.When() == "next in 15:59");
        pc.RunTo(5, 1, 20, 0);
        CHECK(pc.State() == EState::Due && pc.B().Alert && pc.When() == "due 8:00 pm");
        CHECK(std::string(ButtonWord(pc.B(), false)) == "Send" && std::string(ButtonWord(pc.B(), true)) == "Force Send");
        // A late answer doesn't shift the next turn.
        pc.RunTo(5, 1, 20, 14, 30);
        pc.Click(1);
        CHECK(pc.State() == EState::Waiting && pc.When() == "next in 0:29");
        pc.RunTo(5, 1, 20, 15);
        CHECK(pc.State() == EState::Due);
        // Unanswered: replaced by the next turn, and missed.
        pc.RunTo(5, 1, 20, 30);
        CHECK(pc.State() == EState::Due && pc.When() == "due 8:30 pm" && pc.B().Turns == 3);
        CHECK(Text(pc.Boxes.TakeEvents()) == "M1: Due 8:15 pm, not answered.|");
        pc.RunTo(5, 1, 21, 50);
        pc.Boxes.TakeEvents();
        pc.Click(1);
        // The last turn (10:00, the end itself) stays for 30 minutes; then the next day's.
        pc.RunTo(5, 1, 22, 29, 59);
        CHECK(pc.State() == EState::Due && pc.When() == "due 10:00 pm");
        pc.Run(1);
        CHECK(pc.State() == EState::Before && pc.When() == "Starts tomorrow 7:30 pm, every 15 min" && !pc.B().Begun);
        CHECK(Text(pc.Boxes.TakeEvents()) == "M1: Due 10:00 pm, not answered.|");
        // Each day needs its own Start.
        pc.RunTo(5, 2, 19, 30);
        CHECK(pc.State() == EState::Ready && pc.B().Turns == 0);
        // Not started at all: one entry.
        pc.RunTo(5, 2, 22, 0);
        CHECK(pc.State() == EState::Before);
        CHECK(Text(pc.Boxes.TakeEvents()) == "M1: Not started between 7:30 pm and 10:00 pm.|");
    }

    void TestStartNearMark()
    {
        // Exactly half an interval away still counts.
        Pc a(5, 1, 19, 37, 30);
        a.Open(1, Hours(15, k730pm, k10pm));
        CHECK(a.State() == EState::Ready && !a.B().Alert); // opened within the hours: at once, without a pulse
        a.Click(1);
        CHECK(static_cast<int64_t>(a.B().Turn) == a.At(5, 1, 19, 45));
        Pc b(5, 1, 19, 37, 31);
        b.Open(1, Hours(15, k730pm, k10pm));
        b.Click(1);
        CHECK(static_cast<int64_t>(b.B().Turn) == b.At(5, 1, 20, 0));
        // On a mark: that mark is Start's own.
        Pc c(5, 1, 19, 30);
        c.Open(1, Hours(15, k730pm, k10pm));
        c.Click(1);
        CHECK(static_cast<int64_t>(c.B().Turn) == c.At(5, 1, 19, 45));
        // Too late for another mark: Start is the whole run.
        Pc d(5, 1, 21, 58);
        d.Open(1, Hours(15, k730pm, k10pm));
        d.Click(1);
        CHECK(d.State() == EState::Before && d.Boxes.TakeEvents().empty());
        // It counts from the click, however long the macro then waited for chat.
        Pc e(5, 1, 19, 37);
        e.Open(1, Hours(15, k730pm, k10pm));
        e.Click(1, true, 55);
        CHECK(static_cast<int64_t>(e.B().Turn) == e.At(5, 1, 19, 45));
    }

    // Only a send the sender reports as done uses a turn up.
    void TestSends()
    {
        Pc pc(5, 1, 19, 30);
        pc.Open(1, Hours(15, k730pm, k10pm, EDays::Daily, 3));
        CHECK(TurnShown(pc.B()) == 1);
        pc.Click(1, false);
        CHECK(pc.State() == EState::Ready && !pc.B().Begun && pc.B().Turns == 0 && CanSend(pc.B()));
        pc.Boxes.SendEnded(1, true, pc.T); // a send that wasn't this box's
        CHECK(pc.State() == EState::Ready && !pc.B().Begun);
        pc.Click(1);
        CHECK(pc.State() == EState::Waiting && TurnShown(pc.B()) == 2);
        pc.Boxes.SendStarted(1, pc.T); // while it waits a click does nothing
        CHECK(!pc.B().Busy);
        pc.RunTo(5, 1, 19, 45);
        pc.Click(1, false);
        CHECK(pc.State() == EState::Due && pc.B().Turns == 1 && CanSend(pc.B()) && pc.Boxes.TakeEvents().empty());
        // While it's sent or held nothing is missed, nothing else can be clicked.
        pc.RunTo(5, 1, 19, 59, 30);
        pc.Boxes.SendStarted(1, pc.T);
        CHECK(!CanSend(pc.B()) && !CanSkip(pc.B()));
        pc.Run(60);
        CHECK(pc.State() == EState::Due && pc.B().Turns == 1 && pc.Boxes.TakeEvents().empty());
        pc.Boxes.Skip(1, pc.T);
        CHECK(pc.B().Turns == 1);
        pc.Boxes.SendEnded(1, true, pc.T);
        // The turn that came meanwhile is due at once.
        CHECK(pc.State() == EState::Due && pc.B().Turns == 2 && TurnShown(pc.B()) == 3);
        // The third of three is the last: 30 minutes, past its next mark.
        pc.RunTo(5, 1, 20, 29, 59);
        CHECK(pc.State() == EState::Due && pc.When() == "due 8:00 pm");
        pc.Click(1);
        CHECK(pc.State() == EState::Before && pc.Boxes.TakeEvents().empty());
        // A failed send whose turn passed meanwhile is missed after all.
        Pc f(5, 1, 19, 0);
        f.Open(1, Every(1));
        f.Click(1);
        f.Run(60);
        CHECK(f.State() == EState::Due);
        f.Click(1, false, 70);
        CHECK(f.State() == EState::Due && f.B().Turns == 2);
        CHECK(Text(f.Boxes.TakeEvents()) == "M1: Due 7:01 pm, not answered.|");
    }

    void TestNoHours()
    {
        Pc pc(5, 1, 19, 34);
        pc.Open(1, Every(15, 3));
        CHECK(pc.State() == EState::Ready && !CanSkip(pc.B()) && pc.When() == "every 15 min");
        pc.Run(86400); // it waits for Start for as long as it takes
        CHECK(pc.State() == EState::Ready && pc.Boxes.TakeEvents().empty());
        pc.RunTo(5, 2, 19, 34, 20);
        pc.Click(1);
        CHECK(pc.When() == "next in 14:59" && CanSkip(pc.B()));
        // The PC's clock doesn't affect it.
        pc.T.Utc -= 7200;
        pc.Run(899);
        CHECK(pc.State() == EState::Due && pc.When() == "due 5:49 pm");
        pc.T.Utc += 7200;
        pc.Run(100);
        pc.Click(1);
        CHECK(pc.State() == EState::Waiting && pc.B().Turns == 2);
        pc.Boxes.Skip(1, pc.T); // the coming one, the last of three
        CHECK(pc.State() == EState::Ready && pc.When() == "Done: 3 of 3" && TurnShown(pc.B()) == 1);
        CHECK(Text(pc.Boxes.TakeEvents()) == "S1: The turn at 8:04 pm.|");
        pc.Click(1);
        CHECK(pc.State() == EState::Waiting && pc.B().Done == 0);
        // Nobody there: turn 2 is missed when turn 3 comes, and that one after 30 minutes.
        pc.Run(15 * 60 * 2 + 30 * 60);
        CHECK(pc.State() == EState::Ready && pc.B().Done == 3);
        const std::vector<Event> missed = pc.Boxes.TakeEvents();
        CHECK(missed.size() == 1 && missed[0].Kind == EEvent::Missed && missed[0].Count == 2);
        // Once only.
        Pc one(5, 1, 12, 0);
        one.Open(1, Every(15, 1));
        one.Click(1);
        CHECK(one.State() == EState::Ready && one.When() == "Done: 1 of 1");
        // The PC sleeps for a week: counted in one entry, and it's due once.
        Pc z(5, 1, 12, 0);
        z.Open(1, Every(1));
        z.Click(1);
        z.Sleep(7 * 86400);
        CHECK(z.State() == EState::Due);
        const std::vector<Event> many = z.Boxes.TakeEvents();
        CHECK(many.size() == 1 && many[0].Count == 7 * 1440 - 1);
    }

    void TestSetTime()
    {
        Pc pc(5, 1, 19, 0); // a Friday
        pc.Open(1, AtTime(19 * 60 + 15));
        CHECK(pc.State() == EState::Before && pc.When() == "At 7:15 pm" && std::string(ButtonWord(pc.B(), false)) == "Send");
        pc.RunTo(5, 1, 19, 15);
        CHECK(pc.State() == EState::Due && pc.B().Alert && pc.When() == "due 7:15 pm");
        pc.Click(1);
        CHECK(pc.State() == EState::Before && pc.When() == "Tomorrow at 7:15 pm");
        pc.RunTo(5, 2, 19, 45);
        CHECK(pc.State() == EState::Before && Text(pc.Boxes.TakeEvents()) == "M1: Due 7:15 pm, not answered.|");
        // Opened after its time: the next day it allows.
        Pc late(5, 1, 19, 16);
        late.Open(1, AtTime(19 * 60 + 15, EDays::Chosen, Schedule::D_Mon | Schedule::D_Fri));
        CHECK(late.When() == "Mon at 7:15 pm");
        late.Boxes.Skip(1, late.T);
        CHECK(late.When() == "Fri at 7:15 pm (in 7 days)" && Text(late.Boxes.TakeEvents()) == "S1: The turn at Mon 7:15 pm.|");
        // Once: sent, skipped or missed, the box closes itself.
        for (int how = 0; how < 3; how++)
        {
            Pc o(5, 1, 19, 14, 59);
            o.Open(1, AtTime(19 * 60 + 15, EDays::Once));
            CHECK(!CanSkip(o.B()));
            o.Boxes.Skip(1, o.T);
            CHECK(o.State() == EState::Before);
            o.Run(1);
            CHECK(o.State() == EState::Due && CanSkip(o.B()));
            if (how == 0) o.Click(1);
            else if (how == 1) o.Boxes.Skip(1, o.T);
            else o.Run(kLastTurnSec);
            CHECK(o.Boxes.Empty());
            CHECK(o.Boxes.TakeEvents().size() == (how == 0 ? 0u : 1u));
        }
        // Exactly at its time it's due.
        Pc now(5, 1, 19, 15);
        now.Open(1, AtTime(19 * 60 + 15, EDays::Once));
        CHECK(now.State() == EState::Due && !now.B().Alert);
    }

    void TestMidnight()
    {
        // 10 pm to 1 am on Fridays, opened at half past midnight on Saturday: Friday's hours.
        Pc pc(5, 2, 0, 30);
        pc.Open(1, Hours(30, 22 * 60, 60, EDays::Chosen, 0, Schedule::D_Fri));
        CHECK(pc.State() == EState::Ready && pc.B().Day == DayOf(2026, 5, 1));
        pc.Click(1);
        CHECK(static_cast<int64_t>(pc.B().Turn) == pc.At(5, 2, 1, 0));
        pc.RunTo(5, 2, 1, 0);
        pc.Click(1);
        CHECK(pc.State() == EState::Before && pc.B().Day == DayOf(2026, 5, 8));
        CHECK(pc.When() == "Starts Fri 10:00 pm, every 30 min");
        // Across midnight within a run.
        Pc run(5, 1, 23, 50);
        run.Open(1, Hours(30, 22 * 60, 60));
        run.Click(1);
        CHECK(static_cast<int64_t>(run.B().Turn) == run.At(5, 2, 0, 30));
        run.RunTo(5, 2, 0, 30);
        CHECK(run.State() == EState::Due && run.B().Begun && run.When() == "due 12:30 am");
        // A set time at midnight.
        Pc m(5, 1, 23, 59);
        m.Open(1, AtTime(0));
        CHECK(m.When() == "Tomorrow at 12:00 am");
        m.Run(60);
        CHECK(m.State() == EState::Due);
    }

    void TestSkip()
    {
        Pc pc(5, 1, 19, 0);
        pc.Open(1, Hours(15, k730pm, k10pm));
        pc.Boxes.Skip(1, pc.T); // not today
        CHECK(pc.State() == EState::Before && pc.When() == "Starts tomorrow 7:30 pm, every 15 min");
        CHECK(Text(pc.Boxes.TakeEvents()) == "S1: The run starting 7:30 pm.|");
        pc.RunTo(5, 1, 21, 0);
        CHECK(pc.State() == EState::Before && pc.Boxes.TakeEvents().empty());
        pc.RunTo(5, 2, 19, 40);
        CHECK(pc.State() == EState::Ready);
        pc.Boxes.Skip(1, pc.T); // Ready: today's too
        CHECK(pc.State() == EState::Before && pc.B().Day == DayOf(2026, 5, 3));
        pc.Boxes.TakeEvents();
        pc.RunTo(5, 3, 19, 30);
        pc.Click(1);
        pc.Boxes.Skip(1, pc.T); // Waiting: the coming one
        CHECK(pc.State() == EState::Waiting && static_cast<int64_t>(pc.B().Turn) == pc.At(5, 3, 20, 0) && pc.B().Turns == 2);
        pc.RunTo(5, 3, 20, 0);
        pc.Boxes.Skip(1, pc.T); // Due: that one
        CHECK(pc.State() == EState::Waiting && static_cast<int64_t>(pc.B().Turn) == pc.At(5, 3, 20, 15));
        CHECK(Text(pc.Boxes.TakeEvents()) == "S1: The turn at 7:45 pm.|S1: The turn at 8:00 pm.|");
        // Skipped again and again it stops about a year ahead.
        Pc far(5, 1, 12, 0);
        far.Open(1, AtTime(k730pm));
        for (int i = 0; i < 1000; i++) far.Boxes.Skip(1, far.T);
        CHECK(far.B().Day == DayOf(2026, 5, 1) + kMaxDaysAhead);
        CHECK(!far.When().empty());
    }

    void TestClockChanges()
    {
        // Clocks forward: a set time that doesn't exist comes an hour later.
        Pc f(3, 7, 12, 0);
        f.Open(1, AtTime(150));
        CHECK(f.When() == "Tomorrow at 3:30 am");
        f.RunTo(3, 8, 3, 30);
        CHECK(f.State() == EState::Due);
        f.Click(1);
        CHECK(f.When() == "Tomorrow at 2:30 am");
        // Clocks back: one that comes twice is due once.
        Pc b(10, 31, 12, 0);
        b.Open(1, AtTime(90));
        b.Run(static_cast<int>(MomentOf(DayOf(2026, 11, 1), 90, NewYork) - b.T.Utc));
        CHECK(b.State() == EState::Due);
        b.Click(1);
        CHECK(b.State() == EState::Before && b.B().Day == DayOf(2026, 11, 2));
        b.Run(3600);
        CHECK(b.State() == EState::Before && b.B().Day == DayOf(2026, 11, 2) && b.Boxes.TakeEvents().empty());
        // A run over the change goes on without a reset.
        Pc r(3, 8, 1, 0);
        r.Open(1, Hours(15, 60, 240));
        r.Click(1);
        for (int i = 0; i < 7; i++)
        {
            r.Run(static_cast<int>(static_cast<int64_t>(r.B().Turn) - r.T.Utc));
            CHECK(r.State() == EState::Due);
            r.Click(1);
        }
        CHECK(r.B().Begun && r.B().Turns == 8 && r.Boxes.TakeEvents().empty());
    }

    void TestTimeZone()
    {
        // The player's PC goes from New York to London time (5 hours on) before the hours.
        const OffsetFn london = [](int64_t) { return static_cast<int64_t>(3600); };
        Pc pc(5, 1, 12, 0);
        pc.Open(1, Hours(15, k730pm, k10pm));
        pc.Zone = london;
        pc.Run(1);
        CHECK(pc.B().Hours.Start == MomentOf(DayOf(2026, 5, 1), k730pm, london) && pc.State() == EState::Before);
        // Its hours are over there: the next day's, without an entry.
        Pc over(5, 1, 18, 0);
        over.Open(1, Hours(15, k730pm, k10pm));
        over.Zone = london;
        over.Run(1);
        CHECK(over.State() == EState::Before && over.B().Day == DayOf(2026, 5, 2) && over.Boxes.TakeEvents().empty());
        // During a run: it goes on with the turns still to come there, or is over.
        Pc run(5, 1, 19, 30);
        run.Open(1, Hours(15, k730pm, k10pm));
        run.Click(1);
        run.Zone = [](int64_t) { return int64_t{-3 * 3600 + 20 * 60}; };
        run.Run(1);
        CHECK(run.State() == EState::Waiting && run.B().Begun && run.B().Turns == 1 && run.B().Turn > static_cast<double>(run.T.Utc));
        run.Zone = london;
        run.Run(1);
        CHECK(run.State() == EState::Before && !run.B().Begun && run.Boxes.TakeEvents().empty());
    }

    void TestClockSetBack()
    {
        // A due turn that's still to come again waits for it again.
        Pc pc(5, 1, 19, 14, 50);
        pc.Open(1, AtTime(19 * 60 + 15));
        pc.Run(20);
        CHECK(pc.State() == EState::Due);
        pc.T.Utc -= 3; // a small correction undoes nothing
        pc.Run(1);
        CHECK(pc.State() == EState::Due);
        pc.T.Utc -= 600;
        pc.Run(1);
        CHECK(pc.State() == EState::Before && !pc.B().Alert);
        pc.RunTo(5, 1, 19, 15);
        CHECK(pc.State() == EState::Due);
        pc.Click(1);
        // Answered: it doesn't come again.
        pc.T.Utc -= 1200;
        pc.Run(1300);
        CHECK(pc.State() == EState::Before && pc.B().Day == DayOf(2026, 5, 2) && pc.Boxes.TakeEvents().empty());
        // A run: the answered turns stay answered.
        Pc run(5, 1, 19, 30);
        run.Open(1, Hours(15, k730pm, k10pm));
        run.Click(1);
        run.RunTo(5, 1, 19, 45);
        run.Click(1);
        run.T.Utc -= 1200;
        run.Run(1);
        CHECK(run.State() == EState::Waiting && run.B().Turns == 2 && static_cast<int64_t>(run.B().Turn) == run.At(5, 1, 20, 0));
        // The clock was a day ahead: today's hours are offered after all, unless the player skipped them.
        for (const bool skipped : {false, true})
        {
            Pc a(5, 2, 12, 0);
            a.Open(1, Hours(15, k730pm, k10pm));
            if (skipped) a.Boxes.Skip(1, a.T);
            const int64_t was = a.B().Day;
            a.Boxes.Tick(a.T);
            a.T.Utc -= 86400;
            a.Run(1);
            CHECK(a.B().Day == (skipped ? was : DayOf(2026, 5, 1)));
        }
        // Set far ahead during a run: what passed is missed in one entry, and the box goes on.
        Pc on(5, 1, 19, 30);
        on.Open(1, Hours(15, k730pm, k10pm));
        on.Click(1);
        on.T.Utc += 3 * 86400;
        on.Run(1);
        CHECK(on.State() == EState::Ready && on.B().Day == DayOf(2026, 5, 4) && !on.B().Begun);
        const std::vector<Event> missed = on.Boxes.TakeEvents();
        CHECK(missed.size() == 1 && missed[0].Count == 10);
    }

    void TestLibraryChanges()
    {
        Pc pc(5, 1, 19, 30);
        pc.Open(1, Hours(15, k730pm, k10pm));
        pc.Open(2, Every(10));
        pc.Boxes.SetPlace(1, QuickWindow::SpotFor({10.0f, 20.0f}, {800.0f, 600.0f}));
        pc.Click(1);
        const uint64_t gen = pc.Boxes.Gen();
        pc.Boxes.Sync(pc.Lookup(), pc.T); // an edit that left the schedules alone
        CHECK(pc.Boxes.Gen() == gen && pc.State() == EState::Waiting);
        // Values the kind doesn't use don't count.
        pc.Library[2].From = 5;
        pc.Library[2].Days = EDays::Once;
        pc.Boxes.Sync(pc.Lookup(), pc.T);
        CHECK(pc.Boxes.Gen() == gen);
        // Nor does its sound: the run goes on.
        pc.Library[1].Sound = {Sound::EUse::On, "tada"};
        pc.Boxes.Sync(pc.Lookup(), pc.T);
        CHECK(pc.Boxes.Gen() == gen && pc.State() == EState::Waiting && pc.B().Begun && pc.B().Turns == 1 && pc.Boxes.TakeEvents().empty());
        // A changed schedule ends the run, and the box starts again.
        pc.Library[1].EveryMin = 20;
        pc.Boxes.Sync(pc.Lookup(), pc.T);
        CHECK(pc.State() == EState::Ready && !pc.B().Begun && pc.B().Place.Valid && !pc.B().Alert);
        CHECK(Text(pc.Boxes.TakeEvents()) == "C1: Its schedule was changed.|");
        // Changed while its macro is being sent: that send no longer counts for it.
        pc.Boxes.SendStarted(1, pc.T);
        pc.Library[1].EveryMin = 25;
        pc.Boxes.Sync(pc.Lookup(), pc.T);
        pc.Boxes.SendEnded(1, true, pc.T);
        CHECK(pc.State() == EState::Ready && !pc.B().Begun && pc.Boxes.TakeEvents().empty());
        // Deleted or moved out: closed. Back again: still closed.
        const Setting kept = pc.Library[1];
        pc.Library.erase(1);
        pc.Boxes.Sync(pc.Lookup(), pc.T);
        CHECK(!pc.Boxes.Find(1) && pc.Boxes.Find(2));
        CHECK(Text(pc.Boxes.TakeEvents()) == "C1: The macro isn't in Scheduled any more.|");
        pc.Library[1] = kept;
        pc.Boxes.Sync(pc.Lookup(), pc.T);
        CHECK(!pc.Boxes.Find(1));
        // No schedule any more, or one from a newer version: closed.
        pc.Library[2].Kind = EKind::Unknown;
        pc.Boxes.Sync(pc.Lookup(), pc.T);
        CHECK(pc.Boxes.Empty() && pc.Boxes.TakeEvents().size() == 1);
    }

    // A pack's update put other messages in: the box starts again, in its place, and without a word in the send log.
    void TestStartAgain()
    {
        Pc pc(5, 1, 19, 30);
        pc.Open(1, Every(10, 5));
        pc.Open(2, Every(10));
        pc.Boxes.SetPlace(1, QuickWindow::SpotFor({10.0f, 20.0f}, {800.0f, 600.0f}));
        pc.Boxes.SetLocked(1, true);
        pc.Boxes.SetHideUntilDue(1, true);
        pc.Click(1);
        pc.Click(2);
        CHECK(pc.State() == EState::Waiting && pc.B().Turns == 1);
        pc.Boxes.TakeUnsaved();
        const uint64_t gen = pc.Boxes.Gen();
        Setting other = Every(20, 5);
        pc.Boxes.Restart(1, other, pc.T);
        CHECK(pc.State() == EState::Ready && !pc.B().Begun && pc.B().Turns == 0 && pc.B().Times.EveryMin == 20);
        CHECK(pc.B().Place.Valid && pc.B().Locked && pc.B().HideUntilDue && !pc.B().Alert);
        CHECK(pc.Boxes.Gen() != gen && pc.Boxes.TakeUnsaved());
        CHECK(pc.State(2) == EState::Waiting); // the other one goes on
        pc.Library[1] = other;
        pc.Boxes.Sync(pc.Lookup(), pc.T); // it knows its new schedule already
        CHECK(pc.Boxes.TakeEvents().empty());
        // While its macro is being sent: that send doesn't count as the new run's Start.
        pc.Boxes.SendStarted(1, pc.T);
        CHECK(pc.B().Busy);
        pc.Boxes.Restart(1, other, pc.T);
        pc.Boxes.SendEnded(1, true, pc.T);
        CHECK(pc.State() == EState::Ready && !pc.B().Begun && !pc.B().Busy && pc.Boxes.TakeEvents().empty());
        // No box, or a schedule that isn't one (Sync closes such a box): nothing happens.
        const uint64_t still = pc.Boxes.Gen();
        pc.Boxes.Restart(3, other, pc.T);
        pc.Boxes.Restart(0, other, pc.T);
        pc.Boxes.Restart(2, Setting(), pc.T);
        CHECK(pc.Boxes.Gen() == still && pc.Boxes.Boxes().size() == 2 && pc.State(2) == EState::Waiting);
    }

    void TestOpenAndCancel()
    {
        Pc pc(5, 1, 12, 0);
        CHECK(pc.Open(1, Setting()) == EOpen::NotSet);
        Setting newer;
        newer.Kind = EKind::Unknown;
        CHECK(pc.Open(1, newer) == EOpen::NotSet);
        CHECK(pc.Open(1, Hours(15, 60, 60)) == EOpen::NotSet);
        CHECK(pc.Open(0, Every(5)) == EOpen::NotSet);
        for (uint64_t i = 1; i <= 40; i++) CHECK(pc.Boxes.Open(i, Every(5), pc.T, 10) == EOpen::Opened);
        CHECK(pc.Boxes.Open(41, Every(5), pc.T, 10) == EOpen::Full);
        CHECK(pc.Boxes.TakeUnsaved() && !pc.Boxes.TakeUnsaved());
        pc.Boxes.Cancel(7, EWhy::ByUser, pc.T);
        pc.Boxes.Cancel(7, EWhy::ByUser, pc.T);
        CHECK(!pc.Boxes.Find(7) && Text(pc.Boxes.TakeEvents()) == "C7: Its box was closed.|");
        pc.Boxes.CancelAll(pc.T);
        CHECK(pc.Boxes.Empty() && pc.Boxes.TakeEvents().size() == 39 && pc.Boxes.TakeUnsaved());
        // Hidden until due.
        pc.Open(1, Every(1));
        pc.Boxes.SetHideUntilDue(1, true);
        CHECK(ShowsNow(pc.B())); // Ready: there's a button to click
        pc.Click(1);
        CHECK(!ShowsNow(pc.B()));
        pc.Run(60);
        CHECK(ShowsNow(pc.B()));
        // A tick without an event saves nothing.
        pc.Boxes.TakeUnsaved();
        Pc quiet(5, 1, 12, 0);
        quiet.Open(1, Hours(15, k730pm, k10pm));
        quiet.Boxes.TakeUnsaved();
        const uint64_t gen = quiet.Boxes.Gen();
        quiet.Run(3600);
        CHECK(!quiet.Boxes.TakeUnsaved() && quiet.Boxes.Gen() == gen);
    }

    void TestRestart()
    {
        // Within a run: it goes on with its count, without a new Start; what passed is left out.
        Pc pc(5, 1, 19, 30);
        pc.Open(1, Hours(15, k730pm, k10pm, EDays::Daily, 5));
        pc.Boxes.SetLocked(1, true);
        pc.Boxes.SetHideUntilDue(1, true);
        pc.Boxes.SetPlace(1, QuickWindow::SpotFor({10.0f, 20.0f}, {800.0f, 600.0f}));
        pc.Click(1);
        pc.RunTo(5, 1, 19, 45);
        pc.Click(1);
        pc.Restart(40 * 60);
        CHECK(pc.State() == EState::Waiting && pc.B().Begun && pc.B().Turns == 2 && !pc.B().Alert);
        CHECK(static_cast<int64_t>(pc.B().Turn) == pc.At(5, 1, 20, 30) && pc.Boxes.TakeEvents().empty());
        CHECK(pc.B().Locked && pc.B().HideUntilDue && pc.B().Place.Valid && pc.B().Place.X == 10.0f);
        // After its hours: the next day's, without an entry.
        pc.Restart(3 * 3600);
        CHECK(pc.State() == EState::Before && !pc.B().Begun && pc.B().Day == DayOf(2026, 5, 2) && pc.Boxes.TakeEvents().empty());
        // Days later: today's.
        pc.Restart(5 * 86400);
        CHECK(pc.B().Day == DayOf(2026, 5, 7));
        // Ready and not started: Ready again. While it was being sent: that send is forgotten.
        Pc r(5, 1, 19, 40);
        r.Open(1, Hours(15, k730pm, k10pm));
        r.Boxes.SendStarted(1, r.T);
        r.Restart(60);
        CHECK(r.State() == EState::Ready && !r.B().Busy && !r.B().Begun && !r.B().Alert);
        r.Boxes.SendEnded(1, true, r.T);
        CHECK(r.State() == EState::Ready);
        // A day skipped to stays.
        Pc s(5, 1, 12, 0);
        s.Open(1, Hours(15, k730pm, k10pm));
        s.Boxes.Skip(1, s.T);
        s.Restart(60);
        CHECK(s.B().Day == DayOf(2026, 5, 2) && s.B().SkippedAhead);
        // A Once whose time passed: closed with one entry. One still to come: open.
        Pc o(5, 1, 19, 0);
        o.Open(1, AtTime(19 * 60 + 15, EDays::Once));
        o.Restart(60);
        CHECK(o.State() == EState::Before && o.When() == "At 7:15 pm");
        o.Restart(3600);
        CHECK(o.Boxes.Empty() && Text(o.Boxes.TakeEvents()) == "M1: Its time passed while the game was closed.|" && o.Boxes.TakeUnsaved());
        // Without hours: Ready, whatever the run was.
        Pc n(5, 1, 19, 0);
        n.Open(1, Every(15, 4));
        n.Click(1);
        n.Restart(60);
        CHECK(n.State() == EState::Ready && !n.B().Begun && n.B().Turns == 0 && n.B().Done == 0);
    }

    // A box opens where it was left, also after it closed and after a restart.
    void TestPlaces()
    {
        const auto spot = [](float x) { return QuickWindow::SpotFor({x, 20.0f}, {800.0f, 600.0f}); };
        Pc pc(5, 1, 12, 0);
        pc.Open(1, Every(5));
        CHECK(!pc.B().Place.Valid && !pc.Boxes.TakePlacesUnsaved()); // never moved: nothing to remember
        pc.Boxes.Cancel(1, EWhy::ByUser, pc.T);
        pc.Open(1, Every(5));
        CHECK(!pc.B().Place.Valid);
        // A free place the addon picked is the open box's only: next time it's picked again, so
        // the box never opens on top of one that took its place meanwhile.
        pc.Boxes.SetFirstPlace(1, spot(5.0f));
        CHECK(pc.B().Place.Valid && pc.B().Place.X == 5.0f && pc.Boxes.TakeUnsaved() && !pc.Boxes.TakePlacesUnsaved());
        pc.Boxes.Cancel(1, EWhy::ByUser, pc.T);
        pc.Open(1, Every(5));
        CHECK(!pc.B().Place.Valid);
        pc.Boxes.SetPlace(1, spot(10.0f));
        CHECK(pc.Boxes.TakePlacesUnsaved() && !pc.Boxes.TakePlacesUnsaved());
        pc.Boxes.SetPlace(1, spot(30.0f)); // the last one counts
        pc.Boxes.SetPlace(9, spot(50.0f)); // no such box
        pc.Boxes.Cancel(1, EWhy::ByUser, pc.T);
        pc.Open(1, Every(5));
        pc.Open(9, Every(5));
        CHECK(pc.B(1).Place.Valid && pc.B(1).Place.X == 30.0f && !pc.B(9).Place.Valid);
        CHECK(!pc.B(1).Locked && pc.State() == EState::Ready && !pc.B(1).Begun); // only its place

        // Closed, saved and read by another start.
        pc.Boxes.CancelAll(pc.T);
        const json saved = json::parse(pc.Boxes.PlacesToJson().dump());
        Pc next(5, 2, 12, 0);
        next.Boxes.PlacesFromJson(saved);
        CHECK(!next.Boxes.TakePlacesUnsaved() && next.Boxes.Empty()); // a place opens nothing
        next.Open(1, Every(5));
        CHECK(next.B().Place.Valid && next.B().Place.X == 30.0f && next.B().Place.ScreenW == 800.0f);

        // An open box is read back in its place, but that may be one the addon picked: not remembered.
        Pc old(5, 1, 19, 0);
        old.Library[1] = Every(5);
        old.Boxes.FromJson(json::parse(R"([{"id":"0000000000000001","x":7,"y":8,"screen_w":800,"screen_h":600}])"), old.Lookup(), old.T);
        CHECK(old.B().Place.X == 7.0f && !old.Boxes.TakePlacesUnsaved());
        old.Boxes.Cancel(1, EWhy::ByUser, old.T);
        old.Open(1, Every(5));
        CHECK(!old.B().Place.Valid);

        // A box that closed by itself while it was dragged: where it got to is remembered.
        old.Boxes.Cancel(1, EWhy::ByUser, old.T);
        old.Boxes.RememberPlace(1, spot(70.0f));
        old.Boxes.RememberPlace(1, QuickWindow::Spot{}); // no place: nothing changes
        CHECK(old.Boxes.Empty() && old.Boxes.TakePlacesUnsaved());
        old.Open(1, Every(5));
        CHECK(old.B().Place.X == 70.0f);

        // Untrusted: wrong entries are left out, one by one.
        for (const char* none : {"null", "[]", "42", "{}", R"({"1":{"x":1,"y":1,"screen_w":8,"screen_h":6}})",
                                 R"({"0000000000000000":{"x":1,"y":1,"screen_w":8,"screen_h":6}})", R"({"0000000000000001":[]})",
                                 R"({"0000000000000001":{"x":1,"y":1,"screen_w":0,"screen_h":6}})",
                                 R"({"0000000000000001":{"x":1e30,"y":1,"screen_w":8,"screen_h":6}})",
                                 R"({"0000000000000001":{"x":"1","y":1,"screen_w":8,"screen_h":6}})"})
        {
            Pc bad(5, 1, 12, 0);
            bad.Boxes.PlacesFromJson(json::parse(none));
            CHECK(bad.Boxes.PlacesToJson().empty());
        }

        // At most kMaxPlaces, read or added.
        const auto name = [](unsigned i) {
            char buf[17];
            std::snprintf(buf, sizeof(buf), "%016x", i);
            return std::string(buf);
        };
        json many = json::object();
        for (unsigned i = 1; i <= kMaxPlaces + 100; i++) many[name(i)] = {{"x", 1}, {"y", 1}, {"screen_w", 8}, {"screen_h", 6}};
        Pc full(5, 1, 12, 0);
        full.Boxes.PlacesFromJson(many);
        CHECK(full.Boxes.PlacesToJson().size() == kMaxPlaces);
        full.Open(99999, Every(5));
        full.Boxes.SetPlace(99999, spot(1.0f));
        const json after = full.Boxes.PlacesToJson();
        CHECK(after.size() == kMaxPlaces && after.contains(name(99999)));
    }

    // The saved boxes are an untrusted input: nothing crashes, opens twice or starts a run.
    void TestSavedUntrusted()
    {
        Pc pc(5, 1, 20, 0);
        pc.Library[1] = Hours(15, k730pm, k10pm, EDays::Daily, 5);
        pc.Library[2] = Every(15, 4);
        pc.Library[3] = AtTime(19 * 60, EDays::Once);
        pc.Library[4] = Setting();
        const std::string id = "\"id\":\"0000000000000001\"";
        const auto load = [&](const std::string& aText) { pc.Boxes.FromJson(json::parse(aText), pc.Lookup(), pc.T); };
        for (const char* none : {"null", "{}", "42", "\"x\"", "[]", "[null,1,\"0000000000000001\",[],{}]", R"([{"id":1}])", R"([{"id":""}])",
                                 R"([{"id":"0000000000000000"}])", R"([{"id":"000000000000000g"}])", R"([{"id":"1"}])",
                                 R"([{"id":"0000000000000009"}])", R"([{"id":"0000000000000004"}])"})
        {
            load(none);
            CHECK(pc.Boxes.Empty() && pc.Boxes.TakeEvents().empty());
        }
        // The same box twice, and everything else wrong: one box, as if just opened.
        load("[{" + id + R"(,"locked":1,"hide_until_due":"yes","x":1e30,"y":null,"screen_w":-5,"screen_h":0,"day":20811,"turns":"3"},{)" + id + "}]");
        CHECK(pc.Boxes.Boxes().size() == 1 && pc.State() == EState::Ready && !pc.B().Locked && !pc.B().HideUntilDue && !pc.B().Place.Valid);
        for (const char* day : {"\"\"", "\"2026-5-1\"", "\"2026-02-31\"", "\"2026-13-01\"", "\"2026-05-00\"", "\"1969-05-01\"", "\"9999-12-31\"",
                                "\"2026-05-01 \"", "\"-026-05-01\"", "true", "[]", "1e300"})
        {
            load("[{" + id + ",\"day\":" + day + ",\"turns\":2}]");
            CHECK(pc.State() == EState::Ready && !pc.B().Begun && pc.B().Day == DayOf(2026, 5, 1));
        }
        for (const char* turns : {"0", "-1", "2.5", "\"2\"", "null", "100001", "18446744073709551615", "-9223372036854775808"})
        {
            load("[{" + id + ",\"day\":\"2026-05-01\",\"turns\":" + turns + "}]");
            CHECK(pc.State() == EState::Ready && !pc.B().Begun);
        }
        // A run can only go on within its own day's hours.
        load("[{" + id + R"(,"day":"2026-05-01","turns":2}])");
        CHECK(pc.State() == EState::Waiting && pc.B().Turns == 2);
        load("[{" + id + R"(,"day":"2026-05-03","turns":2}])");
        CHECK(pc.State() == EState::Before && !pc.B().Begun);
        // More turns than the schedule has: that run is over.
        load("[{" + id + R"(,"day":"2026-05-01","turns":99}])");
        CHECK(pc.State() == EState::Before && !pc.B().Begun && pc.B().Day == DayOf(2026, 5, 2));
        load("[{" + id + R"(,"day":"1970-01-01","turns":2}])");
        CHECK(pc.State() == EState::Ready && !pc.B().Begun);
        // One without hours never starts from a file, and a Once is never further off than its next time.
        load(R"([{"id":"0000000000000002","day":"2026-05-01","turns":2}])");
        CHECK(pc.State(2) == EState::Ready && !pc.B(2).Begun);
        load(R"([{"id":"0000000000000003","day":"2026-08-01"}])");
        CHECK(pc.State(3) == EState::Before && pc.B(3).Day == DayOf(2026, 5, 2));
        // Far too many.
        json many = json::array();
        for (int i = 1; i <= 500; i++)
        {
            char buf[17];
            std::snprintf(buf, sizeof(buf), "%016x", i);
            pc.Library[static_cast<uint64_t>(i)] = Every(5);
            many.push_back(json{{"id", buf}});
        }
        pc.Boxes.FromJson(many, pc.Lookup(), pc.T);
        CHECK(pc.Boxes.Boxes().size() == kMaxBoxes);
        // Whatever was read, no box is being sent, and none has an alert.
        for (const Box& b : pc.Boxes.Boxes()) CHECK(!b.Busy && !b.Alert);
    }

    // Hours of time, restarts, clock jumps, zones and library changes, and not one click: nothing is
    // ever started, and no turn is ever used up by a send.
    void TestNothingWithoutClick()
    {
        const OffsetFn zones[] = {NewYork, [](int64_t) { return int64_t{5 * 3600 + 1800}; }, [](int64_t) { return int64_t{-11 * 3600}; }};
        Pc pc(10, 30, 18, 0);
        pc.Open(1, Hours(7, k730pm, 60));
        pc.Open(2, Every(3, 5));
        pc.Open(3, AtTime(19 * 60, EDays::Chosen, Schedule::D_Sat | Schedule::D_Sun));
        unsigned seed = 12345;
        const auto roll = [&seed](unsigned n) {
            seed = seed * 1103515245u + 12345u;
            return (seed >> 16) % n;
        };
        for (int i = 0; i < 3000; i++)
        {
            switch (roll(8))
            {
            case 0: pc.Zone = zones[roll(3)]; break;
            case 1: pc.T.Utc -= roll(100000); break;
            case 2: pc.T.Utc += roll(100000); break;
            case 3: pc.Restart(roll(50000)); break;
            case 4: pc.Library[1].EveryMin = 1 + static_cast<int>(roll(90)); pc.Boxes.Sync(pc.Lookup(), pc.T); break;
            case 5: pc.Boxes.Skip(1 + roll(3), pc.T); break;
            default: pc.Sleep(roll(9000)); break;
            }
            pc.Boxes.Tick(pc.T);
            for (const Box& b : pc.Boxes.Boxes())
            {
                CHECK(!b.Busy && !b.Begun && b.State != EState::Waiting && b.Turns == 0);
                CHECK(b.Id != 3 || b.State != EState::Ready); // a set time has no Start
                CHECK(!When(pc.Boxes, b, pc.T, false).empty());
            }
        }
        CHECK(pc.Boxes.Boxes().size() == 3);
    }

    void TestTexts()
    {
        CHECK(Countdown(0) == "0:00" && Countdown(-5) == "0:00" && Countdown(898) == "14:58" && Countdown(3898) == "1:04:58");
        Pc pc(5, 1, 12, 0);
        pc.Open(1, Hours(120, k730pm, k10pm, EDays::Chosen, 0, Schedule::D_Tue));
        CHECK(pc.When() == "Starts Tue 7:30 pm, every 2 h");
        pc.Boxes.Skip(1, pc.T);
        CHECK(pc.When() == "Starts Tue 7:30 pm (in 11 days), every 2 h");
        CHECK(ScheduleBoxes::When(pc.Boxes, pc.B(), pc.T, false) == "Starts Tue 19:30 (in 11 days), every 2 h");
        CHECK(std::string(ButtonWord(pc.B(), true)) == "Force Start");
    }

    // Counts the turns and runs that were offered and then sent, skipped or missed: what tucks a box
    // beside its button box away.
    void TestAnswered()
    {
        Pc pc(5, 1, 19, 0);
        pc.Open(1, Hours(15, k730pm, k10pm));
        pc.Open(2, Every(60));
        pc.Boxes.Skip(1, pc.T); // before its time: nothing was offered
        CHECK(pc.B().Answered == 0);
        pc.Boxes.Cancel(1, EWhy::ByUser, pc.T);
        pc.Open(1, Hours(15, k730pm, k10pm));
        pc.RunTo(5, 1, 19, 31);
        CHECK(pc.State() == EState::Ready && pc.B().Answered == 0);
        pc.Click(1, false); // refused
        CHECK(pc.B().Answered == 0);
        pc.Boxes.SendStarted(1, pc.T);
        CHECK(pc.B().Answered == 0); // not before it was sent
        pc.Boxes.SendEnded(1, true, pc.T);
        CHECK(pc.State() == EState::Waiting && pc.B().Answered == 1);
        pc.Boxes.Skip(1, pc.T); // the coming turn
        CHECK(pc.State() == EState::Waiting && pc.B().Answered == 1);
        pc.RunTo(5, 1, 20, 0);
        CHECK(pc.State() == EState::Due && pc.B().Answered == 1);
        pc.Click(1, false);
        CHECK(pc.B().Answered == 1);
        pc.Click(1);
        CHECK(pc.B().Answered == 2);
        pc.RunTo(5, 1, 20, 15);
        pc.Boxes.Skip(1, pc.T);
        CHECK(pc.B().Answered == 3);
        pc.RunTo(5, 1, 20, 45); // 8:30 wasn't answered
        CHECK(pc.State() == EState::Due && pc.B().Answered == 4);
        pc.Boxes.Cancel(2, EWhy::ByUser, pc.T);
        pc.Boxes.Restart(1, Hours(15, k730pm, k10pm), pc.T);
        CHECK(pc.State() == EState::Ready && pc.B().Answered == 4);
        pc.Boxes.Skip(1, pc.T); // today's run, before its Start
        CHECK(pc.State() == EState::Before && pc.B().Answered == 5);
        pc.RunTo(5, 2, 22, 0); // a whole run that was offered and never started
        CHECK(pc.State() == EState::Before && pc.B().Answered == 6);
        pc.Sleep(86400); // the whole run passed while the PC slept: nothing was offered
        CHECK(pc.State() == EState::Before && pc.B().Answered == 6);
        pc.Restart(5);
        CHECK(pc.B().Answered == 0);
    }

    // A turn or a run that waits for the player. Every 15 minutes without hours is always Ready: that isn't one.
    void TestAwaitsTurn()
    {
        Pc pc(5, 1, 19, 29);
        pc.Open(1, Hours(15, k730pm, k10pm));
        pc.Open(2, Every(1, 2));
        pc.Open(3, AtTime(k730pm));
        CHECK(pc.State() == EState::Before && !Awaits(pc.B()) && pc.State(2) == EState::Ready && !Awaits(pc.B(2)) && !Awaits(pc.B(3)));
        pc.RunTo(5, 1, 19, 30);
        CHECK(pc.State() == EState::Ready && Awaits(pc.B()) && pc.State(3) == EState::Due && Awaits(pc.B(3)));
        pc.Click(1);
        CHECK(pc.State() == EState::Waiting && !Awaits(pc.B()));
        pc.Click(2);
        pc.Run(60);
        CHECK(pc.State(2) == EState::Due && Awaits(pc.B(2)));
        pc.Click(2);
        CHECK(pc.State(2) == EState::Ready && pc.B(2).Done == 2 && !Awaits(pc.B(2)));
    }

    void TestShortCountdowns()
    {
        CHECK(ShortCountdown(-5) == "0:00" && ShortCountdown(9) == "0:09" && ShortCountdown(134) == "2:14" && ShortCountdown(3599) == "59:59");
        CHECK(ShortCountdown(3600) == "1 h" && ShortCountdown(7199) == "1 h" && ShortCountdown(86400) == "24 h");
        Pc pc(5, 1, 19, 31); // on the PC's clock, and without hours on the steady one
        pc.Open(1, Hours(15, k730pm, k10pm));
        pc.Open(2, Every(90));
        pc.Click(1);
        pc.Click(2);
        CHECK(ShortCountdown(SecondsLeft(pc.B(), pc.T)) == "13:58" && ShortCountdown(SecondsLeft(pc.B(2), pc.T)) == "1 h");
    }

    // A press counts only on buttons that were there, unchanged, for half a second.
    void TestPressGuard()
    {
        PressGuard g;
        CHECK(!g.Counts(100.0)); // never drawn
        g.Drawn(1, {10.0f, 10.0f}, {100.0f, 50.0f}, 10.0);
        CHECK(!g.Counts(9.0) && !g.Counts(10.0) && !g.Counts(10.4) && g.Counts(10.5));
        g.Drawn(1, {10.0f, 10.0f}, {100.0f, 50.0f}, 11.0);
        CHECK(g.Counts(11.0));
        g.Drawn(2, {10.0f, 10.0f}, {100.0f, 50.0f}, 12.0); // the buttons changed after the press
        CHECK(!g.Counts(11.9) && !g.Counts(12.3) && g.Counts(12.6));
        g.Drawn(2, {12.0f, 10.0f}, {100.0f, 50.0f}, 13.0); // it moved
        CHECK(!g.Counts(13.1));
        g.Drawn(2, {12.0f, 10.0f}, {100.0f, 60.0f}, 14.0); // it grew
        CHECK(!g.Counts(14.1) && g.Counts(14.5));
        g.NotDrawn();
        CHECK(!g.Counts(20.0));
        g.Drawn(2, {12.0f, 10.0f}, {100.0f, 60.0f}, 20.0); // back on the screen
        CHECK(!g.Counts(20.2) && g.Counts(20.5));
        // Creeping along a little each frame is moving too.
        for (int i = 1; i <= 10; i++) g.Drawn(2, {12.0f + 0.2f * static_cast<float>(i), 10.0f}, {100.0f, 60.0f}, 21.0 + i * 0.1);
        CHECK(!g.Counts(22.0));
    }
}

void RunScheduleBoxesTests()
{
    TestDates();
    TestMoments();
    TestWindows();
    TestHoursRun();
    TestStartNearMark();
    TestSends();
    TestNoHours();
    TestSetTime();
    TestMidnight();
    TestSkip();
    TestClockChanges();
    TestTimeZone();
    TestClockSetBack();
    TestLibraryChanges();
    TestStartAgain();
    TestOpenAndCancel();
    TestRestart();
    TestPlaces();
    TestSavedUntrusted();
    TestNothingWithoutClick();
    TestTexts();
    TestAnswered();
    TestAwaitsTurn();
    TestShortCountdowns();
    TestPressGuard();
}
