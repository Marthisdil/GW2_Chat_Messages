// SPDX-License-Identifier: LGPL-3.0-only
// The meta chain packs in packs/<language>/ (docs/design.md, "Chain packs in four languages";
// built by tools/meta_pack/), which hold nothing but packs a player imports. The rules for a pack
// are in tools/pack_check/OfficialPacks.*, which the macro pack library uses too: here they're run on
// every pack, and tried on packs broken on purpose.

#include <filesystem>
#include <fstream>
#include <functional>
#include <map>
#include <set>
#include <string>
#include <vector>

#include <nlohmann/json.hpp>

#include "OfficialPacks.h"
#include "TestCheck.h"

namespace fs = std::filesystem;
using nlohmann::json;
using OfficialPacks::File;

namespace
{
    // "heart-of-thorns" from packs/en/heart-of-thorns.json and packs/de/heart-of-thorns_de.json; empty
    // when the file isn't named for its language.
    std::string PackName(const fs::path& aPath, const std::string& aLang)
    {
        const std::string stem = aPath.stem().string();
        if (aLang == "en") return stem.find_first_of("_.") == std::string::npos ? stem : "";
        const std::string end = "_" + aLang;
        return stem.size() > end.size() && stem.compare(stem.size() - end.size(), end.size(), end) == 0
                   ? stem.substr(0, stem.size() - end.size()) : "";
    }

    const fs::path kEnglish = fs::path("packs") / "en" / "heart-of-thorns.json";
    const fs::path kGerman  = fs::path("packs") / "de" / "heart-of-thorns_de.json";

    // A copy of a pack with a change made to its folder of chains.
    fs::path Changed(const fs::path& aFrom, const std::string& aName, const std::function<void(json&)>& aChange)
    {
        std::ifstream in(aFrom, std::ios::binary);
        json pack = json::parse(in, nullptr, false);
        CHECK(pack.is_object());
        if (pack.is_object()) aChange(pack["chains"]["children"][0]);
        const fs::path dir = fs::path("build") / "tests" / "official";
        fs::create_directories(dir);
        const fs::path file = dir / (aName + ".json");
        std::ofstream(file, std::ios::binary) << pack.dump(2);
        return file;
    }

    // Whether there are problems, each about aFile, and one of them says aPart.
    bool Problem(const std::vector<File>& aFiles, const fs::path& aFile, const std::string& aPart)
    {
        const std::vector<std::string> problems = OfficialPacks::Check(aFiles);
        bool found = false;
        for (const std::string& p : problems)
        {
            if (p.compare(0, aFile.string().size(), aFile.string()) != 0) return false;
            if (p.find(aPart) != std::string::npos) found = true;
        }
        return found;
    }

    void TestBrokenPacks()
    {
        const File english{kEnglish, "heart-of-thorns", "en"}, german{kGerman, "heart-of-thorns", "de"};
        CHECK(OfficialPacks::Check({english, german}).empty());

        const auto broken = [&](const std::string& aName, const std::string& aPart, const std::function<void(json&)>& aChange) {
            const fs::path f = Changed(kEnglish, aName, aChange);
            return Problem({{f, "heart-of-thorns", "en"}}, f, aPart);
        };
        CHECK(broken("squad_first", "map chat", [](json& f) { f["children"][0]["children"][0]["lines"][0]["channel"] = "squad"; }));
        CHECK(broken("say_later", "squad chat", [](json& f) { f["children"][0]["children"][1]["lines"][0]["channel"] = "say"; }));
        CHECK(broken("broadcast", "broadcast", [](json& f) { f["children"][0]["children"][1]["lines"][0]["squad_broadcast"] = true; }));
        CHECK(broken("no_note", "note", [](json& f) { f["children"][0].erase("chain_note"); }));
        CHECK(broken("two_maps", "one map", [](json& f) { f["children"][0]["map_ids"].push_back(15); }));
        CHECK(broken("one_step", "two steps", [](json& f) { json& steps = f["children"][0]["children"]; while (steps.size() > 1) steps.erase(1); }));
        CHECK(broken("too_long", "too long", [](json& f) { f["children"][0]["children"][0]["lines"][0]["message"] = std::string(200, 'a'); }));
        CHECK(broken("star", "typed", [](json& f) { f["children"][0]["children"][0]["lines"][0]["message"] = "\xE2\x98\x85"; }));
        CHECK(broken("accent", "typed", [](json& f) { f["children"][0]["children"][0]["lines"][0]["message"] = "\xC3\xA9"; }));
        CHECK(broken("marked", "(DE)", [](json& f) { f["name"] = "Heart of Thorns (DE)"; }));
        CHECK(broken("macro_note", "note", [](json& f) { f["children"][0]["children"][0]["note"] = "x"; }));

        // Translated packs: marked with their language, and like the English one.
        const fs::path unmarked = Changed(kGerman, "unmarked_de", [](json& f) { f["name"] = "Heart of Thorns"; });
        CHECK(Problem({english, {unmarked, "heart-of-thorns", "de"}}, unmarked, "(DE)"));
        const fs::path fewer = Changed(kGerman, "fewer_de", [](json& f) { f["children"].erase(0); });
        CHECK(Problem({english, {fewer, "heart-of-thorns", "de"}}, fewer, "English"));
        const fs::path otherMap = Changed(kGerman, "other_map_de", [](json& f) { f["children"][0]["map_ids"][0] = 15; });
        CHECK(Problem({english, {otherMap, "heart-of-thorns", "de"}}, otherMap, "English"));
        CHECK(Problem({german}, kGerman, "no English pack"));
        CHECK(Problem({{kEnglish, "heart-of-thorns", "xx"}}, kEnglish, "language"));
        // A language that has some of the packs has all of them.
        const File world{fs::path("packs") / "en" / "world-bosses.json", "world-bosses", "en"};
        CHECK(Problem({english, world, german}, world.Path, "no \"de\" version"));

        // Two packs with the same folder, and files that aren't packs.
        const fs::path twin = Changed(kEnglish, "twin", [](json&) {});
        CHECK(Problem({english, {twin, "twin", "en"}}, twin, "same folder name"));
        const fs::path missing = fs::path("build") / "tests" / "official" / "missing.json";
        fs::remove(missing);
        CHECK(Problem({{missing, "missing", "en"}}, missing, ""));
    }
}

void RunPackTests()
{
    // Run from the repository root (tools\run_tests.ps1).
    std::map<std::string, std::set<std::string>> packs; // language -> pack names
    std::vector<File> files;
    for (const auto& dir : fs::directory_iterator("packs"))
    {
        const std::string lang = dir.path().filename().string();
        CHECK(dir.is_directory()); // only language folders in packs/ (OfficialPacks knows which)
        if (!dir.is_directory()) continue;
        for (const auto& e : fs::directory_iterator(dir.path()))
        {
            const std::string name = PackName(e.path(), lang);
            CHECK(e.is_regular_file() && e.path().extension() == ".json" && !name.empty()); // only packs in there
            if (!e.is_regular_file() || name.empty()) continue;
            packs[lang].insert(name);
            files.push_back({e.path(), name, lang});
        }
    }
    CHECK(packs.size() == 4 && packs["en"].size() == 12);
    for (const auto& [lang, names] : packs) CHECK(names == packs["en"]);
    for (const std::string& problem : OfficialPacks::Check(files))
    {
        std::printf("%s\n", problem.c_str());
        CHECK(!"a pack breaks a rule (above)");
    }
    TestBrokenPacks();
}
