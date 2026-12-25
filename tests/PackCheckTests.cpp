// SPDX-License-Identifier: LGPL-3.0-only
// PackCheck (tools/pack_check/): what a pack sent to the macro pack library is refused for, how
// it's cleaned and shaped, and what a reviewer is shown (docs/design.md, "Macro pack library").

#include <functional>
#include <set>
#include <string>
#include <vector>

#include <nlohmann/json.hpp>

#include "Exchange.h"
#include "MacroTree.h"
#include "PackCheck.h"
#include "TestCheck.h"

using namespace MacroTree;
using nlohmann::json;
using Checked = PackCheck::Result; // MacroTree has a Result too
using PackCheck::Run;

namespace
{
    const std::string kName = "Test pack";

    std::string Text(const json& aJson) { return aJson.dump(); }

    // An export's JSON with these items (as macros.json writes them).
    std::string File(json aLibrary, json aChains = json::array(), json aScheduled = json::array())
    {
        json j{{"kind", "export"}, {"saved_by", "a test"}, {"root", {{"children", std::move(aLibrary)}}}};
        j["format"] = !aScheduled.empty() ? 3 : !aChains.empty() ? 2 : 1;
        if (!aChains.empty()) j["chains"] = {{"children", std::move(aChains)}};
        if (!aScheduled.empty()) j["scheduled"] = {{"children", std::move(aScheduled)}};
        return Text(j);
    }

    json Say(const std::string& aMessage) { return {{"channel", "say"}, {"message", aMessage}}; }
    json Whisper(const std::string& aTo) { return {{"channel", "whisper"}, {"message", "hi"}, {"whisper_to", aTo}}; }
    json Macro(const std::string& aName, json aLines) { return {{"type", "macro"}, {"name", aName}, {"lines", std::move(aLines)}}; }
    json Hello() { return Macro("Hello", json::array({Say("hi")})); }
    json Folder(const std::string& aName, json aChildren, const char* aType = "folder")
    {
        return {{"type", aType}, {"name", aName}, {"children", std::move(aChildren)}};
    }
    json Chain(const std::string& aName) { return Folder(aName, json::array({Hello()}), "chain"); }
    json One(json aItem) { return json::array({std::move(aItem)}); }
    // aLevels folders inside each other, a macro in the last one.
    json Deep(int aLevels)
    {
        json item = Hello();
        for (int i = aLevels; i > 0; i--) item = Folder("Level " + std::to_string(i), One(std::move(item)));
        return item;
    }
    std::string WithLine(json aLine) { return File(One(Folder(kName, One(Macro("Hello", One(std::move(aLine))))))); }

    bool Holds(const std::vector<std::string>& aList, const std::string& aPart)
    {
        for (const std::string& s : aList)
            if (s.find(aPart) != std::string::npos) return true;
        return false;
    }

    bool Refused(const Checked& aResult, const std::string& aPart)
    {
        return !aResult.Ok() && aResult.PackJson.empty() && Holds(aResult.Errors, aPart);
    }

    void TestRefusedFiles()
    {
        CHECK(Run(File(One(Folder(kName, One(Hello())))), kName, 2).Ok());
        CHECK(Refused(Run("nonsense", kName, 2), "isn't valid JSON"));
        CHECK(Refused(Run("{\"a\":1}", kName, 2), "isn't a Chat Messages export"));
        CHECK(Refused(Run(File(json::array()), kName, 2), "nothing to import"));
        CHECK(Refused(Run(File(One(Folder(kName, json::array()))), kName, 2), "no macros"));

        Tree library;
        library.AddMacro(nullptr, "Hello").Target->Lines = {Line{}};
        CHECK(Refused(Run(Text(library.ToJson("library")), kName, 2), "whole library"));

        // Too big as sent, and small as sent but too big once it's written with indentation.
        CHECK(Refused(Run(std::string(PackCheck::kMaxFileBytes + 1, ' '), kName, 2), "over 1 MB"));
        json lines = json::array(), macros = json::array();
        for (int i = 0; i < 25; i++) lines.push_back(Say("a"));
        for (int i = 0; i < 600; i++) macros.push_back(Macro("Macro " + std::to_string(i), lines));
        const std::string grows = File(One(Folder(kName, macros)));
        CHECK(grows.size() < PackCheck::kMaxFileBytes);
        CHECK(Refused(Run(grows, kName, 2), "over 1 MB"));

        json many = json::array();
        for (int i = 0; i < 1001; i++) many.push_back(Macro("Macro " + std::to_string(i), One(Say("a"))));
        CHECK(Refused(Run(File(One(Folder(kName, many))), kName, 2), "1000 macros"));
        many.erase(many.begin());
        CHECK(Run(File(One(Folder(kName, many))), kName, 2).Ok());
    }

