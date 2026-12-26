// SPDX-License-Identifier: LGPL-3.0-only
// Tests for src/PackFetch.* (the pack library's download thread, with a made-up getter: nothing here
// uses the internet) and PackLibrary::CheckFile (what a downloaded pack must be).

#include <atomic>
#include <chrono>
#include <fstream>
#include <functional>
#include <iterator>
#include <map>
#include <mutex>
#include <optional>
#include <set>
#include <stdexcept>
#include <string>
#include <thread>
#include <vector>

#include <nlohmann/json.hpp>

#include "Exchange.h"
#include "Http.h"
#include "Localization.h"
#include "MacroTree.h"
#include "PackFetch.h"
#include "PackLibrary.h"
#include "Sha256.h"
#include "TestCheck.h"

namespace
{
    using nlohmann::json;
    using MacroTree::ESection;
    using Clock = std::chrono::steady_clock;

    constexpr const char* kSite = "https://marthisdil.github.io/GW2_Chat_Messages_Macro_Packs/";

    // An export of a tree the caller fills.
    json Export(const std::function<void(MacroTree::Tree&)>& aFill)
    {
        MacroTree::Tree tree;
        aFill(tree);
        std::vector<const MacroTree::Node*> nodes;
        for (const MacroTree::Node* top : {&tree.Root(), &tree.Chains(), &tree.Scheduled()})
            for (const auto& c : top->Children) nodes.push_back(c.get());
        return Exchange::ExportJson(nodes);
    }

    MacroTree::Node* Chain(MacroTree::Tree& aTree, MacroTree::Node* aParent)
    {
        MacroTree::Node* chain = aTree.AddChain(aParent, "Gang War").Target;
        aTree.AddMacro(chain, "Formup");
        return chain;
    }

    json Eod() // one folder in Chains, as every published pack: no mark
    {
        return Export([](MacroTree::Tree& t) { Chain(t, t.AddFolder(&t.Chains(), "End of Dragons").Target); });
    }

    std::string Marked(json aPack, const char* aId, int aVersion)
    {
        aPack["pack"] = {{"author", "Chat Messages"}, {"id", aId}, {"name", "End of Dragons"}, {"version", aVersion}};
        return aPack.dump();
    }

    const std::string& EodV1()
    {
        static const std::string s_Text = Eod().dump();
        return s_Text;
    }
    const std::string& EodV2()
    {
        static const std::string s_Text = Marked(Eod(), "end-of-dragons", 2);
        return s_Text;
    }

    PackLibrary::Pack EodInList()
    {
        PackLibrary::Pack p;
        p.Id = "end-of-dragons";
        p.Name = "End of Dragons";
        p.Version = 2;
        p.Size = EodV2().size();
        p.Sha256 = Sha256::Hex(EodV2());
        return p;
    }

    std::string ReadSample(const char* aName)
    {
        std::ifstream in(std::string("tests/samples/") + aName, std::ios::binary);
        return {std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>()};
    }

    // The made-up web: answers by address, and what was asked for.
    struct Web
    {
        struct Asked { std::string Url; Http::Options Options; };

        std::mutex                         Mutex;
        std::map<std::string, std::string> Pages;
        std::vector<Asked>                 Asks;
        std::atomic<bool>                  Hang{false};  // waits until it's told to stop
        std::atomic<bool>                  Throw{false};
        std::atomic<int>                   Hanging{0};

        Http::Response Get(const std::string& aUrl, const Http::Options& aOptions)
        {
            {
                const std::lock_guard<std::mutex> lock(Mutex);
                Asks.push_back({aUrl, aOptions});
            }
            Http::Response r;
            if (Throw) throw std::runtime_error("no");
            if (Hang)
            {
                Hanging++;
                while (Hang && !aOptions.Stopped()) std::this_thread::sleep_for(std::chrono::milliseconds(5));
                Hanging--;
            }
            if (aOptions.Stopped())
            {
                r.Cancelled = true;
                r.Error = "stopped";
                return r;
            }
            const std::lock_guard<std::mutex> lock(Mutex);
            const auto page = Pages.find(aUrl);
            r.Status = page == Pages.end() ? 404 : 200;
            if (page == Pages.end()) r.Error = "HTTP 404";
            else r.Body = page->second;
            return r;
        }

