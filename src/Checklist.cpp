// SPDX-License-Identifier: LGPL-3.0-only
#include "Checklist.h"

// Only in builds made on the owner's PC, and the unit tests (Checklist.h).
#if defined(CHATMSG_PERF_RECORDER) || defined(CHATMSG_UNIT_TESTS)

#include <algorithm>
#include <cctype>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <filesystem>
#include <fstream>
#include <set>
#include <system_error>

#include <nlohmann/json.hpp>

#include "Localization.h"
#include "PathText.h"

namespace Checklist
{
    const char kMarker[] = "CHATMSG-TEST-CHECKLIST: built locally";

    namespace
    {
        std::vector<std::string> Lines(const std::string& aText)
        {
            std::vector<std::string> out;
            size_t start = 0;
            while (start <= aText.size())
            {
                size_t end = aText.find('\n', start);
                if (end == std::string::npos) end = aText.size();
                std::string line = aText.substr(start, end - start);
                if (!line.empty() && line.back() == '\r') line.pop_back();
                out.push_back(line);
                if (end == aText.size()) break;
                start = end + 1;
            }
            return out;
        }

        bool StartsWith(const std::string& aText, const char* aPrefix)
        {
            return aText.rfind(aPrefix, 0) == 0;
        }

        std::string Trim(const std::string& aText)
        {
            size_t a = 0, b = aText.size();
            while (a < b && std::isspace(static_cast<unsigned char>(aText[a]))) a++;
            while (b > a && std::isspace(static_cast<unsigned char>(aText[b - 1]))) b--;
            return aText.substr(a, b - a);
        }

        // Lines joined back, without blank lines at the start or end.
        std::string Join(const std::vector<std::string>& aLines)
        {
            size_t a = 0, b = aLines.size();
            while (a < b && Trim(aLines[a]).empty()) a++;
            while (b > a && Trim(aLines[b - 1]).empty()) b--;
            std::string out;
            for (size_t i = a; i < b; i++)
            {
                if (i > a) out += '\n';
                out += aLines[i];
            }
            return out;
        }

        bool IsUpper(char c) { return c >= 'A' && c <= 'Z'; }
        bool IsDigit(char c) { return c >= '0' && c <= '9'; }
        bool IsLower(char c) { return c >= 'a' && c <= 'z'; }

        // A check id at aText[aPos]: 1-2 capitals, digits, an optional small letter ("A1", "J3b",
        // "AA12"). Returns its length, or 0.
        size_t IdAt(const std::string& aText, size_t aPos)
        {
            size_t i = aPos;
            while (i < aText.size() && i - aPos < 2 && IsUpper(aText[i])) i++;
            if (i == aPos) return 0;
            const size_t digits = i;
            while (i < aText.size() && IsDigit(aText[i])) i++;
            if (i == digits) return 0;
            if (i < aText.size() && IsLower(aText[i])) i++;
            return i - aPos;
        }

        bool ValidId(const std::string& aId)
        {
            return !aId.empty() && aId.size() <= 8 && IdAt(aId, 0) == aId.size();
        }

        // "**A1. Loading.** Start the game..." -> id, title and the rest of the line. A check may
        // have no title: "**E1.** Add a Squad line...".
        bool ParseCheckLine(const std::string& aLine, std::string& aId, std::string& aTitle, std::string& aRest)
        {
            if (!StartsWith(aLine, "**")) return false;
            const size_t idLen = IdAt(aLine, 2);
            if (idLen == 0 || aLine.size() < 2 + idLen + 3 || aLine[2 + idLen] != '.') return false;
            if (aLine.compare(3 + idLen, 2, "**") == 0)
            {
                aId = aLine.substr(2, idLen);
                aTitle.clear();
                aRest = Trim(aLine.substr(5 + idLen));
                return true;
            }
            if (aLine[3 + idLen] != ' ') return false;
            const size_t close = aLine.find("**", 4 + idLen);
            if (close == std::string::npos) return false;
            aId    = aLine.substr(2, idLen);
            aTitle = Trim(aLine.substr(4 + idLen, close - 4 - idLen));
            if (!aTitle.empty() && aTitle.back() == '.') aTitle.pop_back();
            aRest = Trim(aLine.substr(close + 2));
            return true;
        }

        // "### Y. The Settings window" -> "Y", "The Settings window".
        bool ParseSessionLine(const std::string& aLine, std::string& aLetter, std::string& aTitle)
        {
            if (!StartsWith(aLine, "### ")) return false;
            size_t i = 4;
            while (i < aLine.size() && i - 4 < 2 && IsUpper(aLine[i])) i++;
            if (i == 4 || i + 1 >= aLine.size() || aLine[i] != '.' || aLine[i + 1] != ' ') return false;
            aLetter = aLine.substr(4, i - 4);
            aTitle  = Trim(aLine.substr(i + 2));
            return true;
        }

