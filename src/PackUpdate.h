// SPDX-License-Identifier: LGPL-3.0-only
#pragma once

// Updating a pack of the macro pack library without losing the player's own changes
// (docs/design.md, "Macro pack library", "Updates"). Three versions are compared: the one the
// player's folder is marked with, the new one, and the player's. Only what's ticked changes. The packs are
// untrusted inputs, read by PackLibrary::CheckFile. No Nexus or ImGui dependency. Tested by
// tests/PackUpdateTests.cpp.

#include <cstddef>
#include <cstdint>
#include <map>
#include <set>
#include <string>
#include <vector>

#include "MacroTree.h"
#include "PackLibrary.h"
#include "PackMark.h"

namespace PackUpdate
{
    // aMine's note is the pack's, as it came or with a line on top that says where it came from.
    bool SameNote(const std::string& aMine, const std::string& aPack);
    // What the player can change: lines, filters, "Send one line at random", note. A folder: its filter, and a
    // chain's note. Not: names, colours, hotkeys, favourites, link files, cooldowns, schedules.
    bool SameContent(const MacroTree::Node& aMine, const MacroTree::Node& aPack);

    // Every item below aTop by its place: for each name on the way down 'f' (folder), 'c' (chain) or 'm' (macro) and
    // the name in lower case (ASCII), '\x1f' between. aTop itself is "". A folder inside that has a mark of its own is
    // another pack, or another copy: it's left out with everything in it.
    std::map<std::string, const MacroTree::Node*> ByKey(const MacroTree::Node& aTop);

    enum class EKind : uint8_t
    {
        Updated,         // the pack changed it, you didn't
        YouChanged,      // you changed it, and the pack's is different
        New,             // new in this version
        YouDeleted,      // you deleted it (or the folder or chain it's in)
        TakenOut,        // taken out of the pack, you hadn't changed it
        TakenOutChanged, // taken out of the pack, but you changed it
        Order,           // a chain's macros come in a new order
    };

    struct Row
    {
        EKind                    Kind = EKind::Updated;
        MacroTree::ENodeType     Type = MacroTree::ENodeType::Macro;
        bool                     Chain = false; // a folder's or chain's row: its own filter and note, or Order
        std::string              Key;           // as in ByKey; "" is the pack's folder itself
        std::vector<std::string> Path;          // as shown, below the pack's folder
        uint64_t                 Mine = 0;      // the player's item, 0 when there's none
        const MacroTree::Node*   Pack = nullptr; // in the new version; null when it's taken out
        bool Ticked       = false; // change it with SetTick
        bool LinkFile     = false; // the player's is linked to a text file, which the update would write to
        bool TooDeep      = false; // its folder would be nested too deep: it can't be ticked
        // Updated, YouChanged: the pack's goes in too, when the player hadn't changed theirs. TakeSchedule never brings its
        // sound: that's TakeSound.
        bool TakeCooldown = false, TakeSchedule = false, TakeSound = false;
        bool TakesAny() const { return TakeCooldown || TakeSchedule || TakeSound; }

        bool Adds() const { return Kind == EKind::New || Kind == EKind::YouDeleted; }
        bool Removes() const { return Kind == EKind::TakenOut || Kind == EKind::TakenOutChanged; }
    };

    // One of the player's folders of the pack, or (Folder 0) a part of the pack they have no folder for.
    struct Top
    {
        uint64_t             Folder  = 0;
        MacroTree::ESection  Section = MacroTree::ESection::Library;
        int                  From    = 0;     // the version it's marked with
        bool                 HadOld  = false; // that version could be had, to compare with
        const MacroTree::Node* Pack  = nullptr; // the new version's folder; null when it has none in this section
        std::vector<Row>     Rows;            // in the pack's order, then what's taken out
    };

    struct Plan
    {
        std::string      Id;
        int              To = 0;
        PackLibrary::PackagePtr Next; // the new version: the rows point into it
        std::vector<Top> Tops;
    };

    // The versions below aTo that the player's folders of this pack have: what to compare with. The newest kMaxOldVersions,
    // since each is a download. Walks the library.
    constexpr size_t kMaxOldVersions = 10;
    std::set<int> OldVersions(const MacroTree::Tree& aTree, const std::string& aId, int aTo);

    // Every folder marked with this pack and an older version than aTo, compared with aVersions (without
    // aTo in it there's no plan). Never offers an older version. Walks the library.
    Plan Compare(const MacroTree::Tree& aTree, const std::string& aId, int aTo,
                 const std::map<int, PackLibrary::PackagePtr>& aVersions, bool aTrashOn);

    // Ticks or unticks a row as an import preview does: a folder or chain takes what's inside along (never something
    // the player changed), something added brings the folders it needs, and a folder stays while something in it stays.
    void SetTick(Top& aTop, size_t aRow, bool aOn);
    // After the library changed and aTo was made again: the ticks of aFrom, by folder and key. A row whose Kind changed
    // starts as it should.
    void KeepTicks(const Plan& aFrom, Plan& aTo);
    // Whether both say the same: the same rows and ticks for the same folders. A plan is only applied while it says what
    // was shown.
    bool SameRows(const Plan& aA, const Plan& aB);
    // The names of the ticked rows whose items are gone for good when the trash bin is off.
    std::vector<std::string> Lost(const Plan& aPlan);

    // The keys of a chain after the update, each in one of the two at least. aUseNext: the new version's order, with the
    // player's own behind the one they followed; else the player's, with a new one behind the one it follows.
    std::vector<std::string> MergeOrder(const std::vector<std::string>& aMine, const std::vector<std::string>& aNext, bool aUseNext);

    struct Done
    {
        std::vector<uint64_t> Changed; // the player's macros that have other contents now, for their open boxes: not for another sound
        size_t                Count = 0; // rows applied
        bool                  Ok = true; // false: something ticked couldn't be done (it changed since the plan was made)
    };
    // Applies the ticked rows and puts aNew on every folder of the plan. Items are found again by id. What's replaced or
    // taken out goes to the trash bin (aTrashOn), marked aWhen (MacroTree::UtcStamp). aSourceNote: the first line of a
    // note that had such a line, or "" for none.
    Done Apply(MacroTree::Tree& aTree, const Plan& aPlan, const PackMark::Mark& aNew, const std::string& aSourceNote,
               const std::string& aWhen, bool aTrashOn);
}
