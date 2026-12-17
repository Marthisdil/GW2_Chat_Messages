// SPDX-License-Identifier: LGPL-3.0-only
#pragma once

// Chained macros, the sending side (docs/design.md, "Chained macros"): which macro of a chain is
// the current step, and how Prev, Next, Start over and "Make this the current step" move it.
// The step is saved per chain in settings.json ("chain_positions"): the current macro's id, so a
// reorder keeps the place, and its step number, so when that macro leaves the chain (deleted,
// moved out) the step goes to the macro now in its place, or to the new last one.
// Nothing here sends: the main button sends the current macro through Ui's SendMacro, and only
// Prev, Next and Start over move the step.
// No Nexus or ImGui dependency. Tested by tests/ChainStepsTests.cpp.

#include <cstddef>
#include <cstdint>
#include <string>
#include <unordered_map>
#include <vector>

#include <nlohmann/json_fwd.hpp>

namespace ChainSteps
{
    constexpr const char* kSetting    = "chain_positions";
    constexpr size_t      kMaxEntries = 2000;  // chains kept (a hand-edited file may hold more)
    constexpr int         kMaxStep    = 100000; // a saved step beyond this is no step

    // A chain's saved place: the current macro's id and its index (0 = the first step).
    struct Pos
    {
        uint64_t Macro = 0;
        int      Step  = 0;
        bool operator==(const Pos& o) const { return Macro == o.Macro && Step == o.Step; }
        bool operator!=(const Pos& o) const { return !(*this == o); }
    };

    // The current step of a chain whose macros' ids are aSteps (in order): the saved macro's
    // index when it's still in the chain, else the saved step clamped to the chain (the macro now
    // in its place, or the last), else 0. -1 for an empty chain.
    int Resolve(const std::vector<uint64_t>& aSteps, const Pos* aSaved);

    // The place to save for step aIndex (clamped into the chain). An empty chain: {0, 0}.
    Pos At(const std::vector<uint64_t>& aSteps, int aIndex);

    bool HasPrev(int aIndex, size_t aCount);
    bool HasNext(int aIndex, size_t aCount);
    // The last step: Next is greyed and Start over shows beside it. A chain of one step is on its last.
    bool AtLast(int aIndex, size_t aCount);

    // "2/4" (the step counted from 1). "0/0" for an empty chain.
    std::string Counter(int aIndex, size_t aCount);

    // The "Chained macros: previous/next step" keybinds (Nexus InputBinds, entry.cpp): which chain
    // they move. aShown: the chains whose window is on the screen now, in the button list's order.
    // The last-used chain (aLast: the window last clicked, dragged or turned on) when it's shown,
    // else the only shown chain, else none (0): with several windows and none used yet, a key
    // press moves nothing rather than a chain the player didn't pick.
    uint64_t KeyTarget(uint64_t aLast, const std::vector<uint64_t>& aShown);

    class Positions
    {
    public:
        // An object of 16-digit hex chain id -> {"macro": 16-digit hex id, "step": number}.
        // Anything but an object is ignored; an entry with a bad id, a bad macro id or a step out
        // of range is skipped; at most kMaxEntries kept.
        void FromJson(const nlohmann::json& aJson);
        nlohmann::json ToJson() const;

        const Pos* Get(uint64_t aChain) const;
        // True when it changed.
        bool Set(uint64_t aChain, const Pos& aPos);
        bool Remove(uint64_t aChain);
        size_t Size() const { return m_Map.size(); }
        std::vector<uint64_t> Chains() const; // the chains with a saved place, in no set order

        // Counts the changes.
        uint64_t Gen() const { return m_Gen; }

    private:
        std::unordered_map<uint64_t, Pos> m_Map;
        uint64_t                          m_Gen = 1;
    };

    // What to do with a saved entry after the library changed.
    enum class EFix
    {
        Keep,   // unchanged
        Update, // the chain is there: save Pos (its macro left; the step is the one now in its place)
        Drop,   // the chain is gone for good (not in the library, not in the trash bin)
    };

    struct Fix
    {
        EFix Act = EFix::Keep;
        Pos  To;
    };

    // aSteps: the chain's macros (nullptr: the chain isn't in the Chains tree). aInTrash: the
    // chain is in the trash bin (its entry is kept as it is, so restoring it brings the step back).
    // An empty chain keeps its entry as it is too.
    Fix Check(const std::vector<uint64_t>* aSteps, bool aInTrash, const Pos& aSaved);
}
