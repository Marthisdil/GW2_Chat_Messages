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
#include <cstdlib>
#include <filesystem>
#include <fstream>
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

        // Stopped while a missing one is looked for: Windows' own isn't read for it any more, and nothing is said.
        pc.HoldLoad = true;
        Play("file:horn.wav", 100);
        CHECK(WaitFor([&] { return pc.Loading.load(); }));
        Stop();
        pc.HoldLoad = false;
        Shutdown();
        CHECK(pc.Take() == "load file:horn.wav|" && pc.LogLines() == 0);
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

namespace
{
    // Play and Refresh asked for together: the list comes while the sound plays, not after it.
    void TestListWhilePlaying()
    {
        Fake pc;
        for (int i = 0; i < 5; i++) // when the thread wakes is up to Windows
        {
            const auto before = Listed();
            const uint64_t id = Play("long", 100);
            Refresh();
            const bool came = WaitFor([&] { return Listed() != before; }, 2.0);
            CHECK(came && Playing() == id);
            Stop();
            CHECK(Quiet());
            if (!came) break;
        }
    }
}

namespace fs = std::filesystem;

namespace
{
    // A mono 16-bit file whose samples are all aSample.
    std::string WavBytes(int16_t aSample, int aFrames = 80, int aChannels = 1)
    {
        const auto le = [](uint32_t aValue, int aBytes) {
            std::string s;
            for (int i = 0; i < aBytes; i++) s += static_cast<char>(aValue >> (8 * i));
            return s;
        };
        std::string data;
        for (int i = 0; i < aFrames * aChannels; i++) data += le(static_cast<uint16_t>(aSample), 2);
        return "RIFF" + le(static_cast<uint32_t>(36 + data.size()), 4) + "WAVEfmt " + le(16, 4) + le(1, 2) + le(static_cast<uint32_t>(aChannels), 2) + le(8000, 4) +
               le(static_cast<uint32_t>(16000 * aChannels), 4) + le(static_cast<uint32_t>(2 * aChannels), 2) + le(16, 2) + "data" + le(static_cast<uint32_t>(data.size()), 4) + data;
    }

    void WriteTo(const fs::path& aFile, const std::string& aBytes) { std::ofstream(aFile, std::ios::binary) << aBytes; }

    // Another program (Dropbox, a virus scanner) may hold a new file for a moment.
    bool Clear(const fs::path& aDir)
    {
        return WaitFor([&aDir] {
            std::error_code ec;
            fs::remove_all(aDir, ec);
            return !ec;
        });
    }

    // The player's own folder, with real files in build\tests\. Only the device is made up.
    struct Own
    {
        fs::path          Dir = fs::path("build") / "tests" / "sounds";
        std::atomic<int>  First{0}; // the first sample of what was played last
        std::atomic<int>  Beeps{0};

        Own()
        {
            CHECK(Clear(Dir));
            fs::create_directories(Dir / "sub");
            Parts p;
            p.Start = [this](const Wave& aWave, void*) {
                First = aWave.Samples[0];
                return true;
            };
            p.Done  = [] { return true; };
            p.Close = [] {};
            p.Beep  = [this] { Beeps++; };
            SetParts(std::move(p));
            SetFolder(fs::absolute(Dir));
        }
        ~Own()
        {
            try
            {
                Shutdown();
                SetParts({});
                SetFolder({});
                CHECK(Clear(Dir));
            }
            catch (...) // out of memory
            {
                std::abort();
            }
        }

        int Played(const std::string& aName) // 0: Windows' default sound, or none
        {
            First = 0;
            Beeps = 0;
            Play(aName, 100);
            CHECK(Quiet());
            const int first = First;
            return first == 101 || first == 102 || first == 103 || first == 104 || first == 105 ? first : 0;
        }
    };

    std::shared_ptr<const Sound::List> Look()
    {
        const auto before = Listed();
        Refresh();
        CHECK(WaitFor([&] { return Listed() != before; }));
        return Listed();
    }

    // The player's files of a list: "a.wav|b.wav|".
    std::string OwnNames(const Sound::List& aList)
    {
        std::string s;
        for (const Sound::Entry& e : aList.Items)
            if (Sound::IsFile(e.Name)) s += e.Name.substr(5) + "|";
        return s;
    }

