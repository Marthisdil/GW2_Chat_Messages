// SPDX-License-Identifier: LGPL-3.0-only
// Standalone tests for src/PackShare.cpp (sharing a pack: the address of the pack library's form).

#include <algorithm>
#include <cstring>
#include <map>
#include <string>
#include <vector>

#include "Localization.h"
#include "PackShare.h"
#include "ReportForm.h"
#include "TestCheck.h"

using namespace PackShare;

namespace
{
    // The query of an address as GitHub reads it: id -> decoded value. Split first, then decoded.
    std::map<std::string, std::string> Decode(const std::string& aUrl)
    {
        std::map<std::string, std::string> out;
        size_t at = aUrl.find('?') + 1;
        while (at <= aUrl.size())
        {
            const size_t end = std::min(aUrl.find('&', at), aUrl.size());
            const std::string pair = aUrl.substr(at, end - at);
            const size_t eq = pair.find('=');
            std::string value;
            for (size_t i = eq + 1; i < pair.size(); i++)
            {
                if (pair[i] != '%') { value += pair[i]; continue; }
                value += static_cast<char>(std::stoi(pair.substr(i + 1, 2), nullptr, 16));
                i += 2;
            }
            out[pair.substr(0, eq)] = value;
            at = end + 1;
        }
        return out;
    }

    bool InCaps(const std::string& aUrl)
    {
        return aUrl.size() <= ReportForm::kMaxUrl &&
               std::strlen(ReportForm::kLoginUrl) + ReportForm::Encode(aUrl).size() <= ReportForm::kMaxLoginUrl;
    }

    std::string Times(const std::string& aText, size_t aCount)
    {
        std::string out;
        for (size_t i = 0; i < aCount; i++) out += aText;
        return out;
    }

    // aChars characters as in German: every fifth an umlaut, with spaces between words.
    std::string Mixed(size_t aChars)
    {
        std::string out;
        for (size_t i = 0; i < aChars; i++) out += i % 5 == 2 ? "\xC3\xBC" : i % 7 == 6 ? " " : "e";
        if (out.back() == ' ') out.back() = 'e';
        return out;
    }

    void TestFull()
    {
        Form f;
        f.UpdateOf    = std::string(60, 'a');
        f.Name        = Mixed(kMaxName);
        f.Description = Mixed(kMaxDescription);
        f.Author      = Mixed(kMaxAuthor);
        for (size_t i = 0; i < kMaxTags; i++) f.Tags += (i ? ", " : "") + std::string(1, static_cast<char>('a' + i)) + Mixed(kMaxTag - 1);
        for (const EField field : kFields) CHECK(ProblemWith(f, field).empty());

        const Page p = Build(f);
        CHECK(p.LeftOut.empty() && InCaps(p.Url) && IsFormAddress(p.Url));
        auto got = Decode(p.Url);
        CHECK(got.size() == 6 && got["template"] == "share-a-pack.yml");
        CHECK(got["update_of"] == f.UpdateOf && got["name"] == f.Name && got["author"] == f.Author);
        CHECK(got["description"] == f.Description && got["tags"] == f.Tags);

        CHECK(Build(Form{}).Url == kFormUrl && Build(Form{}).LeftOut.empty() && IsFormAddress(kFormUrl));
    }

    void TestTooLong()
    {
        const std::string chinese = "\xE9\xBE\x99"; // 9 characters in the address, 15 in the sign-in page's
        Form f;
        f.Name        = Times(chinese, kMaxName);
        f.Author      = "Me";
        f.Description = Times(chinese, kMaxDescription);
        f.Tags        = "meta";
        const Page p = Build(f);
        CHECK(p.LeftOut == std::vector<EField>{EField::Description}); // the smaller one after it still fits
        CHECK(InCaps(p.Url) && IsFormAddress(p.Url));
        auto got = Decode(p.Url);
        CHECK(got["name"] == f.Name && got["author"] == "Me" && got["tags"] == "meta" && !got.count("description"));

        // Nothing typed can break the caps, not even far over the limits.
        f.Name = f.Author = f.Description = f.Tags = Times(chinese, 100000);
        CHECK(Build(f).LeftOut.size() == 4 && Build(f).Url == kFormUrl);
    }

