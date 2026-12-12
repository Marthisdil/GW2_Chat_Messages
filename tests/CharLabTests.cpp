// SPDX-License-Identifier: LGPL-3.0-only
// The character lab's rules (src/CharLab.*): its texts, the clipboard check, the log's wording.

#include <fstream>
#include <set>
#include <sstream>
#include <string>
#include <vector>

#include "CharLab.h"
#include "ChatLine.h"
#include "TestCheck.h"

namespace
{
    using CharLab::ETry;

    void TestRuler()
    {
        const std::string r = CharLab::Ruler(250);
        CHECK(r.size() == 250);
        CHECK(r[0] == '.');
        CHECK(r[4] == ':');
        CHECK(r[9] == '1');
        CHECK(r[99] == '0');   // 100
        CHECK(r[189] == '9');  // 190
        CHECK(r[198] == '.');  // 199: where a typed line ends
        CHECK(r[199] == '0');  // 200
        CHECK(r[249] == '5');  // 250
        CHECK(CharLab::Ruler(0).empty());
    }

    void TestTexts()
    {
        const auto& texts = CharLab::Texts();
        CHECK(texts.size() >= 3);
        std::set<std::string> codes;
        bool haveE4a = false, haveE4b = false;
        for (const CharLab::Text& t : texts)
        {
            CHECK(!t.Code.empty() && !t.Title.empty() && !t.Utf8.empty());
            CHECK(codes.insert(t.Code).second); // unique
            const std::u16string u = CharLab::ToUtf16(t.Utf8);
            CHECK(u.find(u'\xFFFD') == std::u16string::npos); // valid UTF-8
            bool control = false;
            for (char16_t c : u)
                if (c < 0x20 || c == 0x7F || (c >= 0x80 && c < 0xA0)) control = true;
            if (t.Code == "E4a")
            {
                haveE4a = true;
                CHECK(t.Utf8 == "/p abc\r\ndef"); // a line break as Notepad copies it
                CHECK(control);
                CHECK(!t.Note.empty());           // says to leave the party
            }
            else
            {
                CHECK(!control);
                CHECK(t.Utf8[0] != '/'); // never a command
            }
            if (t.Code == "E4b")
            {
                haveE4b = true;
                CHECK(u.size() == 250);
            }
            else CHECK(ChatLine::Utf16Length(t.Utf8) <= 199); // fits a chat line
        }
        CHECK(haveE4a && haveE4b);
    }

    void TestUtf16()
    {
        CHECK(CharLab::ToUtf16(CharLab::kE2Text) == u"★♥č test");
        CHECK(CharLab::ToUtf16("abc") == u"abc");
        CHECK(CharLab::ToUtf16(u8"\U0001F600") == u"\U0001F600");
        CHECK(CharLab::ToUtf16(u8"\U0001F600").size() == 2);
        CHECK(CharLab::ToUtf16("\xC3") == u"\xFFFD");           // cut short
        CHECK(CharLab::ToUtf16("\xC0\x80") == u"\xFFFD\xFFFD"); // overlong
        CHECK(CharLab::ToUtf16("\xED\xA0\x80") == u"\xFFFD\xFFFD\xFFFD"); // a surrogate
        CHECK(CharLab::ToUtf16("a\xFF" "b") == u"a\xFFFD" u"b");
        CHECK(CharLab::ToUtf16("").empty());
    }