    void TestOwnFiles()
    {
        Own pc;
        CHECK(OwnNames(*Look()).empty());
        WriteTo(pc.Dir / "horn.wav", WavBytes(101));
        WriteTo(pc.Dir / "Bell 10.wav", WavBytes(102));
        WriteTo(pc.Dir / "bell 2.WAV", WavBytes(103));
        WriteTo(pc.Dir / L"\u00c9t\u00e9 \u0416.wav", WavBytes(104)); // "Été Ж.wav"
        WriteTo(pc.Dir / "sub" / "inner.wav", WavBytes(105));
        WriteTo(pc.Dir / "notes.txt", "x");
        WriteTo(pc.Dir / "song.mp3", "x");
        WriteTo(pc.Dir / "horn.wave", WavBytes(105));
        WriteTo(pc.Dir / ".wav", WavBytes(105));
        fs::create_directories(pc.Dir / "folder.wav");

        const auto list = Look();
        CHECK(OwnNames(*list) == "bell 2.WAV|Bell 10.wav|\xC3\x89t\xC3\xA9 \xD0\x96.wav|horn.wav|" && !list->More);
        for (const Sound::Entry& e : list->Items) CHECK(e.State.Ok() || !Sound::IsFile(e.Name));
        bool own = false; // they come last
        for (const Sound::Entry& e : list->Items)
        {
            CHECK(!own || Sound::IsFile(e.Name));
            own = own || Sound::IsFile(e.Name);
        }

        // Upper and lower case alike, for every letter; an accent isn't case.
        CHECK(list->Find("file:HORN.wav") == list->Find("file:horn.wav") && list->Find("file:HORN.WAV"));
        CHECK(list->Find("file:\xC3\xA9T\xC3\x89 \xD0\xB6.wav") && !list->Find("file:ete \xD0\xB6.wav"));
        CHECK(pc.Played("file:horn.wav") == 101 && pc.Played("file:HORN.Wav") == 101 && pc.Played("file:BELL 2.wav") == 103);
        CHECK(pc.Played("file:\xC3\xA9T\xC3\x89 \xD0\xB6.wav") == 104);

        // Nothing but a listed file, also where the name would lead to one.
        for (const char* name : {"file:sub\\inner.wav", "file:sub/inner.wav", "file:..\\sounds\\horn.wav", "file:.\\horn.wav", "file:horn.wav ", "file:horn.wav.",
                                 "file:horn.wav::$DATA", "file:notes.txt", "file:folder.wav", "file:.wav", "file:horn.wave", "file:", "horn.wav", "file:NUL.wav", "file:horn*.wav", "file:hor?.wav"})
            CHECK(pc.Played(name) == 0);
        CHECK(pc.Played("file:" + fs::absolute(pc.Dir / "horn.wav").string()) == 0);

        // Gone since the list was made.
        fs::remove(pc.Dir / "horn.wav");
        CHECK(pc.Played("file:horn.wav") == 0 && Sound::StateOf("file:horn.wav", Look().get()).Problem == EProblem::NotFound);
        SetFolder(fs::absolute(pc.Dir / "nowhere"));
        CHECK(OwnNames(*Look()).empty() && pc.Played("file:bell 2.wav") == 0);
    }

    void TestOwnProblems()
    {
        Own pc;
        WriteTo(pc.Dir / "a text.wav", std::string(100, 'x'));
        WriteTo(pc.Dir / "b empty.wav", "");
        WriteTo(pc.Dir / "c long.wav", WavBytes(101, 8000 * 10 + 1));
        WriteTo(pc.Dir / "d five.wav", WavBytes(101, 80, 5));
        WriteTo(pc.Dir / "e big.wav", WavBytes(101));
        fs::resize_file(pc.Dir / "e big.wav", Sound::kMaxFileBytes + 1);
        const std::string fits = "f" + std::string(Sound::kMaxFileName - 5, 'n') + ".wav", over = "g" + fits;
        WriteTo(pc.Dir / fits, WavBytes(102));
        WriteTo(pc.Dir / over, WavBytes(101));
        WriteTo(pc.Dir / "h busy.wav", WavBytes(101));
        const HANDLE busy = CreateFileW((pc.Dir / "h busy.wav").c_str(), GENERIC_WRITE, 0, nullptr, OPEN_EXISTING, 0, nullptr);
        CHECK(busy != INVALID_HANDLE_VALUE);

        const auto list  = Look();
        const auto state = [&](const std::string& aFile) {
            const Sound::Entry* e = list->Find("file:" + aFile);
            CHECK(e != nullptr);
            return e ? e->State.Problem : EProblem::None;
        };
        CHECK(state("a text.wav") == EProblem::NotWav && state("b empty.wav") == EProblem::Damaged && state("c long.wav") == EProblem::TooLong);
        CHECK(state("d five.wav") == EProblem::Channels && state("e big.wav") == EProblem::TooBig && state("h busy.wav") == EProblem::CantOpen);
        CHECK(state(fits) == EProblem::None && state(over) == EProblem::NameTooLong);
        CHECK(pc.Played("file:" + fits) == 102 && pc.Played("file:" + over) == 0 && pc.Played("file:h busy.wav") == 0 && pc.Played("file:e big.wav") == 0);
        CloseHandle(busy);
        CHECK(pc.Played("file:h busy.wav") == 101);
    }

