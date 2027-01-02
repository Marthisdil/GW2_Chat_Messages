// SPDX-License-Identifier: LGPL-3.0-only
// Tests for src/PackLibrary.*: reading the pack library's list (tests/samples/packs_list.json: three
// entries of the real list and a made-up one with scheduled macros), and its search, filters and order.

#include <algorithm>
#include <chrono>
#include <cstdio>
#include <fstream>
#include <functional>
#include <iterator>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <utility>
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

    const Pack* ById(const List& aList, const char* aId)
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
        return l.Error.empty() && l.Packs.size() == 3 && l.LeftOut == 1 && !ById(l, "end-of-dragons");
    }

    bool Kept(const std::function<void(json&)>& aChange, const std::function<bool(const Pack&)>& aCheck)
    {
        const List l = Changed(aChange);
        const Pack* p = ById(l, "end-of-dragons");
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

    const Pack* eod = ById(l, "end-of-dragons");
    CHECK(eod != nullptr);
    if (!eod) return;
    CHECK(eod->Name == "End of Dragons" && eod->Author == "Chat Messages" && eod->Type == "metas" && eod->Language == "en");
    CHECK(eod->Version == 2 && eod->Folders == 1 && eod->Chains == 7 && eod->Macros == 37 && eod->Downloads == 10);
    CHECK(eod->Votes == 12 && eod->Comments == 5 && eod->Average == 4.6 && eod->Score == 4.523);
    CHECK(eod->Official && !eod->MachineTranslated && !eod->NeedsAdvanced && eod->ExportFormat == 2 && eod->MinAddon.empty());
    CHECK(eod->Size == 19318 && eod->Sha256.size() == 64 && eod->Tags.size() == 10 && eod->Tags[0] == "eod");
    CHECK(eod->Maps.size() == 6 && eod->Maps[0].Id == 1422 && eod->Maps[0].Name == "Dragon's End");
    CHECK(MacroTree::UtcStamp(eod->Added) == "2026-12-25T21:01:40Z");
    CHECK(eod->Names.size() == 45);
    CHECK(eod->Names[0].Text == "End of Dragons" && eod->Names[0].Kind == EKind::Folder && eod->Names[0].Level == 0);
    CHECK(eod->Names[0].Section == MacroTree::ESection::Chains);
    CHECK(eod->Names[1].Kind == EKind::Chain && eod->Names[1].Level == 1);
    CHECK(eod->Names[2].Text == "Formup" && eod->Names[2].Kind == EKind::Macro && eod->Names[2].Level == 2);

    const Pack* de = ById(l, "end-of-dragons-de");
    CHECK(de && de->MachineTranslated && de->Language == "de" && de->Downloads == 5);

    const Pack* guild = ById(l, "guild-evening");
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
    CHECK(l.Packs.size() == 4 && l.LeftOut == 1 && ById(l, "end-of-dragons")->Name == "End of Dragons");
}

