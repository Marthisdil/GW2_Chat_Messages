// SPDX-License-Identifier: LGPL-3.0-only
// Standalone tests for the sounds of scheduled macros (src/Sound.*): their names and the saved choice
// (untrusted), which sound plays, the WAV reader's limits and hostile files, and the volume.

#include <cstring>
#include <fstream>
#include <initializer_list>
#include <iterator>
#include <string>
#include <utility>
#include <vector>

#include <nlohmann/json.hpp>

#include "Sound.h"
#include "TestCheck.h"

using namespace Sound;
using nlohmann::json;

namespace
{
    void TestNames()
    {
        for (const char* ok : {"windows", "chimes", "bell_2", "file:horn.wav", "file:H\xC3\xB6rn 1.WAV"}) CHECK(ValidName(ok));
        for (const char* bad : {"", "off", "default", "Chimes", "a b", "file:", "file:.wav", "file:horn.mp3", "file:..\\horn.wav",
                                "file:a/b.wav", "file:\\\\host\\s.wav", "file:C:horn.wav", "file:a\n.wav", "file:\x7F.wav",
                                "file:\xFF.wav", "file:a?.wav", "file:\"a\".wav", "file:a|b.wav", "file:<a>.wav", "FILE:a.wav"})
            CHECK(!ValidName(bad));
        CHECK(ValidName(std::string(32, 'a')) && !ValidName(std::string(33, 'a')));
        CHECK(ValidName("file:" + std::string(116, 'a') + ".wav") && !ValidName("file:" + std::string(117, 'a') + ".wav"));
        CHECK(!ValidName(std::string("file:a\0b.wav", 12)));

        CHECK(WindowsSounds().size() == 8);
        for (const WindowsSound& s : WindowsSounds())
            CHECK(ValidName(s.Id) && !IsNewer(s.Id) && !IsFile(s.Id) && FindWindows(s.Id) == &s && *s.Label && *s.File);
        CHECK(!IsNewer(kWindows) && IsNewer("bell") && !IsNewer("file:a.wav") && IsFile("file:a.wav") && !IsNewer("off") && !IsNewer(""));
        CHECK(!FindWindows("windows") && !FindWindows("bell"));
    }

    void TestChoice()
    {
        for (const char* text : {"off", "default", "windows", "chimes", "bell", "file:horn.wav"})
        {
            bool problem = true;
            const Choice c = FromJson(json(text), problem);
            CHECK(!problem && ToJson(c) == text && c.Use == (std::string(text) == "off" ? EUse::Off : EUse::On));
        }
        for (const json& bad : {json(7), json(nullptr), json::object(), json::array(), json(true), json(""), json("file:../x.wav"), json("Off")})
        {
            bool problem = false;
            const Choice c = FromJson(bad, problem);
            CHECK(problem && c.Use == EUse::AsGeneral && ToJson(c).is_null());
        }
        CHECK(ToJson(Choice()).is_null());
        // The sound picked before stays in memory only.
        CHECK(ToJson({EUse::Off, "tada"}) == "off" && Same({EUse::Off, "tada"}, {EUse::Off, kDefault}));
        CHECK(Same({EUse::AsGeneral, "tada"}, {}) && !Same({EUse::On, "tada"}, {EUse::On, "ding"}) && !Same({EUse::On, kDefault}, {}));
    }

    void TestResolve()
    {
        for (const bool on : {false, true})
        {
            const General g{on, "tada", 100};
            CHECK(Resolve({}, g) == (on ? "tada" : ""));
            CHECK(Resolve({EUse::On, kDefault}, g) == "tada" && Resolve({EUse::On, "ding"}, g) == "ding");
            CHECK(Resolve({EUse::Off, "ding"}, g).empty());
        }
        CHECK(Resolve({EUse::On, "ding"}, {true, "tada", 0}).empty()); // volume 0: nothing, so it isn't the second's sound either
    }

    void TestSpacing()
    {
        Spacing s;
        CHECK(s.Allow(10.0) && !s.Allow(10.0) && !s.Allow(10.9) && s.Allow(11.0)); // from the last one allowed
        CHECK(!s.Allow(11.5) && s.Allow(12.0));
        CHECK(s.Allow(3.0)); // the clock began again
    }

