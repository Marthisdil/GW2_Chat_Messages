// SPDX-License-Identifier: LGPL-3.0-only
#include "ReportForm.h"

#include <algorithm>
#include <cstdint>
#include <cstring>

#include "ChatLine.h"
#include "Localization.h"

namespace ReportForm
{
    namespace
    {
        bool Unreserved(char c)
        {
            return (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') ||
                   c == '-' || c == '_' || c == '.' || c == '~';
        }

        // Characters nobody sees in the form, so nobody could check them there.
        bool Invisible(uint32_t cp)
        {
            return cp < 0x20 || (cp >= 0x7F && cp <= 0x9F) || cp == 0x00AD || cp == 0x061C || cp == 0x200B ||
                   cp == 0x200E || cp == 0x200F || (cp >= 0x202A && cp <= 0x202E) || (cp >= 0x2060 && cp <= 0x206F) ||
                   cp == 0xFEFF || (cp >= 0xE0000 && cp <= 0xE0FFF);
        }

        std::string OneLine(const std::string& aText, size_t aMaxUnits)
        {
            std::string t = Clean(aText);
            std::replace(t.begin(), t.end(), '\n', ' ');
            return ChatLine::CutToUtf16(t, aMaxUnits);
        }

        void AddField(std::string& aUrl, const char* aId, const std::string& aCleanValue)
        {
            if (aCleanValue.empty()) return;
            aUrl += '&';
            aUrl += aId;
            aUrl += '=';
            aUrl += Encode(aCleanValue);
        }

        // The parts, cleaned once: each is tried in several addresses.
        struct Part
        {
            EPart       What;
            std::string Text;
            bool        In = false;
        };

        std::vector<Part> PartsOf(const Form& aForm)
        {
            std::vector<Part> out;
            const auto add = [&out](EPart aPart, const std::string& aText)
            {
                std::string clean = Clean(aText);
                if (!clean.empty()) out.push_back({aPart, std::move(clean)});
            };
            if (aForm.Kind == EKind::Idea)
            {
                add(EPart::Idea, aForm.Idea);
                add(EPart::Why, aForm.Why);
                return out;
            }
            add(EPart::What, aForm.What);
            add(EPart::Steps, aForm.Steps);
            if (aForm.Error.Used())    add(EPart::Error, Gathered(aForm.Error.Text));
            if (aForm.Settings.Used()) add(EPart::Settings, aForm.Settings.Text);
            if (aForm.Setup.Used())    add(EPart::Setup, Gathered(aForm.Setup.Text));
            if (aForm.Sends.Used())    add(EPart::Sends, Gathered(aForm.Sends.Text));
            return out;
        }

        const std::string* TextIn(const std::vector<Part>& aParts, EPart aPart)
        {
            for (const Part& p : aParts)
                if (p.What == aPart && p.In) return &p.Text;
            return nullptr;
        }

        // The error field holds three parts, each under its heading.
        const char* Heading(EPart aPart)
        {
            return aPart == EPart::Setup ? "Setup check:\n" : aPart == EPart::Sends ? "Last sends (newest first):\n" : "";
        }

        std::string Address(const Form& aForm, const std::vector<Part>& aParts)
        {
            const bool bug = aForm.Kind == EKind::Bug;
            std::string url = BaseUrl(aForm.Kind);
            const std::string title = OneLine(aForm.Title, kMaxTitle);
            if (!title.empty()) AddField(url, "title", (bug ? "[Bug] " : "[Idea] ") + title); // else the form's own
            const auto part = [&](const char* aId, EPart aPart)
            {
                if (const std::string* text = TextIn(aParts, aPart)) AddField(url, aId, *text);
            };
            if (!bug)
            {
                part("idea", EPart::Idea);
                part("why", EPart::Why);
                AddField(url, "version", OneLine(aForm.Version, kMaxShort));
                return url;
            }
            std::string error, missing;
            for (const EPart p : {EPart::Error, EPart::Setup, EPart::Sends})
            {
                if (const std::string* text = TextIn(aParts, p))
                    error += (error.empty() ? "" : "\n") + std::string(Heading(p)) + *text;
                else if (std::any_of(aParts.begin(), aParts.end(), [p](const Part& a) { return a.What == p; }))
                    missing += (missing.empty() ? "" : ", ") + std::string(PartName(p));
            }
            if (!missing.empty())
                error += (error.empty() ? "" : "\n") +
                         Localization::Fmt(TR("(Too long to fill in: %s. The whole report is on your clipboard: paste it here with Ctrl+V.)"),
                                           missing.c_str());
            AddField(url, "error", Clean(error));
            AddField(url, "version", OneLine(aForm.Version, kMaxShort));
            AddField(url, "build", OneLine(aForm.Build, kMaxShort));
            AddField(url, "nexus", OneLine(aForm.Nexus, kMaxShort));
            AddField(url, "when", OneLine(aForm.When, kMaxShort));
            part("what", EPart::What);
            part("steps", EPart::Steps);
            AddField(url, "often", OneLine(aForm.Often, kMaxShort));
            part("setup", EPart::Settings);
            return url;
        }

        bool Fits(const std::string& aUrl)
        {
            return aUrl.size() <= kMaxUrl && std::strlen(kLoginUrl) + Encode(aUrl).size() <= kMaxLoginUrl;
        }
    }

