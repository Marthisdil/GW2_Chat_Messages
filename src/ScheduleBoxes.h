// SPDX-License-Identifier: LGPL-3.0-only
#pragma once

// The boxes of scheduled macros (docs/design.md, "Scheduled macros") and of schedule chains ("Schedule
// chains": one box follows an event made of stages; a "series" in the code): which are open, when each
// one's turns are, the state it's in, what its buttons do, what goes into the send log, and how
// the open ones are saved ("scheduled_boxes" and "schedule_chain_boxes" in settings.json, untrusted inputs). Also where each
// box was last left, for the next time it opens ("scheduled_box_places", untrusted too).
//
// NOTHING HERE SENDS. The list only says what a box offers; Ui.cpp sends when the player clicks,
// then reports it with SendStarted and SendEnded. A turn is used up only by SendEnded(sent), Skip,
// or by passing unanswered (missed).
//
// Time comes in from outside (Now, and the zone's offset), so the tests can set any date:
//  - turns with hours or a set time are moments (UTC) worked out from the player's local time;
//  - turns without hours are counted on a steady clock from the click on Start, which the PC's
//    clock doesn't affect.
// A schedule chain's run is only its current turn (ScheduleChain::Turn) and the stages as they are now, so an edit,
// Go to stage and a restart all go on from that turn.
// No Nexus, ImGui or windows.h dependency. Tested by tests/ScheduleBoxesTests.cpp
// and tests/SeriesBoxesTests.cpp.

#include <cstddef>
#include <cstdint>
#include <functional>
#include <string>
#include <utility>
#include <vector>

#include <nlohmann/json_fwd.hpp>

#include "QuickWindow.h"
#include "Schedule.h"
#include "ScheduleChain.h"

namespace ScheduleBoxes
{
    using QuickWindow::Spot;
    using QuickWindow::Vec;

    constexpr const char* kSetting       = "scheduled_boxes";      // the open boxes
    constexpr const char* kSeriesSetting = "schedule_chain_boxes"; // the open boxes of schedule chains
    constexpr const char* kPlacesSetting = "scheduled_box_places"; // where boxes were left, open or not

    constexpr size_t kMaxBoxes     = 50;      // together with the on-screen buttons (OnScreenButtons::kMaxButtons)
    constexpr size_t kMaxPlaces    = 500;     // remembered places; past that the first one goes (moved this session: last)
    constexpr int    kLastTurnSec  = 30 * 60; // a due turn with no next one waits this long
    constexpr int    kJitterSec    = 5;       // the clock set back by less than this undoes nothing
    constexpr int    kMaxDaysAhead = 366;     // Skip before Start goes no further than this
    constexpr double kSettleSec    = 0.5;     // a press counts only on buttons that haven't changed for this long
    constexpr double kPulseSec     = 5.0;     // the border's pulse when a box becomes ready or due
    constexpr int    kMaxTurnCount = 100000;  // a saved turn count beyond this is none

    // --- Local time ---------------------------------------------------------------------------
    // A day is counted from 1970-01-01 (day 0, a Thursday), a moment in seconds from its start, UTC.

    // Seconds to add to UTC for local time, at a moment.
    using OffsetFn = std::function<int64_t(int64_t)>;

    int64_t DayOf(int aYear, int aMonth, int aDay);
    void    DateOf(int64_t aDay, int& aYear, int& aMonth, int& aDayOfMonth);
    int     WeekdayOf(int64_t aDay); // 0 = Monday
    // The moment local time aMinute (it may be past midnight: 1440 and up) of aDay comes. A time the
    // clocks skip moves on by as much as they do (an hour); one that comes twice is the first.
    int64_t MomentOf(int64_t aDay, int aMinute, const OffsetFn& aOffset);

    struct Now
    {
        int64_t Utc    = 0;   // the PC's clock
        double  Steady = 0.0; // seconds on a clock nobody can set
    };

    // The hours of one day's run, or a set time (Start, with kLastTurnSec to answer it).
    struct Window
    {
        int64_t Start = 0;
        int64_t End   = 0;
        std::vector<int64_t> Marks; // every turn within the hours, both ends included, in order
    };
    Window WindowOf(const Schedule::Setting& aSetting, int64_t aDay, const OffsetFn& aOffset);

    // --- A box ----------------------------------------------------------------------------------

    enum class EState
    {
        Before,  // the hours or the set time haven't come
        Ready,   // Start can be clicked
        Waiting, // for the next turn
        Due,     // Send can be clicked
    };

