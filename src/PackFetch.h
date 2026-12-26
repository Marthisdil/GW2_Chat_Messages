// SPDX-License-Identifier: LGPL-3.0-only
#pragma once

// The macro pack library's downloads (docs/design.md, "Macro pack library", "Rules for the window"):
// the list, and one pack at a time, on a thread of its own that starts with the first ask. Reading
// the list, making its search index, hashing and reading a pack all happen on that thread, and
// no lock is held meanwhile, so the render thread only asks and takes finished answers. Online only
// when asked, and only at the addresses built in here and in PackLibrary::FileUrl.
// No Nexus or ImGui dependency. Tested by tests/PackFetchTests.cpp, with a made-up getter.

#include <cstdint>
#include <functional>
#include <map>
#include <memory>
#include <optional>
#include <set>
#include <string>

#include "Http.h"
#include "PackLibrary.h"

namespace PackFetch
{
    using PackLibrary::PackagePtr;

    struct ListAnswer // List and Index, or Error
    {
        std::shared_ptr<const PackLibrary::List> List;
        std::shared_ptr<PackLibrary::Index>      Index; // built; the render thread's from here on (SetLocal)
        std::string                              Error; // for the player
    };

    struct PackAnswer // NOLINT(bugprone-exception-escape): SEC-030, accepted (MSVC map move allocates)
    {
        uint64_t                  Ask = 0; // GetPack's number
        PackLibrary::Pack         Pack;    // as it was asked for
        std::map<int, PackagePtr> Versions; // none is null
        std::string               Error;   // for the player; Versions is empty then
    };

    // Everything below is for the render thread (a short lock, no waiting) unless it says otherwise.

    void LoadList(); // nothing while one is on its way
    bool ListBusy();
    // The newest version (checked against the list) and these older ones. An older one that can't be
    // had is left out of Versions; without the newest, Error is set. Replaces an ask still
    // running, and an answer that wasn't taken. Returns its number, never 0.
    uint64_t GetPack(const PackLibrary::Pack& aPack, const std::set<int>& aOlder = {});
    bool PackBusy();
    void Cancel(); // the pack being fetched, never the list

    std::optional<ListAnswer> TakeList(); // each answer once
    std::optional<PackAnswer> TakePack();

    // At unload: stops a download at once, joins the thread and forgets every answer. A later ask
    // starts again.
    void Shutdown();

    // Tests only, while the thread isn't running. Null: Http::Get.
    void SetGetter(std::function<Http::Response(const std::string&, const Http::Options&)> aGet);
}
