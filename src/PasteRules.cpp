// SPDX-License-Identifier: LGPL-3.0-only
#include "PasteRules.h"

#include <algorithm>
#include <iterator>

#include "ChatLine.h"
#include "CodePage.h"

namespace PasteRules
{
    namespace
    {
        struct Range
        {
            uint32_t First, Last;
        };

        // docs/reference/gw2-chat-characters.md, "Pasted, every character" (sessions AG and AG2),
        // as ranges in order. Generated from that list; change both together.
        constexpr Range kAllowed[] = {
            {0x0131, 0x0131}, {0x0141, 0x0142}, {0x2010, 0x2012}, {0x2015, 0x2015}, {0x2017, 0x2017}, {0x201B, 0x201B},
            {0x201F, 0x201F}, {0x2023, 0x2025}, {0x2027, 0x2027}, {0x2031, 0x2038}, {0x203B, 0x203D}, {0x203F, 0x203F},
            {0x2041, 0x2041}, {0x2043, 0x204F}, {0x2052, 0x205E}, {0x2074, 0x2074}, {0x207B, 0x207C}, {0x207F, 0x208E},
            {0x2090, 0x209C}, {0x2100, 0x210B}, {0x210D, 0x210E}, {0x2110, 0x2113}, {0x2115, 0x211E}, {0x2120, 0x2122},
            {0x2124, 0x2127}, {0x2129, 0x2145}, {0x2147, 0x2147}, {0x214B, 0x214F}, {0x2190, 0x21A7}, {0x21AB, 0x2203},
            {0x2205, 0x221A}, {0x221D, 0x222B}, {0x2234, 0x22D9}, {0x22DC, 0x2302}, {0x2304, 0x2306}, {0x2308, 0x2319},
            {0x231C, 0x231F}, {0x2322, 0x2328}, {0x232B, 0x232B}, {0x232D, 0x233C}, {0x233E, 0x2348}, {0x234A, 0x234A},
            {0x234C, 0x2350}, {0x2353, 0x2360}, {0x2363, 0x2364}, {0x2366, 0x236C}, {0x236E, 0x237A}, {0x237D, 0x2384},
            {0x2386, 0x2387}, {0x2389, 0x2398}, {0x239A, 0x239B}, {0x239E, 0x239E}, {0x23A1, 0x23A1}, {0x23A4, 0x23A4},
            {0x23A7, 0x23A7}, {0x23AB, 0x23AB}, {0x23AF, 0x23B2}, {0x23B5, 0x23B6}, {0x23BA, 0x23CF}, {0x23D1, 0x23D9},
            {0x23DB, 0x23DB}, {0x23E2, 0x23EF}, {0x23F4, 0x23FA}, {0x2460, 0x24F4}, {0x24FF, 0x2501}, {0x2504, 0x2505},
            {0x2508, 0x2509}, {0x250C, 0x2513}, {0x252C, 0x2533}, {0x254C, 0x254D}, {0x2550, 0x2550}, {0x2552, 0x2557},
            {0x2564, 0x2566}, {0x256D, 0x256E}, {0x2571, 0x2574}, {0x2576, 0x2578}, {0x257A, 0x257C}, {0x257E, 0x257E},
            {0x2581, 0x2587}, {0x2596, 0x2597}, {0x25A0, 0x25EE}, {0x25F0, 0x25FF}, {0x2601, 0x260D}, {0x260F, 0x2613},
            {0x2616, 0x2638}, {0x263D, 0x2643}, {0x2645, 0x2647}, {0x2651, 0x2652}, {0x2656, 0x2656}, {0x2659, 0x2659},
            {0x265C, 0x265C}, {0x265F, 0x266A}, {0x3001, 0x301F}, {0x4E2D, 0x4E2D}, {0x4EBA, 0x4EBA}, {0x529B, 0x529B},
            {0x53E3, 0x53E3}, {0x571F, 0x571F}, {0x5927, 0x5927}, {0x5973, 0x5973}, {0x5C71, 0x5C71}, {0x5FC3, 0x5FC3},
            {0x65E5, 0x65E5}, {0x6708, 0x6708}, {0x6728, 0x6728}, {0x6C34, 0x6C34}, {0x706B, 0x706B}, {0x738B, 0x738B},
            {0x91D1, 0x91D1},
        };