        std::vector<std::string> Urls()
        {
            const std::lock_guard<std::mutex> lock(Mutex);
            std::vector<std::string> out;
            for (const Asked& a : Asks) out.push_back(a.Url);
            return out;
        }
    };

    template <typename F>
    bool WaitFor(F&& aDone)
    {
        for (int i = 0; i < 2000; i++)
        {
            if (aDone()) return true;
            std::this_thread::sleep_for(std::chrono::milliseconds(5));
        }
        return false;
    }

    std::optional<PackFetch::ListAnswer> WaitList()
    {
        std::optional<PackFetch::ListAnswer> a;
        WaitFor([&] { a = PackFetch::TakeList(); return a.has_value(); });
        return a;
    }

    std::optional<PackFetch::PackAnswer> WaitPack()
    {
        std::optional<PackFetch::PackAnswer> a;
        WaitFor([&] { a = PackFetch::TakePack(); return a.has_value(); });
        return a;
    }
}

static void TestCheckFile()
{
    const std::string sha = Sha256::Hex(EodV2());
    const size_t size = EodV2().size();
    const auto check = [](const std::string& aText, int aVersion, size_t aSize, const std::string& aSha, Exchange::Package* aOut = nullptr)
    {
        Exchange::Package out;
        const std::string why = PackLibrary::CheckFile(aText, "end-of-dragons", aVersion, aSize, aSha, out);
        CHECK(why.empty() || out.Items.Chains().Children.empty()); // nothing of a refused file is handed out
        if (aOut) *aOut = std::move(out);
        return why;
    };
    const auto refused = [&check](const std::string& aText) // as version 2, with a size and hash that fit
    {
        return !check(aText, 2, aText.size(), Sha256::Hex(aText)).empty();
    };

    Exchange::Package pack;
    CHECK(check(EodV2(), 2, size, sha, &pack).empty());
    const MacroTree::Node* top = PackLibrary::TopFolder(pack, ESection::Chains);
    CHECK(top && top->Name == "End of Dragons" && top->Children.size() == 1);
    CHECK(!PackLibrary::TopFolder(pack, ESection::Library) && !PackLibrary::TopFolder(pack, ESection::Scheduled));

    const char* notTheOne = TR("The file isn't the one in the list. Click Check for updates and try again.");
    std::string changed = EodV2();
    changed[changed.find("Formup")] = 'D';
    CHECK(check(changed, 2, size, sha) == notTheOne);
    CHECK(check(EodV2(), 2, size + 1, sha) == notTheOne);
    CHECK(check(EodV2() + " ", 2, size, sha) == notTheOne);

    CHECK(refused("not JSON") && refused("[]") && refused("{}") && refused(""));
    CHECK(refused(Marked(Eod(), "heart-of-thorns", 2)));
    CHECK(refused(Marked(Eod(), "end-of-dragons", 3)));
    json noMark = Eod(), library = Eod(), newer = Eod();
    noMark["pack"] = "end-of-dragons";
    library["kind"] = "library";
    newer["format"] = 99;
    CHECK(refused(noMark.dump()) && refused(library.dump()) && refused(newer.dump()));
    CHECK(refused(EodV2() + std::string(PackLibrary::kMaxPackBytes, ' ')));

    // One plain folder in each section it needs, nothing else.
    CHECK(refused(Marked(Export([](MacroTree::Tree& t) {
        Chain(t, t.AddFolder(&t.Chains(), "One").Target);
        Chain(t, t.AddFolder(&t.Chains(), "Two").Target);
    }), "end-of-dragons", 2)));
    CHECK(refused(Marked(Export([](MacroTree::Tree& t) { t.AddMacro(nullptr, "Hello"); }), "end-of-dragons", 2)));
    CHECK(refused(Marked(Export([](MacroTree::Tree& t) { Chain(t, &t.Chains()); }), "end-of-dragons", 2)));
    CHECK(!refused(Marked(Export([](MacroTree::Tree& t) {
        Chain(t, t.AddFolder(&t.Chains(), "End of Dragons").Target);
        t.AddMacro(t.AddFolder(nullptr, "End of Dragons").Target, "Hello");
    }), "end-of-dragons", 2)));

    // An older version, to compare with: the list has no size and hash for it. Version 1 of our packs
    // has no mark; a file that says it's another version isn't it.
    CHECK(check(EodV1(), 1, 0, "").empty());
    CHECK(!check(EodV2(), 1, 0, "").empty());
}