        // A markdown table row's cells, trimmed ("| a | b |" -> {"a", "b"}).
        std::vector<std::string> Cells(const std::string& aLine)
        {
            std::vector<std::string> out;
            std::string t = Trim(aLine);
            if (t.size() < 2 || t.front() != '|' || t.back() != '|') return out;
            t = t.substr(1, t.size() - 2);
            size_t start = 0;
            while (true)
            {
                const size_t bar = t.find('|', start);
                out.push_back(Trim(t.substr(start, bar == std::string::npos ? std::string::npos : bar - start)));
                if (bar == std::string::npos) break;
                start = bar + 1;
            }
            return out;
        }

        // "- item", "* item" or "12. item" (aLine trimmed).
        bool IsListItem(const std::string& aLine)
        {
            size_t digits = 0;
            while (digits < aLine.size() && IsDigit(aLine[digits])) digits++;
            return StartsWith(aLine, "- ") || StartsWith(aLine, "* ") ||
                   (digits > 0 && digits <= 3 && aLine.compare(digits, 2, ". ") == 0);
        }

        std::string Unquote(const std::string& aCell) // "`welcome.png`" -> "welcome.png"
        {
            if (aCell.size() >= 2 && aCell.front() == '`' && aCell.back() == '`') return aCell.substr(1, aCell.size() - 2);
            return aCell;
        }

        const char* ResultName(EResult aResult)
        {
            switch (aResult)
            {
            case EResult::Pass: return "pass";
            case EResult::Fail: return "fail";
            case EResult::Skip: return "skip";
            default:            return "";
            }
        }

        bool ValidFileName(const std::string& aName)
        {
            if (aName.empty() || aName.size() > 80) return false;
            for (const char c : aName)
                if (!(std::isalnum(static_cast<unsigned char>(c)) || c == '-' || c == '_' || c == '.')) return false;
            return true;
        }

        bool ValidHash(const std::string& aHash)
        {
            if (aHash.size() != 16) return false;
            for (const char c : aHash)
                if (!std::isxdigit(static_cast<unsigned char>(c))) return false;
            return true;
        }

        // A field of an object, only when it has the expected type (value() throws on another).
        std::string StringField(const nlohmann::json& aObject, const char* aKey)
        {
            const auto f = aObject.find(aKey);
            return f != aObject.end() && f->is_string() ? f->get<std::string>() : std::string();
        }

        bool BoolField(const nlohmann::json& aObject, const char* aKey)
        {
            const auto f = aObject.find(aKey);
            return f != aObject.end() && f->is_boolean() && f->get<bool>();
        }

        std::string CleanBuild(const std::string& aBuild)
        {
            std::string out;
            for (const char c : aBuild)
            {
                if (out.size() >= 64) break;
                if (static_cast<unsigned char>(c) >= 0x20 && c != 0x7f) out += c;
            }
            return out;
        }
    }

    std::string HashOf(const std::string& aText)
    {
        uint64_t h = 1469598103934665603ULL; // FNV-1a
        for (const char c : aText)
        {
            h ^= static_cast<unsigned char>(c);
            h *= 1099511628211ULL;
        }
        char buf[17];
        std::snprintf(buf, sizeof(buf), "%016llx", static_cast<unsigned long long>(h));
        return buf;
    }

    std::vector<std::string> Commands(const std::string& aMarkdown)
    {
        std::vector<std::string> out;
        size_t at = 0;
        while (out.size() < 8)
        {
            const size_t open = aMarkdown.find('`', at);
            if (open == std::string::npos) break;
            const size_t close = aMarkdown.find('`', open + 1);
            if (close == std::string::npos) break;
            at = close + 1;
            std::string span = aMarkdown.substr(open + 1, close - open - 1);
            // A span broken over two lines of the file.
            for (char& c : span)
                if (c == '\r' || c == '\n') c = ' ';
            std::string squeezed;
            for (const char c : span)
                if (!(c == ' ' && !squeezed.empty() && squeezed.back() == ' ')) squeezed += c;
            const size_t a = squeezed.find_first_not_of(' ');
            const size_t b = squeezed.find_last_not_of(' ');
            if (a == std::string::npos) continue;
            squeezed = squeezed.substr(a, b - a + 1);
            if (squeezed.size() > kMaxCommand) continue; // the window couldn't show all of what Copy copies
            const bool isPs = squeezed.compare(0, 11, "powershell ") == 0;
            const size_t ps1 = squeezed.find(".ps1");
            const bool isScript = ps1 != std::string::npos && (ps1 + 4 == squeezed.size() || squeezed[ps1 + 4] == ' ') &&
                                  squeezed.find(' ') >= ps1; // the script comes first: "tools\x.ps1 -Key F1"
            // A PowerShell line that works on a file in the addon folder (J9's crafted files).
            const bool isLine = squeezed.find("-LiteralPath <addon>") != std::string::npos;
            if (!isPs && !isScript && !isLine) continue;
            if (std::find(out.begin(), out.end(), squeezed) == out.end()) out.push_back(squeezed);
        }
        return out;
    }