    // A link isn't followed, wherever it leads. Making one needs a right that not every PC gives.
    void TestOwnLinks()
    {
        Own pc;
        const fs::path target = fs::absolute(pc.Dir / "sub" / "target.wav");
        WriteTo(target, WavBytes(105));
        constexpr DWORD kUnprivileged = 0x2; // SYMBOLIC_LINK_FLAG_ALLOW_UNPRIVILEGED_CREATE
        if (!CreateSymbolicLinkW((pc.Dir / "link.wav").c_str(), target.c_str(), kUnprivileged)) return;
        CHECK(OwnNames(*Look()).empty() && pc.Played("file:link.wav") == 0);
    }

    // Nobody answers there: the address is kept for documentation. Windows waits about 21 seconds for it.
    constexpr const wchar_t* kNoServer = L"\\\\192.0.2.1\\x\\sounds";

    bool Link(const fs::path& aLink, const fs::path& aTo) // to a folder
    {
        constexpr DWORD kUnprivileged = 0x2;
        return CreateSymbolicLinkW(aLink.c_str(), aTo.c_str(), SYMBOLIC_LINK_FLAG_DIRECTORY | kUnprivileged) != 0;
    }

    // One of Windows' own programs, without a window.
    void RunTool(const wchar_t* aExe, const std::wstring& aArgs)
    {
        wchar_t    folder[MAX_PATH] = {};
        const UINT n                = GetSystemDirectoryW(folder, MAX_PATH);
        if (n == 0 || n >= MAX_PATH) return;
        const std::wstring  exe  = std::wstring(folder) + L"\\" + aExe;
        std::wstring        line = std::wstring(aExe) + L" " + aArgs;
        STARTUPINFOW        start{};
        PROCESS_INFORMATION made{};
        start.cb = sizeof(start);
        if (!CreateProcessW(exe.c_str(), line.data(), nullptr, nullptr, FALSE, CREATE_NO_WINDOW, nullptr, nullptr, &start, &made)) return;
        WaitForSingleObject(made.hProcess, 10000);
        CloseHandle(made.hThread);
        CloseHandle(made.hProcess);
    }

    bool Junction(const fs::path& aLink, const fs::path& aTo)
    {
        RunTool(L"cmd.exe", L"/d /c mklink /J \"" + aLink.wstring() + L"\" \"" + aTo.wstring() + L"\"");
        return fs::symlink_status(aLink).type() == fs::file_type::junction;
    }

    // A drive letter that stands for a folder, as subst makes one.
    struct Letter
    {
        std::wstring Drive, Device;
        explicit Letter(const fs::path& aTo) : Device(L"\\??\\" + aTo.wstring())
        {
            for (wchar_t c = L'Z'; c > L'D' && Drive.empty(); c--)
                if (!(GetLogicalDrives() & (1u << (c - L'A')))) Drive = {c, L':'};
            CHECK(!Drive.empty() && DefineDosDeviceW(DDD_RAW_TARGET_PATH, Drive.c_str(), Device.c_str()));
        }
        ~Letter() { DefineDosDeviceW(DDD_RAW_TARGET_PATH | DDD_REMOVE_DEFINITION | DDD_EXACT_MATCH_ON_REMOVE, Drive.c_str(), Device.c_str()); }
        Letter(const Letter&)            = delete;
        Letter& operator=(const Letter&) = delete;
    };