static void TestLoadList()
{
    Web web;
    PackFetch::SetGetter([&web](const std::string& aUrl, const Http::Options& aOptions) { return web.Get(aUrl, aOptions); });
    std::this_thread::sleep_for(std::chrono::milliseconds(50));
    CHECK(web.Urls().empty() && !PackFetch::ListBusy() && !PackFetch::TakeList()); // nothing by itself

    const std::string packs = std::string(kSite) + "packs.json", ratings = std::string(kSite) + "ratings.json";
    web.Pages = {{packs, ReadSample("packs_list.json")}, {ratings, ReadSample("packs_ratings.json")}};
    PackFetch::LoadList();
    PackFetch::LoadList(); // nothing while one is on its way
    CHECK(PackFetch::ListBusy());
    auto answer = WaitList();
    CHECK(answer && answer->Error.empty() && answer->List && answer->List->Packs.size() == 4 && answer->Index);
    CHECK(!PackFetch::ListBusy() && !PackFetch::TakeList());
    CHECK(web.Urls() == (std::vector<std::string>{packs, ratings}));
    for (const Web::Asked& a : web.Asks)
        CHECK(a.Options.HttpsOnly && a.Options.StepMs == 10000 && a.Options.TotalMs == 60000 &&
              a.Options.MaxBytes == PackLibrary::kMaxListBytes && a.Options.Stopped);
    if (answer && answer->List)
    {
        PackLibrary::Filter f;
        f.Query = "soo-won";
        const auto rows = PackLibrary::Find(*answer->List, *answer->Index, f);
        CHECK(rows.size() == 2 && answer->List->Packs[rows[0].Pack].Downloads == 10);
    }

    web.Pages.erase(ratings); // no numbers: still a list
    PackFetch::LoadList();
    answer = WaitList();
    CHECK(answer && answer->Error.empty() && answer->List && answer->List->Packs[0].Downloads == 0);

    web.Pages[packs] = "nonsense";
    PackFetch::LoadList();
    answer = WaitList();
    CHECK(answer && !answer->Error.empty() && !answer->List && !answer->Index);

    web.Pages.clear();
    PackFetch::LoadList();
    answer = WaitList();
    CHECK(answer && answer->Error.find("HTTP 404") != std::string::npos && !answer->List);
    PackFetch::Shutdown();
}

static void TestGetPack()
{
    Web web;
    PackFetch::SetGetter([&web](const std::string& aUrl, const Http::Options& aOptions) { return web.Get(aUrl, aOptions); });
    const PackLibrary::Pack eod = EodInList();
    const std::string v1 = PackLibrary::FileUrl(eod.Id, 1), v2 = PackLibrary::FileUrl(eod.Id, 2);
    web.Pages = {{v1, EodV1()}, {v2, EodV2()}};

    uint64_t ask = PackFetch::GetPack(eod);
    CHECK(ask != 0 && PackFetch::PackBusy());
    auto answer = WaitPack();
    CHECK(answer && answer->Ask == ask && answer->Error.empty() && answer->Pack.Id == eod.Id);
    CHECK(answer && answer->Versions.size() == 1 && answer->Versions.count(2) && answer->Versions[2]);
    CHECK(!PackFetch::PackBusy() && !PackFetch::TakePack());
    CHECK(web.Urls() == std::vector<std::string>{v2});
    CHECK(web.Asks[0].Options.HttpsOnly && web.Asks[0].Options.TotalMs == 60000 &&
          web.Asks[0].Options.MaxBytes == PackLibrary::kMaxPackBytes);

    web.Asks.clear();
    PackFetch::GetPack(eod, {1, 2}); // the newest is asked for once
    answer = WaitPack();
    CHECK(answer && answer->Error.empty() && answer->Versions.size() == 2 && answer->Versions.count(1));
    CHECK(web.Urls() == (std::vector<std::string>{v2, v1}));

    web.Pages.erase(v1); // an older version that's gone, or isn't what it says, is only left out
    PackFetch::GetPack(eod, {1});
    answer = WaitPack();
    CHECK(answer && answer->Error.empty() && answer->Versions.size() == 1 && answer->Versions.count(2));
    web.Pages[v1] = EodV2();
    PackFetch::GetPack(eod, {1});
    answer = WaitPack();
    CHECK(answer && answer->Error.empty() && answer->Versions.size() == 1);

    web.Pages[v2] = EodV1(); // not the file the list names
    PackFetch::GetPack(eod, {1});
    answer = WaitPack();
    CHECK(answer && answer->Error == TR("The file isn't the one in the list. Click Check for updates and try again.") &&
          answer->Versions.empty());
    web.Pages.clear();
    PackFetch::GetPack(eod, {1});
    answer = WaitPack();
    CHECK(answer && answer->Error == TR("This pack isn't in the library any more. Click Check for updates."));

    PackLibrary::Pack bad = eod;
    bad.Id = "../x";
    web.Asks.clear();
    PackFetch::GetPack(bad);
    answer = WaitPack();
    CHECK(answer && !answer->Error.empty() && web.Urls().empty());
    bad = eod;
    bad.Sha256.clear(); // the newest is never taken unchecked
    web.Pages[v2] = EodV2();
    PackFetch::GetPack(bad);
    answer = WaitPack();
    CHECK(answer && !answer->Error.empty() && answer->Versions.empty());
    PackFetch::Shutdown();
}