    const char* BaseUrl(EKind aKind) { return aKind == EKind::Idea ? kIdeaUrl : kBugUrl; }

    const std::vector<const char*>& OftenChoices()
    {
        static const std::vector<const char*> s_Choices = {TX("Every time"), TX("Sometimes"), TX("Only once so far")};
        return s_Choices;
    }

    const char* PartName(EPart aPart)
    {
        switch (aPart)
        {
        case EPart::What:     return TR("What happened");
        case EPart::Steps:    return TR("Steps");
        case EPart::Error:    return TR("The error");
        case EPart::Settings: return TR("Your settings");
        case EPart::Setup:    return TR("Setup check");
        case EPart::Sends:    return TR("Your last sends");
        case EPart::Idea:     return TR("What you'd like");
        default:              return TR("Why it would help");
        }
    }

    bool Renew(Extra& aExtra, std::string& aAuto, const std::string& aNew)
    {
        if (aExtra.Text != aAuto || aNew == aAuto) return false;
        aExtra.Text = aAuto = aNew;
        return true;
    }

    Page Build(const Form& aForm)
    {
        std::vector<Part> parts = PartsOf(aForm);
        // Most important first: each goes in if the address still fits with it. A later, smaller one
        // may fit where an earlier one didn't.
        for (Part& p : parts)
        {
            if (p.Text.size() > kMaxUrl) continue; // can't fit: encoded text is never shorter
            p.In = true;
            if (!Fits(Address(aForm, parts))) p.In = false;
        }
        // The note naming what's missing is in every try above (a part not tried yet counts as
        // missing), so the last address is one that was checked.
        Page page;
        page.Url = Address(aForm, parts);
        for (const Part& p : parts)
            if (!p.In) page.LeftOut.push_back(p.What);
        return page;
    }

    std::string FullText(const Form& aForm)
    {
        std::string t;
        const auto line = [&t](const char* aName, const std::string& aText)
        {
            if (!aText.empty()) t += std::string(aName) + ": " + aText + "\n";
        };
        const auto block = [&t](const char* aName, const std::string& aText)
        {
            if (!aText.empty()) t += "\n" + std::string(aName) + ":\n" + aText + "\n";
        };
        line("Title", OneLine(aForm.Title, kMaxTitle));
        line("Addon version", OneLine(aForm.Version, kMaxShort));
        if (aForm.Kind == EKind::Bug)
        {
            line("Build", OneLine(aForm.Build, kMaxShort));
            line("Nexus version", OneLine(aForm.Nexus, kMaxShort));
            line("When", OneLine(aForm.When, kMaxShort));
            line("How often", OneLine(aForm.Often, kMaxShort));
        }
        for (const Part& p : PartsOf(aForm))
        {
            const char* name = p.What == EPart::What     ? "What happened, and what was expected"
                             : p.What == EPart::Steps    ? "Steps"
                             : p.What == EPart::Error    ? "Error report"
                             : p.What == EPart::Settings ? "Settings"
                             : p.What == EPart::Setup    ? "Setup check"
                             : p.What == EPart::Sends    ? "Last sends (newest first)"
                             : p.What == EPart::Idea     ? "What I'd like"
                                                         : "Why it would help";
            block(name, p.Text);
        }
        std::string crlf;
        for (const char c : t)
        {
            if (c == '\n') crlf += '\r';
            crlf += c;
        }
        return crlf;
    }

    const std::vector<std::string>& FieldIds(EKind aKind)
    {
        static const std::vector<std::string> s_Bug  = {"title", "error", "version", "build", "nexus", "when",
                                                        "what", "steps", "often", "setup"};
        static const std::vector<std::string> s_Idea = {"title", "idea", "why", "version"};
        return aKind == EKind::Idea ? s_Idea : s_Bug;
    }

