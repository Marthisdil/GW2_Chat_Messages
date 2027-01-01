// SPDX-License-Identifier: LGPL-3.0-only
#pragma once

// The macro library: a tree of folders and macros (docs/design.md, "Data model").
// No Nexus or ImGui dependency, so it can be unit-tested on its own (tests/MacroTreeTests.cpp).
// Not thread-safe: only the render thread touches the tree.

#include <cstdint>
#include <ctime>
#include <memory>
#include <string>
#include <set>
#include <unordered_map>
#include <vector>

#include <nlohmann/json_fwd.hpp>

#include "Hotkey.h"
#include "PackMark.h"
#include "Schedule.h"
#include "ScheduleChain.h"

namespace MacroTree
{
    // Folders may nest this deep (root -> level 1 -> ... -> level 6). Macros can live in any folder.
    constexpr int kMaxFolderDepth = 6;
    constexpr size_t kMaxNameLength = 100; // bytes of UTF-8, same as bhm-chat-macros' title limit

    // --- Saved files (docs/design.md, "Saved files") ---
    // The format of macros.json and of exports. Raised only by a *breaking* change: one an older
    // build would read wrongly. A new field is not breaking: older builds keep fields they don't
    // know (Extra) and write them back. Every older format stays readable: FromJson reads it by
    // its number (Parser::Format), and tests/FormatTests.cpp loads a saved file of each one.
    constexpr int kFormatVersion = 4;
    // Format 2 (2026-12-16) is format 1 plus the "chains" section (docs/design.md, "Saved files"):
    // reading it needs no upgrade step. A library or export is written as format 2 only while it
    // has chains, so an older build opens it read-only instead of dropping chains too big for its
    // Extra limits; without chains it's still format 1, which every build reads and edits.
    constexpr int kFormatWithoutChains = 1;
    constexpr int kFormatWithChains    = 2;
    // Format 3 (2026-12-24) is format 2 plus the "scheduled" section (docs/design.md, "Scheduled
    // macros"), by the same rule: no upgrade step, and written only while there's something in
    // Scheduled or its part of the bin.
    constexpr int kFormatWithScheduled = 3;
    // Format 4 (2026-12-29) is format 3 plus the "schedule_chains" section (docs/design.md, "Schedule
    // chains"), by the same rule.
    constexpr int kFormatWithScheduleChains = 4;
    // Unknown fields kept per object: at most this many keys, nested this deep, with this many
    // values in all. More is dropped with a warning, so a crafted file can't make every save slow
    // or nest deep enough to overflow the stack when it's written back.
    constexpr size_t kMaxExtraKeys     = 32;
    constexpr int    kMaxExtraDepth    = 8;
    constexpr size_t kMaxExtraValues   = 256;
    constexpr size_t kMaxChannelKeyLen = 32; // an unknown channel's name, as kept
    constexpr size_t kMaxLines = 50; // lines in one macro
    constexpr size_t kMaxNoteLength = 1000; // bytes of UTF-8 in a macro's or chain's note (never sent)
    constexpr size_t kMaxNoteLines  = 10;   // lines in a note; later line breaks become spaces
    constexpr size_t kMaxPinned     = 10;   // pinned favourites, at most (the same as QuickLists::kMaxFavourites)
    constexpr size_t kMaxColourKeyLen = 24; // a folder colour's key, as kept (FolderColours.h)
    // A colour key as saved: 1 to kMaxColourKeyLen of a-z, 0-9, '_' and '-'. Anything else is
    // dropped on load with a warning (it's never drawn as text, but the file is untrusted).
    bool ValidColourKey(const std::string& aKey);
    struct Node;
    // Its colour is a key this version doesn't know (a newer version's): kept, drawn as the default.
    bool HasUnknownColour(const Node& aNode);
    // Problems listed from one file (FromJson, an import); the rest are only counted, so a crafted
    // file can't fill memory or the preview with millions of lines (SEC-022).
    constexpr size_t kMaxWarnings = 200;
    std::string MoreWarnings(size_t aCount); // "...and 12 more problems like these."
    // Tree::FromJson's "Gave new ids to N item(s)..." warning (an import gives new ids anyway).
    const char* NewIdsFormat();
    bool IsNewIdsWarning(const std::string& aWarning);

