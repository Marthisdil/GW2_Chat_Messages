// SPDX-License-Identifier: LGPL-3.0-only
#pragma once

// Import and export of folders and macros (docs/design.md, "Import / export").
// No Nexus or ImGui dependency (tested by tests/ExchangeTests.cpp). Reads files with
// std::filesystem; the UI decides which paths.
//
// An import never touches the library directly: a source is first read into a Package (its own
// small tree), then BuildPlan shows what would happen (new, merged, renamed, replaced, skipped,
// too deep), and only Apply changes the library.

#include <ctime>
#include <filesystem>
#include <map>
#include <set>
#include <string>
#include <unordered_map>
#include <vector>

#include <nlohmann/json_fwd.hpp>

#include "MacroTree.h"

namespace Exchange
{
    using MacroTree::Node;
    using MacroTree::Tree;

    constexpr size_t kMaxJsonBytes   = 4 * 1024 * 1024; // an export file
    constexpr size_t kMaxTextBytes   = 256 * 1024;      // one .txt macro
    constexpr size_t kMaxFolderFiles = 2000;            // .txt files read from one folder
    constexpr size_t kMaxFolderBytes = 16 * 1024 * 1024; // their text in all (SEC-025)
    constexpr size_t kMaxImportItems = 5000;            // folders + macros in one import
    constexpr size_t kMaxListMacros  = 500;             // macros from one pasted list
    constexpr size_t kMaxListName    = 40;              // characters of a message that name its macro

    // --- Export ---------------------------------------------------------------------------------

    // The export format: the same as macros.json, with these nodes at the top level. Link files
    // are left out (they're paths on this PC), and so is the trash bin (it isn't in the tree).
    // Chains and folders of chains go into the export's "chains" section (the Chains node: all of
    // them); a chain's macro on its own is exported as an ordinary macro. Scheduled macros and their
    // folders go into its "scheduled" section, with their schedules (the Scheduled node: all of them).
    // "kind" is "export"; aFormat is the format of the library they come from (Tree::Format), so
    // items read from a newer version's file keep its number.
    // The format written is kFormatWithScheduled when it holds scheduled macros, else
    // kFormatWithChains when it holds chains, else kFormatWithoutChains, or
    // aFormat when that's a newer version's (a read-only library's own number, kept).
    nlohmann::json ExportJson(const std::vector<const Node*>& aNodes, int aFormat = MacroTree::kFormatVersion);
    std::string    ExportJsonText(const std::vector<const Node*>& aNodes, int aFormat = MacroTree::kFormatVersion); // pretty-printed
    // A macro as raw text, one line per row ("/s hi"). Not for a macro with a line for an unknown
    // channel (MacroTree::HasUnknownChannel): text has no way to write that channel.
    std::string    ExportText(const Node& aMacro);
    // A safe Windows file name from a folder or macro name, with the extension (".json", ".txt").
    std::string    FileNameFor(const std::string& aName, const std::string& aExt);
    // A folder, chain or macro as a share code (ShareCode.h, docs/design.md, "Share codes"): the
    // export's JSON on one line, without what the reader fills in by itself (ids, saved_by, kind,
    // expanded, fields at their default), hotkeys and notes. Empty if the code would be over
    // ShareCode::kMaxCodeBytes, which couldn't be pasted back.
    std::string    ShareCodeText(const Node& aNode, int aFormat = MacroTree::kFormatVersion);

