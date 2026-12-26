// SPDX-License-Identifier: LGPL-3.0-only
#include "PackLibrary.h"

#include <algorithm>
#include <array>
#include <iterator>
#include <unordered_map>
#include <unordered_set>
#include <utility>

#include <nlohmann/json.hpp>

#include "Localization.h"
#include "PackMark.h"

namespace PackLibrary
{
    namespace
    {
        using nlohmann::json;

        constexpr const char* kRepository = "https://github.com/Marthisdil/GW2_Chat_Messages_Macro_Packs";

        // Bytes of UTF-8 a cleaned text may have: the library's limits in characters, times four.
        constexpr size_t kMaxDescriptionBytes = 1200;
        constexpr size_t kMaxTagBytes         = 120;
        constexpr size_t kMaxMapNameBytes     = 200;
        constexpr size_t kMaxVersionBytes     = 40;

        struct Key { const char* Id; const char* Name; };

        constexpr Key kTypes[] = {
            {"metas",    TX("Metas and world bosses")},
            {"raids",    TX("Raids and strikes")},
            {"fractals", TX("Fractals")},
            {"dungeons", TX("Dungeons")},
            {"wvw",      TX("WvW")},
            {"pvp",      TX("PvP")},
            {"squad",    TX("Squad leading")},
            {"guild",    TX("Guild")},
            {"roleplay", TX("Roleplay")},
            {"fun",      TX("Fun and greetings")},
            {"other",    TX("Other")},
        };
        constexpr Key kLanguages[] = {
            {"en",    TX("English")},
            {"de",    TX("German")},
            {"fr",    TX("French")},
            {"es",    TX("Spanish")},
            {"zh",    TX("Chinese")},
            {"other", TX("Other")},
        };

        // The key's entry, or the last one ("other").
        template <size_t N>
        const Key& KeyOf(const Key (&aKeys)[N], const std::string& aId)
        {
            for (const Key& k : aKeys)
                if (aId == k.Id) return k;
            return aKeys[N - 1];
        }

        template <size_t N>
        std::vector<std::string> IdsOf(const Key (&aKeys)[N])
        {
            std::vector<std::string> out;
            for (const Key& k : aKeys) out.emplace_back(k.Id);
            return out;
        }

        // --- Reading fields: always find and a type check, never value(), which throws ---

        const json* Field(const json& aObject, const char* aKey)
        {
            const auto it = aObject.find(aKey);
            return it == aObject.end() ? nullptr : &*it;
        }

        std::string Text(const json& aObject, const char* aKey, size_t aMaxBytes)
        {
            const json* j = Field(aObject, aKey);
            return j && j->is_string() ? PackMark::CleanText(j->get_ref<const std::string&>(), aMaxBytes) : std::string();
        }

        bool Flag(const json& aObject, const char* aKey)
        {
            const json* j = Field(aObject, aKey);
            return j && j->is_boolean() && j->get<bool>();
        }

        // A whole number from 0 to aMax, else 0. (A parsed number without a minus sign is unsigned.)
        uint64_t Number(const json& aObject, const char* aKey, uint64_t aMax)
        {
            const json* j = Field(aObject, aKey);
            if (!j || !j->is_number_unsigned()) return 0;
            const uint64_t n = j->get<uint64_t>();
            return n <= aMax ? n : 0;
        }

        std::time_t Date(const json& aObject, const char* aKey)
        {
            const json* j = Field(aObject, aKey);
            std::time_t when = 0;
            return j && j->is_string() && MacroTree::ParseUtcStamp(j->get_ref<const std::string&>(), when) ? when : 0;
        }

