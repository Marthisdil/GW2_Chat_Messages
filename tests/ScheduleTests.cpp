// SPDX-License-Identifier: LGPL-3.0-only
// Standalone tests for a scheduled macro's schedule (src/Schedule.*): reading it from a file
// (untrusted), its limits, writing it, times typed in the editor, and its description in words.

#include <climits>
#include <string>

#include <nlohmann/json.hpp>

#include "Schedule.h"
#include "TestCheck.h"

using namespace Schedule;
using nlohmann::json;

namespace
{
    // Reads aText; whether it became "not set" with a problem.
    bool Refused(const char* aText)
    {
        bool problem = false;
        const Setting s = FromJson(json::parse(aText), &problem);
        CHECK((s.Kind == EKind::NotSet) == problem); // never not set without saying so
        return problem;
    }

    Setting Read(const char* aText)
    {
        bool problem = true;
        const Setting s = FromJson(json::parse(aText), &problem);
        CHECK(!problem && Valid(s));
        return s;
    }

    void TestRead()
    {
        Setting s = Read(R"({"kind":"every","every_min":15})");
        CHECK(s.Kind == EKind::Every && s.IsSet() && s.EveryMin == 15 && s.Times == 0 && !s.Hours && !s.UsesDays());
        s = Read(R"({"kind":"every","every_min":1440,"times":99,"from":"22:00","to":"01:00","days":["sun","mon","sun"]})");
        CHECK(s.EveryMin == 1440 && s.Times == 99 && s.Hours && s.From == 1320 && s.To == 60);
        CHECK(s.Days == EDays::Chosen && s.DayMask == (D_Mon | D_Sun) && s.UsesDays());
        s = Read(R"({"kind":"at","at":"00:00","days":"once"})");
        CHECK(s.Kind == EKind::At && s.IsSet() && s.At == 0 && s.Days == EDays::Once && s.UsesDays());
        CHECK(Read(R"({"kind":"at","at":"23:59","days":"daily"})").At == 1439);
        // A kind from a newer version: kept by its name, never set.
        s = Read(R"({"kind":"weekly_reset","every_min":"whatever"})");
        CHECK(s.Kind == EKind::Unknown && !s.IsSet() && s.UnknownKind == "weekly_reset");
        CHECK(Valid(Default()) && Default().Kind == EKind::Every && Default().EveryMin == kDefaultEvery);
        CHECK(!Setting().IsSet() && Valid(Setting()));
    }