    // --- A pack to share with the macro pack library (docs/design.md, "Sharing a pack") ---
    // As a share code to paste into the library's form ("" if it's over ShareCode::kMaxCodeBytes), and as a
    // file with the same in it. Left out: hotkeys, link files, favourites, ids. Notes only with aNotes, a
    // macro's without the line an import put first (HasSourceTime). A library pack's mark stays, unlike in
    // ShareCodeText: the library's reviewer sees from it that the pack was somebody's before.
    std::string LibraryCode(const Node& aNode, bool aNotes, int aFormat = MacroTree::kFormatVersion);
    std::string LibraryFileText(const Node& aNode, bool aNotes, int aFormat = MacroTree::kFormatVersion);
    // What the window tells the player about such a pack.
    struct ShareFacts
    {
        struct Note { std::string Path, Text; }; // "Chain > Macro", and the note as it would be shared
        size_t            Hotkeys = 0, Links = 0; // left out
        size_t            NamedWhispers = 0;      // lines that whisper to a written-out name (HasWrittenName)
        size_t            OwnSounds = 0;          // items whose sound is a file of the player's: the library refuses those
        std::vector<Note> Notes;                  // chains' and macros', only those with something left to share
    };
    ShareFacts FactsFor(const Node& aNode);
    // Whether a whisper's recipient has any text of its own, beside what placeholders fill in: a name.
    // The library refuses such a line (tools/pack_check/), so both ask here.
    bool HasWrittenName(const std::string& aRecipient);

    // --- Exporting a selection (the Export window's checkboxes) ---
    // The ticked folders and macros, by id (the library can change while the window is open; ids
    // of items that are gone are ignored). The same rules as the import preview: ticking or
    // unticking a folder does the same to everything inside it; ticking an item also ticks the
    // folders above it; a folder whose contents are all unticked is unticked too (an empty folder
    // keeps its own tick).
    struct Pick
    {
        std::set<uint64_t> Ids;
    };
    bool IsPicked(const Pick& aPick, const Node& aNode);
    void SetPicked(Pick& aPick, const Node& aNode, bool aOn);
    void PickAll(Pick& aPick, const Tree& aTree, bool aOn);
    // Whether a ticked folder has unticked items inside (shown as "some").
    bool IsPartlyPicked(const Pick& aPick, const Node& aFolder);
    // How many folders and macros the export would hold.
    void CountPicked(const Pick& aPick, const Tree& aTree, size_t& aFolders, size_t& aMacros);
    // The export of the ticked items, in library order, in their folders: a ticked folder holds
    // only its ticked contents. The same format as ExportJson.
    nlohmann::json ExportPickedJson(const Tree& aTree, const Pick& aPick);
    std::string    ExportPickedText(const Tree& aTree, const Pick& aPick); // pretty-printed

    // --- Reading a source -----------------------------------------------------------------------

    // The kind of source a package came from, for the line added to each imported macro's note
    // (SourceNoteLine). The readers set it; the UI sets Clipboard for pasted text.
    enum class ESource : uint8_t // keep the order of SourceSentences() in Exchange.cpp
    {
        Unknown,
        JsonFile,  // a .json file (an export from this addon)
        TextFile,  // a .txt file, or a folder of them
        Clipboard, // pasted text
        Library,   // someone's whole library (macros.json)
        BlishHud,  // Blish HUD Chat Shorts (macros.db)
        ShareCode, // a pasted share code
        PackLibrary, // the macro pack library (Get packs)
    };

    struct Package // NOLINT(bugprone-exception-escape): SEC-030, accepted (MSVC set move allocates)
    {
        Tree                     Items;   // what was read, at its top level
        std::string              Error;   // set if nothing could be read
        std::vector<std::string> Warnings;
        std::string              Source;  // what was read, for display ("Pasted text", a file name)
        bool                     NotOurFormat = false; // valid JSON, but not an export or a library
        ESource                  Kind = ESource::Unknown;
        // The text it was read from and its macro's name, when the text can also be read as a list
        // (ReadAs): one pasted text or .txt file with two or more rows that aren't blank. Else empty.
        std::string              ListText, ListName;

        bool IsListText() const { return !ListText.empty(); }
        bool Ok() const { return Error.empty(); }
    };

