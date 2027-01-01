// SPDX-License-Identifier: LGPL-3.0-only
// Standalone tests for the boxes of schedule chains (src/ScheduleBoxes.*, docs/design.md, "Schedule chains"): one box
// follows an event made of stages. The turns through the stages, a late Start, Go to stage, edits while it runs,
// sleep, restarts, the clock, and the saved boxes (untrusted). Above all: nothing here moves on by a send that the
// player didn't click and the sender didn't report.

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
using ScheduleChain::EStart;
using ScheduleChain::Plan;

namespace
{
    constexpr uint64_t kChain = 100;

    int64_t NewYork(int64_t aUtc) // as in ScheduleBoxesTests: UTC-4 from 8 March to 1 November 2026, else UTC-5
    {
        const int64_t start = DayOf(2026, 3, 8) * 86400 + 7 * 3600, end = DayOf(2026, 11, 1) * 86400 + 6 * 3600;
        return aUtc >= start && aUtc < end ? -4 * 3600 : -5 * 3600;
    }

    ScheduleChain::Step S(uint64_t aId, int aEvery, int aTimes) { return {aId, {true, aEvery, aTimes, nullptr}}; }

    // The owner's evening: Form Up, 1st Hour, 2nd Hour, from 7:45 pm on Tuesdays and Thursdays.
    Plan Evening(EDays aDays = EDays::Chosen)
    {
        Plan p;
        p.Begin.Kind    = EStart::At;
        p.Begin.At      = 19 * 60 + 45;
        p.Begin.Days    = aDays;
        p.Begin.DayMask = Schedule::D_Tue | Schedule::D_Thu;
        p.Stages        = {S(1, 3, 6), S(2, 10, 6), S(3, 15, 2)};
        return p;
    }
    Plan NoStart()
    {
        Plan p  = Evening();
        p.Begin = {};
        return p;
    }

    // Tuesday 5 May 2026 is the evening of every test; Thursday is the 7th.
    constexpr int kTue = 5, kThu = 7;

    struct Pc
    {
        OffsetFn Zone = NewYork;
        Now      T;
        List     Boxes{[this](int64_t u) { return Zone(u); }};
        std::map<uint64_t, Plan>              Library;
        std::map<uint64_t, Schedule::Setting> Singles;

        Pc(int aDay, int aHour, int aMinute, int aSecond = 0)
        {
            T.Utc    = At(aDay, aHour, aMinute) + aSecond;
            T.Steady = 1000.0;
        }
        int64_t At(int aDay, int aHour, int aMinute) const { return MomentOf(DayOf(2026, 5, aDay), aHour * 60 + aMinute, Zone); }
        void Run(int64_t aSeconds)
        {
            for (int64_t i = 0; i < aSeconds; i++)
            {
                T.Utc++;
                T.Steady += 1.0;
                Boxes.Tick(T);
            }
        }
        void RunTo(int aDay, int aHour, int aMinute, int aSecond = 0) { Run(At(aDay, aHour, aMinute) + aSecond - T.Utc); }
        void Sleep(int64_t aSeconds)
        {
            T.Utc += aSeconds;
            T.Steady += static_cast<double>(aSeconds);
            Boxes.Tick(T);
        }
        void SleepTo(int aDay, int aHour, int aMinute) { Sleep(At(aDay, aHour, aMinute) - T.Utc); }
        EOpen Open(const Plan& p, uint64_t aId = kChain)
        {
            Library[aId] = p;
            return Boxes.OpenSeries(aId, p, T, 0);
        }
        void Click(bool aSent = true, int aTakes = 1)
        {
            Boxes.SendStarted(kChain, T);
            Run(aTakes);
            Boxes.SendEnded(kChain, aSent, T);
        }
        bool GoTo(uint64_t aStage) { return Boxes.GoToStage(kChain, aStage, T); }
        PlanFn Plans() const
        {
            return [this](uint64_t id) -> const Plan* {
                const auto it = Library.find(id);
                return it == Library.end() ? nullptr : &it->second;
            };
        }
        List::LookupFn Lookup() const
        {
            return [this](uint64_t id) -> const Schedule::Setting* {
                const auto it = Singles.find(id);
                return it == Singles.end() ? nullptr : &it->second;
            };
        }
        void Edit(const Plan& p)
        {
            Library[kChain] = p;
            Boxes.SyncSeries(Plans(), T);
        }
        const Box& B() const
        {
            static const Box none;
            const Box* b = Boxes.Find(kChain);
            CHECK(b != nullptr);
            return b ? *b : none;
        }
        EState      State() const { return B().State; }
        uint64_t    Stage() const { return StageNow(B(), T); }
        std::string When() const { return ScheduleBoxes::When(Boxes, B(), T, true); }
        // "2 3/6 due 8:30 pm": the stage, its turn, the line that says when.
        std::string Look() const
        {
            const int turn = TurnShown(B());
            return std::to_string(Stage()) + (turn > 0 ? " " + std::to_string(turn) + "/" + std::to_string(TurnsOf(B())) : "") + " " + When();
        }
        json Saved() const { return json::parse(Boxes.SeriesToJson().dump()); }
        void Load(const json& aJson) { Boxes.SeriesFromJson(aJson, Plans(), T); }
        // The addon closes and starts again aSeconds later.
        void Restart(int64_t aSeconds)
        {
            const json saved = Saved();
            T.Utc += aSeconds;
            T.Steady = 5.0;
            Boxes = List{[this](int64_t u) { return Zone(u); }};
            Load(saved);
        }
        std::string Events()
        {
            std::string out;
            for (const Event& e : Boxes.TakeEvents())
            {
                CHECK(e.Id == kChain);
                out += e.Kind == EEvent::Skipped ? "S" : e.Kind == EEvent::Missed ? "M" : "C";
                out += std::to_string(e.Stage);
                if (e.Count > 1) out += "x" + std::to_string(e.Count);
                out += ": " + Detail(e, true) + "|";
            }
            return out;
        }
    };

    const char* const kNextIsThu = "1 Starts Thu 7:45 pm";