static void TestKeptEntries()
{
    const auto any = [](const Pack&) { return true; };
    CHECK(Kept([](json& p) { p["tree"] = Nested(6); }, [](const Pack& p) { return p.Folders == 6 && p.Names.back().Level == 6; }));
    CHECK(Kept([](json& p) { p["type"] = "quaggans"; p["language"] = "tlh"; },
               [](const Pack& p) { return p.Type == "other" && p.Language == "other"; }));
    CHECK(Kept([](json& p) { p["language"] = "pt-br"; }, [](const Pack& p) { return p.Language == "pt-br"; }));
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

    // A rating with anything wrong in it: that pack isn't rated, keeps its downloads, and the others keep theirs.
    const json ratings = json::parse(ReadSample("packs_ratings.json"));
    const auto withField = [&ratings](const char* aField, const json& aValue)
    {
        json j = ratings;
        json& pack = j["packs"]["end-of-dragons"];
        if (aValue.is_null()) pack.erase(aField);
        else pack[aField] = aValue;
        return ReadList(Sample().dump(), j.dump());
    };
    const std::vector<std::pair<const char*, json>> wrong = {
        {"votes", 0}, {"votes", -1}, {"votes", 1.5}, {"votes", "3"}, {"votes", 4}, {"votes", 2000000000}, {"votes", nullptr},
        {"average", 0.9}, {"average", 5.1}, {"average", 1e308}, {"average", -4.6}, {"average", "4.6"}, {"average", nullptr},
        {"score", 0.9}, {"score", 5.1}, {"score", 1e308}, {"score", "4.6"}, {"score", nullptr},
        {"comments", 13}, {"comments", -1}, {"comments", 1.5}, {"comments", "5"}, {"comments", nullptr}};
    for (const auto& w : wrong)
    {
        const List l = withField(w.first, w.second);
        const Pack* eod = ById(l, "end-of-dragons");
        const Pack* bosses = ById(l, "world-bosses");
        CHECK(eod && eod->Downloads == 10 && eod->Votes == 0 && eod->Comments == 0 && eod->Average == 0.0 && eod->Score == 0.0);
        CHECK(bosses && bosses->Downloads == 5 && bosses->Votes == 1);
    }
    {
        const List l = withField("average", 5); // a whole number is one too
        const Pack* eod = ById(l, "end-of-dragons");
        CHECK(eod && eod->Votes == 12 && eod->Average == 5.0);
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
    CHECK((LanguageKeys() == std::vector<std::string>{"en", "de", "fr", "es", "pt-br", "zh", "other"}));
    CHECK(std::string(LanguageName("pt-br")) == "Portuguese (Brazil)");

    CHECK(FileUrl("end-of-dragons", 2) == "https://github.com/Marthisdil/GW2_Chat_Messages_Macro_Packs/releases/download/"
                                          "end-of-dragons-v2/end-of-dragons.json");
    CHECK(FileUrl("../x", 2).empty() && FileUrl("abc", 0).empty() && FileUrl("abc", -1).empty() && FileUrl("", 1).empty());
    CHECK(ReportUrl("abc") == "https://github.com/Marthisdil/GW2_Chat_Messages_Macro_Packs/issues/new?template=report-a-pack.yml&pack=abc");
    CHECK(ReportUrl("a&b").empty());

    CHECK(RateUrl("end-of-dragons", 4) ==
          "https://github.com/Marthisdil/GW2_Chat_Messages_Macro_Packs/issues/new?template=rate-a-pack.yml&pack=end-of-dragons&rating=4");
    CHECK(!RateUrl("abc", 1).empty() && !RateUrl("abc", 5).empty());
    CHECK(RateUrl("abc", 0).empty() && RateUrl("abc", 6).empty() && RateUrl("abc", -1).empty() && RateUrl("../x", 4).empty());
    CHECK(CommentsUrl("end-of-dragons") ==
          "https://github.com/Marthisdil/GW2_Chat_Messages_Macro_Packs/issues?q=is%3Aissue+label%3A%22rated%3Aend-of-dragons%22");
    const std::string longest(60, 'a'); // "rated:" and 44 characters: a label has room for 50
    CHECK(CommentsUrl(longest) ==
          "https://github.com/Marthisdil/GW2_Chat_Messages_Macro_Packs/issues?q=is%3Aissue+label%3A%22rated%3A" + std::string(44, 'a') + "%22");
    CHECK(CommentsUrl("a&b").empty());
}

// --- Search, filters and order ---------------------------------------------------------------------

namespace
{
    using Ids = std::vector<std::string>;

    struct Library
    {
        List  Packs;
        Index Texts;

        explicit Library(List aList, const LocalMaps& aMaps = {}) : Packs(std::move(aList))
        {
            Texts.Build(Packs);
            if (!aMaps.empty()) Texts.SetLocal(Packs, aMaps);
        }

        std::vector<Row> Rows(const Filter& aFilter) const { return Find(Packs, Texts, aFilter); }
        std::vector<Row> Search(const char* aQuery) const
        {
            Filter f;
            f.Query = aQuery;
            return Rows(f);
        }
        Ids Of(const std::vector<Row>& aRows) const
        {
            Ids out;
            for (const Row& r : aRows) out.push_back(Packs.Packs[r.Pack].Id);
            return out;
        }
        Ids Found(const char* aQuery) const { return Of(Search(aQuery)); }
        std::vector<Why> Reasons(const char* aQuery, const char* aId) const
        {
            for (const Row& r : Search(aQuery))
                if (Packs.Packs[r.Pack].Id == aId) return r.Reasons;
            return {{EWhy::Description, "not found"}};
        }
    };

    List SampleList() { return ReadList(ReadSample("packs_list.json"), ReadSample("packs_ratings.json")); }

    bool Is(const std::vector<Why>& aReasons, const std::vector<std::pair<EWhy, std::string>>& aWant)
    {
        if (aReasons.size() != aWant.size()) return false;
        for (size_t i = 0; i < aWant.size(); i++)
            if (aReasons[i].Kind != aWant[i].first || aReasons[i].Text != aWant[i].second) return false;
        return true;
    }
}

static void TestSearch()
{
    const Library l(SampleList());
    CHECK(l.Found("soo-won") == (Ids{"end-of-dragons", "end-of-dragons-de"}));
    CHECK(Is(l.Reasons("soo-won", "end-of-dragons"), {{EWhy::Macro, "Soo-Won"}}));
    CHECK(l.Found("JADE dragons") == (Ids{"end-of-dragons", "end-of-dragons-de"}));
    CHECK(l.Found("JADE dragons") == l.Found("dragons jade"));
    CHECK(l.Found("jade\xE3\x80\x80" "dragons") == l.Found("jade dragons"));     // a Chinese input method's space
    CHECK(l.Found("\xC2\xA0jade\xC2\xA0" "dragons") == l.Found("jade dragons")); // no-break spaces, pasted
    CHECK(l.Found("dragons xyzzy").empty());
    CHECK(l.Found("").size() == 4 && l.Found("  ").size() == 4);
    CHECK(l.Search("  ")[0].Reasons.empty());
    CHECK(Is(l.Reasons("end of dragons", "end-of-dragons"), {})); // in the name: nothing to explain

    // One text that has all the missing words; else one for each, the best kinds first.
    CHECK(Is(l.Reasons("dragons gang war", "end-of-dragons"), {{EWhy::Chain, "The Echovald Wilds: Gang War"}}));
    CHECK(Is(l.Reasons("callouts turtles arborstone", "end-of-dragons"),
             {{EWhy::Map, "Arborstone"}, {EWhy::Macro, "Turtles"},
              {EWhy::Description, "Callouts for the metas of Cantha, up to the Battle for the Jade Sea with Soo-Won."}}));
    CHECK(l.Reasons("callouts turtles arborstone kaineng messages metas", "end-of-dragons").size() == 3);
    CHECK(Is(l.Reasons("turtles turtl", "end-of-dragons"), {{EWhy::Macro, "Turtles"}}));
    CHECK(Is(l.Reasons("queensdale", "world-bosses"), {{EWhy::Map, "Queensdale"}}));
    CHECK(Is(l.Reasons("reminders", "guild-evening"), {{EWhy::Folder, "Reminders"}}));
    CHECK(Is(l.Reasons("made-up", "guild-evening"), {{EWhy::Author, "A made-up guild"}}));
    CHECK(Is(l.Reasons("cantha eod", "end-of-dragons"), {{EWhy::Tag, "eod"}, {EWhy::Tag, "cantha"}}));
    CHECK(Is(l.Reasons("world metas", "world-bosses"), {{EWhy::Type, "Metas and world bosses"}}));

    // Case and accents don't matter, in the pack or in the search.
    List accents = SampleList();
    accents.Packs[2].Name = "\xC3\x89l\xC3\xA9gie";
    const Library a(accents);
    CHECK(a.Found("elegie") == Ids{"world-bosses"} && a.Found("\xC3\xA9L\xC3\x89GIE") == Ids{"world-bosses"});
}

static void TestLocalNames()
{
    const LocalMaps german = {{1422, "Drachensturz"}, {15, "K\xC3\xB6nigintal"}, {99999, "Nirgendwo"}};
    CHECK(Library(SampleList()).Found("drachensturz").empty());
    Library l(SampleList(), german);
    CHECK(l.Found("drachensturz") == (Ids{"end-of-dragons", "end-of-dragons-de"}));
    CHECK(Is(l.Reasons("drachensturz", "end-of-dragons"), {{EWhy::Map, "Drachensturz"}}));
    CHECK(Is(l.Reasons("dragon's end", "end-of-dragons-de"), {{EWhy::Map, "Dragon's End"}})); // English still works
    CHECK(l.Found("dragons drachensturz").size() == 2); // one word in each
    CHECK(l.Found("nirgendwo").empty());

    // Another language: the names of the one before are gone.
    l.Texts.SetLocal(l.Packs, {{1422, "Fin du dragon"}});
    CHECK(l.Found("drachensturz").empty() && l.Found("fin du").size() == 2);

    // The types in the addon's language.
    Localization::Catalog cat;
    cat.Id = "de";
    cat.Texts["Guild"] = "Gilde";
    Localization::SetActive(&cat);
    l.Texts.SetLocal(l.Packs, {});
    Localization::SetActive(nullptr);
    CHECK(l.Found("gilde") == Ids{"guild-evening"});
    CHECK(Is(l.Reasons("gilde", "guild-evening"), {{EWhy::Type, "Gilde"}}));
}

static void TestFilters()
{
    List list = SampleList();
    json odd = Sample();
    odd["packs"][2]["type"] = "quaggans";
    list.Packs[2] = ReadList(odd.dump(), "").Packs[2];
    const Library l(std::move(list));

    Filter f;
    f.Language = "de";
    CHECK(l.Of(l.Rows(f)) == Ids{"end-of-dragons-de"});
    f = {};
    f.Type = "other";
    CHECK(l.Of(l.Rows(f)) == Ids{"world-bosses"});
    f = {};
    f.MapId = 1422;
    CHECK(l.Of(l.Rows(f)) == (Ids{"end-of-dragons", "end-of-dragons-de"}));
    f.Query = "xyzzy";
    CHECK(l.Rows(f).empty());
    f = {};
    f.MapId = 5;
    CHECK(l.Rows(f).empty());

    const std::map<std::string, int> mine = {{"world-bosses", 2}, {"end-of-dragons", 1}, {"no-such-pack", 1}};
    const std::map<std::string, int> none;
    f = {};
    f.Mine = &mine;
    for (const ESort sort : {ESort::Downloads, ESort::Newest, ESort::Name, ESort::Best}) // those with a newer version first
    {
        f.Sort = sort;
        CHECK(l.Of(l.Rows(f)) == (Ids{"end-of-dragons", "world-bosses"}));
    }
    f.Mine = &none;
    CHECK(l.Rows(f).empty());

    // "Only packs I don't have": what "Only my packs" leaves out, in the chosen order.
    f = {};
    const size_t all = l.Rows(f).size();
    f.NotMine = &mine;
    const Ids others = l.Of(l.Rows(f));
    CHECK(others.size() == all - 2);
    CHECK(std::find(others.begin(), others.end(), "end-of-dragons") == others.end());
    CHECK(std::find(others.begin(), others.end(), "world-bosses") == others.end());
    CHECK(std::find(others.begin(), others.end(), "end-of-dragons-de") != others.end());
    f.NotMine = &none; // no pack yet: all of them
    CHECK(l.Rows(f).size() == all);
    f.NotMine  = &mine; // with the other choices
    f.Language = "de";
    CHECK(l.Of(l.Rows(f)) == Ids{"end-of-dragons-de"});
    f = {};
    f.NotMine = &mine;
    f.Type    = "other";
    CHECK(l.Rows(f).empty());
}

static void TestOrder()
{
    List list;
    const auto add = [&list](const char* aId, const char* aName, size_t aDownloads, std::time_t aAdded)
    {
        Pack p;
        p.Id = aId;
        p.Name = aName;
        p.Downloads = aDownloads;
        p.Added = aAdded;
        list.Packs.push_back(std::move(p));
    };
    add("ten", "Boss 10", 5, 100);
    add("two", "boss 2", 5, 300);
    add("zoo", "Zoo", 9, 200);
    add("elegie", "\xC3\x89l\xC3\xA9gie", 0, 200);
    list.Packs[1].Score = 4.2; // "boss 2"
    list.Packs[3].Score = 4.7; // "Elegie"
    const Library l(std::move(list));
    Filter f;
    CHECK(l.Of(l.Rows(f)) == (Ids{"zoo", "two", "ten", "elegie"})); // most downloaded, then A-Z
    f.Sort = ESort::Newest;
    CHECK(l.Of(l.Rows(f)) == (Ids{"two", "elegie", "zoo", "ten"}));
    f.Sort = ESort::Name;
    CHECK(l.Of(l.Rows(f)) == (Ids{"two", "ten", "elegie", "zoo"}));
    f.Sort = ESort::Best; // the ones nobody rated last, A-Z
    CHECK(l.Of(l.Rows(f)) == (Ids{"elegie", "two", "ten", "zoo"}));
    f.Sort = ESort::Name;

    // An index of another list never makes it read past that list's end: with another number of packs
    // nothing is found, and with the same number a place that isn't there gives an empty text.
    const Library other(SampleList());
    CHECK(Find(l.Packs, Index(), f).empty() && Find(List(), other.Texts, f).empty());
    f.Query = "jade";
    CHECK(l.Packs.Packs.size() == other.Packs.Packs.size() && !Find(other.Packs, other.Texts, f).empty());
    for (const Row& r : Find(l.Packs, other.Texts, f))
        for (const Why& w : r.Reasons) CHECK(w.Text.empty());
}

// Every text has the first word and none has the second: each text is read once, not the rest of the
// pack for each of them (that took seconds, on the render thread).
static void TestSearchTime()
{
    List list;
    Pack p;
    p.Id = "many-names";
    p.Name = "Big"; // without the words: one that is in the name is not looked for further
    for (int i = 0; i < 200000; i++) p.Names.push_back({"a", EKind::Macro, 0});
    list.Packs.push_back(std::move(p));
    const Library l(std::move(list));
    Filter f;
    f.Query = "a zz";
    const auto start = std::chrono::steady_clock::now();
    CHECK(l.Rows(f).empty());
    const auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - start).count();
    std::printf("Pack library: two words over 200,000 names took %lld ms\n", static_cast<long long>(ms));
    CHECK(ms < 3000); // about 0.5 s in a Debug build; it was 10 s
}

