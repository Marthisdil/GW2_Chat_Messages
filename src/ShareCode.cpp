// SPDX-License-Identifier: LGPL-3.0-only
#include "ShareCode.h"

#include <cstdint>
#include <utility>

namespace
{
    constexpr char   kPrefix[]     = "CHATMSG"; // then the version and ':'
    constexpr size_t kPrefixLength = sizeof(kPrefix) - 1;
    constexpr size_t kMaxVersionDigits = 6;
    // The standard alphabet, not the URL one: its '_' would turn text into italics in Discord.
    constexpr char   kAlphabet[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";

    bool IsSpace(char c) { return c == ' ' || c == '\t' || c == '\r' || c == '\n'; }
    bool IsDigit(char c) { return c >= '0' && c <= '9'; }

    size_t SkipSpaces(const std::string& aText)
    {
        size_t at = 0;
        while (at < aText.size() && IsSpace(aText[at])) at++;
        return at;
    }

    // 0 to 63, or -1 for a character that isn't in the alphabet ('=' too).
    int ValueOf(char c)
    {
        if (c >= 'A' && c <= 'Z') return c - 'A';
        if (c >= 'a' && c <= 'z') return c - 'a' + 26;
        if (c >= '0' && c <= '9') return c - '0' + 52;
        if (c == '+') return 62;
        if (c == '/') return 63;
        return -1;
    }

    size_t EncodedLength(size_t aBytes) { return (aBytes + 2) / 3 * 4; }
}

namespace ShareCode
{
    bool IsCode(const std::string& aText)
    {
        const size_t at = SkipSpaces(aText);
        return aText.compare(at, kPrefixLength, kPrefix) == 0 && at + kPrefixLength < aText.size() &&
               IsDigit(aText[at + kPrefixLength]);
    }

    std::string Encode(const std::string& aPayload)
    {
        const std::string head = kPrefix + std::to_string(kVersion) + ":";
        // The first check keeps EncodedLength from overflowing.
        if (aPayload.size() > kMaxCodeBytes || head.size() + EncodedLength(aPayload.size()) > kMaxCodeBytes) return {};
        std::string out = head;
        out.reserve(head.size() + EncodedLength(aPayload.size()));
        for (size_t i = 0; i < aPayload.size(); i += 3)
        {
            const size_t have = aPayload.size() - i; // bytes left, this group's included
            const uint32_t a = static_cast<unsigned char>(aPayload[i]);
            const uint32_t b = have > 1 ? static_cast<unsigned char>(aPayload[i + 1]) : 0;
            const uint32_t c = have > 2 ? static_cast<unsigned char>(aPayload[i + 2]) : 0;
            const uint32_t bits = (a << 16) | (b << 8) | c;
            out += kAlphabet[(bits >> 18) & 63];
            out += kAlphabet[(bits >> 12) & 63];
            out += have > 1 ? kAlphabet[(bits >> 6) & 63] : '=';
            out += have > 2 ? kAlphabet[bits & 63] : '=';
        }
        return out;
    }

    EProblem Decode(const std::string& aText, std::string& aPayload)
    {
        aPayload.clear();
        if (aText.size() > kMaxCodeBytes) return EProblem::TooBig;
        if (!IsCode(aText)) return EProblem::Damaged;

        size_t at = SkipSpaces(aText) + kPrefixLength;
        const size_t digits = at;
        int version = 0;
        while (at < aText.size() && IsDigit(aText[at]))
        {
            if (at - digits >= kMaxVersionDigits) return EProblem::Damaged; // no such version: never overflows
            version = version * 10 + (aText[at] - '0');
            at++;
        }
        if (at >= aText.size() || aText[at] != ':' || aText[digits] == '0') return EProblem::Damaged;
        if (version > kVersion) return EProblem::Newer;
        at++;

        std::string out;
        out.reserve((aText.size() - at) / 4 * 3);
        uint32_t bits = 0;
        int      group = 0; // characters in the current group of 4, '=' included
        int      pads = 0;
        for (; at < aText.size(); at++)
        {
            const char c = aText[at];
            if (IsSpace(c)) continue;
            if (pads && group == 0) return EProblem::Damaged; // something after the padded last group
            if (c == '=')
            {
                if (group < 2) return EProblem::Damaged;
                pads++;
                bits <<= 6;
            }
            else
            {
                const int v = ValueOf(c);
                if (v < 0 || pads) return EProblem::Damaged;
                bits = (bits << 6) | static_cast<uint32_t>(v);
            }
            if (++group < 4) continue;
            // The bits the padding leaves over must be zero, so every payload has only one code.
            if ((pads == 1 && (bits & 0xFF)) || (pads == 2 && (bits & 0xFFFF))) return EProblem::Damaged;
            out += static_cast<char>((bits >> 16) & 0xFF);
            if (pads < 2) out += static_cast<char>((bits >> 8) & 0xFF);
            if (pads < 1) out += static_cast<char>(bits & 0xFF);
            bits  = 0;
            group = 0;
        }
        if (group != 0 || out.empty()) return EProblem::Damaged;
        aPayload = std::move(out);
        return EProblem::None;
    }
}
