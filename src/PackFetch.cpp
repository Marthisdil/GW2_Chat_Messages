// SPDX-License-Identifier: LGPL-3.0-only
#include "PackFetch.h"

#include <atomic>
#include <condition_variable>
#include <mutex>
#include <system_error>
#include <thread>
#include <utility>

#include "Localization.h"

namespace PackFetch
{
    namespace
    {
        constexpr const char* kListUrl    = "https://marthisdil.github.io/GW2_Chat_Messages_Macro_Packs/packs.json";
        constexpr const char* kRatingsUrl = "https://marthisdil.github.io/GW2_Chat_Messages_Macro_Packs/ratings.json";
        constexpr int         kStepMs     = 10000;
        constexpr int         kTotalMs    = 60000;

        struct Wanted // NOLINT(bugprone-exception-escape): SEC-030, accepted (MSVC set move allocates)
        {
            uint64_t          Ask = 0;
            PackLibrary::Pack Pack;
            std::set<int>     Older;
            bool                Connect = false; // which version Mine is, instead of the versions
            MacroTree::ESection Section = MacroTree::ESection::Library;
            PackagePtr          Mine;
        };

        std::function<Http::Response(const std::string&, const Http::Options&)> s_Get; // null: Http::Get

        std::mutex                s_Mutex; // everything down to s_Thread; never held during a download or reading
        std::condition_variable   s_Wake;
        bool                      s_ListWanted = false;
        bool                      s_ListBusy   = false; // from the ask until its answer is there
        std::optional<Wanted>     s_PackWanted;
        std::optional<ListAnswer> s_List;
        std::optional<PackAnswer> s_Pack;
        uint64_t                  s_LastAsk = 0;
        std::thread               s_Thread;

        // Also read without the lock, by a download asking whether to stop.
        std::atomic<bool>     s_Stop{false};
        std::atomic<uint64_t> s_Ask{0}; // the pack ask that still counts; 0: none

        Http::Response Get(const std::string& aUrl, size_t aMaxBytes, std::function<bool()> aStopped)
        {
            Http::Options o;
            o.StepMs    = kStepMs;
            o.TotalMs   = kTotalMs;
            o.MaxBytes  = aMaxBytes;
            o.HttpsOnly = true;
            o.Stopped   = std::move(aStopped);
            return s_Get ? s_Get(aUrl, o) : Http::Get(aUrl, o);
        }

        ListAnswer FetchList()
        {
            const auto stopped = [] { return s_Stop.load(); };
            ListAnswer a;
            const Http::Response packs = Get(kListUrl, PackLibrary::kMaxListBytes, stopped);
            if (!packs.Ok())
            {
                a.Error = packs.Error;
                return a;
            }
            // Only the download counts: without them there's still a list.
            const Http::Response ratings = Get(kRatingsUrl, PackLibrary::kMaxListBytes, stopped);
            auto list = std::make_shared<PackLibrary::List>(PackLibrary::ReadList(packs.Body, ratings.Ok() ? ratings.Body : std::string()));
            if (!list->Error.empty())
            {
                a.Error = list->Error;
                return a;
            }
            auto index = std::make_shared<PackLibrary::Index>();
            index->Build(*list);
            auto names = std::make_shared<PackConnect::NameIndex>();
            names->Build(*list);
            a.List  = std::move(list);
            a.Index = std::move(index);
            a.Names = std::move(names);
            return a;
        }