        // The names of a section, read in place: copying parsed JSON recurses once per level, and a
        // hostile list can nest it deep enough to overflow the stack. False: not a pack's tree.
        bool ReadNames(const json& aChildren, uint8_t aLevel, MacroTree::ESection aSection, Pack& aPack, size_t& aBytes)
        {
            if (!aChildren.is_array()) return false;
            for (const json& c : aChildren)
            {
                const bool macro = c.is_string();
                if (!macro && (!c.is_array() || c.size() < 3 || !c[0].is_string() || !c[1].is_string())) return false;
                const std::string& text = (macro ? c : c[1]).get_ref<const std::string&>();
                aBytes += text.size() + 1; // the one: so that empty names count too
                if (aBytes > kMaxNamesBytes) return false;

                Name n;
                n.Text    = PackMark::CleanText(text, MacroTree::kMaxNameLength);
                n.Level   = aLevel;
                n.Section = aSection;
                if (macro)
                {
                    aPack.Macros++;
                    aPack.Names.push_back(std::move(n));
                    continue;
                }
                const std::string& kind = c[0].get_ref<const std::string&>();
                if ((kind != "f" && kind != "c") || aLevel >= MacroTree::kMaxFolderDepth) return false;
                n.Kind = kind == "c" ? EKind::Chain : EKind::Folder;
                (kind == "c" ? aPack.Chains : aPack.Folders)++;
                aPack.Names.push_back(std::move(n));
                if (!ReadNames(c[2], static_cast<uint8_t>(aLevel + 1), aSection, aPack, aBytes)) return false;
            }
            return true;
        }

        bool ReadTree(const json& aEntry, Pack& aPack)
        {
            const json* tree = Field(aEntry, "tree");
            if (!tree || !tree->is_object()) return false;
            constexpr std::pair<const char*, MacroTree::ESection> kSections[] = {
                {"library", MacroTree::ESection::Library},
                {"chains", MacroTree::ESection::Chains},
                {"scheduled", MacroTree::ESection::Scheduled},
            };
            size_t bytes = 0;
            for (const auto& s : kSections)
            {
                const json* children = Field(*tree, s.first);
                if (children && !ReadNames(*children, 0, s.second, aPack, bytes)) return false;
            }
            return true;
        }

        bool IsSha256(const std::string& aText)
        {
            return aText.size() == 64 && aText.find_first_not_of("0123456789abcdef") == std::string::npos;
        }

        // False: the entry can't be used.
        bool ReadPack(const json& aEntry, Pack& aPack)
        {
            const auto mark = PackMark::FromJson(aEntry); // the same four fields as in a file's mark
            if (!mark || mark->Name.empty()) return false;
            aPack.Id      = mark->Id;
            aPack.Version = mark->Version;
            aPack.Name    = mark->Name;
            aPack.Author  = mark->Author;

            aPack.Size = static_cast<size_t>(Number(aEntry, "size", kMaxPackBytes));
            const json* sha = Field(aEntry, "sha256");
            if (aPack.Size == 0 || !sha || !sha->is_string() || !IsSha256(sha->get_ref<const std::string&>())) return false;
            aPack.Sha256 = sha->get<std::string>();
            if (!ReadTree(aEntry, aPack)) return false;

            aPack.Description  = Text(aEntry, "description", kMaxDescriptionBytes);
            aPack.Type         = KeyOf(kTypes, Text(aEntry, "type", kMaxTagBytes)).Id;
            aPack.Language     = KeyOf(kLanguages, Text(aEntry, "language", kMaxTagBytes)).Id;
            aPack.MinAddon     = Text(aEntry, "min_addon", kMaxVersionBytes);
            aPack.ExportFormat = static_cast<int>(Number(aEntry, "export_format", 1000000));
            aPack.Added        = Date(aEntry, "added");
            aPack.Updated      = Date(aEntry, "updated");
            aPack.Official          = Flag(aEntry, "official");
            aPack.MachineTranslated = Flag(aEntry, "machine_translated");
            aPack.NeedsAdvanced     = Flag(aEntry, "needs_advanced");
            if (const json* tags = Field(aEntry, "tags"); tags && tags->is_array())
                for (const json& t : *tags)
                {
                    if (aPack.Tags.size() >= kMaxTags) break;
                    std::string tag = t.is_string() ? PackMark::CleanText(t.get_ref<const std::string&>(), kMaxTagBytes) : std::string();
                    if (!tag.empty()) aPack.Tags.push_back(std::move(tag));
                }
            if (const json* maps = Field(aEntry, "maps"); maps && maps->is_array())
                for (const json& m : *maps)
                {
                    if (aPack.Maps.size() >= kMaxMaps) break;
                    if (!m.is_object()) continue;
                    const uint32_t id = static_cast<uint32_t>(Number(m, "id", 0xFFFFFFFFu));
                    if (id != 0) aPack.Maps.push_back({id, Text(m, "name", kMaxMapNameBytes)});
                }
            return true;
        }