    void TestOnlyText()
    {
        std::string others;
        CHECK(CharLab::OnlyText({{13, ""}, {16, ""}, {1, ""}, {7, ""}}, others));
        CHECK(others.empty());
        CHECK(CharLab::OnlyText({}, others)); // empty: nothing to lose
        CHECK(CharLab::OnlyText({{13, ""}, {0xC100, "ExcludeClipboardContentFromMonitorProcessing"},
                                 {0xC101, "CanIncludeInClipboardHistory"}, {0xC102, "CanUploadToCloudClipboard"}},
                                others));
        CHECK(!CharLab::OnlyText({{13, ""}, {2, ""}}, others)); // a bitmap
        CHECK(others == "CF 2");
        CHECK(!CharLab::OnlyText({{13, ""}, {15, ""}, {0xC0AB, "HTML Format"}}, others)); // a file, HTML
        CHECK(others == "CF 15, \"HTML Format\"");
        CHECK(!CharLab::OnlyText({{0xC0AC, ""}}, others)); // a registered format with no name isn't text
    }

    void TestDescribe()
    {
        CHECK(CharLab::Describe(CharLab::ToUtf16(CharLab::kE2Text), true) == "the E2 text");
        CHECK(CharLab::Describe(CharLab::ToUtf16(CharLab::kE3After), true) == "the E3 after-text");
        CHECK(CharLab::Describe(u"/p abc\r\ndef", true).find("the E4a text") == 0);
        CHECK(CharLab::Describe(u"secret", true) == "other text (6 UTF-16 units)"); // never the text itself
        CHECK(CharLab::Describe(u"", false) == "no text");
        CHECK(CharLab::Holds(u"/p abc\r\ndef", "/p abc\r\ndef"));
        CHECK(!CharLab::Holds(u"/p abc\ndef", "/p abc\r\ndef")); // only the exact text is pasted
    }

    void TestNames()
    {
        CHECK(std::string(CharLab::Code(ETry::UniChar)) == "E1a");
        CHECK(std::string(CharLab::Code(ETry::PasteKeys)) == "E2d");
        CHECK(std::string(CharLab::Code(ETry::PasteChange)) == "E3");
        CHECK(CharLab::IsWay(ETry::PasteMsg) && CharLab::IsWay(ETry::PasteKeys));
        CHECK(!CharLab::IsWay(ETry::UniChar) && !CharLab::IsWay(ETry::PasteChange) && !CharLab::IsWay(ETry::PasteText));
        CHECK(CharLab::CodePoint(0x2605) == "U+2605");
        CHECK(CharLab::CodePoint(0x1F600) == "U+1F600");
        CHECK(CharLab::CodePoint(0x41) == "U+0041");
        CHECK(CharLab::LogLine(ETry::ImeChar, "U+2605", "Chat left open") == "Char lab E1b (WM_IME_CHAR U+2605): U+2605. Chat left open");
        CHECK(CharLab::LogLine(ETry::UniChar, "x", "") == "Char lab E1a (WM_UNICHAR U+2605): x");
    }