    void TestEvening()
    {
        Pc pc(kTue, 19, 40);
        CHECK(pc.Open(Evening()) == EOpen::Opened && pc.Open(Evening()) == EOpen::Already);
        CHECK(pc.State() == EState::Before && pc.Look() == "1 Starts 7:45 pm" && !CanSend(pc.B()) && CanSkip(pc.B()));
        CHECK(std::string(ButtonWord(pc.B(), false)) == "Start");
        pc.Boxes.SendStarted(kChain, pc.T); // before its time a click does nothing
        CHECK(!pc.B().Busy);
        pc.RunTo(kTue, 19, 45);
        CHECK(pc.State() == EState::Ready && pc.B().Alert && pc.Look() == "1 Until 9:30 pm" && pc.B().Turns == 0);
        CHECK(std::string(ButtonWord(pc.B(), false)) == "Start");
        pc.Run(4);
        int sends = 0;
        const char* const due[] = {"1 2/6 due 7:48 pm", "1 3/6 due 7:51 pm", "1 4/6 due 7:54 pm", "1 5/6 due 7:57 pm", "1 6/6 due 8:00 pm",
                                   "2 1/6 due 8:10 pm", "2 2/6 due 8:20 pm", "2 3/6 due 8:30 pm", "2 4/6 due 8:40 pm", "2 5/6 due 8:50 pm",
                                   "2 6/6 due 9:00 pm", "3 1/2 due 9:15 pm", "3 2/2 due 9:30 pm"};
        pc.Click();
        sends++;
        CHECK(pc.State() == EState::Waiting && pc.B().Begun && pc.Look() == "1 2/6 next in 2:55");
        for (const char* look : due)
        {
            CHECK(pc.State() == EState::Waiting && !CanSend(pc.B()));
            while (pc.State() == EState::Waiting && sends < 14) pc.Run(1);
            CHECK(pc.State() == EState::Due && pc.B().Alert && pc.Look() == look && std::string(ButtonWord(pc.B(), false)) == "Send");
            if (sends == 5) // right after the 8:00 post the box shows the coming stage
            {
                pc.Click(true, 2);
                CHECK(pc.Look() == "2 1/6 next in 9:58");
            }
            else pc.Click();
            sends++;
        }
        CHECK(sends == 14 && pc.State() == EState::Before && !pc.B().Begun && pc.Look() == kNextIsThu && pc.Events().empty());
        // Thursday needs its own Start.
        pc.SleepTo(kThu, 19, 45);
        CHECK(pc.State() == EState::Ready && pc.B().Turns == 0 && pc.B().Day == DayOf(2026, 5, kThu));
    }

    void TestNoStart()
    {
        Pc pc(kTue, 19, 50);
        CHECK(pc.Open(NoStart()) == EOpen::Opened && pc.State() == EState::Ready && pc.Look() == "1 every 3 min, 6 times");
        CHECK(!HasSkip(pc.B()));
        pc.RunTo(kTue, 19, 52, 30);
        pc.Click();
        int sends = 1;
        std::string walk;
        while (pc.State() != EState::Ready && sends < 50)
        {
            pc.Run(1);
            if (pc.State() != EState::Due) continue;
            walk += pc.Look() + "|";
            pc.Click();
            sends++;
        }
        CHECK(walk.rfind("1 2/6 due 7:55 pm|1 3/6 due 7:58 pm|", 0) == 0 && walk.find("2 1/6 due 8:17 pm|") != std::string::npos);
        CHECK(sends == 14 && pc.Look() == "1 Done: 14 of 14" && !pc.B().Begun && pc.Events().empty());
        // The next run starts again with the first stage, from its own click.
        pc.Click();
        CHECK(pc.Look() == "1 2/6 next in 2:59");
        // The PC's clock doesn't move its turns.
        pc.T.Utc += 7200;
        pc.Run(1);
        CHECK(pc.Look() == "1 2/6 next in 2:58");
    }

    // A late Start joins the event where it is: what it sends, then the coming turn.
    std::string Late(const Plan& p, int aHour, int aMinute, int aSecond = 0)
    {
        Pc pc(kTue, aHour, aMinute, aSecond);
        pc.Open(p);
        CHECK(pc.State() == EState::Ready);
        const uint64_t sends = pc.Stage();
        pc.Boxes.SendStarted(kChain, pc.T);
        CHECK(StageNow(pc.B(), pc.T) == sends);
        pc.Run(200); // held until chat was closed: the click counts, not when it went out
        CHECK(StageNow(pc.B(), pc.T) == sends && pc.State() == EState::Ready);
        pc.Boxes.SendEnded(kChain, true, pc.T);
        pc.Boxes.TakeEvents();
        std::string out = std::to_string(sends) + " > ";
        if (!pc.B().Begun) return out + pc.When();
        // The coming turn as it was at the click.
        Pc quick(kTue, aHour, aMinute, aSecond);
        quick.Open(p);
        quick.Click();
        int64_t day = 0;
        int     minute = 0;
        quick.Boxes.LocalTurn(quick.B(), quick.T, day, minute);
        return out + std::to_string(quick.B().At.Stage) + "/" + std::to_string(quick.B().At.Number) + " " + Schedule::TimeToText(minute);
    }

