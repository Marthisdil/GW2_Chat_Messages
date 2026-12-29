// SPDX-License-Identifier: LGPL-3.0-only
// Standalone tests for schedule chains' rules (src/ScheduleChain.*): the turns of an event made of stages,
// where a late Start joins, the limits, a stage's and a start time's saved form (untrusted), and their words.

#include <string>
#include <vector>

#include <nlohmann/json.hpp>

#include "ScheduleChain.h"
#include "TestCheck.h"

using namespace ScheduleChain;
using nlohmann::json;
using Schedule::EDays;

namespace
{
    constexpr int kStart = 19 * 60 + 45;

    Step S(uint64_t aId, int aEvery, int aTimes) { return {aId, {true, aEvery, aTimes, nullptr}}; }

    // The owner's evening (docs/design.md, "Schedule chains"): a WvW event that starts at 8 pm.
    Plan Evening()
    {
        Plan p;
        p.Begin.Kind    = EStart::At;
        p.Begin.At      = kStart;
        p.Begin.Days    = EDays::Chosen;
        p.Begin.DayMask = Schedule::D_Tue | Schedule::D_Thu;
        p.Stages        = {S(1, 3, 6), S(2, 10, 6), S(3, 15, 2)};
        return p;
    }

    double At(int aHour, int aMinute, int aSecond = 0) { return (aHour * 60 + aMinute) * 60.0 + aSecond; }

    std::string Text(const Turn& t)
    {
        return std::to_string(t.Stage) + "/" + std::to_string(t.Number) + " " + Schedule::TimeToText(static_cast<int>(t.At) / 60);
    }

    std::string Walk(const Plan& aPlan)
    {
        std::string out;
        Turn t = First(aPlan, At(19, 45));
        for (int i = 0; i < 3000; i++)
        {
            out += (out.empty() ? "" : ", ") + Text(t);
            Turn next;
            if (!Next(aPlan, t, next)) return out;
            t = next;
        }
        return "never ends";
    }

    // "the turn a click answers > the coming one"
    std::string JoinText(const Plan& aPlan, int aHour, int aMinute, int aSecond = 0)
    {
        const Joined j = Join(aPlan, At(19, 45), At(aHour, aMinute, aSecond));
        const std::string answers = std::to_string(j.Answers.Stage) + "/" + std::to_string(j.Answers.Number);
        return answers + " > " + (j.More ? Text(j.Coming) : "done");
    }

    void TestTurns()
    {
        CHECK(Walk(Evening()) == "1/1 19:45, 1/2 19:48, 1/3 19:51, 1/4 19:54, 1/5 19:57, 1/6 20:00, "
                                 "2/1 20:10, 2/2 20:20, 2/3 20:30, 2/4 20:40, 2/5 20:50, 2/6 21:00, 3/1 21:15, 3/2 21:30");
        CHECK(Total(Evening()) == 14 && SpanMinutes(Evening()) == 105);
        Plan one;
        one.Stages = {S(7, 60, 1)};
        CHECK(Walk(one) == "7/1 19:45" && Total(one) == 1 && SpanMinutes(one) == 0);

        const std::vector<Between> times = Times(Evening());
        CHECK(times.size() == 3 && times[0].From == 0 && times[0].To == 15 && times[1].From == 25 && times[1].To == 75 &&
              times[2].From == 90 && times[2].To == 105);
        CHECK(Times({}).empty() && Total({}) == 0 && SpanMinutes({}) == 0);
    }

    // A run remembers only its turn, so the stages may have changed since.
    void TestTurnsAfterEdits()
    {
        Plan p = Evening();
        Turn next;
        CHECK(!Next(p, {9, 1, At(20, 0)}, next));                                     // its stage is gone
        CHECK(Next(p, {1, 50, At(20, 0)}, next) && Text(next) == "2/1 20:10");        // beyond the count: the next stage
        p.Stages[1].Time.EveryMin = 7;
        CHECK(Next(p, {1, 6, At(20, 0)}, next) && Text(next) == "2/1 20:07");
        std::swap(p.Stages[1], p.Stages[2]);
        CHECK(Next(p, {1, 6, At(20, 0)}, next) && Text(next) == "3/1 20:15");
        CHECK(!Next(p, {2, 6, At(20, 0)}, next));                                     // now the last
        Joined j = Join({}, 0.0, 0.0);
        CHECK(!j.More && j.Answers.Stage == 0);                                       // nothing to join
    }