    // The id reserved for the starter library's top Examples folder (src/Examples.*), so it can be
    // found again after a rename or a language change. Nothing else can ever hold it: NewId never
    // returns it, loading keeps it only on one folder (a macro with it gets a new id), and
    // imports and copies always get new ids. Only ClaimReservedId gives it out.
    constexpr uint64_t kReservedExamplesId = 0x4558414D504C4531ull; // "EXAMPLE1"
    // The id of the Chains node, the top of the chains' own tree (docs/design.md, "Chained
    // macros"). Never handed out (NewId skips it) and never kept from a file (an item with it gets
    // a new id), so Find(kChainsNodeId) is always the Chains node and InChains can tell by it.
    constexpr uint64_t kChainsNodeId = 0x434841494E533031ull; // "CHAINS01"
    // The id of the Scheduled node, the top of the scheduled macros' own tree (docs/design.md,
    // "Scheduled macros"), by the same rules.
    constexpr uint64_t kScheduledNodeId = 0x5343484544303031ull; // "SCHED001"
    // The id of the Schedule Chains node, the top of the schedule chains' own tree (docs/design.md,
    // "Schedule chains"), by the same rules.
    constexpr uint64_t kScheduleChainsNodeId = 0x53434843484E3031ull; // "SCHCHN01"

    enum class ENodeType : uint8_t { Folder, Macro };

    enum class EChannel : uint8_t
    {
        Current, Emote, Say, Map, Party, Squad, Team, Reply, Whisper,
        Guild, Guild1, Guild2, Guild3, Guild4, Guild5, Guild6,
        Count
    };

    // Bit flags; a macro with no mode set behaves like all modes.
    enum EGameMode : uint8_t { GM_None = 0, GM_PvE = 1, GM_WvW = 2, GM_PvP = 4, GM_All = 7 };

    // Fields a file had that this build doesn't know (a newer version's), kept as they were and
    // written back on save. Shared and never changed, so copying a node or line is cheap.
    using Extra = std::shared_ptr<const nlohmann::json>;

    struct Line
    {
        EChannel    Channel        = EChannel::Current;
        std::string Message;
        std::string WhisperTo;      // Whisper only
        bool        SquadBroadcast = false; // Squad only
        // A channel this build doesn't know (from a newer version), as written in the file. Such a
        // line is kept and saved as it is, but never sent (SendPlan refuses it). Empty = Channel.
        // Picking a channel in the editor clears it.
        std::string UnknownChannel;
        MacroTree::Extra Extra;
    };

    struct Node
    {
        uint64_t    Id   = 0;
        ENodeType   Type = ENodeType::Folder;
        bool        Favourite = false; // at the top of the quick menu (QuickLists.h); only where CanBeFavourite
        // Folders: the name's colour, a FolderColours key ("blue"); empty = the default folder
        // colour. A key this version doesn't know (a newer version's) is kept and saved as it is.
        // Read and written on any node, so a newer version's macro colour isn't lost.
        std::string Colour;
        // Plain folders (not a chain, not a macro): the pack of the macro pack library it came from, or
        // null. Untrusted text, and no proof (PackMark.h). Saved as "pack". Never changed in place.
        std::shared_ptr<const PackMark::Mark> Pack;
        std::string Name;          // folder name or macro title
        Node*       Parent = nullptr;

        // Folder
        std::vector<std::unique_ptr<Node>> Children;
        bool Expanded = true;

        // Filters (folders and macros): where it's active. A folder's limit everything inside it.
        uint8_t           GameModes = GM_All;
        std::vector<int>  MapIds;

        // Macro
        std::vector<Line> Lines;
        std::string       LinkFile;
        Hotkey::Combo     Hotkey;   // empty = none
        int               CooldownSec = 0; // hotkey cooldown, 0 = off, at most Cooldown::kMaxSec
        std::string       Note;     // what it's for, shown in the editor and the quick menu; never sent.
                                    // A chain can have one too (saved as "chain_note"); a folder can't.
        // "Send one line at random": each send picks one line with text (src/RandomLine.*), saved
        // as "random_line": true (left out when off).
        bool              RandomLine = false;
        // A chain (docs/design.md, "Chained macros"): a folder-type node in the Chains tree that
        // holds macros only, in the order they're sent. Saved as "type": "chain". A chain counts
        // as a folder level, like a folder; IsFolder() is true for it. (Next to RandomLine: no
        // extra padding.)
        bool              Chain = false;
        // A schedule chain (docs/design.md, "Schedule chains"): a folder-type node in the Schedule Chains
        // tree that holds its stages, macros in the order they come. Called a series in the code, so it
        // can't be mixed up with a chain. Saved as "type": "schedule_chain". Counts as a folder level.
        bool              Series = false;
        // A stage's "Same message as the stage before": it has no lines, random line or link file of its
        // own then, and MessageOf says whose are used. Never on the first stage. Saved as "same_message".
        bool              SameMessage = false;
        // When a scheduled macro is due (docs/design.md, "Scheduled macros"): only for a macro in
        // the Scheduled tree, where it can also be not set. Saved as "schedule".
        Schedule::Setting Schedule;
        ScheduleChain::Stage Stage;       // a stage's timer and count; saved as "stage"
        ScheduleChain::Start Start;       // a schedule chain's start time; saved as "start"
        Sound::Choice        SeriesSound; // a schedule chain's sound, for all its stages; saved as "sound"

