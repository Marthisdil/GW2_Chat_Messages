// SPDX-License-Identifier: LGPL-3.0-only
// Tests for src/PackMark.* (a library pack's id, version, name and author), src/Sha256.*, and new
// ids made on several threads at once (Tree::NewId), which reading a pack off the render thread needs.

#include <atomic>
#include <fstream>
#include <iterator>
#include <set>
#include <string>
#include <thread>
#include <vector>

#include <nlohmann/json.hpp>

#include "Exchange.h"
#include "MacroTree.h"
#include "PackMark.h"
#include "Sha256.h"
#include "TestCheck.h"

namespace
{
    using nlohmann::json;
    using PackMark::CleanText;
    using PackMark::FromJson;
    using PackMark::ValidId;

    json Good()
    {
        return {{"author", "Chat Messages"}, {"id", "end-of-dragons"}, {"name", "End of Dragons"}, {"version", 2}};
    }

    json WithVersion(const json& aVersion)
    {
        json j = Good();
        j["version"] = aVersion;
        return j;
    }
}

static void TestIds()
{
    for (const char* id : {"end-of-dragons", "abc", "a-1-b", "v2-fast", "123", "abc-v2x", "abc-v", "console", "com10"})
        CHECK(ValidId(id));
    for (const char* id : {"", "ab", "-abc", "abc-", "a--b", "Abc", "a_b", "../x", "abc-v2", "abc-v10", "con", "prn", "aux",
                           "nul", "com1", "lpt1", "a/b", "a b", "a.b", "abc\n", "caf\xC3\xA9"})
        CHECK(!ValidId(id));
    CHECK(!ValidId(std::string("abc\0", 4)));
    CHECK(ValidId(std::string(60, 'a')) && !ValidId(std::string(61, 'a')));
}

static void TestMark()
{
    const auto good = FromJson(Good());
    CHECK(good && good->Id == "end-of-dragons" && good->Version == 2);
    CHECK(good && good->Name == "End of Dragons" && good->Author == "Chat Messages");
    const auto again = good ? FromJson(PackMark::ToJson(*good)) : nullptr;
    CHECK(again && again->Id == "end-of-dragons" && again->Version == 2 && again->Name == "End of Dragons" &&
          again->Author == "Chat Messages");

    CHECK(FromJson(WithVersion(1)) && FromJson(WithVersion(PackMark::kMaxVersion)));
    for (const json& bad : {json(0), json(-1), json(1.5), json("2"), json(1000000000), json(true), json(nullptr),
                            json(18446744073709551615ull)})
        CHECK(!FromJson(WithVersion(bad)));
    json noId = Good(), noVersion = Good(), badId = Good(), numberId = Good();
    noId.erase("id");
    noVersion.erase("version");
    badId["id"] = "../x";
    numberId["id"] = 5;
    CHECK(!FromJson(noId) && !FromJson(noVersion) && !FromJson(badId) && !FromJson(numberId));
    CHECK(!FromJson(json::array()) && !FromJson(json("x")) && !FromJson(json()) && !FromJson(json::object()));

    json bare = {{"id", "abc"}, {"version", 1}, {"name", 5}}; // the id and version are enough
    CHECK(FromJson(bare) && FromJson(bare)->Name.empty() && FromJson(bare)->Author.empty());
    json nasty = Good();
    nasty["name"] = "  Two\nlines\x01 ";
    nasty["author"] = std::string(5000, 'x');
    CHECK(FromJson(nasty) && FromJson(nasty)->Name == "Two lines");
    CHECK(FromJson(nasty) && FromJson(nasty)->Author.size() == PackMark::kMaxAuthorBytes);
}

