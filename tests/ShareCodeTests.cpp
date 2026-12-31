// SPDX-License-Identifier: LGPL-3.0-only
// Share codes: the envelope (src/ShareCode.*) and what's in it (Exchange::ShareCodeText,
// FromShareCode). A pasted code is untrusted: damaged, cut off, too big and newer ones are refused.

#include <algorithm>
#include <ctime>
#include <string>

#include <nlohmann/json.hpp>

#include "Exchange.h"
#include "MacroTree.h"
#include "ShareCode.h"
#include "TestCheck.h"

using namespace MacroTree;
using nlohmann::json;
using ShareCode::EProblem;

namespace
{
    EProblem Problem(const std::string& aCode)
    {
        std::string out = "left over";
        const EProblem p = ShareCode::Decode(aCode, out);
        CHECK((p == EProblem::None) == !out.empty()); // nothing half-read is handed back
        return p;
    }

    bool Decodes(const std::string& aCode, const std::string& aWant)
    {
        std::string out;
        return ShareCode::Decode(aCode, out) == EProblem::None && out == aWant;
    }

    void TestBase64()
    {
        // RFC 4648's examples: every padding.
        const char* const known[][2] = {{"f", "Zg=="}, {"fo", "Zm8="}, {"foo", "Zm9v"},
                                        {"foob", "Zm9vYg=="}, {"fooba", "Zm9vYmE="}, {"foobar", "Zm9vYmFy"}};
        for (const auto& k : known)
        {
            CHECK(ShareCode::Encode(k[0]) == std::string("CHATMSG1:") + k[1]);
            CHECK(Decodes(std::string("CHATMSG1:") + k[1], k[0]));
        }
        // Every byte value, at every place in a group.
        std::string all;
        for (int shift = 0; shift < 3; shift++)
        {
            for (int b = 0; b < 256; b++) all += static_cast<char>(b);
            all += 'x';
        }
        CHECK(Decodes(ShareCode::Encode(all), all));
        CHECK(ShareCode::Encode(std::string("\xFB\xFF", 2)) == "CHATMSG1:+/8="); // the standard alphabet
    }

    void TestIsCode()
    {
        CHECK(ShareCode::IsCode("CHATMSG1:Zg=="));
        CHECK(ShareCode::IsCode(" \r\n\tCHATMSG1:Zg=="));
        CHECK(ShareCode::IsCode("CHATMSG27:x") && ShareCode::IsCode("CHATMSG1")); // refused by Decode, with a reason
        CHECK(!ShareCode::IsCode("") && !ShareCode::IsCode("  ") && !ShareCode::IsCode("CHATMSG"));
        CHECK(!ShareCode::IsCode("CHATMSG: hello") && !ShareCode::IsCode("chatmsg1:Zg=="));
        CHECK(!ShareCode::IsCode("/s CHATMSG1:Zg==") && !ShareCode::IsCode("{\"format\":1}"));
    }

    void TestDamaged()
    {
        // Spaces and line breaks around and in it don't matter.
        CHECK(Decodes("\n CHATMSG1:Zm9v\r\nYm Fy \n", "foobar"));
        CHECK(Decodes("CHATMSG1:Zm9vYg=\n=\n", "foob"));

        for (const char* bad : {
                 "CHATMSG1", "CHATMSG1:", "CHATMSG1: \n", "CHATMSG1;Zg==", "CHATMSG 1:Zg==", // no payload or no header
                 "CHATMSG0:Zg==", "CHATMSG01:Zg==", "CHATMSG1x:Zg==", "CHATMSG99999999999999999999:Zg==",
                 "CHATMSG1:Z", "CHATMSG1:Zg", "CHATMSG1:Zg=", "CHATMSG1:Zm9vY", "CHATMSG1:Zm9vYm", // cut off
                 "CHATMSG1:=", "CHATMSG1:====", "CHATMSG1:Z===", "CHATMSG1:Zg===", "CHATMSG1:Zm9v=", // padding
                 "CHATMSG1:Zg==Zg==", "CHATMSG1:Zg=g", "CHATMSG1:Zg==x",
                 "CHATMSG1:Zh==", "CHATMSG1:Zm9=",                                                // unused bits set
                 "CHATMSG1:Zm9v*", "CHATMSG1:Zm_v", "CHATMSG1:Zm-v", "CHATMSG1:Zm\xC3\xA9v", "CHATMSG1:Zm9v.",
                 "CHATMSG1:Zm9v nice macro", "CHATMSG1:Zm9vCHATMSG1:Zm9v"})
            CHECK(Problem(bad) == EProblem::Damaged);
        CHECK(Problem(std::string("CHATMSG1:Zm9v\0Zm9v", 18)) == EProblem::Damaged);
        CHECK(Problem("Zm9v") == EProblem::Damaged);

        CHECK(Problem("CHATMSG2:Zg==") == EProblem::Newer);
        CHECK(Problem("CHATMSG12:made in another way!") == EProblem::Newer); // whatever comes after it
    }

