// SPDX-License-Identifier: LGPL-3.0-only
#pragma once

// The in-game test and screenshot checklists (docs/design.md, "Test checklists"): the owner's
// to-do lists, docs/in-game-tests.md and docs/screenshots.md, read in the game so testing needs
// no tabbing out. Like the frame recorder, they're only in builds made on the owner's PC
// (CHATMSG_PERF_RECORDER), plus the unit tests
// (CHATMSG_UNIT_TESTS): no published release has them. English only: they're test tools.
//
// The two files are read from a folder the owner chooses (FolderDialog.h), so a changed list
// needs no new DLL; none is built in. They're an untrusted input (docs/security-review.md).
//
// This module reads the two markdown files, keeps the marks (pass / fail / skip and a note per
// check, "taken" per picture, each with the build it was made with and a hash of the text it
// was made against, so a changed check shows as changed), saves them as JSON
// (<addon>\checklist.json) and fills in the report template. No Nexus or ImGui dependency.
// Tested by tests/ChecklistTests.cpp, which also reads the real files, so a format change in
// them fails the tests.

#if defined(CHATMSG_PERF_RECORDER) || defined(CHATMSG_UNIT_TESTS)

#include <cstddef>
#include <map>
#include <string>
#include <vector>

#include <nlohmann/json_fwd.hpp>

namespace Checklist
{
    // In the DLL's text, so tools\check_no_recorder.ps1 can tell a build has the checklists.
    // Keep it the same as in that script.
    extern const char kMarker[];

    constexpr const char* kResultsFile = "checklist.json";
    constexpr const char* kReportFile  = "checklist_report.txt"; // ReportFile, written with each save
    constexpr int         kFormat      = 1;
    constexpr size_t      kMaxNote     = 500;          // bytes in a note
    constexpr size_t      kMaxFile     = 1024 * 1024;  // checklist.json is refused beyond this

    // --- docs/in-game-tests.md -----------------------------------------------------------------

    // A piece of a check's text (or a session's intro) and the commands it asks you to run, which
    // the window shows right under it, each with a Copy button.
    struct Step
    {
        std::string Text; // ready to show (markdown marks removed)
        std::vector<std::string> Commands; // the PowerShell commands in it (Commands)
    };

    struct Check
    {
        std::string Id;    // "A1", "J3b"
        std::string Title; // "Loading"
        std::vector<Step> Steps; // its text (SplitSteps)
        std::string Hash;  // of its id, title (without a "[P1] " label) and text as written
        bool        Retest = false; // its text starts with "*(re-test": it passed before and is due again
    };

    struct Session
    {
        std::string Letter;   // "A", "AA"
        std::string Title;    // "Loading and the library"
        std::vector<Step> IntroSteps; // the text before its first check (empty if none)
        std::string Needs;    // from the Progress table ("" if not there)
        int         Priority = 0; // the "## Priority N" it's under
        std::vector<Check> Checks;
    };

    struct Tests
    {
        std::vector<Session>     Sessions; // in the file's order (run order)
        std::vector<std::string> Template; // the report template's lines
    };

    // Reads the to-do part (the "## Priority N" sections, up to "## Report template") and the
    // report template. Done checks are not read.
    Tests ParseTests(const std::string& aMarkdown);

    // --- docs/screenshots.md -------------------------------------------------------------------

    struct Shot
    {
        int         Number = 0;
        std::string File;   // "welcome.png"
        std::string What;   // what to capture, ready to show
        std::string UsedIn; // the wiki page
        std::string Status; // "Needed", "Captured (2026-11-30), retake"
        std::string Retake; // what to change, from the Retakes table ("" if none)
        std::string Hash;   // of its row (and retake note) as written
    };

    struct ShotGroup
    {
        std::string Title; // "1. First run and updates"
        std::string Setup; // the group's setup text
        std::vector<Shot> Shots;
    };

    // The pictures still to take (a status that isn't "Captured", or one that's a retake), by
    // group, from "## The list" to "## Retakes", with the Retakes table's notes.
    std::vector<ShotGroup> ParseShots(const std::string& aMarkdown);

