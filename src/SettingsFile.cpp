// SPDX-License-Identifier: LGPL-3.0-only
#include "SettingsFile.h"

bool SettingsFile::Parse(const std::string& aText, nlohmann::json& aOut)
{
    // No exceptions: a broken file is an expected case here, not an error.
    nlohmann::json j = nlohmann::json::parse(aText, nullptr, false);
    if (j.is_discarded() || !j.is_object()) return false;
    aOut = std::move(j);
    return true;
}

SettingsFile::Result SettingsFile::Choose(const std::string* aMain, const std::string* aBackup)
{
    Result r;
    if (!aMain)
    {
        r.From = EFrom::Missing;
        return r;
    }
    if (Parse(*aMain, r.Settings))
    {
        r.From = EFrom::File;
        return r;
    }
    r.MainUnreadable = true;
    if (aBackup && Parse(*aBackup, r.Settings))
    {
        r.From = EFrom::Backup;
        return r;
    }
    r.Settings = nlohmann::json::object();
    r.From     = EFrom::Defaults;
    return r;
}