    bool ScriptCall(const std::string& aCommand)
    {
        if (aCommand.compare(0, 11, "powershell ") == 0) return true;
        const std::string first = aCommand.substr(0, aCommand.find(' '));
        return first.size() >= 4 && first.compare(first.size() - 4, 4, ".ps1") == 0;
    }

    std::string FillCommand(const std::string& aCommand, const std::string& aAddonDir)
    {
        const bool bare = aCommand.compare(0, 11, "powershell ") != 0 && ScriptCall(aCommand);
        std::string cmd = bare ? "powershell -NoProfile -ExecutionPolicy Bypass -File " + aCommand : aCommand;
        std::string out;
        size_t i = 0;
        while (i < cmd.size())
        {
            const size_t end = std::min(cmd.find(' ', i), cmd.size());
            std::string word = cmd.substr(i, end - i);
            const size_t tag = word.find("<addon>");
            if (tag != std::string::npos)
            {
                word.replace(tag, 7, aAddonDir);
                // Single quotes, so PowerShell takes the folder as it is: no $ expansion, no ; or &
                // ending the command (SEC-039). A ' inside is doubled.
                const bool plain = std::all_of(word.begin(), word.end(), [](char c) {
                    return std::isalnum(static_cast<unsigned char>(c)) || (c != '\0' && std::strchr("_-.:\\/", c) != nullptr);
                });
                if (!plain)
                {
                    std::string q = "'";
                    for (const char c : word) q += c == '\'' ? std::string("''") : std::string(1, c);
                    word = q + "'";
                }
            }
            if (!out.empty()) out += ' ';
            out += word;
            i = end + 1;
        }
        return out;
    }

    std::string Plain(const std::string& aMarkdown)
    {
        std::string out;
        out.reserve(aMarkdown.size());
        for (size_t i = 0; i < aMarkdown.size(); i++)
        {
            const char c = aMarkdown[i];
            if (c == '`') continue;
            if (c == '*' && i + 1 < aMarkdown.size() && aMarkdown[i + 1] == '*') { i++; continue; }
            if (c == '*' && i + 1 < aMarkdown.size() && aMarkdown[i + 1] == '(') continue; // *(new ...)*
            if (c == '*' && i > 0 && aMarkdown[i - 1] == ')') continue;
            out += c;
        }
        return out;
    }

    std::string Reflow(const std::string& aText)
    {
        std::string out;
        bool inFence  = false;
        bool joinable = false; // the last line is text or a list item: a text line continues it
        bool first    = true;
        for (const std::string& raw : Lines(aText))
        {
            const std::string t = Trim(raw);
            const bool fence = StartsWith(t, "```");
            if (fence) inFence = !inFence;
            const bool item = IsListItem(t);
            const bool text = !fence && !inFence && !t.empty() && !item && !StartsWith(t, "|") && !StartsWith(t, "#") &&
                              !StartsWith(t, "Needs:");
            if (text && joinable)
            {
                out += ' ';
                out += t;
                continue;
            }
            if (!first) out += '\n';
            first = false;
            out += text ? t : raw;
            joinable = text || item;
        }
        return out;
    }

    std::vector<Step> SplitSteps(const std::string& aMarkdown)
    {
        std::vector<Step> out;
        std::vector<std::string> step;  // the lines since the last cut
        std::vector<std::string> block; // the list item or paragraph being read
        size_t left  = kMaxCommands;
        bool inFence = false;

        auto endStep = [&](std::vector<std::string> aCommands) {
            Step s;
            s.Text     = Reflow(Plain(Join(step)));
            s.Commands = std::move(aCommands);
            if (!s.Text.empty()) out.push_back(std::move(s));
            step.clear();
        };
        auto endBlock = [&] {
            std::vector<std::string> commands;
            if (left > 0 && !block.empty()) commands = Commands(Join(block));
            if (commands.size() > left) commands.resize(left);
            left -= commands.size();
            step.insert(step.end(), block.begin(), block.end());
            block.clear();
            if (!commands.empty()) endStep(std::move(commands));
        };

        for (const std::string& line : Lines(aMarkdown))
        {
            const std::string t = Trim(line);
            if (!inFence && (t.empty() || IsListItem(t))) endBlock();
            if (StartsWith(t, "```")) inFence = !inFence;
            block.push_back(line);
        }
        endBlock();
        endStep({});
        return out;
    }

