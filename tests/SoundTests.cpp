// SPDX-License-Identifier: LGPL-3.0-only
// Standalone tests for the sounds of scheduled macros (src/Sound.*): their names and the saved choice
// (untrusted), which sound plays, the WAV reader's limits and hostile files, and the volume.

#include <string>
#include <vector>

#include <nlohmann/json.hpp>

#include "Sound.h"
#include "TestCheck.h"

using namespace Sound;
using nlohmann::json;

namespace
{
    void TestNames()
    {
        for (const char* ok : {"windows", "chimes", "bell_2", "file:horn.wav", "file:H\xC3\xB6rn 1.WAV"}) CHECK(ValidName(ok));
        for (const char* bad : {"", "off", "default", "Chimes", "a b", "file:", "file:.wav", "file:horn.mp3", "file:..\\horn.wav",
                                "file:a/b.wav", "file:\\\\host\\s.wav", "file:C:horn.wav", "file:a\n.wav", "file:\x7F.wav",
                                "file:\xFF.wav", "file:a?.wav", "file:\"a\".wav", "file:a|b.wav", "file:<a>.wav", "FILE:a.wav"})
            CHECK(!ValidName(bad));
        CHECK(ValidName(std::string(32, 'a')) && !ValidName(std::string(33, 'a')));
        CHECK(ValidName("file:" + std::string(116, 'a') + ".wav") && !ValidName("file:" + std::string(117, 'a') + ".wav"));
        CHECK(!ValidName(std::string("file:a\0b.wav", 12)));

        CHECK(WindowsSounds().size() == 8);
        for (const WindowsSound& s : WindowsSounds())
            CHECK(ValidName(s.Id) && !IsNewer(s.Id) && !IsFile(s.Id) && FindWindows(s.Id) == &s && *s.Label && *s.File);
        CHECK(!IsNewer(kWindows) && IsNewer("bell") && !IsNewer("file:a.wav") && IsFile("file:a.wav") && !IsNewer("off") && !IsNewer(""));
        CHECK(!FindWindows("windows") && !FindWindows("bell"));
    }

    void TestChoice()
    {
        for (const char* text : {"off", "default", "windows", "chimes", "bell", "file:horn.wav"})
        {
            bool problem = true;
            const Choice c = FromJson(json(text), problem);
            CHECK(!problem && ToJson(c) == text && c.Use == (std::string(text) == "off" ? EUse::Off : EUse::On));
        }
        for (const json& bad : {json(7), json(nullptr), json::object(), json::array(), json(true), json(""), json("file:../x.wav"), json("Off")})
        {
            bool problem = false;
            const Choice c = FromJson(bad, problem);
            CHECK(problem && c.Use == EUse::AsGeneral && ToJson(c).is_null());
        }
        CHECK(ToJson(Choice()).is_null());
        // The sound picked before stays in memory only.
        CHECK(ToJson({EUse::Off, "tada"}) == "off" && Same({EUse::Off, "tada"}, {EUse::Off, kDefault}));
        CHECK(Same({EUse::AsGeneral, "tada"}, {}) && !Same({EUse::On, "tada"}, {EUse::On, "ding"}) && !Same({EUse::On, kDefault}, {}));
    }

    void TestResolve()
    {
        for (const bool on : {false, true})
        {
            const General g{on, "tada", 100};
            CHECK(Resolve({}, g) == (on ? "tada" : ""));
            CHECK(Resolve({EUse::On, kDefault}, g) == "tada" && Resolve({EUse::On, "ding"}, g) == "ding");
            CHECK(Resolve({EUse::Off, "ding"}, g).empty());
        }
        CHECK(Resolve({EUse::On, "ding"}, {true, "tada", 0}).empty()); // volume 0: nothing, so it isn't the second's sound either
    }

    void TestSpacing()
    {
        Spacing s;
        CHECK(s.Allow(10.0) && !s.Allow(10.0) && !s.Allow(10.9) && s.Allow(11.0)); // from the last one allowed
        CHECK(!s.Allow(11.5) && s.Allow(12.0));
        CHECK(s.Allow(3.0)); // the clock began again
    }

    void TestSettings()
    {
        General g = FromSettings(json::parse(R"({"scheduled_sound":true,"scheduled_sound_name":"file:horn.wav","scheduled_sound_volume":70})"));
        CHECK(g.On && g.Name == "file:horn.wav" && g.Volume == 70);
        for (const json& none : {json::object(), json::array(), json(nullptr)})
        {
            g = FromSettings(none);
            CHECK(!g.On && g.Name == kWindows && g.Volume == 100);
        }
        CHECK(!FromSettings(json{{kOnSetting, "true"}}).On);
        for (const json& bad : {json("off"), json("default"), json("file:a\\b.wav"), json(""), json(3), json(nullptr)})
            CHECK(FromSettings(json{{kNameSetting, bad}}).Name == kWindows);
        for (const json& bad : {json(-1), json(101), json(50.5), json(18446744073709551615ull), json(INT64_MIN), json("50"), json(4294967296 + 50)})
            CHECK(FromSettings(json{{kVolumeSetting, bad}}).Volume == 100);
        CHECK(FromSettings(json{{kVolumeSetting, 0}}).Volume == 0);
    }
}

void RunSoundTests()
{
    TestNames();
    TestChoice();
    TestResolve();
    TestSpacing();
    TestSettings();
}
