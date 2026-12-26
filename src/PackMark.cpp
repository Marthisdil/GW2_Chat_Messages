// SPDX-License-Identifier: LGPL-3.0-only
#include "PackMark.h"

#include <cstdint>

#include <nlohmann/json.hpp>

#include "ChatLine.h" // RepairUtf8

namespace
{
    bool IsDigit(char c) { return c >= '0' && c <= '9'; }
    bool IsLower(char c) { return c >= 'a' && c <= 'z'; }

    // "abc-v2": what a release of the pack "abc" is called.
    bool LooksLikeARelease(const std::string& aId)
    {
        size_t digits = aId.size();
        while (digits > 0 && IsDigit(aId[digits - 1])) digits--;
        return digits < aId.size() && digits >= 2 && aId[digits - 1] == 'v' && aId[digits - 2] == '-';
    }

    bool IsDeviceName(const std::string& aId)
    {
        if (aId == "con" || aId == "prn" || aId == "aux" || aId == "nul") return true;
        return aId.size() == 4 && (aId.compare(0, 3, "com") == 0 || aId.compare(0, 3, "lpt") == 0) &&
               aId[3] >= '1' && aId[3] <= '9';
    }

    bool IsBreakOrSpace(uint32_t cp)
    {
        return cp == ' ' || (cp >= 0x09 && cp <= 0x0D) || cp == 0x85 || cp == 0xA0 || cp == 0x1680 ||
               (cp >= 0x2000 && cp <= 0x200A) || cp == 0x2028 || cp == 0x2029 || cp == 0x202F || cp == 0x205F ||
               cp == 0x3000; // Unicode's white space
    }

    // Characters nobody sees, and private ones. The same set as the packs repository's is_hidden, but
    // for the zero-width joiner (U+200D). U+FE0F stays in both: emoji use it.
    bool IsHidden(uint32_t cp)
    {
        return cp < 0x20 || (cp >= 0x7F && cp <= 0x9F) || cp == 0x00AD || cp == 0x034F ||
               (cp >= 0x0600 && cp <= 0x0605) || cp == 0x061C || cp == 0x06DD || cp == 0x070F ||
               cp == 0x0890 || cp == 0x0891 || cp == 0x08E2 || cp == 0x115F || cp == 0x1160 ||
               cp == 0x17B4 || cp == 0x17B5 || (cp >= 0x180B && cp <= 0x180F) || cp == 0x200B || cp == 0x200C ||
               cp == 0x200E || cp == 0x200F || (cp >= 0x202A && cp <= 0x202E) || (cp >= 0x2060 && cp <= 0x206F) ||
               cp == 0x2800 || cp == 0x3164 || (cp >= 0xE000 && cp <= 0xF8FF) || cp == 0xFEFF || cp == 0xFFA0 ||
               (cp >= 0xFFF9 && cp <= 0xFFFB) || cp == 0x110BD || cp == 0x110CD ||
               (cp >= 0x13430 && cp <= 0x1343F) || (cp >= 0x1BCA0 && cp <= 0x1BCA3) ||
               (cp >= 0x1D173 && cp <= 0x1D17A) || cp >= 0xE0000; // tags, and planes 15 and 16 (private)
    }

    std::string TextOf(const nlohmann::json& aJson, const char* aKey, size_t aMaxBytes)
    {
        const auto it = aJson.find(aKey);
        if (it == aJson.end() || !it->is_string()) return {};
        return PackMark::CleanText(it->get_ref<const std::string&>(), aMaxBytes);
    }
}

bool PackMark::ValidId(const std::string& aId)
{
    if (aId.size() < kMinIdBytes || aId.size() > kMaxIdBytes) return false;
    for (size_t i = 0; i < aId.size(); i++)
    {
        const char c = aId[i];
        if (IsLower(c) || IsDigit(c)) continue;
        if (c != '-' || i == 0 || i + 1 == aId.size() || aId[i - 1] == '-') return false;
    }
    return !LooksLikeARelease(aId) && !IsDeviceName(aId);
}

bool PackMark::ValidVersion(int aVersion) { return aVersion >= 1 && aVersion <= kMaxVersion; }

std::string PackMark::CleanText(const std::string& aText, size_t aMaxBytes)
{
    std::string text = aText;
    ChatLine::RepairUtf8(text);
    std::string out;
    bool space = false; // white space is owed before the next character
    for (size_t i = 0; i < text.size();)
    {
        const unsigned char c = static_cast<unsigned char>(text[i]);
        const size_t len = c < 0x80 ? 1 : c < 0xE0 ? 2 : c < 0xF0 ? 3 : 4; // valid by now
        uint32_t cp = len == 1 ? c : c & (0xFF >> (len + 1));
        for (size_t k = 1; k < len; k++) cp = (cp << 6) | (static_cast<unsigned char>(text[i + k]) & 0x3F);
        if (IsBreakOrSpace(cp)) space = !out.empty();
        else if (!IsHidden(cp))
        {
            if (out.size() + (space ? 1 : 0) + len > aMaxBytes) break;
            if (space) out += ' ';
            space = false;
            out.append(text, i, len);
        }
        i += len;
    }
    return out;
}

std::shared_ptr<const PackMark::Mark> PackMark::FromJson(const nlohmann::json& aJson)
{
    if (!aJson.is_object()) return nullptr;
    const auto id = aJson.find("id");
    const auto version = aJson.find("version");
    if (id == aJson.end() || !id->is_string() || version == aJson.end() || !version->is_number_integer()) return nullptr;
    if (version->is_number_unsigned() ? version->get<uint64_t>() > static_cast<uint64_t>(kMaxVersion)
                                      : version->get<int64_t>() > kMaxVersion || version->get<int64_t>() < 1)
        return nullptr;
    auto mark = std::make_shared<Mark>();
    mark->Version = version->get<int>();
    if (!ValidVersion(mark->Version) || !ValidId(id->get_ref<const std::string&>())) return nullptr;
    mark->Id = id->get<std::string>();
    mark->Name = TextOf(aJson, "name", kMaxNameBytes);
    mark->Author = TextOf(aJson, "author", kMaxAuthorBytes);
    return mark;
}

std::vector<std::string> PackMark::Fields() { return {"id", "version", "name", "author"}; }

nlohmann::json PackMark::ToJson(const Mark& aMark)
{
    return {{"id", aMark.Id}, {"version", aMark.Version}, {"name", aMark.Name}, {"author", aMark.Author}};
}