    std::string CleanNote(const std::string& aNote)
    {
        std::string out;
        for (const char c : aNote)
            if (static_cast<unsigned char>(c) >= 0x20 && c != 0x7f) out += c;
        if (out.size() > kMaxNote)
        {
            size_t cut = kMaxNote;
            while (cut > 0 && (static_cast<unsigned char>(out[cut]) & 0xC0) == 0x80) cut--; // not inside a character
            out.resize(cut);
        }
        return out;
    }

    Tests ParseTests(const std::string& aMarkdown)
    {
        Tests t;
        const std::vector<std::string> lines = Lines(aMarkdown);
        std::map<std::string, std::string> needs; // from the Progress table, by session letter
        enum class EPart { Before, Progress, Sessions, Template, After } part = EPart::Before;
        int priority = 0;
        Session* session = nullptr;
        Check* check = nullptr;
        std::vector<std::string> body;
        bool inCode = false;

        auto finishBody = [&] {
            if (check)
            {
                const std::string raw = Join(body);
                check->Steps = SplitSteps(raw);
                // "[P1] Opening a box": the priority label isn't hashed, so marks survive it.
                const std::string& name = check->Title;
                const bool labelled = name.size() > 5 && StartsWith(name, "[P") && IsDigit(name[2]) && name.compare(3, 2, "] ") == 0;
                check->Hash = HashOf(check->Id + "\n" + name.substr(labelled ? 5 : 0) + "\n" + raw);
                // "**A1. Loading.** *(re-test, 2026-12-03: why)* ...": moved back from Done.
                const size_t first = raw.find_first_not_of(" \t");
                check->Retest = first != std::string::npos && raw.compare(first, 9, "*(re-test") == 0;
            }
            else if (session) session->IntroSteps = SplitSteps(Join(body));
            body.clear();
        };

        for (const std::string& line : lines)
        {
            if (part == EPart::Template)
            {
                if (StartsWith(line, "```"))
                {
                    if (inCode) { part = EPart::After; continue; }
                    inCode = true;
                    continue;
                }
                if (inCode) t.Template.push_back(line);
                continue;
            }
            if (part == EPart::After) break;
            if (StartsWith(line, "## "))
            {
                if (part == EPart::Sessions) finishBody();
                session = nullptr;
                check   = nullptr;
                if (StartsWith(line, "## Progress")) part = EPart::Progress;
                else if (StartsWith(line, "## Priority "))
                {
                    part = EPart::Sessions;
                    priority = static_cast<int>(std::strtol(line.c_str() + 12, nullptr, 10));
                }
                else if (StartsWith(line, "## Report template")) part = EPart::Template;
                else if (part == EPart::Progress || part == EPart::Sessions) part = EPart::Before;
                continue;
            }
            if (part == EPart::Progress)
            {
                // | 15 | Y. The Settings window | 3 | needs | state |
                const std::vector<std::string> c = Cells(line);
                if (c.size() >= 5)
                {
                    const size_t dot = c[1].find(". ");
                    if (dot != std::string::npos && dot <= 2) needs[c[1].substr(0, dot)] = Plain(c[3]);
                }
                continue;
            }
            if (part != EPart::Sessions) continue;
            std::string letter, title, id, rest;
            if (ParseSessionLine(line, letter, title))
            {
                finishBody();
                t.Sessions.push_back({});
                session = &t.Sessions.back();
                session->Letter   = letter;
                session->Title    = title;
                session->Priority = priority;
                check = nullptr;
                continue;
            }
            if (StartsWith(line, "### ")) // another kind of heading: ends the check
            {
                finishBody();
                session = nullptr;
                check   = nullptr;
                continue;
            }
            if (session && ParseCheckLine(line, id, title, rest))
            {
                finishBody();
                session->Checks.push_back({});
                check = &session->Checks.back();
                check->Id    = id;
                check->Title = title;
                if (!rest.empty()) body.push_back(rest);
                continue;
            }
            if (session) body.push_back(line);
        }
        if (part == EPart::Sessions) finishBody();
        for (Session& s : t.Sessions)
        {
            const auto n = needs.find(s.Letter);
            if (n != needs.end()) s.Needs = n->second;
        }
        return t;
    }