    void TestFormats()
    {
        json due = Hello();
        due["schedule"] = {{"kind", "every"}, {"every_min", 15}};
        const std::string scheduled = File(json::array(), json::array(), One(Folder(kName, One(due))));
        CHECK(Refused(Run(scheduled, kName, 2), "newer version of the addon"));
        CHECK(Run(scheduled, kName, 3).Ok());

        json future = json::parse(File(One(Folder(kName, One(Hello())))));
        future["format"] = 99;
        CHECK(Refused(Run(Text(future), kName, 3), "newer version of the addon"));

        // A kind of schedule this version doesn't know.
        due["schedule"] = {{"kind", "at_full_moon"}};
        CHECK(Refused(Run(File(json::array(), json::array(), One(Folder(kName, One(due)))), kName, 3), "schedule"));
        // What the import would warn about: here, folders nested too deep and a bad hotkey.
        CHECK(Refused(Run(File(One(Deep(7))), kName, 2), "nested"));
        json key = Hello();
        key["hotkey"] = "No such key";
        CHECK(Refused(Run(File(One(Folder(kName, One(key)))), kName, 2), "hotkey"));
    }

    void TestLines()
    {
        CHECK(Refused(Run(WithLine(Say(std::string(198, 'a'))), kName, 2), "too long for chat")); // "/s " + 198
        CHECK(Run(WithLine(Say(std::string(196, 'a'))), kName, 2).Ok());
        CHECK(Refused(Run(WithLine({{"channel", "telepathy"}, {"message", "hi"}}), kName, 2), "channel"));
        CHECK(Refused(Run(WithLine(Say("see {txt notes}")), kName, 2), "{txt}"));
        CHECK(Refused(Run(WithLine(Say("see {JSON http://x}")), kName, 2), "{json}"));
        CHECK(Refused(Run(WithLine(Say("")), kName, 2), "nothing to send"));
        CHECK(Refused(Run(File(One(Folder(kName, One(Macro("Hello", json::array()))))), kName, 2), "nothing to send"));

        CHECK(Refused(Run(WithLine(Whisper("Some Name")), kName, 2), "whisper"));
        CHECK(Run(WithLine(Whisper("{map}")), kName, 2).Ok());
        CHECK(Run(WithLine(Whisper("")), kName, 2).Ok());

        // Where it is, and every bad line at once, up to the limit.
        json two = json::array({Say("ok"), Say(std::string(300, 'a')), Whisper("Some Name")});
        const Checked r = Run(File(One(Folder("Raids", One(Macro("Pull", two))))), kName, 2);
        CHECK(r.Errors.size() == 2 && Holds(r.Errors, "Raids > Pull, line 2") && Holds(r.Errors, "Raids > Pull, line 3"));
        json bad = json::array();
        for (int i = 0; i < 60; i++) bad.push_back(Macro("Macro " + std::to_string(i), One(Whisper("Some Name"))));
        const Checked all = Run(File(One(Folder(kName, bad))), kName, 2);
        CHECK(all.Errors.size() == PackCheck::kMaxErrors + 1 && Holds(all.Errors, "10 more"));
    }

    void TestNames()
    {
        const std::string good = File(One(Folder(kName, One(Hello()))));
        CHECK(Refused(Run(good, "", 2), "name"));
        CHECK(Refused(Run(good, "   ", 2), "name"));
        CHECK(Refused(Run(good, " Raids", 2), "name"));
        CHECK(Refused(Run(good, std::string(101, 'a'), 2), "100 bytes"));
        CHECK(Run(good, std::string(100, 'a'), 2).Ok());
        CHECK(Refused(Run(good, "Raids \xFF", 2), "name")); // not UTF-8
    }
}

void RunPackCheckTests()
{
    TestRefusedFiles();
    TestFormats();
    TestLines();
    TestNames();
}
