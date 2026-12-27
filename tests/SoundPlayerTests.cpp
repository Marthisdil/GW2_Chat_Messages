// SPDX-License-Identifier: LGPL-3.0-only
// Standalone tests for the thread that plays the sounds (src/SoundPlayer.*), with made-up files and a made-up
// device: nothing is heard. Only the list looks at this PC's own sounds.

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

#include <atomic>
#include <chrono>
#include <functional>
#include <map>
#include <mutex>
#include <new>
#include <string>
#include <thread>
#include <utility>
#include <vector>

#include "SoundPlayer.h"
#include "TestCheck.h"

using namespace SoundPlayer;
using Sound::Check;
using Sound::EProblem;
using Sound::Wave;

namespace
{
    using Clock = std::chrono::steady_clock;

    double Since(Clock::time_point aFrom) { return std::chrono::duration<double>(Clock::now() - aFrom).count(); }

    bool WaitFor(const std::function<bool()>& aTrue, double aSeconds = 5.0)
    {
        for (const auto from = Clock::now(); Since(from) < aSeconds;)
        {
            if (aTrue()) return true;
            std::this_thread::sleep_for(std::chrono::milliseconds(2));
        }
        return aTrue();
    }

    // A made-up PC. What happened is one text: "load tada|start 100|close|".
    struct Fake
    {
        struct File
        {
            Check  State;
            double Seconds = 0.1; // 0: no samples
        };

        std::mutex                  Lock;
        std::map<std::string, File> Files; // set before the first Play
        std::string                 Did;
        std::vector<std::string>    Logged;
        std::atomic<bool>           Device{true}, NeverDone{false}, HoldLoad{false}, Loading{false}, NoMemory{false};
        std::atomic<int>            Open{0};
        std::atomic<bool>           Gone{false};
        Clock::time_point           End;
        HANDLE                      Wake = nullptr;
        std::thread                 Driver; // wakes the player when a sound is over, as a device does

        void Add(const std::string& aWhat)
        {
            const std::lock_guard<std::mutex> lock(Lock);
            Did += aWhat + "|";
        }
        bool Has(const std::string& aWhat)
        {
            const std::lock_guard<std::mutex> lock(Lock);
            return Did.find(aWhat) != std::string::npos;
        }
        std::string Take()
        {
            const std::lock_guard<std::mutex> lock(Lock);
            return std::exchange(Did, {});
        }
        size_t LogLines()
        {
            const std::lock_guard<std::mutex> lock(Lock);
            return Logged.size();
        }

        Fake()
        {
            Files = {{"windows", {}}, {"tada", {}}, {"ding", {}}, {"long", {{}, 10.0}}};
            Parts p;
            p.Load = [this](const std::string& aName, Wave& aOut) -> Check {
                Loading = true;
                WaitFor([this] { return !HoldLoad; });
                Loading = false;
                Add("load " + aName);
                if (NoMemory) throw std::bad_alloc();
                const auto it = Files.find(aName);
                if (it == Files.end()) return {EProblem::NotFound};
                if (it->second.State.Ok()) aOut = {1, 8000, std::vector<int16_t>(static_cast<size_t>(8000 * it->second.Seconds), 10000)};
                return it->second.State;
            };
            p.Start = [this](const Wave& aWave, void* aWake) {
                Add("start " + std::to_string(aWave.Samples[0]));
                if (!Device) return false;
                const std::lock_guard<std::mutex> lock(Lock);
                End  = Clock::now() + std::chrono::milliseconds(static_cast<int>(aWave.Seconds() * 1000));
                Wake = aWake;
                Open++;
                return true;
            };
            p.Done = [this] {
                const std::lock_guard<std::mutex> lock(Lock);
                return !NeverDone && Clock::now() >= End;
            };
            p.Close = [this] {
                Add("close");
                const std::lock_guard<std::mutex> lock(Lock);
                Open--;
            };
            p.Beep = [this] { Add("beep"); };
            SetParts(std::move(p));
            SetLog([this](const std::string& aLine) {
                const std::lock_guard<std::mutex> lock(Lock);
                Logged.push_back(aLine);
            });
            Driver = std::thread([this] {
                while (!Gone)
                {
                    std::this_thread::sleep_for(std::chrono::milliseconds(5));
                    const std::lock_guard<std::mutex> lock(Lock);
                    if (Open > 0 && !NeverDone && Clock::now() >= End) SetEvent(Wake);
                }
            });
        }
        ~Fake()
        {
            Shutdown();
            CHECK(Open == 0);
            Gone = true;
            Driver.join();
            SetParts({});
            SetLog(nullptr);
        }
    };

    bool Quiet() { return WaitFor([] { return Playing() == 0; }); }

    void TestPlays()
    {
        Fake pc;
        CHECK(Playing() == 0);
        const uint64_t first = Play("tada", 100);
        CHECK(first != 0 && Playing() == first); // at once: the button turns into Stop
        CHECK(Quiet() && pc.Take() == "load tada|start 10000|close|" && pc.LogLines() == 0);
        const uint64_t second = Play("ding", 50);
        CHECK(second > first && Quiet() && pc.Take() == "load ding|start 2500|close|");

        // Nothing at all.
        CHECK(Play("ding", 0) > second && Play("", 100) != 0 && Playing() == 0);
        std::this_thread::sleep_for(std::chrono::milliseconds(50));
        CHECK(pc.Take().empty());
    }