    // --- The two files, from the chosen folder ---------------------------------------------------

    constexpr const char* kTestsFile     = "in-game-tests.md";
    constexpr const char* kShotsFile     = "screenshots.md";
    constexpr size_t      kMaxListFile   = 1024 * 1024;        // a bigger list isn't read
    constexpr const char* kFolderSetting = "checklist_folder"; // settings.json: the folder, UTF-8
    constexpr size_t      kMaxFolder     = 1000;               // bytes in the folder's path

    // A full path on a drive or a network share ("C:\...", "\\server\share"), without control
    // characters; never a device path ("\\.\", "\\?\").
    bool ValidFolder(const std::string& aFolder);
    // The saved folder; "" when there's none or it isn't valid.
    std::string FolderFromSettings(const nlohmann::json& aSettings);

    enum class EFile { NotRead, Ok, Missing, TooBig, Unreadable, NotAList };

    struct ListFile
    {
        EFile       State = EFile::NotRead; // how the last read went
        bool        Shown = false;          // there's a list to show (perhaps from an earlier read)
        std::string Date;                   // when that list's file last changed: "2026-12-22 14:16 UTC"
    };

    struct Lists
    {
        ListFile               TestsFile;
        ListFile               ShotsFile;
        Tests                  TestList;
        std::vector<ShotGroup> Shots;
    };

    // A file's text as its list; NotAList (aOut untouched) if it has a zero byte (UTF-16, a binary
    // file) or lacks the parts every version has, up to the last one (a file only half written).
    EFile TakeTests(const std::string& aText, Tests& aOut);
    EFile TakeShots(const std::string& aText, std::vector<ShotGroup>& aOut);

    // Reads both files in aFolder. Touches the disk: writer jobs only, never the render thread.
    Lists ReadLists(const std::string& aFolder);
    // aNew in use. A file that couldn't be read keeps the list shown so far, with aNew's State.
    void Use(Lists& aCurrent, Lists&& aNew);

    // --- The marks -----------------------------------------------------------------------------

    enum class EResult { None, Pass, Fail, Skip };

    struct Mark
    {
        EResult     Result = EResult::None;
        std::string Note;
        std::string Build; // the build stamp it was marked with
        std::string Hash;  // the check's hash then
    };

    struct ShotMark
    {
        bool        Taken = false;
        std::string Build;
        std::string Hash;
    };

    struct Results
    {
        std::map<std::string, Mark>     Checks; // by check id
        std::map<std::string, ShotMark> Shots;  // by file name
    };

    // checklist.json. False (and aError, in English) if it isn't valid; ids, names and notes
    // that don't pass the checks are left out.
    bool ParseResults(const std::string& aJson, Results& aOut, std::string& aError);
    std::string ResultsJson(const Results& aResults);

    // The mark was made against another version of the check's text (or picture's row).
    bool Stale(const Mark& aMark, const Check& aCheck);
    bool Stale(const ShotMark& aMark, const Shot& aShot);
    // The mark, or a note without a result, is about another version of the check's text: the window
    // shows it as "Last time", and the report leaves its note out.
    bool Old(const Mark& aMark, const Check& aCheck);
    // A result picked (None: Clear, which empties the note too). An old note goes; one written
    // against this text stays.
    void SetResult(Mark& aMark, const Check& aCheck, EResult aResult, const std::string& aBuild);
    // A note typed (cleaned here). On an old mark it starts a new one, without a result.
    void SetNote(Mark& aMark, const Check& aCheck, const std::string& aNote, const std::string& aBuild);
    // The commit in a build stamp: "05e35d1" of "05e35d1, 2026-12-18 01:41 UTC".
    std::string Commit(const std::string& aBuild);
    // Marked, and not stale.
    bool Done(const Results& aResults, const Check& aCheck);
    // Marked Pass, and not stale: the window hides it (it moves to Done in the docs with the next update).
    bool Passed(const Results& aResults, const Check& aCheck);

