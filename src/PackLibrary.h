// SPDX-License-Identifier: LGPL-3.0-only
#pragma once

// The macro pack library's list (docs/design.md, "Macro pack library"): reading it and the addresses
// built from it. The list is an untrusted input: every text is cleaned and capped, a bad entry is
// left out alone, and an address in it is never used. No Nexus or ImGui dependency. Tested by
// tests/PackLibraryTests.cpp. src/PackFetch.* downloads and calls it, on its own thread.

#include <cstddef>
#include <cstdint>
#include <ctime>
#include <string>
#include <vector>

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
    // 0. Never throws.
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
}
