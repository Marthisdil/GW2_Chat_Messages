// SPDX-License-Identifier: LGPL-3.0-only
// Tests for Checklist (the in-game test and screenshot checklists, local builds only). They also
// read the real docs/in-game-tests.md and docs/screenshots.md, so a change to their format that
// the checklists can't read fails here.

#include <filesystem>
#include <fstream>
#include <iterator>
#include <set>
#include <string>
#include <system_error>

#include <nlohmann/json.hpp>

#include "Checklist.h"
#include "HostInfo.h"
#include "PathText.h"
#include "TestCheck.h"

using namespace Checklist;

namespace
{
    std::string ReadFile(const char* aPath)
    {
        std::ifstream in(aPath, std::ios::binary);
        return std::string(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>());
    }

    const char* kTests =
        "# In-game tests\r\n"
        "\r\n"
        "## Progress\r\n"
        "\r\n"
        "| # | Session | Priority | Needs | State |\r\n"
        "|---|---|---|---|---|\r\n"
        "| 1 | A. Loading | 1 | A **fresh** folder. | Not run yet |\r\n"
        "\r\n"
        "## How to report\r\n"
        "\r\n"
        "**Z9. Not a check.** It's before the priorities.\r\n"
        "\r\n"
        "## Priority 1: game input\r\n"
        "\r\n"
        "Run these first.\r\n"
        "\r\n"
        "### A. Loading\r\n"
        "\r\n"
        "Start with a `fresh` folder.\r\n"
        "\r\n"
        "**A1. Loading.** Start the game.\r\n"
        "In the log: `Loaded`.\r\n"
        "\r\n"
        "**A1b. Examples** *(new, 2026-12-02)* The examples\r\n"
        "- are **there**;\r\n"
        "\r\n"
        "## Priority 3: everyday\r\n"
        "\r\n"
        "### AA. Two letters\r\n"
        "\r\n"
        "**AA12. Big.** Text.\r\n"
        "\r\n"
        "**AA13.** No title.\r\n"
        "\r\n"
        "## Report template\r\n"
        "\r\n"
        "```\r\n"
        "Build: (stamp from the log)   Nexus version: (Nexus version)   System: (system)   Nexus and addon language: (languages)   Game language:\r\n"
        "A1  A1b (did it?):  AA12  B7\r\n"
        "Nexus log warnings:\r\n"
        "```\r\n"
        "\r\n"
        "## Done (passed checks)\r\n"
        "\r\n"
        "**A2. Done.** Passed.\r\n";

    // All the text of a check or an intro, its steps one per line.
    std::string TextOf(const std::vector<Step>& aSteps)
    {
        std::string out;
        for (const Step& st : aSteps) out += (out.empty() ? "" : "\n") + st.Text;
        return out;
    }

    void TestParseTests()
    {
        const Tests t = ParseTests(kTests);
        CHECK(t.Sessions.size() == 2);
        if (t.Sessions.size() != 2) return;
        const Session& a = t.Sessions[0];
        CHECK(a.Letter == "A" && a.Title == "Loading" && a.Priority == 1);
        CHECK(TextOf(a.IntroSteps) == "Start with a fresh folder.");
        CHECK(a.Needs == "A fresh folder.");
        CHECK(a.Checks.size() == 2);
        if (a.Checks.size() == 2)
        {
            CHECK(a.Checks[0].Id == "A1" && a.Checks[0].Title == "Loading");
            CHECK(TextOf(a.Checks[0].Steps) == "Start the game. In the log: Loaded.");
            CHECK(a.Checks[1].Id == "A1b" && a.Checks[1].Title == "Examples");
            CHECK(TextOf(a.Checks[1].Steps) == "(new, 2026-12-02) The examples\n- are there;");
            CHECK(a.Checks[0].Hash.size() == 16 && a.Checks[0].Hash != a.Checks[1].Hash);
        }
        const Session& aa = t.Sessions[1];
        CHECK(aa.Letter == "AA" && aa.Priority == 3 && aa.Checks.size() == 2 && aa.Checks[0].Id == "AA12");
        CHECK(aa.Checks.size() == 2 && aa.Checks[1].Id == "AA13" && aa.Checks[1].Title.empty() && TextOf(aa.Checks[1].Steps) == "No title.");
        CHECK(aa.Needs.empty());
        CHECK(t.Template.size() == 3 && t.Template[1] == "A1  A1b (did it?):  AA12  B7");

        // A changed text changes the hash; the same text keeps it (marks stay).
        std::string changed = kTests;
        changed.replace(changed.find("Start the game."), 15, "Start the game!");
        const Tests t2 = ParseTests(changed);
        CHECK(t2.Sessions[0].Checks[0].Hash != a.Checks[0].Hash);
        CHECK(t2.Sessions[0].Checks[1].Hash == a.Checks[1].Hash);
        CHECK(ParseTests(std::string(kTests)).Sessions[0].Checks[0].Hash == a.Checks[0].Hash);
        // A priority label shows in the title but isn't part of the hash: marks stay.
        std::string labelled = kTests;
        labelled.replace(labelled.find("**A1. Loading."), 14, "**A1. [P2] Loading.");
        const Tests t3 = ParseTests(labelled);
        CHECK(t3.Sessions[0].Checks[0].Title == "[P2] Loading");
        CHECK(t3.Sessions[0].Checks[0].Hash == a.Checks[0].Hash);
        labelled.replace(labelled.find("[P2]"), 4, "[P1]");
        CHECK(ParseTests(labelled).Sessions[0].Checks[0].Hash == a.Checks[0].Hash);
        // Anything else in brackets is part of the title.
        labelled.replace(labelled.find("[P1]"), 4, "[PC]");
        CHECK(ParseTests(labelled).Sessions[0].Checks[0].Hash != a.Checks[0].Hash);
        // LF files read the same as CRLF ones.
        std::string lf;
        for (const char c : std::string(kTests))
            if (c != '\r') lf += c;
        CHECK(ParseTests(lf).Sessions[0].Checks[0].Hash == a.Checks[0].Hash);
        CHECK(ParseTests("").Sessions.empty());
    }