    // Untrusted: everything that isn't exactly right makes it not set, and nothing throws.
    void TestRefused()
    {
        for (const char* bad : {
                 "null", "[]", "42", "\"every\"", "{}", R"({"kind":1})", R"({"kind":null})", R"({"kind":""})", R"({"kind":"Every"})",
                 R"({"kind":"a b"})", R"({"kind":"abcdefghijklmnopqrstuvwxyz1234567"})", R"({"kind":"x\u0000"})", R"({"kind":"\u00e9"})",
                 R"({"kind":"every"})", R"({"kind":"every","every_min":0})", R"({"kind":"every","every_min":-15})",
                 R"({"kind":"every","every_min":1441})", R"({"kind":"every","every_min":15.0})", R"({"kind":"every","every_min":"15"})",
                 R"({"kind":"every","every_min":true})", R"({"kind":"every","every_min":null})",
                 R"({"kind":"every","every_min":4294967311})",           // 15 when cut to 32 bits
                 R"({"kind":"every","every_min":18446744073709551615})", // the largest unsigned number
                 R"({"kind":"every","every_min":-9223372036854775808})", R"({"kind":"every","every_min":1e300})",
                 R"({"kind":"every","every_min":15,"times":0})", R"({"kind":"every","every_min":15,"times":100})",
                 R"({"kind":"every","every_min":15,"times":"10"})", R"({"kind":"every","every_min":15,"times":null})",
                 // The hours and the days only together, and never empty.
                 R"({"kind":"every","every_min":15,"from":"19:00"})", R"({"kind":"every","every_min":15,"to":"19:00"})",
                 R"({"kind":"every","every_min":15,"from":"19:00","to":"20:00"})", R"({"kind":"every","every_min":15,"days":"daily"})",
                 R"({"kind":"every","every_min":15,"from":"19:00","to":"19:00","days":"daily"})",
                 R"({"kind":"every","every_min":15,"from":"7:00","to":"20:00","days":"daily"})",
                 R"({"kind":"every","every_min":15,"from":1140,"to":"20:00","days":"daily"})",
                 R"({"kind":"at"})", R"({"kind":"at","at":"19:00"})", R"({"kind":"at","days":"daily"})",
                 R"({"kind":"at","at":"24:00","days":"daily"})", R"({"kind":"at","at":"19:60","days":"daily"})",
                 R"({"kind":"at","at":"19:00:00","days":"daily"})", R"({"kind":"at","at":" 9:00","days":"daily"})",
                 R"({"kind":"at","at":"19:00","days":"weekly"})", R"({"kind":"at","at":"19:00","days":[]})",
                 R"({"kind":"at","at":"19:00","days":["mon","someday"]})", R"({"kind":"at","at":"19:00","days":["Mon"]})",
                 R"({"kind":"at","at":"19:00","days":[1]})", R"({"kind":"at","at":"19:00","days":{"mon":true}})",
                 R"({"kind":"at","at":"19:00","days":["mon","mon","mon","mon","mon","mon","mon","mon"]})",
             })
        {
            if (!Refused(bad)) std::printf("  accepted: %s\n", bad);
            CHECK(Refused(bad));
        }
        CHECK(FromJson(json::parse(R"({"kind":"at"})")).Kind == EKind::NotSet); // aProblem is optional
        CHECK(!Refused(R"({"kind":"abcdefghijklmnopqrstuvwxyz_-0123"})"));       // 32 characters
        // A list so deep or long it could hurt is just refused.
        json deep = json::array();
        for (int i = 0; i < 200; i++) deep = json::array({deep});
        CHECK(FromJson(json{{"kind", "at"}, {"at", "19:00"}, {"days", deep}}).Kind == EKind::NotSet);
        CHECK(FromJson(json{{"kind", std::string(1000000, 'a')}}).Kind == EKind::NotSet);
    }

    void TestWrite()
    {
        for (const char* text : {
                 R"({"kind":"every","every_min":15})", R"({"kind":"every","every_min":1,"times":1})",
                 R"({"kind":"every","every_min":30,"from":"19:30","to":"22:00","days":"once","times":10})",
                 R"({"kind":"at","at":"07:05","days":"daily"})", R"({"kind":"at","at":"07:05","days":["mon","wed","sun"]})",
                 R"({"kind":"weekly_reset"})",
             })
            CHECK(ToJson(Read(text)) == json::parse(text));
        CHECK(ToJson(Setting()).is_null()); // not set: no field

        // Only what the kind uses is written, though the others keep their values.
        Setting s = Read(R"({"kind":"every","every_min":30,"from":"19:30","to":"22:00","days":["mon"],"times":10})");
        s.Kind = EKind::At;
        CHECK(ToJson(s) == json::parse(R"({"kind":"at","at":"19:00","days":["mon"]})") && s.EveryMin == 30 && s.Times == 10);
        s.Kind  = EKind::Every;
        s.Hours = false;
        CHECK(ToJson(s) == json::parse(R"({"kind":"every","every_min":30,"times":10})"));

        // The limits, as the editor checks them.
        s = Default();
        for (const int bad : {0, -1, 1441, INT_MAX, INT_MIN}) { s.EveryMin = bad; CHECK(!Valid(s)); }
        s = Default();
        for (const int bad : {-1, 100, INT_MAX}) { s.Times = bad; CHECK(!Valid(s)); }
        s = Default();
        s.Hours = true;
        CHECK(Valid(s));
        s.To = s.From;
        CHECK(!Valid(s));
        s = Default();
        s.Kind    = EKind::At;
        s.Days    = EDays::Chosen;
        s.DayMask = 0;
        CHECK(!Valid(s));
        s.DayMask = 128; // no day
        CHECK(!Valid(s));
        s.DayMask = D_Sat;
        CHECK(Valid(s));
        s.At = 1440;
        CHECK(!Valid(s));
        CHECK(TimeToText(-5) == "00:00" && TimeToText(9999) == "23:59"); // never a time that can't be read back
    }