        constexpr bool Ordered()
        {
            for (size_t i = 0; i < std::size(kAllowed); i++)
            {
                if (kAllowed[i].First > kAllowed[i].Last) return false;
                if (i > 0 && kAllowed[i].First <= kAllowed[i - 1].Last + 1) return false; // sorted, apart
            }
            return true;
        }
        static_assert(Ordered(), "kAllowed must be sorted ranges that don't touch");
    }

    bool Allowed(uint32_t aCp)
    {
        const Range* end = std::end(kAllowed);
        const Range* it  = std::upper_bound(std::begin(kAllowed), end, aCp, [](uint32_t cp, const Range& r) { return cp < r.First; });
        if (it == std::begin(kAllowed)) return false;
        --it;
        return aCp >= it->First && aCp <= it->Last;
    }

    size_t AllowedCount()
    {
        size_t n = 0;
        for (const Range& r : kAllowed) n += r.Last - r.First + 1;
        return n;
    }

    Sorted Sort(const std::vector<uint32_t>& aMissing)
    {
        Sorted s;
        for (uint32_t cp : aMissing) (Allowed(cp) ? s.Pasted : s.Refused).push_back(cp);
        return s;
    }

    std::string SpacesForRefused(const std::string& aUtf8, unsigned aCodePage, size_t* aChanged, bool* aCommand)
    {
        if (aCommand) *aCommand = false;
        std::string out;
        out.reserve(aUtf8.size());
        size_t changed = 0;
        for (size_t i = 0; i < aUtf8.size();)
        {
            uint32_t cp = 0;
            size_t len = ChatLine::CodePointAt(aUtf8, i, cp);
            if (len == 0) len = 1;
            // As SendPlan decides: typed when the code page has it, else pasted when it's allowed.
            if (CodePage::CanType(cp, aCodePage) || Allowed(cp)) out.append(aUtf8, i, len);
            else
            {
                out += ' ';
                changed++;
            }
            i += len;
        }
        if (aChanged) *aChanged = changed;
        if (changed == 0) return aUtf8;
        const size_t first = out.find_first_not_of(' ');
        if (first == std::string::npos) out.clear();
        else out = out.substr(first, out.find_last_not_of(' ') - first + 1);
        if (StartsCommand(out) && !StartsCommand(aUtf8))
        {
            if (aChanged) *aChanged = 0;
            if (aCommand) *aCommand = true;
            return aUtf8;
        }
        return out;
    }

    std::string SpacesForRefused(const MacroTree::Line& aLine, unsigned aCodePage, size_t* aChanged, bool* aCommand)
    {
        const ChatLine::Target target = ChatLine::BroadcastTarget(aLine);
        MacroTree::Line fixed = aLine;
        fixed.Message = aLine.Message.substr(0, target.Length) + SpacesForRefused(ChatLine::AfterTarget(aLine), aCodePage, aChanged, aCommand);
        if (ChatLine::BroadcastTarget(fixed).Subgroup == target.Subgroup) return fixed.Message;
        if (aChanged) *aChanged = 0;
        if (aCommand) *aCommand = true;
        return aLine.Message;
    }

    bool StartsCommand(const std::string& aUtf8)
    {
        size_t i = 0;
        while (i < aUtf8.size())
        {
            uint32_t cp = 0;
            const size_t len = ChatLine::CodePointAt(aUtf8, i, cp);
            if (!ChatLine::IsSpaceLike(cp)) break;
            i += len;
        }
        return i < aUtf8.size() && aUtf8[i] == '/';
    }

    EClip Check(const std::vector<Format>& aFormats, std::string& aOthers)
    {
        aOthers.clear();
        // Standard formats (no windows.h here).
        constexpr unsigned kCfText = 1, kCfOemText = 7, kCfUnicodeText = 13, kCfLocale = 16;
        static const char* const kDescribing[] = {kExcludeFromMonitors, kNoHistory, kNoCloud, "DataObject",
                                                  "Ole Private Data", "EnterpriseDataProtectionId"};
        constexpr const char* kHtml = "HTML Format"; // describes the plain text beside it, if there is any
        bool text = false, html = false;
        for (const Format& f : aFormats)
        {
            if (f.Id == kCfText || f.Id == kCfOemText || f.Id == kCfUnicodeText)
            {
                text = true;
                continue;
            }
            if (f.Id == kCfLocale) continue;
            if (f.Name == kHtml)
            {
                html = true;
                continue;
            }
            bool describes = false;
            if (!f.Name.empty())
                for (const char* n : kDescribing)
                    if (f.Name == n) describes = true;
            if (describes) continue;
            if (!aOthers.empty()) aOthers += ", ";
            aOthers += f.Name.empty() ? "CF " + std::to_string(f.Id) : f.Name;
        }
        // SEC-081: HTML with no plain text beside it is copied text of its own, which can't be put back.
        if (html && !text) aOthers += (aOthers.empty() ? "" : ", ") + std::string(kHtml);
        if (!aOthers.empty()) return EClip::Other;
        if (text) return EClip::Text;
        // Only marks (or nothing): no text to put back, but nothing else to lose either.
        return EClip::Empty;
    }