    struct Box
    {
        uint64_t Id = 0; // the macro's, or the schedule chain's
        bool     Series = false; // a schedule chain's: Plan and At count, Times isn't used
        // Saved.
        Spot     Place;
        bool     Locked       = false;
        bool     HideUntilDue = false;
        int64_t  Day   = 0;     // the day its hours or set time are for (the day they begin on)
        bool     Begun = false; // Start was sent (never for a set time)
        int      Turns = 0;     // of this run, used up: sent, skipped or missed; Start is the first
        // Not saved.
        Schedule::Setting Times;                // as the box counts them
        ScheduleChain::Plan Plan;               // Series: the start and the stages as they are now
        ScheduleChain::Turn At;                 // Series: Waiting, Due: the turn (At.At is Turn); Ready while it's sent: the one Start stands in for
        EState   State        = EState::Before;
        double   Turn         = 0.0;            // Waiting, Due: the turn's time (UTC, or steady without hours)
        bool     Busy         = false;          // its macro is being sent, or waits for the player to finish typing
        int      Done         = 0;              // without hours: the turns of the run that just ended
        bool     Alert        = false;          // became ready or due: pulse and sound, once it's seen
        bool     SkippedAhead = false;          // Day was moved on with Skip
        int64_t  DoneDay      = -1;             // the last day that's over
        Now      Clicked;                       // when the send under way was clicked
        double   RunStart     = 0.0;            // steady: the click on Start
        Window   Hours;                         // Day's
        int64_t  OffsetStart = 0, OffsetEnd = 0; // the zone's, when Hours was worked out
        unsigned Answered = 0;                   // turns and runs that were offered (Ready, Due), then sent, skipped or missed
    };

    bool CanSend(const Box& aBox); // the main button does something: Ready or Due, and not being sent
    bool HasSkip(const Box& aBox); // Skip is there (nothing to skip to: before Start for Once or without hours)
    bool CanSkip(const Box& aBox); // ... and its macro isn't being sent
    // A turn, or a run whose hours or start time have begun, waits for the player. Without hours or a start time
    // a box is Ready whenever it isn't running, so that isn't one.
    bool Awaits(const Box& aBox);
    // Whether a box that's hidden until due shows now.
    bool ShowsNow(const Box& aBox);
    // The turn in its title ("3/10"), 0 when the schedule has no "at most N times", and for a schedule chain before Start.
    int  TurnShown(const Box& aBox);
    int  TurnsOf(const Box& aBox); // the 10 in it: a schedule chain's are its current stage's
    bool Dated(const Box& aBox);   // its turns are moments: it has hours, a set time or a start time
    // A schedule chain's: the stage (its macro's id) the main button sends, or while it waits, the coming turn's. 0 for a
    // scheduled macro. Before its time, the first stage; at Ready, the one a click at aNow stands in for.
    uint64_t StageNow(const Box& aBox, const Now& aNow);

    // --- What happened, for the send log ----------------------------------------------------------

    enum class EEvent { Skipped, Missed, Cancelled };
    enum class EWhy
    {
        Turn,        // a turn (its time)
        Run,         // a whole run before its Start (its start)
        WhileClosed, // a Once whose time passed while the game was closed
        ByUser,      // Cancel
        AllByUser,   // Cancel all
        Changed,     // the schedule was edited
        Gone,        // the macro left Scheduled, or the schedule chain was deleted
    };

    struct Event
    {
        uint64_t Id     = 0;
        bool     Series = false;
        uint64_t Stage  = 0; // Series: the turn's stage, 0: the whole run
        EEvent   Kind  = EEvent::Missed;
        EWhy     Why   = EWhy::Turn;
        unsigned Count = 1;  // this many turns in a row (the time is the last one's)
        int64_t  Day   = 0;  // the turn's or run's local day and minute
        int      Minute = 0;
        int      Until  = -1; // Run with hours: the minute they end
        int64_t  Today  = 0;  // the local day it happened
    };
    std::string Detail(const Event& aEvent, bool a12Hours); // one sentence (TR)

    // --- The open boxes -----------------------------------------------------------------------------

    enum class EOpen
    {
        Opened,
        Already, // it's open: the caller points it out
        NotSet,  // no schedule, or a newer version's
        Full,    // no room
    };

    // The schedule chain's start and stages, or null when it isn't one (any more).
    using PlanFn = std::function<const ScheduleChain::Plan*(uint64_t)>;

    class List
    {
    public:
        explicit List(OffsetFn aOffset) : m_Offset(std::move(aOffset)) {}

        // aSetting of a macro in Scheduled, or null when aId isn't one (any more).
        using LookupFn = std::function<const Schedule::Setting*(uint64_t)>;