    void TestReport()
    {
        const Tests t = ParseTests(kTests);
        Results r;
        r.Checks["A1"]   = {EResult::Pass, "", "abc", t.Sessions[0].Checks[0].Hash};
        r.Checks["A1b"]  = {EResult::Fail, "no Filters folder", "abc", t.Sessions[0].Checks[1].Hash};
        r.Checks["AA12"] = {EResult::Skip, "", "abc", "0000000000000000"}; // marked against older text
        const std::string rep = Report(t, r, "b4d140a, 2026-12-02 07:53 UTC");
        CHECK(rep == "Build: b4d140a, 2026-12-02 07:53 UTC   Nexus version: (Nexus version)   System: (system)   Nexus and addon language: (languages)   Game language:\r\n"
                     "A1 ok (with abc)  A1b FAIL (with abc) (did it?):  AA12 changed (was skip with abc)  B7  [A1b: no Filters folder]\r\n"
                     "Nexus log warnings:\r\n");
        // The window fills in the Nexus version and the languages; the game's language stays for the tester.
        const std::string full = Report(t, r, "abc", "0.15.2.0", "de, addon de", "Wine 9.0 on Linux 6.8.0");
        CHECK(full.find("Build: abc   Nexus version: 0.15.2.0   System: Wine 9.0 on Linux 6.8.0   "
                        "Nexus and addon language: de, addon de   Game language:\r\n") == 0);
        CHECK(Report(t, r, "abc", "", "").find("Nexus version: (Nexus version)") != std::string::npos); // not known: kept
        // Marks made with the report's own build don't name it.
        CHECK(full.find("A1 ok  A1b FAIL (did it?):  AA12 changed (was skip)  B7  [") != std::string::npos);
        // AC4, 2026-12-19: a fail from an older build, against older text, isn't a new fail, and its note stays out.
        Results old;
        old.Checks["AA12"] = {EResult::Fail, "two lines", "05e35d1, 2026-12-18 01:41 UTC", "0000000000000000"};
        old.Checks["A1"]   = {EResult::Pass, "", "8f37fc8, 2026-12-18 09:00 UTC", t.Sessions[0].Checks[0].Hash}; // same commit, built again
        old.Checks["A1b"]  = {EResult::Pass, "", "", t.Sessions[0].Checks[1].Hash};                             // no build saved
        const std::string later = Report(t, old, "8f37fc8, 2026-12-19 20:51 UTC");
        CHECK(later.find("A1 ok  A1b ok (did it?):  AA12 changed (was FAIL with 05e35d1)  B7\r\n") != std::string::npos);
        old.Checks["A1b"] = {EResult::None, "a note only", "05e35d1, 2026-12-18 01:41 UTC", ""};
        CHECK(Report(t, old, "8f37fc8").find("A1b (with 05e35d1) (did it?):") != std::string::npos);
        CHECK(HostInfo::FormatVersion(0x0001000FUL, 0x00020003UL) == "1.15.2.3");
        CHECK(HostInfo::FormatVersion(0xFFFFFFFFUL, 0UL) == "65535.65535.0.0");
        CHECK(Done(r, t.Sessions[0].Checks[0]) && Done(r, t.Sessions[0].Checks[1]));
        CHECK(!Done(r, t.Sessions[1].Checks[0])); // stale
        CHECK(Stale(r.Checks["AA12"], t.Sessions[1].Checks[0]));
        // Passed: a Pass that isn't stale (the window hides those).
        CHECK(Passed(r, t.Sessions[0].Checks[0]));
        CHECK(!Passed(r, t.Sessions[0].Checks[1]));  // Fail
        CHECK(!Passed(r, t.Sessions[1].Checks[1]));  // not marked
        r.Checks["AA12"].Result = EResult::Pass;
        CHECK(!Passed(r, t.Sessions[1].Checks[0]));  // a Pass on older text: shown again
    }

