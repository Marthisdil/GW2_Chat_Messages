// SPDX-License-Identifier: LGPL-3.0-only
#include "Schedule.h"

#include <algorithm>
#include <cstdio>

#include <nlohmann/json.hpp>

#include "Localization.h"

using nlohmann::json;

namespace Schedule
{
    namespace
    {
        struct DayInfo { const char* Key; const char* Label; };
        constexpr DayInfo kDays[kDayCount] = {
            {"mon", TX("Mon")}, {"tue", TX("Tue")}, {"wed", TX("Wed")}, {"thu", TX("Thu")},
            {"fri", TX("Fri")}, {"sat", TX("Sat")}, {"sun", TX("Sun")},
        };

        bool InDay(int aMinutes) { return aMinutes >= 0 && aMinutes < kDayMinutes; }

        // A whole number from aMin to aMax. Never narrowed before it's checked.
        bool ReadInt(const json& aObj, const char* aKey, int aMin, int aMax, int& aOut)
        {
            const auto it = aObj.find(aKey);
            if (it == aObj.end() || !it->is_number_integer()) return false;
            if (it->is_number_unsigned())
            {
                const uint64_t v = it->get<uint64_t>();
                if (v < static_cast<uint64_t>(aMin) || v > static_cast<uint64_t>(aMax)) return false;
                aOut = static_cast<int>(v);
                return true;
            }
            const int64_t v = it->get<int64_t>();
            if (v < aMin || v > aMax) return false;
            aOut = static_cast<int>(v);
            return true;
        }

        bool ReadTime(const json& aObj, const char* aKey, int& aOut)
        {
            const auto it = aObj.find(aKey);
            return it != aObj.end() && it->is_string() && ParseTime(it->get_ref<const std::string&>(), aOut);
        }

        // "once", "daily", or a list of day names: at least one, no unknown one.
        bool ReadDays(const json& aObj, Setting& aOut)
        {
            const auto it = aObj.find("days");
            if (it == aObj.end()) return false;
            if (it->is_string())
            {
                const std::string& s = it->get_ref<const std::string&>();
                if (s == "once") aOut.Days = EDays::Once;
                else if (s == "daily") aOut.Days = EDays::Daily;
                else return false;
                return true;
            }
            if (!it->is_array() || it->empty() || it->size() > static_cast<size_t>(kDayCount)) return false;
            uint8_t mask = D_None;
            for (const json& d : *it)
            {
                if (!d.is_string()) return false;
                const std::string& s = d.get_ref<const std::string&>();
                int day = 0;
                while (day < kDayCount && s != kDays[day].Key) day++;
                if (day == kDayCount) return false;
                mask = static_cast<uint8_t>(mask | (1u << day));
            }
            aOut.Days    = EDays::Chosen;
            aOut.DayMask = mask;
            return true;
        }

        json DaysJson(const Setting& s)
        {
            if (s.Days == EDays::Once) return "once";
            if (s.Days == EDays::Daily) return "daily";
            json list = json::array();
            for (int d = 0; d < kDayCount; d++)
                if (s.DayMask & (1u << d)) list.push_back(kDays[d].Key);
            return list;
        }

        // The known fields of a known kind. False: something's missing or wrong.
        bool ReadEvery(const json& aJson, Setting& aOut)
        {
            if (!ReadInt(aJson, "every_min", kMinEvery, kMaxEvery, aOut.EveryMin)) return false;
            if (aJson.contains("times") && !ReadInt(aJson, "times", kMinTimes, kMaxTimes, aOut.Times)) return false;
            // The hours and their days go together: with one of them missing, what's left would
            // mean something else than was written.
            const bool any = aJson.contains("from") || aJson.contains("to") || aJson.contains("days");
            if (!any) return true;
            aOut.Hours = true;
            return ReadTime(aJson, "from", aOut.From) && ReadTime(aJson, "to", aOut.To) && aOut.From != aOut.To &&
                   ReadDays(aJson, aOut);
        }
    }

    Setting Default()
    {
        Setting s;
        s.Kind = EKind::Every;
        return s;
    }

    bool Valid(const Setting& s)
    {
        if (!s.IsSet()) return true;
        if (s.UsesDays() && s.Days == EDays::Chosen && (s.DayMask & D_All) == D_None) return false;
        if (s.Kind == EKind::At) return InDay(s.At);
        if (s.EveryMin < kMinEvery || s.EveryMin > kMaxEvery) return false;
        if (s.Times < 0 || s.Times > kMaxTimes) return false;
        return !s.Hours || (InDay(s.From) && InDay(s.To) && s.From != s.To);
    }

    bool SameTimes(const Setting& a, const Setting& b)
    {
        if (a.Kind != b.Kind || a.UsesDays() != b.UsesDays()) return false;
        if (a.UsesDays())
        {
            if (a.Days != b.Days) return false;
            if (a.Days == EDays::Chosen && (a.DayMask & D_All) != (b.DayMask & D_All)) return false;
        }
        if (a.Kind == EKind::At) return a.At == b.At;
        if (a.Kind != EKind::Every) return a.UnknownKind == b.UnknownKind;
        return a.EveryMin == b.EveryMin && a.Times == b.Times && (!a.Hours || (a.From == b.From && a.To == b.To));
    }

