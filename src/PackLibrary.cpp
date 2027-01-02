// SPDX-License-Identifier: LGPL-3.0-only
#include "PackLibrary.h"

#include <algorithm>
#include <array>
#include <charconv>
#include <cstdio>
#include <iterator>
#include <string_view>
#include <system_error>
#include <unordered_map>
#include <unordered_set>
#include <utility>

#include <nlohmann/json.hpp>

#include "LibraryOrder.h"
#include "Localization.h"
#include "PackMark.h"
#include "Search.h"
#include "Sha256.h"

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
            {"pt-br", TX("Portuguese (Brazil)")},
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

        // A number from 1 to 5, else 0.
        double Stars(const json& aObject, const char* aKey)
        {
            const json* j = Field(aObject, aKey);
            if (!j || !j->is_number()) return 0.0;
            const double n = j->get<double>();
            return n >= 1.0 && n <= 5.0 ? n : 0.0;
        }

        struct Numbers
        {
            size_t Downloads = 0, Votes = 0, Comments = 0;
            double Average = 0.0, Score = 0.0;
        };

        // The numbers by pack id. Anything wrong: that count, or all of them, is 0. A rating counts whole or
        // not at all.
        std::unordered_map<std::string, Numbers> ReadNumbers(const std::string& aRatings)
        {
            std::unordered_map<std::string, Numbers> out;
            if (aRatings.empty() || aRatings.size() > kMaxListBytes) return out;
            const json j = json::parse(aRatings, nullptr, false);
            if (!j.is_object() || Number(j, "format", 1000000) != kListFormat) return out;
            const json* packs = Field(j, "packs");
            if (!packs || !packs->is_object()) return out;
            for (const auto& p : packs->items())
            {
                if (!p.value().is_object()) continue;
                constexpr uint64_t kMost = 1000000000;
                Numbers n;
                n.Downloads = static_cast<size_t>(Number(p.value(), "downloads", kMost));
                const size_t votes    = static_cast<size_t>(Number(p.value(), "votes", kMost));
                const json*  comments = Field(p.value(), "comments");
                const double average  = Stars(p.value(), "average"), score = Stars(p.value(), "score");
                const bool   whole    = comments && comments->is_number_unsigned() && comments->get<uint64_t>() <= votes;
                if (votes > 0 && average > 0.0 && score > 0.0 && whole)
                {
                    n.Votes    = votes;
                    n.Comments = static_cast<size_t>(comments->get<uint64_t>());
                    n.Average  = average;
                    n.Score    = score;
                }
                out[p.key()] = n;
            }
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

            const auto numbers = ReadNumbers(aRatings);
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
                if (const auto n = numbers.find(p.Id); n != numbers.end())
                {
                    p.Downloads = n->second.Downloads;
                    p.Votes     = n->second.Votes;
                    p.Comments  = n->second.Comments;
                    p.Average   = n->second.Average;
                    p.Score     = n->second.Score;
                }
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

    std::string RateUrl(const std::string& aId, int aStars)
    {
        if (!PackMark::ValidId(aId) || aStars < 1 || aStars > 5) return {};
        return std::string(kRepository) + "/issues/new?template=rate-a-pack.yml&pack=" + aId + "&rating=" + std::to_string(aStars);
    }

    std::string CommentsUrl(const std::string& aId)
    {
        if (!PackMark::ValidId(aId)) return {};
        constexpr size_t kMaxLabel = 50; // GitHub's: the library cuts the label the same way (scripts/ratings.py)
        const std::string prefix = "rated:";
        return std::string(kRepository) + "/issues?q=is%3Aissue+label%3A%22rated%3A" + aId.substr(0, kMaxLabel - prefix.size()) + "%22";
    }

    // --- A downloaded pack ---

    namespace
    {
        constexpr MacroTree::ESection kSections[] = {MacroTree::ESection::Library, MacroTree::ESection::Chains,
                                                     MacroTree::ESection::Scheduled};

        // An export, not a library, with the right mark or none.
        bool IsExportOf(const std::string& aText, const std::string& aId, int aVersion)
        {
            const json j = json::parse(aText, nullptr, false);
            if (!j.is_object()) return false;
            const json* kind = Field(j, "kind");
            if (!kind || *kind != "export") return false;
            const json* pack = Field(j, "pack");
            if (!pack) return true;
            const auto mark = PackMark::FromJson(*pack);
            return mark && mark->Id == aId && mark->Version == aVersion;
        }

        // At most one item at the top of each section, a plain folder, and at least one in all.
        // Schedule chains aren't taken yet (docs/design.md, "Schedule chains", "Packs, later").
        bool HasPackShape(const MacroTree::Tree& aItems)
        {
            if (!aItems.ScheduleChains().Children.empty()) return false;
            size_t folders = 0;
            for (const MacroTree::ESection section : kSections)
            {
                const auto& items = aItems.Top(section).Children;
                if (items.empty()) continue;
                if (items.size() > 1 || !items[0]->IsFolder() || items[0]->IsChain()) return false;
                folders++;
            }
            return folders > 0;
        }
    }

    const MacroTree::Node* TopFolder(const Exchange::Package& aPack, MacroTree::ESection aSection)
    {
        const auto& items = aPack.Items.Top(aSection).Children;
        return !items.empty() && items[0]->IsFolder() && !items[0]->IsChain() ? items[0].get() : nullptr;
    }

    std::string CheckFile(const std::string& aText, const std::string& aId, int aVersion, size_t aSize,
                          const std::string& aSha256, Exchange::Package& aOut)
    {
        aOut = {};
        if ((aSize != 0 || !aSha256.empty()) && (aText.size() != aSize || Sha256::Hex(aText) != aSha256))
            return TR("The file isn't the one in the list. Click Check for updates and try again.");
        if (aText.size() <= kMaxPackBytes && IsExportOf(aText, aId, aVersion))
        {
            Exchange::Package read = Exchange::FromJsonText(aText);
            if (read.Ok() && !read.Items.FromNewerVersion() && HasPackShape(read.Items))
            {
                aOut = std::move(read);
                return {};
            }
        }
        return TR("The file isn't a pack this version can read.");
    }

    Exchange::Package ForImport(PackagePtr aNewest, const Pack& aPack)
    {
        Exchange::Package out;
        if (!aNewest)
        {
            out.Error = TR("The file isn't a pack this version can read.");
            return out;
        }
        // Made as a plain Package by PackFetch: taken over instead of copied, a big pack is a long walk.
        out        = std::move(*std::const_pointer_cast<Exchange::Package>(aNewest));
        out.Kind   = Exchange::ESource::PackLibrary;
        out.Source = aPack.Name;
        const auto mark = std::make_shared<const PackMark::Mark>(PackMark::Mark{aPack.Id, aPack.Version, aPack.Name, aPack.Author});
        for (const MacroTree::ESection section : kSections)
            for (const auto& item : out.Items.Top(section).Children)
                if (item->IsFolder() && !item->IsChain()) item->Pack = mark;
        return out;
    }

    // --- Search, filters and order ---

    // The search itself: what Index keeps is private to it and to this.
    struct Finder
    {
        using Part  = Index::Part;
        using Texts = Index::Texts;
        using Words = std::vector<std::string>;

        static constexpr char kJoin = '\x1f';

        static void Add(Texts& aTexts, EWhy aKind, size_t aSource, const std::string& aText)
        {
            if (aText.empty()) return;
            aTexts.Parts.push_back({aKind, static_cast<uint32_t>(aTexts.All.size()), static_cast<uint32_t>(aSource)});
            aTexts.All += Search::Fold(aText);
            aTexts.All += kJoin;
        }

        static void AddShown(Texts& aTexts, EWhy aKind, const std::string& aText)
        {
            Add(aTexts, aKind, aTexts.Shown.size(), aText);
            aTexts.Shown.push_back(aText);
        }

        // Which part of aTexts a place in All is in.
        static size_t PartAt(const Texts& aTexts, size_t aAt)
        {
            const auto next = std::upper_bound(aTexts.Parts.begin(), aTexts.Parts.end(), aAt,
                                               [](size_t aPlace, const Part& aPart) { return aPlace < aPart.From; });
            return static_cast<size_t>(next - aTexts.Parts.begin()) - 1;
        }

        // The first part that has all the words, or npos.
        static size_t FirstWith(const Texts& aTexts, const Words& aWords)
        {
            for (size_t at = aTexts.All.find(aWords[0]); at != std::string::npos;)
            {
                const size_t part = PartAt(aTexts, at);
                const size_t from = aTexts.Parts[part].From;
                const size_t end  = part + 1 < aTexts.Parts.size() ? aTexts.Parts[part + 1].From : aTexts.All.size();
                // Only this text: a search to the end of All for each text would take seconds in a long pack.
                const std::string_view text = std::string_view(aTexts.All).substr(from, end - from);
                const bool all = std::all_of(aWords.begin() + 1, aWords.end(),
                                             [text](const std::string& w) { return text.find(w) != std::string_view::npos; });
                if (all) return part;
                at = aTexts.All.find(aWords[0], end);
            }
            return std::string::npos;
        }

        struct Place
        {
            bool   Found = false;
            bool   Local = false;
            size_t Part = 0;
            EWhy   Kind = EWhy::Description;

            // The best reasons first; the addon's own language before the pack's.
            bool operator<(const Place& aOther) const
            {
                if (Kind != aOther.Kind) return Kind < aOther.Kind;
                if (Local != aOther.Local) return Local;
                return Part < aOther.Part;
            }
            bool operator==(const Place& aOther) const { return Local == aOther.Local && Part == aOther.Part; }
        };

        static Place Where(const Index::Entry& aEntry, const Words& aWords)
        {
            Place best;
            for (const bool local : {true, false})
            {
                const Texts& texts = local ? aEntry.Local : aEntry.Own;
                const size_t part = FirstWith(texts, aWords);
                if (part == std::string::npos) continue;
                const Place p{true, local, part, texts.Parts[part].Kind};
                if (!best.Found || p < best) best = p;
            }
            return best;
        }

        static const std::string& Shown(const Pack& aPack, const Index::Entry& aEntry, const Place& aPlace)
        {
            const Texts& texts = aPlace.Local ? aEntry.Local : aEntry.Own;
            const size_t source = texts.Parts[aPlace.Part].Source;
            // A place the pack doesn't have: the index was built from another list.
            static const std::string s_None;
            if (aPlace.Local || aPlace.Kind == EWhy::Type) return source < texts.Shown.size() ? texts.Shown[source] : s_None;
            switch (aPlace.Kind)
            {
            case EWhy::Map:    return source < aPack.Maps.size() ? aPack.Maps[source].Name : s_None;
            case EWhy::Chain:
            case EWhy::Macro:
            case EWhy::Folder: return source < aPack.Names.size() ? aPack.Names[source].Text : s_None;
            case EWhy::Tag:    return source < aPack.Tags.size() ? aPack.Tags[source] : s_None;
            case EWhy::Author: return aPack.Author;
            default:           return aPack.Description;
            }
        }

        static Words WordsOf(const std::string& aQuery)
        {
            // Cleaned like the list's own texts: every kind of white space is one ' ' between words.
            const std::string folded = Search::Fold(PackMark::CleanText(aQuery, aQuery.size()));
            Words out;
            for (size_t at = 0; at < folded.size();)
            {
                const size_t end = std::min(folded.find(' ', at), folded.size());
                if (end > at) out.push_back(folded.substr(at, end - at));
                at = end + 1;
            }
            return out;
        }

        // Whether every word is somewhere in the pack, and where, unless it's in the name.
        static bool Matches(const Pack& aPack, const Index::Entry& aEntry, const Words& aWords, std::vector<Why>& aReasons)
        {
            Words left;
            for (const std::string& w : aWords)
                if (aEntry.Name.find(w) == std::string::npos) left.push_back(w);
            if (left.empty()) return true;

            std::vector<Place> places;
            const Place together = Where(aEntry, left);
            if (together.Found) places.push_back(together);
            else if (left.size() == 1) return false;
            else
                for (const std::string& w : left)
                {
                    const Place p = Where(aEntry, {w});
                    if (!p.Found) return false;
                    places.push_back(p);
                }
            std::sort(places.begin(), places.end());
            places.erase(std::unique(places.begin(), places.end()), places.end());
            if (places.size() > kMaxReasons) places.resize(kMaxReasons);
            for (const Place& p : places) aReasons.push_back({p.Kind, Shown(aPack, aEntry, p)});
            return true;
        }

        static void Build(Index& aIndex, const List& aList)
        {
            std::vector<Index::Entry> entries(aList.Packs.size());
            for (size_t i = 0; i < entries.size(); i++)
            {
                const Pack& p = aList.Packs[i];
                Texts& own = entries[i].Own;
                entries[i].Name = Search::Fold(p.Name); // also its key for the A-Z order (LibraryOrder::Key)
                for (size_t m = 0; m < p.Maps.size(); m++) Add(own, EWhy::Map, m, p.Maps[m].Name);
                constexpr std::pair<EKind, EWhy> kKinds[] = {
                    {EKind::Chain, EWhy::Chain}, {EKind::Macro, EWhy::Macro}, {EKind::Folder, EWhy::Folder}};
                for (const auto& kind : kKinds)
                    for (size_t n = 0; n < p.Names.size(); n++)
                        if (p.Names[n].Kind == kind.first) Add(own, kind.second, n, p.Names[n].Text);
                for (size_t t = 0; t < p.Tags.size(); t++) Add(own, EWhy::Tag, t, p.Tags[t]);
                Add(own, EWhy::Author, 0, p.Author);
                AddShown(own, EWhy::Type, TypeName(p.Type));
                Add(own, EWhy::Description, 0, p.Description);
            }
            std::vector<size_t> order(entries.size());
            for (size_t i = 0; i < order.size(); i++) order[i] = i;
            std::stable_sort(order.begin(), order.end(), [&](size_t a, size_t b)
                             { return LibraryOrder::CompareKeys(entries[a].Name, entries[b].Name) < 0; });
            for (size_t i = 0; i < order.size(); i++) entries[order[i]].Rank = i;
            aIndex.m_Entries = std::move(entries);
        }

        static void SetLocal(Index& aIndex, const List& aList, const LocalMaps& aMaps)
        {
            if (aIndex.m_Entries.size() != aList.Packs.size()) return;
            for (size_t i = 0; i < aList.Packs.size(); i++)
            {
                const Pack& p = aList.Packs[i];
                Texts local;
                for (const MapRef& m : p.Maps)
                {
                    const auto name = aMaps.find(m.Id);
                    if (name != aMaps.end() && name->second != m.Name) AddShown(local, EWhy::Map, name->second);
                }
                const char* english = TypeName(p.Type);
                const std::string type = Localization::Lookup(english);
                if (type != english) AddShown(local, EWhy::Type, type);
                aIndex.m_Entries[i].Local = std::move(local);
            }
        }

        static std::vector<Row> Run(const List& aList, const Index& aIndex, const Filter& aFilter)
        {
            std::vector<Row> rows;
            if (aIndex.m_Entries.size() != aList.Packs.size()) return rows;
            const Words words = WordsOf(aFilter.Query);
            for (size_t i = 0; i < aList.Packs.size(); i++)
            {
                const Pack& p = aList.Packs[i];
                if (!aFilter.Type.empty() && p.Type != aFilter.Type) continue;
                if (!aFilter.Language.empty() && p.Language != aFilter.Language) continue;
                if (aFilter.Mine && aFilter.Mine->count(p.Id) == 0) continue;
                if (aFilter.NotMine && aFilter.NotMine->count(p.Id) != 0) continue;
                if (aFilter.MapId != 0 && std::none_of(p.Maps.begin(), p.Maps.end(),
                                                       [&](const MapRef& m) { return m.Id == aFilter.MapId; }))
                    continue;
                Row row;
                row.Pack = i;
                if (Matches(p, aIndex.m_Entries[i], words, row.Reasons)) rows.push_back(std::move(row));
            }

            const auto newer = [&](const Pack& aPack)
            {
                if (!aFilter.Mine) return false;
                const auto mine = aFilter.Mine->find(aPack.Id);
                return mine != aFilter.Mine->end() && aPack.Version > mine->second;
            };
            std::sort(rows.begin(), rows.end(), [&](const Row& aA, const Row& aB)
            {
                const Pack& a = aList.Packs[aA.Pack];
                const Pack& b = aList.Packs[aB.Pack];
                if (newer(a) != newer(b)) return newer(a);
                if (aFilter.Sort == ESort::Downloads && a.Downloads != b.Downloads) return a.Downloads > b.Downloads;
                if (aFilter.Sort == ESort::Newest && a.Added != b.Added) return a.Added > b.Added;
                if (aFilter.Sort == ESort::Best && a.Score != b.Score) return a.Score > b.Score;
                return aIndex.m_Entries[aA.Pack].Rank < aIndex.m_Entries[aB.Pack].Rank;
            });
            return rows;
        }
    };

    void Index::Build(const List& aList) { Finder::Build(*this, aList); }
    void Index::SetLocal(const List& aList, const LocalMaps& aMaps) { Finder::SetLocal(*this, aList, aMaps); }
    std::vector<Row> Find(const List& aList, const Index& aIndex, const Filter& aFilter) { return Finder::Run(aList, aIndex, aFilter); }

    bool IsNew(const Pack& aPack, std::time_t aNow)
    {
        constexpr std::time_t kNewFor = 30 * 24 * 60 * 60;
        return aPack.Added != 0 && aNow - aPack.Added <= kNewFor;
    }

    // --- A pack's names as a tree ---

    std::vector<char> OpenAtFirst(const std::vector<Name>& aNames)
    {
        std::vector<char> open(aNames.size(), 0);
        for (size_t i = 0; i < aNames.size(); i++)
            if (aNames[i].Level == 0 && aNames[i].Kind != EKind::Macro) open[i] = 1;
        const auto chain = std::find_if(aNames.begin(), aNames.end(), [](const Name& n) { return n.Kind == EKind::Chain; });
        if (chain == aNames.end()) return open;
        // Back from the chain: the nearest name of each lower level is the folder it's in.
        int level = chain->Level + 1;
        for (size_t i = static_cast<size_t>(chain - aNames.begin()) + 1; i-- > 0 && level > 0;)
            if (aNames[i].Level < level)
            {
                open[i] = 1;
                level   = aNames[i].Level;
            }
        return open;
    }

    std::vector<NameRow> NameRows(const std::vector<Name>& aNames, const std::vector<char>& aOpen)
    {
        std::vector<NameRow> out;
        auto section = MacroTree::ESection::Library;
        int  closed  = -1; // the level of the closed folder we're in, or -1
        for (size_t i = 0; i < aNames.size(); i++)
        {
            const Name& n = aNames[i];
            if (closed >= 0 && n.Level > closed && n.Section == section) continue;
            closed = -1;
            if (n.Section != section)
            {
                section = n.Section;
                out.push_back({i, true});
            }
            out.push_back({i, false});
            if (n.Kind != EKind::Macro && (i >= aOpen.size() || aOpen[i] == 0)) closed = n.Level;
        }
        return out;
    }

    // --- What the window remembers ---

    namespace
    {
        struct SortKey { ESort Sort; const char* Id; };
        constexpr SortKey kSorts[] = {{ESort::Downloads, "downloads"}, {ESort::Newest, "newest"}, {ESort::Name, "name"}, {ESort::Best, "best"}};

        bool IsOneOf(const std::vector<std::string>& aKeys, const std::string& aKey)
        {
            return std::find(aKeys.begin(), aKeys.end(), aKey) != aKeys.end();
        }

        const std::string* TextOf(const json& aObject, const char* aKey)
        {
            const json* j = Field(aObject, aKey);
            return j ? j->get_ptr<const std::string*>() : nullptr;
        }
    }

    namespace
    {
        // An item's id as macros.json has it: hexadecimal. 0 when it isn't one.
        uint64_t ItemId(const std::string& aText)
        {
            uint64_t id = 0;
            const char* end = aText.data() + aText.size();
            const auto read = std::from_chars(aText.data(), end, id, 16);
            return aText.size() <= 16 && read.ec == std::errc() && read.ptr == end ? id : 0;
        }

        std::string ItemIdText(uint64_t aId)
        {
            char text[17];
            std::snprintf(text, sizeof(text), "%016llx", static_cast<unsigned long long>(aId));
            return text;
        }
    }

    void ConnectAgain(Settings& aSettings, uint64_t aFolder, const std::string& aPack)
    {
        auto& all = aSettings.NotConnected;
        all.erase(std::remove_if(all.begin(), all.end(), [&](const Settings::Folder& f) { return f.Id == aFolder && f.Pack == aPack; }), all.end());
    }

    void DontConnect(Settings& aSettings, uint64_t aFolder, const std::string& aPack)
    {
        ConnectAgain(aSettings, aFolder, aPack);
        auto& all = aSettings.NotConnected;
        all.push_back({aFolder, aPack});
        if (all.size() > kMaxNotConnected) all.erase(all.begin(), all.end() - static_cast<std::ptrdiff_t>(kMaxNotConnected));
    }

    bool IsNotConnected(const Settings& aSettings, uint64_t aFolder, const std::string& aPack)
    {
        const auto& all = aSettings.NotConnected;
        return std::any_of(all.begin(), all.end(), [&](const Settings::Folder& f) { return f.Id == aFolder && f.Pack == aPack; });
    }

    void ForgetGoneFolders(Settings& aSettings, const MacroTree::Tree& aTree)
    {
        auto& all = aSettings.NotConnected;
        all.erase(std::remove_if(all.begin(), all.end(), [&](const Settings::Folder& f)
        {
            const MacroTree::Node* n = aTree.Find(f.Id);
            return !n || !n->IsFolder();
        }), all.end());
    }

    bool SetMyRating(Settings& aSettings, const std::string& aPack, int aStars)
    {
        if (!PackMark::ValidId(aPack) || aStars < 1 || aStars > 5) return false;
        const auto mine = aSettings.MyRatings.find(aPack);
        if (mine == aSettings.MyRatings.end() && aSettings.MyRatings.size() >= kMaxMyRatings) return false;
        aSettings.MyRatings[aPack] = aStars;
        return true;
    }

    Settings SettingsFromJson(const json& aSettings)
    {
        Settings out;
        const json* saved = aSettings.is_object() ? Field(aSettings, kSetting) : nullptr;
        if (!saved || !saved->is_object()) return out;
        if (const std::string* type = TextOf(*saved, "type"); type && IsOneOf(TypeKeys(), *type)) out.Type = *type;
        if (const std::string* lang = TextOf(*saved, "language"); lang && (lang->empty() || IsOneOf(LanguageKeys(), *lang)))
            out.Language = *lang;
        if (const std::string* sort = TextOf(*saved, "sort"))
            for (const SortKey& s : kSorts)
                if (*sort == s.Id) out.Sort = s.Sort;
        if (const json* folders = Field(*saved, "not_connected"); folders && folders->is_array())
            for (const json& f : *folders)
            {
                if (out.NotConnected.size() >= kMaxNotConnected) break;
                const std::string* folder = f.is_object() ? TextOf(f, "folder") : nullptr;
                const std::string* pack   = f.is_object() ? TextOf(f, "pack") : nullptr;
                const uint64_t id = folder ? ItemId(*folder) : 0;
                if (id != 0 && pack && PackMark::ValidId(*pack)) DontConnect(out, id, *pack);
            }
        if (const json* mine = Field(*saved, "my_ratings"); mine && mine->is_object())
            for (const auto& r : mine->items()) SetMyRating(out, r.key(), static_cast<int>(Number(*mine, r.key().c_str(), 5)));
        return out;
    }

    json ToJson(const Settings& aSettings)
    {
        json j = {{"type", aSettings.Type}};
        if (aSettings.Language) j["language"] = *aSettings.Language;
        for (const SortKey& s : kSorts)
            if (aSettings.Sort == s.Sort) j["sort"] = s.Id;
        for (const Settings::Folder& f : aSettings.NotConnected) j["not_connected"].push_back({{"folder", ItemIdText(f.Id)}, {"pack", f.Pack}});
        for (const auto& r : aSettings.MyRatings) j["my_ratings"][r.first] = static_cast<unsigned>(r.second); // read back as such
        return j;
    }

    std::string LanguageFor(const std::optional<std::string>& aChosen, const std::string& aAddonLanguage)
    {
        if (aChosen) return *aChosen;
        for (const std::string& id : {aAddonLanguage, aAddonLanguage.substr(0, aAddonLanguage.find('-'))})
            if (id != "other" && IsOneOf(LanguageKeys(), id)) return id;
        return "en";
    }

    // --- The packs the player has ---

    namespace
    {
        void AddOwned(const MacroTree::Node& aFolder, Owned& aOut)
        {
            for (const auto& child : aFolder.Children)
            {
                if (!child->IsFolder() || child->IsChain()) continue;
                if (child->Pack)
                {
                    const auto added = aOut.try_emplace(child->Pack->Id, OwnedPack{child->Id, child->Pack->Version,
                                                                                   child->Pack->Name, child->Pack->Author});
                    OwnedPack& p = added.first->second;
                    p.Version = std::min(p.Version, child->Pack->Version);
                }
                AddOwned(*child, aOut);
            }
        }
    }

    Owned OwnedIn(const MacroTree::Tree& aTree)
    {
        Owned out;
        for (const MacroTree::ESection section : kSections) AddOwned(aTree.Top(section), out);
        return out;
    }

    std::map<std::string, int> VersionsOf(const Owned& aOwned)
    {
        std::map<std::string, int> out;
        for (const auto& p : aOwned) out.emplace(p.first, p.second.Version);
        return out;
    }

    std::vector<std::string> NotListed(const List& aList, const Owned& aOwned, const std::string& aQuery)
    {
        std::unordered_set<std::string_view> listed;
        for (const Pack& p : aList.Packs) listed.insert(p.Id);
        const auto words = Finder::WordsOf(aQuery);
        std::vector<std::string> out;
        for (const auto& p : aOwned)
        {
            if (listed.count(p.first) != 0) continue;
            const std::string text = Search::Fold(p.second.Name + '\n' + p.second.Author + '\n' + p.first);
            if (std::all_of(words.begin(), words.end(), [&](const std::string& w) { return text.find(w) != std::string::npos; }))
                out.push_back(p.first);
        }
        return out;
    }
}