    // A note belongs to the text it was written against (owner, 2026-12-24): once the check changed,
    // it's an old note, and a new result or note starts without it.
    void TestOldNotes()
    {
        const Tests t = ParseTests(kTests);
        const Check& c = t.Sessions[0].Checks[0]; // A1
        const std::string older = "0000000000000000";

        CHECK(!Old({}, c));
        CHECK(!Old({EResult::Fail, "x", "abc", c.Hash}, c));
        CHECK(Old({EResult::Fail, "x", "abc", older}, c));
        CHECK(Old({EResult::Fail, "", "abc", older}, c));
        CHECK(Old({EResult::None, "x", "abc", older}, c)); // only a note, against older text
        CHECK(!Old({EResult::None, "x", "abc", ""}, c));   // which text isn't known: kept

        // A result: an old note goes, a current one stays, and Clear (None) empties it.
        Mark m = {EResult::Fail, "sent twice", "abc", older};
        SetResult(m, c, EResult::Pass, "def");
        CHECK(m.Result == EResult::Pass && m.Note.empty() && m.Build == "def" && m.Hash == c.Hash);
        m = {EResult::None, "just typed", "abc", c.Hash};
        SetResult(m, c, EResult::Fail, "def");
        CHECK(m.Result == EResult::Fail && m.Note == "just typed" && m.Build == "def");
        SetResult(m, c, EResult::Pass, "def");
        CHECK(m.Result == EResult::Pass && m.Note == "just typed");
        SetResult(m, c, EResult::None, "def");
        CHECK(m.Result == EResult::None && m.Note.empty());

        // A note: on an old mark it starts a new one; on a current one the result and its build stay.
        m = {EResult::Fail, "sent twice", "abc", older};
        SetNote(m, c, "w\n", "def");
        CHECK(m.Result == EResult::None && m.Note == "w" && m.Build == "def" && m.Hash == c.Hash);
        m = {EResult::Fail, "", "abc", c.Hash};
        SetNote(m, c, "why", "def");
        CHECK(m.Result == EResult::Fail && m.Note == "why" && m.Build == "abc" && m.Hash == c.Hash);
        m = {EResult::None, "x", "abc", ""};
        SetNote(m, c, "xy", "def");
        CHECK(m.Note == "xy" && m.Build == "def" && m.Hash == c.Hash);

        // The report: the old result stays, the old note doesn't; an old note alone says nothing.
        Results r;
        r.Checks["A1"]   = {EResult::Fail, "sent twice", "05e35d1, 2026-12-18 01:41 UTC", older};
        r.Checks["A1b"]  = {EResult::Fail, "new note", "8f37fc8", t.Sessions[0].Checks[1].Hash};
        r.Checks["AA12"] = {EResult::None, "old words", "05e35d1", older};
        const std::string rep = Report(t, r, "8f37fc8");
        CHECK(rep.find("A1 changed (was FAIL with 05e35d1)  A1b FAIL (did it?):  AA12  B7  [A1b: new note]\r\n") != std::string::npos);
        CHECK(rep.find("sent twice") == std::string::npos && rep.find("old words") == std::string::npos);
    }

    void TestRetest()
    {
        const Tests t = ParseTests("## Priority 1: x\n\n### A. Loading\n\n"
                                   "**A1. Loading.** *(re-test, 2026-12-03: the icon changed)* Start the game.\n\n"
                                   "**A2. Tree.** *(new, 2026-12-01)* Build it; a *(re-test* later in the text doesn't count.\n\n"
                                   "**A3. Plain.** Text.\n\n## Report template\n\n```\nA1  A2  A3\n```\n");
        CHECK(t.Sessions.size() == 1);
        if (t.Sessions.size() != 1 || t.Sessions[0].Checks.size() != 3) { CHECK(false); return; }
        CHECK(t.Sessions[0].Checks[0].Retest);
        CHECK(TextOf(t.Sessions[0].Checks[0].Steps) == "(re-test, 2026-12-03: the icon changed) Start the game.");
        CHECK(!t.Sessions[0].Checks[1].Retest);
        CHECK(!t.Sessions[0].Checks[2].Retest);
    }

    const char* kShots =
        "# Screenshots\n"
        "\n"
        "## The list\n"
        "\n"
        "### 1. First run\n"
        "\n"
        "A **fresh** folder.\n"
        "\n"
        "| # | File name | What to capture | Used in | Status |\n"
        "|---|---|---|---|---|\n"
        "| 44 | `welcome.png` | The **welcome**. | The macro library | Captured (2026-11-30), retake |\n"
        "| 46 | `whats-new.png` | What's new. | Installation | Needed |\n"
        "| 47 | `done.png` | Done. | Home | Captured (2026-11-20) |\n"
        "\n"
        "### 2. All done\n"
        "\n"
        "| # | File name | What to capture | Used in | Status |\n"
        "|---|---|---|---|---|\n"
        "| 9 | `old.png` | Old. | Home | Captured |\n"
        "\n"
        "## Retakes\n"
        "\n"
        "| Image | What to change | Noted |\n"
        "|---|---|---|\n"
        "| `welcome.png` | The new look. | 2026-11-30 |\n"
        "\n"
        "## Done\n"
        "\n"
        "| 1 | `x.png` | x | x | Captured |\n";