    // Our export format or a whole macros.json. A trash bin in it is never imported (a warning
    // says so). A library pack's mark at the file's top level ("pack") goes on the one plain folder at the
    // top of each section, over a mark that folder has; one that isn't valid is ignored.
    Package FromJsonText(const std::string& aText);
    // Raw text (one row per chat line) as one macro called aName.
    Package FromRawText(const std::string& aName, const std::string& aText);
    // --- A pasted list (docs/design.md, "Paste a list, get macros") ---
    // Raw text with one macro for each row, in the text's order. Blank rows and rows without a
    // message (only a channel command, say) are skipped. A macro is named after its message
    // (ListMacroName), with " (2)", " (3)" for names already in the list. At most kMaxListMacros:
    // a warning says how many more rows there were. Spaces at the start of a row are left out.
    // aTakeOffMarks: see TakeOffMark.
    Package FromList(const std::string& aName, const std::string& aText, bool aTakeOffMarks);
    // The row without the mark of a list item at its start: one "-", "*", bullet or en dash, or a
    // number with "." or ")", when a space follows ("3 adds left" stays whole). The spaces around
    // the mark go too. Any other row is returned as it is.
    std::string TakeOffMark(const std::string& aRow);
    // The first words of a message, at most kMaxListName characters and a name's byte limit, cut at
    // a space where there is one. Never cuts a character in two.
    std::string ListMacroName(const std::string& aMessage);
    // How to read a text that can be a list (Package::IsListText).
    struct TextAs
    {
        bool PerLine      = false; // one macro for each row, not one with all of them
        bool TakeOffMarks = true;  // with PerLine
    };
    // The text of aPkg read again that way, with aPkg's Source and Kind. aPkg must be IsListText.
    Package ReadAs(const Package& aPkg, const TextAs& aAs);

    // A share code (ShareCode::IsCode). Untrusted like any import, and read by the same code once
    // it's decoded; a hotkey in one is dropped (this addon never writes one).
    Package FromShareCode(const std::string& aText);
    // Pasted text: a share code, JSON if it looks like JSON, otherwise raw text.
    Package FromText(const std::string& aName, const std::string& aText);
    // A .json or .txt file, or a folder of .txt files (sub-folders become folders).
    Package FromPath(const std::filesystem::path& aPath);

    // --- A whole library (someone else's macros.json) -------------------------------------------
    // Read like an export (its trash bin and link files are left out), but it's put into one new
    // folder at the top level (WrapInFolder), so it never mixes into the user's own folders. Its
    // chains go into one new folder of the same name at the top of the Chains tree, and their
    // scheduled macros into one at the top of Scheduled.

    // macros.json or its backup, macros.json.bak: a .json or .bak file.
    bool    IsLibraryFileName(const std::filesystem::path& aPath);
    Package FromLibraryFile(const std::filesystem::path& aPath);
    // The suggested folder name: "From <file name>" ("From Alex" for Alex.json), or "Imported
    // library" for a file just called macros.json / macros.json.bak.
    std::string LibraryFolderName(const std::string& aSource);
    const char* LibraryFolderFallback(); // "Imported library", in the active language (TR)
    // Moves everything at the package's top level into one new folder called aName (cleaned;
    // LibraryFolderFallback() if empty). Returns that folder, or nullptr if the package is empty.
    Node* WrapInFolder(Package& aPkg, const std::string& aName);

    // --- From Blish HUD (Chat Shorts' macros.db) -------------------------------------------------
    // Read like any import (src/ChatShorts.*, src/LiteDb.*), and the UI puts the macros into one
    // new folder at the top level (WrapInFolder, named ChatShortsFolderName()), sorted A-Z.
    // aPath: the macros.db file, or the chat_shorts folder that holds it. A non-empty
    // "macros-log.db" next to it adds a warning (the newest changes may be missing).
    Package     FromChatShorts(const std::filesystem::path& aPath);
    const char* ChatShortsFolderName(); // "Imported", in the active language (TR)

    // --- Preview and import ---------------------------------------------------------------------

    // What to do when an item has the same name as one already in the target folder.
    enum class EChoice : uint8_t { Rename, Skip, Replace, Merge /* folders only */ };
    const char* ChoiceLabel(EChoice aChoice);
    // Whether Merge is a choice for this item of a package: a folder of the library or of chains
    // (not a macro, a chain, or anything in Scheduled or Schedule Chains, which are kept apart instead).
    bool CanMerge(const Node& aSrc);