    void TestSize()
    {
        // The biggest payload that fits, and one group more.
        const size_t most = (ShareCode::kMaxCodeBytes - 9) / 4 * 3;
        const std::string code = ShareCode::Encode(std::string(most, 'a'));
        CHECK(!code.empty() && code.size() <= ShareCode::kMaxCodeBytes);
        CHECK(Problem(code) == EProblem::None);
        CHECK(ShareCode::Encode(std::string(most + 1, 'a')).empty());
        CHECK(ShareCode::Encode(std::string(ShareCode::kMaxCodeBytes * 2, 'a')).empty());
        CHECK(Problem(code + std::string(ShareCode::kMaxCodeBytes, ' ')) == EProblem::TooBig);
        CHECK(Problem("CHATMSG2:" + std::string(ShareCode::kMaxCodeBytes, 'A')) == EProblem::TooBig);
    }

    Node* AddFull(Tree& t, Node* aParent, const char* aName)
    {
        Node* m = t.AddMacro(aParent, aName).Target;
        for (EChannel c : {EChannel::Squad, EChannel::Say, EChannel::Whisper, EChannel::Squad})
        {
            Line l;
            l.Channel = c;
            l.Message = "\xE2\x98\x85 {map} \"go\"";
            m->Lines.push_back(l);
        }
        m->Lines[2].WhisperTo = "Some Name.1234";
        m->Lines[3].SquadBroadcast = true;
        m->Hotkey = Hotkey::FromString("Ctrl+Alt+R");
        m->CooldownSec = 30;
        m->Favourite = true;
        m->LinkFile = "C:\\secret\\path.txt";
        m->Note = "my own note";
        m->GameModes = GM_PvE;
        m->MapIds = {1062};
        m->RandomLine = true;
        return m;
    }

    json PayloadOf(const std::string& aCode)
    {
        std::string text;
        CHECK(ShareCode::Decode(aCode, text) == EProblem::None);
        return json::parse(text, nullptr, false);
    }