    std::vector<ShotGroup> ParseShots(const std::string& aMarkdown)
    {
        std::vector<ShotGroup> groups;
        std::map<std::string, std::string> retakes;
        const std::vector<std::string> lines = Lines(aMarkdown);
        enum class EPart { Before, List, Retakes, After } part = EPart::Before;
        ShotGroup* group = nullptr;
        std::vector<std::string> setup;

        for (const std::string& line : lines)
        {
            if (StartsWith(line, "## "))
            {
                if (group) group->Setup = Reflow(Plain(Join(setup)));
                group = nullptr;
                setup.clear();
                if (StartsWith(line, "## The list")) part = EPart::List;
                else if (StartsWith(line, "## Retakes")) part = EPart::Retakes;
                else if (part != EPart::Before) part = EPart::After;
                continue;
            }
            if (part == EPart::List)
            {
                if (StartsWith(line, "### "))
                {
                    if (group) group->Setup = Reflow(Plain(Join(setup)));
                    setup.clear();
                    groups.push_back({});
                    group = &groups.back();
                    group->Title = Trim(line.substr(4));
                    continue;
                }
                if (!group) continue;
                const std::vector<std::string> c = Cells(line);
                if (c.size() >= 5)
                {
                    if (!IsDigit(c[0].empty() ? 'x' : c[0][0])) continue; // the header and its --- line
                    Shot s;
                    s.Number = static_cast<int>(std::strtol(c[0].c_str(), nullptr, 10));
                    s.File   = Unquote(c[1]);
                    s.What   = Plain(c[2]);
                    s.UsedIn = Plain(c[3]);
                    s.Status = Plain(c[4]);
                    s.Hash   = HashOf(line);
                    group->Shots.push_back(s);
                }
                else if (group->Shots.empty() && !StartsWith(Trim(line), "|")) setup.push_back(line);
            }
            else if (part == EPart::Retakes)
            {
                const std::vector<std::string> c = Cells(line);
                if (c.size() >= 2 && !c[0].empty() && c[0][0] == '`') retakes[Unquote(c[0])] = Plain(c[1]);
            }
        }
        if (group) group->Setup = Reflow(Plain(Join(setup)));

        // Keep what's still to take, with its retake note.
        std::vector<ShotGroup> out;
        for (ShotGroup& g : groups)
        {
            ShotGroup kept;
            kept.Title = g.Title;
            kept.Setup = g.Setup;
            for (Shot& s : g.Shots)
            {
                const bool captured = StartsWith(s.Status, "Captured");
                const bool retake   = s.Status.find("retake") != std::string::npos;
                if (captured && !retake) continue;
                const auto r = retakes.find(s.File);
                if (r != retakes.end())
                {
                    s.Retake = r->second;
                    s.Hash   = HashOf(s.Hash + "\n" + r->second);
                }
                kept.Shots.push_back(s);
            }
            if (!kept.Shots.empty()) out.push_back(kept);
        }
        return out;
    }

    bool ValidFolder(const std::string& aFolder)
    {
        if (aFolder.size() < 3 || aFolder.size() > kMaxFolder) return false;
        for (const char c : aFolder)
            if (static_cast<unsigned char>(c) < 0x20 || c == 0x7f) return false;
        const auto slash = [](char c) { return c == '\\' || c == '/'; };
        if (std::isalpha(static_cast<unsigned char>(aFolder[0])) && aFolder[1] == ':' && slash(aFolder[2])) return true;
        return slash(aFolder[0]) && slash(aFolder[1]) && !slash(aFolder[2]) && aFolder[2] != '.' && aFolder[2] != '?';
    }

    std::string FolderFromSettings(const nlohmann::json& aSettings)
    {
        if (!aSettings.is_object()) return std::string();
        const std::string folder = StringField(aSettings, kFolderSetting);
        return ValidFolder(folder) ? folder : std::string();
    }

    namespace
    {
        // The list's text without other control characters: a check's command goes on the clipboard
        // and from there into PowerShell. False for a zero byte: not a text file (or UTF-16).
        bool CleanList(const std::string& aText, std::string& aOut)
        {
            aOut = aText;
            for (char& c : aOut)
            {
                if (c == '\0') return false;
                if ((static_cast<unsigned char>(c) < 0x20 && c != '\n' && c != '\r' && c != '\t') || c == 0x7f) c = ' ';
            }
            return true;
        }

        bool HasHeading(const std::string& aText, const char* aHeading)
        {
            return StartsWith(aText, aHeading) || aText.find(std::string("\n") + aHeading) != std::string::npos;
        }