        // One version: null, and why in aError. aNoAnswer: whether that's because nothing came back (no internet, say); else
        // that version isn't there, or isn't what it should be.
        PackagePtr FetchVersion(const PackLibrary::Pack& aPack, int aVersion, uint64_t aAsk, std::string& aError, bool* aNoAnswer = nullptr)
        {
            const bool newest = aVersion == aPack.Version;
            const std::string url = PackLibrary::FileUrl(aPack.Id, aVersion);
            if (url.empty() || (newest && aPack.Sha256.empty())) // ReadList lets neither through
            {
                aError = TR("The file isn't a pack this version can read.");
                return nullptr;
            }
            const Http::Response r = Get(url, PackLibrary::kMaxPackBytes, [aAsk] { return s_Stop || s_Ask != aAsk; });
            if (!r.Ok())
            {
                if (aNoAnswer) *aNoAnswer = r.Status != 404;
                aError = r.Status == 404 ? TR("This pack isn't in the library any more. Click Check for updates.") : r.Error;
                return nullptr;
            }
            auto package = std::make_shared<Exchange::Package>();
            aError = PackLibrary::CheckFile(r.Body, aPack.Id, aVersion, newest ? aPack.Size : 0,
                                            newest ? aPack.Sha256 : std::string(), *package);
            return aError.empty() ? package : nullptr;
        }

        PackAnswer FetchPack(const Wanted& aWanted)
        {
            PackAnswer a;
            PackagePtr newest = FetchVersion(aWanted.Pack, aWanted.Pack.Version, aWanted.Ask, a.Error);
            if (!newest) return a;
            a.Versions[aWanted.Pack.Version] = std::move(newest);
            for (const int version : aWanted.Older)
            {
                if (version == aWanted.Pack.Version) continue;
                std::string why; // it's only left out
                if (PackagePtr older = FetchVersion(aWanted.Pack, version, aWanted.Ask, why)) a.Versions[version] = std::move(older);
            }
            return a;
        }

        constexpr int kMaxTried = 10; // version numbers, the newest first
        constexpr int kMaxHad   = 6;  // the newest and five older ones

        PackAnswer FetchBest(const Wanted& aWanted)
        {
            PackAnswer a;
            const MacroTree::Node* mine = aWanted.Mine ? PackLibrary::TopFolder(*aWanted.Mine, aWanted.Section) : nullptr;
            if (!mine)
            {
                a.Error = TR("The folder couldn't be compared with the pack.");
                return a;
            }
            const int newest = aWanted.Pack.Version;
            PackConnect::Match best;
            int had = 0;
            for (int v = newest; v > 0 && newest - v < kMaxTried && had < kMaxHad && !best.Exact; v--)
            {
                std::string why;
                bool noAnswer = false;
                const PackagePtr package = FetchVersion(aWanted.Pack, v, aWanted.Ask, why, &noAnswer);
                if (noAnswer) // the versions it can't see may fit better
                {
                    a.Best  = 0;
                    a.Error = std::move(why);
                    return a;
                }
                if (!package)
                {
                    if (a.Error.empty()) a.Error = std::move(why); // the newest one's says most
                    continue;
                }
                had++;
                const MacroTree::Node* top = PackLibrary::TopFolder(*package, aWanted.Section);
                const PackConnect::Match m = top ? PackConnect::Compare(*mine, *top) : PackConnect::Match{};
                if (a.Best != 0 && m.Same <= best.Same && !m.Exact) continue;
                a.Best = v;
                best   = m;
            }
            if (a.Best != 0) a.Error.clear();
            return a;
        }

        // What aFetch gives, or an answer with aError when it throws (out of memory, say).
        template <typename Answer, typename F>
        Answer Guarded(F&& aFetch, const char* aError)
        {
            try
            {
                return aFetch();
            }
            catch (...)
            {
                Answer failed;
                failed.Error = aError;
                return failed;
            }
        }

        void ThreadMain()
        {
            std::unique_lock<std::mutex> lock(s_Mutex);
            for (;;)
            {
                s_Wake.wait(lock, [] { return s_Stop || s_ListWanted || s_PackWanted; });
                if (s_Stop) return;
                if (s_ListWanted)
                {
                    s_ListWanted = false;
                    lock.unlock();
                    ListAnswer a = Guarded<ListAnswer>(FetchList, TR("The list couldn't be read."));
                    lock.lock();
                    if (s_Stop) return;
                    s_List     = std::move(a);
                    s_ListBusy = false;
                    continue;
                }
                if (!s_PackWanted) continue;
                Wanted w = std::move(*s_PackWanted);
                s_PackWanted.reset();
                lock.unlock();
                PackAnswer a = Guarded<PackAnswer>([&w] { return w.Connect ? FetchBest(w) : FetchPack(w); }, TR("The file isn't a pack this version can read."));
                a.Ask  = w.Ask;
                a.Pack = std::move(w.Pack);
                lock.lock();
                if (s_Ask != a.Ask) continue; // cancelled, or asked for something else since
                s_Pack = std::move(a);
                s_Ask  = 0;
            }
        }

