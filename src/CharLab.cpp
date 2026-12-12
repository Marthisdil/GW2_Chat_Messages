// SPDX-License-Identifier: LGPL-3.0-only
#include "CharLab.h"

// Only in builds made on the owner's PC and in the unit tests (CharLab.h).
#if defined(CHATMSG_CHAR_LAB) || defined(CHATMSG_UNIT_TESTS)

#include <cstdio>

namespace CharLab
{
    // CI looks for this text in its DLLs and fails if it's there (.github/workflows): a published
    // build must never have the lab. Logged at load (CharLabRun::Init) so the linker keeps it.
    const char kMarker[] = "CHATMSG-CHAR-LAB: built locally";

    const char kE2Text[]  = u8"\u2605\u2665\u010D test"; // star, heart, c with caron (no /utf-8: escapes)
    const char kE3After[] = "E3 AFTER";

    bool IsWay(ETry aTry)
    {
        for (ETry w : kWays)
            if (w == aTry) return true;
        return false;
    }

    bool UsesSendInput(ETry aTry) { return aTry == ETry::SendOne || aTry == ETry::SendFrame || aTry == ETry::SendHold; }

    namespace
    {
        constexpr uint16_t kVkLCtrl = 0xA2; // VK_LCONTROL (no windows.h here)
        constexpr uint16_t kVkV     = 'V';
    }

    std::vector<KeyEvent> Events(ETry aTry, bool aFirst)
    {
        if (!UsesSendInput(aTry)) return {};
        if (aTry == ETry::SendOne)
            return aFirst ? std::vector<KeyEvent>{{kVkLCtrl, false}, {kVkV, false}, {kVkV, true}, {kVkLCtrl, true}}
                          : std::vector<KeyEvent>{};
        return aFirst ? std::vector<KeyEvent>{{kVkLCtrl, false}, {kVkV, false}, {kVkV, true}}
                      : std::vector<KeyEvent>{{kVkLCtrl, true}};
    }

    std::vector<uint16_t> StillDown(const std::vector<KeyEvent>& aSent, size_t aInserted, std::vector<uint16_t>& aDown)
    {
        const size_t n = aInserted < aSent.size() ? aInserted : aSent.size();
        for (size_t i = 0; i < n; i++)
        {
            const KeyEvent& e = aSent[i];
            auto it = aDown.begin();
            while (it != aDown.end() && *it != e.Vk) ++it;
            if (e.Up)
            {
                if (it != aDown.end()) aDown.erase(it);
            }
            else if (it == aDown.end()) aDown.push_back(e.Vk);
        }
        return std::vector<uint16_t>(aDown.rbegin(), aDown.rend());
    }

    std::string KeyNames(const std::vector<uint16_t>& aVks)
    {
        std::string s;
        std::vector<std::string> seen; // the left/right and the generic code are one key to the player
        for (uint16_t vk : aVks)
        {
            std::string name;
            switch (vk)
            {
            case 0x01: name = "mouse left"; break;
            case 0x02: name = "mouse right"; break;
            case 0x04: name = "mouse middle"; break;
            case 0x05: name = "mouse 4"; break;
            case 0x06: name = "mouse 5"; break;
            case 0x10: case 0xA0: case 0xA1: name = "Shift"; break;
            case 0x11: case 0xA2: case 0xA3: name = "Ctrl"; break;
            case 0x12: case 0xA4: case 0xA5: name = "Alt"; break;
            case 0x5B: case 0x5C: name = "Windows"; break;
            case 0x20: name = "Space"; break;
            default:
                if ((vk >= '0' && vk <= '9') || (vk >= 'A' && vk <= 'Z')) name = std::string(1, static_cast<char>(vk));
                else if (vk >= 0x70 && vk <= 0x87) name = "F" + std::to_string(vk - 0x70 + 1);
                else
                {
                    char buf[16];
                    std::snprintf(buf, sizeof(buf), "key 0x%02X", static_cast<unsigned>(vk));
                    name = buf;
                }
            }
            bool dup = false;
            for (const std::string& n : seen)
                if (n == name) dup = true;
            if (dup) continue;
            seen.push_back(name);
            if (!s.empty()) s += ", ";
            s += name;
        }
        return s;
    }

    const char* Code(ETry aTry)
    {
        switch (aTry)
        {
        case ETry::UniChar:     return "E1a";
        case ETry::ImeChar:     return "E1b";
        case ETry::PostCharW:   return "E1c";
        case ETry::PasteMsg:    return "E2a";
        case ETry::PasteCtrlV:  return "E2b";
        case ETry::PasteState:  return "E2c";
        case ETry::PasteKeys:   return "E2d";
        case ETry::PasteChange: return "E3";
        case ETry::PasteText:   return "E4/E5";
        case ETry::SendOne:     return "E6a";
        case ETry::SendFrame:   return "E6b";
        case ETry::SendHold:    return "E6c";
        }
        return "?";
    }