        // The downloads by pack id. Anything wrong: that count, or all of them, is 0.
        std::unordered_map<std::string, size_t> ReadDownloads(const std::string& aRatings)
        {
            std::unordered_map<std::string, size_t> out;
            if (aRatings.empty() || aRatings.size() > kMaxListBytes) return out;
            const json j = json::parse(aRatings, nullptr, false);
            if (!j.is_object() || Number(j, "format", 1000000) != kListFormat) return out;
            const json* packs = Field(j, "packs");
            if (!packs || !packs->is_object()) return out;
            for (const auto& p : packs->items())
                if (p.value().is_object())
                    out[p.key()] = static_cast<size_t>(Number(p.value(), "downloads", 1000000000));
            return out;
        }

        List Failed(const char* aError)
        {
            List l;
            l.Error = aError;
            return l;
        }

        // "2026.12.26.0130": four numbers. False for anything else.
        bool ParseVersion(const std::string& aText, std::array<int, 4>& aOut)
        {
            size_t part = 0, digits = 0;
            aOut = {};
            for (const char c : aText)
            {
                if (c == '.')
                {
                    if (digits == 0 || ++part >= aOut.size()) return false;
                    digits = 0;
                }
                else if (c >= '0' && c <= '9' && ++digits <= 9) aOut[part] = aOut[part] * 10 + (c - '0');
                else return false;
            }
            return part == aOut.size() - 1 && digits > 0;
        }
    }

    List ReadList(const std::string& aPacks, const std::string& aRatings)
    {
        try
        {
            if (aPacks.size() > kMaxListBytes) return Failed(TR("The list couldn't be read."));
            const json j = json::parse(aPacks, nullptr, false);
            const json* format = j.is_object() ? Field(j, "format") : nullptr;
            const json* packs  = j.is_object() ? Field(j, "packs") : nullptr;
            if (!format || !format->is_number_unsigned() || format->get<uint64_t>() == 0) return Failed(TR("The list couldn't be read."));
            if (format->get<uint64_t>() > kListFormat)
                return Failed(TR("The list needs a newer version of the addon. Update the addon to see it."));
            if (!packs || !packs->is_array()) return Failed(TR("The list couldn't be read."));

            const auto downloads = ReadDownloads(aRatings);
            List l;
            l.Updated = Date(j, "updated");
            std::unordered_set<std::string> ids;
            for (const json& entry : *packs)
            {
                Pack p;
                if (l.Packs.size() >= kMaxPacks || !ReadPack(entry, p) || !ids.insert(p.Id).second)
                {
                    l.LeftOut++;
                    continue;
                }
                const auto d = downloads.find(p.Id);
                if (d != downloads.end()) p.Downloads = d->second;
                l.Packs.push_back(std::move(p));
            }
            return l;
        }
        catch (const std::exception&) // out of memory, or a case the checks above missed
        {
            return Failed(TR("The list couldn't be read."));
        }
    }

    const std::vector<std::string>& TypeKeys()
    {
        static const std::vector<std::string> s_Keys = IdsOf(kTypes);
        return s_Keys;
    }

    const std::vector<std::string>& LanguageKeys()
    {
        static const std::vector<std::string> s_Keys = IdsOf(kLanguages);
        return s_Keys;
    }

    const char* TypeName(const std::string& aKey) { return KeyOf(kTypes, aKey).Name; }
    const char* LanguageName(const std::string& aKey) { return KeyOf(kLanguages, aKey).Name; }

    bool NeedsNewerAddon(const Pack& aPack, const std::string& aVersion)
    {
        if (aPack.ExportFormat > MacroTree::kFormatVersion) return true;
        std::array<int, 4> needs{}, have{};
        return ParseVersion(aPack.MinAddon, needs) && ParseVersion(aVersion, have) && needs > have;
    }

    std::string FileUrl(const std::string& aId, int aVersion)
    {
        if (!PackMark::ValidId(aId) || !PackMark::ValidVersion(aVersion)) return {};
        return std::string(kRepository) + "/releases/download/" + aId + "-v" + std::to_string(aVersion) + "/" + aId + ".json";
    }

    std::string ReportUrl(const std::string& aId)
    {
        if (!PackMark::ValidId(aId)) return {};
        return std::string(kRepository) + "/issues/new?template=report-a-pack.yml&pack=" + aId;
    }
}