    void TestLateStart()
    {
        const Plan p = Evening();
        CHECK(Late(p, 19, 45, 5) == "1 > 1/2 19:48" && Late(p, 19, 46) == "1 > 1/2 19:48" && Late(p, 19, 47) == "1 > 1/3 19:51");
        CHECK(Late(p, 19, 59) == "1 > 2/1 20:10" && Late(p, 20, 2) == "1 > 2/1 20:10" && Late(p, 20, 4, 59) == "1 > 2/1 20:10");
        CHECK(Late(p, 20, 5) == "2 > 2/2 20:20");
        CHECK(Late(p, 21, 29) == "3 > Starts Thu 7:45 pm");
        // Within the last message's 30 minutes: that message, and the event is done. It isn't moved to tomorrow.
        CHECK(Late(p, 21, 45) == "3 > Starts Thu 7:45 pm" && Late(p, 21, 59, 59) == "3 > Starts Thu 7:45 pm");
        CHECK(Late(Evening(EDays::Daily), 21, 45) == "3 > Starts tomorrow 7:45 pm");
        // A stage with one turn is sent by a click seconds late; a whole event may be one message.
        Plan one = p;
        one.Stages = {S(1, 5, 1), S(2, 10, 3)};
        CHECK(Late(one, 19, 45, 5) == "1 > 2/1 19:55");
        one.Stages = {S(7, 60, 1)};
        CHECK(Late(one, 19, 50) == "7 > Starts Thu 7:45 pm");

        Pc over(kTue, 22, 0);
        over.Open(p);
        CHECK(over.State() == EState::Before && over.Look() == kNextIsThu);
        // Once: tonight's is over, so it's tomorrow's; one that was sent closes the box.
        Pc once(kTue, 22, 1);
        once.Open(Evening(EDays::Once));
        CHECK(once.Look() == "1 Starts tomorrow 7:45 pm" && !HasSkip(once.B()));
        Pc last(kTue, 21, 45);
        last.Open(Evening(EDays::Once));
        last.Click();
        CHECK(last.Boxes.Empty() && last.Events().empty());
        // One message, started in the very second it begins, or with the clock set back a little: that day is done.
        one.Stages = {S(7, 60, 1)};
        for (const int early : {0, 3})
            for (const EDays days : {EDays::Chosen, EDays::Once})
            {
                one.Begin.Days = days;
                Pc first(kTue, 19, 44, 59);
                first.Open(one);
                first.Run(1);
                CHECK(first.State() == EState::Ready);
                first.T.Utc -= early;
                first.Boxes.Tick(first.T);
                first.Click();
                first.Run(10);
                CHECK(days == EDays::Once ? first.Boxes.Empty() : first.Look() == "7 Starts Thu 7:45 pm");
            }
        // A Start that wasn't sent changes nothing.
        Pc failed(kTue, 19, 45);
        failed.Open(p);
        failed.Click(false);
        CHECK(failed.State() == EState::Ready && !failed.B().Begun && CanSend(failed.B()));
        failed.Boxes.SendEnded(kChain, true, failed.T); // a send that wasn't this box's
        CHECK(failed.State() == EState::Ready && !failed.B().Begun);
    }

    void TestUnanswered()
    {
        Pc pc(kTue, 19, 59);
        pc.Open(Evening());
        pc.RunTo(kTue, 22, 0);
        CHECK(pc.State() == EState::Before && pc.Look() == kNextIsThu); // never started: one entry
        CHECK(pc.Events() == "M0: Not started between 7:45 pm and 9:30 pm.|");

        Pc run(kTue, 19, 57);
        run.Open(Evening());
        run.Click();
        run.RunTo(kTue, 20, 9, 59);
        CHECK(run.Look() == "1 6/6 due 8:00 pm" && run.Events().empty());
        run.Run(1); // the next stage's turn replaces it
        CHECK(run.Look() == "2 1/6 due 8:10 pm" && run.Events() == "M1: Due 8:00 pm, not answered.|");
        // Skip while waiting drops the coming turn, never the stage.
        Pc skip(kTue, 19, 54);
        skip.Open(Evening());
        skip.Click();
        CHECK(skip.Look() == "1 5/6 next in 2:59");
        skip.Boxes.Skip(kChain, skip.T);
        CHECK(skip.Look() == "1 6/6 next in 5:59");
        skip.Boxes.Skip(kChain, skip.T);
        CHECK(skip.Look() == "2 1/6 next in 15:59" && skip.Events() == "S1: The turn at 7:57 pm.|S1: The turn at 8:00 pm.|");
        // The very last one waits 30 minutes.
        Pc last(kTue, 21, 15);
        last.Open(Evening());
        last.Click();
        last.RunTo(kTue, 21, 59, 59);
        CHECK(last.Look() == "3 2/2 due 9:30 pm");
        last.Run(1);
        CHECK(last.Look() == kNextIsThu && last.Events() == "M3: Due 9:30 pm, not answered.|");
        // Before Start, Skip drops that day's event.
        Pc day(kTue, 19, 0);
        day.Open(Evening());
        day.Boxes.Skip(kChain, day.T);
        CHECK(day.Look() == kNextIsThu && day.Events() == "S0: The run starting 7:45 pm.|");
        day.RunTo(kTue, 21, 0);
        CHECK(day.Look() == kNextIsThu);
        // An event as long as is allowed, every day, all missed: the next day's isn't lost.
        Plan longest = Evening(EDays::Daily);
        longest.Stages = {S(1, 1, 1), S(2, 1410, 1)};
        Pc full(kTue, 19, 45);
        full.Open(longest);
        full.Click();
        full.SleepTo(kTue + 1, 19, 14);
        CHECK(full.State() == EState::Waiting);
        full.SleepTo(kTue + 1, 19, 45);
        CHECK(full.State() == EState::Ready && full.B().Day == DayOf(2026, 5, kTue + 1) && !full.B().Begun);
    }