    void TestMacroAndFolder()
    {
        Tree t;
        Node* f = t.AddFolder(nullptr, "Raids").Target;
        f->Colour = "blue";
        f->GameModes = GM_PvE;
        Node* m = AddFull(t, f, "Ready check");
        const json before = t.ToJson();

        // What's in it: no ids, hotkey, note, link file or favourite, and nothing at its default.
        const json j = PayloadOf(Exchange::ShareCodeText(*m, t.Format()));
        // Outside CHECK: CI's compiler (v143) can't read a raw string over several lines in a macro.
        const json want = json::parse(R"({"format":1,"root":{"children":[{"type":"macro","name":"Ready check",
            "cooldown_sec":30,"game_modes":["pve"],"map_ids":[1062],"random_line":true,"lines":[
            {"channel":"squad","message":"\u2605 {map} \"go\""},{"channel":"say","message":"\u2605 {map} \"go\""},
            {"channel":"whisper","message":"\u2605 {map} \"go\"","whisper_to":"Some Name.1234"},
            {"channel":"squad","message":"\u2605 {map} \"go\"","squad_broadcast":true}]}]}})");
        CHECK(j == want);
        CHECK(t.ToJson() == before); // the library isn't changed

        // Pasted: the folder with its macro, without hotkey, note or link.
        const Exchange::Package p = Exchange::FromText("Pasted macro", "\n" + Exchange::ShareCodeText(*f, t.Format()) + "\n");
        CHECK(p.Ok() && p.Warnings.empty() && p.Kind == Exchange::ESource::ShareCode && p.Source == "Share code");
        CHECK(p.Items.Root().Children.size() == 1);
        if (!p.Ok() || p.Items.Root().Children.size() != 1) return;
        const Node& folder = *p.Items.Root().Children[0];
        CHECK(folder.Name == "Raids" && folder.Colour == "blue" && folder.GameModes == GM_PvE && folder.Children.size() == 1);
        const Node& macro = *folder.Children[0];
        CHECK(macro.Name == "Ready check" && macro.RandomLine && macro.CooldownSec == 30 && macro.MapIds == m->MapIds);
        CHECK(macro.Hotkey.Empty() && macro.Note.empty() && macro.LinkFile.empty() && !macro.Favourite);
        CHECK(macro.Id != 0 && macro.Lines.size() == m->Lines.size());
        for (size_t i = 0; i < macro.Lines.size() && i < m->Lines.size(); i++)
            CHECK(macro.Lines[i].Channel == m->Lines[i].Channel && macro.Lines[i].Message == m->Lines[i].Message &&
                  macro.Lines[i].WhisperTo == m->Lines[i].WhisperTo && macro.Lines[i].SquadBroadcast == m->Lines[i].SquadBroadcast);

        // Through the usual preview and import, with where it came from in the note.
        const std::time_t when = 1766447000;
        Tree mine;
        Exchange::Options o;
        o.SourceNote = Exchange::SourceNoteLine(p.Kind, when);
        CHECK(o.SourceNote.find("from a share code.") != std::string::npos && Exchange::IsSourceLine(o.SourceNote));
        CHECK(Exchange::Apply(mine, mine.Root(), Exchange::BuildPlan(mine, mine.Root(), p.Items, o), o) == 2);
        CHECK(mine.Root().Children.size() == 1 && mine.Root().Children[0]->Children[0]->Note == o.SourceNote);
    }

    void TestChain()
    {
        Tree t;
        Node* chain = t.AddChain(nullptr, "Tarir").Target;
        chain->Note = "Starts at 01:00 UTC";
        chain->MapIds = {1043};
        Tree other;
        Node* step = t.CopyToChain(*AddFull(other, nullptr, "Formup"), *chain).Target;
        CHECK(step != nullptr);

        const std::string code = Exchange::ShareCodeText(*chain, t.Format());
        const json j = PayloadOf(code);
        CHECK(j.value("format", 0) == 2 && !j["chains"]["children"][0].contains("chain_note"));
        CHECK(j["root"]["children"].empty());
        const Exchange::Package p = Exchange::FromShareCode(code);
        CHECK(p.Ok() && p.Items.Root().Children.empty() && p.Items.Chains().Children.size() == 1);
        CHECK(p.Ok() && p.Items.Chains().Children[0]->IsChain() && p.Items.Chains().Children[0]->Children.size() == 1);

        // One of its macros on its own is an ordinary macro.
        const Exchange::Package one = Exchange::FromShareCode(Exchange::ShareCodeText(*step, t.Format()));
        CHECK(one.Ok() && one.Items.Root().Children.size() == 1 && one.Items.Chains().Children.empty());
    }

    void TestUntrusted()
    {
        Tree t;
        Node* m = t.AddMacro(nullptr, "Hello").Target;
        m->Lines.resize(1);
        m->Lines[0].Message = "Hello there";
        const std::string code = Exchange::ShareCodeText(*m, t.Format());

        // Cut off anywhere, it's refused, never read as something shorter.
        for (size_t n = 9; n < code.size(); n++)
        {
            const Exchange::Package p = Exchange::FromText("Pasted macro", code.substr(0, n));
            CHECK(!p.Ok() && p.Kind == Exchange::ESource::ShareCode && p.Items.Root().Children.empty());
            CHECK(p.Error.find("only part of it was copied") != std::string::npos);
        }
        // Text around it is said too, not read as a macro's lines.
        CHECK(!Exchange::FromText("Pasted macro", code + " have fun").Ok());
        CHECK(Exchange::FromText("Pasted macro", "CHATMSG2:abcd").Error.find("newer version") != std::string::npos);
        CHECK(Exchange::FromText("Pasted macro", "CHATMSG1:" + std::string(ShareCode::kMaxCodeBytes, 'A')).Error.find("too big") != std::string::npos);

        // Good base64 of something else: not JSON, not UTF-8, not ours, nested very deep.
        const auto from = [](const std::string& aPayload) { return Exchange::FromShareCode(ShareCode::Encode(aPayload)); };
        CHECK(!from("hello").Ok() && !from("{\"format\":1,\"root\":{\"children\":[{\"name\":\"\xFF\"}]}}").Ok());
        CHECK(!from("[1,2]").Ok() && !from("{\"a\":1}").Ok() && !from("{\"format\":1,\"root\":{\"children\":[]}}").Ok());
        CHECK(!from(std::string(90000, '[') + std::string(90000, ']')).Ok());

        // A made-up code with a hotkey, a link file, a favourite and an id: none of them come in
        // (the id is replaced), even with Keep hotkeys ticked.
        const Exchange::Package p = from(R"({"format":1,"root":{"children":[{"type":"folder","name":"F","children":[
            {"type":"macro","name":"Bad","id":"4558414D504C4531","hotkey":"W","link_file":"C:\\x.txt","favourite":true,
             "lines":[{"channel":"say","message":"a\nb"}]}]}]}})");
        CHECK(p.Ok());
        if (!p.Ok()) return;
        const Node& bad = *p.Items.Root().Children[0]->Children[0];
        CHECK(bad.Hotkey.Empty() && bad.LinkFile.empty() && bad.Id != kReservedExamplesId);
        CHECK(bad.Lines.size() == 1 && bad.Lines[0].Message == "a b");
        Exchange::Options o;
        o.KeepHotkeys = true;
        Tree mine;
        Exchange::Apply(mine, mine.Root(), Exchange::BuildPlan(mine, mine.Root(), p.Items, o), o);
        CHECK(mine.Root().Children[0]->Children[0]->Hotkey.Empty() && !mine.Root().Children[0]->Children[0]->Favourite);

        // A newer addon's file format inside a version 1 code: read like any newer export.
        const Exchange::Package newer = from(R"({"format":9,"root":{"children":[{"type":"macro","name":"N","lines":[]}]}})");
        CHECK(newer.Ok() && newer.Warnings.size() == 1);
    }

    void TestTooBig()
    {
        Tree t;
        Node* f = t.AddFolder(nullptr, "Big").Target;
        for (int i = 0; i < 30; i++)
        {
            Node* m = t.AddMacro(f, "M" + std::to_string(i)).Target;
            m->Lines.resize(kMaxLines);
            for (Line& l : m->Lines) l.Message = std::string(190, 'x');
        }
        CHECK(Exchange::ShareCodeText(*f, t.Format()).empty());
        CHECK(!Exchange::ShareCodeText(*f->Children[0], t.Format()).empty());
    }

    // The example on the wiki's Share-Codes page, both ways.
    void TestWikiExample()
    {
        const std::string code = "CHATMSG1:eyJmb3JtYXQiOjEsInJvb3QiOnsiY2hpbGRyZW4iOlt7ImxpbmVzIjpbeyJjaGFubmVsIjoic2F5IiwibWVzc2FnZSI6IkhlbGxvISJ9XSwibmFtZSI6IkhlbGxvIiwidHlwZSI6Im1hY3JvIn1dfX0=";
        Tree t;
        Node* m = t.AddMacro(nullptr, "Hello").Target;
        m->Lines.resize(1);
        m->Lines[0].Channel = EChannel::Say;
        m->Lines[0].Message = "Hello!";
        CHECK(Exchange::ShareCodeText(*m, t.Format()) == code);
        CHECK(Exchange::FromShareCode(code).Ok());
    }

    // The sizes the design counts on: most of the pack's chains fit one Discord message.
    void TestPackSizes()
    {
        const Exchange::Package pack = Exchange::FromPath("tests\\samples\\official\\en\\heart-of-thorns.json");
        CHECK(pack.Ok() && !pack.Items.Chains().Children.empty());
        if (!pack.Ok() || pack.Items.Chains().Children.empty()) return;
        size_t fit = 0;
        const auto& chains = pack.Items.Chains().Children[0]->Children;
        for (const auto& c : chains)
        {
            const std::string code = Exchange::ShareCodeText(*c, pack.Items.Format());
            CHECK(Exchange::FromShareCode(code).Ok());
            CHECK(code.find_first_of(" \r\n_*~`|") == std::string::npos); // one line, nothing Discord formats
            if (code.size() <= ShareCode::kDiscordLimit) fit++;
        }
        CHECK(fit * 2 > chains.size());
    }
}