        // The saved boxes (untrusted): entries that aren't objects, have no valid id, repeat one, whose
        // macro isn't in Scheduled with a schedule, or come after kMaxBoxes are skipped, and any
        // other field that's wrong is as if it weren't there. Nothing starts or sends: a run that
        // had begun goes on, turns that passed are left out, a Once whose time passed is closed.
        void FromJson(const nlohmann::json& aJson, const LookupFn& aLookup, const Now& aNow);
        nlohmann::json ToJson() const;
        // The same for schedule chains' boxes: read after FromJson, neither touches the other's. A run that had begun
        // goes on at its next turn still to come, if the saved turn can be right: its stage is in the chain, its number
        // is one of the stage's, and its moment isn't further off than a turn can be.
        void SeriesFromJson(const nlohmann::json& aJson, const PlanFn& aPlans, const Now& aNow);
        nlohmann::json SeriesToJson() const;

        // The remembered places: an object, a macro's id (16 hex digits) -> its place. A wrong entry
        // is skipped; a place opens nothing.
        void PlacesFromJson(const nlohmann::json& aJson);
        nlohmann::json PlacesToJson() const;

        const std::vector<Box>& Boxes() const { return m_Boxes; }
        const Box* Find(uint64_t aId) const;
        bool Empty() const { return m_Boxes.empty(); }

        // aOthers: how many of the kMaxBoxes places are taken by on-screen buttons.
        EOpen Open(uint64_t aId, const Schedule::Setting& aSetting, const Now& aNow, size_t aOthers);
        // A schedule chain's box. NotSet: the chain can't be run (ScheduleChain::Check says why).
        EOpen OpenSeries(uint64_t aId, const ScheduleChain::Plan& aPlan, const Now& aNow, size_t aOthers);
        // The first turn of that stage is due now, and the later ones follow from it: for an event that begins late or
        // early. It never sends. False (and nothing changes) while its message is being sent or for an unknown stage.
        bool  GoToStage(uint64_t aId, uint64_t aStage, const Now& aNow);
        void  Cancel(uint64_t aId, EWhy aWhy, const Now& aNow);
        void  CancelAll(const Now& aNow);
        void  Skip(uint64_t aId, const Now& aNow); // nothing unless CanSkip

        // The player clicked and the macro was started (or is held until chat closes); then how it
        // ended. Only aSent uses the turn up. SendEnded without a SendStarted does nothing.
        void SendStarted(uint64_t aId, const Now& aNow); // nothing unless CanSend
        void SendEnded(uint64_t aId, bool aSent, const Now& aNow);

        // Once a second: turns that came, passed or are over.
        void Tick(const Now& aNow);
        // After a library change: closes the boxes of macros that are gone, and starts a box again
        // whose schedule changed.
        void Sync(const LookupFn& aLookup, const Now& aNow);
        // The same for schedule chains: the run goes on with the stages as they are now, and is over only when the current
        // stage's timer or count changed, it's gone, or the start changed.
        void SyncSeries(const PlanFn& aPlans, const Now& aNow);
        // As just opened, in its place: its macro has other messages now (a pack's update). A send under way
        // doesn't count for the new run. Says nothing in the events. Nothing without a box or a schedule.
        void Restart(uint64_t aId, const Schedule::Setting& aSetting, const Now& aNow);

        // The player dragged it there: remembered for the next time it opens too.
        void SetPlace(uint64_t aId, const Spot& aPlace);
        // A free place picked for it: kept while it's open, never remembered (another box may be there next time).
        void SetFirstPlace(uint64_t aId, const Spot& aPlace);
        // For the next time only: a box that closed while it was dragged.
        void RememberPlace(uint64_t aId, const Spot& aPlace);
        void SetLocked(uint64_t aId, bool aOn);
        void SetHideUntilDue(uint64_t aId, bool aOn);
        void ClearAlert(uint64_t aId); // it was seen

        std::vector<Event> TakeEvents(); // oldest first
        bool     TakeUnsaved();          // something saved changed since the last call
        bool     TakePlacesUnsaved();    // the same for the remembered places
        uint64_t Gen() const { return m_Gen; } // changes with every change but a passing second

        // The local day at a moment.
        int64_t DayAt(int64_t aUtc) const;
        int     MinuteAt(int64_t aUtc) const; // the local time then, in minutes from midnight
        int     LastTurnMinute(const Box& aBox) const; // a schedule chain's with a start time: when its last turn comes
        // A box's turn (Waiting, Due) or its start (Before) as local time.
        void LocalTurn(const Box& aBox, const Now& aNow, int64_t& aDay, int& aMinute) const;