    // The report template filled in: on the "Build:" line, "(stamp from the log)" gets aBuild,
    // "(Nexus version)" aNexus, "(languages)" aLanguages and "(system)" aSystem (each only when given: a report
    // written by hand keeps the placeholder); each check id gets "ok", "FAIL", "skip" or
    // "changed (was FAIL)" after it, with the mark's build when it isn't aBuild's commit ("ok (with
    // 05e35d1)", "changed (was FAIL with 05e35d1)"), and each line ends with its notes (never an old
    // one: Old). aListDate, when given, adds a line
    // after "Build:" saying which list the marks were made against (it isn't the DLL's).
    std::string Report(const Tests& aTests, const Results& aResults, const std::string& aBuild,
                       const std::string& aNexus = std::string(), const std::string& aLanguages = std::string(),
                       const std::string& aSystem = std::string(), const std::string& aListDate = std::string());
    // The pictures ticked as taken, by file name, for a message or a PR.
    std::string ShotsReport(const std::vector<ShotGroup>& aGroups, const Results& aResults, const std::string& aBuild,
                            const std::string& aListDate = std::string());
    // checklist_report.txt: a line saying when it was written (aWritten, e.g. "2026-12-02 19:30
    // UTC"), then Report, a blank line and ShotsReport. A copy of the marks that can be read or
    // pasted without the game (after a crash, say); checklist.json stays the one that's read back.
    // A list that isn't shown gets a line saying so instead of its report.
    std::string ReportFile(const Lists& aLists, const Results& aResults,
                           const std::string& aBuild, const std::string& aWritten,
                           const std::string& aNexus = std::string(), const std::string& aLanguages = std::string(),
                           const std::string& aSystem = std::string());

    // Markdown made readable as plain text: ** and ` removed, *(...)* unwrapped.
    std::string Plain(const std::string& aMarkdown);
    // Source lines of one paragraph (or one list item with its continuation lines) joined with a
    // single space, so the window wraps them at its own edge. Blank lines, list items, table rows,
    // headings, "Needs:" lines and code blocks keep their breaks.
    std::string Reflow(const std::string& aText);
    // A short hash (16 hex digits) of a text.
    std::string HashOf(const std::string& aText);

    // The commands to run in a text, for the windows' Copy buttons: each `...` span that is a
    // PowerShell script call ("powershell ...", or one naming a .ps1 file first) or a PowerShell
    // line on a file in the addon folder (it has "-LiteralPath <addon>"), in order, once each, at
    // most 8. One longer than kMaxCommand is left out: ImGui cuts a line at 3 KB, and a command
    // must be readable in full before it's copied.
    constexpr size_t kMaxCommand = 1000;
    std::vector<std::string> Commands(const std::string& aMarkdown);

    // A check's or an intro's markdown cut after each list item or paragraph that has commands, so
    // each command is shown under the step that needs it (a command two steps need, under both).
    // What has none stays with what follows it. A code block is never cut. After kMaxCommands
    // commands the rest is one step without any: the file is an untrusted input, and each is a
    // button drawn every frame.
    constexpr size_t kMaxCommands = 32;
    std::vector<Step> SplitSteps(const std::string& aMarkdown);

    // A script call (run it in the repository folder: the scripts are tools\...); otherwise a
    // PowerShell line, which runs in any PowerShell window once <addon> is filled in.
    bool ScriptCall(const std::string& aCommand);

    // A command ready to paste: a bare script call gets "powershell -NoProfile -ExecutionPolicy
    // Bypass -File " in front, and "<addon>" becomes the addon folder (the word in single quotes if
    // it then has anything but letters, digits and _-.:\/, so PowerShell reads it as plain text:
    // SEC-039). A PowerShell line gets nothing in front.
    std::string FillCommand(const std::string& aCommand, const std::string& aAddonDir);

    // A note cut to kMaxNote bytes (at a whole UTF-8 character) with control characters removed.
    std::string CleanNote(const std::string& aNote);
}

#endif
