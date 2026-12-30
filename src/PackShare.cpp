// SPDX-License-Identifier: LGPL-3.0-only
#include "PackShare.h"

#include <algorithm>
#include <cstring>
#include <set>

#include "Localization.h"
#include "PackMark.h"
#include "ReportForm.h"

namespace PackShare
{
    namespace
    {
        // The field's id in the library's form (.github/ISSUE_TEMPLATE/share-a-pack.yml there).
        const char* IdOf(EField aField)
        {
            switch (aField)
            {
            case EField::UpdateOf:    return "update_of";
            case EField::Name:        return "name";
            case EField::Author:      return "author";
            case EField::Description: return "description";
            default:                  return "tags";
            }
        }

        bool Fits(const std::string& aUrl)
        {
            return aUrl.size() <= ReportForm::kMaxUrl &&
                   std::strlen(ReportForm::kLoginUrl) + ReportForm::Encode(aUrl).size() <= ReportForm::kMaxLoginUrl;
        }

        // The tags as the library counts them: without empty ones, each once. Only A-Z is made lower case
        // here, so two that differ in another letter's case count twice: a problem shown too early, never too late.
        std::string TagProblem(const std::string& aTags)
        {
            std::set<std::string> tags;
            for (size_t at = 0; at <= aTags.size();)
            {
                const size_t end = std::min(aTags.find(',', at), aTags.size());
                std::string tag = Clean(aTags.substr(at, end - at));
                for (char& c : tag)
                    if (c >= 'A' && c <= 'Z') c = static_cast<char>(c - 'A' + 'a');
                if (CharsIn(tag) > kMaxTag)
                    return Localization::Fmt(TR("A tag is too long: at most %d characters."), static_cast<int>(kMaxTag));
                if (!tag.empty()) tags.insert(std::move(tag));
                at = end + 1;
            }
            if (tags.size() <= kMaxTags) return {};
            return Localization::Fmt(TR("Too many tags: at most %d, with commas between them."), static_cast<int>(kMaxTags));
        }
    }

    const char* FieldName(EField aField)
    {
        switch (aField)
        {
        case EField::UpdateOf:    return TR("New version of a pack");
        case EField::Name:        return TR("Pack name");
        case EField::Author:      return TR("Name to credit");
        case EField::Description: return TR("What is it for?");
        default:                  return TR("Tags");
        }
    }

    const std::string& TextOf(const Form& aForm, EField aField)
    {
        switch (aField)
        {
        case EField::UpdateOf:    return aForm.UpdateOf;
        case EField::Name:        return aForm.Name;
        case EField::Author:      return aForm.Author;
        case EField::Description: return aForm.Description;
        default:                  return aForm.Tags;
        }
    }

    std::string Clean(const std::string& aText)
    {
        static const std::string s_Joiner = "\xE2\x80\x8D"; // U+200D
        std::string text = PackMark::CleanText(aText, aText.size() * 3); // room for repaired bytes (U+FFFD)
        if (text.find(s_Joiner) == std::string::npos) return text;
        for (size_t at = 0; (at = text.find(s_Joiner, at)) != std::string::npos;) text.erase(at, s_Joiner.size());
        return PackMark::CleanText(text, text.size()); // spaces that are next to each other now
    }

    size_t CharsIn(const std::string& aUtf8)
    {
        return static_cast<size_t>(std::count_if(aUtf8.begin(), aUtf8.end(), [](char c) { return (c & 0xC0) != 0x80; }));
    }

    std::string CutTo(const std::string& aUtf8, size_t aMaxChars)
    {
        size_t chars = 0;
        for (size_t i = 0; i < aUtf8.size(); i++)
            if ((aUtf8[i] & 0xC0) != 0x80 && chars++ == aMaxChars) return aUtf8.substr(0, i);
        return aUtf8;
    }

    std::string ProblemWith(const Form& aForm, EField aField)
    {
        if (aField == EField::Tags) return TagProblem(aForm.Tags);
        const std::string text = Clean(TextOf(aForm, aField));
        if (text.empty()) return {};
        if (aField == EField::UpdateOf) return PackMark::ValidId(text) ? std::string() : TR("This isn't a pack's id.");
        if (aField == EField::Name && CharsIn(text) < kMinName)
            return Localization::Fmt(TR("Too short: at least %d characters."), static_cast<int>(kMinName));
        const size_t most = aField == EField::Name ? kMaxName : aField == EField::Author ? kMaxAuthor : kMaxDescription;
        if (CharsIn(text) <= most) return {};
        return Localization::Fmt(TR("Too long: %d characters, at most %d."), static_cast<int>(CharsIn(text)), static_cast<int>(most));
    }

    Page Build(const Form& aForm)
    {
        Page page;
        page.Url = kFormUrl;
        for (const EField field : kFields)
        {
            const std::string& typed = TextOf(aForm, field);
            // Encoded text is never shorter, and cleaning takes at most what can't be in a name anyway.
            const std::string text = typed.size() > ReportForm::kMaxUrl ? std::string() : Clean(typed);
            if (field == EField::UpdateOf && !PackMark::ValidId(text)) continue; // empty, or not made by the window
            if (text.empty())
            {
                if (typed.size() > ReportForm::kMaxUrl) page.LeftOut.push_back(field);
                continue;
            }
            const std::string with = page.Url + '&' + IdOf(field) + '=' + ReportForm::Encode(text);
            if (Fits(with)) page.Url = with;
            else page.LeftOut.push_back(field); // a later, smaller one may still fit
        }
        return page;
    }

    bool IsFormAddress(const std::string& aUrl)
    {
        const std::string base = kFormUrl;
        if (aUrl.size() > ReportForm::kMaxUrl || aUrl.compare(0, base.size(), base) != 0) return false;
        std::vector<std::string> left;
        for (const EField field : kFields) left.emplace_back(IdOf(field));
        const auto hex = [&aUrl](size_t i)
        {
            const char c = i < aUrl.size() ? aUrl[i] : '\0';
            return c >= '0' && c <= '9' ? c - '0' : c >= 'A' && c <= 'F' ? c - 'A' + 10 : -1;
        };
        for (size_t i = base.size(); i < aUrl.size();)
        {
            const size_t eq = aUrl[i] == '&' ? aUrl.find('=', i) : std::string::npos;
            if (eq == std::string::npos) return false;
            const auto id = std::find(left.begin(), left.end(), aUrl.substr(i + 1, eq - i - 1));
            if (id == left.end()) return false; // unknown, or there already
            left.erase(id);
            for (i = eq + 1; i < aUrl.size() && aUrl[i] != '&'; i++)
            {
                const char c = aUrl[i];
                if ((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '-' || c == '_' || c == '.' || c == '~')
                    continue;
                if (c != '%' || hex(i + 1) < 0 || hex(i + 2) < 0) return false;
                const int byte = hex(i + 1) * 16 + hex(i + 2);
                if (byte < 0x20 || byte == 0x7F) return false;
                i += 2;
            }
        }
        return true;
    }
}