    enum class EOutcome : uint8_t
    {
        New,       // added as it is
        Renamed,   // added as "Name (2)"
        Merged,    // a folder whose contents go into the existing folder of that name
        Replaced,  // the existing item's contents are replaced
        Skipped,   // left out (with everything inside)
        TooDeep,   // a folder that would be nested past level 6: left out
        Flattened, // a folder that would be too deep: left out, its contents go one level up
        NotSelected, // unticked in the preview: left out (with everything inside)
    };

    struct Options
    {
        EChoice MacroConflict  = EChoice::Rename;
        EChoice FolderConflict = EChoice::Merge;
        bool    Flatten        = false; // too-deep folders: flatten (true) or leave out (false)
        bool    KeepHotkeys    = false; // off unless ticked: an imported hotkey sends its macro on that key
        // The line put at the top of each imported macro's note (SourceNoteLine), or empty for none
        // ("Note where it came from" unticked). See NoteWithSource.
        std::string SourceNote;
        std::map<const Node*, EChoice> PerItem; // overrides, keyed by the package's node
        std::set<const Node*> Unselected;       // unticked in the preview, keyed by the package's node
    };

    // --- Choosing what to import (the preview's checkboxes) ---
    // Everything is ticked at first. Ticking or unticking a folder does the same to everything
    // inside it. Ticking a macro (or folder) also ticks the folders above it, so it has somewhere
    // to go; a folder whose contents are all unticked is unticked too (an empty folder keeps its own
    // tick). A folder that's ticked imports only its ticked contents.
    bool   IsSelected(const Options& aOptions, const Node& aNode);
    void   SetSelected(Options& aOptions, const Node& aNode, bool aOn);
    void   SelectAll(Options& aOptions, const Tree& aPackage, bool aOn);
    // Whether a folder has both ticked and unticked items inside (shown as "some").
    bool   IsPartlySelected(const Options& aOptions, const Node& aFolder);

    // Why an imported macro's hotkey is flagged in the preview.
    enum class EHotkeyRisk : uint8_t
    {
        None,
        NoModifier, // no Ctrl, Alt or Shift: it fires on a key used while playing
        Clash,      // one of the user's own hotkeys (not the macro it replaces), where both can be
                    // active (FiltersOverlap): there the key would send nothing
    };

    struct PlanItem
    {
        const Node*           Src = nullptr;  // the package's node
        EOutcome              Outcome = EOutcome::New;
        std::string           Name;           // its name after the import
        bool                  Conflict = false; // an item of that name was already there
        EChoice               Choice = EChoice::Rename; // the choice used (when Conflict)
        std::vector<PlanItem> Children;       // folders: what happens inside
        // Macros that are imported (new, renamed or replacing), for the preview's flags:
        bool        UsesRemoved = false;      // a line uses {txt} or {json}, which were removed: it isn't sent
        bool        TooLong = false;          // a line is too long for chat, whatever its placeholders become: it isn't sent
        // It has something from a newer version (MacroTree::HasNewerData; a folder: its own fields):
        // kept, but not used, and a line for an unknown channel isn't sent.
        bool        FromNewer = false;
        EHotkeyRisk HotkeyRisk = EHotkeyRisk::None; // its hotkey, whether or not Keep hotkeys is ticked
        // Replace with Keep hotkeys ticked and a risky hotkey: the macro comes without it.
        bool        HotkeyCleared = false;
        // Replace where the existing macro had a hotkey of its own, which goes.
        bool        LosesOwnHotkey = false;
        // Options::SourceNote set, and the note with that line is over the size limit: its end is cut.
        bool        NoteCut = false;
    };