    void TestOnNetwork()
    {
        Own            pc;
        const fs::path dir = fs::absolute(pc.Dir);
        // Never asks the network (making a link to a server that's gone takes Windows a second, so only this is timed).
        const auto network = [](const fs::path& aPath) {
            const auto from = Clock::now();
            const bool is   = OnNetwork(aPath);
            CHECK(Since(from) < 1.0);
            return is;
        };
        for (const wchar_t* path : {kNoServer, L"//192.0.2.1/x/sounds", L"\\\\?\\UNC\\192.0.2.1\\x\\sounds", L"\\\\.\\UNC\\192.0.2.1\\x", L"\\\\192.0.2.1"})
            CHECK(network(path));
        CHECK(!network(dir) && !network(pc.Dir) && !network(L"\\\\?\\" + dir.wstring()) && !network(dir.root_path()));
        CHECK(!network(dir / "nowhere" / "sounds") && !network({}));

        // Through a junction, which needs no right.
        fs::create_directories(dir / "sub" / "deeper");
        CHECK(Junction(dir / "way", dir / "sub"));
        CHECK(!network(dir / "way") && !network(dir / "way" / "deeper"));

        // Through a folder that can't be read, which Windows lets a program pass: it's still a folder of this PC.
        const fs::path shut = dir / "outer" / "shut";
        fs::create_directories(shut / "sounds");
        for (const fs::path& f : {shut, shut.parent_path()}) RunTool(L"icacls.exe", L"\"" + f.wstring() + L"\" /deny *S-1-1-0:(RD,RA)");
        CHECK(GetFileAttributesW(shut.c_str()) == INVALID_FILE_ATTRIBUTES && GetFileAttributesW((shut / "sounds").c_str()) != INVALID_FILE_ATTRIBUTES);
        CHECK(!network(shut / "sounds"));
        for (const fs::path& f : {shut.parent_path(), shut}) RunTool(L"icacls.exe", L"\"" + f.wstring() + L"\" /remove:d *S-1-1-0");
        {
            const Letter local(dir / "sub");
            CHECK(!network(local.Drive + L"\\") && !network(local.Drive + L"\\deeper"));
        }

        if (!Link(dir / "net", kNoServer)) return;
        {
            const Letter letter(dir / "net" / "more");
            CHECK(network(letter.Drive + L"\\") && network(letter.Drive + L"\\sounds"));
        }
        CHECK(network(dir / "net") && network(dir / "net" / "more"));
        CHECK(Link(dir / "sub" / "net", dir / "net")); // a link to a link, behind the junction
        CHECK(network(dir / "way" / "net" / "more"));
        CHECK(Link(dir / "near", "sub") && !network(dir / "near" / "deeper") && network(dir / "near" / "net"));
        CHECK(Link(dir / "sub" / "up", "..\\net") && network(dir / "sub" / "up"));
        CHECK(Link(dir / "round", dir / "round") && network(dir / "round")); // it can't be told
    }

    // SEC-087: the unload waited for a network drive that doesn't answer.
    void TestOwnNetwork()
    {
        Own pc;
        WriteTo(pc.Dir / "sub" / "horn.wav", WavBytes(101));
        const auto unused = [&pc](const fs::path& aFolder) {
            SetFolder(aFolder);
            const auto from = Clock::now();
            const auto list = Look();
            CHECK(Since(from) < 2.0 && list && list->Network && OwnNames(*list).empty());
            CHECK(Sound::StateOf("file:horn.wav", list.get()).Problem == EProblem::Network);
            CHECK(pc.Played("file:horn.wav") == 0 && Since(from) < 2.0);
            Refresh();
            Play("file:horn.wav", 100);
            std::this_thread::sleep_for(std::chrono::milliseconds(20)); // the thread is at it
            const auto end = Clock::now();
            Shutdown();
            CHECK(Since(end) < 1.0);
        };
        unused(kNoServer);
        if (!Link(pc.Dir / "net", kNoServer)) return;
        unused(fs::absolute(pc.Dir / "net"));

        // A link to a folder of this PC is as good as the folder.
        CHECK(Link(pc.Dir / "near", "sub"));
        SetFolder(fs::absolute(pc.Dir / "near"));
        const auto list = Look();
        CHECK(!list->Network && OwnNames(*list) == "horn.wav|" && pc.Played("file:horn.wav") == 101);
    }

    void TestOwnMany()
    {
        Own pc;
        for (int i = 1; i <= 201; i++) WriteTo(pc.Dir / ("s" + std::to_string(i) + ".wav"), WavBytes(101, 1));
        auto list = Look();
        CHECK(list->More && list->Find("file:s200.wav") && !list->Find("file:s201.wav"));
        CHECK(pc.Played("file:s200.wav") == 101 && pc.Played("file:s201.wav") == 0); // what isn't listed isn't played
        fs::remove(pc.Dir / "s7.wav");
        list = Look();
        CHECK(!list->More && list->Find("file:s201.wav"));

        // Sounds that come while it's read go first, and the list still arrives.
        Refresh();
        for (int i = 0; i < 5; i++) CHECK(pc.Played("file:s3.wav") == 101);
        CHECK(WaitFor([&] { return Listed() != list; }) && Listed()->Items.size() == list->Items.size());
        Refresh();
        const auto from = Clock::now();
        Shutdown(); // in the middle of it
        CHECK(Since(from) < 1.0 && !Listed());
    }
}

void RunSoundPlayerTests()
{
    TestOwnFiles();
    TestOwnProblems();
    TestOwnLinks();
    TestOnNetwork();
    TestOwnNetwork();
    TestOwnMany();
    TestListWhilePlaying();
    TestPlays();
    TestReplaces();
    TestMissing();
    TestDevice();
    TestShutdown();
    TestList();
}
