// SPDX-License-Identifier: LGPL-3.0-only
// Standalone tests for src/LabelText.cpp: names used as ImGui labels never hold a "##" (SEC-052).

#include <string>

#include "LabelText.h"
#include "TestCheck.h"

namespace
{
    void TestLabel()
    {
        CHECK(LabelText::Label("") == "");
        CHECK(LabelText::Label("Hello") == "Hello");
        CHECK(LabelText::Label("#") == "#");
        CHECK(LabelText::Label("A#B") == "A#B");
        CHECK(LabelText::Label("# #") == "# #");
        CHECK(LabelText::Label("A##B") == "A# #B");
        CHECK(LabelText::Label("A##") == "A# #");
        CHECK(LabelText::Label("##A") == "# #A");
        CHECK(LabelText::Label("###") == "# # #");
        CHECK(LabelText::Label("A###id") == "A# # #id");
        CHECK(LabelText::Label("####") == "# # # #");
        CHECK(LabelText::Label("a##b##c") == "a# #b# #c");
        // UTF-8 around it is untouched, byte for byte.
        const std::string utf8 = "Caf\xC3\xA9##\xE2\x9A\x94 \xF0\x9F\x90\x89";
        CHECK(LabelText::Label(utf8) == "Caf\xC3\xA9# #\xE2\x9A\x94 \xF0\x9F\x90\x89");
        CHECK(LabelText::Label("\xC3\xA9") == "\xC3\xA9");
    }

    void TestNoCutoffLeft()
    {
        // Whatever goes in, no "##" comes out, and removing the added spaces gives the input back.
        const std::string inputs[] = {"##", "###", "####", "#a#", "##a##", "a ## b", "##\xC3\xA9##", "#####x"};
        for (const std::string& in : inputs)
        {
            const std::string out = LabelText::Label(in);
            CHECK(out.find("##") == std::string::npos);
            std::string back;
            for (size_t i = 0; i < out.size(); i++)
            {
                const bool added = out[i] == ' ' && i > 0 && out[i - 1] == '#' && i + 1 < out.size() && out[i + 1] == '#'
                                   && in.find("# #") == std::string::npos;
                if (!added) back += out[i];
            }
            CHECK(back == in);
        }
    }

    void TestNeedsFix()
    {
        CHECK(!LabelText::NeedsFix(""));
        CHECK(!LabelText::NeedsFix("#"));
        CHECK(!LabelText::NeedsFix("a#b#c"));
        CHECK(LabelText::NeedsFix("a##b"));
        CHECK(LabelText::NeedsFix("###"));
    }
}

void RunLabelTextTests()
{
    TestLabel();
    TestNoCutoffLeft();
    TestNeedsFix();
}