    void TestSettings()
    {
        General g = FromSettings(json::parse(R"({"scheduled_sound":true,"scheduled_sound_name":"file:horn.wav","scheduled_sound_volume":70})"));
        CHECK(g.On && g.Name == "file:horn.wav" && g.Volume == 70);
        for (const json& none : {json::object(), json::array(), json(nullptr)})
        {
            g = FromSettings(none);
            CHECK(!g.On && g.Name == kWindows && g.Volume == 100);
        }
        CHECK(!FromSettings(json{{kOnSetting, "true"}}).On);
        for (const json& bad : {json("off"), json("default"), json("file:a\\b.wav"), json(""), json(3), json(nullptr)})
            CHECK(FromSettings(json{{kNameSetting, bad}}).Name == kWindows);
        for (const json& bad : {json(-1), json(101), json(50.5), json(18446744073709551615ull), json(INT64_MIN), json("50"), json(4294967296 + 50)})
            CHECK(FromSettings(json{{kVolumeSetting, bad}}).Volume == 100);
        CHECK(FromSettings(json{{kVolumeSetting, 0}}).Volume == 0);
    }

    // --- WAV files, made here ---------------------------------------------------------------------

    using Bytes = std::vector<uint8_t>;

    void Add16(Bytes& b, unsigned v)
    {
        b.push_back(static_cast<uint8_t>(v));
        b.push_back(static_cast<uint8_t>(v >> 8));
    }
    void Add32(Bytes& b, uint32_t v)
    {
        Add16(b, v & 0xFFFF);
        Add16(b, v >> 16);
    }
    void AddText(Bytes& b, const char* s) { b.insert(b.end(), s, s + std::strlen(s)); }

    // aSaid: the size it says it has, when that isn't its size.
    Bytes Chunk(const char* aId, const Bytes& aBody, int64_t aSaid = -1)
    {
        Bytes b;
        AddText(b, aId);
        Add32(b, aSaid >= 0 ? static_cast<uint32_t>(aSaid) : static_cast<uint32_t>(aBody.size()));
        b.insert(b.end(), aBody.begin(), aBody.end());
        if (aBody.size() % 2 != 0) b.push_back(0);
        return b;
    }

    Bytes Fmt(unsigned aTag, unsigned aChannels, uint32_t aRate, unsigned aBits, int aFrame = -1)
    {
        Bytes b;
        Add16(b, aTag);
        Add16(b, aChannels);
        Add32(b, aRate);
        Add32(b, 12345); // the byte rate isn't used
        Add16(b, aFrame >= 0 ? static_cast<unsigned>(aFrame) : aChannels * (aBits / 8));
        Add16(b, aBits);
        return b;
    }

    Bytes Extensible(unsigned aSubType, unsigned aBits, bool aOtherRest = false)
    {
        Bytes b = Fmt(0xFFFE, 2, 48000, aBits);
        Add16(b, 22);
        Add16(b, aBits);
        Add32(b, 3);
        Add16(b, aSubType);
        const Bytes rest = {0, 0, 0, 0, 0x10, 0, 0x80, 0, 0, 0xAA, 0, 0x38, 0x9B, static_cast<uint8_t>(aOtherRest ? 0x72 : 0x71)};
        b.insert(b.end(), rest.begin(), rest.end());
        return b;
    }

    Bytes File(std::initializer_list<Bytes> aChunks)
    {
        Bytes b;
        AddText(b, "RIFF");
        Add32(b, 0); // not used either
        AddText(b, "WAVE");
        for (const Bytes& c : aChunks) b.insert(b.end(), c.begin(), c.end());
        return b;
    }

    // Reads it both ways, which must agree, and never past its end.
    Check Read(const Bytes& aFile, Wave* aOut = nullptr)
    {
        Wave w;
        Format f;
        const Check whole = ReadWave(aFile, w);
        const Check head  = ReadFormat(
            [&](uint64_t aOffset, void* aTo, size_t aBytes) {
                const bool inside = aOffset <= aFile.size() && aBytes <= aFile.size() - aOffset;
                CHECK(inside);
                if (inside) std::memcpy(aTo, aFile.data() + aOffset, aBytes);
                return inside;
            },
            aFile.size(), f);
        CHECK(whole.Problem == head.Problem && whole.Seconds == head.Seconds);
        CHECK(whole.Ok() == !w.Samples.empty());
        if (whole.Ok()) CHECK(f.Frames * f.Channels == w.Samples.size() && f.DataAt + f.Frames * f.Channels * (f.Bits / 8) <= aFile.size());
        if (aOut) *aOut = std::move(w);
        return whole;
    }
    EProblem ProblemOf(const Bytes& aFile) { return Read(aFile).Problem; }