        MacroTree::Extra  Extra; // fields from a newer version (the root's: the file's own)

        bool IsFolder() const { return Type == ENodeType::Folder; }
        bool IsMacro() const  { return Type == ENodeType::Macro; }
        bool IsChain() const  { return Type == ENodeType::Folder && Chain; }
        bool IsSeries() const { return Type == ENodeType::Folder && Series; }
        bool IsPlainFolder() const { return Type == ENodeType::Folder && !Chain && !Series; }
    };

    // What a folder-type node is.
    enum class EGroup : uint8_t { Folder, Chain, Series };
    inline EGroup GroupOf(const Node& aNode)
    {
        return aNode.IsChain() ? EGroup::Chain : aNode.IsSeries() ? EGroup::Series : EGroup::Folder;
    }

    // The library's four trees (docs/design.md, "Chained macros", "Scheduled macros", "Schedule
    // chains"), told by the top node's id. Walks up at most a few levels.
    enum class ESection : uint8_t { Library, Chains, Scheduled, ScheduleChains };
    ESection SectionOf(const Node& aNode);

    // Whether a node of this kind may be a favourite, and so be pinned (docs/design.md, "Favourite chains and
    // scheduled macros"): the library's folders and macros, whole chains and schedule chains, and scheduled
    // macros. Never a chain's step, a stage, or a folder in those three sections. Everything that reads, sets
    // or shows the mark asks this.
    bool CanBeFavourite(ESection aSection, const Node& aNode);
    bool CanBeFavourite(const Node& aNode); // in one of the trees; false for their top nodes

    // --- Chained macros (docs/design.md, "Chained macros") ---
    // Whether a node is in the Chains tree (the Chains node itself, its folders, chains and their
    // macros), told by the top node's id. Walks up at most a few levels.
    bool InChains(const Node& aNode);
    // The chain a macro is in, or nullptr (a macro in the library, or not a macro).
    const Node* ChainOf(const Node& aNode);
    // What a macro loses on going into a chain: its hotkey, cooldown, favourite mark (the caller
    // unpins it: Tree::Move and the copies do), "Send one line at random" (a step sends every line)
    // and its schedule.
    void StripForChain(Node& aMacro);
    // Whether a send of this macro picks one line at random: never for a chain's step, even if
    // its RandomLine was left on somehow.
    bool SendsRandomLine(const Node& aMacro);

    // --- Scheduled macros (docs/design.md, "Scheduled macros") ---
    // Whether a node is in the Scheduled tree (the Scheduled node itself, its folders and macros).
    bool InScheduled(const Node& aNode);
    // What a macro loses on going into Scheduled: its hotkey and cooldown. "Send one line at random" and the
    // favourite mark stay.
    void StripForScheduled(Node& aMacro);

    // --- Schedule chains (docs/design.md, "Schedule chains") ---
    // Whether a node is in the Schedule Chains tree (its top node, folders, schedule chains and stages).
    bool InScheduleChains(const Node& aNode);
    // The schedule chain a stage is in, or nullptr.
    const Node* SeriesOf(const Node& aNode);
    // What a macro loses on going into a schedule chain: as into Scheduled, its favourite mark (the caller
    // unpins it) and its schedule.
    void StripForSeries(Node& aMacro);
    // The timer of a stage put at aAt in aSeries: as the stage before it, or the default.
    ScheduleChain::Stage NewStage(const Node& aSeries, size_t aAt);
    // Whose lines, link file and random line a send of aNode uses: for a stage with "Same message as
    // the stage before", the nearest earlier stage without it; else aNode itself. Ask this wherever a
    // macro's message is needed (sending, a preview, the search): such a stage has no lines of its own.
    const Node& MessageOf(const Node& aNode);
    const Node& MessageOf(const Node&& aNode) = delete; // it may give aNode back, so never one that's about to go
    // Gives such a stage the text it shows, to keep as its own (never the link file: one file, one macro).
    void OwnMessage(Node& aStage);
    // Ticks a stage whose own text is the one the stage before it shows. Never the first one.
    void FollowMessage(Node& aStage);
    // Keeps what every stage says while the stages of a schedule chain are moved, added or removed. Make it
    // before the change and call Restore after it: a stage whose text would have become another one gets
    // its text as its own, and so does a first one. Does nothing for any other node, or none.
    class KeptMessages
    {
    public:
        explicit KeptMessages(Node* aSeries);
        void Restore();