    void TestJoin()
    {
        const Plan p = Evening();
        CHECK(JoinText(p, 19, 45) == "1/1 > 1/2 19:48" && JoinText(p, 19, 45, 5) == "1/1 > 1/2 19:48");
        CHECK(JoinText(p, 19, 46) == "1/1 > 1/2 19:48");
        CHECK(JoinText(p, 19, 47) == "1/2 > 1/3 19:51");
        CHECK(JoinText(p, 19, 59) == "1/6 > 2/1 20:10");
        CHECK(JoinText(p, 20, 2) == "1/6 > 2/1 20:10" && JoinText(p, 20, 4, 59) == "1/6 > 2/1 20:10");
        CHECK(JoinText(p, 20, 5) == "2/1 > 2/2 20:20"); // exactly halfway: the later one
        CHECK(JoinText(p, 21, 29) == "3/2 > done" && JoinText(p, 21, 55) == "3/2 > done");
        CHECK(JoinText(p, 19, 30) == "1/1 > 1/2 19:48"); // before the start: the first

        // A first stage with a single turn is still sent by a click seconds late.
        Plan single;
        single.Stages = {S(1, 5, 1), S(2, 10, 3)};
        CHECK(JoinText(single, 19, 45, 5) == "1/1 > 2/1 19:55");
        Plan one;
        one.Stages = {S(7, 60, 1)};
        CHECK(JoinText(one, 19, 45, 5) == "7/1 > done" && JoinText(one, 20, 10) == "7/1 > done");
    }

    void TestLimits()
    {
        size_t stage = 99;
        CHECK(Check(Evening()) == EProblem::None);
        CHECK(Check({}) == EProblem::NoStages);
        Plan many;
        for (uint64_t i = 1; i <= kMaxStages; i++) many.Stages.push_back(S(i, 1, 1));
        CHECK(Check(many) == EProblem::None);
        many.Stages.push_back(S(21, 1, 1));
        CHECK(Check(many) == EProblem::TooMany);

        Plan unset = Evening();
        unset.Stages[2].Time.Set = false;
        CHECK(Check(unset, &stage) == EProblem::StageNotSet && stage == 2);
        Plan bad = Evening();
        bad.Begin.Kind = EStart::NotSet;
        CHECK(Check(bad) == EProblem::StartNotSet);
        bad.Begin.Kind = EStart::Unknown;
        CHECK(Check(bad) == EProblem::StartNewer);

        // 23 hours and 30 minutes from the first turn to the last, only with a start time.
        Plan longest;
        longest.Begin.Kind = EStart::At;
        longest.Stages     = {S(1, 1, 1), S(2, 1410, 1)};
        CHECK(SpanMinutes(longest) == kMaxSpanMin && Check(longest) == EProblem::None);
        longest.Stages.push_back(S(3, 1, 1));
        CHECK(Check(longest) == EProblem::TooLong);
        longest.Begin.Kind = EStart::None;
        CHECK(Check(longest) == EProblem::None);

        CHECK(Why(EProblem::None, 0).empty());
        for (const EProblem p : {EProblem::NoStages, EProblem::TooMany, EProblem::StageNotSet, EProblem::StartNotSet, EProblem::StartNewer,
                                 EProblem::TooLong})
            CHECK(!Why(p, 0).empty());
        CHECK(Why(EProblem::StageNotSet, 2).find('3') != std::string::npos); // counted from 1
    }

    void TestSame()
    {
        Start a = Evening().Begin, b = a;
        CHECK(SameStart(a, b));
        b.At++;
        CHECK(!SameStart(a, b));
        b = a;
        b.DayMask = Schedule::D_Tue;
        CHECK(!SameStart(a, b));
        a.Days = b.Days = EDays::Daily; // the days that aren't used don't count
        CHECK(SameStart(a, b));
        a.Kind = b.Kind = EStart::None;
        b.At   = 5;
        CHECK(SameStart(a, b));
        b.Kind = EStart::At;
        CHECK(!SameStart(a, b));
        CHECK(SameTimer({true, 3, 6, nullptr}, {true, 3, 6, nullptr}) && !SameTimer({true, 3, 6, nullptr}, {true, 3, 5, nullptr}) &&
              !SameTimer({true, 3, 6, nullptr}, {true, 4, 6, nullptr}) && !SameTimer({true, 3, 6, nullptr}, {false, 3, 6, nullptr}));
    }