    Bytes Simple(unsigned aChannels, uint32_t aRate, unsigned aBits, size_t aFrames)
    {
        return File({Chunk("fmt ", Fmt(1, aChannels, aRate, aBits)), Chunk("data", Bytes(aFrames * aChannels * (aBits / 8), 1))});
    }

    void TestWavLimits()
    {
        CHECK(ProblemOf(Simple(1, 7999, 16, 100)) == EProblem::Rate && ProblemOf(Simple(1, 8000, 16, 100)) == EProblem::None);
        CHECK(ProblemOf(Simple(1, 96000, 16, 100)) == EProblem::None && ProblemOf(Simple(1, 96001, 16, 100)) == EProblem::Rate);
        CHECK(ProblemOf(Simple(1, 0, 16, 100)) == EProblem::Rate && ProblemOf(Simple(1, 0xFFFFFFFF, 16, 100)) == EProblem::Rate);
        CHECK(ProblemOf(Simple(1, 8000, 16, 80000)) == EProblem::None);
        Check c = Read(Simple(1, 8000, 16, 80001));
        CHECK(c.Problem == EProblem::TooLong && c.Seconds == 11 && Why(c) == "It's 11 seconds long. The limit is 10.");
        c = Read(Simple(2, 8000, 16, 8000 * 14));
        CHECK(c.Problem == EProblem::TooLong && c.Seconds == 14);
        CHECK(ProblemOf(Simple(2, 96000, 24, 960000)) == EProblem::None); // the best quality at full length fits
        CHECK(ProblemOf(Simple(0, 8000, 16, 100)) == EProblem::Damaged && ProblemOf(Simple(3, 8000, 16, 100)) == EProblem::Channels);
        for (const unsigned bits : {0u, 8u, 12u, 32u, 64u}) CHECK(ProblemOf(Simple(1, 8000, bits, 100)) == EProblem::Format);
        CHECK(ProblemOf(Simple(2, 44100, 24, 100)) == EProblem::None);

        Bytes big = Simple(1, 8000, 16, 100);
        big.resize(6291456); // what comes after its samples is skipped
        CHECK(ProblemOf(big) == EProblem::None);
        big.push_back(0);
        CHECK(ProblemOf(big) == EProblem::TooBig);
    }

