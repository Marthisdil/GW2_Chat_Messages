// SPDX-License-Identifier: LGPL-3.0-only
// Standalone tests for src/AlertText.cpp: the lines a Nexus alert is broken into.

#include <algorithm>
#include <string>
#include <string_view>

#include "AlertText.h"
#include "TestCheck.h"

namespace
{
    // Every character is 10 wide (a UTF-8 character counts once), so 100 is ten characters.
    float TenEach(std::string_view aText)
    {
        return 10.0f * static_cast<float>(std::count_if(aText.begin(), aText.end(), [](char c) { return (static_cast<unsigned char>(c) & 0xC0) != 0x80; }));
    }
    std::string Break(const std::string& aText, float aWidth) { return AlertText::Break(aText, aWidth, TenEach); }
    std::string Fit(const std::string& aText, float aWidth, bool aInErrorWindow) { return AlertText::Fit(aText, aWidth, TenEach, aInErrorWindow); }

    void TestMaxWidth()
    {
        CHECK(AlertText::MaxWidth(1000.0f, 24.0f) == 800.0f);  // 80% of the window
        CHECK(AlertText::MaxWidth(3840.0f, 24.0f) == 960.0f);  // at most 40 font heights
        CHECK(AlertText::MaxWidth(0.0f, 24.0f) == 0.0f);       // the window isn't known yet
    }

    void TestBreak()
    {
        CHECK(Break("", 100) == "");
        CHECK(Break("0123456789", 100) == "0123456789");       // exactly as wide as the line
        CHECK(Break("one two three", 100) == "one two\nthree");
        CHECK(Break("one two three four", 100) == "one two\nthree four");
        CHECK(Break("one  two", 100) == "one  two");           // spaces inside a line stay
        CHECK(Break("01234567   next", 100) == "01234567\nnext"); // the ones at a break go
        CHECK(Break("one\ntwo", 100) == "one\ntwo");           // a line break that's there already stays
        CHECK(Break("one two", 0) == "one two");               // no width: nothing to go by
    }

    void TestLongWord()
    {
        CHECK(Break("0123456789abcde", 100) == "0123456789\nabcde");
        CHECK(Break("hi 0123456789abcde", 100) == "hi\n0123456789\nabcde");
        CHECK(Break("0123456789ab next", 100) == "0123456789\nab next");
        // Never in the middle of a character: ü is two bytes, the dragon four.
        CHECK(Break("\xC3\xBC\xC3\xBC\xC3\xBC", 20) == "\xC3\xBC\xC3\xBC\n\xC3\xBC");
        CHECK(Break("\xF0\x9F\x90\x89\xF0\x9F\x90\x89", 10) == "\xF0\x9F\x90\x89\n\xF0\x9F\x90\x89");
        // A line narrower than one character still moves on.
        CHECK(Break("abc", 5) == "a\nb\nc");
        // Bytes that aren't UTF-8 end too.
        CHECK(!Break(std::string(50, '\x80'), 5).empty());
    }

    void TestFit()
    {
        const std::string rest = "The rest is in the error window.";
        const float w = 330; // rest (32 characters) fits on one line
        const std::string three = "Aaaa aaaa aaaa aaaa aaaa aaaa aaa Bbbb bbbb bbbb bbbb bbbb bbbb bbb Cccc cccc cccc cccc.";
        CHECK(Break(three, w) == "Aaaa aaaa aaaa aaaa aaaa aaaa aaa\nBbbb bbbb bbbb bbbb bbbb bbbb bbb\nCccc cccc cccc cccc.");
        CHECK(Fit(three, w, true) == Break(three, w)); // three lines: all of it
        // Four lines: two, and where the rest is. The second loses a word to make room for "...".
        const std::string four = three + " Dddd dddd dddd dddd dddd";
        CHECK(Fit(four, w, true) == "Aaaa aaaa aaaa aaaa aaaa aaaa aaa\nBbbb bbbb bbbb bbbb bbbb bbbb...\n" + rest);
        // No error window: all four, nothing is cut.
        CHECK(Fit(four, w, false) == Break(four, w));
        // Punctuation at the cut goes, so it never ends in ",..." or "....".
        CHECK(Fit("Aaaa aaaa aaaa aaaa aaaa aaaa aaa Bbbb bbbb bbbb, ccccccccccccccccccccc dddddddddddddddddddddddddd eeeeeeeeeeeeeeeeeeeee", w, true) ==
              "Aaaa aaaa aaaa aaaa aaaa aaaa aaa\nBbbb bbbb bbbb...\n" + rest);
        // One long word on the second line is cut inside.
        const std::string word = Fit(std::string(140, 'x'), w, true);
        CHECK(word == std::string(33, 'x') + "\n" + std::string(30, 'x') + "...\n" + rest);
        CHECK(Fit(four, 0, true) == four); // no width: left to Nexus, as before
    }

    // The clipboard message (in-game check AJ4), 415 characters: no line is ever wider than allowed.
    void TestNoLineTooWide()
    {
        const std::string text =
            "Chat Messages: Say: Line 1: it's pasted into chat, and your clipboard holds something that isn't plain text (a picture or a "
            "file, for example), which the paste would lose. Copy some text instead, or clear the clipboard, then send it again. The addon can "
            "clear it for you: turn on Advanced options in the settings' Advanced tab, then tick \"Clear a picture or file from my "
            "clipboard\" at the bottom of the General tab.";
        for (int width = 100; width <= 1500; width += 70)
        {
            const float w = static_cast<float>(width);
            for (const bool window : {true, false})
            {
                const std::string out = Fit(text, w, window);
                size_t at = 0;
                bool ok = true;
                while (at <= out.size())
                {
                    const size_t end = std::min(out.find('\n', at), out.size());
                    if (end == at || TenEach(std::string_view(out).substr(at, end - at)) > w) ok = false;
                    at = end + 1;
                }
                CHECK(ok);
            }
        }
    }
}

void RunAlertTextTests()
{
    TestMaxWidth();
    TestBreak();
    TestLongWord();
    TestFit();
    TestNoLineTooWide();
}
