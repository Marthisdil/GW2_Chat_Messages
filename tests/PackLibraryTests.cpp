// SPDX-License-Identifier: LGPL-3.0-only
// Tests for src/PackLibrary.*: reading the pack library's list (tests/samples/packs_list.json: three
// entries of the real list and a made-up one with scheduled macros).

#include <fstream>
#include <functional>
#include <iterator>
#include <string>
#include <vector>

#include <nlohmann/json.hpp>

#include "Localization.h"
#include "MacroTree.h"
#include "PackLibrary.h"
#include "TestCheck.h"
#include "Version.h"

namespace
{
    using nlohmann::json;
    using namespace PackLibrary;

    std::string ReadSample(const char* aName)
    {
        std::ifstream in(std::string("tests/samples/") + aName, std::ios::binary);
        return {std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>()};
    }

    const json& Sample()
    {
        static const json s_List = json::parse(ReadSample("packs_list.json"), nullptr, false);
        return s_List;
    }

    const Pack* Find(const List& aList, const char* aId)
    {
        for (const Pack& p : aList.Packs)
            if (p.Id == aId) return &p;
        return nullptr;
    }

    // The sample with a change to its first pack (End of Dragons).
    List Changed(const std::function<void(json&)>& aChange)
    {
        json j = Sample();
        aChange(j["packs"][0]);
        return ReadList(j.dump(), "");
    }

    bool LeftOutAlone(const std::function<void(json&)>& aChange)
    {
        const List l = Changed(aChange);
        return l.Error.empty() && l.Packs.size() == 3 && l.LeftOut == 1 && !Find(l, "end-of-dragons");
    }

    bool Kept(const std::function<void(json&)>& aChange, const std::function<bool(const Pack&)>& aCheck)
    {
        const List l = Changed(aChange);
        const Pack* p = Find(l, "end-of-dragons");
        return l.Error.empty() && l.Packs.size() == 4 && l.LeftOut == 0 && p && aCheck(*p);
    }

    json Nested(int aFolders) // folders in each other, a macro in the innermost
    {
        json inner = json::array({"Macro"});
        for (int i = 0; i < aFolders; i++) inner = json::array({json::array({"f", "Folder", inner})});
        return {{"library", inner}};
    }
}

static void TestList()
{
    const List l = ReadList(ReadSample("packs_list.json"), ReadSample("packs_ratings.json"));
    CHECK(l.Error.empty() && l.Packs.size() == 4 && l.LeftOut == 0);
    CHECK(MacroTree::UtcStamp(l.Updated) == Sample()["updated"].get<std::string>());

    const Pack* eod = Find(l, "end-of-dragons");
    CHECK(eod != nullptr);
    if (!eod) return;
    CHECK(eod->Name == "End of Dragons" && eod->Author == "Chat Messages" && eod->Type == "metas" && eod->Language == "en");
    CHECK(eod->Version == 2 && eod->Folders == 1 && eod->Chains == 7 && eod->Macros == 37 && eod->Downloads == 10);
    CHECK(eod->Official && !eod->MachineTranslated && !eod->NeedsAdvanced && eod->ExportFormat == 2 && eod->MinAddon.empty());
    CHECK(eod->Size == 19318 && eod->Sha256.size() == 64 && eod->Tags.size() == 10 && eod->Tags[0] == "eod");
    CHECK(eod->Maps.size() == 6 && eod->Maps[0].Id == 1422 && eod->Maps[0].Name == "Dragon's End");
    CHECK(MacroTree::UtcStamp(eod->Added) == "2026-12-25T21:01:40Z");
    CHECK(eod->Names.size() == 45);
    CHECK(eod->Names[0].Text == "End of Dragons" && eod->Names[0].Kind == EKind::Folder && eod->Names[0].Level == 0);
    CHECK(eod->Names[0].Section == MacroTree::ESection::Chains);
    CHECK(eod->Names[1].Kind == EKind::Chain && eod->Names[1].Level == 1);
    CHECK(eod->Names[2].Text == "Formup" && eod->Names[2].Kind == EKind::Macro && eod->Names[2].Level == 2);

    const Pack* de = Find(l, "end-of-dragons-de");
    CHECK(de && de->MachineTranslated && de->Language == "de" && de->Downloads == 5);

    const Pack* guild = Find(l, "guild-evening");
    CHECK(guild != nullptr);
    if (!guild) return;
    CHECK(!guild->Official && guild->NeedsAdvanced && guild->ExportFormat == 3 && guild->MinAddon == "2026.12.26.0130");
    CHECK(guild->Downloads == 0 && guild->Folders == 3 && guild->Macros == 4);
    CHECK(guild->Names.front().Section == MacroTree::ESection::Library && guild->Names.back().Text == "Boss 10");
    CHECK(guild->Names.back().Section == MacroTree::ESection::Scheduled && guild->Names.back().Level == 2);
}

