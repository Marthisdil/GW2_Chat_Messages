// SPDX-License-Identifier: LGPL-3.0-only
#pragma once

// The macro pack library's list (docs/design.md, "Macro pack library"): reading it, the search, the
// filters and the order, the addresses built from it, and checking a downloaded pack. The list and
// the packs are untrusted inputs: every text is cleaned and capped, a bad entry is left out alone,
// and an address in the list is never used. No Nexus or ImGui dependency. Tested by
// tests/PackLibraryTests.cpp. src/PackFetch.* downloads and calls it, on its own thread.

#include <cstddef>
#include <cstdint>
#include <ctime>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <unordered_map>
#include <vector>

#include <nlohmann/json_fwd.hpp>

#include "Exchange.h"
#include "MacroTree.h"

namespace PackLibrary
{
    constexpr int    kListFormat    = 1;
    constexpr size_t kMaxListBytes  = 8 * 1024 * 1024; // packs.json, and ratings.json
    constexpr size_t kMaxPacks      = 5000;
    constexpr size_t kMaxPackBytes  = 1024 * 1024;     // one pack's file
    constexpr size_t kMaxNamesBytes = 64 * 1024;       // of one pack (the library allows 32 KB, counted its own way)
    constexpr size_t kMaxTags       = 15;
    constexpr size_t kMaxMaps       = 300;

    enum class EKind : uint8_t { Folder, Chain, Macro };

    // A folder, chain or macro in a pack, in the pack's order; Level is 0 at the top of its section.
    struct Name
    {
        std::string         Text;
        EKind               Kind = EKind::Macro;
        uint8_t             Level = 0;
        MacroTree::ESection Section = MacroTree::ESection::Library;
    };

    struct MapRef
    {
        uint32_t    Id = 0;
        std::string Name; // English; may be empty
    };

    struct Pack // NOLINT(bugprone-exception-escape): plain data
    {
        std::string Id, Name, Description, Type, Language, Author, Sha256, MinAddon; // Type, Language: a known key
        std::vector<std::string> Tags;
        int         Version = 0;
        int         ExportFormat = 0;
        size_t      Size = 0; // of its file, in bytes
        size_t      Folders = 0, Chains = 0, Macros = 0; // counted from Names
        size_t      Downloads = 0; // all versions together
        size_t      Votes = 0, Comments = 0;    // Votes 0: not rated, and the other three are 0 too
        double      Average = 0.0, Score = 0.0; // 1 to 5; Score is for the order (ESort::Best)
        std::time_t Added = 0, Updated = 0; // 0: not known
        bool        Official = false;
        bool        MachineTranslated = false;
        bool        NeedsAdvanced = false;
        std::vector<MapRef>      Maps;
        std::vector<PackLibrary::Name> Names;
    };

    struct List
    {
        std::time_t       Updated = 0;
        std::vector<Pack> Packs;
        size_t            LeftOut = 0; // entries that couldn't be used
        std::string       Error;       // why there's no list, for the player
    };

    // packs.json and ratings.json. aRatings may be empty or unreadable: every download count is then
    // 0 and no pack is rated. A pack with a wrong number in its rating counts as not rated, alone. Never throws.
    List ReadList(const std::string& aPacks, const std::string& aRatings);

    // The library's fixed keys, in the order to show them, and their English names (TX: look them up
    // with Localization). A key this version doesn't know is "Other".
    const std::vector<std::string>& TypeKeys();
    const std::vector<std::string>& LanguageKeys();
    const char* TypeName(const std::string& aKey);
    const char* LanguageName(const std::string& aKey);

    // Whether the pack needs a newer addon than aVersion (CHATMSG_VER_TEXT): by its export format, or by
    // min_addon, which the library sets for packs with scheduled macros.
    bool NeedsNewerAddon(const Pack& aPack, const std::string& aVersion);

    // Built from a checked id and version only; "" when either isn't valid.
    std::string FileUrl(const std::string& aId, int aVersion);
    std::string ReportUrl(const std::string& aId); // the form to report a pack, with its id filled in
    std::string RateUrl(const std::string& aId, int aStars); // the form to rate it, with both filled in; aStars 1 to 5
    std::string CommentsUrl(const std::string& aId); // its ratings with a comment, by the label the library gives them

    // --- A downloaded pack ---

    using PackagePtr = std::shared_ptr<const Exchange::Package>;

    // The one top folder of a section, or null.
    const MacroTree::Node* TopFolder(const Exchange::Package& aPack, MacroTree::ESection aSection);

    // Reads a downloaded file into aOut. "", or why it's refused, for the player (aOut is then empty).
    // aSize 0 and aSha256 "": an old version, which the list has neither for. A mark in the file must
    // be this id and version; a file without one is taken (version 1 of our own packs).
    std::string CheckFile(const std::string& aText, const std::string& aId, int aVersion, size_t aSize,
                          const std::string& aSha256, Exchange::Package& aOut);

    // The newest version of aPack, ready for the import preview: its top folders get the mark, with
    // the list's names (version 1 of our own packs has no mark in its file). Takes the file over: nobody
    // else may be reading it. Null: a package with an Error.
    Exchange::Package ForImport(PackagePtr aNewest, const Pack& aPack);

    // --- Search, filters and order (the same rules as the library's website, site/search.js) ---

    enum class ESort : uint8_t { Downloads, Newest, Name, Best }; // equal ones go A-Z; Best: by Score, unrated ones last