    void TestTyped()
    {
        const struct { const char* Text; int Minutes; } good[] = {
            {"7:30 pm", 1170}, {"7:30pm", 1170}, {"07:30 PM", 1170}, {"7:30 p.m.", 1170}, {" 7 pm ", 1140}, {"12 am", 0}, {"12:30 am", 30},
            {"12 pm", 720}, {"19:30", 1170}, {"9:05", 545}, {"19.30", 1170}, {"19h30", 1170}, {"19h", 1140}, {"1930", 1170},
            {"730", 450}, {"730pm", 1170}, {"00:00", 0}, {"23:59", 1439},
        };
        for (const auto& g : good)
        {
            int m = -1;
            const bool ok = ParseTyped(g.Text, m);
            if (!ok || m != g.Minutes) std::printf("  \"%s\" -> %d\n", g.Text, m);
            CHECK(ok && m == g.Minutes);
        }
        for (const char* bad : {"", " ", "7", "19", "24:00", "7:60", "13 pm", "0 am", "7:3", "7:300", ":30", "pm", "am", "7:30 xm", "-7:30",
                                "7:-3", "soon", "19:30:00", "123456", "7:30 pm pm", "\xD9\xA7:30", "99999999999999999999", "1e10", "+7:30"})
        {
            int m = 77;
            if (ParseTyped(bad, m)) std::printf("  accepted: \"%s\" -> %d\n", bad, m);
            CHECK(!ParseTyped(bad, m) && m == 77);
        }
        // What's shown can be typed back, in both forms.
        for (int m = 0; m < kDayMinutes; m++)
            for (const bool twelve : {false, true})
            {
                int back = -1;
                CHECK(ParseTyped(Clock(m, twelve), back) && back == m);
            }
    }

    void TestWords()
    {
        CHECK(Uses12Hours(L"h:mm tt") && Uses12Hours(L"hh:mm tt") && !Uses12Hours(L"HH:mm") && !Uses12Hours(L"H:mm") && !Uses12Hours(L""));
        CHECK(!Uses12Hours(L"HH'h'mm") && Uses12Hours(L"'H' h:mm") && !Uses12Hours(L"'h"));
        CHECK(Clock(0, true) == "12:00 am" && Clock(720, true) == "12:00 pm" && Clock(1170, true) == "7:30 pm" && Clock(1170, false) == "19:30");
        CHECK(EveryText(1) == "every minute" && EveryText(15) == "every 15 minutes" && EveryText(15, true) == "every 15 min");
        CHECK(EveryText(60) == "every hour" && EveryText(120) == "every 2 hours" && EveryText(90) == "every 90 minutes" && EveryText(120, true) == "every 2 h");

        Setting s = Default();
        CHECK(Title(s, true) == "every 15 minutes" && Title(s, true, true) == "every 15 min");
        CHECK(Words(s, true) == "Every 15 minutes, counted from your click on Start.");
        s.Times = 10;
        CHECK(Words(s, true) == "Every 15 minutes, counted from your click on Start. At most 10 times.");
        s.Hours   = true;
        s.From    = 1170;
        s.To      = 1320;
        s.Days    = EDays::Chosen;
        s.DayMask = D_Mon | D_Thu;
        CHECK(Title(s, true) == "7:30 pm to 10:00 pm, every 15 minutes");
        CHECK(Words(s, true) == "Mon, Thu, 7:30 pm to 10:00 pm: every 15 minutes. At most 10 times. Your local time.");
        s.To    = 60;
        s.Times = 1;
        CHECK(Words(s, false) == "Mon, Thu, 19:30 to 01:00 the next day: every 15 minutes. At most once. Your local time.");
        s = Default();
        s.Kind = EKind::At;
        s.At   = 1155;
        CHECK(Title(s, true) == "7:15 pm, every day" && Words(s, true) == "Every day at 7:15 pm, your local time.");
        s.Days = EDays::Once;
        CHECK(Title(s, false) == "19:15, once" && Words(s, false) == "Once at 19:15, your local time.");
        s.Days    = EDays::Chosen;
        s.DayMask = D_All; // all seven ticked: every day
        CHECK(DaysText(s) == "every day");
        CHECK(Title(Setting(), true) == "not set" && Words(Setting(), true).empty());
        s = Read(R"({"kind":"weekly_reset"})");
        CHECK(Title(s, true) == "from a newer version" && Words(s, true).empty());
        CHECK(std::string(DayName(0)) == "Mon" && std::string(DayName(6)) == "Sun" && !*DayName(7) && !*DayName(-1));
    }