    void TestWavFormats()
    {
        const Bytes data = Chunk("data", Bytes(12, 1)), fmt = Chunk("fmt ", Fmt(1, 2, 48000, 16));
        for (const unsigned tag : {0u, 2u, 3u, 0x11u, 0x55u}) CHECK(ProblemOf(File({Chunk("fmt ", Fmt(tag, 2, 48000, 16)), data})) == EProblem::Format);
        CHECK(ProblemOf(File({Chunk("fmt ", Extensible(1, 16)), data})) == EProblem::None);
        CHECK(ProblemOf(File({Chunk("fmt ", Extensible(1, 24)), data})) == EProblem::None);
        CHECK(ProblemOf(File({Chunk("fmt ", Extensible(3, 16)), data})) == EProblem::Format);
        CHECK(ProblemOf(File({Chunk("fmt ", Extensible(1, 16, true)), data})) == EProblem::Format);
        CHECK(ProblemOf(File({Chunk("fmt ", Fmt(0xFFFE, 2, 48000, 16)), data})) == EProblem::Damaged); // without its extension
        for (const int frame : {0, 2, 3, 5, 65535}) CHECK(ProblemOf(File({Chunk("fmt ", Fmt(1, 2, 48000, 16, frame)), data})) == EProblem::Damaged);

        // Other chunks, odd ones too, before and after. Only the first "data" counts.
        Wave w;
        CHECK(Read(File({Chunk("LIST", Bytes(7, 9)), fmt, Chunk("junk", {}), Chunk("fact", Bytes(1, 9)), data, Chunk("data", Bytes(40, 5)), Chunk("CDif", Bytes(3, 9))}), &w).Ok());
        CHECK(w.Channels == 2 && w.Rate == 48000 && w.Samples == std::vector<int16_t>(6, 0x0101));
        CHECK(ProblemOf(File({data})) == EProblem::Damaged && ProblemOf(File({fmt})) == EProblem::Damaged && ProblemOf(File({})) == EProblem::Damaged);
        CHECK(ProblemOf(File({data, fmt})) == EProblem::Damaged && ProblemOf(File({fmt, Chunk("data", {})})) == EProblem::Damaged);
        CHECK(ProblemOf(File({fmt, Chunk("data", Bytes(3, 1), 3)})) == EProblem::Damaged); // not one whole frame
        CHECK(Read(File({fmt, Chunk("data", Bytes(11, 1), 11)}), &w).Ok() && w.Samples.size() == 4); // half a frame at the end

        // Sizes that lie.
        for (const int64_t said : {int64_t{0xFFFFFFFF}, int64_t{0xFFFFFFFE}, int64_t{0xFFFFFFF8}, int64_t{0x80000000}, int64_t{5000}})
        {
            CHECK(Read(File({fmt, Chunk("data", Bytes(12, 1), said)}), &w).Ok() && w.Samples.size() == 6);
            CHECK(ProblemOf(File({Chunk("LIST", Bytes(12, 1), said), fmt, data})) == EProblem::Damaged);
            CHECK(ProblemOf(File({Chunk("fmt ", Fmt(1, 2, 48000, 16), said), data})) == EProblem::Damaged);
        }
        for (const int64_t said : {0, 1, 15}) CHECK(ProblemOf(File({Chunk("fmt ", Fmt(1, 2, 48000, 16), said), data})) == EProblem::Damaged);

        // Not a WAV at all.
        CHECK(ProblemOf({}) == EProblem::Damaged && ProblemOf(Bytes(11, 'R')) == EProblem::NotWav && ProblemOf(Bytes(500, 0)) == EProblem::NotWav);
        Bytes avi = File({fmt, data});
        avi[8] = 'A';
        CHECK(ProblemOf(avi) == EProblem::NotWav);

        // As many chunks as there may be, and one more.
        Bytes most = File({});
        const Bytes empty = Chunk("junk", {});
        for (int i = 0; i < kMaxChunks - 2; i++) most.insert(most.end(), empty.begin(), empty.end());
        Bytes more = most;
        more.insert(more.end(), empty.begin(), empty.end());
        for (Bytes* b : {&most, &more})
            for (const Bytes& c : {fmt, data}) b->insert(b->end(), c.begin(), c.end());
        CHECK(ProblemOf(most) == EProblem::None && ProblemOf(more) == EProblem::Damaged);

        // Cut off at every length: refused in the header, shorter in the samples, never read past the end.
        const Bytes  good   = File({Chunk("LIST", Bytes(5, 9)), Chunk("fmt ", Extensible(1, 16)), Chunk("data", Bytes(40, 1))});
        const size_t header = good.size() - 40;
        for (size_t n = 0; n < good.size(); n++) CHECK(Read(Bytes(good.begin(), good.begin() + static_cast<ptrdiff_t>(n))).Ok() == (n >= header + 4));

        // A disk that stops answering.
        Format f;
        CHECK(ReadFormat([](uint64_t, void*, size_t) { return false; }, 100, f).Problem == EProblem::CantOpen);
    }

    void TestSamples()
    {
        CHECK(To16(0x7FFFFF) == 32767 && To16(0x000080) == 1 && To16(0x00007F) == 0 && To16(-0x800000) == -32768);
        CHECK(To16(0) == 0 && To16(-0x80) == 0 && To16(-0x81) == -1 && To16(-0x100) == -1 && To16(0x100) == 1);
        Wave w;
        CHECK(Read(File({Chunk("fmt ", Fmt(1, 1, 8000, 24)), Chunk("data", {0xFF, 0xFF, 0x7F, 0x00, 0x00, 0x80, 0x00, 0x01, 0x00, 0x00, 0xFF, 0xFF})}), &w).Ok());
        CHECK((w.Samples == std::vector<int16_t>{32767, -32768, 1, -1}));
        CHECK(Read(File({Chunk("fmt ", Fmt(1, 1, 8000, 16)), Chunk("data", {0xFF, 0x7F, 0x00, 0x80, 0x01, 0x00, 0xFF, 0xFF})}), &w).Ok());
        CHECK((w.Samples == std::vector<int16_t>{32767, -32768, 1, -1}) && w.Seconds() == 4.0 / 8000);

        CHECK(AtVolume(32767, 100) == 32767 && AtVolume(-32768, 100) == -32768 && AtVolume(-32768, 50) == -8192);
        CHECK(AtVolume(20000, 0) == 0 && AtVolume(10000, 10) == 100 && AtVolume(100, -5) == 0 && AtVolume(100, 500) == 100);
        SetVolume(w, 100);
        CHECK(w.Samples[0] == 32767);
        SetVolume(w, 50);
        CHECK((w.Samples == std::vector<int16_t>{8192, -8192, 0, 0}));
        Wave silence{1, 8000, std::vector<int16_t>(10, 0)};
        SetVolume(silence, 30);
        CHECK(silence.Samples == std::vector<int16_t>(10, 0) && Wave().Seconds() == 0.0);
    }

