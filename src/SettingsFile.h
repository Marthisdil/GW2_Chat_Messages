// SPDX-License-Identifier: LGPL-3.0-only
#pragma once

// Which settings to start with when settings.json is read at load (docs/design.md, "Saved
// files"): the file itself, its .bak when the file can't be read, or the defaults. Storage does
// the reading, the renaming aside and the writing; this module only decides from the files'
// text. No Nexus, ImGui or windows.h dependency. Tested by tests/SettingsFileTests.cpp.

#include <string>

#include <nlohmann/json.hpp>

namespace SettingsFile
{
    enum class EFrom
    {
        Missing,  // no settings.json: the defaults (a first run, or deleted on purpose; the .bak isn't used)
        File,     // settings.json was read
        Backup,   // settings.json couldn't be read; settings.json.bak was
        Defaults, // neither could be read: the defaults
    };

    struct Result
    {
        nlohmann::json Settings = nlohmann::json::object(); // always an object
        EFrom          From     = EFrom::Missing;
        bool           MainUnreadable = false; // settings.json is there but isn't a settings file
    };

    // True and aOut set when aText is a JSON object; false (aOut unchanged) for anything else.
    bool Parse(const std::string& aText, nlohmann::json& aOut);

    // aMain / aBackup: the text of settings.json and settings.json.bak, or nullptr when the file
    // isn't there. A file that's there but couldn't be read is passed as an empty text.
    Result Choose(const std::string* aMain, const std::string* aBackup);
}