    void TestProblems()
    {
        const auto name = [](const std::string& a) { Form f; f.Name = a; return ProblemWith(f, EField::Name); };
        CHECK(!name("ab").empty() && name("abc").empty() && name("").empty() && name("   ").empty());
        CHECK(name(std::string(60, 'a')).empty() && !name(std::string(61, 'a')).empty());
        CHECK(name(Times("\xE9\xBE\x99", 60)).empty() && !name(Times("\xF0\x9F\x90\x89", 61)).empty());
        CHECK(name(" " + std::string(60, 'a') + " ").empty()); // counted as it would arrive

        const auto text = [](const std::string& a) { Form f; f.Description = a; return ProblemWith(f, EField::Description); };
        CHECK(text("a").empty() && text(std::string(300, 'a')).empty() && !text(std::string(301, 'a')).empty());
        const auto author = [](const std::string& a) { Form f; f.Author = a; return ProblemWith(f, EField::Author); };
        CHECK(author("a").empty() && author(std::string(60, 'a')).empty() && !author(std::string(61, 'a')).empty());

        const auto tags = [](const std::string& a) { Form f; f.Tags = a; return ProblemWith(f, EField::Tags); };
        CHECK(tags("meta, jade sea").empty() && tags("meta,").empty() && tags(" , ,").empty());
        CHECK(tags(std::string(30, 'a')).empty() && !tags("x, " + std::string(31, 'a')).empty());
        std::string many;
        for (int i = 0; i < 15; i++) many += "tag" + std::to_string(i) + ",";
        CHECK(tags(many).empty() && !tags(many + "one more").empty());
        CHECK(tags(many + "tag3, TAG4").empty()); // the library counts each once

        const auto of = [](const std::string& a) { Form f; f.UpdateOf = a; return ProblemWith(f, EField::UpdateOf); };
        CHECK(of("").empty() && of("end-of-dragons").empty() && !of("../x").empty() && !of("abc-v2").empty());
        // An id that isn't valid never gets into the address.
        Form bad;
        bad.UpdateOf = "../x";
        CHECK(Build(bad).Url == kFormUrl);
    }

    void TestClean()
    {
        // Family emoji: three joined with U+200D. The library refuses the joiner.
        CHECK(Clean("\xF0\x9F\x91\xA8\xE2\x80\x8D\xF0\x9F\x91\xA9 hi") == "\xF0\x9F\x91\xA8\xF0\x9F\x91\xA9 hi");
        CHECK(Clean("a\xE2\x80\xAE" "b") == "ab");
        CHECK(Clean("  one\r\n\ttwo \n") == "one two");
        CHECK(Clean("a \xE2\x80\x8D b") == "a b"); // no double space where the joiner was
        CHECK(Clean("\xE2\x98\x85\xEF\xB8\x8F") == "\xE2\x98\x85\xEF\xB8\x8F"); // the emoji selector stays
        CHECK(CharsIn("a\xC3\xBC\xF0\x9F\x90\x89") == 3 && CharsIn("") == 0);
        CHECK(CutTo("a\xC3\xBC\xF0\x9F\x90\x89", 2) == "a\xC3\xBC" && CutTo("ab", 9) == "ab" && CutTo("ab", 0).empty());

        Form f;
        f.Name = "Dragon\xE2\x80\x8D's\nEnd & more=100% #1";
        CHECK(Decode(Build(f).Url)["name"] == "Dragon's End & more=100% #1");
        CHECK(IsFormAddress(Build(f).Url));
    }

    void TestAddress()
    {
        const std::string base = kFormUrl;
        CHECK(IsFormAddress(base + "&name=a%20b&tags=x"));
        for (const char* bad : {"&file=x", "&code=x", "&labels=x", "&assignees=x", "&title=x", "&body=x", "&rules=x", "&type=WvW",
                                "&language=English", "&name=a&name=b", "&name=%0A", "&name=%1F", "&name=%7F", "&name=a b", "&name=%4",
                                "&name=%zz", "&name=%c3%bc", "&name", "name=a", "#x", "&", "&name=a#b", "&name=a+b"})
            CHECK(!IsFormAddress(base + bad));
        for (const char* bad : {"", "https://example.com/issues/new?template=share-a-pack.yml",
                                "http://github.com/Marthisdil/GW2_Chat_Messages_Macro_Packs/issues/new?template=share-a-pack.yml",
                                "https://github.com/Marthisdil/GW2_Chat_Messages_Macro_Packs/issues/new?template=rate-a-pack.yml"})
            CHECK(!IsFormAddress(bad));
        CHECK(!IsFormAddress(ReportForm::kBugUrl) && !ReportForm::IsFormAddress(base));
        CHECK(IsFormAddress(base + "&name=" + std::string(ReportForm::kMaxUrl - base.size() - 6, 'a')));
        CHECK(!IsFormAddress(base + "&name=" + std::string(ReportForm::kMaxUrl - base.size() - 5, 'a')));
    }

    void TestNames()
    {
        for (const EField field : kFields) CHECK(*FieldName(field) != 0);
        Form f;
        f.UpdateOf = "1"; f.Name = "2"; f.Author = "3"; f.Description = "4"; f.Tags = "5";
        std::string all;
        for (const EField field : kFields) all += TextOf(f, field);
        CHECK(all == "12345");
    }
}

void RunPackShareTests()
{
    TestFull();
    TestTooLong();
    TestProblems();
    TestClean();
    TestAddress();
    TestNames();
}