    void TestGoToStage()
    {
        // From before the start: the run begins, the first click is Send, and nothing was sent.
        Pc pc(kTue, 19, 40);
        pc.Open(Evening());
        CHECK(!pc.GoTo(9) && !pc.Boxes.GoToStage(5, 1, pc.T) && pc.State() == EState::Before);
        CHECK(pc.GoTo(2));
        CHECK(pc.State() == EState::Due && pc.B().Begun && !pc.B().Busy && !pc.B().Alert && pc.B().Turns == 0 && pc.Look() == "2 1/6 due 7:40 pm");
        CHECK(std::string(ButtonWord(pc.B(), false)) == "Send" && pc.Events().empty());
        pc.RunTo(kTue, 19, 50); // no click, no send: it's missed as any turn
        CHECK(pc.Look() == "2 2/6 due 7:50 pm" && pc.Events() == "M2: Due 7:40 pm, not answered.|");
        // Back, from a due turn: that one was skipped.
        CHECK(pc.GoTo(1) && pc.Look() == "1 1/6 due 7:50 pm" && pc.Events() == "S2: The turn at 7:50 pm.|");
        // To the same stage: it starts again.
        pc.Click();
        CHECK(pc.Look() == "1 2/6 next in 2:59");
        pc.Run(60);
        CHECK(pc.GoTo(1) && pc.Look() == "1 1/6 due 7:51 pm" && pc.Events().empty()); // it was waiting: nothing to log

        // The event runs late: at 8:01 back to Form Up.
        Pc late(kTue, 19, 59);
        late.Open(Evening());
        late.Click();
        late.RunTo(kTue, 20, 1);
        CHECK(late.GoTo(1) && late.State() == EState::Due);
        std::string walk;
        for (int i = 0; i < 7; i++)
        {
            while (late.State() != EState::Due) late.Run(1);
            walk += late.Look() + "|";
            late.Click();
        }
        CHECK(walk == "1 1/6 due 8:01 pm|1 2/6 due 8:04 pm|1 3/6 due 8:07 pm|1 4/6 due 8:10 pm|1 5/6 due 8:13 pm|1 6/6 due 8:16 pm|2 1/6 due 8:26 pm|");

        // From Ready, and without a start time, also after "Done".
        Pc ready(kTue, 20, 0);
        ready.Open(NoStart());
        CHECK(ready.GoTo(3) && ready.Look() == "3 1/2 due 8:00 pm" && ready.B().Begun);
        ready.Click();
        ready.Run(15 * 60);
        ready.Click();
        CHECK(ready.State() == EState::Ready && ready.Look() == "1 Done: 2 of 2");
        CHECK(ready.GoTo(1) && ready.Look() == "1 1/6 due 8:15 pm");
        ready.Click();
        CHECK(ready.Look() == "1 2/6 next in 2:59");

        // While its message is sent or held: greyed, and it does nothing.
        Pc busy(kTue, 19, 45);
        busy.Open(Evening());
        busy.Boxes.SendStarted(kChain, busy.T);
        CHECK(!busy.GoTo(2) && busy.State() == EState::Ready && busy.B().Busy);
        busy.Boxes.SendEnded(kChain, true, busy.T);
        CHECK(busy.Look() == "1 2/6 next in 3:00");
        // A click before Go to stage that ended after it can't happen; one that was reported twice counts once.
        CHECK(busy.GoTo(2));
        busy.Boxes.SendEnded(kChain, true, busy.T);
        CHECK(busy.State() == EState::Due && busy.B().At.Number == 1);
    }

    // When a run is over: which start is the next.
    void TestRunOver()
    {
        const auto finish = [](Pc& pc) {
            for (int i = 0; i < 100 && !pc.Boxes.Empty() && pc.B().Begun; i++)
            {
                if (pc.State() == EState::Due) pc.Click();
                else pc.Boxes.Skip(kChain, pc.T);
            }
            pc.Boxes.TakeEvents();
        };
        // Begun early, done after the start: it replaced this evening's.
        Pc early(kTue, 19, 30);
        early.Open(Evening());
        early.GoTo(1);
        early.Click();
        early.RunTo(kTue, 20, 30);
        CHECK(early.Events().find("M0") == std::string::npos && early.B().Begun);
        finish(early);
        CHECK(early.Look() == kNextIsThu);
        early.T.Utc -= 600; // the clock set back: this evening's was replaced all the same
        early.Run(1);
        CHECK(early.Look() == kNextIsThu);
        // A try-out in the morning doesn't, for a once event too.
        for (const EDays days : {EDays::Chosen, EDays::Once, EDays::Daily})
        {
            Pc morning(kTue, 11, 40);
            morning.Open(Evening(days));
            morning.GoTo(3);
            morning.Run(300);
            finish(morning);
            CHECK(!morning.Boxes.Empty() && morning.Look() == "1 Starts 7:45 pm" && !morning.B().Begun);
            morning.RunTo(kTue, 19, 45);
            CHECK(morning.State() == EState::Ready);
        }
        // A once event begun early whose time passed meanwhile: done.
        Pc once(kTue, 19, 30);
        once.Open(Evening(EDays::Once));
        once.GoTo(3);
        once.RunTo(kTue, 19, 46);
        finish(once);
        CHECK(once.Boxes.Empty());
        // An event the player skipped stays skipped after a try-out.
        Pc skipped(kTue, 11, 40);
        skipped.Open(Evening());
        skipped.Boxes.Skip(kChain, skipped.T);
        skipped.GoTo(3);
        finish(skipped);
        CHECK(skipped.Look() == kNextIsThu);
        skipped.RunTo(kTue, 20, 0);
        CHECK(skipped.Look() == kNextIsThu);
    }