    bool IsFormAddress(const std::string& aUrl)
    {
        if (aUrl.size() > kMaxUrl) return false;
        for (const EKind kind : {EKind::Bug, EKind::Idea})
        {
            const std::string base = BaseUrl(kind);
            if (aUrl.compare(0, base.size(), base) != 0) continue;
            std::vector<std::string> left = FieldIds(kind);
            size_t i = base.size();
            while (i < aUrl.size())
            {
                if (aUrl[i] != '&') return false;
                const size_t eq = aUrl.find('=', i);
                if (eq == std::string::npos) return false;
                const auto id = std::find(left.begin(), left.end(), aUrl.substr(i + 1, eq - i - 1));
                if (id == left.end()) return false; // unknown, or there already
                left.erase(id);
                for (i = eq + 1; i < aUrl.size() && aUrl[i] != '&'; i++)
                {
                    if (Unreserved(aUrl[i])) continue;
                    const auto hex = [&](size_t k)
                    {
                        if (k >= aUrl.size()) return -1;
                        const char c = aUrl[k];
                        return c >= '0' && c <= '9' ? c - '0' : c >= 'A' && c <= 'F' ? c - 'A' + 10 : -1;
                    };
                    if (aUrl[i] != '%' || hex(i + 1) < 0 || hex(i + 2) < 0) return false;
                    const int byte = hex(i + 1) * 16 + hex(i + 2);
                    if ((byte < 0x20 && byte != '\n') || byte == 0x7F) return false;
                    i += 2;
                }
            }
            return true;
        }
        return false;
    }

    std::string Clean(const std::string& aText)
    {
        std::string text = aText;
        ChatLine::RepairUtf8(text);
        std::string out;
        out.reserve(text.size());
        for (size_t i = 0; i < text.size();)
        {
            const unsigned char c = static_cast<unsigned char>(text[i]);
            const size_t len = c < 0x80 ? 1 : c < 0xE0 ? 2 : c < 0xF0 ? 3 : 4; // valid by now
            uint32_t cp = len == 1 ? c : c & (0xFF >> (len + 1));
            for (size_t k = 1; k < len; k++) cp = (cp << 6) | (static_cast<unsigned char>(text[i + k]) & 0x3F);
            if (cp == '\r')
            {
                if (i + 1 >= text.size() || text[i + 1] != '\n') out += '\n'; // a lone CR; CRLF is one break
            }
            else if (cp == '\n' || cp == 0x85 || cp == 0x2028 || cp == 0x2029) out += '\n';
            else if (cp == '\t') out += ' ';
            else if (!Invisible(cp)) out.append(text, i, len);
            i += len;
        }
        while (!out.empty() && (out.back() == '\n' || out.back() == ' ')) out.pop_back();
        out.erase(0, std::min(out.find_first_not_of('\n'), out.size()));
        return out;
    }

    std::string Gathered(const std::string& aText)
    {
        std::string t = HideUserNames(Clean(aText));
        for (size_t at = 0; (at = t.find("```", at)) != std::string::npos; at += 3) t.replace(at, 3, "'''");
        return t;
    }

    std::string HideUserNames(const std::string& aText)
    {
        const auto isSep = [](char c) { return c == '\\' || c == '/'; };
        const auto lower = [](char c) { return c >= 'A' && c <= 'Z' ? static_cast<char>(c - 'A' + 'a') : c; };
        std::string out;
        size_t i = 0;
        while (i < aText.size())
        {
            size_t name = 0; // where the account name starts
            if (isSep(aText[i]))
                for (const char* dir : {"users", "home"})
                {
                    const size_t len = std::strlen(dir);
                    size_t k = 0;
                    while (k < len && i + 1 + k < aText.size() && lower(aText[i + 1 + k]) == dir[k]) k++;
                    size_t at = i + 1 + len;
                    if (k != len || at >= aText.size() || !isSep(aText[at])) continue;
                    while (at < aText.size() && isSep(aText[at])) at++; // "\\Users\\Name" in a quoted text
                    name = at;
                }
            if (!name)
            {
                out += aText[i++];
                continue;
            }
            size_t end = name; // names can have spaces: up to the next separator, quote or line end
            while (end < aText.size() && !isSep(aText[end]) && aText[end] != '"' && aText[end] != '\r' && aText[end] != '\n') end++;
            out.append(aText, i, name - i);
            if (end > name) out += "...";
            i = end;
        }
        return out;
    }

    std::string Encode(const std::string& aText)
    {
        static const char* const kHex = "0123456789ABCDEF";
        std::string out;
        out.reserve(aText.size() + aText.size() / 2);
        for (const char c : aText)
        {
            if (Unreserved(c)) { out += c; continue; }
            const unsigned char b = static_cast<unsigned char>(c);
            out += '%';
            out += kHex[b >> 4];
            out += kHex[b & 15];
        }
        return out;
    }
}
