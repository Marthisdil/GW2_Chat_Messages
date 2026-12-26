// SPDX-License-Identifier: LGPL-3.0-only
#pragma once

// The SHA-256 of a text, from Windows' own code (CNG): a downloaded pack must be the file the pack
// library's list names (docs/design.md, "Macro pack library"). Any thread. Tested by
// tests/PackMarkTests.cpp.

#include <string>

namespace Sha256
{
    // 64 lower-case digits, or "" if Windows can't work it out (never equal to a real one).
    std::string Hex(const std::string& aData);
}