    struct Plan
    {
        std::vector<PlanItem> Items;
        // The package's chains (and folders of chains): always planned into the top of the Chains
        // tree, whatever the target folder (docs/design.md, "Chained macros"). The counts below
        // include them. A chain is never merged: Merge keeps both.
        std::vector<PlanItem> ChainItems;
        // The package's scheduled macros and their folders: always planned into the top of
        // Scheduled (docs/design.md, "Scheduled macros"), and never merged either.
        std::vector<PlanItem> ScheduledItems;
        // The package's schedule chains and their folders: always planned into the top of Schedule
        // Chains (docs/design.md, "Schedule chains"), and never merged.
        std::vector<PlanItem> ScheduleChainItems;
        size_t NewFolders = 0, NewMacros = 0, Merged = 0, Renamed = 0, Replaced = 0, Skipped = 0, TooDeep = 0;
        size_t NotSelected = 0; // folders and macros unticked in the preview
        size_t Conflicts = 0;
        // Counts of the PlanItem flags above, over the macros that are imported. HotkeysNoModifier
        // and HotkeysClash count only hotkeys that aren't cleared (they come along if kept).
        size_t TooLong = 0;
        size_t UsesRemoved = 0, HotkeysNoModifier = 0, HotkeysClash = 0, HotkeysCleared = 0, OwnHotkeysLost = 0;
        size_t FromNewer = 0; // folders and macros imported with FromNewer
        size_t HotkeysChanged = 0; // replaced macros with HotkeyCleared or LosesOwnHotkey (the notice after Import)
        size_t NotesCut = 0;       // imported macros with NoteCut

        size_t Changes() const { return NewFolders + NewMacros + Replaced; }
    };

    // What reading a macro's whole message tells (PlanItem's flags of the same names). A message from a file can be
    // megabytes, and a schedule chain's stages can all repeat one, so each is read once, not in every frame (SEC-097).
    struct MessageCheck
    {
        bool UsesRemoved = false;
        bool TooLong     = false;
    };
    using MessageChecks = std::unordered_map<const Node*, MessageCheck>; // by the node that has the message (MessageOf)
    MessageChecks CheckMessages(const Tree& aPackage);

    // What importing aPackage into aTarget (a folder of aTree) would do. Changes nothing.
    // Imported macros are flagged when they use a removed placeholder ({txt}, {json}), or when their
    // hotkey has no modifier or is one aTree already uses. Replace never brings such a hotkey, even with Keep
    // hotkeys ticked (HotkeyCleared); other new macros only show the flag.
    // aChecks: CheckMessages of the same package, unchanged since. The Import window builds the plan every frame.
    Plan BuildPlan(const Tree& aTree, const Node& aTarget, const Tree& aPackage, const Options& aOptions, const MessageChecks& aChecks);
    Plan BuildPlan(const Tree& aTree, const Node& aTarget, const Tree& aPackage, const Options& aOptions); // reads the messages itself

    // --- Where it came from (the note's first line) ---
    // "Imported 2026-12-05 23:41 UTC from Blish HUD (Chat Shorts).": one sentence per kind of
    // source (TR, the active language), the time in UTC. aNow: the time of the import.
    std::string SourceNoteLine(ESource aKind, std::time_t aNow);
    // Whether a note's line is such a line: one of these sentences, in English or the active
    // language, with a "YYYY-MM-DD HH:MM UTC" time (at most kMaxSourceLineBytes). A line of the
    // user's own that only has a time in it isn't one.
    constexpr size_t kMaxSourceLineBytes = 200;
    bool IsSourceLine(const std::string& aLine);
    // Whether a time as SourceNoteLine writes it is somewhere in aLine, in whatever words: the line may be in a
    // language the addon doesn't show now (PackUpdate::SameNote).
    bool HasSourceTime(const std::string& aLine);
    // aNote with aLine at its top. A first line that IsSourceLine (an earlier import's) is replaced,
    // not kept below. Cleaned by Tree::CleanNote: past the size limit the end is cut (aCut).
    std::string NoteWithSource(const std::string& aNote, const std::string& aLine, bool* aCut = nullptr);

    // Imports by the plan (built from the same tree, target and package, unchanged since).
    // Returns the number of folders and macros added or replaced.
    size_t Apply(Tree& aTree, Node& aTarget, const Plan& aPlan, const Options& aOptions);
}