static void TestIsNew()
{
    constexpr std::time_t kDay = 24 * 60 * 60;
    const std::time_t now = 1798300000;
    const auto isNew = [now](std::time_t aAdded)
    {
        Pack p;
        p.Added = aAdded;
        return IsNew(p, now);
    };
    CHECK(isNew(now - 29 * kDay) && !isNew(now - 31 * kDay) && !isNew(0) && isNew(now + 3600));
}

static void TestSettings()
{
    const auto read = [](const char* aText) { return SettingsFromJson(json::parse(aText)); };
    const auto isDefault = [](const Settings& s) { return s.Type.empty() && !s.Language && s.Sort == ESort::Downloads; };

    // Remembered: each kind of value, "All" languages too (not the same as never chosen).
    for (const ESort sort : {ESort::Downloads, ESort::Newest, ESort::Name, ESort::Best})
        for (const std::optional<std::string>& language : {std::optional<std::string>(), std::optional<std::string>(""), std::optional<std::string>("de")})
        {
            Settings s;
            s.Type     = "raids";
            s.Language = language;
            s.Sort     = sort;
            const Settings back = SettingsFromJson(json{{kSetting, ToJson(s)}});
            CHECK(back.Type == "raids" && back.Language == language && back.Sort == sort);
        }
    CHECK(read(R"({"packs":{"language":""}})").Language == std::string());

    // Anything else is the default, each value on its own.
    for (const char* bad : {"{}", "[]", R"({"packs":[]})", R"({"packs":{"type":1,"language":2,"sort":3}})",
                            R"({"packs":{"type":"none","language":"xx","sort":"worst"}})"})
        CHECK(isDefault(read(bad)));
    const Settings some = read(R"({"packs":{"type":"none","language":"fr","sort":1}})");
    CHECK(some.Type.empty() && some.Language == std::string("fr") && some.Sort == ESort::Downloads);

    // The folders the player said No to: at most 200, the last ones; one that isn't valid is skipped alone.
    Settings no;
    for (uint64_t i = 1; i <= PackLibrary::kMaxNotConnected + 5; i++) PackLibrary::DontConnect(no, i, "end-of-dragons");
    PackLibrary::DontConnect(no, 205, "end-of-dragons"); // twice is once
    CHECK(no.NotConnected.size() == PackLibrary::kMaxNotConnected);
    CHECK(!PackLibrary::IsNotConnected(no, 5, "end-of-dragons") && PackLibrary::IsNotConnected(no, 6, "end-of-dragons") &&
          PackLibrary::IsNotConnected(no, 205, "end-of-dragons") && !PackLibrary::IsNotConnected(no, 205, "world-bosses"));
    const Settings again = SettingsFromJson(json{{kSetting, ToJson(no)}});
    CHECK(again.NotConnected.size() == PackLibrary::kMaxNotConnected && PackLibrary::IsNotConnected(again, 205, "end-of-dragons") &&
          PackLibrary::IsNotConnected(again, 6, "end-of-dragons"));
    PackLibrary::ConnectAgain(no, 205, "end-of-dragons");
    CHECK(!PackLibrary::IsNotConnected(no, 205, "end-of-dragons") && no.NotConnected.size() == PackLibrary::kMaxNotConnected - 1);

    const Settings odd = read(R"({"packs":{"type":"raids","not_connected":[1,{},{"folder":"xyz","pack":"a-pack"},{"folder":"0","pack":"a-pack"},
        {"folder":"00000000000000001","pack":"a-pack"},{"folder":7,"pack":"a-pack"},{"folder":"10","pack":"../x"},{"folder":"10"},
        {"folder":"000000000000001a","pack":"a-pack","more":1},{"folder":"1a","pack":"a-pack"}]}})");
    CHECK(odd.Type == "raids" && odd.NotConnected.size() == 1 && PackLibrary::IsNotConnected(odd, 0x1a, "a-pack"));
    CHECK(read(R"({"packs":{"not_connected":{"folder":"1a","pack":"a-pack"}}})").NotConnected.empty());
    CHECK(!ToJson(Settings{}).contains("not_connected"));
    json many = json::array();
    for (int i = 1; i <= 300; i++) many.push_back({{"folder", std::to_string(i)}, {"pack", "a-pack"}});
    CHECK(SettingsFromJson(json{{kSetting, {{"not_connected", many}}}}).NotConnected.size() == PackLibrary::kMaxNotConnected);

    // The player's own stars: a wrong one is skipped alone, at most 500, and a full list still changes one it has.
    Settings mine;
    CHECK(PackLibrary::SetMyRating(mine, "end-of-dragons", 3) && PackLibrary::SetMyRating(mine, "end-of-dragons", 4));
    CHECK(!PackLibrary::SetMyRating(mine, "end-of-dragons", 0) && !PackLibrary::SetMyRating(mine, "end-of-dragons", 6) &&
          !PackLibrary::SetMyRating(mine, "../x", 4));
    const Settings stars = SettingsFromJson(json{{kSetting, ToJson(mine)}});
    CHECK(stars.MyRatings.size() == 1 && stars.MyRatings.at("end-of-dragons") == 4);
    const Settings oddStars = read(R"({"packs":{"type":"raids","my_ratings":{"a-pack":5,"../x":4,"b-pack":0,"c-pack":6,"d-pack":"4","e-pack":1.5,"f-pack":-2}}})");
    CHECK(oddStars.Type == "raids" && oddStars.MyRatings.size() == 1 && oddStars.MyRatings.at("a-pack") == 5);
    CHECK(read(R"({"packs":{"my_ratings":[5]}})").MyRatings.empty() && !ToJson(Settings{}).contains("my_ratings"));
    json manyStars = json::object();
    for (int i = 0; i <= static_cast<int>(PackLibrary::kMaxMyRatings); i++) manyStars["pack-" + std::to_string(1000 + i)] = 2u;
    Settings full = SettingsFromJson(json{{kSetting, {{"my_ratings", manyStars}}}});
    CHECK(full.MyRatings.size() == PackLibrary::kMaxMyRatings);
    CHECK(!PackLibrary::SetMyRating(full, "one-more", 5) && PackLibrary::SetMyRating(full, "pack-1000", 5) && full.MyRatings.at("pack-1000") == 5);

    MacroTree::Tree tree; // folders that are gone are forgotten when it's saved
    const MacroTree::Node* folder = tree.AddFolder(nullptr, "Mine").Target;
    const MacroTree::Node* macro = tree.AddMacro(nullptr, "Hello").Target;
    CHECK(folder && macro);
    if (folder && macro)
    {
        Settings some2;
        PackLibrary::DontConnect(some2, folder->Id, "a-pack");
        PackLibrary::DontConnect(some2, macro->Id, "a-pack");
        PackLibrary::DontConnect(some2, folder->Id ^ 1, "a-pack");
        PackLibrary::ForgetGoneFolders(some2, tree);
        CHECK(some2.NotConnected.size() == 1 && PackLibrary::IsNotConnected(some2, folder->Id, "a-pack"));
    }

    // Never chosen: the addon's language, when the library has it.
    CHECK(LanguageFor({}, "de") == "de" && LanguageFor({}, "zh-tw") == "zh" && LanguageFor({}, "pl") == "en" && LanguageFor({}, "other") == "en");
    // A language with a region is its own in the library ("pt-br"), else the language without it.
    CHECK(LanguageFor({}, "pt-br") == "pt-br" && LanguageFor({}, "de-at") == "de" && LanguageFor({}, "pt-pt") == "en");
    CHECK(LanguageFor(std::string(), "de").empty() && LanguageFor(std::string("fr"), "de") == "fr");
}