    // Windows' own, where they are (not on every PC).
    void TestWindowsFiles()
    {
        for (const WindowsSound& s : WindowsSounds())
        {
            std::ifstream in(std::string("C:\\Windows\\Media\\") + s.File, std::ios::binary);
            if (!in) continue;
            const Bytes file((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
            Wave w;
            CHECK(Read(file, &w).Ok() && w.Seconds() > 0.2 && w.Seconds() < 8.0);
        }
    }

    void TestTexts()
    {
        List list;
        list.Items = {{kWindows, {}}, {"chimes", {}}, {"ding", {EProblem::TooLong, 14}}};
        CHECK(Label("chimes") == "Chimes" && Label(kWindows) == "Windows' default sound" && Label("file:a##b.wav") == "a##b.wav" && Label("bell") == "from a newer version");
        CHECK(Title("chimes", &list) == "Chimes" && Title("tada", &list) == "Tada (not found)" && Title("ding", &list) == "Ding (can't be used)");
        CHECK(Title("file:horn.wav", &list) == "horn.wav (not found)" && Title("file:horn.wav", nullptr) == "horn.wav" && Title("bell", &list) == "from a newer version");
        const List none;
        CHECK(StateOf("tada", nullptr).Ok() && StateOf("bell", nullptr).Problem == EProblem::Newer && StateOf(kWindows, &none).Ok());
        CHECK(StateOf("chimes", &none).Problem == EProblem::NotFound && StateOf("ding", &list).Seconds == 14);
        CHECK(PreviewText({}, &list).empty() && PreviewText({EUse::Off, "tada"}, &list) == "no sound" && PreviewText({EUse::On, kDefault}, &list) == "sound: Default");
        CHECK(PreviewText({EUse::On, "chimes"}, &list) == "sound: Chimes" && PreviewText({EUse::On, "file:horn.wav"}, &list) == "sound: horn.wav, not on this PC");
        CHECK(PreviewText({EUse::On, "ding"}, &list) == "sound: Ding" && PreviewText({EUse::On, "bell"}, &list) == "sound: from a newer version");
        CHECK(Why({}).empty());

        // The player's folder is on a network drive: their files can't be used, wherever a list is asked. Windows' own can.
        List network = list;
        network.Network = true;
        CHECK(StateOf("file:horn.wav", &network).Problem == EProblem::Network && Title("file:horn.wav", &network) == "horn.wav (can't be used)");
        CHECK(StateOf("file:horn.wav", &list).Problem == EProblem::NotFound && StateOf("chimes", &network).Ok() && StateOf("bell", &network).Problem == EProblem::Newer);
        CHECK(PreviewText({EUse::On, "file:horn.wav"}, &network) == "sound: horn.wav, not on this PC");

        // A file is found as it's written first, then however it's written; nothing else is.
        List files;
        files.Fold = [](const std::string& s) {
            std::string low = s;
            for (char& c : low)
                if (c >= 'A' && c <= 'Z') c = static_cast<char>(c - 'A' + 'a');
            return low;
        };
        files.Items = {{"chimes", {}, {}}, {"file:Horn.wav", {}, "file:horn.wav"}, {"file:HORN.wav", {EProblem::TooBig}, "file:horn.wav"}};
        CHECK(files.Find("file:HORN.wav") == &files.Items[2] && files.Find("file:horn.WAV") == &files.Items[1] && files.Find("file:Horn.wav") == &files.Items[1]);
        CHECK(!files.Find("CHIMES") && !files.Find("file:horn2.wav") && !files.Find("file:") && Title("file:horn.WAV", &files) == "horn.WAV");
        CHECK(IsWav("a.wav") && IsWav("a.b.WaV") && !IsWav(".wav") && !IsWav("a.wave") && !IsWav("awav") && !IsWav(""));
        for (int p = 1; p <= static_cast<int>(EProblem::Newer); p++) CHECK(!Why({static_cast<EProblem>(p)}).empty());
    }
}

void RunSoundTests()
{
    TestNames();
    TestChoice();
    TestResolve();
    TestSpacing();
    TestSettings();
    TestWavLimits();
    TestWavFormats();
    TestSamples();
    TestWindowsFiles();
    TestTexts();
}