    private:
        struct Text { std::vector<Line> Lines; bool RandomLine = false; };
        Node*                              m_Series;
        std::unordered_map<uint64_t, Text> m_Texts; // per stage with the tick, by id
    };
    // What a box runs: its start time and its stages, in order.
    ScheduleChain::Plan PlanOf(const Node& aSeries);

    // For a macro put into aPlace's tree from another one: takes away what it can't have there, a
    // schedule or a stage's timer included. One going into Scheduled gets a new schedule (every 15
    // minutes), one going into a schedule chain its schedule's minutes and count, else NewStage(aAt).
    // aFrom: the tree it was in (nothing changes when it's the same one).
    void FitSection(Node& aMacro, const Node& aPlace, ESection aFrom, size_t aAt = SIZE_MAX);

    // Result of an edit. On failure, Error says why in words the user can read.
    struct Result
    {
        bool        Ok = true;
        std::string Error;
        MacroTree::Node* Target = nullptr; // the created or moved node, when there is one
        std::string      Note;             // something the user should know on success, e.g. a rename

        static Result Fail(std::string aError) { Result r; r.Ok = false; r.Error = std::move(aError); return r; }
    };

    // Where a moved node goes relative to the drop target.
    enum class EDrop : uint8_t { Before, Into, After };

    // --- Filters (docs/design.md, "Filters") ---
    // A macro is *active* when it matches where the player is. Inactive macros never fire from a
    // hotkey and are hidden from the quick menu; "Send now" in the library still works.
    // Folders have filters too, and they add up: a macro is active only where its own filter and
    // every folder above it allow (game modes: all must allow the mode; maps: every list that
    // isn't empty must have the map).
    constexpr size_t kMaxMapIds = 50;

    // The game mode of a Mumble map type (Mumble::EMapType as a number). Character select,
    // creation and redirects are GM_None. Armistice Bastion (the WvW lounge) counts as WvW.
    uint8_t GameModeOfMapType(uint32_t aMapType);

    // Where a node can be active, its own filter and its folders' together.
    struct Reach
    {
        uint8_t          Modes  = GM_All;
        bool             AnyMap = true; // no map list anywhere on the way up
        std::vector<int> Maps;          // else: the maps every list has (sorted); empty = none
        bool Never() const { return Modes == GM_None || (!AnyMap && Maps.empty()); }
    };
    Reach   ReachOf(const Node& aNode);
    // The same, from aNode up to (not counting) aStop, an ancestor of aNode (nullptr: to the top).
    Reach   ReachBelow(const Node& aNode, const Node* aStop);
    // Its own filter only: a game mode left out or a map list (a folder shows it as a tag).
    bool    HasFilter(const Node& aNode);
    // aMode: GM_PvE/GM_WvW/GM_PvP or GM_None (unknown: only what's active in every mode matches).
    // A folder is active where its own filter and the folders above it allow.
    bool    IsActive(const Node& aNode, uint8_t aMode, uint32_t aMapId);
    // Whether it can never be active: its filters and its folders' have no game mode or no map
    // in common.
    bool    NeverActive(const Node& aNode);
    // Whether two macros can ever be active at the same time (a shared hotkey is then a conflict),
    // with their folders' filters.
    bool    FiltersOverlap(const Node& aA, const Node& aB);

    const char* ChannelKey(EChannel aChannel);   // stable JSON key, e.g. "say", "guild3"
    const char* ChannelLabel(EChannel aChannel); // display name, e.g. "Say", "Guild 3"
    EChannel    ChannelFromKey(const std::string& aKey); // unknown keys -> Current

    // The field names this build reads and writes in each object of macros.json and exports (any
    // other is a newer version's: Extra). tests/SchemaTests.cpp checks docs/macros.schema.json
    // against them. Item: a folder, chain or macro.
    enum class ESavedObject : uint8_t { File, Root, Chains, Scheduled, ScheduleChains, Item, Pack, Schedule, Stage, Start, Line, TrashItem };
    std::vector<std::string> SavedFields(ESavedObject aObject);