    void TestEdits()
    {
        // The Pc holds a lambda on itself, so each case makes its own.
        const auto check = [&](const Plan& aNew, const std::string& aLook, const std::string& aEvents, int aLine) {
            Pc pc(kTue, 20, 20);
            pc.Open(Evening());
            pc.Click(); // in place of 8:20: stage 2, turn 2
            CHECK(pc.Look() == "2 3/6 next in 9:59");
            pc.Edit(aNew);
            const std::string look = pc.Boxes.Empty() ? "closed" : pc.Look(), events = pc.Events();
            CHECK(look == aLook && events == aEvents);
            if (look != aLook || events != aEvents) std::printf("  line %d: \"%s\" \"%s\"\n", aLine, look.c_str(), events.c_str());
        };
        const std::string stays = "2 3/6 next in 9:59", cancelled = "C0: Its schedule was changed.|";
        Plan p = Evening();
        check(p, stays, "", __LINE__);
        p.Stages[2] = S(3, 5, 9); // a later one's timer and count
        check(p, stays, "", __LINE__);
        p.Stages.push_back(S(4, 5, 1)); // added
        check(p, stays, "", __LINE__);
        p.Stages.erase(p.Stages.begin() + 2); // deleted
        check(p, stays, "", __LINE__);
        p = Evening();
        p.Stages[0] = S(1, 7, 2); // an earlier one's
        check(p, stays, "", __LINE__);
        p.Stages.erase(p.Stages.begin());
        check(p, stays, "", __LINE__);
        p = Evening();
        std::swap(p.Stages[1], p.Stages[2]); // the current one is moved: it goes on
        check(p, stays, "", __LINE__);
        // The current one's, or when the event begins: the run ends, and the box is as just opened.
        const std::string anew = "2 Until 9:30 pm";
        p = Evening();
        p.Stages[1] = S(2, 10, 7);
        check(p, "2 Until 9:40 pm", cancelled, __LINE__);
        p.Stages[1] = S(2, 11, 6);
        check(p, "2 Until 9:36 pm", cancelled, __LINE__);
        p = Evening();
        p.Stages.erase(p.Stages.begin() + 1);
        check(p, "3 Until 8:30 pm", cancelled, __LINE__);
        p = Evening();
        p.Begin.At = 19 * 60 + 46;
        check(p, "2 Until 9:31 pm", cancelled, __LINE__);
        p = Evening(EDays::Daily);
        check(p, anew, cancelled, __LINE__);
        p = NoStart();
        check(p, "1 every 3 min, 6 times", cancelled, __LINE__);
        // It can't be run any more: the box closes.
        p = Evening();
        p.Stages.clear();
        check(p, "closed", cancelled, __LINE__);
        p = Evening();
        p.Stages[1].Time.Set = false;
        check(p, "closed", cancelled, __LINE__);
        p = Evening();
        p.Begin.Kind = EStart::NotSet;
        check(p, "closed", cancelled, __LINE__);
        // Too long for a start time: this run goes on, and then the box closes.
        p = Evening();
        p.Stages[2] = S(3, 15, 99);
        check(p, stays, "", __LINE__);
        {
            Pc pc(kTue, 20, 50);
            pc.Open(Evening());
            pc.Click();
            pc.Edit(p);
            CHECK(pc.Look() == "2 6/6 next in 9:59");
            for (int i = 0; i < 100 && !pc.Boxes.Empty(); i++) pc.Boxes.Skip(kChain, pc.T);
            CHECK(pc.Boxes.Empty());
            const std::string events = pc.Events();
            CHECK(events.size() > cancelled.size() && events.substr(events.size() - cancelled.size()) == cancelled);
        }
        {
            Pc pc(kTue, 20, 20); // deleted, or moved out of Schedule Chains
            pc.Open(Evening());
            pc.Library.clear();
            pc.Boxes.SyncSeries(pc.Plans(), pc.T);
            CHECK(pc.Boxes.Empty() && pc.Events() == "C0: The schedule chain is gone.|");
        }

        // Not begun yet: it follows without an entry, and keeps its day.
        Pc before(kTue, 19, 30);
        before.Open(Evening());
        before.GoTo(3);
        before.RunTo(kTue, 19, 50);
        while (before.B().Begun) before.Boxes.Skip(kChain, before.T);
        before.Events();
        CHECK(before.Look() == kNextIsThu);
        p = Evening();
        p.Stages.push_back(S(4, 5, 2));
        before.Edit(p);
        CHECK(before.Look() == kNextIsThu && before.Events().empty()); // not back to this evening's
        Pc ready(kTue, 21, 45);
        ready.Open(Evening());
        CHECK(ready.State() == EState::Ready);
        p = Evening();
        p.Stages.pop_back(); // it ended at 9:00 now
        ready.Edit(p);
        CHECK(ready.Look() == kNextIsThu && ready.Events().empty());

        // A stage added while the last turn waits: its first turn comes at its time...
        for (const int minute : {35, 50})
        {
            Pc pc(kTue, 21, 15);
            pc.Open(Evening());
            pc.Click();
            pc.RunTo(kTue, 21, minute);
            CHECK(pc.Look() == "3 2/2 due 9:30 pm");
            p = Evening();
            p.Stages.push_back(S(4, 10, 1));
            pc.Edit(p);
            if (minute == 35) // ... the due one is still answered first
            {
                CHECK(pc.Look() == "3 2/2 due 9:30 pm" && pc.Events().empty());
                pc.Click();
                CHECK(pc.Look() == "4 1/1 next in 4:59");
            }
            else // ... or at once if that has passed
                CHECK(pc.Look() == "4 1/1 due 9:40 pm" && pc.Events() == "M3: Due 9:30 pm, not answered.|");
        }
    }

    // A send under way while the chain is edited, or its box closed.
    void TestEditsWhileSending()
    {
        for (const bool start : {true, false})
        {
            Pc pc(kTue, 19, 45);
            pc.Open(Evening());
            if (!start)
            {
                pc.Click();
                pc.RunTo(kTue, 19, 48);
            }
            // A later stage: the send counts, with the turns as they are now.
            pc.Boxes.SendStarted(kChain, pc.T);
            Plan p = Evening();
            p.Stages[2] = S(3, 20, 1);
            pc.Edit(p);
            CHECK(pc.B().Busy && pc.Stage() == 1);
            pc.Boxes.SendEnded(kChain, true, pc.T);
            CHECK(pc.State() == EState::Waiting && pc.B().At.Number == (start ? 2 : 3));
            // The one being sent: as just opened, and the send counts for nothing in the new run.
            pc.RunTo(kTue, 19, 51);
            pc.Boxes.SendStarted(kChain, pc.T);
            CHECK(pc.B().Busy);
            p.Stages[0] = S(1, 3, 7);
            pc.Edit(p);
            CHECK(!pc.B().Busy && pc.State() == EState::Ready && !pc.B().Begun);
            pc.Boxes.SendEnded(kChain, true, pc.T);
            CHECK(pc.State() == EState::Ready && !pc.B().Begun && pc.B().Turns == 0);
        }
        Pc start(kTue, 19, 45); // its Start is being sent, and that stage is deleted
        start.Open(Evening());
        start.Boxes.SendStarted(kChain, start.T);
        Plan p = Evening();
        p.Stages.erase(p.Stages.begin());
        start.Edit(p);
        CHECK(!start.B().Busy && start.Stage() == 2 && start.Events().empty());
        start.Boxes.SendEnded(kChain, true, start.T);
        CHECK(start.State() == EState::Ready && !start.B().Begun);
        // Closed and opened again while it was sent.
        Pc again(kTue, 19, 45);
        again.Open(Evening());
        again.Boxes.SendStarted(kChain, again.T);
        again.Boxes.Cancel(kChain, EWhy::ByUser, again.T);
        again.Open(Evening());
        again.Boxes.SendEnded(kChain, true, again.T);
        CHECK(again.State() == EState::Ready && !again.B().Begun);
        CHECK(again.Events() == "C0: Its box was closed.|");
    }

    void TestAsleep()
    {
        Pc pc(kTue, 19, 48);
        pc.Open(Evening());
        pc.Click();
        pc.RunTo(kTue, 19, 50);
        pc.SleepTo(kTue, 20, 45);
        CHECK(pc.Look() == "2 4/6 due 8:40 pm");
        CHECK(pc.Events() == "M1x4: Due 8:00 pm, not answered.|M2x3: Due 8:30 pm, not answered.|");
        // Through the whole event, and the next one.
        pc.SleepTo(kTue + 6, 12, 0);
        CHECK(pc.Look() == "1 Starts tomorrow 7:45 pm" && pc.B().Day == DayOf(2026, 5, 12));
        CHECK(pc.Events() == "M2x3: Due Tue 9:00 pm, not answered.|M3x2: Due Tue 9:30 pm, not answered.|");
    }