namespace
{
    // A code has no room for the library pack a folder came from.
    void TestNoPackMark()
    {
        Tree t;
        Node* folder = t.AddFolder(nullptr, "Pack").Target;
        folder->Pack = std::make_shared<const PackMark::Mark>(PackMark::Mark{"end-of-dragons", 2, "Name", "Author"});
        Node* inner = t.AddFolder(folder, "Inner").Target;
        inner->Pack = folder->Pack;
        CHECK(t.AddMacro(inner, "Hello").Ok);
        CHECK(PayloadOf(Exchange::ShareCodeText(*folder)).dump().find("\"pack\"") == std::string::npos);
    }
}

namespace
{
    // Whether aKey is anywhere in aJson, as an object's key. Not inside a pack's mark, which has an id of its own.
    bool HasKey(const json& aJson, const char* aKey)
    {
        if (aJson.is_object() && aJson.contains(aKey)) return true;
        for (const auto& item : aJson.items())
            if (item.value().is_structured() && item.key() != "pack" && HasKey(item.value(), aKey)) return true;
        return false;
    }

    std::shared_ptr<const PackMark::Mark> SomeMark()
    {
        return std::make_shared<const PackMark::Mark>(PackMark::Mark{"end-of-dragons", 2, "Name", "Author"});
    }