        std::string DateOf(const std::filesystem::path& aFile)
        {
            std::error_code ec;
            const auto changed = std::filesystem::last_write_time(aFile, ec);
            if (ec) return "?";
            // MSVC's file clock counts like Windows: 100 ns steps since 1601.
            static_assert(std::filesystem::file_time_type::period::den / std::filesystem::file_time_type::period::num == 10000000,
                          "file times aren't in 100 ns steps");
            const std::time_t t = static_cast<std::time_t>(changed.time_since_epoch().count() / 10000000 - 11644473600LL);
            std::tm utc{};
            char buf[32];
            if (gmtime_s(&utc, &t) != 0 || std::strftime(buf, sizeof(buf), "%Y-%m-%d %H:%M UTC", &utc) == 0) return "?";
            return buf;
        }

        // At most kMaxListFile bytes are kept, whatever the file does while it's read.
        EFile ReadText(const std::filesystem::path& aFile, std::string& aText)
        {
            std::error_code ec;
            const std::filesystem::file_status st = std::filesystem::status(aFile, ec);
            if (st.type() == std::filesystem::file_type::not_found) return EFile::Missing;
            if (st.type() != std::filesystem::file_type::regular) return EFile::Unreadable;
            std::ifstream in(aFile, std::ios::binary);
            if (!in) return EFile::Unreadable;
            aText.resize(kMaxListFile + 1);
            in.read(aText.data(), static_cast<std::streamsize>(aText.size()));
            if (in.bad()) return EFile::Unreadable;
            aText.resize(static_cast<size_t>(in.gcount()));
            return aText.size() > kMaxListFile ? EFile::TooBig : EFile::Ok;
        }

        template <class List>
        void ReadList(const std::filesystem::path& aFile, EFile (*aTake)(const std::string&, List&), ListFile& aInfo, List& aOut)
        {
            std::string text;
            aInfo.State = ReadText(aFile, text);
            if (aInfo.State == EFile::Ok) aInfo.State = aTake(text, aOut);
            if (aInfo.State != EFile::Ok) return;
            aInfo.Shown = true;
            aInfo.Date  = DateOf(aFile);
        }
    }

    EFile TakeTests(const std::string& aText, Tests& aOut)
    {
        std::string text;
        if (!CleanList(aText, text)) return EFile::NotAList;
        Tests t = ParseTests(text);
        if (t.Sessions.empty() || t.Template.empty() || !HasHeading(text, "## Done")) return EFile::NotAList;
        aOut = std::move(t);
        return EFile::Ok;
    }

    EFile TakeShots(const std::string& aText, std::vector<ShotGroup>& aOut)
    {
        std::string text;
        if (!CleanList(aText, text)) return EFile::NotAList;
        // No picture left to take is fine: then there are no groups.
        if (!HasHeading(text, "## The list") || !HasHeading(text, "## Done")) return EFile::NotAList;
        aOut = ParseShots(text);
        return EFile::Ok;
    }

    Lists ReadLists(const std::string& aFolder)
    {
        Lists l;
        l.TestsFile.State = l.ShotsFile.State = EFile::Unreadable;
        if (!ValidFolder(aFolder)) return l;
        const std::filesystem::path folder = PathText::FromUtf8(aFolder);
        ReadList(folder / kTestsFile, TakeTests, l.TestsFile, l.TestList);
        ReadList(folder / kShotsFile, TakeShots, l.ShotsFile, l.Shots);
        return l;
    }

    void Use(Lists& aCurrent, Lists&& aNew)
    {
        if (aNew.TestsFile.Shown)
        {
            aCurrent.TestList  = std::move(aNew.TestList);
            aCurrent.TestsFile = aNew.TestsFile;
        }
        else aCurrent.TestsFile.State = aNew.TestsFile.State;
        if (aNew.ShotsFile.Shown)
        {
            aCurrent.Shots     = std::move(aNew.Shots);
            aCurrent.ShotsFile = aNew.ShotsFile;
        }
        else aCurrent.ShotsFile.State = aNew.ShotsFile.State;
    }