    void TestRestart()
    {
        struct { int Hour, Minute; const char* Look; } const cases[] = {
            {19, 50, "1 3/6 next in 1:00"}, {19, 48, "1 3/6 next in 3:00"}, {20, 1, "2 1/6 next in 9:00"}, {20, 25, "2 3/6 next in 5:00"},
            {21, 1, "3 1/2 next in 14:00"}, {21, 16, "3 2/2 next in 14:00"}, {21, 31, "1 Starts Thu 7:45 pm"}};
        for (const auto& c : cases)
        {
            // Started at 7:45, and the game closed at 7:46.
            Pc pc(kTue, 19, 45);
            pc.Open(Evening());
            pc.Click();
            pc.RunTo(kTue, 19, 46);
            pc.Boxes.SetLocked(kChain, true);
            pc.Restart(pc.At(kTue, c.Hour, c.Minute) - pc.T.Utc);
            CHECK(pc.Look() == c.Look && pc.Events().empty() && pc.B().Locked && !pc.B().Alert && !pc.B().Busy);
        }
        // After Go to stage, also before the event's own day.
        Pc go(kTue + 1, 14, 0);
        go.Open(Evening());
        go.GoTo(2);
        go.Click();
        go.Restart(12 * 60);
        CHECK(go.Look() == "2 3/6 next in 7:59" && go.B().Begun && go.B().Day == DayOf(2026, 5, kThu));
        // A due turn is left out when the game starts again after it.
        go.RunTo(kTue + 1, 14, 21);
        CHECK(go.State() == EState::Due);
        go.Restart(5);
        CHECK(go.Look() == "2 4/6 next in 8:55" && go.Events().empty());
        // An event that wasn't begun.
        Pc before(kTue, 19, 0);
        before.Open(Evening());
        before.Restart(3600);
        CHECK(before.State() == EState::Ready && !before.B().Alert && before.Events().empty());
        before.Restart(3 * 3600);
        CHECK(before.Look() == kNextIsThu && before.Events().empty());
        // One that replaced this evening's stays with Thursday's, and so does a skipped one.
        Pc done(kTue, 19, 40);
        done.Open(Evening());
        done.GoTo(3);
        done.RunTo(kTue, 19, 50);
        done.Boxes.Skip(kChain, done.T);
        done.Boxes.Skip(kChain, done.T);
        done.Events();
        CHECK(done.Look() == kNextIsThu);
        done.Restart(60);
        CHECK(done.Look() == kNextIsThu);
        done.Run(5);
        CHECK(done.Look() == kNextIsThu);
        // Once: its time passed while the game was closed.
        for (const bool begun : {false, true})
        {
            Pc once(kTue, 19, 45);
            once.Open(Evening(EDays::Once));
            if (begun) once.Click();
            once.Restart(5 * 3600);
            CHECK(once.Boxes.Empty() && once.Events() == "M0: Its time passed while the game was closed.|");
        }
        // Without a start time a run isn't kept.
        Pc none(kTue, 20, 0);
        none.Open(NoStart());
        none.Click();
        CHECK(!none.Saved().at(0).contains("turn"));
        none.Restart(10);
        CHECK(none.State() == EState::Ready && !none.B().Begun && none.Look() == "1 every 3 min, 6 times");
    }

    void TestClock()
    {
        // Forward, Sunday 8 March 2026 at 2:00: the turns stay ten minutes apart.
        Plan p     = Evening(EDays::Daily);
        p.Begin.At = 60 + 45;
        p.Stages   = {S(1, 10, 3)};
        Pc pc(kTue, 12, 0);
        pc.T.Utc = MomentOf(DayOf(2026, 3, 8), 105, NewYork);
        pc.Open(p);
        pc.Click();
        pc.Run(600);
        CHECK(pc.Look() == "1 2/3 due 1:55 am");
        pc.Click();
        pc.Run(600);
        CHECK(pc.Look() == "1 3/3 due 3:05 am");
        // Back, 1 November: 1:55, then 1:05 ten minutes later.
        Pc nov(kTue, 12, 0);
        nov.T.Utc = MomentOf(DayOf(2026, 11, 1), 105, NewYork);
        nov.Open(p);
        nov.Click();
        nov.Run(600);
        CHECK(nov.Look() == "1 2/3 due 1:55 am");
        nov.Click();
        nov.Run(599);
        CHECK(nov.Look() == "1 3/3 due 1:05 am");

        // The clock set back 10 minutes: a turn that isn't due yet comes again, the answered ones don't.
        Pc back(kTue, 19, 45);
        back.Open(Evening());
        back.Click();
        back.RunTo(kTue, 19, 48);
        back.T.Utc -= 600;
        back.Run(1);
        CHECK(back.Look() == "1 2/6 next in 9:59" && back.B().Begun && back.Events().empty());
        Pc ready(kTue, 19, 46);
        ready.Open(Evening());
        ready.T.Utc -= 600;
        ready.Run(1);
        CHECK(ready.State() == EState::Before);

        // Another time zone: a run keeps its moments, one that hasn't begun follows the local time.
        const OffsetFn chicago = [](int64_t) { return int64_t{-5} * 3600; };
        Pc run(kTue, 19, 45);
        run.Open(Evening());
        run.Click();
        run.Zone = chicago;
        run.Run(1);
        CHECK(run.Look() == "1 2/6 next in 2:58");
        run.Run(178);
        CHECK(run.Look() == "1 2/6 due 6:48 pm");
        Pc wait(kTue, 19, 40);
        wait.Open(Evening());
        wait.Zone = chicago;
        wait.Run(301); // 6:45 pm there
        CHECK(wait.State() == EState::Before && wait.B().Hours.Start == wait.At(kTue, 19, 45));
    }