static void TestStopping()
{
    Web web;
    PackFetch::SetGetter([&web](const std::string& aUrl, const Http::Options& aOptions) { return web.Get(aUrl, aOptions); });
    const PackLibrary::Pack eod = EodInList();
    web.Pages = {{PackLibrary::FileUrl(eod.Id, 2), EodV2()},
                 {std::string(kSite) + "packs.json", ReadSample("packs_list.json")}};

    // A second ask replaces the first, also while that one is being downloaded.
    web.Hang = true;
    const uint64_t first = PackFetch::GetPack(eod);
    CHECK(WaitFor([&] { return web.Hanging == 1; }));
    PackLibrary::Pack other = eod;
    other.Name = "The second ask";
    const uint64_t second = PackFetch::GetPack(other);
    CHECK(second != first);
    CHECK(WaitFor([&] { return web.Urls().size() == 2; }));
    web.Hang = false;
    auto answer = WaitPack();
    CHECK(answer && answer->Ask == second && answer->Pack.Name == "The second ask" && answer->Error.empty());
    CHECK(!PackFetch::TakePack());

    // An answer that wasn't taken yet doesn't outlive the next ask or Cancel.
    PackFetch::GetPack(eod);
    CHECK(WaitFor([] { return !PackFetch::PackBusy(); }));
    PackFetch::Cancel();
    CHECK(!PackFetch::TakePack());

    // Cancel stops the pack, not the list.
    web.Hang = true;
    PackFetch::GetPack(eod);
    CHECK(WaitFor([&] { return web.Hanging == 1; }));
    PackFetch::LoadList();
    PackFetch::Cancel();
    CHECK(!PackFetch::PackBusy() && PackFetch::ListBusy());
    web.Hang = false;
    const auto list = WaitList();
    CHECK(list && list->List && !PackFetch::TakePack());

    // Unloading during a download: at once, and nothing is left for the next load.
    web.Hang = true;
    PackFetch::LoadList();
    PackFetch::GetPack(eod);
    CHECK(WaitFor([&] { return web.Hanging == 1; }));
    const auto start = Clock::now();
    PackFetch::Shutdown();
    CHECK(Clock::now() - start < std::chrono::seconds(1));
    CHECK(!PackFetch::ListBusy() && !PackFetch::PackBusy() && !PackFetch::TakeList() && !PackFetch::TakePack());
    PackFetch::Shutdown(); // twice does nothing

    web.Hang = false; // the addon was loaded again
    PackFetch::LoadList();
    CHECK(WaitList().has_value());

    // Nothing leaves the thread as an exception, and it goes on.
    web.Throw = true;
    PackFetch::GetPack(eod);
    answer = WaitPack();
    CHECK(answer && !answer->Error.empty() && answer->Versions.empty());
    PackFetch::LoadList();
    const auto failed = WaitList();
    CHECK(failed && !failed->Error.empty() && !failed->List);
    web.Throw = false;
    PackFetch::GetPack(eod);
    answer = WaitPack();
    CHECK(answer && answer->Error.empty() && answer->Versions.size() == 1);
    PackFetch::Shutdown();
}

void RunPackFetchTests()
{
    TestCheckFile();
    TestLoadList();
    TestGetPack();
    TestStopping();
    PackFetch::SetGetter(nullptr);
}