static void TestCleanText()
{
    CHECK(CleanText("a\xE2\x80\xAE" "b\nc", 240) == "ab c");         // U+202E, right-to-left override
    CHECK(CleanText(" \t a \r\n\r\n b\xE2\x80\xA8" "c \n", 240) == "a b c"); // U+2028, a line break
    // The white space of other keyboards: no-break, thin and ideographic (a Chinese input method's space).
    CHECK(CleanText("\xE3\x80\x80" "a\xC2\xA0" "b\xE2\x80\x89" "c\xE3\x80\x80" "d\xC2\xA0", 240) == "a b c d");
    CHECK(CleanText("\xC2\xA0\xE3\x80\x80", 240).empty());
    CHECK(CleanText("", 240).empty() && CleanText("\xE2\x80\x8B\xEF\xBB\xBF", 240).empty()); // zero-width space, BOM
    // Blank though Unicode calls them letters or symbols: Hangul filler, Braille blank, a tag letter.
    CHECK(CleanText("a\xE3\x85\xA4\xE2\xA0\x80\xF3\xA0\x81\x81" "b", 240) == "ab");
    CHECK(CleanText("a\xEE\x80\x80" "b", 240) == "ab");              // private use: means nothing here
    const std::string family = "\xF0\x9F\x91\xA9\xE2\x80\x8D\xF0\x9F\x9A\x92"; // woman, joiner, fire engine
    CHECK(CleanText(family, 240) == family);
    const std::string heart = "\xE2\x9D\xA4\xEF\xB8\x8F"; // with the "as an emoji" mark
    CHECK(CleanText(heart, 240) == heart);
    CHECK(CleanText("\xC3\x89l\xC3\xA9gie \xE5\x9B\xA2\xE9\x98\x9F", 240) == "\xC3\x89l\xC3\xA9gie \xE5\x9B\xA2\xE9\x98\x9F");
    // Cut between characters only, and no space left at the cut.
    CHECK(CleanText("ab\xC3\xA9", 3) == "ab" && CleanText("ab\xC3\xA9", 4) == "ab\xC3\xA9");
    CHECK(CleanText("ab cd", 3) == "ab");
    CHECK(CleanText("abc", 0).empty());
    // Not UTF-8: what comes out can always be written as JSON (dump throws on invalid text).
    for (const char* bad : {"a\xFF!", "a\xC3", "\xED\xA0\x80", "\xC0\x80", "\xF8\x88\x80\x80\x80"})
    {
        bool written = true;
        try { (void)json(CleanText(bad, 240)).dump(); }
        catch (const std::exception&) { written = false; }
        CHECK(written);
    }
}

static void TestSha256()
{
    CHECK(Sha256::Hex("") == "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855");
    CHECK(Sha256::Hex("abc") == "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad");
    CHECK(Sha256::Hex(std::string(1000000, 'a')) == "cdc76e5c9914fb9281a1c7e284d73e67f1809a48a497200e046d39ccc7112cd0");
    CHECK(Sha256::Hex(std::string("\0", 1)) == "6e340b9cffb37a989ca544e6bb780a2c78901d3fb33738768511a30617afa01d");
}

// Published packs have no ids, so reading one asks for an id per item, on the download thread, while
// the render thread may be doing the same.
static void TestIdsOnThreads()
{
    json pack;
    {
        std::ifstream in("tests/samples/official/en/heart-of-thorns.json", std::ios::binary);
        pack = json::parse(std::string((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>()), nullptr, false);
    }
    CHECK(pack.is_object());
    const auto strip = [](const auto& aSelf, json& aNode) -> void
    {
        if (aNode.is_object()) aNode.erase("id");
        if (aNode.is_structured())
            for (auto& child : aNode) aSelf(aSelf, child);
    };
    strip(strip, pack);
    const std::string text = pack.dump();

    const auto unique = [](const MacroTree::Tree& aTree)
    {
        std::set<uint64_t> ids;
        size_t items = 0;
        const auto walk = [&](const auto& aSelf, const MacroTree::Node& aNode) -> void
        {
            for (const auto& c : aNode.Children)
            {
                ids.insert(c->Id);
                items++;
                aSelf(aSelf, *c);
            }
        };
        walk(walk, aTree.Root());
        walk(walk, aTree.Chains());
        return items > 0 && ids.size() == items && ids.count(0) == 0;
    };

    std::atomic<int> bad{0};
    std::vector<std::thread> threads;
    for (int t = 0; t < 4; t++)
        threads.emplace_back([&]
        {
            for (int i = 0; i < 50; i++)
            {
                const Exchange::Package p = Exchange::FromJsonText(text);
                if (!p.Ok() || !unique(p.Items)) bad++;
            }
        });
    MacroTree::Tree own;
    for (int i = 0; i < 3000; i++) own.AddMacro(nullptr, "Macro " + std::to_string(i));
    for (std::thread& t : threads) t.join();
    CHECK(bad == 0);
    CHECK(unique(own) && own.Root().Children.size() == 3000);
}

void RunPackMarkTests()
{
    TestIds();
    TestMark();
    TestCleanText();
    TestSha256();
    TestIdsOnThreads();
}
