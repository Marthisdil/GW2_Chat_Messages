// SPDX-License-Identifier: LGPL-3.0-only
// Tests for SettingsFile (which settings to start with when settings.json is read at load).

#include <string>

#include "SettingsFile.h"
#include "TestCheck.h"

using namespace SettingsFile;

void RunSettingsFileTests()
{
    const std::string good   = R"({"format":1,"text_size":"big","language":"de"})";
    const std::string older  = R"({"format":1,"text_size":"small"})";
    const std::string broken = R"("format":1,"text_size":"big"})"; // the first { deleted
    const std::string empty;

    // Parse: objects only.
    {
        nlohmann::json j = nlohmann::json::object();
        CHECK(Parse(good, j) && j.value("language", "") == "de");
        nlohmann::json keep = {{"x", 1}};
        CHECK(!Parse(broken, keep) && keep.value("x", 0) == 1); // unchanged on failure
        CHECK(!Parse(empty, keep));
        CHECK(!Parse("[1,2,3]", keep));
        CHECK(!Parse("42", keep));
        CHECK(!Parse("null", keep));
        CHECK(!Parse("{\"a\":", keep));
    }

    // No settings.json: the defaults, even with a backup (a deleted file is a reset).
    {
        const Result r = Choose(nullptr, &older);
        CHECK(r.From == EFrom::Missing);
        CHECK(!r.MainUnreadable);
        CHECK(r.Settings.is_object() && r.Settings.empty());
    }
    {
        const Result r = Choose(nullptr, nullptr);
        CHECK(r.From == EFrom::Missing && r.Settings.is_object() && r.Settings.empty());
    }

    // A good settings.json wins over its backup.
    {
        const Result r = Choose(&good, &older);
        CHECK(r.From == EFrom::File);
        CHECK(!r.MainUnreadable);
        CHECK(r.Settings.value("text_size", "") == "big");
    }

    // A broken one: the backup.
    {
        const Result r = Choose(&broken, &older);
        CHECK(r.From == EFrom::Backup);
        CHECK(r.MainUnreadable);
        CHECK(r.Settings.value("text_size", "") == "small");
    }
    // Couldn't be read at all (passed as empty text): the backup too.
    {
        const Result r = Choose(&empty, &older);
        CHECK(r.From == EFrom::Backup && r.MainUnreadable);
    }
    // Not an object: unreadable.
    {
        const std::string array = "[]";
        const Result r = Choose(&array, &good);
        CHECK(r.From == EFrom::Backup && r.Settings.value("language", "") == "de");
    }

    // Both broken, or no backup: the defaults, and still marked unreadable.
    {
        const Result r = Choose(&broken, &broken);
        CHECK(r.From == EFrom::Defaults);
        CHECK(r.MainUnreadable);
        CHECK(r.Settings.is_object() && r.Settings.empty());
    }
    {
        const Result r = Choose(&broken, nullptr);
        CHECK(r.From == EFrom::Defaults && r.MainUnreadable && r.Settings.empty());
    }

    // Unknown settings are kept as they are (a newer version's).
    {
        const std::string newer = R"({"format":2,"a_new_setting":{"x":[1,2]}})";
        const Result r = Choose(&newer, nullptr);
        CHECK(r.From == EFrom::File);
        CHECK(r.Settings.value("format", 0) == 2);
        CHECK(r.Settings.contains("a_new_setting"));
    }
}