    // Where a search was found, the best reasons first. Never the pack's name: that's on the row anyway.
    enum class EWhy : uint8_t { Map, Chain, Macro, Folder, Tag, Author, Type, Description };
    struct Why
    {
        EWhy        Kind;
        std::string Text; // as shown, not folded
    };
    constexpr size_t kMaxReasons = 3;

    using LocalMaps = std::unordered_map<uint32_t, std::string>; // map names in the addon's language

    // Each pack's texts, folded once (Search::Fold), and the A-Z order. Build is slow for a long list:
    // it runs on the download thread. SetLocal adds the map and type names in the addon's language, on
    // the render thread, only when they or the language changed. Both take the list Find is given.
    class Index
    {
    public:
        void Build(const List& aList);
        void SetLocal(const List& aList, const LocalMaps& aMaps);

    private:
        friend struct Finder;
        struct Part // one text: its place in Texts::All, up to the next part
        {
            EWhy     Kind;
            uint32_t From;
            uint32_t Source; // which map, name or tag of the pack, or which of Shown
        };
        struct Texts
        {
            std::string              All;   // folded, joined by '\x1f' (a search can't hold it)
            std::vector<Part>        Parts; // in the order of EWhy
            std::vector<std::string> Shown; // only for the addon's language: what's in no pack
        };
        struct Entry
        {
            std::string Name; // folded
            size_t      Rank = 0; // its place A-Z
            Texts       Own, Local;
        };
        std::vector<Entry> m_Entries; // one per pack of the list
    };

    struct Filter
    {
        std::string Query, Type, Language; // Type, Language: a key, or "" for all
        uint32_t    MapId = 0;             // "Only for the map I'm on"; 0: off
        const std::map<std::string, int>* Mine = nullptr; // "Only my packs": pack id -> the oldest version they have
        const std::map<std::string, int>* NotMine = nullptr; // "Only packs I don't have": the same packs, left out
        ESort       Sort = ESort::Downloads;
    };

    struct Row
    {
        size_t           Pack = 0; // in List::Packs
        std::vector<Why> Reasons;  // at most kMaxReasons; none without a search, or when the name has it all
    };

    // Every word of the query must be somewhere in the pack, in any order; case and accents don't
    // matter. With Mine, packs with a newer version come first.
    std::vector<Row> Find(const List& aList, const Index& aIndex, const Filter& aFilter);

    bool IsNew(const Pack& aPack, std::time_t aNow); // added in the last 30 days

    // --- A pack's names as a tree whose folders and chains open and close ---

    struct NameRow
    {
        size_t Name = 0;        // in Pack::Names
        bool   Heading = false; // the line "Chains" or "Scheduled" above that name, not the name itself
    };
    // One mark per name. At first the top folders are open, and the first chain with the folders it's in.
    std::vector<char> OpenAtFirst(const std::vector<Name>& aNames);
    std::vector<NameRow> NameRows(const std::vector<Name>& aNames, const std::vector<char>& aOpen);

    // --- What the window remembers (settings.json) ---

    // {"type": "", "language": "", "sort": "downloads", "not_connected": [], "my_ratings": {}}, all optional.
    constexpr const char* kSetting = "packs";
    struct Settings // NOLINT(bugprone-exception-escape): SEC-030, accepted (MSVC map move allocates)
    {
        std::string                Type;     // a known key, or "" for all
        std::optional<std::string> Language; // the same; not set: never chosen
        ESort                      Sort = ESort::Downloads;
        // The folders the player said No to ("Your folder looks like this pack"), each for one pack, the last one last.
        struct Folder { uint64_t Id = 0; std::string Pack; };
        std::vector<Folder>        NotConnected;
        // The stars the player clicked, 1 to 5 by pack id. Whether they sent GitHub's form isn't known here.
        std::map<std::string, int> MyRatings;
    };
    constexpr size_t kMaxNotConnected = 200;
    constexpr size_t kMaxMyRatings    = 500;
    bool SetMyRating(Settings& aSettings, const std::string& aPack, int aStars); // false: not valid, or full
    void DontConnect(Settings& aSettings, uint64_t aFolder, const std::string& aPack);  // the oldest ones go when it's full
    void ConnectAgain(Settings& aSettings, uint64_t aFolder, const std::string& aPack); // takes it back
    bool IsNotConnected(const Settings& aSettings, uint64_t aFolder, const std::string& aPack);
    void ForgetGoneFolders(Settings& aSettings, const MacroTree::Tree& aTree); // before saving; walks the library
    Settings SettingsFromJson(const nlohmann::json& aSettings); // the whole of settings.json; never throws
    nlohmann::json ToJson(const Settings& aSettings);
    // The language to show: the chosen one, else the addon's if the library has it, with its region ("pt-br") or
    // without ("zh-tw" is "zh"), else English.
    std::string LanguageFor(const std::optional<std::string>& aChosen, const std::string& aAddonLanguage);

    // --- The packs the player has: their marked folders, wherever they are but the trash bin ---

    struct OwnedPack
    {
        uint64_t    FolderId = 0; // the first one found: Library, Chains, Scheduled, from the top
        int         Version = 0;  // the oldest of all its folders
        std::string Name, Author; // from that folder's mark; may be empty
    };
    using Owned = std::map<std::string, OwnedPack>; // by pack id

    Owned OwnedIn(const MacroTree::Tree& aTree); // walks the whole library: keep the result
    std::map<std::string, int> VersionsOf(const Owned& aOwned); // for Filter::Mine
    // The ids of those the list doesn't have, whose name, author or id has every word of the search.
    std::vector<std::string> NotListed(const List& aList, const Owned& aOwned, const std::string& aQuery);
}