    // Only the sound goes when it's wrong; every other wrong field makes the schedule not set.
    void TestSound()
    {
        for (const char* kind : {R"({"kind":"every","every_min":15,"sound":)", R"({"kind":"at","at":"19:15","days":"daily","sound":)"})
        {
            for (const char* sound : {"\"off\"", "\"default\"", "\"chimes\"", "\"bell\"", "\"file:horn.wav\""})
            {
                const json j = json::parse(std::string(kind) + sound + "}");
                bool p = true, sp = true;
                const Setting s = FromJson(j, &p, &sp);
                CHECK(s.IsSet() && !p && !sp && ToJson(s) == j);
            }
            for (const char* sound : {"7", "null", "{}", "\"file:../x.wav\"", "\"\""})
            {
                bool p = true, sp = false;
                const Setting s = FromJson(json::parse(std::string(kind) + sound + "}"), &p, &sp);
                CHECK(s.IsSet() && !p && sp && s.Sound.Use == Sound::EUse::AsGeneral && !ToJson(s).contains("sound"));
            }
        }
        // A newer kind's isn't read, and says nothing.
        bool p = true, sp = true;
        const Setting s = FromJson(json::parse(R"({"kind":"moon","sound":7})"), &p, &sp);
        CHECK(s.Kind == EKind::Unknown && !p && !sp && ToJson(s) == json({{"kind", "moon"}}));
    }

    void TestSameTimes()
    {
        const Setting every = Default();
        Setting s = every;
        s.From = 60; // no hours: not used
        s.At = 60;
        s.DayMask = 1;
        CHECK(SameTimes(every, s));
        s.EveryMin++;
        CHECK(!SameTimes(every, s));
        s = every;
        s.Times = 3;
        CHECK(!SameTimes(every, s));
        s = every;
        s.Hours = true;
        CHECK(!SameTimes(every, s) && SameTimes(s, s));
        s = every;
        s.Sound = {Sound::EUse::On, "tada"}; // a changed sound never ends a run
        CHECK(SameTimes(every, s));
        Setting at = every;
        at.Kind = EKind::At;
        Setting later = at;
        later.At++;
        CHECK(!SameTimes(every, at) && SameTimes(at, at) && !SameTimes(at, later));
        // A newer version's kinds.
        Setting a, b;
        a.Kind = b.Kind = EKind::Unknown;
        a.UnknownKind = b.UnknownKind = "tides";
        CHECK(SameTimes(a, b));
        b.UnknownKind = "moon";
        CHECK(!SameTimes(a, b) && SameTimes(Setting(), Setting()));
    }
}

void RunScheduleTests()
{
    TestSameTimes();
    TestSound();
    TestRead();
    TestRefused();
    TestWrite();
    TestTyped();
    TestWords();
}
