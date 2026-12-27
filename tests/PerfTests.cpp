// SPDX-License-Identifier: LGPL-3.0-only
// Tests for src/Perf.*: the frame recorder's summaries, rows, file name and limits. Also prints how
// long a search of the pack library takes (no limit: this is a Debug build on any PC).

#include <chrono>
#include <cstdio>
#include <fstream>
#include <iterator>
#include <string>
#include <vector>

#include "PackConnect.h"
#include "PackLibrary.h"
#include "PackUpdate.h"
#include "Perf.h"
#include "TestCheck.h"

namespace
{
    size_t Cells(const std::string& aRow)
    {
        size_t n = 1;
        for (const char c : aRow)
            if (c == ',') n++;
        return n;
    }

    std::string LastLine(const std::string& aText)
    {
        std::string t = aText;
        if (!t.empty() && t.back() == '\n') t.pop_back();
        const size_t nl = t.rfind('\n');
        return nl == std::string::npos ? t : t.substr(nl + 1);
    }
}

static void TestPercentile()
{
    std::vector<double> none;
    CHECK(Perf::Percentile(none, 0.99) == 0.0);
    std::vector<double> v;
    for (int i = 100; i >= 1; i--) v.push_back(i); // 1..100, reversed
    CHECK(Perf::Percentile(v, 0.99) == 99.0);
    CHECK(Perf::Percentile(v, 1.0) == 100.0);
    CHECK(Perf::Percentile(v, 0.5) == 50.0);
    CHECK(Perf::Percentile(v, 0.0) == 1.0);
    std::vector<double> one{7.0};
    CHECK(Perf::Percentile(one, 0.99) == 7.0);
}

static void TestSecond()
{
    Perf::Second s;
    CHECK(s.Empty());
    for (int i = 0; i < 4; i++)
    {
        Perf::Frame f;
        f.GameMs  = 10.0 + i;      // 10, 11, 12, 13
        f.AddonMs = i == 3 ? 3.0 : 0.5;
        f.SectionMs[static_cast<size_t>(Perf::Section::Library)] = 0.2;
        s.Add(f);
    }
    CHECK(!s.Empty());
    const Perf::Summary sum = s.Finish(42.0);
    CHECK(sum.Frames == 4);
    CHECK(sum.GameAvg == 11.5);
    CHECK(sum.GameMax == 13.0);
    CHECK(sum.GameP99 == 13.0);
    CHECK(sum.AddonMax == 3.0);
    CHECK(sum.AddonAvg == (0.5 * 3 + 3.0) / 4);
    CHECK(sum.AddonSlow == 1);
    CHECK(sum.SectionAvg[static_cast<size_t>(Perf::Section::Library)] > 0.199);
    CHECK(sum.SectionAvg[static_cast<size_t>(Perf::Section::Saves)] == 0.0);
    CHECK(sum.WndProcMaxUs == 42.0);
    // Finish starts the next second.
    CHECK(s.Empty());
    const Perf::Summary next = s.Finish(0.0);
    CHECK(next.Frames == 0);
    CHECK(next.GameAvg == 0.0);
    CHECK(next.SectionAvg[static_cast<size_t>(Perf::Section::Library)] == 0.0);
}

static void TestSpike()
{
    Perf::Frame f;
    f.GameMs = 16.0;
    f.AddonMs = 0.3;
    CHECK(!Perf::IsSpike(f));
    f.AddonMs = 2.5;
    CHECK(Perf::IsSpike(f));
    f.AddonMs = 0.3;
    f.GameMs  = 80.0;
    CHECK(Perf::IsSpike(f));
}

static void TestCleanName()
{
    CHECK(Perf::CleanName("send-start") == "send-start");
    CHECK(Perf::CleanName("a,b\nc\"d") == "a_b_c_d");
    CHECK(Perf::CleanName(std::string(100, 'x')).size() == 40);
    CHECK(Perf::CleanName("map 1234: Lion's Arch") == "map 1234: Lion_s Arch");
}

static void TestFileName()
{
    // 2026-11-28 01:02:03 UTC
    const std::time_t t = 1795827723;
    CHECK(Perf::FileName(t) == "perf_2026-11-28_01-02-03_UTC.csv");
    CHECK(Perf::FileName(t, 1) == "perf_2026-11-28_01-02-03_UTC.csv");
    CHECK(Perf::FileName(t, 2) == "perf_2026-11-28_01-02-03_2_UTC.csv");
    CHECK(Perf::FileName(t, 2) != Perf::FileName(t));
    CHECK(Perf::ClockText(t) == "01:02:03");
}

