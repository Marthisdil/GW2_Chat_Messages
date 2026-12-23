// SPDX-License-Identifier: LGPL-3.0-only
// Standalone tests for src/ReportForm.cpp (reports from the game: the address of GitHub's form).

#include <algorithm>
#include <cstring>
#include <fstream>
#include <map>
#include <string>
#include <vector>

#include "ReportForm.h"
#include "TestCheck.h"

using namespace ReportForm;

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
        return aUrl.size() <= kMaxUrl && std::strlen(kLoginUrl) + Encode(aUrl).size() <= kMaxLoginUrl;
    }

    bool Left(const Page& aPage, EPart aPart)
    {
        return std::find(aPage.LeftOut.begin(), aPage.LeftOut.end(), aPart) != aPage.LeftOut.end();
    }

    Form SmallBug()
    {
        Form f;
        f.Title    = "Nothing was sent";
        f.Version  = "2026.12.17.1920";
        f.Build    = "fdd9229, 2026-12-23 09:00 UTC";
        f.Nexus    = "2026.12.8.1165";
        f.When     = "2026-12-23 15:03:22 (UTC+0100)";
        f.What     = "I pressed the key.\nNothing happened.";
        f.Steps    = "1. Open the library.";
        f.Often    = "Every time";
        f.Error    = {"Error: 50% & more #1 = a+b?", true};
        f.Settings = {"Text size: nexus", true};
        f.Setup    = {"OK: Chat key: set\r\nNote: Map list\r\n", true};
        f.Sends    = {"12:00:00  Sent  \"Pull\"", true};
        return f;
    }

    void TestEncode()
    {
        CHECK(Encode("aZ09-_.~") == "aZ09-_.~");
        CHECK(Encode("a b&c=d#e%f+g/h?i") == "a%20b%26c%3Dd%23e%25f%2Bg%2Fh%3Fi");
        CHECK(Encode("%20") == "%2520");
        CHECK(Encode("\n\"<>\\^`{|}") == "%0A%22%3C%3E%5C%5E%60%7B%7C%7D");
        CHECK(Encode("\xC3\xBC\xE2\x98\x85\xF0\x9F\x98\x80") == "%C3%BC%E2%98%85%F0%9F%98%80");
        CHECK(Encode("").empty());
    }

    void TestClean()
    {
        CHECK(Clean("a\r\nb\rc\nd\r\n\r\n") == "a\nb\nc\nd");
        CHECK(Clean("\n\n  a\tb ") == "  a b");
        CHECK(Clean(std::string("a\0b\x01\x1B\x7F" "c", 7)) == "abc");
        CHECK(Clean("a\xC2\x85" "b\xE2\x80\xA8" "c\xC2\x9F" "d") == "a\nb\ncd");       // U+0085, U+2028, C1
        CHECK(Clean("a\xE2\x80\xAE" "b\xE2\x81\xA6" "c\xE2\x80\x8B" "d") == "abcd");   // bidi, zero-width space
        CHECK(Clean("a\xF3\xA0\x81\x81" "b") == "ab");                                 // a tag character
        CHECK(Clean("\xF0\x9F\x91\xA9\xE2\x80\x8D\xF0\x9F\x9A\x80") == "\xF0\x9F\x91\xA9\xE2\x80\x8D\xF0\x9F\x9A\x80"); // joiner kept
        CHECK(Clean("a\xFF\xC3" "b") == "a\xEF\xBF\xBD\xEF\xBF\xBD" "b");              // not UTF-8
        CHECK(Clean("\n\n").empty() && Clean("").empty());
        CHECK(Gathered("x```y````") == "x'''y'''`");
    }

    void TestUserNames()
    {
        CHECK(HideUserNames("\"C:\\Users\\Ann Lee\\Documents\\a.txt\" is gone") == "\"C:\\Users\\...\\Documents\\a.txt\" is gone");
        CHECK(HideUserNames("C:/users/ann/x and Z:\\home\\bob\\y") == "C:/users/.../x and Z:\\home\\...\\y");
        CHECK(HideUserNames("\"C:\\\\Users\\\\ann\\\\x\"") == "\"C:\\\\Users\\\\...\\\\x\"");
        CHECK(HideUserNames("\"C:\\Users\\ann\" x") == "\"C:\\Users\\...\" x");
        CHECK(HideUserNames("D:\\Games\\GW2\\addons") == "D:\\Games\\GW2\\addons");
        CHECK(HideUserNames("\\Users") == "\\Users" && HideUserNames("\\Users\\") == "\\Users\\");
        CHECK(HideUserNames("\\Usersx\\ann\\") == "\\Usersx\\ann\\");
    }

    void TestBug()
    {
        const Form f = SmallBug();
        const Page p = Build(f);
        CHECK(p.LeftOut.empty() && InCaps(p.Url) && IsFormAddress(p.Url));
        CHECK(p.Url.compare(0, std::strlen(kBugUrl) + 1, std::string(kBugUrl) + "&") == 0);
        auto q = Decode(p.Url);
        CHECK(q.size() == 11 && q["template"] == "bug_report.yml");
        CHECK(q["title"] == "[Bug] Nothing was sent");
        CHECK(q["version"] == f.Version && q["build"] == f.Build && q["nexus"] == f.Nexus && q["when"] == f.When);
        CHECK(q["what"] == f.What && q["steps"] == f.Steps && q["often"] == f.Often && q["setup"] == "Text size: nexus");
        CHECK(q["error"] == "Error: 50% & more #1 = a+b?\nSetup check:\nOK: Chat key: set\nNote: Map list\n"
                            "Last sends (newest first):\n12:00:00  Sent  \"Pull\"");

        // What isn't ticked, or is empty, isn't there at all: not left out either.
        Form g = f;
        g.Error.Include = g.Setup.Include = g.Sends.Include = false;
        g.Settings.Text.clear();
        g.Title.clear();
        const Page r = Build(g);
        q = Decode(r.Url);
        CHECK(!q.count("error") && !q.count("setup") && !q.count("title") && r.LeftOut.empty());
        CHECK(FullText(g).find("Pull") == std::string::npos);

        CHECK(Build(Form{}).Url == kBugUrl && IsFormAddress(kBugUrl));
    }

    void TestIdea()
    {
        Form f;
        f.Kind    = EKind::Idea;
        f.Title   = "Dark mode";
        f.Idea    = "A dark mode.";
        f.Why     = "Bright.";
        f.Version = "2026.12.17.1920";
        f.What    = "not this";
        f.Error   = {"nor this", true};
        const Page p = Build(f);
        auto q = Decode(p.Url);
        CHECK(p.LeftOut.empty() && IsFormAddress(p.Url) && q.size() == 5 && q["template"] == "idea.yml");
        CHECK(q["title"] == "[Idea] Dark mode" && q["idea"] == f.Idea && q["why"] == f.Why && q["version"] == f.Version);
        CHECK(FullText(f).find("this") == std::string::npos);
    }

    void TestInjection()
    {
        // Nothing in a name or an error can add a field, change the address or end the value.
        const std::string evil = "x&title=Owned&labels=y#frag\r\nHost: evil.example\" & calc.exe ?template=other.yml%26assignees=z @evil.example/";
        Form f = SmallBug();
        f.Title = f.What = f.Steps = f.When = f.Nexus = f.Often = evil;
        f.Error.Text = f.Settings.Text = f.Setup.Text = f.Sends.Text = evil;
        const Page p = Build(f);
        const std::string rest = p.Url.substr(std::strlen(kBugUrl));
        CHECK(IsFormAddress(p.Url) && Decode(p.Url).size() == 11);
        CHECK(std::count(rest.begin(), rest.end(), '&') == 10 && std::count(rest.begin(), rest.end(), '=') == 10);
        CHECK(rest.find_first_of("#?/\\\"'<> :@+") == std::string::npos);
        CHECK(Decode(p.Url)["when"].find('\n') == std::string::npos);
        // ``` can't end the error's code block.
        f.Error.Text = "a\n```\n@someone";
        CHECK(Decode(Build(f).Url)["error"].find("```") == std::string::npos);
    }

    void TestAddress()
    {
        const std::string bug = kBugUrl, idea = kIdeaUrl;
        CHECK(IsFormAddress(bug + "&what=a%20b%0A") && IsFormAddress(idea + "&idea=x&why=y"));
        CHECK(!IsFormAddress(""));
        CHECK(!IsFormAddress("http" + bug.substr(5)));
        CHECK(!IsFormAddress("https://evil.example/" + bug));
        CHECK(!IsFormAddress(bug + "x") && !IsFormAddress(bug + "&") && !IsFormAddress(bug + "#a"));
        CHECK(!IsFormAddress(bug + "&idea=x") && !IsFormAddress(idea + "&what=x"));   // the other form's field
        CHECK(!IsFormAddress(bug + "&labels=x") && !IsFormAddress(bug + "&what=a&what=b"));
        CHECK(!IsFormAddress(bug + "&what=a b") && !IsFormAddress(bug + "&what=a\"") && !IsFormAddress(bug + "&what=a=b"));
        CHECK(!IsFormAddress(bug + "&what=%") && !IsFormAddress(bug + "&what=%4") && !IsFormAddress(bug + "&what=%zz"));
        CHECK(!IsFormAddress(bug + "&what=%00") && !IsFormAddress(bug + "&what=%0D") && !IsFormAddress(bug + "&what=%7F"));
        CHECK(!IsFormAddress(bug + "&what=" + std::string(kMaxUrl, 'a')));
    }

    void TestTooLong()
    {
        // The least important part goes first, whole; the error field says so.
        Form f = SmallBug();
        f.Sends.Text = std::string(6000, 's');
        Page p = Build(f);
        CHECK(p.LeftOut == std::vector<EPart>{EPart::Sends});
        std::string error = Decode(p.Url)["error"];
        CHECK(error.find("Setup check:") != std::string::npos && error.find("ssss") == std::string::npos);
        CHECK(error.find("(Too long to fill in: Your last sends.") != std::string::npos);
        CHECK(FullText(f).find(f.Sends.Text) != std::string::npos); // all of it for the clipboard

        // A big part in the middle: what's smaller and after it still goes in.
        f = SmallBug();
        f.Setup.Text = std::string(6000, 'c');
        p = Build(f);
        CHECK(p.LeftOut == std::vector<EPart>{EPart::Setup} && Decode(p.Url)["error"].find("Pull") != std::string::npos);

        // What the player wrote goes before what the addon gathered.
        f = SmallBug();
        f.What = std::string(2000, 'w');
        f.Steps = std::string(1500, 't');
        f.Error.Text = std::string(1500, 'e');
        p = Build(f);
        CHECK(!Left(p, EPart::What) && !Left(p, EPart::Steps) && Left(p, EPart::Error) && !Left(p, EPart::Sends));

        // Text that's mostly escapes meets the sign-in cap first, and is never cut inside a
        // character: it's in whole or not at all. Every length around the edge.
        bool in = true, out = false, ok = true;
        for (size_t n = 100; n < 700; n++)
        {
            Form g;
            g.Kind = EKind::Idea;
            for (size_t i = 0; i < n; i++) g.Idea += "\xE2\x98\x85";
            const Page r = Build(g);
            const bool left = Left(r, EPart::Idea);
            ok = ok && InCaps(r.Url) && IsFormAddress(r.Url) && (left || Decode(r.Url)["idea"] == g.Idea);
            in = in && (n > 300 || !left);
            out = out || left;
        }
        CHECK(ok && in && out);

        // Everything at once, all of it wide characters: the short fields always fit.
        std::string wide;
        for (int i = 0; i < 9000; i++) wide += "\xE2\x98\x85";
        f.Title = f.Version = f.Build = f.Nexus = f.When = f.What = f.Steps = f.Often = wide;
        f.Error.Text = f.Settings.Text = f.Setup.Text = f.Sends.Text = wide;
        f.Version = f.Build = f.Nexus = std::string(9000, ' ') + "x"; // the addon's own: plain text
        p = Build(f);
        CHECK(p.LeftOut.size() == 6 && InCaps(p.Url) && IsFormAddress(p.Url));
    }

    // Gathered again while the report is still being written: the player's changes stay.
    void TestRenew()
    {
        Extra e{"old", true};
        std::string shown = "old";
        CHECK(Renew(e, shown, "new") && e.Text == "new" && shown == "new" && e.Include);
        CHECK(!Renew(e, shown, "new"));
        e.Include = false; // unticked: stays so
        CHECK(Renew(e, shown, "newer") && !e.Include && e.Text == "newer");
        e.Text = "newer without a name"; // edited: kept
        CHECK(!Renew(e, shown, "newest") && e.Text == "newer without a name");
        e.Text.clear(); // emptied by the player: stays empty
        CHECK(!Renew(e, shown, "newest") && e.Text.empty());
    }

    // The field ids and types in an issue form: "    id: x" under "  - type: y".
    std::map<std::string, std::string> FormFields(const char* aFile)
    {
        std::map<std::string, std::string> out;
        std::ifstream in(aFile);
        std::string line, type;
        while (std::getline(in, line))
        {
            if (line.rfind("  - type: ", 0) == 0) type = line.substr(10);
            if (line.rfind("    id: ", 0) == 0) out[line.substr(8)] = type;
        }
        for (auto& f : out)
            if (!f.second.empty() && f.second.back() == '\r') f.second.pop_back();
        return out;
    }

    void TestIssueForms()
    {
        const std::pair<EKind, const char*> forms[] = {{EKind::Bug, ".github/ISSUE_TEMPLATE/bug_report.yml"},
                                                       {EKind::Idea, ".github/ISSUE_TEMPLATE/idea.yml"}};
        for (const auto& form : forms)
        {
            std::map<std::string, std::string> fields;
            for (const auto& f : FormFields(form.second)) // CRLF checkouts
                fields[f.first.substr(0, f.first.find('\r'))] = f.second;
            CHECK(!fields.empty());
            const std::string base = BaseUrl(form.first), file = form.second;
            CHECK(base.substr(base.rfind('=') + 1) == file.substr(file.rfind('/') + 1));
            for (const std::string& id : FieldIds(form.first))
            {
                if (id == "title") continue; // the issue's own
                // GitHub fills in text fields only (not a dropdown or checkboxes).
                CHECK(fields.count(id) && (fields[id] == "input" || fields[id] == "textarea"));
            }
        }
    }
}

void RunReportFormTests()
{
    TestEncode();
    TestClean();
    TestUserNames();
    TestBug();
    TestIdea();
    TestInjection();
    TestAddress();
    TestTooLong();
    TestRenew();
    TestIssueForms();
}