    // One folder (with everything inside) or macro, in the macros.json format. Used by export.
    nlohmann::json NodeToJson(const Node& aNode);

    // A macro with a line for a channel this build doesn't know (it can't be sent or written as
    // text), and an item with anything from a newer version (unknown fields or such a line), for
    // a folder anywhere inside it.
    bool HasUnknownChannel(const Node& aMacro);
    bool HasNewerData(const Node& aNode);
    // The same, without what's inside it.
    bool HasNewerDataItself(const Node& aNode);

    // Times in the files are UTC, "2026-11-21T14:03:00Z". False if aText isn't one.
    std::string UtcStamp(std::time_t aWhen);
    bool        ParseUtcStamp(const std::string& aText, std::time_t& aWhen);

    // --- Trash bin (docs/design.md, "Trash bin") ---
    // A deleted folder or macro, kept until it's restored or deleted for good. Items in the bin
    // aren't in the tree, so they can't be sent, edited or triggered by a hotkey.
    struct TrashItem
    {
        std::unique_ptr<Node>    Item;      // Parent is nullptr while in the bin
        std::vector<uint64_t>    FromIds;   // the folders it was in, top level first (empty = top level)
        std::vector<std::string> FromNames; // their names, same order (to recreate them)
        size_t                   FromIndex = 0; // its place in that folder
        std::string              DeletedAt; // UTC, "2026-11-21T14:03:00Z" (UtcStamp)
        MacroTree::Extra         Extra;     // the entry's fields from a newer version
        // The tree it came from: FromIds are in that tree, and an item from any tree but the
        // library's is saved in the "trash" list of that section.
        ESection                 From = ESection::Library;
    };

    enum class ERestoreTo : uint8_t
    {
        Original,        // back into the folder (or chain) it came from (fails if that is gone)
        RecreateFolders, // recreate the missing folders (by name), and a chain's macro its chain
        TopLevel,        // at the top level: a chain or a folder of chains at the top of the Chains
                         // tree (a schedule chain of its own tree), a chain's macro and a stage at the
                         // library's top level, and anything from Scheduled at the top of Scheduled
    };

    class Tree // NOLINT(bugprone-exception-escape): SEC-030, accepted (MSVC set move allocates)
    {
    public:
        Tree();

        Node&       Root()       { return *m_Root; }
        const Node& Root() const { return *m_Root; }
        // The Chains node: the top of the chains' own tree (id kChainsNodeId, no parent). Its
        // children are folders of chains and chains; a chain's children are macros.
        Node&       Chains()       { return *m_Chains; }
        const Node& Chains() const { return *m_Chains; }
        // Whether there's anything in the Chains tree or chain items in the bin (saved only then).
        bool HasChains() const;
        // The Scheduled node: the top of the scheduled macros' own tree (id kScheduledNodeId, no
        // parent). Its children are folders and macros, like the library's.
        Node&       Scheduled()       { return *m_Scheduled; }
        const Node& Scheduled() const { return *m_Scheduled; }
        // Whether there's anything in the Scheduled tree or its part of the bin (saved only then).
        bool HasScheduled() const;
        // The Schedule Chains node: the top of the schedule chains' own tree (id
        // kScheduleChainsNodeId, no parent), drawn inside Scheduled. Its children are folders and
        // schedule chains; a schedule chain's are its stages, at most ScheduleChain::kMaxStages.
        Node&       ScheduleChains()       { return *m_ScheduleChains; }
        const Node& ScheduleChains() const { return *m_ScheduleChains; }
        // Whether there's anything in the Schedule Chains tree or its part of the bin (saved only then).
        bool HasScheduleChains() const;
        // The top node of a tree: Root(), Chains(), Scheduled() or ScheduleChains().
        Node&       Top(ESection aSection);
        const Node& Top(ESection aSection) const;

        // A node in any of the four trees (k...NodeId: their top nodes).
        Node* Find(uint64_t aId) const;

        // Folder level of a node: root = 0, its folders = 1. A macro reports its parent's level.
        static int  FolderLevel(const Node& aNode);
        // How many folder levels a subtree adds: a macro 0, an empty folder 1, a folder with a subfolder 2...
        static int  FolderHeight(const Node& aNode);
        static bool IsAncestorOf(const Node& aAncestor, const Node& aNode);
        static size_t CountDescendants(const Node& aNode, size_t* aFolders = nullptr, size_t* aMacros = nullptr);

