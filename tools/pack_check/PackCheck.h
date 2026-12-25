// SPDX-License-Identifier: LGPL-3.0-only
#pragma once

// Checks a pack somebody sent to the macro pack library (docs/design.md, "Macro pack library",
// "What the check does"): refuses what can't be published, cleans the rest and lists what a
// reviewer should look at. It reads the file with the addon's own import code, so a pack that
// passes is one the addon imports. An untrusted input.
//
// No file access here (main.cpp has it), no network, Nexus or ImGui. The messages are plain
// English: they go into a comment on GitHub. Tested by tests/PackCheckTests.cpp.

#include <cstddef>
#include <string>
#include <vector>

namespace PackCheck
{
    constexpr size_t kMaxFileBytes = 1024 * 1024; // the file as it was sent, and the pack as written
    constexpr size_t kMaxMacros    = 1000;
    constexpr size_t kMaxErrors    = 50;  // then "...and N more."
    constexpr size_t kMaxErrorBytes = 1000; // of one error (some quote the file), then "..."
    constexpr size_t kMaxPoints    = 500; // the same

    // Something for the reviewer to look at.
    struct Point
    {
        std::string Kind;  // "characters", "advanced", "recipient", or "more" (the last one: how many weren't listed)
        std::string Where; // "Raids > Wing 1 > Pull, line 2"
        std::string Text;
    };

    struct Result
    {
        std::vector<std::string> Errors;   // why it's refused, for the person who sent it
        std::vector<std::string> Cleaned;  // what was taken out or renamed
        std::vector<Point>       Points;
        std::string              PackJson; // the pack to publish; empty when it's refused

        bool Ok() const { return Errors.empty(); }
    };

    // aJson: the file as it was sent. aName: the pack's name, which its folder gets. aMaxFormat: the
    // newest export format the released addon reads (MacroTree::kFormatVersion or older).
    // The same input always gives the same pack, and checking a pack again changes nothing.
    Result Run(const std::string& aJson, const std::string& aName, int aMaxFormat);
}
