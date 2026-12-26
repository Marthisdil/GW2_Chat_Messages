// SPDX-License-Identifier: LGPL-3.0-only
#pragma once

// The mark of a macro pack library pack: which pack and version a file or folder is, and the names
// for the credit (docs/design.md, "Macro pack library"). Written by the packs repository into every
// published file. It's untrusted text and no proof that a file is real: the id and version are
// checked, the names cleaned. No Nexus, ImGui or windows.h dependency (tools/pack_check/ is built
// with it too). Tested by tests/PackMarkTests.cpp.

#include <cstddef>
#include <memory>
#include <string>
#include <vector>

#include <nlohmann/json_fwd.hpp>

namespace PackMark
{
    constexpr int    kMaxVersion     = 999999999;
    constexpr size_t kMinIdBytes     = 3;
    constexpr size_t kMaxIdBytes     = 60;
    constexpr size_t kMaxNameBytes   = 240; // 60 characters
    constexpr size_t kMaxAuthorBytes = 240;

    struct Mark
    {
        std::string Id;
        int         Version = 0;
        std::string Name, Author; // cleaned (CleanText); may be empty
    };

    // 3 to 60 of a-z 0-9 in groups joined by single hyphens, not ending in "-v" and digits (a release is
    // called <id>-v<version>) and not one of Windows' device names: the packs repository's rule
    // (valid_id in its scripts/packlib.py). An id is safe in an address and as a file name.
    bool ValidId(const std::string& aId);
    bool ValidVersion(int aVersion);

    // One line of valid UTF-8 without control, direction-changing, invisible and private characters (a
    // zero-width joiner stays: emoji need it), its white space joined and trimmed, at most
    // aMaxBytes and never cut inside a character.
    std::string CleanText(const std::string& aText, size_t aMaxBytes);

    // Null when the id or the version isn't valid. Never throws on what's in aJson.
    std::shared_ptr<const Mark> FromJson(const nlohmann::json& aJson);
    nlohmann::json ToJson(const Mark& aMark);
    std::vector<std::string> Fields(); // what ToJson writes
}