        // aParent must be a folder (nullptr = root). In the Chains tree a folder goes into the
        // Chains node or a folder (never a chain), and a macro only into a chain. A macro added in
        // the Scheduled tree starts as "every 15 minutes". The Schedule Chains tree has the Chains
        // tree's rules, and a stage added there starts with NewStage's timer.
        Result AddFolder(Node* aParent, const std::string& aName);
        Result AddMacro(Node* aParent, const std::string& aTitle);
        // A new empty chain in aParent: the Chains node (nullptr) or a folder in the Chains tree.
        Result AddChain(Node* aParent, const std::string& aName);
        // A copy of a macro at the end of aChain: a new id, its lines, filter, note and a newer
        // version's fields, but no hotkey, cooldown, favourite mark or text file link. A name
        // taken in the chain gets " (2)" etc. (said in Result::Note). Result::Target is the copy.
        Result CopyToChain(const Node& aMacro, Node& aChain);
        // A copy of a macro (from any tree) at the end of aFolder: the Scheduled node (nullptr) or a
        // folder in the Scheduled tree. As CopyToChain, but it keeps "Send one line at random", and
        // a scheduled macro's schedule (any other starts as "every 15 minutes").
        Result CopyToScheduled(const Node& aMacro, Node* aFolder);
        // A new schedule chain in aParent: the Schedule Chains node (nullptr) or a folder there. It
        // has no stage yet.
        Result AddSeries(Node* aParent, const std::string& aName);
        // A copy of a macro (from any tree) as the last stage of aSeries. As CopyToScheduled; its timer
        // is its own (a stage), its schedule's minutes and count, or NewStage's.
        Result CopyToSeries(const Node& aMacro, Node& aSeries);
        // A stage's "Same message as the stage before". On: its own lines, random line and link file go.
        // Off: it keeps the text it showed. Fails for the first stage and for anything but a stage.
        Result SetSameMessage(Node& aStage, bool aOn);
        // "Make a chain from this folder": a new chain in aParent (the Chains node if nullptr)
        // with a copy of every macro in aFolder, in the library's order (sub-folders' macros where
        // they come, the sub-folders' filters added to the copies' own). The chain takes the
        // folder's name (" (2)" if taken), its own filter and colour. aFolder isn't changed.
        Result MakeChainFromFolder(const Node& aFolder, Node* aParent);
        // For a caller that keeps its own index of the names in aParent (import's Apply): aName must
        // already be clean (CleanName) and not taken by a sibling of this type. Skips the scan of
        // every sibling, which made adding N items to one folder cost N² (SEC-027). Still refuses
        // an empty name, a non-folder parent and a folder that would nest too deep.
        Result AddKnownFree(Node* aParent, ENodeType aType, const std::string& aName, EGroup aGroup = EGroup::Folder);
        Result Rename(Node& aNode, const std::string& aName);
        Result Delete(Node& aNode);
        // Move aNode before/after aTarget (in aTarget's folder) or into aTarget (a folder, appended).
        // A macro can move between the library, a chain and Scheduled (going into a chain it loses
        // its hotkey, cooldown, favourite mark and random line, into Scheduled all but the last, and
        // coming out gets none back; its schedule goes when it leaves Scheduled); folders and chains
        // stay in their own tree, a chain holds only macros and a macro in the Chains tree is
        // always in a chain. The same goes for schedule chains (FitSection: a stage's timer).
        Result Move(Node& aNode, Node& aTarget, EDrop aDrop);
        // Checks a move without doing it (used to show the drop indicator while dragging).
        Result CanMove(const Node& aNode, const Node& aTarget, EDrop aDrop) const;
        // Move one place up or down among its siblings. Returns false at either end.
        bool   Shift(Node& aNode, int aDelta);
        // "Move up" / "Move down" (aDelta -1 / +1): one place among its siblings, or, already first
        // (last) in a folder, out of it, just above (below) that folder. Ok with Target = aNode when
        // it moved; Ok with no Target when there's nowhere to go (first or last at the top level);
        // a failure (a name taken one folder up, say) says why.
        Result Step(Node& aNode, int aDelta);
        // Sorts a folder's children: folders first, then macros, each A-Z (case-insensitive).
        // A chain's macros keep their order (it's the order they're sent in): a chain is never
        // sorted, and a recursive sort leaves the chains inside alone.
        void   SortChildren(Node& aFolder, bool aRecursive);
        // --- Trash bin ---
        // Takes aNode out of the tree into the bin (newest first). aWhen (UtcStamp) is shown in the bin.
        Result MoveToTrash(Node& aNode, const std::string& aWhen);
        // Puts a copy of aNode into the bin and leaves aNode where it is (a pack's update is about to replace its
        // contents). A folder or chain is copied without what's in it. The copy has a new id and no hotkey, favourite
        // mark, link file or library pack's mark, so restoring it can't clash.
        Result CopyToTrash(const Node& aNode, const std::string& aWhen);
        const std::vector<TrashItem>& Trash() const { return m_Trash; }
        // Index of the bin item whose top node has this id, or -1.
        int    TrashIndexOf(uint64_t aId) const;
        // Whether the folder a bin item came from is still there (always true for the top level).
        bool   OriginalFolderExists(size_t aIndex) const;
        // "Raids > Wing 3", or "the top level".
        static std::string FromPathText(const TrashItem& aItem);
        // Puts a bin item back. A name already taken there gets " (2)" etc. (said in Result::Note).
        // Fails, leaving it in the bin, if the folder is gone (Original) or it would nest too deep.
        Result Restore(size_t aIndex, ERestoreTo aTo);
        Result DeleteFromTrash(size_t aIndex);
        void   EmptyTrash() { m_Trash.clear(); }

