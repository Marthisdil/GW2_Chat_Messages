// SPDX-License-Identifier: LGPL-3.0-only
#pragma once

// Schedule chains (docs/design.md, "Schedule chains"): one event made of stages, each with a message, a
// timer and a count. Here: a stage's timer and the chain's start time, how they're saved (an untrusted
// input: strict, and anything wrong becomes "not set"), the limits, the turns and the words. The stages'
// messages are macros in the library (src/MacroTree.*). Only reminders are ever worked out: nothing here
// sends anything.
// No Nexus, ImGui or windows.h dependency. Tested by tests/ScheduleChainTests.cpp.

#include <cstdint>
#include <memory>
#include <string>
#include <vector>

#include <nlohmann/json_fwd.hpp>

#include "Schedule.h"

namespace ScheduleChain
{
    constexpr size_t kMaxStages    = 20;
    constexpr int    kDefaultEvery = 15; // a first stage
    constexpr int    kDefaultTimes = 4;
    constexpr int    kMaxSpanMin   = 23 * 60 + 30; // with a start time: from the first turn to the last
    constexpr int    kLastTurnSec  = 30 * 60;      // how long the last turn waits for a click

    // Their fields in macros.json, exports and share codes: the chain's, a stage's, a stage's.
    constexpr const char* kStartField = "start";
    constexpr const char* kStageField = "stage";
    constexpr const char* kSameField  = "same_message";

    // A stage's timer: every so many minutes, so many times.
    struct Stage
    {
        bool Set      = false; // false: none, or one that couldn't be read. The box can't be opened.
        int  EveryMin = kDefaultEvery;
        int  Times    = kDefaultTimes;
        std::shared_ptr<const nlohmann::json> Extra; // a newer version's fields, written back
    };

    enum class EStart : uint8_t
    {
        None,    // the player clicks Start when it begins
        At,      // at a set time
        NotSet,  // couldn't be read: the box can't be opened until it's set again
        Unknown, // a newer version's kind: kept as it was written, the box can't be opened
    };

    struct Start
    {
        EStart          Kind    = EStart::None;
        int             At      = 19 * 60; // minutes from midnight, local time
        Schedule::EDays Days    = Schedule::EDays::Daily;
        uint8_t         DayMask = Schedule::D_All;
        std::string     UnknownKind;
        std::shared_ptr<const nlohmann::json> Extra;
    };

    // --- The saved form (untrusted) ---
    const std::vector<std::string>& StageFields();
    // The fields this build knows: only "kind" for an unknown one, whose other fields are a newer version's.
    const std::vector<std::string>& StartFields(EStart aKind);
    // Read the known fields; aProblem says whether something was wrong. Extra is left to the caller.
    Stage StageFromJson(const nlohmann::json& aJson, bool& aProblem);
    Start StartFromJson(const nlohmann::json& aJson, bool& aProblem);
    nlohmann::json ToJson(const Stage& aStage); // null when it isn't set: the field is left out
    // Null for None. NotSet is written ({"kind":"unset"}): left out, it would mean "no start time".
    nlohmann::json ToJson(const Start& aStart);

    // --- What a box runs ---
    struct Step
    {
        uint64_t Id = 0; // the stage's macro
        Stage    Time;
    };
    struct Plan
    {
        Start             Begin;
        std::vector<Step> Stages;
    };

    enum class EProblem : uint8_t { None, NoStages, TooMany, StartNotSet, StartNewer, StageNotSet, TooLong };
    // Whether a box can run it. aStage (optional): the first stage that isn't set, counted from 0.
    EProblem Check(const Plan& aPlan, size_t* aStage = nullptr);
    // Why not, in one sentence (TR). Empty for None.
    std::string Why(EProblem aProblem, size_t aStage);

    // Whether they mean the same: what isn't used doesn't count.
    bool SameStart(const Start& aA, const Start& aB);
    bool SameTimer(const Stage& aA, const Stage& aB);

    // --- The turns: each comes its own stage's minutes after the one before ---
    struct Turn
    {
        uint64_t Stage  = 0;
        int      Number = 1;   // in its stage
        double   At     = 0.0; // seconds, on whichever clock the caller uses
    };
    Turn First(const Plan& aPlan, double aStart);
    // False after the last one, and when its stage isn't in the plan any more.
    bool Next(const Plan& aPlan, const Turn& aTurn, Turn& aOut);

    // A click on Start at aClick, for an event that began at aStart: it stands in for the nearest turn
    // (exactly halfway: the later one).
    struct Joined
    {
        Turn Answers;
        bool More = false; // whether a turn follows
        Turn Coming;
    };
    Joined Join(const Plan& aPlan, double aStart, double aClick);

    int SpanMinutes(const Plan& aPlan); // from the first turn to the last
    int Total(const Plan& aPlan);       // turns in all
    // Each stage's first and last turn, in minutes from the start.
    struct Between
    {
        int From = 0;
        int To   = 0;
    };
    std::vector<Between> Times(const Plan& aPlan);

    // --- In words (TR texts, any thread) ---
    std::string StageWords(const Stage& aStage, bool aShort = false); // "every 10 minutes, 6 times"; short: "every 10 min, 6 times"
    std::string StartWords(const Start& aStart, bool a12Hours);       // "7:45 pm, Tue, Thu"; "no start time"
}