static void TestRows()
{
    const std::string header = Perf::Header("2026.11.21.1412.Dev", "abc1234, 2026-11-28 00:01 UTC", 10);
    CHECK(header.rfind("# Frame recording, GW2 Chat Messages 2026.11.21.1412.Dev", 0) == 0);
    CHECK(header.find("limit 10 min") != std::string::npos);
    const std::string columns = LastLine(header);
    const size_t cells = Cells(columns);
    CHECK(cells == 29);
    CHECK(columns.find("library_ms") != std::string::npos);
    CHECK(columns.find(",options_ms,tests_ms,cursor_ms,search_ms,wndproc_max_us,") != std::string::npos);

    Perf::Context c;
    c.Gameplay = true;
    c.MapId = 1206;
    c.LibraryOpen = true;
    c.Macros = 12;

    Perf::Second s;
    Perf::Frame f;
    f.GameMs = 16.667;
    f.AddonMs = 0.25;
    s.Add(f);
    const std::string second = Perf::SecondRow(1.0, "01:02:03", s.Finish(5.0), c);
    CHECK(second.back() == '\n');
    CHECK(Cells(LastLine(second)) == cells);
    CHECK(second.rfind("second,01:02:03,1.000,1,16.667,", 0) == 0);
    CHECK(second.find(",1,1206,1,0,0,12,\n") != std::string::npos);

    const std::string spike = Perf::SpikeRow(2.5, "01:02:04", f, c);
    CHECK(Cells(LastLine(spike)) == cells);
    CHECK(spike.rfind("spike,01:02:04,2.500,1,", 0) == 0);

    const std::string ev = Perf::EventRow(3.0, "01:02:05", "send,start\n", c);
    CHECK(Cells(LastLine(ev)) == cells);
    CHECK(ev.find(",send_start_\n") != std::string::npos);
    CHECK(ev.rfind("event,01:02:05,3.000,", 0) == 0);
}

static void TestDue()
{
    CHECK(Perf::Due(10.0, 600.0, 1000) == Perf::EStop::None);
    CHECK(Perf::Due(600.0, 600.0, 1000) == Perf::EStop::TimeLimit);
    CHECK(Perf::Due(1.0, 600.0, Perf::kMaxBytes) == Perf::EStop::SizeLimit);
    CHECK(Perf::Due(1e9, 0.0, 0) == Perf::EStop::None); // no time limit
}

// The test checklist windows are timed, but their time isn't the addon's; every other part is.
static void TestCounted()
{
    for (size_t i = 0; i < Perf::kSections; i++)
    {
        const auto s = static_cast<Perf::Section>(i);
        CHECK(Perf::Counted(s) == (s != Perf::Section::Tests));
        CHECK(Perf::Nested(s) == (s == Perf::Section::Search));
    }
    CHECK(std::string(Perf::SectionKey(Perf::Section::Tests)) == "tests_ms");
}

// One search over aPacks packs with about 1 KB of names each, the size of the real ones.
static void PrintPackSearch(size_t aPacks, const char* aQuery, bool aFound)
{
    PackLibrary::List list;
    for (size_t i = 0; i < aPacks; i++)
    {
        PackLibrary::Pack p;
        p.Id = "pack-" + std::to_string(i);
        p.Name = "Pack " + std::to_string(i);
        p.Downloads = i * 7919 % 1000;
        for (int k = 0; k < 50; k++) p.Names.push_back({"Some macro name " + std::to_string(k), PackLibrary::EKind::Macro, 0});
        p.Names.push_back({"Soo-Won", PackLibrary::EKind::Macro, 0});
        list.Packs.push_back(std::move(p));
    }
    PackLibrary::Index index;
    index.Build(list);
    PackLibrary::Filter filter;
    filter.Query = aQuery;
    const auto start = std::chrono::steady_clock::now();
    const size_t found = PackLibrary::Find(list, index, filter).size();
    const auto us = std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now() - start).count();
    CHECK(found == (aFound ? aPacks : 0));
    std::printf("Pack library: searching %zu packs for \"%s\" took %.2f ms\n", aPacks, aQuery, static_cast<double>(us) / 1000.0);
}