        // Every macro using this hotkey, in tree order (more than one = a conflict). Empty combo -> none.
        std::vector<Node*> MacrosWithHotkey(const Hotkey::Combo& aCombo) const;

        // "kind": "library" (macros.json, backups) or "export". The format written is Format().
        nlohmann::json ToJson(const char* aKind = "library") const;
        // Replaces the tree. Bad nodes are skipped, missing or duplicate ids are regenerated.
        // aWarnings collects what was fixed. Returns false (tree unchanged) if aJson isn't a tree at all.
        bool FromJson(const nlohmann::json& aJson, std::vector<std::string>* aWarnings = nullptr);

        // The format it's written in: kFormatWithScheduleChains while it has schedule chains, else
        // kFormatWithScheduled while it has scheduled macros (HasScheduled), else kFormatWithChains while it has chains (HasChains), else
        // kFormatWithoutChains (an older file is upgraded as it's read), or a newer version's
        // number. Newer: it's read-only (Storage never saves it over the file).
        int  Format() const
        {
            return m_FormatRead > kFormatVersion ? m_FormatRead
                 : HasScheduleChains() ? kFormatWithScheduleChains
                 : HasScheduled() ? kFormatWithScheduled : HasChains() ? kFormatWithChains : kFormatWithoutChains;
        }
        bool FromNewerVersion() const { return m_FormatRead > kFormatVersion; }
        // The format the file had (kFormatVersion for a new tree). Older than the format it's
        // saved in: Storage keeps a copy of that file ("macros.json.v1.bak") before it first
        // saves over it.
        int  FormatRead() const { return m_FormatRead; }
        // "saved_by" from the file: the version that wrote it (empty if it didn't say).
        const std::string& SavedBy() const { return m_SavedBy; }

        static std::string CleanName(const std::string& aName); // trims spaces, cuts to kMaxNameLength
        // A note as kept: control characters but '\n' become spaces ("\r\n" becomes "\n"), at
        // most kMaxNoteLines lines, trailing spaces and line breaks go, cut to kMaxNoteLength
        // (never inside a character).
        // aCut (optional): set to whether text was cut off (not just spaces trimmed).
        static std::string CleanNote(const std::string& aNote, bool* aCut = nullptr);

        // Copies a macro right after itself: "Name (2)" (a name already ending in " (n)" gets the
        // next free number instead), with its lines, filters, cooldown, note, schedule and a newer
        // version's fields, but no hotkey (it must stay unique), favourite mark or text file link, and a new
        // id. Result::Target is the copy. Folders are refused.
        Result Duplicate(Node& aMacro);

        // --- Pinned favourites (docs/design.md, "Favourites and recently sent") ---
        // The ids pinned to the top of the quick menu's Favourites, in the order you chose
        // (saved as the top-level "pinned" list in macros.json, never exported). A pinned id
        // that's gone, in the bin or no longer a favourite is skipped by the readers (QuickLists)
        // and left out when saving. At most kMaxPinned.
        const std::vector<uint64_t>& Pinned() const { return m_Pinned; }
        bool IsPinned(uint64_t aId) const;
        // Adds aId at the end. False (nothing changes) for 0, an id already pinned or a full list.
        bool Pin(uint64_t aId);
        // Takes aId out. False if it wasn't pinned.
        bool Unpin(uint64_t aId);
        // One place up or down (aDelta -1 / +1) among the pinned. False at either end or if not pinned.
        bool MovePinned(uint64_t aId, int aDelta);
        // Puts aId where aTargetId is (before it when moving up, after it when moving down: the
        // drop of a drag). False if either isn't pinned or they are the same.
        bool MovePinnedTo(uint64_t aId, uint64_t aTargetId);
        // Drops the ids that aren't a favourite in the tree any more (gone, in the bin, unticked).
        // Walks the library: for a click, never every frame. True if any went.
        bool PrunePinned();