static void TestBadEntries()
{
    CHECK(LeftOutAlone([](json& p) { p["id"] = "../x"; }));
    CHECK(LeftOutAlone([](json& p) { p.erase("id"); }));
    CHECK(LeftOutAlone([](json& p) { p.erase("name"); }));
    CHECK(LeftOutAlone([](json& p) { p["name"] = "\xE2\x80\x8B "; })); // nothing left of it
    CHECK(LeftOutAlone([](json& p) { p["version"] = 0; }));
    CHECK(LeftOutAlone([](json& p) { p["version"] = "2"; }));
    CHECK(LeftOutAlone([](json& p) { p["size"] = 0; }));
    CHECK(LeftOutAlone([](json& p) { p["size"] = -5; }));
    CHECK(LeftOutAlone([](json& p) { p["size"] = kMaxPackBytes + 1; }));
    CHECK(LeftOutAlone([](json& p) { p["sha256"] = std::string(63, 'a'); }));
    CHECK(LeftOutAlone([](json& p) { p["sha256"] = std::string(64, 'A'); }));
    CHECK(LeftOutAlone([](json& p) { p["sha256"] = std::string(64, 'g'); }));
    CHECK(LeftOutAlone([](json& p) { p["tree"] = json::array(); }));
    CHECK(LeftOutAlone([](json& p) { p.erase("tree"); }));
    CHECK(LeftOutAlone([](json& p) { p["tree"]["chains"] = "x"; }));
    CHECK(LeftOutAlone([](json& p) { p["tree"]["chains"][0] = json::array({"f", "No contents"}); }));
    CHECK(LeftOutAlone([](json& p) { p["tree"]["chains"][0] = json::array({"x", "Unknown", json::array()}); }));
    CHECK(LeftOutAlone([](json& p) { p["tree"]["chains"][0] = 5; }));
    CHECK(LeftOutAlone([](json& p) { p["tree"] = {{"library", {std::string(kMaxNamesBytes + 1, 'x')}}}; }));
    CHECK(LeftOutAlone([](json& p) { p["tree"] = Nested(7); }));
    CHECK(LeftOutAlone([](json& p) { p = "a text"; }));

    // Nested as deep as a hostile list could: as text, because copying such JSON is what overflows
    // the stack. Reading it must not.
    constexpr size_t kDeep = 20000;
    std::string deep;
    for (size_t i = 0; i < kDeep; i++) deep += "[[\"f\",\"x\",";
    deep += "[]";
    for (size_t i = 0; i < kDeep; i++) deep += "]]";
    std::string text = Sample().dump();
    const std::string tree = "\"tree\":{";
    text.insert(text.find(tree) + tree.size(), "\"library\":" + deep + ",");
    const List nested = ReadList(text, "");
    CHECK(nested.Error.empty() && nested.Packs.size() == 3 && nested.LeftOut == 1);

    // The same id again: the first one stays.
    json twice = Sample();
    twice["packs"].push_back(twice["packs"][0]);
    twice["packs"].back()["name"] = "Another name";
    const List l = ReadList(twice.dump(), "");
    CHECK(l.Packs.size() == 4 && l.LeftOut == 1 && Find(l, "end-of-dragons")->Name == "End of Dragons");
}

static void TestKeptEntries()
{
    const auto any = [](const Pack&) { return true; };
    CHECK(Kept([](json& p) { p["tree"] = Nested(6); }, [](const Pack& p) { return p.Folders == 6 && p.Names.back().Level == 6; }));
    CHECK(Kept([](json& p) { p["type"] = "quaggans"; p["language"] = "tlh"; },
               [](const Pack& p) { return p.Type == "other" && p.Language == "other"; }));
    CHECK(Kept([](json& p) { p["type"] = 5; p.erase("language"); },
               [](const Pack& p) { return p.Type == "other" && p.Language == "other"; }));
    CHECK(Kept([](json& p) { p["tags"] = json::array({5, "a tag", "", nullptr}); }, [](const Pack& p) { return p.Tags.size() == 1; }));
    CHECK(Kept([](json& p) { p["tags"] = std::vector<std::string>(50, "tag"); }, [](const Pack& p) { return p.Tags.size() == kMaxTags; }));
    CHECK(Kept([](json& p) { p["added"] = "yesterday"; p["updated"] = 5; }, [](const Pack& p) { return p.Added == 0 && p.Updated == 0; }));
    CHECK(Kept([](json& p) { p.erase("maps"); }, [](const Pack& p) { return p.Maps.empty(); }));
    CHECK(Kept([](json& p) { p["maps"] = json::array({{{"id", -1}, {"name", "x"}}, 5, {{"id", 15}, {"name", ""}}}); },
               [](const Pack& p) { return p.Maps.size() == 1 && p.Maps[0].Id == 15 && p.Maps[0].Name.empty(); }));
    CHECK(Kept([](json& p) { p["maps"] = std::vector<json>(1000, {{"id", 15}, {"name", "Queensdale"}}); },
               [](const Pack& p) { return p.Maps.size() == kMaxMaps; }));
    CHECK(Kept([](json& p) { p["description"] = std::string(5000, 'x'); }, [](const Pack& p) { return p.Description.size() == 1200; }));
    CHECK(Kept([](json& p) { p["name"] = "A\nB\xE2\x80\xAE"; }, [](const Pack& p) { return p.Name == "A B"; }));
    CHECK(Kept([](json& p) { p["official"] = "yes"; p.erase("author"); }, [](const Pack& p) { return !p.Official && p.Author.empty(); }));
    CHECK(Kept([](json& p) { p["something_new"] = {{"a", 1}}; p["tree"]["something_new"] = 5; }, any));
}