    private:
        Box* FindMutable(uint64_t aId);
        void Changed(bool aSaved = true);
        double Clock(const Box& aBox, const Now& aNow) const; // the clock its turns are on
        Window HoursOf(const Box& aBox, int64_t aDay) const;  // a schedule chain's: from its start to its last turn's end
        bool Allowed(const Box& aBox, int64_t aDay) const;
        bool Over(const Box& aBox, const Window& aWindow, int64_t aUtc) const;
        // The first allowed day after aAfter whose hours or set time aren't over.
        int64_t NextDay(const Box& aBox, int64_t aAfter, const Now& aNow) const;
        void SetDay(Box& aBox, int64_t aDay);
        void Begin(Box& aBox, const Now& aNow); // as just opened
        bool NextTurn(const Box& aBox, double aAfter, double& aOut) const;
        // aEnd: when it was answered, skipped or missed (a schedule chain's next start comes after it).
        bool UseTurn(Box& aBox, const Now& aNow, int64_t aEnd); // false: the box closed
        bool RunOver(Box& aBox, const Now& aNow, int64_t aEnd); // false: the box closed
        bool SeriesOver(Box& aBox, const Now& aNow, int64_t aEnd);
        void SetTurn(Box& aBox, const ScheduleChain::Turn& aTurn);
        bool FollowClock(Box& aBox, const Now& aNow, bool aSetBack); // false: the box closed
        bool Step(Box& aBox, const Now& aNow);     // false: the box closed
        void AddTurnEvent(const Box& aBox, EEvent aKind, const Now& aNow);
        void AddRunEvent(const Box& aBox, EEvent aKind, const Now& aNow);
        void AddBoxEvent(const Box& aBox, EEvent aKind, EWhy aWhy, const Now& aNow);
        void Add(Event aEvent);
        void Erase(uint64_t aId);

        OffsetFn           m_Offset;
        std::vector<Box>   m_Boxes;
        std::vector<Event> m_Events;
        uint64_t           m_Gen     = 1;
        bool               m_Unsaved = false;
        std::vector<std::pair<uint64_t, Spot>> m_Places; // as read (by id), then those moved since
        bool               m_PlacesUnsaved = false;
        int64_t            m_LastUtc = 0;
        bool               m_Ticked  = false;
    };

    // --- Texts (TR, any thread) -------------------------------------------------------------------

    // The line that says when: "Starts 7:30 pm, every 15 min", "Until 10:00 pm, every 15 min",
    // "next in 14:58", "due 7:45 pm", "Done: 10 of 10".
    std::string When(const List& aList, const Box& aBox, const Now& aNow, bool a12Hours);
    int64_t     SecondsLeft(const Box& aBox, const Now& aNow); // Waiting: until the coming turn
    std::string Countdown(int64_t aSeconds); // "14:58", "1:04:58"
    std::string ShortCountdown(int64_t aSeconds); // for a small square: "2:14", from an hour up "1 h" (whole hours that are left)
    // A schedule chain's stages with their times in this run, for the tooltip.
    enum class EStageTime
    {
        Clock,      // From and To: local time, minutes from midnight
        AfterStart, // no start time, not begun: minutes after the click on Start
        Over,       // before the current stage of a run that began: no times
    };
    struct StageTime
    {
        uint64_t   Id   = 0;
        bool       Here = false; // the stage StageNow says
        EStageTime Kind = EStageTime::Clock;
        int        From = 0;
        int        To   = 0;
    };
    std::vector<StageTime> StageTimes(const List& aList, const Box& aBox, const Now& aNow);
    // The main button's word (a TX text): Start, Send, and with aForce Force Start, Force Send.
    const char* ButtonWord(const Box& aBox, bool aForce);

    // --- Clicks ------------------------------------------------------------------------------------

    // A box changes by itself, so a click only counts when the box's buttons were already there,
    // the same and in the same place, for kSettleSec before the press (and still are at the
    // release). The press must also have started on the button: OnScreenButtons::PressStartedIn.
    class PressGuard
    {
    public:
        // Each frame the box is drawn: aLook tells its buttons apart (what they say and do).
        void Drawn(uint64_t aLook, Vec aPos, Vec aSize, double aNow);
        void NotDrawn() { m_Drawn = false; }
        bool Counts(double aPressedAt) const { return m_Drawn && aPressedAt - m_Since >= kSettleSec; }

    private:
        bool     m_Drawn = false;
        uint64_t m_Look  = 0;
        Vec      m_Pos, m_Size;
        double   m_Since = 0.0;
    };
}