        // Gives aFolder the reserved Examples id. False (and nothing changes) if aFolder isn't a
        // folder in the tree, or a folder in the tree or the bin already has it.
        bool ClaimReservedId(Node& aFolder);
        // Gives whatever holds the reserved Examples id (in the tree or the bin) an ordinary new
        // id, so it becomes an ordinary folder. False if nothing holds it.
        bool ReleaseReservedId();
        // aName + " (n)", with aName cut short (never inside a UTF-8 sequence) so all of " (n)" fits.
        // Every n gives a different name, so a loop over n always ends.
        static std::string NumberedName(const std::string& aName, int aN);

    private:
        friend class TreeCopier;
        std::unique_ptr<Node> m_Root;
        std::unique_ptr<Node> m_Chains; // the Chains node (kChainsNodeId)
        Extra                 m_ChainsExtra; // the "chains" object's own fields from a newer version
        std::unique_ptr<Node> m_Scheduled; // the Scheduled node (kScheduledNodeId)
        Extra                 m_ScheduledExtra; // the "scheduled" object's own fields from a newer version
        std::unique_ptr<Node> m_ScheduleChains; // the Schedule Chains node (kScheduleChainsNodeId)
        Extra                 m_ScheduleChainsExtra;
        std::vector<TrashItem> m_Trash;
        std::vector<uint64_t>  m_Pinned;
        Extra                  m_RootExtra; // the "root" object's own fields from a newer version
        int                    m_FormatRead = kFormatVersion;
        std::string            m_SavedBy;
        // Every id in the tree or the bin (plus some since deleted, which is harmless), filled on the
        // first NewId, so a new id is one lookup instead of a walk over the whole tree (SEC-017).
        mutable std::set<uint64_t> m_UsedIds;
        mutable bool                         m_UsedIdsReady = false;

        uint64_t NewId() const;
        bool     IdInUse(uint64_t aId) const; // in the tree or the bin
        std::string FreeName(const Node& aFolder, ENodeType aType, const std::string& aName) const;
        Result   CheckName(const Node& aParent, ENodeType aType, const std::string& aName, const Node* aIgnore) const;
        Result   Add(Node* aParent, ENodeType aType, const std::string& aName, bool aCheckName = true, EGroup aGroup = EGroup::Folder);
        // A copy of aMacro for a chain (new id, stripped, no link file), not yet in the tree.
        std::unique_ptr<Node> ChainCopy(const Node& aMacro, Node& aChain) const;
        // Whether the bin has an item from this tree.
        bool     TrashHas(ESection aSection) const;
    };

    // aNode with everything in it, the same ids too, in no library (Parent is null): for another thread to read while the
    // library changes. In one go, so for one folder or chain; a library takes TreeCopier.
    std::unique_ptr<Node> CopyOf(const Node& aNode);

    // Copies a tree a few nodes at a time, so a big library can be saved without holding up a
    // frame (docs/performance.md): the render thread copies a slice each frame, and the writer
    // thread turns the finished copy into JSON. The source must not change while a copy runs:
    // the caller cancels it (and starts again) when the library changes, since a slice already
    // copied would be out of date and the pointers kept here could dangle.
    class TreeCopier
    {
    public:
        void Start(const Tree& aSource);
        bool Busy() const { return m_Source != nullptr; }
        // Copies up to aNodes more nodes (the tree's, then the trash bin's). True when the copy
        // is complete: Take it. False while there's more to do, or when nothing was started.
        bool Step(size_t aNodes);
        // The finished copy (once Step returned true); nullptr otherwise. Ends the copy. Shared:
        // it's handed to the writer thread's jobs (a save and a backup may share one).
        std::shared_ptr<Tree> Take();
        void Cancel();

    private:
        struct Frame
        {
            const Node* Src  = nullptr;
            Node*       Dst  = nullptr;
            size_t      Next = 0; // the next child of Src to copy
        };
        const Tree*           m_Source = nullptr;
        std::shared_ptr<Tree> m_Copy;
        std::vector<Frame>    m_Stack;
        int                   m_NextTree = 0; // the trees after the library started so far
        size_t                m_TrashNext = 0;
        bool                  m_Done = false;
    };
}