    const char* Title(ETry aTry)
    {
        switch (aTry)
        {
        case ETry::UniChar:     return "WM_UNICHAR U+2605";
        case ETry::ImeChar:     return "WM_IME_CHAR U+2605";
        case ETry::PostCharW:   return "PostMessageW WM_CHAR U+2605";
        case ETry::PasteMsg:    return "(a) WM_PASTE";
        case ETry::PasteCtrlV:  return "(b) WM_CHAR 0x16";
        case ETry::PasteState:  return "(c) Ctrl in the thread's key state, V down and up";
        case ETry::PasteKeys:   return "(d) Ctrl down, V down and up, Ctrl up, as messages";
        case ETry::PasteChange: return "paste, then change the clipboard";
        case ETry::PasteText:   return "paste a text";
        case ETry::SendOne:     return "(a) SendInput Ctrl+V in one call";
        case ETry::SendFrame:   return "(b) SendInput Ctrl+V, Ctrl up after the next frame";
        case ETry::SendHold:    return "(c) SendInput Ctrl+V, Ctrl held 50 ms";
        }
        return "?";
    }

    std::string Ruler(size_t aLength)
    {
        std::string s;
        s.reserve(aLength);
        for (size_t i = 1; i <= aLength; i++)
        {
            if (i % 10 == 0) s += static_cast<char>('0' + (i / 10) % 10);
            else if (i % 5 == 0) s += ':';
            else s += '.';
        }
        return s;
    }

    const std::vector<Text>& Texts()
    {
        static const std::vector<Text> texts = {
            {"E4a", "A line break", "/p abc\r\ndef",
             "Only while you're NOT in a party: the line break may send \"/p abc\" at once, and then the game "
             "only says you're not in a party. Does the box show both parts, only \"/p abc\", or was it sent?"},
            {"E4b", "250 characters", Ruler(250),
             "A ruler: every tenth character is the tens digit (100 and 200 show 0). Where does the box cut it "
             "(199 when typed)?"},
            {"E5-latin", "Latin Extended-A (Central European)", u8"\u010D \u0159 \u017E \u0161 \u011B \u0151 \u0171 \u0142 \u0119 \u0105 \u011F \u0131 \u015F \u0163", ""},
            {"E5-punct", "General Punctuation", u8"\u2013 \u2014 \u2018 \u2019 \u201C \u201D \u2022 \u2026 \u2030 \u2032 \u2033 \u2039 \u203A \u203C", ""},
            {"E5-currency", "Currency", u8"\u20A3 \u20A4 \u20A7 \u20AC \u20B8 \u20B9 \u20BA \u20BD \u20BE", ""},
            {"E5-letterlike", "Letterlike", u8"\u2103 \u2109 \u2116 \u2122 \u2126 \u212E \u2139 \u214B", ""},
            {"E5-arrows", "Arrows", u8"\u2190 \u2191 \u2192 \u2193 \u2194 \u2195 \u2196 \u2197 \u2198 \u2199 \u21D0 \u21D2 \u21E6 \u21E7 \u21E8 \u21E9 \u21BA \u21BB", ""},
            {"E5-maths", "Maths", u8"\u221E \u221A \u2248 \u2260 \u2264 \u2265 \u2211 \u2206 \u2234 \u2295 \u22C6", ""},
            {"E5-technical", "Technical", u8"\u2302 \u2318 \u231A \u231B \u23CE \u23E9 \u23EA \u23F0 \u23F3 \u23F8 \u23F9 \u23FA", ""},
            {"E5-enclosed", "Enclosed numbers and letters", u8"\u2460 \u2473 \u2474 \u2487 \u2488 \u249B \u249C \u24B5 \u24B6 \u24CF \u24D0 \u24E9 \u24EA \u24EB \u24FF", ""},
            {"E5-box", "Box drawing", u8"\u2500 \u2502 \u250C \u2510 \u2514 \u2518 \u251C \u2524 \u252C \u2534 \u253C \u2550 \u2551 \u2554 \u2557 \u255A \u255D \u256D \u256E \u256F \u2570 \u2571 \u2572 \u2573", ""},
            {"E5-shapes", "Geometric shapes", u8"\u25A0 \u25A1 \u25AA \u25AB \u25AC \u25B2 \u25B3 \u25BA \u25BC \u25BD \u25C4 \u25C6 \u25C7 \u25CB \u25CE \u25CF \u25D0 \u25D1 \u25E2 \u25E3 \u25E4 \u25E5 \u25EF", ""},
            {"E5-symbols", "Miscellaneous symbols (reported to work)", u8"\u2600 \u2601 \u2602 \u2603 \u2605 \u2606 \u260E \u2610 \u2611 \u2612 \u2615 \u2618 \u2620 \u262E \u262F \u263A \u263B \u2640 \u2642 \u2648 \u2654 \u265A \u2660 \u2663 \u2665 \u2666 \u2669 \u266A",
             u8"The owner's earlier paste showed \u2600 missing."},
            {"E5-symbols2", "Miscellaneous symbols (reported not to)", u8"\u266B \u266C \u266D \u266E \u266F \u267B \u2690 \u2691 \u2694 \u26A0 \u26A1 \u26D4 \u26EA", ""},
            {"E5-dingbats", "Dingbats (unknown)", u8"\u2713 \u2714 \u2717 \u2726 \u272F \u2764", ""},
            {"E5-greek", "Greek (unknown)", u8"\u03B1 \u03B2 \u03B3 \u03B4 \u03BB \u03C0 \u03A3 \u03A9", ""},
            {"E5-cyrillic", "Cyrillic (reported not to)", u8"\u0416 \u0414 \u042F \u0436 \u0434 \u044F", ""},
            {"E5-cjk", "Chinese, Korean, Japanese kana", u8"\u4E2D \u6587 \u5B57 \uC6C3 \uC720 \u3042 \u30A2",
             "Chinese reported to work, Hangul unknown, kana reported not to."},
            {"E5-emoji", "Colour emoji (reported not to)", u8"\U0001F600 \U0001F389 \U0001F44D",
             "Each emoji is two UTF-16 units."},
            {"E5-faces", "Lenny face pieces (unknown)", u8"( \u0361\u00B0 \u035C\u0296 \u0361\u00B0) \u0CA0_\u0CA0", ""},
        };
        return texts;
    }