    void TestStageJson()
    {
        bool problem = true;
        const Stage s = StageFromJson(json::parse(R"({"every_min":3,"times":6})"), problem);
        CHECK(!problem && s.Set && s.EveryMin == 3 && s.Times == 6);
        CHECK(ToJson(s) == json::parse(R"({"every_min":3,"times":6})"));
        CHECK(ToJson(Stage()).is_null());
        for (const char* ok : {R"({"every_min":1,"times":1})", R"({"every_min":1440,"times":99})", R"({"every_min":5,"times":2,"glow":true})"})
            CHECK(StageFromJson(json::parse(ok), problem).Set && !problem);
        for (const char* bad : {"null", "[]", "3", "{}", R"({"every_min":3})", R"({"times":3})", R"({"every_min":0,"times":6})",
                                R"({"every_min":1441,"times":6})", R"({"every_min":3.5,"times":6})", R"({"every_min":"3","times":6})",
                                R"({"every_min":-3,"times":6})", R"({"every_min":3,"times":0})", R"({"every_min":3,"times":100})",
                                R"({"every_min":18446744073709551615,"times":6})", R"({"every_min":3,"times":true})"})
        {
            problem = false;
            CHECK(!StageFromJson(json::parse(bad), problem).Set && problem);
        }
    }

    void TestStartJson()
    {
        const char* evening = R"({"kind":"at","at":"19:45","days":["tue","thu"]})";
        bool problem = true;
        Start s = StartFromJson(json::parse(evening), problem);
        CHECK(!problem && SameStart(s, Evening().Begin) && ToJson(s) == json::parse(evening));
        for (const char* ok : {R"({"at":"00:00","days":"daily","kind":"at"})", R"({"at":"23:59","days":"once","kind":"at"})"})
            CHECK(ToJson(StartFromJson(json::parse(ok), problem)) == json::parse(ok) && !problem);
        CHECK(ToJson(Start()).is_null());

        // One that couldn't be read is written as such, never left out: that would mean "no start time".
        for (const char* bad : {"null", "[]", "\"19:45\"", "{}", R"({"kind":7})", R"({"kind":"At this time"})", R"({"kind":"at"})",
                                R"({"kind":"at","at":"7:45","days":"daily"})", R"({"kind":"at","at":"24:00","days":"daily"})",
                                R"({"kind":"at","at":1185,"days":"daily"})", R"({"kind":"at","at":"19:45"})",
                                R"({"kind":"at","at":"19:45","days":[]})", R"({"kind":"at","at":"19:45","days":["tue","someday"]})",
                                R"({"kind":"at","at":"19:45","days":"weekly"})"})
        {
            problem = false;
            s = StartFromJson(json::parse(bad), problem);
            CHECK(problem && s.Kind == EStart::NotSet && ToJson(s) == json::parse(R"({"kind":"unset"})"));
        }
        CHECK(StartFromJson(json::parse(R"({"kind":"unset"})"), problem).Kind == EStart::NotSet && !problem);

        // A newer version's kind. Its other fields are the caller's (Extra), as a schedule's.
        s = StartFromJson(json::parse(R"({"kind":"utc","every_min":120})"), problem);
        CHECK(!problem && s.Kind == EStart::Unknown && s.UnknownKind == "utc" && ToJson(s) == json::parse(R"({"kind":"utc"})"));
    }

    void TestWords()
    {
        CHECK(StageWords({true, 10, 6, nullptr}) == "every 10 minutes, 6 times" && StageWords({true, 10, 6, nullptr}, true) == "every 10 min, 6 times");
        CHECK(StageWords({true, 120, 1, nullptr}) == "every 2 hours, once" && StageWords({}) == "not set");
        CHECK(StartWords(Evening().Begin, true) == "7:45 pm, Tue, Thu" && StartWords(Evening().Begin, false) == "19:45, Tue, Thu");
        Start s;
        CHECK(StartWords(s, true) == "no start time");
        s.Kind = EStart::NotSet;
        CHECK(StartWords(s, true) == "not set");
        s.Kind = EStart::Unknown;
        CHECK(StartWords(s, true) == "from a newer version");
    }
}

void RunScheduleChainTests()
{
    TestTurns();
    TestTurnsAfterEdits();
    TestJoin();
    TestLimits();
    TestSame();
    TestStageJson();
    TestStartJson();
    TestWords();
}
