// SPDX-License-Identifier: LGPL-3.0-only
#pragma once

// A scheduled macro's schedule (docs/design.md, "Scheduled macros"): when it's due, its limits,
// how it's saved in macros.json (an untrusted input: strict, and anything wrong makes it "not
// set", never a lost macro), and how it's said in words. Only a reminder is ever scheduled:
// nothing here sends anything.
// No Nexus, ImGui or windows.h dependency. Tested by tests/ScheduleTests.cpp.
//
// Times are minutes from midnight, the player's local time, without a time zone.

#include <cstdint>
#include <memory>
#include <string>
#include <vector>

#include <nlohmann/json_fwd.hpp>

#include "Sound.h"

namespace Schedule
{
    constexpr int    kMinEvery     = 1;    // minutes between two turns
    constexpr int    kMaxEvery     = 1440; // 24 hours
    constexpr int    kDefaultEvery = 15;   // a new scheduled macro
    constexpr int    kMinTimes     = 1;    // turns in one run
    constexpr int    kMaxTimes     = 99;
    constexpr int    kDefaultTimes = 10;   // when the count is ticked
    constexpr int    kDayMinutes   = 1440;
    constexpr size_t kMaxKindLen   = 32;   // an unknown kind's name, as kept

    // Its field in a macro of macros.json, exports and share codes.
    constexpr const char* kField = "schedule";

    enum class EKind : uint8_t
    {
        NotSet,  // none, or one that couldn't be read: the macro is kept, its box can't be opened
        Every,   // every X minutes, optionally only between two times and at most N times
        At,      // at a set time
        Unknown, // a newer version's kind: kept as it was written, its box can't be opened
    };

    enum class EDays : uint8_t { Once, Daily, Chosen };

    // Bit flags for the chosen days.
    enum EDay : uint8_t
    {
        D_None = 0, D_Mon = 1, D_Tue = 2, D_Wed = 4, D_Thu = 8, D_Fri = 16, D_Sat = 32, D_Sun = 64, D_All = 127
    };
    constexpr int kDayCount = 7;

    // Every field keeps its value while another kind is chosen, so changing the kind in the editor
    // and back loses nothing. Only what the kind uses is saved.
    struct Setting
    {
        EKind   Kind     = EKind::NotSet;
        int     EveryMin = kDefaultEvery;
        int     Times    = 0;       // Every: at most this many turns in a run, 0 = no limit
        bool    Hours    = false;   // Every: only between From and To, on Days
        int     From     = 19 * 60; // the end may be earlier than the start (past midnight), never the same
        int     To       = 22 * 60;
        int     At       = 19 * 60;
        EDays   Days     = EDays::Daily; // At, and Every with hours
        uint8_t DayMask  = D_All;        // EDays::Chosen: at least one
        std::string UnknownKind;         // EKind::Unknown: its name
        Sound::Choice Sound;             // what its box plays when it's time (never part of its times)
        // Fields this build doesn't know (all but the kind, for an unknown one), kept within
        // MacroTree's limits and written back.
        std::shared_ptr<const nlohmann::json> Extra;

        // Whether its times are known and used here (its box can be opened).
        bool IsSet() const { return Kind == EKind::Every || Kind == EKind::At; }
        bool UsesDays() const { return Kind == EKind::At || (Kind == EKind::Every && Hours); }
    };

    // A new scheduled macro's: every 15 minutes.
    Setting Default();

    // Whether every value is within its limits (always true for NotSet and Unknown).
    bool Valid(const Setting& aSetting);

    // Whether two schedules have the same turns: fields that aren't used don't count, nor does the sound
    // (a changed one must never end a run).
    bool SameTimes(const Setting& aA, const Setting& aB);

    // --- The saved form ---
    // The fields this build knows in a "schedule" object. An unknown kind keeps all but "kind" as
    // the fields of a newer version.
    const std::vector<std::string>& Fields();
    const std::vector<std::string>& FieldsOf(EKind aKind);

    // Reads the known fields of aJson, whatever it is (untrusted). Anything missing, of the wrong
    // type or out of its limits gives NotSet; aProblem (optional) then says so. An unknown kind
    // gives Unknown when its name is one (ValidKindName). Extra is left to the caller, which
    // knows the limits. A sound that can't be read is only left out, whatever else is right:
    // aSoundProblem (optional) then says so.
    Setting FromJson(const nlohmann::json& aJson, bool* aProblem = nullptr, bool* aSoundProblem = nullptr);
    // Only the known fields its kind uses; null for NotSet (the field is then left out).
    nlohmann::json ToJson(const Setting& aSetting);
    // A kind's name: 1 to kMaxKindLen of a-z, 0-9, '_' and '-'.
    bool ValidKindName(const std::string& aName);

    // --- Its parts, also used by schedule chains (src/ScheduleChain.*) ---
    // A whole number from aMin to aMax. False: missing, of another type or out of its limits.
    bool ReadInt(const nlohmann::json& aObj, const char* aKey, int aMin, int aMax, int& aOut);
    bool ReadTime(const nlohmann::json& aObj, const char* aKey, int& aOut);
    // "days": "once", "daily", or a list of day names, at least one and no unknown one. aMask is only
    // set for a list.
    bool ReadDays(const nlohmann::json& aObj, EDays& aDays, uint8_t& aMask);
    nlohmann::json DaysJson(EDays aDays, uint8_t aMask);

    // "HH:MM", 24 hours, exactly.
    bool        ParseTime(const std::string& aText, int& aMinutes);
    std::string TimeToText(int aMinutes);

    // --- Typed in the editor ---
    // "7:30 pm", "7pm", "19:30", "19.30", "19h30" or "1930". False: not a time (aMinutes unchanged).
    // A lone number ("7") is refused: it could be either half of the day.
    bool ParseTyped(const std::string& aText, int& aMinutes);

    // --- In words (TR texts, any thread) ---
    // Whether a Windows time format (LOCALE_SSHORTTIME: "h:mm tt", "HH:mm") has 12 hours. Text
    // in quotes doesn't count.
    bool        Uses12Hours(const std::wstring& aFormat);
    std::string Clock(int aMinutes, bool a12Hours);            // "7:30 pm" or "19:30"
    std::string EveryText(int aMinutes, bool aShort = false);  // "every 15 minutes", "every 2 hours"; short: "every 15 min"
    std::string DaysText(const Setting& aSetting);             // "every day", "once", "Mon, Thu"
    std::string DaysText(EDays aDays, uint8_t aMask);
    const char* DayName(int aDay);                             // 0 = Monday: "Mon" (a TX text)
    // One line without a full stop, for the section's header and (short) the macro's row in the
    // library: "7:30 pm to 10:00 pm, every 15 minutes", "7:15 pm, every day", "not set".
    std::string Title(const Setting& aSetting, bool a12Hours, bool aShort = false);
    // The whole schedule in sentences: "Mon, Thu, 7:30 pm to 10:00 pm: every 15 minutes. At most
    // 10 times. Your local time." Empty unless IsSet.
    std::string Words(const Setting& aSetting, bool a12Hours);
}