    void TestSavedUntrusted()
    {
        Pc pc(kTue, 19, 50);
        pc.Library[kChain] = Evening();
        pc.Library[7]      = NoStart();
        pc.Library[8]      = Plan(); // no stages
        const std::string id = "\"id\":\"0000000000000064\"";
        const auto load = [&](const std::string& aText) { pc.Load(json::parse(aText)); };
        for (const char* none : {"null", "{}", "42", "\"x\"", "[]", "[null,1,\"0000000000000064\",[],{}]", R"([{"id":100}])",
                                 R"([{"id":"0000000000000000"}])", R"([{"id":"64"}])", R"([{"id":"0000000000000009"}])",
                                 R"([{"id":"0000000000000008"}])"})
        {
            load(none);
            CHECK(pc.Boxes.Empty() && pc.Events().empty());
        }
        load("[{" + id + R"(,"locked":1,"hide_until_due":"yes","x":1e30,"y":null,"screen_w":-5,"screen_h":0,"day":20811,"turn":3},{)" + id + "}]");
        CHECK(pc.Boxes.Boxes().size() == 1 && pc.State() == EState::Ready && !pc.B().Locked && !pc.B().HideUntilDue && !pc.B().Place.Valid);
        // A run goes on only with a turn that can be right. 19:51 is the third.
        const auto turn = [&](const std::string& aStage, const std::string& aNumber, const std::string& aAt) {
            load("[{" + id + R"(,"day":"2026-05-05","turn":{"stage":)" + aStage + ",\"number\":" + aNumber + ",\"at\":" + aAt + "}}]");
            CHECK(pc.Boxes.Boxes().size() == 1 && !pc.B().Busy && !pc.B().Alert && pc.B().State != EState::Due);
            return pc.B().Begun;
        };
        const std::string at = std::to_string(pc.At(kTue, 19, 51)), one = "\"0000000000000001\"";
        CHECK(turn(one, "3", at) && pc.Look() == "1 3/6 next in 1:00");
        for (const char* stage : {"1", "null", "\"\"", "\"0000000000000000\"", "\"0000000000000009\"", "\"0000000000000064\"", "[]", "{}"})
            CHECK(!turn(stage, "3", at) && pc.State() == EState::Ready);
        for (const char* number : {"0", "7", "-1", "2.5", "\"3\"", "null", "18446744073709551615", "-9223372036854775808", "true"})
            CHECK(!turn(one, number, at) && pc.State() == EState::Ready);
        const std::string yearOn = std::to_string(pc.T.Utc + 365 * 86400), yearAgo = std::to_string(pc.T.Utc - 365 * 86400);
        for (const std::string& moment : {std::string("\"19:51\""), std::string("null"), std::string("1.5e9"), std::string("1e300"), std::string("-5"),
                                          std::string("0"), std::string("9223372036854775807"), std::string("18446744073709551615"),
                                          std::string("-9223372036854775808"), yearOn})
            CHECK(!turn(one, "3", moment));
        CHECK(!turn(one, "3", yearAgo)); // that run is long over
        CHECK(!turn(one, "3", std::to_string(pc.At(kTue - 1, 12, 0))));
        for (const char* wrong : {"3", "null", "[]", "{}", R"({"stage":"0000000000000001"})", R"({"number":3})"})
        {
            load("[{" + id + R"(,"day":"2026-05-05","turn":)" + wrong + "}]");
            CHECK(pc.State() == EState::Ready && !pc.B().Begun);
        }
        // A wrong day: as just opened, whatever its turn says about the run.
        for (const char* day : {"\"2026-02-31\"", "\"9999-12-31\"", "true"})
        {
            load("[{" + id + ",\"day\":" + day + "}]");
            CHECK(pc.State() == EState::Ready && pc.B().Day == DayOf(2026, 5, kTue));
        }
        load("[{" + id + R"(,"day":"2026-05-06"}])"); // not one of its days
        CHECK(pc.B().Day == DayOf(2026, 5, kTue));
        // Without a start time never a run.
        load(R"([{"id":"0000000000000007","day":"2026-05-05","turn":{"stage":"0000000000000001","number":3,"at":)" + at + "}}]");
        CHECK(pc.Boxes.Boxes().size() == 1 && pc.Boxes.Boxes()[0].State == EState::Ready && !pc.Boxes.Boxes()[0].Begun);
        // Far too many, beside the scheduled macros' boxes.
        json many = json::array();
        for (int i = 1; i <= 60; i++)
        {
            char buf[17];
            std::snprintf(buf, sizeof(buf), "%016x", i);
            pc.Library[static_cast<uint64_t>(i)] = NoStart();
            many.push_back(json{{"id", buf}});
        }
        pc.Load(many);
        CHECK(pc.Boxes.Boxes().size() == kMaxBoxes);
        pc.Load(json::array());
        Schedule::Setting s;
        s.Kind = Schedule::EKind::Every;
        pc.Boxes.Open(500, s, pc.T, 0);
        pc.Load(many);
        CHECK(pc.Boxes.Boxes().size() == kMaxBoxes && pc.Boxes.Find(500));
    }

