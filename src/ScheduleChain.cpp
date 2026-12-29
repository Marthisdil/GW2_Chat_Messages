// SPDX-License-Identifier: LGPL-3.0-only
#include "ScheduleChain.h"

#include <algorithm>
#include <cmath>

#include <nlohmann/json.hpp>

#include "Localization.h"

using nlohmann::json;

namespace ScheduleChain
{
    const std::vector<std::string>& StageFields()
    {
        static const std::vector<std::string> fields = {"every_min", "times"};
        return fields;
    }

    const std::vector<std::string>& StartFields(EStart aKind)
    {
        static const std::vector<std::string> fields = {"kind", "at", "days"}, onlyKind = {"kind"};
        return aKind == EStart::Unknown ? onlyKind : fields;
    }

    Stage StageFromJson(const json& aJson, bool& aProblem)
    {
        Stage s;
        s.Set = aJson.is_object() && Schedule::ReadInt(aJson, "every_min", Schedule::kMinEvery, Schedule::kMaxEvery, s.EveryMin) &&
                Schedule::ReadInt(aJson, "times", Schedule::kMinTimes, Schedule::kMaxTimes, s.Times);
        aProblem = !s.Set;
        return s.Set ? s : Stage();
    }

    Start StartFromJson(const json& aJson, bool& aProblem)
    {
        aProblem = false;
        Start s;
        s.Kind = EStart::NotSet;
        const auto kind = aJson.is_object() ? aJson.find("kind") : aJson.end();
        if (kind != aJson.end() && kind->is_string())
        {
            const std::string& name = kind->get_ref<const std::string&>();
            if (name == "unset") return s;
            if (name == "at")
            {
                Start at;
                at.Kind = EStart::At;
                if (Schedule::ReadTime(aJson, "at", at.At) && Schedule::ReadDays(aJson, at.Days, at.DayMask)) return at;
            }
            else if (Schedule::ValidKindName(name))
            {
                s.Kind        = EStart::Unknown;
                s.UnknownKind = name;
                return s;
            }
        }
        aProblem = true;
        return s;
    }

    json ToJson(const Stage& s)
    {
        if (!s.Set) return json();
        return json{{"every_min", s.EveryMin}, {"times", s.Times}};
    }

    json ToJson(const Start& s)
    {
        switch (s.Kind)
        {
        case EStart::None:    break;
        case EStart::NotSet:  return json{{"kind", "unset"}};
        case EStart::Unknown: return json{{"kind", s.UnknownKind}};
        case EStart::At:      return json{{"kind", "at"}, {"at", Schedule::TimeToText(s.At)}, {"days", Schedule::DaysJson(s.Days, s.DayMask)}};
        }
        return json();
    }

    EProblem Check(const Plan& aPlan, size_t* aStage)
    {
        if (aPlan.Stages.empty()) return EProblem::NoStages;
        if (aPlan.Stages.size() > kMaxStages) return EProblem::TooMany;
        if (aPlan.Begin.Kind == EStart::NotSet) return EProblem::StartNotSet;
        if (aPlan.Begin.Kind == EStart::Unknown) return EProblem::StartNewer;
        for (size_t i = 0; i < aPlan.Stages.size(); i++)
            if (!aPlan.Stages[i].Time.Set)
            {
                if (aStage) *aStage = i;
                return EProblem::StageNotSet;
            }
        if (aPlan.Begin.Kind == EStart::At && SpanMinutes(aPlan) > kMaxSpanMin) return EProblem::TooLong;
        return EProblem::None;
    }

    std::string Why(EProblem aProblem, size_t aStage)
    {
        switch (aProblem)
        {
        case EProblem::None:        break;
        case EProblem::NoStages:    return TR("It has no stages yet.");
        case EProblem::TooMany:     return Localization::Fmt(TR("It has more than %d stages."), static_cast<int>(kMaxStages));
        case EProblem::StartNotSet: return TR("Its start time isn't set.");
        case EProblem::StartNewer:  return TR("Its start time comes from a newer version of the addon.");
        case EProblem::StageNotSet: return Localization::Fmt(TR("The timer of stage %d isn't set."), static_cast<int>(aStage) + 1);
        case EProblem::TooLong:
            return TR("With a start time, there can be at most 23 hours and 30 minutes from the first message to the last.");
        }
        return {};
    }

    bool SameStart(const Start& a, const Start& b)
    {
        if (a.Kind != b.Kind) return false;
        if (a.Kind == EStart::Unknown) return a.UnknownKind == b.UnknownKind;
        if (a.Kind != EStart::At) return true;
        return a.At == b.At && a.Days == b.Days &&
               (a.Days != Schedule::EDays::Chosen || (a.DayMask & Schedule::D_All) == (b.DayMask & Schedule::D_All));
    }

    bool SameTimer(const Stage& a, const Stage& b)
    {
        return a.Set == b.Set && (!a.Set || (a.EveryMin == b.EveryMin && a.Times == b.Times));
    }

    Turn First(const Plan& aPlan, double aStart)
    {
        return {aPlan.Stages.empty() ? 0 : aPlan.Stages.front().Id, 1, aStart};
    }

    bool Next(const Plan& aPlan, const Turn& aTurn, Turn& aOut)
    {
        auto it = std::find_if(aPlan.Stages.begin(), aPlan.Stages.end(), [&aTurn](const Step& s) { return s.Id == aTurn.Stage; });
        if (it == aPlan.Stages.end()) return false;
        int number = aTurn.Number + 1;
        if (aTurn.Number >= it->Time.Times)
        {
            if (++it == aPlan.Stages.end()) return false;
            number = 1;
        }
        aOut = {it->Id, number, aTurn.At + it->Time.EveryMin * 60.0};
        return true;
    }

    Joined Join(const Plan& aPlan, double aStart, double aClick)
    {
        Joined j;
        j.Answers = First(aPlan, aStart);
        for (;;)
        {
            j.More = Next(aPlan, j.Answers, j.Coming);
            if (!j.More || std::abs(j.Coming.At - aClick) > std::abs(j.Answers.At - aClick)) return j;
            j.Answers = j.Coming;
        }
    }

    std::vector<Between> Times(const Plan& aPlan)
    {
        std::vector<Between> out;
        int last = 0;
        for (const Step& s : aPlan.Stages)
        {
            const int from = out.empty() ? 0 : last + s.Time.EveryMin;
            last           = from + (s.Time.Times - 1) * s.Time.EveryMin;
            out.push_back({from, last});
        }
        return out;
    }

    int SpanMinutes(const Plan& aPlan)
    {
        const std::vector<Between> times = Times(aPlan);
        return times.empty() ? 0 : times.back().To;
    }

    int Total(const Plan& aPlan)
    {
        int n = 0;
        for (const Step& s : aPlan.Stages) n += s.Time.Times;
        return n;
    }

    std::string StageWords(const Stage& s, bool aShort)
    {
        if (!s.Set) return TR("not set");
        const std::string every = Schedule::EveryText(s.EveryMin, aShort);
        if (s.Times == 1) return Localization::Fmt(TR("%s, once"), every.c_str());
        return Localization::Fmt(TR("%s, %d times"), every.c_str(), s.Times);
    }

    std::string StartWords(const Start& s, bool a12Hours)
    {
        switch (s.Kind)
        {
        case EStart::None:    return TR("no start time");
        case EStart::NotSet:  return TR("not set");
        case EStart::Unknown: return TR("from a newer version");
        case EStart::At:      break;
        }
        return Localization::Fmt("%s, %s", Schedule::Clock(s.At, a12Hours).c_str(), Schedule::DaysText(s.Days, s.DayMask).c_str());
    }
}