    void TestReplaces()
    {
        Fake pc;
        const uint64_t slow = Play("long", 100);
        CHECK(WaitFor([&] { return pc.Open == 1; }) && Playing() == slow);
        const uint64_t next = Play("long", 10);
        CHECK(WaitFor([&] { return pc.Has("load long|start 10000|close|load long|start 100|") && pc.Open == 1; }) && Playing() == next);

        // Stopped: at once, and the one after it plays.
        const auto from = Clock::now();
        Stop();
        CHECK(Playing() == 0 && WaitFor([&] { return pc.Open == 0; }) && Since(from) < 1.0);
        pc.Take();
        Play("tada", 100);
        CHECK(Quiet() && pc.Take() == "load tada|start 10000|close|");
        Stop(); // with nothing playing
        CHECK(Playing() == 0);

        // Of three quick ones only the last is read; one that's stopped while it's read isn't heard.
        pc.HoldLoad = true;
        Play("ding", 100);
        CHECK(WaitFor([&] { return pc.Loading.load(); }));
        Play("long", 100);
        Play("ding", 100);
        const uint64_t last = Play("tada", 100);
        CHECK(Playing() == last);
        pc.HoldLoad = false;
        CHECK(Quiet() && pc.Take() == "load ding|load tada|start 10000|close|");
    }

    void TestMissing()
    {
        Fake pc;
        Play("file:horn.wav", 100);
        CHECK(Quiet() && pc.Take() == "load file:horn.wav|load windows|start 10000|close|");
        CHECK(pc.LogLines() == 1 && pc.Logged[0].find("file:horn.wav") != std::string::npos);
        Play("file:horn.wav", 100);
        CHECK(Quiet() && pc.LogLines() == 1); // said once
        Play("chimes", 100);
        CHECK(Quiet() && pc.LogLines() == 2);
        pc.Take();

        // Windows' own can't be read either.
        pc.Files["windows"].State.Problem = EProblem::Damaged;
        Play("chimes", 100);
        CHECK(Quiet() && pc.Take() == "load chimes|load windows|beep|");
        Play("windows", 100);
        CHECK(Quiet() && pc.Take() == "load windows|beep|");

        // Turned off in Windows: that's what the player wants there.
        pc.Files["windows"] = {{}, 0.0};
        Play("windows", 100);
        Quiet();
        Play("chimes", 100);
        CHECK(Quiet() && pc.Take() == "load windows|load chimes|load windows|");
    }

    void TestDevice()
    {
        Fake pc;
        pc.Device = false;
        Play("tada", 100);
        CHECK(Quiet());
        Play("ding", 100);
        CHECK(Quiet() && pc.Take() == "load tada|start 10000|load ding|start 10000|" && pc.LogLines() == 1);
        pc.Device = true; // plugged in again
        Play("tada", 100);
        CHECK(Quiet() && pc.Take() == "load tada|start 10000|close|");

        // One that never says it's done.
        pc.NeverDone    = true;
        const auto from = Clock::now();
        Play("tada", 100);
        CHECK(Quiet() && Since(from) > 1.9 && Since(from) < 3.0 && pc.Take() == "load tada|start 10000|close|");
        pc.NeverDone = false;

        // Out of memory: no sound, and the next one plays.
        pc.NoMemory = true;
        Play("tada", 100);
        CHECK(Quiet() && pc.Take() == "load tada|");
        pc.NoMemory = false;
        Play("tada", 100);
        CHECK(Quiet() && pc.Take() == "load tada|start 10000|close|");
    }

    void TestShutdown()
    {
        Fake pc;
        Shutdown(); // never started
        Play("long", 100);
        CHECK(WaitFor([&] { return pc.Open == 1; }));
        const auto from = Clock::now();
        Shutdown();
        CHECK(Since(from) < 0.5 && pc.Open == 0 && Playing() == 0 && pc.Take() == "load long|start 10000|close|");

        // One that waits isn't read.
        pc.HoldLoad = true;
        Play("long", 100);
        CHECK(WaitFor([&] { return pc.Loading.load(); }));
        Play("tada", 100);
        std::thread release([&] {
            std::this_thread::sleep_for(std::chrono::milliseconds(50));
            pc.HoldLoad = false;
        });
        Shutdown();
        release.join();
        CHECK(pc.Take() == "load long|" && Playing() == 0);

        Play("tada", 100); // starts again
        CHECK(Quiet() && pc.Take() == "load tada|start 10000|close|");
    }

    void TestList()
    {
        Fake pc;
        CHECK(!Listed());
        Play("long", 100);
        CHECK(WaitFor([&] { return pc.Open == 1; }));
        Refresh(); // also while a sound plays, which goes on
        CHECK(WaitFor([] { return Listed() != nullptr; }) && pc.Open == 1 && Playing() != 0);
        Stop();
        const auto list = Listed();
        CHECK(!list->Items.empty() && list->Items[0].Name == Sound::kWindows && list->Items[0].State.Ok());
        CHECK(!list->Find("file:horn.wav") && !list->Find("bell") && list->Items.size() <= 1 + Sound::WindowsSounds().size());
        for (const Sound::Entry& e : list->Items) CHECK(e.State.Problem != EProblem::NotFound);
        Refresh();
        CHECK(WaitFor([&] { return Listed() != list; }));
        Shutdown();
        CHECK(!Listed() && !list->Items.empty()); // one that's still looked at stays
    }
}

void RunSoundPlayerTests()
{
    TestPlays();
    TestReplaces();
    TestMissing();
    TestDevice();
    TestShutdown();
    TestList();
}