    // Both kinds are in one list, and neither's file, edits or places touch the other's.
    void TestBothKinds()
    {
        Pc pc(kTue, 19, 45);
        Schedule::Setting s;
        s.Kind        = Schedule::EKind::Every;
        s.EveryMin    = 5;
        pc.Singles[9] = s;
        CHECK(pc.Boxes.Open(9, s, pc.T, 0) == EOpen::Opened && pc.Open(Evening()) == EOpen::Opened);
        CHECK(pc.Boxes.ToJson().size() == 1 && pc.Boxes.SeriesToJson().size() == 1);
        CHECK(!pc.Boxes.Find(9)->Series && pc.B().Series && StageNow(*pc.Boxes.Find(9), pc.T) == 0);
        CHECK(!pc.Boxes.GoToStage(9, 1, pc.T));
        pc.Boxes.Sync(pc.Lookup(), pc.T);
        pc.Boxes.SyncSeries(pc.Plans(), pc.T);
        CHECK(pc.Boxes.Boxes().size() == 2 && pc.Boxes.TakeEvents().empty());
        pc.Click();
        pc.Boxes.Restart(kChain, s, pc.T); // a pack's update is about scheduled macros
        CHECK(pc.B().Begun && pc.B().Series);
        const json singles = pc.Boxes.ToJson(), series = pc.Boxes.SeriesToJson();
        pc.Boxes.FromJson(singles, pc.Lookup(), pc.T);
        CHECK(pc.Boxes.Boxes().size() == 2 && pc.B().Begun);
        pc.Load(series);
        CHECK(pc.Boxes.Boxes().size() == 2 && pc.B().Begun && pc.Look() == "1 2/6 next in 2:59");
        // The id of a box that's open is taken.
        pc.Library[9] = Evening();
        pc.Load(json::parse(R"([{"id":"0000000000000009"}])"));
        CHECK(pc.Boxes.Boxes().size() == 1 && !pc.Boxes.Find(9)->Series);
        // Room for 50 in all, with the on-screen buttons.
        CHECK(pc.Boxes.OpenSeries(kChain, Evening(), pc.T, 49) == EOpen::Full);
        CHECK(pc.Boxes.OpenSeries(kChain, Plan(), pc.T, 0) == EOpen::NotSet && pc.Boxes.OpenSeries(0, Evening(), pc.T, 0) == EOpen::NotSet);
        // Where it was left is where it opens again.
        pc.Open(Evening());
        Spot spot;
        spot.Valid = true;
        spot.X = 10; spot.Y = 20; spot.ScreenW = 1920; spot.ScreenH = 1080;
        pc.Boxes.SetPlace(kChain, spot);
        pc.Boxes.Cancel(kChain, EWhy::ByUser, pc.T);
        pc.Boxes.Cancel(9, EWhy::ByUser, pc.T);
        pc.Open(Evening());
        CHECK(pc.B().Place.Valid && pc.B().Place.X == 10);
        pc.Open(Evening());
        pc.Boxes.CancelAll(pc.T);
        CHECK(pc.Boxes.Empty());
    }

    // The tooltip's list: each stage's times in this run.
    void TestStageTimes()
    {
        const auto text = [](const Pc& pc) {
            std::string out;
            for (const StageTime& t : StageTimes(pc.Boxes, pc.B(), pc.T))
                out += std::to_string(t.Id) + (t.Here ? "*" : "") + " " +
                       (t.Kind == EStageTime::Over ? "over" : Schedule::TimeToText(t.From) + "-" + Schedule::TimeToText(t.To)) +
                       (t.Kind == EStageTime::AfterStart ? "+" : "") + "|";
            return out;
        };
        Pc pc(kTue, 19, 40);
        pc.Open(Evening());
        CHECK(text(pc) == "1* 19:45-20:00|2 20:10-21:00|3 21:15-21:30|");
        pc.RunTo(kTue, 20, 21);
        CHECK(text(pc) == "1 19:45-20:00|2* 20:10-21:00|3 21:15-21:30|"); // a late Start would send stage 2's
        pc.Click();
        CHECK(text(pc) == "1 over|2* 20:10-21:00|3 21:15-21:30|");
        pc.GoTo(2);
        CHECK(text(pc) == "1 over|2* 20:21-21:11|3 21:26-21:41|");
        Pc none(kTue, 20, 0);
        none.Open(NoStart());
        CHECK(text(none) == "1* 00:00-00:15+|2 00:25-01:15+|3 01:30-01:45+|");
        none.Click();
        CHECK(text(none) == "1* 20:00-20:15|2 20:25-21:15|3 21:30-21:45|");
    }

    // As for a scheduled macro: what was offered, then sent, skipped or missed.
    void TestAnswered()
    {
        Pc pc(kTue, 19, 40);
        pc.Open(Evening());
        CHECK(!Awaits(pc.B()));
        pc.RunTo(kTue, 19, 45);
        CHECK(pc.State() == EState::Ready && Awaits(pc.B()) && pc.B().Answered == 0);
        pc.Click(false);
        CHECK(pc.B().Answered == 0);
        pc.Click();
        CHECK(pc.State() == EState::Waiting && !Awaits(pc.B()) && pc.B().Answered == 1);
        pc.Boxes.Skip(kChain, pc.T);
        CHECK(pc.B().Answered == 1);
        pc.RunTo(kTue, 19, 51);
        CHECK(pc.State() == EState::Due && Awaits(pc.B()));
        pc.Click(false);
        CHECK(pc.B().Answered == 1);
        // To another stage, also from a due turn: the box stays for the turn that's due there.
        CHECK(pc.GoTo(2) && pc.State() == EState::Due && pc.B().Answered == 1);
        pc.Click();
        CHECK(pc.B().Answered == 2);
        pc.RunTo(kTue, 20, 2);
        CHECK(pc.State() == EState::Due);
        pc.Boxes.Skip(kChain, pc.T);
        CHECK(pc.B().Answered == 3);
        pc.RunTo(kTue, 20, 22); // 20:11 wasn't answered
        CHECK(pc.State() == EState::Due && pc.B().Answered == 4);
        pc.Restart(5);
        CHECK(pc.B().Answered == 0);

        Pc never(kTue, 19, 40);
        never.Open(Evening());
        never.RunTo(kTue, 22, 0);
        CHECK(never.State() == EState::Before && never.B().Answered == 1);
        Pc none(kTue, 20, 0);
        none.Open(NoStart());
        CHECK(none.State() == EState::Ready && !Awaits(none.B()));
    }

    // Days of time, restarts and edits, and not one click: nothing starts, and no turn is used up by a send.
    void TestNothingWithoutClick()
    {
        Pc pc(kTue, 12, 0);
        pc.Open(Evening(EDays::Daily));
        for (int i = 0; i < 400; i++)
        {
            pc.Sleep(613);
            if (i % 7 == 0) pc.Restart(5);
            if (i % 11 == 0) pc.Boxes.SyncSeries(pc.Plans(), pc.T);
            pc.Boxes.SendEnded(kChain, true, pc.T);
            CHECK(!pc.B().Busy && !pc.B().Begun && pc.B().Turns == 0 && pc.State() != EState::Due && pc.State() != EState::Waiting);
        }
        for (const Event& e : pc.Boxes.TakeEvents()) CHECK(e.Kind == EEvent::Missed && e.Stage == 0);
    }
}

void RunSeriesBoxesTests()
{
    TestEvening();
    TestNoStart();
    TestLateStart();
    TestUnanswered();
    TestGoToStage();
    TestRunOver();
    TestEdits();
    TestEditsWhileSending();
    TestAsleep();
    TestRestart();
    TestClock();
    TestSavedUntrusted();
    TestBothKinds();
    TestStageTimes();
    TestAnswered();
    TestNothingWithoutClick();
}