    // A pack to share with the macro pack library: as a code and as a file.
    void TestLibraryCode()
    {
        Tree t;
        Node* f = t.AddFolder(nullptr, "Raids").Target;
        f->Pack = SomeMark();
        Node* m = AddFull(t, f, "Ready check");
        Node* chain = t.AddChain(nullptr, "Tarir").Target;
        chain->Note = "Imported 2026-12-05 23:41 UTC: the player's own words"; // an import never writes a chain's note
        Tree other;
        Node* step = t.CopyToChain(*AddFull(other, nullptr, "Formup"), *chain).Target;
        CHECK(step != nullptr);
        if (!step) return;
        const json before = t.ToJson();

        for (const Node* n : {static_cast<const Node*>(f), static_cast<const Node*>(chain), static_cast<const Node*>(m)})
        {
            const json with = PayloadOf(Exchange::LibraryCode(*n, true, t.Format()));
            const json without = PayloadOf(Exchange::LibraryCode(*n, false, t.Format()));
            for (const char* key : {"id", "expanded", "hotkey", "link_file", "favourite", "saved_by", "kind"})
                CHECK(!HasKey(with, key) && !HasKey(without, key));
            CHECK(HasKey(with, "note") && !HasKey(without, "note") && !HasKey(without, "chain_note"));
            CHECK(HasKey(with, "chain_note") == (n == chain));
            CHECK(HasKey(with, "pack") == (n == f) && HasKey(without, "pack") == (n == f)); // the mark: for the reviewer
            CHECK(!HasKey(PayloadOf(Exchange::ShareCodeText(*n, t.Format())), "pack"));     // not in an ordinary code

            // The file has the same in it.
            for (const bool notes : {false, true})
            {
                json file = json::parse(Exchange::LibraryFileText(*n, notes, t.Format()), nullptr, false);
                CHECK(file.value("kind", std::string()) == "export" && file.erase("saved_by") == 1 && file.erase("kind") == 1);
                CHECK(file == (notes ? with : without));
            }
            CHECK(Exchange::FromShareCode(Exchange::LibraryCode(*n, true, t.Format())).Ok());
        }
        CHECK(PayloadOf(Exchange::LibraryCode(*chain, true))["chains"]["children"][0]["chain_note"] == chain->Note);
        CHECK(t.ToJson() == before); // the library isn't changed

        // The line an import put at a macro's note is the player's, not the pack's: whatever language it's in.
        const auto noteOf = [&](const std::string& aNote) -> std::string {
            m->Note = aNote;
            const json j = PayloadOf(Exchange::LibraryCode(*m, true))["root"]["children"][0];
            const auto facts = Exchange::FactsFor(*m); // the window shows the same
            CHECK(facts.Notes.size() == j.count("note") && (facts.Notes.empty() || facts.Notes[0].Text == j["note"]));
            return j.contains("note") ? j["note"].get<std::string>() : "(none)";
        };
        CHECK(noteOf("Imported 2026-12-05 23:41 UTC from an export file.\nWait for the tag") == "Wait for the tag");
        CHECK(noteOf("Importiert 2026-12-26 10:00 UTC aus der Makropaket-Bibliothek.\nEins\nZwei") == "Eins\nZwei");
        CHECK(noteOf("Imported 2026-12-05 23:41 UTC from an export file.") == "(none)");
        CHECK(noteOf("Wait\n2026-12-05 23:41 UTC") == "Wait\n2026-12-05 23:41 UTC"); // only a first line
        CHECK(noteOf("") == "(none)");
    }