// Update...'s comparison, made again after every change to the library while its window is open: a pack of 1,000 macros with
// every second one changed, in a library of 2,000.
static void PrintPackCompare()
{
    const auto pack = [](const char* aText)
    {
        auto p = std::make_shared<Exchange::Package>();
        MacroTree::Node* top = p->Items.AddFolder(&p->Items.Chains(), "Pack").Target;
        for (int c = 0; top && c < 50; c++)
        {
            MacroTree::Node* chain = p->Items.AddChain(top, "Chain " + std::to_string(c)).Target;
            for (int m = 0; chain && m < 20; m++)
                if (MacroTree::Node* macro = p->Items.AddMacro(chain, "Macro " + std::to_string(m)).Target)
                    macro->Lines = {{MacroTree::EChannel::Squad, m % 2 ? "The same" : aText, "", false}, {MacroTree::EChannel::Say, "Second line", "", false}};
        }
        if (top) top->Pack = std::make_shared<const PackMark::Mark>(PackMark::Mark{"pack", 1, "Pack", "Me"});
        return p;
    };
    MacroTree::Tree library = std::move(pack("Old")->Items);
    for (int m = 0; m < 1000; m++) library.AddMacro(nullptr, "Mine " + std::to_string(m));
    const std::map<int, PackLibrary::PackagePtr> versions{{1, pack("Old")}, {2, pack("New")}};
    const auto start = std::chrono::steady_clock::now();
    const PackUpdate::Plan plan = PackUpdate::Compare(library, "pack", 2, versions, true);
    const auto us = std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now() - start).count();
    CHECK(plan.Tops.size() == 1 && plan.Tops[0].Rows.size() == 500);
    std::printf("Pack update: comparing 1,000 macros took %.2f ms\n", static_cast<double>(us) / 1000.0);
}

// Which folders came from a pack, looked for after a library change while the window is open: the live list's 48 packs, and a
// library of about 1,050 macros from them.
static void PrintPackConnect()
{
    std::ifstream in("tests/samples/packs_list_full.json", std::ios::binary);
    const std::string text{std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>()};
    const PackLibrary::List list = PackLibrary::ReadList(text, "");
    MacroTree::Tree library;
    size_t macros = 0, packs = 0;
    for (; packs < list.Packs.size() && macros < 1046; packs++)
    {
        std::vector<MacroTree::Node*> at{&library.Chains()};
        for (const PackLibrary::Name& n : list.Packs[packs].Names)
        {
            at.resize(n.Level + 1u);
            at.push_back((n.Kind == PackLibrary::EKind::Folder ? library.AddFolder(at.back(), n.Text)
                          : n.Kind == PackLibrary::EKind::Chain ? library.AddChain(at.back(), n.Text) : library.AddMacro(at.back(), n.Text)).Target);
            macros += n.Kind == PackLibrary::EKind::Macro ? 1 : 0;
        }
    }
    auto start = std::chrono::steady_clock::now();
    PackConnect::NameIndex index;
    index.Build(list);
    const auto build = std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now() - start).count();
    start = std::chrono::steady_clock::now();
    const auto fits = PackConnect::Find(library, list, index);
    const auto find = std::chrono::duration_cast<std::chrono::microseconds>(std::chrono::steady_clock::now() - start).count();
    CHECK(packs > 0 && fits.size() == packs);
    std::printf("Pack connect: %zu packs, %zu macros: index %.2f ms, find %.2f ms\n", list.Packs.size(), macros,
                static_cast<double>(build) / 1000.0, static_cast<double>(find) / 1000.0);
}

void RunPerfTests()
{
    PrintPackConnect();
    PrintPackCompare();
    for (const size_t packs : {size_t{48}, size_t{5000}})
    {
        PrintPackSearch(packs, "soo-won", true);      // in every pack's last name, so all of it is read
        PrintPackSearch(packs, "some soo-won", true); // two texts
        PrintPackSearch(packs, "macro zebra", false); // one word everywhere, one nowhere: the slowest
    }
    TestCounted();
    TestPercentile();
    TestSecond();
    TestSpike();
    TestCleanName();
    TestFileName();
    TestRows();
    TestDue();
}