    bool ParseResults(const std::string& aJson, Results& aOut, std::string& aError)
    {
        aOut = {};
        if (aJson.size() > kMaxFile)
        {
            aError = TR("the file is bigger than 1 MB");
            return false;
        }
        const nlohmann::json j = nlohmann::json::parse(aJson, nullptr, false);
        if (j.is_discarded() || !j.is_object())
        {
            aError = TR("it isn't valid JSON");
            return false;
        }
        const auto checks = j.find("checks");
        if (checks != j.end() && checks->is_object())
            for (auto it = checks->begin(); it != checks->end(); ++it)
            {
                if (!ValidId(it.key()) || !it->is_object()) continue;
                Mark m;
                const std::string r = StringField(*it, "result");
                if (r == "pass") m.Result = EResult::Pass;
                else if (r == "fail") m.Result = EResult::Fail;
                else if (r == "skip") m.Result = EResult::Skip;
                m.Note  = CleanNote(StringField(*it, "note"));
                m.Build = CleanBuild(StringField(*it, "build"));
                m.Hash  = StringField(*it, "hash");
                if (!ValidHash(m.Hash)) m.Hash.clear();
                if (m.Result == EResult::None && m.Note.empty()) continue;
                aOut.Checks[it.key()] = m;
            }
        const auto shots = j.find("shots");
        if (shots != j.end() && shots->is_object())
            for (auto it = shots->begin(); it != shots->end(); ++it)
            {
                if (!ValidFileName(it.key()) || !it->is_object()) continue;
                ShotMark m;
                m.Taken = BoolField(*it, "taken");
                m.Build = CleanBuild(StringField(*it, "build"));
                m.Hash  = StringField(*it, "hash");
                if (!ValidHash(m.Hash)) m.Hash.clear();
                if (m.Taken) aOut.Shots[it.key()] = m;
            }
        return true;
    }

    std::string ResultsJson(const Results& aResults)
    {
        nlohmann::json j = nlohmann::json::object();
        j["format"] = kFormat;
        nlohmann::json checks = nlohmann::json::object();
        for (const auto& [id, m] : aResults.Checks)
        {
            if (m.Result == EResult::None && m.Note.empty()) continue;
            checks[id] = {{"result", ResultName(m.Result)}, {"note", m.Note}, {"build", m.Build}, {"hash", m.Hash}};
        }
        j["checks"] = checks;
        nlohmann::json shots = nlohmann::json::object();
        for (const auto& [file, m] : aResults.Shots)
            if (m.Taken) shots[file] = {{"taken", true}, {"build", m.Build}, {"hash", m.Hash}};
        j["shots"] = shots;
        // Invalid UTF-8 in a note is replaced, never thrown on.
        return j.dump(2, ' ', false, nlohmann::json::error_handler_t::replace) + "\n";
    }

    bool Stale(const Mark& aMark, const Check& aCheck)
    {
        return aMark.Result != EResult::None && aMark.Hash != aCheck.Hash;
    }

    bool Stale(const ShotMark& aMark, const Shot& aShot)
    {
        return aMark.Taken && aMark.Hash != aShot.Hash;
    }

    bool Old(const Mark& aMark, const Check& aCheck)
    {
        // A note alone whose text isn't known (no hash saved) is kept as a current one.
        return Stale(aMark, aCheck) || (!aMark.Note.empty() && !aMark.Hash.empty() && aMark.Hash != aCheck.Hash);
    }

    void SetResult(Mark& aMark, const Check& aCheck, EResult aResult, const std::string& aBuild)
    {
        if (aResult == EResult::None || Old(aMark, aCheck)) aMark.Note.clear();
        aMark.Result = aResult;
        aMark.Build  = aBuild;
        aMark.Hash   = aCheck.Hash;
    }

    void SetNote(Mark& aMark, const Check& aCheck, const std::string& aNote, const std::string& aBuild)
    {
        if (Old(aMark, aCheck)) aMark = Mark();
        aMark.Note = CleanNote(aNote);
        aMark.Hash = aCheck.Hash;
        // Without a result the build is the note's own: the report names it (Report).
        if (aMark.Build.empty() || aMark.Result == EResult::None) aMark.Build = aBuild;
    }

    std::string Commit(const std::string& aBuild) { return aBuild.substr(0, aBuild.find(',')); }

    bool Done(const Results& aResults, const Check& aCheck)
    {
        const auto m = aResults.Checks.find(aCheck.Id);
        return m != aResults.Checks.end() && m->second.Result != EResult::None && !Stale(m->second, aCheck);
    }

    bool Passed(const Results& aResults, const Check& aCheck)
    {
        const auto m = aResults.Checks.find(aCheck.Id);
        return m != aResults.Checks.end() && m->second.Result == EResult::Pass && !Stale(m->second, aCheck);
    }