static void TestOwned()
{
    using namespace MacroTree;
    const auto mark = [](const char* aId, int aVersion, const char* aName) {
        return std::make_shared<const PackMark::Mark>(PackMark::Mark{aId, aVersion, aName, "Someone"});
    };
    Tree t;
    CHECK(OwnedIn(t).empty());
    Node* mine = t.AddFolder(nullptr, "Mine").Target;
    Node* deep = t.AddFolder(mine, "Renamed").Target;
    deep->Pack = mark("end-of-dragons", 2, "End of Dragons");
    Node* older = t.AddFolder(&t.Chains(), "Copy").Target;
    older->Pack = mark("end-of-dragons", 1, "End of Dragons");
    Node* gone = t.AddFolder(&t.Scheduled(), "Gone").Target;
    gone->Pack = mark("gone-pack", 4, "\xC3\x89quipe Gone");
    Node* binned = t.AddFolder(nullptr, "Binned").Target;
    binned->Pack = mark("in-the-bin", 1, "Binned");
    CHECK(t.MoveToTrash(*binned, "").Ok);

    const Owned owned = OwnedIn(t);
    CHECK(owned.size() == 2 && owned.count("in-the-bin") == 0);
    // The first folder found, in the library's order, and the oldest version of all copies.
    const auto eod = owned.find("end-of-dragons");
    CHECK(eod != owned.end() && eod->second.FolderId == deep->Id && eod->second.Version == 1 && eod->second.Name == "End of Dragons");
    CHECK(VersionsOf(owned) == (std::map<std::string, int>{{"end-of-dragons", 1}, {"gone-pack", 4}}));

    // What's no longer in the library's list, by name, for every word of the search.
    const List list = ReadList(ReadSample("packs_list.json"), "");
    const auto ids = [&](const char* aQuery) { return NotListed(list, owned, aQuery); };
    CHECK(ids("") == std::vector<std::string>{"gone-pack"} && ids("  gone EQUIPE ") == std::vector<std::string>{"gone-pack"});
    CHECK(ids("dragons").empty() && ids("gone dragons").empty());
}