    std::u16string ToUtf16(const std::string& aUtf8)
    {
        std::u16string out;
        out.reserve(aUtf8.size());
        const size_t n = aUtf8.size();
        size_t i = 0;
        while (i < n)
        {
            const unsigned char c = static_cast<unsigned char>(aUtf8[i]);
            uint32_t cp = 0;
            size_t len = 0;
            if (c < 0x80) { cp = c; len = 1; }
            else if (c >= 0xC2 && c <= 0xDF) { cp = c & 0x1Fu; len = 2; }
            else if (c >= 0xE0 && c <= 0xEF) { cp = c & 0x0Fu; len = 3; }
            else if (c >= 0xF0 && c <= 0xF4) { cp = c & 0x07u; len = 4; }
            bool ok = len > 0 && i + len <= n;
            for (size_t k = 1; ok && k < len; k++)
            {
                const unsigned char cc = static_cast<unsigned char>(aUtf8[i + k]);
                if ((cc & 0xC0) != 0x80) ok = false;
                else cp = (cp << 6) | (cc & 0x3Fu);
            }
            // Overlong forms, surrogates and values past U+10FFFF are broken too.
            if (ok && ((len == 3 && cp < 0x800) || (len == 4 && (cp < 0x10000 || cp > 0x10FFFF)) ||
                       (cp >= 0xD800 && cp <= 0xDFFF)))
                ok = false;
            if (!ok)
            {
                out += u'\xFFFD';
                i++;
                continue;
            }
            if (cp >= 0x10000)
            {
                cp -= 0x10000;
                out += static_cast<char16_t>(0xD800 + (cp >> 10));
                out += static_cast<char16_t>(0xDC00 + (cp & 0x3FF));
            }
            else out += static_cast<char16_t>(cp);
            i += len;
        }
        return out;
    }

    bool OnlyText(const std::vector<Format>& aFormats, std::string& aOthers)
    {
        // CF_TEXT, CF_OEMTEXT, CF_UNICODETEXT, CF_LOCALE (WinUser.h).
        constexpr unsigned kTextIds[] = {1, 7, 13, 16};
        static const char* const kHints[] = {"ExcludeClipboardContentFromMonitorProcessing", "CanIncludeInClipboardHistory",
                                             "CanUploadToCloudClipboard"};
        aOthers.clear();
        for (const Format& f : aFormats)
        {
            bool text = false;
            for (unsigned id : kTextIds)
                if (f.Id == id) text = true;
            for (const char* h : kHints)
                if (!f.Name.empty() && f.Name == h) text = true;
            if (text) continue;
            if (!aOthers.empty()) aOthers += ", ";
            aOthers += f.Name.empty() ? "CF " + std::to_string(f.Id) : "\"" + f.Name + "\"";
        }
        return aOthers.empty();
    }

    bool Holds(const std::u16string& aClip, const std::string& aUtf8) { return aClip == ToUtf16(aUtf8); }

    std::string Describe(const std::u16string& aClip, bool aHasText)
    {
        if (!aHasText) return "no text";
        if (Holds(aClip, kE2Text)) return "the E2 text";
        if (Holds(aClip, kE3After)) return "the E3 after-text";
        for (const Text& t : Texts())
            if (Holds(aClip, t.Utf8)) return "the " + t.Code + " text (" + t.Title + ")";
        return "other text (" + std::to_string(aClip.size()) + " UTF-16 units)";
    }

    std::string CodePoint(uint32_t aCp)
    {
        char buf[16];
        std::snprintf(buf, sizeof(buf), "U+%04X", static_cast<unsigned>(aCp));
        return buf;
    }

    std::string LogLine(ETry aTry, const std::string& aWhat, const std::string& aResult)
    {
        std::string s = std::string("Char lab ") + Code(aTry) + " (" + Title(aTry) + "): " + aWhat;
        if (!aResult.empty()) s += ". " + aResult;
        return s;
    }
}

#endif
