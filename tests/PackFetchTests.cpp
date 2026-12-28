// SPDX-License-Identifier: LGPL-3.0-only
// Tests for src/PackFetch.* (the pack library's download thread, with a made-up getter: nothing here
// uses the internet) and PackLibrary::CheckFile (what a downloaded pack must be).

#include <atomic>
#include <chrono>
#include <fstream>
#include <functional>
#include <initializer_list>
#include <iterator>
#include <map>
#include <memory>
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
#include "PackConnect.h"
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
        std::string                        Offline; // this address has no internet
        std::atomic<bool>                  Hang{false};  // waits until it's told to stop, or Hang is off again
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
            if (!Offline.empty() && aUrl == Offline)
            {
                r.Error = "no internet";
                return r;
            }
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
    web.Hang = true; // busy can only be checked while the answer is held back
    PackFetch::LoadList();
    PackFetch::LoadList(); // nothing while one is on its way
    CHECK(PackFetch::ListBusy());
    web.Hang = false;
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
        CHECK(answer->Names != nullptr);
        MacroTree::Tree tree; // the names are this list's: a pack's folder is found by them
        Chain(tree, tree.AddFolder(&tree.Chains(), "Mine").Target);
        if (answer->Names) CHECK(PackConnect::Find(tree, *answer->List, *answer->Names).size() <= 1);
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

    web.Hang = true;
    uint64_t ask = PackFetch::GetPack(eod);
    CHECK(ask != 0 && PackFetch::PackBusy());
    web.Hang = false;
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

// A pack in many versions: macro n has the text of the last version up to this one that changed it.
// Made once: every export gets new ids, and the list has the file's hash.
static std::string Version(int aVersion, bool aMark = true)
{
    static std::map<int, std::string> s_Marked;
    if (aMark && s_Marked.count(aVersion)) return s_Marked[aVersion];
    const json pack = Export([aVersion](MacroTree::Tree& t)
    {
        MacroTree::Node* chain = Chain(t, t.AddFolder(&t.Chains(), "End of Dragons").Target);
        for (int i = 1; chain && i <= 20; i++)
            if (MacroTree::Node* m = t.AddMacro(chain, "Macro " + std::to_string(i)).Target)
                m->Lines = {{MacroTree::EChannel::Squad, i <= aVersion ? "New" : "Old", "", false}};
    });
    if (!aMark) return pack.dump();
    return s_Marked[aVersion] = Marked(pack, "end-of-dragons", aVersion);
}

static void TestConnect()
{
    Web web;
    PackFetch::SetGetter([&web](const std::string& aUrl, const Http::Options& aOptions) { return web.Get(aUrl, aOptions); });
    const auto url = [](int v) { return PackLibrary::FileUrl("end-of-dragons", v); };
    const auto publish = [&](std::initializer_list<int> aVersions)
    {
        web.Pages.clear();
        for (const int v : aVersions) web.Pages[url(v)] = Version(v);
    };
    const auto listed = [](int aNewest)
    {
        PackLibrary::Pack p = EodInList();
        p.Version = aNewest;
        p.Size = Version(aNewest).size();
        p.Sha256 = Sha256::Hex(Version(aNewest));
        return p;
    };
    // The player's folder: a version, with one macro reworded or not.
    const auto mine = [](int aVersion, bool aReworded)
    {
        const Exchange::Package p = Exchange::FromJsonText(Version(aVersion, false));
        std::shared_ptr<MacroTree::Node> folder = MacroTree::CopyOf(*p.Items.Chains().Children.at(0));
        if (aReworded) folder->Children.at(0)->Children.back()->Lines.at(0).Message = "Mine";
        return folder;
    };
    const auto connect = [&](int aNewest, const std::shared_ptr<MacroTree::Node>& aMine)
    {
        web.Asks.clear();
        web.Hang = true; // or the thread may be done before the check
        const uint64_t ask = PackFetch::Connect(listed(aNewest), ESection::Chains, aMine);
        // Without a folder the web isn't asked, so nothing holds the answer back.
        CHECK(ask != 0 && (!aMine || PackFetch::PackBusy()));
        web.Hang = false;
        auto a = WaitPack();
        CHECK(a && a->Ask == ask && a->Versions.empty());
        return a ? *a : PackFetch::PackAnswer{};
    };

    // The version most macros match. A number without a release is a gap, not an error.
    publish({7, 6, 4, 3});
    PackFetch::PackAnswer a = connect(7, mine(4, true));
    CHECK(a.Best == 4 && a.Error.empty());
    CHECK(web.Urls() == (std::vector<std::string>{url(7), url(6), url(5), url(4), url(3), url(2), url(1)}));
    a = connect(7, mine(4, false)); // an exact match stops the asking
    CHECK(a.Best == 4 && web.Urls().size() == 4);
    a = connect(7, mine(7, false));
    CHECK(a.Best == 7 && web.Urls().size() == 1);

    // The newest of two that fit equally: version 5's folder without macro 5 is as near to 5 as to 4.
    publish({5, 4});
    const auto less = mine(5, false);
    auto& macros = less->Children.at(0)->Children;
    CHECK(macros.at(5)->Name == "Macro 5");
    macros.erase(macros.begin() + 5);
    CHECK(connect(5, less).Best == 5);

    // The newest and at most five older ones; at most ten numbers.
    publish({20, 19, 18, 17, 16, 15, 14, 13});
    a = connect(20, mine(13, false));
    CHECK(a.Best == 15 && web.Urls().size() == 6);
    publish({20, 11, 10});
    a = connect(20, mine(10, false));
    CHECK(a.Best == 11 && web.Urls().size() == 10);

    // A version whose file has no mark counts (version 1 of our own packs); one that isn't what it says doesn't.
    web.Pages = {{url(2), Version(2)}, {url(1), Version(1, false)}};
    CHECK(connect(2, mine(1, true)).Best == 1);
    web.Pages[url(1)] = Version(3);
    CHECK(connect(2, mine(1, true)).Best == 2);

    // Nothing could be had: no version, and why.
    web.Pages.clear();
    a = connect(3, mine(1, false));
    CHECK(a.Best == 0 && a.Error == TR("This pack isn't in the library any more. Click Check for updates."));
    // Without internet it doesn't go on asking, and doesn't guess from what it has.
    web.Pages = {{url(3), Version(3)}};
    web.Offline = url(2);
    a = connect(3, mine(1, false));
    CHECK(a.Best == 0 && a.Error == "no internet" && web.Urls().size() == 2);
    web.Offline.clear();
    a = connect(3, nullptr); // no folder to compare
    CHECK(a.Best == 0 && !a.Error.empty());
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
    TestConnect();
    TestStopping();
    PackFetch::SetGetter(nullptr);
}