static void TestNameRows()
{
    using MacroTree::ESection;
    const auto name = [](EKind aKind, int aLevel, ESection aSection) {
        Name n;
        n.Kind    = aKind;
        n.Level   = static_cast<uint8_t>(aLevel);
        n.Section = aSection;
        return n;
    };
    // "*" is a heading; the rest are places in the names.
    const auto shown = [](const std::vector<Name>& aNames, const std::vector<char>& aOpen) {
        std::string out;
        for (const NameRow& r : NameRows(aNames, aOpen)) out += (r.Heading ? "*" : "") + std::to_string(r.Name) + " ";
        return out;
    };
    const std::vector<Name> names = {
        name(EKind::Folder, 0, ESection::Library), name(EKind::Macro, 1, ESection::Library),
        name(EKind::Folder, 1, ESection::Library), name(EKind::Macro, 2, ESection::Library),
        name(EKind::Folder, 0, ESection::Chains),  name(EKind::Folder, 1, ESection::Chains),
        name(EKind::Chain, 2, ESection::Chains),   name(EKind::Macro, 3, ESection::Chains),
        name(EKind::Chain, 2, ESection::Chains),   name(EKind::Macro, 3, ESection::Chains),
    };
    // At first: the top folders, and the way to the first chain and the chain itself.
    const std::vector<char> open = OpenAtFirst(names);
    CHECK(open == (std::vector<char>{1, 0, 0, 0, 1, 1, 1, 0, 0, 0}));
    CHECK(shown(names, open) == "0 1 2 *4 4 5 6 7 8 ");
    CHECK(shown(names, std::vector<char>(names.size(), 0)) == "0 *4 4 ");
    CHECK(shown(names, std::vector<char>(names.size(), 1)) == "0 1 2 3 *4 4 5 6 7 8 9 ");
    // A closed folder hides what's open inside it.
    CHECK(shown(names, {0, 0, 1, 0, 0, 1, 1, 0, 1, 0}) == "0 *4 4 ");
    CHECK(OpenAtFirst({}).empty() && NameRows({}, {}).empty());
    CHECK(shown(names, {}) == "0 *4 4 "); // open marks of another pack: closed, never past the end
}