    void TestParseShots()
    {
        const std::vector<ShotGroup> g = ParseShots(kShots);
        CHECK(g.size() == 1); // group 2 has nothing left to take
        if (g.size() != 1) return;
        CHECK(g[0].Title == "1. First run" && g[0].Setup == "A fresh folder.");
        CHECK(g[0].Shots.size() == 2);
        if (g[0].Shots.size() != 2) return;
        CHECK(g[0].Shots[0].Number == 44 && g[0].Shots[0].File == "welcome.png" && g[0].Shots[0].What == "The welcome.");
        CHECK(g[0].Shots[0].Retake == "The new look.");
        CHECK(g[0].Shots[1].File == "whats-new.png" && g[0].Shots[1].Retake.empty() && g[0].Shots[1].Status == "Needed");

        Results r;
        r.Shots["whats-new.png"] = {true, "abc", g[0].Shots[1].Hash};
        CHECK(!Stale(r.Shots["whats-new.png"], g[0].Shots[1]));
        CHECK(ShotsReport(g, r, "abc") == "Screenshots taken (build abc):\r\n- #46 whats-new.png\r\n");
        CHECK(ShotsReport(g, Results{}, "abc") == "Screenshots taken (build abc):\r\n(none yet)\r\n");

        // The report file: when, the test report, a blank line, the pictures.
        const Tests t = ParseTests(kTests);
        Results both = r;
        both.Checks["A1"] = {EResult::Pass, "", "abc", t.Sessions[0].Checks[0].Hash};
        Lists l;
        l.TestList = t;
        l.Shots    = g;
        l.TestsFile = {EFile::Ok, true, "2026-12-02 18:00 UTC"};
        l.ShotsFile = {EFile::Ok, true, "2026-12-01 09:30 UTC"};
        const std::string file = ReportFile(l, both, "abc", "2026-12-02 19:30 UTC", "0.15.2.0", "de, addon de", "Windows 10.0.26100");
        CHECK(file == "In-game test marks, written 2026-12-02 19:30 UTC (a copy: the addon reads checklist.json).\r\n\r\n" +
                          Report(t, both, "abc", "0.15.2.0", "de, addon de", "Windows 10.0.26100", "2026-12-02 18:00 UTC") + "\r\n" +
                          ShotsReport(g, both, "abc", "2026-12-01 09:30 UTC"));
        // Which list the marks were made against: its own line after the Build line.
        CHECK(file.find("Game language:\r\nList: in-game-tests.md, last changed 2026-12-02 18:00 UTC\r\n") != std::string::npos);
        CHECK(file.find("Screenshots taken (build abc; screenshots.md, last changed 2026-12-01 09:30 UTC):\r\n") != std::string::npos);
        l.TestsFile = {}; // a list that wasn't read says so: no empty report that looks like no marks
        const std::string half = ReportFile(l, both, "abc", "x");
        CHECK(half.find("in-game-tests.md wasn't read") != std::string::npos && half.find("- #46 whats-new.png") != std::string::npos);
        CHECK(file.find("A1 ok") != std::string::npos && file.find("- #46 whats-new.png") != std::string::npos);
    }

    void TestResultsJson()
    {
        Results r;
        r.Checks["A1"]  = {EResult::Pass, "fine", "b4d140a, 2026-12-02", "0123456789abcdef"};
        r.Checks["J3b"] = {EResult::Skip, "", "x", "0123456789abcdef"};
        r.Checks["B1"]  = {EResult::None, "", "", ""}; // nothing to keep
        r.Shots["welcome.png"] = {true, "x", "0123456789abcdef"};
        Results back;
        std::string err;
        CHECK(ParseResults(ResultsJson(r), back, err));
        CHECK(back.Checks.size() == 2 && back.Checks["A1"].Note == "fine" && back.Checks["A1"].Result == EResult::Pass);
        CHECK(back.Checks["J3b"].Result == EResult::Skip && back.Checks["A1"].Hash == "0123456789abcdef");
        CHECK(back.Shots.size() == 1 && back.Shots["welcome.png"].Taken);

        // Bad entries are left out; a bad file is refused.
        CHECK(ParseResults(R"({"checks":{"../x":{"result":"pass"},"A1":{"result":"pass","hash":"zz","note":"a\u0001b"},
                              "B2":"pass"},"shots":{"..\\a.png":{"taken":true},"b.png":{"taken":false}}})", back, err));
        CHECK(back.Checks.size() == 1 && back.Checks["A1"].Hash.empty() && back.Checks["A1"].Note == "ab");
        CHECK(back.Shots.empty());
        CHECK(!ParseResults("{not json", back, err) && !err.empty());
        CHECK(!ParseResults("[1,2]", back, err));
        CHECK(!ParseResults(std::string(kMaxFile + 1, ' '), back, err));
        CHECK(ParseResults("{}", back, err) && back.Checks.empty());