    const std::vector<std::string>& Fields()
    {
        static const std::vector<std::string> fields = {"kind", "every_min", "times", "from", "to", "at", "days", Sound::kField};
        return fields;
    }

    const std::vector<std::string>& FieldsOf(EKind aKind)
    {
        static const std::vector<std::string> onlyKind = {"kind"};
        return aKind == EKind::Unknown ? onlyKind : Fields();
    }

    bool ValidKindName(const std::string& aName)
    {
        if (aName.empty() || aName.size() > kMaxKindLen) return false;
        return std::all_of(aName.begin(), aName.end(), [](char c) {
            return (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '_' || c == '-';
        });
    }

    Setting FromJson(const json& aJson, bool* aProblem, bool* aSoundProblem)
    {
        if (aProblem) *aProblem = false;
        if (aSoundProblem) *aSoundProblem = false;
        const auto notSet = [aProblem] {
            if (aProblem) *aProblem = true;
            return Setting();
        };
        if (!aJson.is_object()) return notSet();
        const auto kind = aJson.find("kind");
        if (kind == aJson.end() || !kind->is_string()) return notSet();
        const std::string& name = kind->get_ref<const std::string&>();
        Setting s;
        if (name == "every")
        {
            s.Kind = EKind::Every;
            if (!ReadEvery(aJson, s)) return notSet();
        }
        else if (name == "at")
        {
            s.Kind = EKind::At;
            if (!ReadTime(aJson, "at", s.At) || !ReadDays(aJson, s)) return notSet();
        }
        else if (ValidKindName(name))
        {
            s.Kind        = EKind::Unknown;
            s.UnknownKind = name;
        }
        else return notSet();
        // For the kinds known here: a newer kind's sound is kept with its other fields.
        if (const auto sound = aJson.find(Sound::kField); s.IsSet() && sound != aJson.end())
        {
            bool bad = false;
            s.Sound  = Sound::FromJson(*sound, bad);
            if (aSoundProblem) *aSoundProblem = bad;
        }
        return s;
    }

    json ToJson(const Setting& s)
    {
        json j;
        switch (s.Kind)
        {
        case EKind::NotSet: return j;
        case EKind::Unknown: return json{{"kind", s.UnknownKind}};
        case EKind::At:
            j = json{{"kind", "at"}, {"at", TimeToText(s.At)}, {"days", DaysJson(s)}};
            break;
        case EKind::Every:
            j = json{{"kind", "every"}, {"every_min", s.EveryMin}};
            if (s.Times > 0) j["times"] = s.Times;
            if (s.Hours)
            {
                j["from"] = TimeToText(s.From);
                j["to"]   = TimeToText(s.To);
                j["days"] = DaysJson(s);
            }
            break;
        }
        if (json sound = Sound::ToJson(s.Sound); !sound.is_null()) j[Sound::kField] = std::move(sound);
        return j;
    }

    bool ParseTime(const std::string& s, int& aMinutes)
    {
        const auto digit = [&s](size_t i) { return s[i] >= '0' && s[i] <= '9'; };
        if (s.size() != 5 || s[2] != ':' || !digit(0) || !digit(1) || !digit(3) || !digit(4)) return false;
        const int h = (s[0] - '0') * 10 + (s[1] - '0');
        const int m = (s[3] - '0') * 10 + (s[4] - '0');
        if (h > 23 || m > 59) return false;
        aMinutes = h * 60 + m;
        return true;
    }

    std::string TimeToText(int aMinutes)
    {
        const int m = std::clamp(aMinutes, 0, kDayMinutes - 1);
        char buf[8];
        std::snprintf(buf, sizeof(buf), "%02d:%02d", m / 60, m % 60);
        return buf;
    }

    bool ParseTyped(const std::string& aText, int& aMinutes)
    {
        // Lower case, without spaces and the dots of "p.m.".
        std::string s;
        for (const char c : aText)
        {
            if (c == ' ' || c == '\t') continue;
            s += (c >= 'A' && c <= 'Z') ? static_cast<char>(c - 'A' + 'a') : c;
        }
        if (s.size() > 16) return false;
        const auto endsWith = [&s](const char* aEnd) {
            const std::string e = aEnd;
            return s.size() >= e.size() && s.compare(s.size() - e.size(), e.size(), e) == 0;
        };
        int half = 0; // 1 = am, 2 = pm
        for (const char* end : {"a.m.", "am", "p.m.", "pm"})
            if (endsWith(end))
            {
                half = end[0] == 'a' ? 1 : 2;
                s.resize(s.size() - std::string(end).size());
                break;
            }

        std::string hours, minutes;
        const size_t sep = s.find_first_of(":.h");
        if (sep != std::string::npos)
        {
            hours   = s.substr(0, sep);
            minutes = s.substr(sep + 1);
            if (minutes.empty() && s[sep] == 'h') minutes = "00"; // "19h"
            if (minutes.size() != 2) return false;
        }
        else if (s.size() == 3 || s.size() == 4) // "730", "1930"
        {
            hours   = s.substr(0, s.size() - 2);
            minutes = s.substr(s.size() - 2);
        }
        else if (half != 0) // "7pm"
        {
            hours   = s;
            minutes = "00";
        }
        else return false;
        if (hours.empty() || hours.size() > 2) return false;
        for (const char c : hours + minutes)
            if (c < '0' || c > '9') return false;

        int h = std::stoi(hours);
        const int m = std::stoi(minutes);
        if (m > 59) return false;
        if (half != 0)
        {
            if (h < 1 || h > 12) return false;
            h = h % 12 + (half == 2 ? 12 : 0);
        }
        else if (h > 23) return false;
        aMinutes = h * 60 + m;
        return true;
    }

    bool Uses12Hours(const std::wstring& aFormat)
    {
        bool quoted = false;
        for (const wchar_t c : aFormat)
        {
            if (c == L'\'') quoted = !quoted;
            else if (quoted) continue;
            else if (c == L'H') return false;
            else if (c == L'h') return true;
        }
        return false;
    }

    std::string Clock(int aMinutes, bool a12Hours)
    {
        if (!a12Hours) return TimeToText(aMinutes);
        const int total = std::clamp(aMinutes, 0, kDayMinutes - 1);
        const int h = total / 60, m = total % 60;
        const int h12 = h % 12 == 0 ? 12 : h % 12;
        return Localization::Fmt(h < 12 ? TR("%d:%02d am") : TR("%d:%02d pm"), h12, m);
    }

    std::string EveryText(int aMinutes, bool aShort)
    {
        if (aMinutes % 60 == 0)
        {
            const int h = aMinutes / 60;
            if (h == 1) return TR("every hour");
            return Localization::Fmt(aShort ? TR("every %d h") : TR("every %d hours"), h);
        }
        if (aMinutes == 1) return TR("every minute");
        return Localization::Fmt(aShort ? TR("every %d min") : TR("every %d minutes"), aMinutes);
    }

    const char* DayName(int aDay) { return aDay >= 0 && aDay < kDayCount ? kDays[aDay].Label : ""; }

    namespace
    {
        // "Mon, Thu"; all seven ticked is every day.
        bool ChosenList(const Setting& s, std::string& aOut)
        {
            if (s.Days != EDays::Chosen || (s.DayMask & D_All) == D_All) return false;
            for (int d = 0; d < kDayCount; d++)
                if (s.DayMask & (1u << d)) aOut += (aOut.empty() ? "" : ", ") + std::string(Localization::Translate(kDays[d].Label));
            return true;
        }

        // The same at the start of a sentence.
        std::string DaysStart(const Setting& s)
        {
            std::string list;
            if (ChosenList(s, list)) return list;
            return s.Days == EDays::Once ? TR("Once") : TR("Every day");
        }

        std::string EveryFromStart(int aMinutes)
        {
            if (aMinutes == 1) return TR("Every minute, counted from your click on Start.");
            if (aMinutes == 60) return TR("Every hour, counted from your click on Start.");
            if (aMinutes % 60 == 0)
                return Localization::Fmt(TR("Every %d hours, counted from your click on Start."), aMinutes / 60);
            return Localization::Fmt(TR("Every %d minutes, counted from your click on Start."), aMinutes);
        }
    }

    std::string DaysText(const Setting& s)
    {
        std::string list;
        if (ChosenList(s, list)) return list;
        return s.Days == EDays::Once ? TR("once") : TR("every day");
    }

    std::string Title(const Setting& s, bool a12Hours, bool aShort)
    {
        switch (s.Kind)
        {
        case EKind::NotSet:  return TR("not set");
        case EKind::Unknown: return TR("from a newer version");
        case EKind::At:      return Localization::Fmt("%s, %s", Clock(s.At, a12Hours).c_str(), DaysText(s).c_str());
        case EKind::Every:   break;
        }
        const std::string every = EveryText(s.EveryMin, aShort);
        if (!s.Hours) return every;
        return Localization::Fmt(TR("%s to %s, %s"), Clock(s.From, a12Hours).c_str(), Clock(s.To, a12Hours).c_str(), every.c_str());
    }

    std::string Words(const Setting& s, bool a12Hours)
    {
        if (s.Kind == EKind::At)
            return Localization::Fmt(TR("%s at %s, your local time."), DaysStart(s).c_str(), Clock(s.At, a12Hours).c_str());
        if (s.Kind != EKind::Every) return {};
        std::string out;
        if (s.Hours)
            out = Localization::Fmt(s.To < s.From ? TR("%s, %s to %s the next day: %s.") : TR("%s, %s to %s: %s."),
                                    DaysStart(s).c_str(), Clock(s.From, a12Hours).c_str(), Clock(s.To, a12Hours).c_str(),
                                    EveryText(s.EveryMin).c_str());
        else out = EveryFromStart(s.EveryMin);
        if (s.Times > 0)
            out += " " + (s.Times == 1 ? std::string(TR("At most once.")) : Localization::Fmt(TR("At most %d times."), s.Times));
        if (s.Hours) out += std::string(" ") + TR("Your local time.");
        return out;
    }
}