    namespace
    {
        // Windows' registered format names ignore case: a program gets them as they were first
        // registered since the PC started, by whichever program that was.
        std::string Lower(std::string aName)
        {
            for (char& c : aName)
                if (c >= 'A' && c <= 'Z') c = static_cast<char>(c - 'A' + 'a');
            return aName;
        }
    }

    ELost Clearable(const std::vector<Format>& aFormats)
    {
        std::string others;
        if (Check(aFormats, others) != EClip::Other) return ELost::None;
        // Standard formats (no windows.h here).
        constexpr unsigned kText[]     = {1, 4, 5, 7, 13, 0x81}; // CF_TEXT, SYLK, DIF, OEMTEXT, UNICODETEXT, DSPTEXT
        constexpr unsigned kPictures[] = {2, 3, 6, 8, 14, 17};   // CF_BITMAP, METAFILEPICT, TIFF, DIB, ENHMETAFILE, DIBV5
        constexpr unsigned kHdrop      = 15;                     // CF_HDROP: files copied in Explorer
        // Text under a registered name, also when the program added no plain text beside it.
        static const char* const kTextNames[] = {"rich text format", "rich text format without objects", "csv",
                                                 "text/plain", "text/plain;charset=utf-8", "text/richtext", "text/rtf", "text/csv"};
        bool picture = false, file = false, html = false;
        for (const Format& f : aFormats)
        {
            if (std::find(std::begin(kText), std::end(kText), f.Id) != std::end(kText)) return ELost::None;
            if (f.Id >= 0xC000 && f.Name.empty()) return ELost::None; // its name couldn't be read: it may be text
            const std::string name = Lower(f.Name);
            if (std::find(std::begin(kTextNames), std::end(kTextNames), name) != std::end(kTextNames)) return ELost::None;
            if (name == "html format" || name.rfind("text/", 0) == 0) html = true;
            if (f.Id == kHdrop) file = true;
            if (std::find(std::begin(kPictures), std::end(kPictures), f.Id) != std::end(kPictures) || name == "png") picture = true;
        }
        // A browser's Copy image has HTML beside the picture, which only points at it. HTML with
        // neither a picture nor a file is copied text.
        if (html && !picture && !file) return ELost::None;
        return file ? ELost::File : picture ? ELost::Picture : ELost::Else;
    }

    EUse Decide(EClip aHeld, ELost aLost, EClear aSetting)
    {
        if (aHeld != EClip::Other) return EUse::Use;
        return aSetting == EClear::On && aLost != ELost::None ? EUse::Clear : EUse::Refuse;
    }

    namespace
    {
        constexpr uint16_t kVkLCtrl = 0xA2; // VK_LCONTROL (no windows.h here)
        constexpr uint16_t kVkV     = 'V';
    }

    std::vector<KeyEvent> PressEvents() { return {{kVkLCtrl, false}, {kVkV, false}, {kVkV, true}}; }

    std::vector<KeyEvent> ReleaseEvents() { return {{kVkLCtrl, true}}; }

    std::vector<uint16_t> StillDown(const std::vector<KeyEvent>& aSent, size_t aInserted, std::vector<uint16_t>& aDown)
    {
        const size_t n = std::min(aInserted, aSent.size());
        for (size_t i = 0; i < n; i++)
        {
            const KeyEvent& e = aSent[i];
            auto it = std::find(aDown.begin(), aDown.end(), e.Vk);
            if (e.Up)
            {
                if (it != aDown.end()) aDown.erase(it);
            }
            else if (it == aDown.end()) aDown.push_back(e.Vk);
        }
        return std::vector<uint16_t>(aDown.rbegin(), aDown.rend());
    }

    EHold Hold(long long aElapsedMs, uint64_t aFramesDrawn)
    {
        if (aElapsedMs >= kHoldMinMs && aFramesDrawn >= static_cast<uint64_t>(kHoldFrames)) return EHold::Done;
        if (aElapsedMs >= kHoldMaxMs) return EHold::TooLong;
        return EHold::Holding;
    }
}
