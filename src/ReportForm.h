// SPDX-License-Identifier: LGPL-3.0-only
#pragma once

// "Report a problem" and "Suggest a feature" (docs/design.md, "Reports from the game"): the form in
// the addon, turned into the address of GitHub's own form with its fields filled in. The player
// checks it there and presses Submit: the addon submits nothing.
//
// The address is made from untrusted text (names of macros and folders, error texts), so: only the
// two built-in form addresses, only the field ids listed here, every value percent-encoded down to
// letters, digits and "-_.~", and IsFormAddress checks the result again before it's opened
// (Storage::OpenReportForm). No Nexus or ImGui dependency. Tested by tests/ReportFormTests.cpp,
// which also checks the ids against .github/ISSUE_TEMPLATE/.

#include <cstddef>
#include <string>
#include <vector>

namespace ReportForm
{
    enum class EKind { Bug, Idea };

    constexpr const char* kBugUrl  = "https://github.com/Marthisdil/GW2_Chat_Messages/issues/new?template=bug_report.yml";
    constexpr const char* kIdeaUrl = "https://github.com/Marthisdil/GW2_Chat_Messages/issues/new?template=idea.yml";
    const char* BaseUrl(EKind aKind);

    // The caps, on the encoded address. Measured 2026-12-23 without signing in: GitHub took an
    // address of 6,789 characters and answered 500 at 6,889 (414 from about 8,200). Signed out, it
    // moves to kLoginUrl plus the address encoded once more: that page worked at 6,446 characters
    // and answered 500 at 6,586. Windows opened 6,598. Kept well below, for the cookies a browser
    // sends along.
    constexpr size_t kMaxUrl      = 5000;
    constexpr size_t kMaxLoginUrl = 5500;
    constexpr const char* kLoginUrl = "https://github.com/login?return_to=";

    constexpr size_t kMaxTitle = 120; // UTF-16 units
    constexpr size_t kMaxShort = 60;  // each other one-line field

    // A text the addon gathered: shown to the player, who can edit it or leave it out.
    struct Extra
    {
        std::string Text;
        bool        Include = false;
        bool Used() const { return Include && !Text.empty(); }
    };

    // Newer gathered text for a part of a report that's still being written: only in place of what
    // the addon put there itself (aAuto), so nothing the player took out or changed comes back. The
    // tick is never touched. True if the text changed.
    bool Renew(Extra& aExtra, std::string& aAuto, const std::string& aNew);

    struct Form
    {
        EKind       Kind = EKind::Bug;
        std::string Title;   // without "[Bug] " / "[Idea] "
        std::string Version; // both kinds
        // Bug
        std::string What, Steps;
        std::string Often;   // one of OftenChoices(), or ""
        std::string Build, Nexus, When;
        Extra       Error, Settings, Setup, Sends;
        // Idea
        std::string Idea, Why;
    };

    // "How often does it happen?": the English texts that go into the report (TX: looked up to show).
    const std::vector<const char*>& OftenChoices();

    // What can be left out when the address would be too long, the most important first.
    enum class EPart { What, Steps, Error, Settings, Setup, Sends, Idea, Why };
    const char* PartName(EPart aPart); // translated (TR)

    struct Page
    {
        std::string        Url;     // always within both caps, and always IsFormAddress
        std::vector<EPart> LeftOut; // whole parts that didn't fit: the player pastes them (FullText)
    };
    // The most important parts that fit; a part is in whole or not at all.
    Page Build(const Form& aForm);

    // Everything that's ticked, as text for the clipboard (CRLF lines).
    std::string FullText(const Form& aForm);

    // The ids of the form's fields the address may fill (.github/ISSUE_TEMPLATE/*.yml), and "title".
    const std::vector<std::string>& FieldIds(EKind aKind);

    // Exactly what Build makes: a built-in address, then "&id=value" with known ids, each once, and
    // nothing in a value but unreserved characters and %XX (no control character but %0A).
    bool IsFormAddress(const std::string& aUrl);

    // Valid UTF-8 with "\n" line breaks: control, bidi and invisible characters are taken out (a
    // zero-width joiner, which emoji need, is kept). A tab becomes a space.
    std::string Clean(const std::string& aText);
    // Text the addon gathered, as it goes into the form: Clean, HideUserNames, and no ``` (GitHub
    // shows the error field as a code block, which ``` would end).
    std::string Gathered(const std::string& aText);
    // The Windows (or Linux, macOS) account name in a path: C:\Users\Name\x -> C:\Users\...\x.
    std::string HideUserNames(const std::string& aText);
    // Percent-encoding: everything but A-Z a-z 0-9 - _ . ~ as %XX, byte by byte.
    std::string Encode(const std::string& aText);
}