static void TestBadLists()
{
    json newer = Sample();
    newer["format"] = 2;
    CHECK(ReadList(newer.dump(), "").Error == TR("The list needs a newer version of the addon. Update the addon to see it."));
    CHECK(ReadList(newer.dump(), "").Packs.empty());
    json noFormat = Sample(), textFormat = Sample(), noPacks = Sample();
    noFormat.erase("format");
    textFormat["format"] = "1";
    noPacks["packs"] = 5;
    for (const std::string& bad : {std::string("nonsense"), std::string("[]"), std::string(), std::string("{}"), noFormat.dump(),
                                   textFormat.dump(), noPacks.dump(), std::string(100000, '['),
                                   std::string(kMaxListBytes + 1, ' ')})
    {
        const List l = ReadList(bad, "");
        CHECK(!l.Error.empty() && l.Packs.empty());
    }

    // The ratings are only numbers to show: without them the list is still good.
    for (const char* bad : {"nonsense", "", "[]", "{}", "{\"format\":2,\"packs\":{\"end-of-dragons\":{\"downloads\":9}}}",
                            "{\"format\":1,\"packs\":5}", "{\"format\":1,\"packs\":{\"end-of-dragons\":5}}",
                            "{\"format\":1,\"packs\":{\"end-of-dragons\":{\"downloads\":-9}}}"})
    {
        const List l = ReadList(Sample().dump(), bad);
        CHECK(l.Error.empty() && l.Packs.size() == 4 && l.Packs[0].Downloads == 0);
    }

    json many = Sample();
    json one = many["packs"][0];
    one["tree"] = {{"library", {"Hello"}}};
    for (const char* field : {"tags", "maps", "description"}) one.erase(field); // faster
    many["packs"] = json::array();
    for (int i = 0; i < 5001; i++)
    {
        one["id"] = "pack-" + std::to_string(i);
        many["packs"].push_back(one);
    }
    const List l = ReadList(many.dump(), "");
    CHECK(l.Packs.size() == 5000 && l.LeftOut == 1 && l.Error.empty());
}

static void TestNeedsNewerAddon()
{
    const std::string v = CHATMSG_VER_TEXT;
    const auto needs = [](int aFormat, const char* aMinAddon, const std::string& aVersion)
    {
        Pack p;
        p.ExportFormat = aFormat;
        p.MinAddon = aMinAddon;
        return NeedsNewerAddon(p, aVersion);
    };
    CHECK(needs(99, "", v) && !needs(MacroTree::kFormatVersion, "", v));
    CHECK(needs(2, "2999.01.01.0000", v));
    CHECK(!needs(2, "2026.12.26.0130", "2026.12.26.0130") && needs(2, "2026.12.26.0131", "2026.12.26.0130"));
    CHECK(!needs(2, "2026.12.26.0130", "2027.01.01.0000") && needs(2, "2027.01.01.0000", "2026.12.26.2359"));
    for (const char* bad : {"soon", "2999", "2999.01.01", "2999.01.01.0000.Rel", "2999.01.01.", "-1.2.3.4", "99999999999.1.1.1"})
        CHECK(!needs(2, bad, v));
}

static void TestNamesAndAddresses()
{
    CHECK(std::string(TypeName("metas")) == "Metas and world bosses" && std::string(TypeName("quaggans")) == "Other");
    CHECK(std::string(LanguageName("de")) == "German" && std::string(LanguageName("")) == "Other");
    CHECK(TypeKeys().size() == 11 && TypeKeys().front() == "metas" && TypeKeys().back() == "other");
    CHECK(LanguageKeys().size() == 6 && LanguageKeys().front() == "en" && LanguageKeys().back() == "other");

    CHECK(FileUrl("end-of-dragons", 2) == "https://github.com/Marthisdil/GW2_Chat_Messages_Macro_Packs/releases/download/"
                                          "end-of-dragons-v2/end-of-dragons.json");
    CHECK(FileUrl("../x", 2).empty() && FileUrl("abc", 0).empty() && FileUrl("abc", -1).empty() && FileUrl("", 1).empty());
    CHECK(ReportUrl("abc") == "https://github.com/Marthisdil/GW2_Chat_Messages_Macro_Packs/issues/new?template=report-a-pack.yml&pack=abc");
    CHECK(ReportUrl("a&b").empty());
}

void RunPackLibraryTests()
{
    TestList();
    TestBadEntries();
    TestKeptEntries();
    TestBadLists();
    TestNeedsNewerAddon();
    TestNamesAndAddresses();
}