// A downloaded file on its way into the import preview: the list's mark, also for a file without one
// (version 1 of our own packs), on every top folder and nothing else.
static void TestForImport()
{
    using namespace MacroTree;
    Pack pack;
    pack.Id      = "two-parts";
    pack.Version = 2;
    pack.Name    = "Two parts";
    pack.Author  = "The list";
    for (const char* mark : {"", R"("pack":{"id":"two-parts","version":2,"name":"Something else","author":"Nobody"},)"})
    {
        const std::string text = std::string(R"({"format":3,"kind":"export",)") + mark + R"("root":{"children":[{"type":"folder","name":"A","children":[
            {"type":"folder","name":"Inside","children":[]},{"type":"macro","name":"M","lines":[]}]}]},
            "chains":{"children":[{"type":"folder","name":"A","children":[{"type":"chain","name":"C","children":[]}]}]}})";
        auto file = std::make_shared<Exchange::Package>();
        CHECK(CheckFile(text, pack.Id, 2, 0, "", *file).empty());
        const Exchange::Package ready = ForImport(std::move(file), pack);
        CHECK(ready.Ok() && ready.Kind == Exchange::ESource::PackLibrary && ready.Source == "Two parts");
        for (const ESection section : {ESection::Library, ESection::Chains})
        {
            const Node* top = TopFolder(ready, section);
            CHECK(top && top->Pack && top->Pack->Id == "two-parts" && top->Pack->Version == 2 && top->Pack->Name == "Two parts" &&
                  top->Pack->Author == "The list");
            CHECK(top && !top->Children.empty() && !top->Children[0]->Pack);
        }
        CHECK(TopFolder(ready, ESection::Scheduled) == nullptr);
    }
    CHECK(!ForImport(nullptr, pack).Ok()); // nothing to import, and it says so
}

