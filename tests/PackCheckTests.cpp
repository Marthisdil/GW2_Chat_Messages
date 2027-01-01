// SPDX-License-Identifier: LGPL-3.0-only
// PackCheck (tools/pack_check/): what a pack sent to the macro pack library is refused for, how
// it's cleaned and shaped, and what a reviewer is shown (docs/design.md, "Macro pack library").

#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>
#include <vector>

#include <nlohmann/json.hpp>

#include "ChatLine.h"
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
        // A sound: Windows' ones go along, a file nobody else has doesn't.
        const auto sounding = [&due](const json& aSound) {
            due["schedule"] = {{"kind", "every"}, {"every_min", 15}, {"sound", aSound}};
            return File(json::array(), json::array(), One(Folder(kName, One(due))));
        };
        for (const char* sound : {"off", "default", "windows", "chimes"})
        {
            const Checked ok = Run(sounding(sound), kName, 3);
            CHECK(ok.Ok() && ok.PackJson.find("\"sound\": \"" + std::string(sound) + "\"") != std::string::npos);
            CHECK(Run(ok.PackJson, kName, 3).PackJson == ok.PackJson);
        }
        CHECK(Refused(Run(sounding("file:horn.wav"), kName, 3), "nobody else has it"));
        CHECK(Refused(Run(sounding("bell"), kName, 3), "sound is from a newer version"));
        CHECK(Refused(Run(sounding("file:..\\horn.wav"), kName, 3), "sound"));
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
        for (const char* to : {"Some Name {map}", "{map}Some Name", "{map} {nonsense}"}) // text beside a placeholder
            CHECK(Refused(Run(WithLine(Whisper(to)), kName, 2), "whisper"));
        CHECK(Run(WithLine(Whisper("{map}")), kName, 2).Ok());
        CHECK(Run(WithLine(Whisper("{map} {random 5}")), kName, 2).Ok());
        CHECK(Run(WithLine(Whisper("")), kName, 2).Ok());

        // An error that quotes the file is cut, between two characters.
        json key = Hello();
        std::string longKey = "x";
        for (int i = 0; i < 100000; i++) longKey += "\xE2\x98\x85";
        for (int shift = 0; shift < 3; shift++, longKey += "x")
        {
            key["hotkey"] = longKey.substr(0, 1) + std::string(static_cast<size_t>(shift), 'x') + longKey.substr(1);
            const Checked cut = Run(File(One(Folder(kName, One(key)))), kName, 2);
            CHECK(Refused(cut, "hotkey") && cut.Errors.size() == 1);
            for (std::string e : cut.Errors)
            {
                CHECK(e.size() <= PackCheck::kMaxErrorBytes + 3 && e.compare(e.size() - 3, 3, "...") == 0);
                CHECK(!ChatLine::RepairUtf8(e));
            }
        }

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

    // The names at the top of a section of the pack ("root", "chains", "scheduled").
    std::vector<std::string> TopNames(const Checked& aResult, const char* aSection = "root")
    {
        std::vector<std::string> out;
        const json j = json::parse(aResult.PackJson, nullptr, false);
        if (!j.is_object() || !j.contains(aSection)) return out;
        for (const json& c : j[aSection]["children"]) out.push_back(c["name"].get<std::string>());
        return out;
    }

    bool HasPoint(const Checked& aResult, const std::string& aKind, const std::string& aWhere)
    {
        for (const PackCheck::Point& p : aResult.Points)
            if (p.Kind == aKind && p.Where == aWhere && !p.Text.empty()) return true;
        return false;
    }

    // One folder per section, named like the pack.
    void TestShape()
    {
        using Names = std::vector<std::string>;
        const Names mine{kName};
        const std::string raids = File(One(Folder("Raids", One(Hello()))));
        const Checked renamed = Run(raids, kName, 2);
        CHECK(TopNames(renamed) == mine && Holds(renamed.Cleaned, "\"Raids\" was renamed"));
        CHECK(json::parse(renamed.PackJson)["root"]["children"][0]["children"][0]["name"] == "Hello");
        CHECK(Run(raids, "Raids", 2).Cleaned.empty());

        // More than one item, a macro on its own, a chain on its own: put into one folder.
        const Checked two = Run(File(json::array({Folder("A", One(Hello())), Folder("B", One(Hello()))})), kName, 2);
        CHECK(TopNames(two) == mine && Holds(two.Cleaned, "one folder"));
        CHECK(json::parse(two.PackJson)["root"]["children"][0]["children"].size() == 2);
        CHECK(TopNames(Run(File(One(Hello())), kName, 2)) == mine);
        const Checked chain = Run(File(json::array(), One(Chain("Meta"))), kName, 2);
        CHECK(TopNames(chain, "chains") == mine && TopNames(chain).empty());
        CHECK(json::parse(chain.PackJson)["chains"]["children"][0]["type"] == "folder");
        // An item inside with the pack's own name is no problem.
        CHECK(TopNames(Run(File(json::array({Folder(kName, One(Hello())), Hello()})), kName, 2)) == mine);

        const Checked both = Run(File(One(Hello()), One(Folder("Metas", One(Chain("Meta"))))), kName, 2);
        CHECK(TopNames(both) == mine && TopNames(both, "chains") == mine);

        // Six levels are fine as one folder, and too many once they need a folder around them.
        CHECK(Run(File(One(Deep(6))), kName, 2).Ok());
        CHECK(Refused(Run(File(json::array({Deep(6), Hello()})), kName, 2), "nested"));
        CHECK(Run(File(json::array({Deep(5), Hello()})), kName, 2).Ok());
    }

    // What's taken out, what stays, and that checking a pack again changes nothing.
    void TestCleaning()
    {
        json macro = Hello();
        macro["id"]          = "9f33b64b24e23a7c";
        macro["hotkey"]      = "Ctrl+Alt+K";
        macro["favourite"]   = true;
        macro["link_file"]   = "C:\\Users\\Me\\secret.txt";
        macro["from_macro"]  = "x";
        macro["note"]        = "What it's for";
        macro["cooldown_sec"] = 5;
        macro["random_line"] = true;
        macro["map_ids"]     = {1422};
        macro["lines"][0]["from_line"] = "x";
        json folder = Folder("Test pack", One(macro));
        folder["expanded"]    = false;
        folder["colour"]      = "rgb-3fa9f5";
        folder["game_modes"]  = {"wvw"};
        folder["from_folder"] = {{"deep", 1}};
        json inner = Folder("Inner", One(Hello()));
        inner["colour"] = "no-such-colour";
        folder["children"].push_back(inner);
        json broken = Folder("Broken", One(Hello()));
        broken["colour"] = "rgb-12";
        folder["children"].push_back(broken);
        json due = Hello();
        due["schedule"] = {{"kind", "every"}, {"every_min", 20}, {"from_schedule", "x"}};
        json chain = Chain("Meta");
        chain["chain_note"] = "A chain's note";
        json all = json::parse(File(One(folder), One(Folder(kName, One(chain))), One(Folder(kName, One(due)))));
        all["from_file"] = "x";
        all["root"]["from_root"] = "x";

        const Checked once = Run(Text(all), kName, 3);
        CHECK(once.Ok());
        for (const char* gone : {"\"id\"", "\"hotkey\"", "\"favourite\"", "\"expanded\"", "\"saved_by\"", "link_file", "secret",
                                 "from_", "no-such-colour", "rgb-12"})
            CHECK(once.PackJson.find(gone) == std::string::npos);
        for (const char* kept : {"What it's for", "A chain's note", "\"cooldown_sec\": 5", "\"random_line\": true", "1422",
                                 "\"rgb-3fa9f5\"", "\"wvw\"", "\"every_min\": 20", "\"kind\": \"export\""})
            CHECK(once.PackJson.find(kept) != std::string::npos);
        CHECK(Holds(once.Cleaned, "1 hotkey was") && Holds(once.Cleaned, "1 favourite mark was"));
        CHECK(Holds(once.Cleaned, "4 details") && Holds(once.Cleaned, "2 folder colours were"));

        CHECK(!once.PackJson.empty() && once.PackJson.back() == '\n');
        const Checked again = Run(once.PackJson, kName, 3);
        CHECK(again.PackJson == once.PackJson && again.Cleaned.empty());
        // The addon's import takes it without a warning, and ids don't matter.
        CHECK(Exchange::FromJsonText(once.PackJson).Warnings.empty());
        CHECK(Run(Text(all), kName, 3).PackJson == once.PackJson);
    }

    void TestPoints()
    {
        const Checked star = Run(File(One(Folder("Raids", One(Macro("Pull", json::array({Say("ok"), Say("\xE2\x98\x85")})))))), kName, 2);
        CHECK(star.Ok() && star.Points.size() == 1 && HasPoint(star, "characters", "Test pack > Pull, line 2"));
        CHECK(star.Points.size() == 1 && star.Points[0].Text.find("U+2605") != std::string::npos);
        CHECK(Run(WithLine(Say("d\xC3\xA9j\xC3\xA0 vu")), kName, 2).Points.empty()); // on a Western PC's code page
        // Chinese text: only a Chinese PC can type it, but it's no reason to refuse a pack.
        CHECK(HasPoint(Run(WithLine(Say("\xE4\xBD\xA0")), kName, 2), "characters", "Test pack > Hello, line 1"));

        json slow = Hello();
        slow["cooldown_sec"] = 5;
        CHECK(HasPoint(Run(File(One(Folder(kName, One(slow)))), kName, 2), "advanced", "Test pack > Hello"));
        CHECK(HasPoint(Run(WithLine(Whisper("")), kName, 2), "recipient", "Test pack > Hello, line 1"));

        json many = json::array();
        for (int i = 0; i < 510; i++) many.push_back(Macro("Macro " + std::to_string(i), One(Whisper(""))));
        const Checked capped = Run(File(One(Folder(kName, many))), kName, 2);
        CHECK(capped.Points.size() == PackCheck::kMaxPoints + 1);
        CHECK(!capped.Points.empty() && capped.Points.back().Kind == "more" && capped.Points.back().Text.find("10 more") != std::string::npos);
    }

    // Two of our own packs pass, and checking one twice gives the same bytes: publishing relies on it.
    void TestOwnPacks()
    {
        size_t files = 0;
        for (const auto& e : std::filesystem::recursive_directory_iterator("tests/samples/official"))
        {
            if (!e.is_regular_file()) continue;
            files++;
            std::ifstream in(e.path(), std::ios::binary);
            const std::string text((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
            const Exchange::Package pack = Exchange::FromPath(e.path());
            CHECK(pack.Ok() && pack.Items.Chains().Children.size() == 1);
            if (!pack.Ok() || pack.Items.Chains().Children.size() != 1) continue;
            const std::string name = pack.Items.Chains().Children[0]->Name;
            const Checked once = Run(text, name, 2);
            CHECK(once.Ok() && once.Cleaned.empty() && once.Points.empty());
            CHECK(Run(once.PackJson, name, 2).PackJson == once.PackJson);
        }
        CHECK(files == 2);
    }
}

namespace
{
    // The mark of a published pack: the packs repository writes a pack's own, so whatever a file has is
    // left out without a word (checking a published pack again must change nothing).
    void TestPackMarkLeftOut()
    {
        const json mark{{"id", "end-of-dragons"}, {"version", 2}, {"name", "End of Dragons"}, {"author", "Someone"}};
        const std::string plain = File(One(Folder(kName, One(Folder("Inner", One(Hello()))))));
        const Checked want = Run(plain, kName, 3);
        CHECK(want.Ok() && want.Cleaned.empty());
        json top = json::parse(plain), onFolders = top;
        top["pack"] = mark;
        json& folder = onFolders["root"]["children"][0];
        folder["pack"] = mark;
        folder["children"][0]["pack"] = mark;
        for (const json& file : {top, onFolders})
        {
            const Checked got = Run(Text(file), kName, 3);
            CHECK(got.Ok() && got.Cleaned.empty() && got.Points.empty() && got.PackJson == want.PackJson);
            CHECK(got.PackJson.find("\"pack\"") == std::string::npos);
        }
    }
}

namespace
{
    // Schedule chains (docs/design.md, "Schedule chains", "Packs, later"): checked, and refused until the
    // released version reads format 4.
    void TestScheduleChains()
    {
        json one = Macro("One", json::array({Say("hi")})), two = one, chain;
        one["stage"] = two["stage"] = {{"every_min", 3}, {"times", 6}, {"after", "boss"}};
        two["name"] = "Two";
        two.erase("lines");
        two["same_message"] = true;
        chain = Folder("Rally", json::array({one, two}), "schedule_chain");
        chain["start"] = {{"kind", "at"}, {"at", "19:45"}, {"days", "daily"}, {"zone", "home"}};
        chain["sound"] = "chimes";
        const auto file = [](const json& aChain) {
            return Text({{"format", 4}, {"kind", "export"}, {"root", {{"children", json::array()}}}, {"schedule_chains", {{"children", One(aChain)}}}});
        };
        CHECK(Refused(Run(file(chain), kName, 3), "needs a newer version of the addon"));
        const Checked ok = Run(file(chain), kName, 4);
        CHECK(ok.Ok() && Holds(ok.Cleaned, "2 details") == false && Holds(ok.Cleaned, "3 details"));
        const json out = json::parse(ok.PackJson, nullptr, false);
        CHECK(out["format"] == 4 && out["schedule_chains"]["children"][0]["name"] == kName);
        const json& packed = out["schedule_chains"]["children"][0]["children"][0];
        CHECK(!packed.contains("id") && packed["start"]["at"] == "19:45" && !packed["start"].contains("zone") && packed["children"][1]["same_message"] == true);
        CHECK(Run(ok.PackJson, kName, 4).PackJson == ok.PackJson);
        json bad = chain;
        bad["sound"] = "file:horn.wav";
        CHECK(Refused(Run(file(bad), kName, 4), "Rally: its sound is a file of yours"));
        bad = chain;
        bad["start"] = {{"kind", "utc"}};
        CHECK(Refused(Run(file(bad), kName, 4), "Rally: its start time is from a newer version"));
        bad = chain;
        bad["children"][0]["lines"] = json::array();
        const Checked empty = Run(file(bad), kName, 4);
        CHECK(Refused(empty, "Rally > One: it has nothing to send") && !Holds(empty.Errors, "Two")); // said once, where it is
    }
}

void RunPackCheckTests()
{
    TestPackMarkLeftOut();
    TestRefusedFiles();
    TestFormats();
    TestLines();
    TestNames();
    TestShape();
    TestCleaning();
    TestPoints();
    TestOwnPacks();
    TestScheduleChains();
}