        // A field of the wrong type is ignored, never thrown on (the load would never finish).
        CHECK(ParseResults(R"({"checks":{"A1":{"result":1,"note":5,"build":[],"hash":{}},"A2":{"result":"fail","note":"x"}},
                              "shots":{"a.png":{"taken":"yes"},"b.png":{"taken":true,"build":7}}})", back, err));
        CHECK(back.Checks.size() == 1 && back.Checks["A2"].Result == EResult::Fail && back.Checks["A2"].Note == "x");
        CHECK(back.Shots.size() == 1 && back.Shots["b.png"].Taken && back.Shots["b.png"].Build.empty());
    }

    void TestNotesAndPlain()
    {
        CHECK(CleanNote("a\tb\nc") == "abc");
        CHECK(CleanNote(std::string(600, 'x')).size() == kMaxNote);
        std::string umlauts;
        for (int i = 0; i < 300; i++) umlauts += "\xC3\xA4"; // 600 bytes of a two-byte character
        const std::string cut = CleanNote(umlauts);
        CHECK(cut.size() == kMaxNote && (static_cast<unsigned char>(cut.back()) & 0xC0) == 0x80);
        CHECK(Plain("**A** `b` *(new)* c") == "A b (new) c");
        CHECK(HashOf("a") != HashOf("b") && HashOf("").size() == 16);
    }

    // The window wraps text at its own edge, so a paragraph's source lines are joined.
    void TestReflow()
    {
        CHECK(Reflow("one\ntwo\n  three") == "one two three");
        CHECK(Reflow("one\ntwo\n\nnext\nlines") == "one two\n\nnext lines");
        CHECK(Reflow("- first item\n  goes on\n- second\n  also\n  more") == "- first item goes on\n- second also more");
        CHECK(Reflow("intro\n- item\n  cont\n\nafter") == "intro\n- item cont\n\nafter");
        CHECK(Reflow("1. one\n   cont\n2. two") == "1. one cont\n2. two");
        CHECK(Reflow("text\nNeeds: A3\nmore") == "text\nNeeds: A3\nmore");
        CHECK(Reflow("text\n```\na\nb\n```\nafter") == "text\n```\na\nb\n```\nafter");
        CHECK(Reflow("") == "");
        CHECK(Reflow("a\r\nb") == "a b");

        // Through the parser: a check's text and a session's intro are joined.
        const std::string md =
            "## Priority 1\n\n### A. Loading\n\nIntro line\ncontinues here.\n\n"
            "**A1. Load.** First line\nsecond line.\n- item\n  more\n\nNew paragraph.\n\n"
            "## Report template\n\n```\nA1\n```\n";
        const Tests t = ParseTests(md);
        CHECK(t.Sessions.size() == 1);
        if (t.Sessions.size() != 1) return;
        CHECK(TextOf(t.Sessions[0].IntroSteps) == "Intro line continues here.");
        CHECK(t.Sessions[0].Checks.size() == 1);
        if (t.Sessions[0].Checks.size() != 1) return;
        CHECK(TextOf(t.Sessions[0].Checks[0].Steps) == "First line second line.\n- item more\n\nNew paragraph.");
    }

    // The real lists: everything to do parses, ids are unique and match their session, and the
    // report template names exactly the checks still to do.
    void TestRealFiles()
    {
        const std::string md = ReadFile("docs/in-game-tests.md");
        CHECK(!md.empty());
        Tests t;
        CHECK(TakeTests(md, t) == EFile::Ok);
        CHECK(t.Sessions.size() >= 10);
        CHECK(!t.Template.empty());
        std::set<std::string> ids, inTemplate;
        for (const Session& s : t.Sessions)
        {
            CHECK(s.Priority >= 1 && s.Priority <= 4);
            CHECK(!s.Checks.empty() || !s.IntroSteps.empty()); // a session with all done says so
            for (const Check& c : s.Checks)
            {
                CHECK(c.Id.rfind(s.Letter, 0) == 0 && c.Id.size() > s.Letter.size() &&
                      c.Id[s.Letter.size()] >= '0' && c.Id[s.Letter.size()] <= '9');
                CHECK(!TextOf(c.Steps).empty()); // the title may be empty ("**E1.** Add a Squad line...")
                const bool fresh = ids.insert(c.Id).second;
                CHECK(fresh);
                if (!fresh) std::printf("  duplicate check id %s\n", c.Id.c_str());
                // J9's crafted files: a Copy button for each file it makes, and one to delete them.
                if (c.Id == "J9")
                {
                    // Each is under its own step, whose text has the command in it.
                    size_t commands = 0;
                    for (const Step& st : c.Steps)
                    {
                        CHECK(st.Commands.size() <= 1);
                        for (const std::string& cmd : st.Commands)
                        {
                            CHECK(!ScriptCall(cmd) && st.Text.find(cmd) != std::string::npos);
                            commands++;
                        }
                    }
                    CHECK(commands == 6);
                }
            }
        }
        for (const std::string& line : t.Template)
        {
            std::string word;
            for (size_t i = 0; i <= line.size(); i++)
            {
                const char c = i < line.size() ? line[i] : ' ';
                if (std::isalnum(static_cast<unsigned char>(c))) word += c;
                else
                {
                    if (ids.count(word)) inTemplate.insert(word);
                    word.clear();
                }
            }
        }
        for (const std::string& id : ids)
            if (!inTemplate.count(id)) { std::printf("  %s isn't in the report template\n", id.c_str()); CHECK(false); }

        std::vector<ShotGroup> g;
        CHECK(TakeShots(ReadFile("docs/screenshots.md"), g) == EFile::Ok);
        CHECK(!g.empty());
        std::set<std::string> files;
        for (const ShotGroup& grp : g)
            for (const Shot& s : grp.Shots)
            {
                CHECK(s.Number > 0 && s.File.size() > 4 && s.File.compare(s.File.size() - 4, 4, ".png") == 0);
                CHECK(!s.What.empty() && files.insert(s.File).second);
            }
    }

    void TestLongCommand()
    {
        const std::string call = "powershell -File ";
        CHECK(Commands("`" + call + std::string(kMaxCommand - call.size(), 'x') + "`").size() == 1);
        CHECK(Commands("`" + call + std::string(kMaxCommand - call.size() + 1, 'x') + "`").empty());
    }

    void TestFolderSetting()
    {
        CHECK(ValidFolder("C:\\Repo\\docs") && ValidFolder("d:/x") && ValidFolder("C:\\") && ValidFolder("\\\\server\\share"));
        CHECK(!ValidFolder("") && !ValidFolder("docs") && !ValidFolder("C:docs") && !ValidFolder("..\\docs") && !ValidFolder("\\docs"));
        CHECK(!ValidFolder("\\\\.\\pipe\\x") && !ValidFolder("\\\\?\\C:\\x") && !ValidFolder("//./pipe") && !ValidFolder("\\\\\\x"));
        CHECK(!ValidFolder("C:\\a\nb") && !ValidFolder("C:\\" + std::string(kMaxFolder, 'x')));
        CHECK(FolderFromSettings(nlohmann::json{{"checklist_folder", "C:\\docs"}}) == "C:\\docs");
        CHECK(FolderFromSettings(nlohmann::json{{"checklist_folder", "docs"}}).empty());
        CHECK(FolderFromSettings(nlohmann::json{{"checklist_folder", 5}}).empty());
        CHECK(FolderFromSettings(nlohmann::json::object()).empty() && FolderFromSettings(nlohmann::json::array()).empty());
    }

    // Each file on its own: gone, too big, not a list, half written, fine; and what's shown then.
    void TestReadLists()
    {
        namespace fs = std::filesystem;
        std::error_code ec;
        const fs::path dir = fs::absolute(fs::path("build") / "tests" / L"lists \u00e4 \u2605", ec);
        fs::remove_all(dir, ec);
        const std::string folder = PathText::Utf8(dir);
        const auto write = [&](const char* aName, const std::string& aText) {
            std::ofstream(dir / aName, std::ios::binary) << aText;
        };
        Lists l = ReadLists(folder); // no such folder
        CHECK(l.TestsFile.State == EFile::Missing && l.ShotsFile.State == EFile::Missing && !l.TestsFile.Shown);
        CHECK(ReadLists("docs").TestsFile.State == EFile::Unreadable); // not a full path

        fs::create_directories(dir, ec);
        const std::string tests = kTests;
        write(kTestsFile, "\xEF\xBB\xBF" + tests); // with a byte order mark, as Notepad can save it
        l = ReadLists(folder);
        CHECK(l.TestsFile.State == EFile::Ok && l.TestsFile.Shown && l.TestList.Sessions.size() == 2);
        CHECK(l.TestsFile.Date.size() == 20 && l.TestsFile.Date.rfind("20", 0) == 0 && l.TestsFile.Date.substr(16) == " UTC");
        CHECK(l.ShotsFile.State == EFile::Missing && !l.ShotsFile.Shown);
        // The same hashes as the text parsed directly: marks carry over from the built-in lists.
        CHECK(l.TestList.Sessions[0].Checks[0].Hash == ParseTests(kTests).Sessions[0].Checks[0].Hash);

        write(kShotsFile, kShots);
        Lists both = ReadLists(folder);
        CHECK(both.ShotsFile.State == EFile::Ok && both.Shots.size() == 1);
        Lists shown;
        Use(shown, std::move(both));
        CHECK(shown.TestsFile.Shown && shown.ShotsFile.Shown && shown.Shots.size() == 1);

        // A read that fails keeps the list shown before, and says why.
        write(kTestsFile, tests + std::string(kMaxListFile, 'x'));
        fs::remove(dir / kShotsFile, ec);
        fs::create_directory(dir / kShotsFile, ec); // a folder with the file's name
        l = ReadLists(folder);
        CHECK(l.TestsFile.State == EFile::TooBig && l.ShotsFile.State == EFile::Unreadable);
        const std::string date = shown.TestsFile.Date;
        Use(shown, std::move(l));
        CHECK(shown.TestsFile.State == EFile::TooBig && shown.TestsFile.Shown && shown.TestsFile.Date == date);
        CHECK(shown.TestList.Sessions.size() == 2 && shown.Shots.size() == 1 && shown.ShotsFile.State == EFile::Unreadable);
        // At the limit it's still read.
        write(kTestsFile, tests + std::string(kMaxListFile - tests.size(), 'x'));
        CHECK(ReadLists(folder).TestsFile.State == EFile::Ok);
        fs::remove_all(dir, ec);
    }

    void TestTakeLists()
    {
        const std::string tests = kTests;
        Tests t;
        CHECK(TakeTests(tests, t) == EFile::Ok && t.Sessions.size() == 2);
        CHECK(TakeTests("", t) == EFile::NotAList && TakeTests("# Something else\n", t) == EFile::NotAList);
        CHECK(TakeTests(std::string(kTests).substr(0, std::string(kTests).find("## Done")), t) == EFile::NotAList); // only half written
        CHECK(TakeTests(std::string("a\0b", 3) + tests, t) == EFile::NotAList);
        CHECK(t.Sessions.size() == 2); // untouched by the failures
        std::vector<ShotGroup> g;
        CHECK(TakeShots(kShots, g) == EFile::Ok && g.size() == 1);
        CHECK(TakeShots(tests, g) == EFile::NotAList && g.size() == 1);
        CHECK(TakeShots("## The list\n\n## Done\n", g) == EFile::Ok && g.empty()); // nothing left to take
        // Control characters never reach a command that's copied into PowerShell.
        CHECK(TakeTests("## Priority 1: x\n\n### A. S\n\n**A1. T.** Run `tools\\x.ps1 \x1b[2J\x03 -Key F1`.\n\n"
                        "## Report template\n\n```\nA1\n```\n\n## Done\n", t) == EFile::Ok);
        const std::vector<Step>& steps = t.Sessions[0].Checks[0].Steps;
        CHECK(steps.size() == 1 && steps[0].Commands == std::vector<std::string>{"tools\\x.ps1 [2J -Key F1"});
    }

    void TestCommands()
    {
        // Slashes keep the test readable; the commands are taken as they're written.
        const auto c = Commands("Run `powershell -NoProfile -File tools/perf_report.ps1 -Dir <addon>/perf` on it, then\n"
                                "`tools/hold_hotkey.ps1 -Key F1\n-Ctrl` beside the game. Not `Say`, not `macros.json`,\n"
                                "not `x.ps1x`, and `tools/hold_hotkey.ps1 -Key F1 -Ctrl` only once.");
        CHECK(c.size() == 2);
        if (c.size() == 2)
        {
            CHECK(c[0] == "powershell -NoProfile -File tools/perf_report.ps1 -Dir <addon>/perf");
            CHECK(c[1] == "tools/hold_hotkey.ps1 -Key F1 -Ctrl");
            CHECK(FillCommand(c[0], "C:/Games/GW2 x/Chat") ==
                  "powershell -NoProfile -File tools/perf_report.ps1 -Dir 'C:/Games/GW2 x/Chat/perf'");
            CHECK(FillCommand(c[1], "C:/a") == "powershell -NoProfile -ExecutionPolicy Bypass -File tools/hold_hotkey.ps1 -Key F1 -Ctrl");
        }
        CHECK(FillCommand("tools/x.ps1 -Dir <addon>", "C:/a") == "powershell -NoProfile -ExecutionPolicy Bypass -File tools/x.ps1 -Dir C:/a");
        // SEC-039: a folder name PowerShell would read as code stays plain text.
        CHECK(FillCommand("tools/x.ps1 -Dir <addon>", "C:/$(calc);x&y's") ==
              "powershell -NoProfile -ExecutionPolicy Bypass -File tools/x.ps1 -Dir 'C:/$(calc);x&y''s'");
        CHECK(Commands("no commands `here`").empty());
        CHECK(ScriptCall("tools/x.ps1 -F") && ScriptCall("powershell -File x.ps1") && !ScriptCall("x.ps1x -F"));
        // J9: a PowerShell line on a file in the addon folder, pasted as it is, the path filled in.
        {
            const auto l = Commands("Run `'/s ' + ('{' * 3) | Set-Content -Encoding ascii -LiteralPath <addon>\\imports\\b.txt`\n"
                                    "and `Set-Content -Path <addon>\\x.txt` (not a -LiteralPath line).");
            CHECK(l.size() == 1);
            if (l.size() == 1)
            {
                CHECK(!ScriptCall(l[0]));
                CHECK(FillCommand(l[0], "C:\\GW2\\addons\\Chat") ==
                      "'/s ' + ('{' * 3) | Set-Content -Encoding ascii -LiteralPath C:\\GW2\\addons\\Chat\\imports\\b.txt");
                CHECK(FillCommand(l[0], "C:\\Program Files\\GW2's") ==
                      "'/s ' + ('{' * 3) | Set-Content -Encoding ascii -LiteralPath 'C:\\Program Files\\GW2''s\\imports\\b.txt'");
            }
        }
        const Tests t = ParseTests("## Priority 1: x\n\n### X. Rec\n\nIntro `tools/a.ps1`.\n\n**X1. One.** Run `tools/b.ps1 -F`.\n\n## Report template\n");
        CHECK(t.Sessions.size() == 1);
        if (t.Sessions.size() == 1)
        {
            CHECK(t.Sessions[0].IntroSteps.size() == 1 &&
                  t.Sessions[0].IntroSteps[0].Commands == std::vector<std::string>{"tools/a.ps1"});
            CHECK(t.Sessions[0].Checks.size() == 1 && t.Sessions[0].Checks[0].Steps.size() == 1 &&
                  t.Sessions[0].Checks[0].Steps[0].Commands == std::vector<std::string>{"tools/b.ps1 -F"});
        }
    }

    // Each command under the bullet or paragraph that needs it (owner, 2026-12-19).
    void TestSteps()
    {
        using Cmds = std::vector<std::string>;
        // Steps without a command stay together, blank lines and all.
        auto s = SplitSteps("Intro.\n\n- one\n- two\n  more\n\nEnd.");
        CHECK(s.size() == 1 && s[0].Text == "Intro.\n\n- one\n- two more\n\nEnd." && s[0].Commands.empty());
        CHECK(SplitSteps("").empty() && SplitSteps("\n \n").empty());

        // A bullet's command comes after the whole bullet, its continuation lines included.
        s = SplitSteps("Do these.\n- first: `tools/a.ps1 -F`.\n  Then look.\n- plain\n1. third `tools/b.ps1\n   -G`\n\nAfter.\n");
        CHECK(s.size() == 3);
        if (s.size() == 3)
        {
            CHECK(s[0].Text == "Do these.\n- first: tools/a.ps1 -F. Then look." && s[0].Commands == Cmds{"tools/a.ps1 -F"});
            CHECK(s[1].Text == "- plain\n1. third tools/b.ps1 -G" && s[1].Commands == Cmds{"tools/b.ps1 -G"});
            CHECK(s[2].Text == "After." && s[2].Commands.empty());
        }

        // Paragraphs are steps too; a command two steps need is under both, once each.
        s = SplitSteps("Run `x.ps1` and `x.ps1`,\nthen `y.ps1`.\n\nAgain `x.ps1`.");
        CHECK(s.size() == 2);
        if (s.size() == 2)
        {
            CHECK(s[0].Commands == (Cmds{"x.ps1", "y.ps1"}));
            CHECK(s[1].Text == "Again x.ps1." && s[1].Commands == Cmds{"x.ps1"});
        }

        // A stray ` in one step doesn't change the commands of the next.
        s = SplitSteps("- stray ` here\n- run `x.ps1`");
        CHECK(s.size() == 1 && s[0].Commands == Cmds{"x.ps1"});

        // A code block isn't cut at its blank lines or at lines that look like list items.
        s = SplitSteps("```\na\n\n- b\n```\nafter `x.ps1`");
        CHECK(s.size() == 1 && s[0].Commands == Cmds{"x.ps1"});

        // The list is an untrusted file: no more than kMaxCommands buttons per text, and none of
        // the text is lost.
        std::string many;
        for (size_t i = 0; i < kMaxCommands + 5; i++) many += "- `x" + std::to_string(i) + ".ps1`\n";
        s = SplitSteps(many + "- last");
        size_t commands = 0;
        for (const Step& st : s) commands += st.Commands.size();
        CHECK(commands == kMaxCommands && s.size() == kMaxCommands + 1);
        CHECK(!s.empty() && s.back().Text.find("- last") != std::string::npos &&
              s.back().Text.find("x" + std::to_string(kMaxCommands) + ".ps1") != std::string::npos);
    }
}

void RunChecklistTests()
{
    TestParseTests();
    TestReport();
    TestOldNotes();
    TestRetest();
    TestParseShots();
    TestResultsJson();
    TestNotesAndPlain();
    TestReflow();
    TestRealFiles();
    TestCommands();
    TestLongCommand();
    TestSteps();
    TestFolderSetting();
    TestTakeLists();
    TestReadLists();
}