// Get packs doesn't take schedule chains yet (docs/design.md, "Schedule chains", "Packs, later"): a pack
// with one is refused whole, never half shown.
static void TestScheduleChainsRefused()
{
    const std::string head = R"({"format":4,"kind":"export","root":{"children":[{"type":"folder","name":"A","children":[]}]})";
    const auto refused = [](const std::string& aText) {
        Exchange::Package out;
        return !CheckFile(aText, "two-parts", 2, 0, "", out).empty() && out.Items.Root().Children.empty();
    };
    CHECK(!refused(head + "}"));
    CHECK(refused(head + R"(,"schedule_chains":{"children":[{"type":"folder","name":"A","children":[]}]}})"));
    CHECK(refused(head + R"(,"schedule_chains":{"children":[{"type":"schedule_chain","name":"C","children":[]}]}})"));
}

void RunPackLibraryTests()
{
    TestForImport();
    TestScheduleChainsRefused();
    TestSettings();
    TestOwned();
    TestNameRows();
    TestSearch();
    TestLocalNames();
    TestFilters();
    TestSearchTime();
    TestOrder();
    TestIsNew();
    TestList();
    TestBadEntries();
    TestKeptEntries();
    TestBadLists();
    TestNeedsNewerAddon();
    TestNamesAndAddresses();
}