    // What the window says about a pack before it's shared.
    void TestShareFacts()
    {
        Tree t;
        Node* f = t.AddFolder(nullptr, "Raids").Target;
        Node* m = AddFull(t, f, "Ready check"); // a hotkey, a link file, a note, a whisper to a name
        CHECK(t.AddMacro(f, "Plain").Ok);
        Node* inner = t.AddFolder(f, "Inner").Target;
        Node* w = t.AddMacro(inner, "Whispers").Target;
        for (const char* to : {"", " ", "{random 1 2}", "Other Name.1234"})
        {
            Line l;
            l.Channel = EChannel::Whisper;
            l.Message = "hi";
            l.WhisperTo = to;
            w->Lines.push_back(l);
        }
        w->Lines.push_back(Line{}); // not a whisper: what's in its name field isn't sent
        w->Lines.back().WhisperTo = "Old Name.1234";

        // A newer version's channel keeps its name when it's written, so that one counts too (SEC-091).
        Node* newer = t.AddMacro(inner, "Newer").Target;
        for (const char* to : {"", "Third Name.1234"})
        {
            Line l;
            l.UnknownChannel = "whisper_group";
            l.Message = "hi";
            l.WhisperTo = to;
            newer->Lines.push_back(l);
        }
        CHECK(Exchange::FactsFor(*newer).NamedWhispers == 1);
        for (const bool file : {false, true})
        {
            const json j = file ? json::parse(Exchange::LibraryFileText(*newer, false)) : PayloadOf(Exchange::LibraryCode(*newer, false));
            CHECK(j["root"]["children"][0]["lines"][1].value("whisper_to", std::string()) == "Third Name.1234");
        }

        const Exchange::ShareFacts facts = Exchange::FactsFor(*f);
        CHECK(facts.Hotkeys == 1 && facts.Links == 1 && facts.NamedWhispers == 3);
        CHECK(facts.Notes.size() == 1 && facts.Notes[0].Path == "Raids > Ready check" && facts.Notes[0].Text == m->Note);
        CHECK(!Exchange::HasWrittenName("") && !Exchange::HasWrittenName("  ") && Exchange::HasWrittenName("Some Name.1234"));

        Node* chain = t.AddChain(nullptr, "Tarir").Target;
        chain->Note = "Starts at 01:00 UTC";
        const Exchange::ShareFacts c = Exchange::FactsFor(*chain);
        CHECK(c.Hotkeys == 0 && c.Links == 0 && c.NamedWhispers == 0);
        CHECK(c.Notes.size() == 1 && c.Notes[0].Path == "Tarir" && c.Notes[0].Text == chain->Note);

        // Two stages with the same message: once in the chain, and with a stage shared on its own.
        Node* series = t.AddSeries(nullptr, "Rally").Target;
        CHECK(t.CopyToSeries(*w, *series).Ok);
        Node* second = t.CopyToSeries(*w, *series).Target;
        CHECK(second != nullptr);
        if (!second) return;
        CHECK(t.SetSameMessage(*second, true).Ok && second->Lines.empty());
        CHECK(Exchange::FactsFor(*series).NamedWhispers == 1 && Exchange::FactsFor(*second).NamedWhispers == 1);
        // A sound that's the player's own file, on a macro and on a schedule chain; not one that's off or Windows'.
        MacroTree::Node sounds, own, off, windows;
        for (MacroTree::Node* n : {&own, &off, &windows}) n->Type = MacroTree::ENodeType::Macro;
        own.Schedule.Sound     = {Sound::EUse::On, "file:mine.wav"};
        off.Schedule.Sound     = {Sound::EUse::Off, "file:mine.wav"};
        windows.Schedule.Sound = {Sound::EUse::On, Sound::kDefault};
        CHECK(Exchange::FactsFor(own).OwnSounds == 1 && Exchange::FactsFor(off).OwnSounds == 0);
        CHECK(Exchange::FactsFor(windows).OwnSounds == 0);
        sounds.SeriesSound = {Sound::EUse::On, "file:mine.wav"};
        CHECK(Exchange::FactsFor(sounds).OwnSounds == 1);
        CHECK(HasKey(PayloadOf(Exchange::LibraryCode(*second, false)), "whisper_to"));
    }
}

void RunShareCodeTests()
{
    TestLibraryCode();
    TestShareFacts();
    TestNoPackMark();
    TestBase64();
    TestIsCode();
    TestDamaged();
    TestSize();
    TestMacroAndFolder();
    TestChain();
    TestUntrusted();
    TestTooBig();
    TestWikiExample();
    TestPackSizes();
}