        // With s_Mutex held.
        void Wake()
        {
            if (!s_Thread.joinable()) s_Thread = std::thread(ThreadMain);
            s_Wake.notify_all();
        }

        // Replaces the ask before it, and an answer that wasn't taken.
        uint64_t Ask(Wanted aWanted)
        {
            const std::lock_guard<std::mutex> lock(s_Mutex);
            const uint64_t ask = aWanted.Ask = ++s_LastAsk;
            s_Pack.reset();
            s_PackWanted = std::move(aWanted);
            s_Ask        = ask;
            try
            {
                Wake();
            }
            catch (const std::system_error&)
            {
                s_Pack.emplace();
                s_Pack->Ask   = ask;
                s_Pack->Pack  = std::move(s_PackWanted->Pack);
                s_PackWanted.reset();
                s_Ask = 0;
                s_Pack->Error = TR("The file isn't a pack this version can read.");
            }
            return ask;
        }
    }

    void LoadList()
    {
        const std::lock_guard<std::mutex> lock(s_Mutex);
        if (s_ListBusy) return;
        s_List.reset();
        s_ListWanted = s_ListBusy = true;
        try
        {
            Wake();
        }
        catch (const std::system_error&) // Windows has no thread left
        {
            s_ListWanted = s_ListBusy = false;
            s_List.emplace();
            s_List->Error = TR("The list couldn't be read.");
        }
    }

    bool ListBusy()
    {
        const std::lock_guard<std::mutex> lock(s_Mutex);
        return s_ListBusy;
    }

    uint64_t GetPack(const PackLibrary::Pack& aPack, const std::set<int>& aOlder)
    {
        Wanted w;
        w.Pack  = aPack;
        w.Older = aOlder;
        return Ask(std::move(w));
    }

    uint64_t Connect(const PackLibrary::Pack& aPack, MacroTree::ESection aSection, PackagePtr aMine)
    {
        Wanted w;
        w.Pack    = aPack;
        w.Connect = true;
        w.Section = aSection;
        w.Mine    = std::move(aMine);
        return Ask(std::move(w));
    }

    bool PackBusy()
    {
        return s_Ask != 0;
    }

    void Cancel()
    {
        const std::lock_guard<std::mutex> lock(s_Mutex);
        s_Ask = 0;
        s_PackWanted.reset();
        s_Pack.reset();
    }

    std::optional<ListAnswer> TakeList()
    {
        const std::lock_guard<std::mutex> lock(s_Mutex);
        return std::exchange(s_List, std::nullopt);
    }

    std::optional<PackAnswer> TakePack()
    {
        const std::lock_guard<std::mutex> lock(s_Mutex);
        return std::exchange(s_Pack, std::nullopt);
    }

    void Shutdown()
    {
        {
            const std::lock_guard<std::mutex> lock(s_Mutex);
            s_Stop = true;
        }
        s_Wake.notify_all();
        if (s_Thread.joinable()) s_Thread.join();
        const std::lock_guard<std::mutex> lock(s_Mutex);
        s_ListWanted = s_ListBusy = false;
        s_PackWanted.reset();
        s_List.reset();
        s_Pack.reset();
        s_Ask  = 0;
        s_Stop = false;
    }

    void SetGetter(std::function<Http::Response(const std::string&, const Http::Options&)> aGet)
    {
        s_Get = std::move(aGet);
    }
}
