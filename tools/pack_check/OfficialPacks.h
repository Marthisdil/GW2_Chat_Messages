// SPDX-License-Identifier: LGPL-3.0-only
#pragma once

// The rules for our own meta chain packs (docs/design.md, "Chain packs in four languages"), on top of
// what any pack must pass (PackCheck.h): used by this repository's tests and, as
// "PackCheck.exe official", by the macro pack library. No Nexus or ImGui. Tested by
// tests/PackTests.cpp.

#include <filesystem>
#include <string>
#include <vector>

namespace OfficialPacks
{
    struct File
    {
        std::filesystem::path Path;
        std::string           Pack; // the pack's name in every language: "heart-of-thorns"
        std::string           Lang; // "en", "de", "fr", "es" or "pt-br"
    };

    // Reads every pack as an import does and checks its shape, its texts and its import preview,
    // the translated ones against the English one, and all of them against each other. Each
    // problem starts with the file's path. Empty: all fine.
    std::vector<std::string> Check(const std::vector<File>& aFiles);
}