    void TestSendInput()
    {
        using CharLab::KeyEvent;
        // Which tries use SendInput, and that they're ways E3 to E5 can paste with.
        CHECK(CharLab::UsesSendInput(ETry::SendOne) && CharLab::UsesSendInput(ETry::SendFrame) && CharLab::UsesSendInput(ETry::SendHold));
        CHECK(!CharLab::UsesSendInput(ETry::PasteKeys) && !CharLab::UsesSendInput(ETry::PasteChange) && !CharLab::UsesSendInput(ETry::UniChar));
        CHECK(CharLab::IsWay(ETry::SendOne) && CharLab::IsWay(ETry::SendHold));
        for (int i = 0; i < CharLab::kE2Ways; i++) CHECK(!CharLab::UsesSendInput(CharLab::kWays[i]));
        for (size_t i = CharLab::kE2Ways; i < sizeof(CharLab::kWays) / sizeof(CharLab::kWays[0]); i++)
            CHECK(CharLab::UsesSendInput(CharLab::kWays[i]));
        CHECK(std::string(CharLab::Code(ETry::SendOne)) == "E6a");
        CHECK(std::string(CharLab::Code(ETry::SendFrame)) == "E6b");
        CHECK(std::string(CharLab::Code(ETry::SendHold)) == "E6c");

        // Only Ctrl and V, every key that goes down comes up, Ctrl down first and up last.
        for (ETry t : {ETry::SendOne, ETry::SendFrame, ETry::SendHold})
        {
            std::vector<KeyEvent> all = CharLab::Events(t, true);
            const std::vector<KeyEvent> second = CharLab::Events(t, false);
            all.insert(all.end(), second.begin(), second.end());
            CHECK(all.size() == 4);
            CHECK(all.front().Vk == 0xA2 && !all.front().Up); // left Ctrl down
            CHECK(all.back().Vk == 0xA2 && all.back().Up);    // left Ctrl up
            for (const KeyEvent& e : all) CHECK(e.Vk == 0xA2 || e.Vk == 'V');
            std::vector<uint16_t> down;
            CHECK(CharLab::StillDown(all, all.size(), down).empty());
        }
        CHECK(CharLab::Events(ETry::SendOne, false).empty()); // one call
        CHECK(CharLab::Events(ETry::SendFrame, true).size() == 3);
        CHECK(CharLab::Events(ETry::PasteKeys, true).empty());

        // The guard's key-ups after a short insert.
        const std::vector<KeyEvent> one = CharLab::Events(ETry::SendOne, true);
        std::vector<uint16_t> down;
        CHECK(CharLab::StillDown(one, 0, down).empty());            // nothing went in: nothing owed
        down.clear();
        CHECK((CharLab::StillDown(one, 1, down) == std::vector<uint16_t>{0xA2}));      // Ctrl only
        down.clear();
        CHECK((CharLab::StillDown(one, 2, down) == std::vector<uint16_t>{'V', 0xA2})); // V first, then Ctrl
        down.clear();
        CHECK((CharLab::StillDown(one, 3, down) == std::vector<uint16_t>{0xA2}));
        down.clear();
        CHECK(CharLab::StillDown(one, 99, down).empty());            // more than sent counts as all
        // E6b: Ctrl stays down between the calls, then the second call lets it go.
        down.clear();
        const std::vector<KeyEvent> first = CharLab::Events(ETry::SendFrame, true);
        CHECK((CharLab::StillDown(first, first.size(), down) == std::vector<uint16_t>{0xA2}));
        const std::vector<KeyEvent> second = CharLab::Events(ETry::SendFrame, false);
        CHECK((CharLab::StillDown(second, 0, down) == std::vector<uint16_t>{0xA2})); // still owed
        CHECK(CharLab::StillDown(second, 1, down).empty());
        // A key-up for a key we never pressed changes nothing (the player's keys are never ours).
        down.clear();
        CHECK(CharLab::StillDown({{'V', true}}, 1, down).empty());

        CHECK(CharLab::KeyNames({0x10, 0xA0, 'V', 0x01}) == "Shift, V, mouse left");
        CHECK(CharLab::KeyNames({0xA2, 0xA3, 0x11}) == "Ctrl");
        CHECK(CharLab::KeyNames({0x70, 0x87, '7'}) == "F1, F24, 7");
        CHECK(CharLab::KeyNames({0xBA}) == "key 0xBA");
        CHECK(CharLab::KeyNames({}).empty());
        CHECK(CharLab::kInputTag != 0);
    }

    // tools\check_no_recorder.ps1 must look for the same text (run from the repository root).
    void TestMarker()
    {
        const std::string marker = CharLab::kMarker;
        CHECK(marker.rfind("CHATMSG-CHAR-LAB", 0) == 0);
        std::ifstream f("tools/check_no_recorder.ps1", std::ios::binary);
        CHECK(f.good());
        std::stringstream ss;
        ss << f.rdbuf();
        CHECK(ss.str().find("\"CHATMSG-CHAR-LAB\"") != std::string::npos);
    }
}

void RunCharLabTests()
{
    TestRuler();
    TestTexts();
    TestUtf16();
    TestOnlyText();
    TestDescribe();
    TestNames();
    TestSendInput();
    TestMarker();
}