    namespace
    {
        // What the report says after a check's id. A mark from another build than the report's names
        // it, and a changed check keeps its old result: AC4's fail from 05e35d1 came back in the
        // 8f37fc8 report as if it had failed again (2026-12-19).
        std::string MarkText(const Mark& aMark, bool aStale, const std::string& aBuild)
        {
            std::string result;
            if (aMark.Result == EResult::Pass) result = "ok";
            else if (aMark.Result == EResult::Fail) result = "FAIL";
            else if (aMark.Result == EResult::Skip) result = "skip";
            const std::string commit = Commit(aMark.Build);
            const std::string with   = commit.empty() || commit == Commit(aBuild) ? std::string() : "with " + commit;
            if (aStale) return " changed (was " + result + (with.empty() ? "" : " " + with) + ")";
            return (result.empty() ? "" : " " + result) + (with.empty() ? "" : " (" + with + ")");
        }
    }

    std::string Report(const Tests& aTests, const Results& aResults, const std::string& aBuild,
                       const std::string& aNexus, const std::string& aLanguages, const std::string& aSystem,
                       const std::string& aListDate)
    {
        std::map<std::string, const Check*> byId;
        for (const Session& s : aTests.Sessions)
            for (const Check& c : s.Checks) byId[c.Id] = &c;

        std::string out;
        for (const std::string& line : aTests.Template)
        {
            std::string filled;
            std::vector<std::string> notes;
            for (size_t i = 0; i < line.size();)
            {
                const bool startOk = i == 0 || !std::isalnum(static_cast<unsigned char>(line[i - 1]));
                const size_t len = startOk ? IdAt(line, i) : 0;
                const bool endOk = len > 0 && (i + len == line.size() || !std::isalnum(static_cast<unsigned char>(line[i + len])));
                if (!endOk)
                {
                    filled += line[i++];
                    continue;
                }
                const std::string id = line.substr(i, len);
                filled += id;
                i += len;
                const auto c = byId.find(id);
                const auto m = aResults.Checks.find(id);
                if (c == byId.end() || m == aResults.Checks.end()) continue;
                const bool old = Old(m->second, *c->second);
                if (old && m->second.Result == EResult::None) continue; // only an old note
                filled += MarkText(m->second, old, aBuild);
                if (!old && !m->second.Note.empty()) notes.push_back(id + ": " + m->second.Note);
            }
            const bool buildLine = StartsWith(filled, "Build:");
            if (buildLine)
            {
                const auto fill = [&filled](const std::string& aPlaceholder, const std::string& aValue) {
                    const size_t p = filled.find(aPlaceholder);
                    if (p != std::string::npos && !aValue.empty()) filled.replace(p, aPlaceholder.size(), aValue);
                };
                fill("(stamp from the log)", aBuild);
                fill("(Nexus version)", aNexus);
                fill("(languages)", aLanguages);
                fill("(system)", aSystem);
            }
            for (const std::string& n : notes) filled += "  [" + n + "]";
            out += filled + "\r\n";
            if (buildLine && !aListDate.empty()) out += std::string("List: ") + kTestsFile + ", last changed " + aListDate + "\r\n";
        }
        return out;
    }

    std::string ShotsReport(const std::vector<ShotGroup>& aGroups, const Results& aResults, const std::string& aBuild,
                            const std::string& aListDate)
    {
        std::string out = "Screenshots taken (build " + aBuild +
                          (aListDate.empty() ? std::string() : std::string("; ") + kShotsFile + ", last changed " + aListDate) + "):\r\n";
        size_t n = 0;
        for (const ShotGroup& g : aGroups)
            for (const Shot& s : g.Shots)
            {
                const auto m = aResults.Shots.find(s.File);
                if (m == aResults.Shots.end() || !m->second.Taken) continue;
                out += "- #" + std::to_string(s.Number) + " " + s.File + (Stale(m->second, s) ? " (its row changed since)" : "") + "\r\n";
                n++;
            }
        if (n == 0) out += "(none yet)\r\n";
        return out;
    }

    std::string ReportFile(const Lists& aLists, const Results& aResults,
                           const std::string& aBuild, const std::string& aWritten,
                           const std::string& aNexus, const std::string& aLanguages, const std::string& aSystem)
    {
        // English, like the report it wraps: it's pasted into a message, not shown in game.
        const auto notRead = [](const char* aFile) {
            return std::string(aFile) + " wasn't read, so its marks aren't here (they're in checklist.json).\r\n";
        };
        return "In-game test marks, written " + aWritten + " (a copy: the addon reads checklist.json).\r\n\r\n" +
               (aLists.TestsFile.Shown ? Report(aLists.TestList, aResults, aBuild, aNexus, aLanguages, aSystem, aLists.TestsFile.Date)
                                       : notRead(kTestsFile)) +
               "\r\n" +
               (aLists.ShotsFile.Shown ? ShotsReport(aLists.Shots, aResults, aBuild, aLists.ShotsFile.Date) : notRead(kShotsFile));
    }
}

#endif
