// SPDX-License-Identifier: LGPL-3.0-only
#include "MacroTree.h"
#include "FolderColours.h"

#include "ChatLine.h"
#include "Cooldown.h"
#include "Localization.h"
#include "Version.h"

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <ctime>
#include <iterator>
#include <random>
#include <map>
#include <set>

#include <nlohmann/json.hpp>

using nlohmann::json;

namespace MacroTree
{
    namespace
    {
        struct ChannelInfo { const char* Key; const char* Label; };

        constexpr ChannelInfo kChannels[] = {
            {"current", TX("Current channel")},
            {"emote",   TX("Emote")},
            {"say",     TX("Say")},
            {"map",     TX("Map")},
            {"party",   TX("Party")},
            {"squad",   TX("Squad")},
            {"team",    TX("Team")},
            {"reply",   TX("Reply")},
            {"whisper", TX("Whisper")},
            {"guild",   TX("Guild")},
            {"guild1",  TX("Guild 1")},
            {"guild2",  TX("Guild 2")},
            {"guild3",  TX("Guild 3")},
            {"guild4",  TX("Guild 4")},
            {"guild5",  TX("Guild 5")},
            {"guild6",  TX("Guild 6")},
        };
        static_assert(sizeof(kChannels) / sizeof(kChannels[0]) == static_cast<size_t>(EChannel::Count),
                      "kChannels must list every EChannel");

        // Guards against stack overflow on hostile or corrupt files. Far above kMaxFolderDepth.
        constexpr int kMaxParseDepth = 64;

        bool KnownChannel(const std::string& aKey)
        {
            for (const ChannelInfo& c : kChannels)
                if (aKey == c.Key) return true;
            return false;
        }

        std::string Lower(const std::string& s)
        {
            std::string out = s;
            for (char& c : out)
                if (static_cast<unsigned char>(c) < 0x80) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
            return out;
        }

        std::string IdToString(uint64_t aId)
        {
            char buf[17];
            std::snprintf(buf, sizeof(buf), "%016llx", static_cast<unsigned long long>(aId));
            return buf;
        }

        uint64_t IdFromString(const std::string& s)
        {
            if (s.empty() || s.size() > 16) return 0;
            uint64_t v = 0;
            for (char c : s)
            {
                int d;
                if (c >= '0' && c <= '9') d = c - '0';
                else if (c >= 'a' && c <= 'f') d = c - 'a' + 10;
                else if (c >= 'A' && c <= 'F') d = c - 'A' + 10;
                else return 0;
                v = (v << 4) | static_cast<uint64_t>(d);
            }
            return v;
        }

        const char* TypeWord(const Node& n) { return n.IsChain() ? "chain" : n.IsSeries() ? "schedule_chain" : n.IsFolder() ? "folder" : "macro"; }

        // The other trees' top nodes: ids nothing else may have.
        bool IsTopNodeId(uint64_t aId)
        {
            return aId == kChainsNodeId || aId == kScheduledNodeId || aId == kScheduleChainsNodeId;
        }

        // Why no stage more fits into aDest. Empty: it isn't a full schedule chain.
        std::string FullRefusal(const Node& aDest)
        {
            if (!aDest.IsSeries() || aDest.Children.size() < ScheduleChain::kMaxStages) return {};
            return Localization::Fmt(TR("A schedule chain can have at most %d stages."), static_cast<int>(ScheduleChain::kMaxStages));
        }

        Node* FindIn(const Node& aNode, uint64_t aId)
        {
            for (const auto& child : aNode.Children)
            {
                if (child->Id == aId) return child.get();
                if (Node* found = FindIn(*child, aId)) return found;
            }
            return nullptr;
        }

        size_t IndexInParent(const Node& aNode)
        {
            const auto& siblings = aNode.Parent->Children;
            for (size_t i = 0; i < siblings.size(); i++)
                if (siblings[i].get() == &aNode) return i;
            return siblings.size();
        }

        json ModesJson(uint8_t aModes)
        {
            json modes = json::array();
            if (aModes & GM_PvE) modes.push_back("pve");
            if (aModes & GM_WvW) modes.push_back("wvw");
            if (aModes & GM_PvP) modes.push_back("pvp");
            return modes;
        }

        // The fields each object of the format knows. Anything else is a newer version's, kept in
        // Extra and written back. A new one also goes into docs/macros.schema.json (SavedFields).
        constexpr const char* kTopKeys[]  = {"format", "saved_by", "kind", "root", "trash", "pinned", "chains", "scheduled",
                                             "schedule_chains", "pack"}; // read by an import (Exchange::FromJsonText)
        constexpr const char* kNodeKeys[] = {"type", "id", "name", "favourite", "colour", "pack", "expanded", "game_modes", "map_ids",
                                             "children", "lines", "link_file", "hotkey", "cooldown_sec", "note",
                                             "random_line", "chain_note", Schedule::kField, Sound::kField,
                                             ScheduleChain::kStartField, ScheduleChain::kStageField, ScheduleChain::kSameField};
        constexpr const char* kLineKeys[] = {"channel", "message", "whisper_to", "squad_broadcast"};
        constexpr const char* kRootKeys[] = {"children"}; // the "root" object itself
        constexpr const char* kChainsKeys[] = {"children", "trash"}; // the "chains" object itself
        constexpr const char* kScheduledKeys[] = {"children", "trash"}; // the "scheduled" object itself
        constexpr const char* kScheduleChainsKeys[] = {"children", "trash"}; // the "schedule_chains" object itself
        constexpr const char* kTrashKeys[] = {"item", "from_ids", "from_names", "from_index", "deleted_at"};

        // aKnown: one of the lists above, or Schedule::FieldsOf.
        template <typename Keys>
        bool IsKnown(const std::string& aKey, const Keys& aKnown)
        {
            for (const auto& k : aKnown)
                if (aKey == k) return true;
            return false;
        }

        // Writes back the fields kept from a newer version. A field this build writes itself wins.
        void MergeExtra(json& aOut, const Extra& aExtra)
        {
            if (!aExtra || !aExtra->is_object()) return;
            for (auto it = aExtra->begin(); it != aExtra->end(); ++it)
                if (!aOut.contains(it.key())) aOut[it.key()] = it.value(); // small: checked by SmallEnough
        }

        // Whether aValue nests at most kMaxExtraDepth deep, counting its values into aValues
        // (at most kMaxExtraValues). Without recursion: the value is untrusted.
        bool SmallEnough(const json& aValue, size_t& aValues)
        {
            std::vector<std::pair<const json*, int>> stack{{&aValue, 1}};
            while (!stack.empty())
            {
                const auto [v, depth] = stack.back();
                stack.pop_back();
                if (++aValues > kMaxExtraValues || depth > kMaxExtraDepth) return false;
                if (!v->is_structured()) continue;
                if (v->size() > kMaxExtraValues) return false;
                for (const json& c : *v) stack.push_back({&c, depth + 1});
            }
            return true;
        }

        // At most aMax bytes of UTF-8, never cut inside a character.
        std::string CutUtf8(std::string aText, size_t aMax)
        {
            if (aText.size() <= aMax) return aText;
            size_t cut = aMax;
            while (cut > 0 && (static_cast<unsigned char>(aText[cut]) & 0xC0) == 0x80) cut--;
            aText.resize(cut);
            return aText;
        }

        json NodeJson(const Node& n)
        {
            json j;
            j["type"] = TypeWord(n);
            j["id"]   = IdToString(n.Id);
            j["name"] = n.Name;
            if (n.Favourite) j["favourite"] = true;
            if (!n.Colour.empty()) j["colour"] = n.Colour;
            if (n.Pack && n.IsPlainFolder()) j["pack"] = PackMark::ToJson(*n.Pack);
            // Filters (folders and macros): left out when they don't limit anything.
            if (n.GameModes != GM_All) j["game_modes"] = ModesJson(n.GameModes);
            if (!n.MapIds.empty()) j["map_ids"] = n.MapIds;
            if (n.IsFolder())
            {
                // Not "note": the versions with chains but without this (up to 2026.12.17.1920) know that
                // name as a macro's, so they'd drop it from a chain and save without it. One they
                // don't know is kept (Extra).
                if (!n.IsPlainFolder() && !n.Note.empty()) j["chain_note"] = n.Note;
                if (n.IsSeries())
                {
                    if (json js = ScheduleChain::ToJson(n.Start); !js.is_null())
                    {
                        MergeExtra(js, n.Start.Extra);
                        j[ScheduleChain::kStartField] = std::move(js);
                    }
                    if (json js = Sound::ToJson(n.SeriesSound); !js.is_null()) j[Sound::kField] = std::move(js);
                }
                j["expanded"] = n.Expanded;
                json children = json::array();
                for (const auto& c : n.Children) children.push_back(NodeJson(*c));
                j["children"] = std::move(children);
            }
            else
            {
                json lines = json::array();
                for (const Line& l : n.Lines)
                {
                    const bool unknown = !l.UnknownChannel.empty();
                    json jl = {{"channel", unknown ? l.UnknownChannel : std::string(ChannelKey(l.Channel))},
                               {"message", l.Message}};
                    // A newer version's channel: keep what the line had, whatever it means there.
                    if (l.Channel == EChannel::Whisper || (unknown && !l.WhisperTo.empty())) jl["whisper_to"] = l.WhisperTo;
                    if (l.Channel == EChannel::Squad || (unknown && l.SquadBroadcast)) jl["squad_broadcast"] = l.SquadBroadcast;
                    MergeExtra(jl, l.Extra);
                    lines.push_back(std::move(jl));
                }
                // A stage with the message of the one before has none of its own.
                if (n.SameMessage) j[ScheduleChain::kSameField] = true;
                else j["lines"] = std::move(lines);
                if (!n.LinkFile.empty()) j["link_file"] = n.LinkFile;
                if (!n.Hotkey.Empty()) j["hotkey"] = Hotkey::ToString(n.Hotkey);
                if (n.CooldownSec > 0) j["cooldown_sec"] = n.CooldownSec;
                if (!n.Note.empty()) j["note"] = n.Note;
                if (n.RandomLine) j["random_line"] = true;
                if (json js = Schedule::ToJson(n.Schedule); !js.is_null()) // only scheduled macros have one
                {
                    MergeExtra(js, n.Schedule.Extra);
                    j[Schedule::kField] = std::move(js);
                }
                if (json js = ScheduleChain::ToJson(n.Stage); !js.is_null()) // only a stage has one
                {
                    MergeExtra(js, n.Stage.Extra);
                    j[ScheduleChain::kStageField] = std::move(js);
                }
            }
            MergeExtra(j, n.Extra);
            return j;
        }

        std::string StringField(const json& j, const char* aKey)
        {
            auto it = j.find(aKey);
            return it != j.end() && it->is_string() ? it->get<std::string>() : std::string();
        }

        struct Parser
        {
            std::set<uint64_t> SeenIds;
            std::vector<Node*>           NeedIdNodes; // given ids after parsing, so fresh ids can't collide
            std::vector<std::string>*    Warnings = nullptr;
            bool                         WarnedDepth = false;
            // The file's format. A later format that renames or changes a field reads the old
            // one here by this number ("format N" next to each such read), so every old file
            // still loads (tests/FormatTests.cpp keeps a saved file of each format).
            int                          Format = kFormatVersion;
            // The section being read. "chains": chains are allowed (and only there), a macro must be
            // in a chain, a folder can't be, and a macro there keeps no hotkey, cooldown or
            // favourite mark (docs/design.md, "Chained macros"). "scheduled": folders and macros as
            // in the library, but without those three, and a macro there can have a schedule.
            // "schedule_chains": as chains, with schedule chains and their stages.
            ESection                     Section = ESection::Library;
            bool                         WarnedChainHotkey = false;
            bool                         WarnedScheduledHotkey = false;
            bool                         WarnedStageHotkey = false;
            const Node*                  FullSeries = nullptr; // the last one with too many stages

            size_t                       Dropped = 0; // warnings past kMaxWarnings

            void Warn(std::string s)
            {
                if (!Warnings) return;
                if (Warnings->size() < kMaxWarnings) Warnings->push_back(std::move(s));
                else Dropped++;
            }

            // The fields of aObj this build doesn't know, within the kMaxExtra limits. aOwner names
            // the item in the warning when some are too big to keep (null: the file itself).
            template <typename Keys>
            Extra KeepExtra(const json& aObj, const Keys& aKnown, const std::string* aOwner)
            {
                json out = json::object();
                size_t values = 0;
                bool dropped = false;
                for (auto it = aObj.begin(); it != aObj.end(); ++it)
                {
                    if (IsKnown(it.key(), aKnown)) continue;
                    // Counted on its own first: a value too big to keep doesn't use up the budget
                    // of the small ones after it.
                    size_t mine = values;
                    if (out.size() >= kMaxExtraKeys || !SmallEnough(it.value(), mine)) { dropped = true; continue; }
                    values = mine;
                    out[it.key()] = it.value(); // checked first, so the copy is small and shallow
                }
                if (dropped)
                    Warn(aOwner ? Localization::Fmt(TR("\"%s\": some details from a newer version of the addon were too big to keep and were removed."),
                                                    aOwner->c_str())
                                : std::string(TR("Some details from a newer version of the addon were too big to keep and were removed.")));
                if (out.empty()) return nullptr;
                return std::make_shared<const json>(std::move(out));
            }

            // Parses the children of a folder json into aFolder. aLevel = aFolder's folder level.
            void ParseChildren(const json& aJson, Node& aFolder, int aLevel)
            {
                auto it = aJson.find("children");
                if (it == aJson.end() || !it->is_array()) return;
                for (const json& jc : *it) ParseNode(jc, aFolder, aLevel);
                MakeNamesUnique(aFolder);
            }

            // Parses one folder or macro json into a new last child of aFolder. aLevel = aFolder's
            // folder level. Reads jc in place: never copy untrusted json, because a json copy recurses
            // once per nesting level and a hostile file can nest it deep enough to overflow the stack.
            void ParseNode(const json& jc, Node& aFolder, int aLevel)
            {
                if (!jc.is_object()) { Warn(TR("Skipped an entry that isn't a folder or macro.")); return; }
                const std::string type = StringField(jc, "type");
                ENodeType t;
                bool chain = false, series = false;
                if (type == "folder") t = ENodeType::Folder;
                else if (type == "macro") t = ENodeType::Macro;
                else if (type == "chain") { t = ENodeType::Folder; chain = true; }
                else if (type == "schedule_chain") { t = ENodeType::Folder; series = true; }
                else { Warn(Localization::Fmt(TR("Skipped an entry of unknown type \"%s\"."), type.c_str())); return; }
                // Where each kind may be (docs/design.md, "Chained macros"). Only a hand-edited
                // file breaks these: such an entry is left out, with a warning.
                if (chain && Section != ESection::Chains) { Warn(TR("Skipped a chain outside the Chains section.")); return; }
                if (Section == ESection::Chains && aFolder.Chain && t == ENodeType::Folder)
                {
                    Warn(chain ? TR("Skipped a chain inside another chain.") : TR("Skipped a folder inside a chain."));
                    return;
                }
                if (Section == ESection::Chains && !aFolder.Chain && t == ENodeType::Macro)
                {
                    Warn(TR("Skipped a macro in the Chains section that isn't in a chain."));
                    return;
                }
                // The same for schedule chains (docs/design.md, "Schedule chains"), with a limit.
                if (series && Section != ESection::ScheduleChains)
                {
                    Warn(TR("Skipped a schedule chain outside the Schedule Chains section."));
                    return;
                }
                if (Section == ESection::ScheduleChains && aFolder.Series)
                {
                    if (t == ENodeType::Folder)
                    {
                        Warn(series ? TR("Skipped a schedule chain inside another one.") : TR("Skipped a folder inside a schedule chain."));
                        return;
                    }
                    if (aFolder.Children.size() >= ScheduleChain::kMaxStages)
                    {
                        if (FullSeries != &aFolder)
                            Warn(Localization::Fmt(TR("\"%s\" has more than %d stages. Only the first %d were kept."), aFolder.Name.c_str(),
                                                   static_cast<int>(ScheduleChain::kMaxStages), static_cast<int>(ScheduleChain::kMaxStages)));
                        FullSeries = &aFolder;
                        return;
                    }
                }
                else if (Section == ESection::ScheduleChains && t == ENodeType::Macro)
                {
                    Warn(TR("Skipped a macro in the Schedule Chains section that isn't in a schedule chain."));
                    return;
                }

                if (t == ENodeType::Folder && aLevel + 1 > kMaxParseDepth)
                {
                    Warn(TR("Skipped folders nested too deeply to read."));
                    return;
                }

                auto node = std::make_unique<Node>();
                node->Type   = t;
                node->Chain  = chain;
                node->Series = series;
                node->Parent = &aFolder;
                node->Name   = Tree::CleanName(StringField(jc, "name"));
                if (node->Name.empty()) node->Name = chain ? TR("New chain") : series ? TR("New schedule chain") : t == ENodeType::Folder ? TR("New folder") : TR("New macro");

                const uint64_t id = IdFromString(StringField(jc, "id"));
                // The reserved Examples id is kept only on a library folder (and only once, like
                // any id); the other trees' top nodes' ids never on an item.
                const bool allowed = id != 0 && !IsTopNodeId(id) &&
                                     (id != kReservedExamplesId || (t == ENodeType::Folder && Section == ESection::Library));
                if (allowed && SeenIds.insert(id).second) node->Id = id;
                else NeedIdNodes.push_back(node.get());

                if (t == ENodeType::Folder)
                {
                    if (aLevel + 1 > kMaxFolderDepth && !WarnedDepth)
                    {
                        Warn(Localization::Fmt(TR("Some folders are nested deeper than %d levels. They were kept, "
                                                  "but you can't add more folders inside them."), kMaxFolderDepth));
                        WarnedDepth = true;
                    }
                    // Not value(): it throws on a wrongly typed key. Missing or not a bool = open.
                    auto ex = jc.find("expanded");
                    node->Expanded = ex == jc.end() || !ex->is_boolean() || ex->get<bool>();
                    if (chain || series)
                    {
                        // Maybe someone else's: never sent, but drawn, so it's cleaned and capped.
                        bool cut = false;
                        node->Note = Tree::CleanNote(StringField(jc, "chain_note"), &cut);
                        if (cut)
                            Warn(Localization::Fmt(TR("Chain \"%s\": its note was longer than %zu bytes and was shortened."),
                                                   node->Name.c_str(), kMaxNoteLength));
                    }
                    ParseChildren(jc, *node, aLevel + 1);
                }
                else
                {
                    ParseMacro(jc, *node);
                }
                ParseFilter(jc, *node);
                node->Extra = KeepExtra(jc, kNodeKeys, &node->Name);
                // "favourite" (folders and macros): true or false; anything else is dropped.
                auto fav = jc.find("favourite");
                if (fav != jc.end())
                {
                    if (fav->is_boolean()) node->Favourite = fav->get<bool>();
                    else Warn(Localization::Fmt(TR("\"%s\": its favourite mark isn't true or false and was removed."),
                                                node->Name.c_str()));
                }
                // "colour" (folders; kept on macros too, for a newer version): a palette key.
                auto col = jc.find("colour");
                if (col != jc.end())
                {
                    if (col->is_string() && ValidColourKey(col->get<std::string>())) node->Colour = col->get<std::string>();
                    else Warn(Localization::Fmt(TR("\"%s\": its colour isn't valid and was removed."), node->Name.c_str()));
                }
                // "pack" (plain folders): dropped without a word anywhere else, or when it isn't valid. It
                // only tells where the folder came from.
                if (const auto pack = jc.find("pack"); pack != jc.end() && node->IsPlainFolder() && Section != ESection::ScheduleChains)
                    node->Pack = PackMark::FromJson(*pack);
                if (!CanBeFavourite(Section, *node)) node->Favourite = false; // only a hand-edited file has it there
                ParseSchedule(jc, *node);
                ParseSeries(jc, *node, aFolder.Children.empty());
                if (Section == ESection::Scheduled)
                {
                    // The same for a scheduled macro, but it may pick one line at random and be a favourite.
                    if (node->IsMacro() && !node->Hotkey.Empty() && !WarnedScheduledHotkey)
                    {
                        Warn(Localization::Fmt(TR("Macro \"%s\" is in the Scheduled section, so its hotkey was removed "
                                                  "(scheduled macros have no hotkeys)."),
                                               node->Name.c_str()));
                        WarnedScheduledHotkey = true;
                    }
                    if (node->IsMacro()) StripForScheduled(*node);
                }
                if (Section == ESection::Chains)
                {
                    // A chain's macro has no hotkey or cooldown (only a hand-edited file has them) and
                    // sends every line (a file from before 2026-12-22 can say "random_line").
                    if (node->IsMacro() && !node->Hotkey.Empty() && !WarnedChainHotkey)
                    {
                        Warn(Localization::Fmt(TR("Macro \"%s\" is in a chain, so its hotkey was removed (chains have no hotkeys)."),
                                               node->Name.c_str()));
                        WarnedChainHotkey = true;
                    }
                    if (node->IsMacro()) StripForChain(*node);
                }
                if (Section == ESection::ScheduleChains)
                {
                    if (node->IsMacro() && !node->Hotkey.Empty() && !WarnedStageHotkey)
                    {
                        Warn(Localization::Fmt(TR("Macro \"%s\" is in a schedule chain, so its hotkey was removed (schedule chains have no hotkeys)."),
                                               node->Name.c_str()));
                        WarnedStageHotkey = true;
                    }
                    if (node->IsMacro()) StripForSeries(*node);
                }
                aFolder.Children.push_back(std::move(node));
            }

            // "schedule": only a scheduled macro's. One that can't be read is taken off, and the macro
            // stays without a schedule; none at all is a macro whose schedule isn't set.
            void ParseSchedule(const json& j, Node& n)
            {
                const auto it = j.find(Schedule::kField);
                if (it == j.end()) return;
                if (Section != ESection::Scheduled || !n.IsMacro())
                {
                    Warn(Localization::Fmt(TR("\"%s\": its schedule was removed (only a macro in the Scheduled section can have one)."),
                                           n.Name.c_str()));
                    return;
                }
                bool problem = false, soundProblem = false;
                n.Schedule = Schedule::FromJson(*it, &problem, &soundProblem);
                if (problem)
                {
                    Warn(Localization::Fmt(TR("Macro \"%s\": its schedule isn't valid and was removed. Set it again in the library."),
                                           n.Name.c_str()));
                    return;
                }
                if (soundProblem)
                    Warn(Localization::Fmt(TR("Macro \"%s\": its sound isn't valid and was removed. It uses the one from the settings."),
                                           n.Name.c_str()));
                n.Schedule.Extra = KeepExtra(*it, Schedule::FieldsOf(n.Schedule.Kind), &n.Name);
            }

            // "start" and "sound" (a schedule chain's), "stage" and "same_message" (a stage's). What can't be
            // read is "not set", never a lost message, and a wrong start time never "no start time".
            // aFirst: the first stage of its chain, which has no stage before it.
            void ParseSeries(const json& j, Node& n, bool aFirst)
            {
                const bool stage = Section == ESection::ScheduleChains && n.IsMacro();
                const auto start = j.find(ScheduleChain::kStartField), sound = j.find(Sound::kField),
                           timer = j.find(ScheduleChain::kStageField), same = j.find(ScheduleChain::kSameField);
                if ((!n.IsSeries() && (start != j.end() || sound != j.end())) || (!stage && (timer != j.end() || same != j.end())))
                    Warn(Localization::Fmt(TR("\"%s\": its schedule chain settings were removed (only a schedule chain and its stages can have them)."),
                                           n.Name.c_str()));
                bool problem = false;
                if (n.IsSeries() && start != j.end())
                {
                    n.Start = ScheduleChain::StartFromJson(*start, problem);
                    if (problem)
                        Warn(Localization::Fmt(TR("Schedule chain \"%s\": its start time isn't valid and was removed. Set it again in the library."),
                                               n.Name.c_str()));
                    else n.Start.Extra = KeepExtra(*start, ScheduleChain::StartFields(n.Start.Kind), &n.Name);
                }
                if (n.IsSeries() && sound != j.end())
                {
                    n.SeriesSound = Sound::FromJson(*sound, problem = false);
                    if (problem)
                        Warn(Localization::Fmt(TR("Schedule chain \"%s\": its sound isn't valid and was removed. It uses the one from the settings."),
                                               n.Name.c_str()));
                }
                if (!stage) return;
                if (timer != j.end())
                {
                    n.Stage = ScheduleChain::StageFromJson(*timer, problem);
                    if (problem)
                        Warn(Localization::Fmt(TR("Stage \"%s\": its timer isn't valid and was removed. Set it again in the library."), n.Name.c_str()));
                    else n.Stage.Extra = KeepExtra(*timer, ScheduleChain::StageFields(), &n.Name);
                }
                if (same == j.end()) return;
                if (!same->is_boolean())
                    Warn(Localization::Fmt(TR("Stage \"%s\": its \"same message\" setting isn't true or false and was removed."), n.Name.c_str()));
                else if (same->get<bool>() && aFirst)
                    Warn(Localization::Fmt(TR("Stage \"%s\": it's the first stage, so it can't have the message of the stage before. It keeps its own lines."),
                                           n.Name.c_str()));
                else if (same->get<bool>())
                {
                    n.SameMessage = true;
                    n.Lines.clear(); // lines beside it aren't used (MessageOf)
                    n.RandomLine = false;
                    n.LinkFile.clear();
                }
            }

            // "game_modes" and "map_ids" (folders and macros). Missing = everywhere.
            void ParseFilter(const json& j, Node& n)
            {
                auto modes = j.find("game_modes");
                if (modes != j.end() && modes->is_array())
                {
                    uint8_t m = GM_None;
                    for (const json& jm : *modes)
                    {
                        if (!jm.is_string()) continue;
                        const std::string s = jm.get<std::string>();
                        if (s == "pve") m |= GM_PvE;
                        else if (s == "wvw") m |= GM_WvW;
                        else if (s == "pvp") m |= GM_PvP;
                    }
                    n.GameModes = m == GM_None ? static_cast<uint8_t>(GM_All) : m;
                }
                // At most kMaxMapIds, as in the editor (SEC-033): every frame walks these lists for
                // each item inside a folder, so a file must not bring a huge one.
                auto maps = j.find("map_ids");
                if (maps != j.end() && maps->is_array())
                {
                    for (const json& jm : *maps)
                    {
                        if (!jm.is_number_integer()) continue;
                        if (n.MapIds.size() >= kMaxMapIds)
                        {
                            Warn(Localization::Fmt(TR("\"%s\": it listed more than %zu maps; only the first %zu were kept."),
                                                   n.Name.c_str(), kMaxMapIds, kMaxMapIds));
                            break;
                        }
                        n.MapIds.push_back(jm.get<int>());
                    }
                }
            }

            void ParseMacro(const json& j, Node& n)
            {
                auto lines = j.find("lines");
                if (lines != j.end() && lines->is_array())
                {
                    for (const json& jl : *lines)
                    {
                        if (!jl.is_object()) continue;
                        // At most kMaxLines, as in the editor and the .txt import (SEC-034): a file
                        // could otherwise bring a million lines, drawn every frame and saved each time.
                        if (n.Lines.size() >= kMaxLines)
                        {
                            Warn(Localization::Fmt(TR("\"%s\" has more than %zu lines. Only the first %zu were kept."),
                                                   n.Name.c_str(), kMaxLines, kMaxLines));
                            break;
                        }
                        Line l;
                        const std::string channel = StringField(jl, "channel");
                        l.Channel        = ChannelFromKey(channel);
                        // A channel this build doesn't know is a newer version's: the line keeps it
                        // and is never sent here (never to the current channel instead).
                        if (!channel.empty() && !KnownChannel(channel))
                            l.UnknownChannel = ChatLine::ControlsToSpaces(CutUtf8(channel, kMaxChannelKeyLen));
                        l.Extra          = KeepExtra(jl, kLineKeys, &n.Name);
                        // From a file (maybe someone else's): no control characters to type.
                        l.Message        = ChatLine::ControlsToSpaces(StringField(jl, "message"));
                        l.WhisperTo      = ChatLine::ControlsToSpaces(StringField(jl, "whisper_to"));
                        // No longer than a name can be (SEC-035): sending types every character.
                        if (ChatLine::Utf16Length(l.WhisperTo) > ChatLine::kMaxRecipientLength)
                        {
                            l.WhisperTo = ChatLine::CutToUtf16(l.WhisperTo, ChatLine::kMaxRecipientLength);
                            Warn(Localization::Fmt(TR("\"%s\": a whisper recipient was longer than %zu characters and was shortened."),
                                                   n.Name.c_str(), ChatLine::kMaxRecipientLength));
                        }
                        auto sb = jl.find("squad_broadcast");
                        l.SquadBroadcast = sb != jl.end() && sb->is_boolean() && sb->get<bool>();
                        n.Lines.push_back(std::move(l));
                    }
                }
                n.LinkFile = StringField(j, "link_file");
                // "random_line": true or false; anything else is dropped (the macro sends every line).
                auto rl = j.find("random_line");
                if (rl != j.end())
                {
                    if (rl->is_boolean()) n.RandomLine = rl->get<bool>();
                    else Warn(Localization::Fmt(TR("Macro \"%s\": its \"one line at random\" setting isn't true or false and was removed."),
                                                n.Name.c_str()));
                }
                // A note (maybe someone else's): never sent, but drawn, so it's cleaned and capped.
                const std::string note = StringField(j, "note");
                bool cut = false;
                n.Note = Tree::CleanNote(note, &cut);
                if (cut)
                    Warn(Localization::Fmt(TR("Macro \"%s\": its note was longer than %zu bytes and was shortened."),
                                           n.Name.c_str(), kMaxNoteLength));
                const std::string hk = StringField(j, "hotkey");
                if (!hk.empty())
                {
                    const Hotkey::Combo c = Hotkey::FromString(hk);
                    if (Hotkey::KeepOnLoad(c)) n.Hotkey = c; // an old plain mouse hotkey is kept, but never fires
                    else Warn(Localization::Fmt(TR("Macro \"%s\": hotkey \"%s\" isn't valid and was removed."), n.Name.c_str(), hk.c_str()));
                }
                // Whole seconds, 0 to Cooldown::kMaxSec. Longer is cut to the maximum; anything
                // else (negative, a fraction, text) is dropped, so the macro has no cooldown.
                auto cd = j.find("cooldown_sec");
                if (cd != j.end())
                {
                    // Parsed text gives unsigned numbers; a json built in memory (ToJson) signed ones.
                    if (cd->is_number_unsigned() || (cd->is_number_integer() && cd->get<int64_t>() >= 0))
                    {
                        const uint64_t v = cd->is_number_unsigned() ? cd->get<uint64_t>()
                                                                     : static_cast<uint64_t>(cd->get<int64_t>());
                        if (v > static_cast<uint64_t>(Cooldown::kMaxSec))
                        {
                            n.CooldownSec = Cooldown::kMaxSec;
                            Warn(Localization::Fmt(TR("Macro \"%s\": its cooldown was longer than %d seconds and was cut to %d."),
                                                   n.Name.c_str(), Cooldown::kMaxSec, Cooldown::kMaxSec));
                        }
                        else n.CooldownSec = static_cast<int>(v);
                    }
                    else Warn(Localization::Fmt(TR("Macro \"%s\": its cooldown isn't a whole number of seconds and was removed."),
                                                n.Name.c_str()));
                }
            }

            // Two siblings of the same type with the same name: rename the later one "Name (2)" etc.
            // The first free number is picked, skipping names any sibling (earlier or later) holds.
            // Lookups use sets, and each name remembers the next number to try, so a file with
            // thousands of copies of one name takes N log N time, not a rescan per candidate.
            // Ordered sets, not hash sets: names crafted to share one hash bucket can't slow them
            // down (SEC-019).
            void MakeNamesUnique(Node& aFolder)
            {
                // Per type (0 = folder, 1 = macro), lower case: every name a sibling holds (a renamed
                // sibling's old name stays taken: the earlier sibling it repeated still holds it), the
                // names of the siblings before the current one, and the next number to try per name.
                std::set<std::string>      taken[2], earlier[2];
                std::map<std::string, int> next[2];
                int                                  cutNext[2] = {2, 2};
                for (const auto& c : aFolder.Children) taken[c->IsFolder() ? 0 : 1].insert(Lower(c->Name));

                for (const auto& c : aFolder.Children)
                {
                    Node& a = *c;
                    const int ti = a.IsFolder() ? 0 : 1;
                    const std::string old = a.Name;
                    const std::string lower = Lower(old);
                    if (earlier[ti].count(lower))
                    {
                        // A number already tried for this name is still taken, so carry on from there.
                        int& n = next[ti].try_emplace(lower, 2).first->second;
                        bool named = false;
                        for (; !named; n++)
                        {
                            const std::string raw = old + " (" + std::to_string(n) + ")";
                            // Once the cut to kMaxNameLength takes ")" and two more characters, this and
                            // every later candidate repeat one already tried (or the name itself), so
                            // all are taken and none is left (the old loop never ended here).
                            if (raw.size() >= kMaxNameLength + 3) break;
                            std::string candidate = Tree::CleanName(raw);
                            if (taken[ti].insert(Lower(candidate)).second) { a.Name = std::move(candidate); named = true; }
                        }
                        // No room left for a number: cut the name shorter so the whole " (n)" fits.
                        for (int& m = cutNext[ti]; !named; m++)
                        {
                            std::string candidate = Tree::NumberedName(old, m);
                            if (taken[ti].insert(Lower(candidate)).second) { a.Name = std::move(candidate); named = true; }
                        }
                        Warn(Localization::Fmt(a.IsChain() ? TR("Renamed duplicate chain \"%s\" to \"%s\".")
                                               : a.IsSeries() ? TR("Renamed duplicate schedule chain \"%s\" to \"%s\".")
                                               : a.Type == ENodeType::Folder ? TR("Renamed duplicate folder \"%s\" to \"%s\".")
                                                                             : TR("Renamed duplicate macro \"%s\" to \"%s\"."),
                                               old.c_str(), a.Name.c_str()));
                    }
                    earlier[ti].insert(Lower(a.Name));
                }
            }
        };
    }

    const char* ChannelKey(EChannel c)
    {
        const size_t i = static_cast<size_t>(c);
        return i < static_cast<size_t>(EChannel::Count) ? kChannels[i].Key : kChannels[0].Key;
    }

    const char* ChannelLabel(EChannel c)
    {
        const size_t i = static_cast<size_t>(c);
        return i < static_cast<size_t>(EChannel::Count) ? kChannels[i].Label : kChannels[0].Label;
    }

    EChannel ChannelFromKey(const std::string& aKey)
    {
        for (size_t i = 0; i < static_cast<size_t>(EChannel::Count); i++)
            if (aKey == kChannels[i].Key) return static_cast<EChannel>(i);
        return EChannel::Current;
    }

    std::vector<std::string> SavedFields(ESavedObject aObject)
    {
        switch (aObject)
        {
            case ESavedObject::File:      return {std::begin(kTopKeys), std::end(kTopKeys)};
            case ESavedObject::Root:      return {std::begin(kRootKeys), std::end(kRootKeys)};
            case ESavedObject::Chains:    return {std::begin(kChainsKeys), std::end(kChainsKeys)};
            case ESavedObject::Scheduled: return {std::begin(kScheduledKeys), std::end(kScheduledKeys)};
            case ESavedObject::ScheduleChains: return {std::begin(kScheduleChainsKeys), std::end(kScheduleChainsKeys)};
            case ESavedObject::Stage:     return ScheduleChain::StageFields();
            case ESavedObject::Start:     return ScheduleChain::StartFields(ScheduleChain::EStart::At);
            case ESavedObject::Schedule:  return Schedule::Fields();
            case ESavedObject::Pack:      return PackMark::Fields();
            case ESavedObject::Item:      return {std::begin(kNodeKeys), std::end(kNodeKeys)};
            case ESavedObject::Line:      return {std::begin(kLineKeys), std::end(kLineKeys)};
            case ESavedObject::TrashItem: return {std::begin(kTrashKeys), std::end(kTrashKeys)};
        }
        return {};
    }

    json NodeToJson(const Node& aNode) { return NodeJson(aNode); }

    bool HasUnknownColour(const Node& aNode)
    {
        float r = 0.0f, g = 0.0f, b = 0.0f;
        return !aNode.Colour.empty() && !FolderColours::ColourOf(aNode.Colour, r, g, b);
    }

    bool ValidColourKey(const std::string& aKey)
    {
        if (aKey.empty() || aKey.size() > kMaxColourKeyLen) return false;
        for (const char c : aKey)
            if (!((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '_' || c == '-')) return false;
        return true;
    }

    bool HasUnknownChannel(const Node& aMacro)
    {
        for (const Line& l : MessageOf(aMacro).Lines)
            if (!l.UnknownChannel.empty()) return true;
        return false;
    }

    bool HasNewerDataItself(const Node& aNode)
    {
        if (aNode.Extra) return true;
        if (HasUnknownColour(aNode)) return true;
        if (aNode.Schedule.Extra || aNode.Schedule.Kind == Schedule::EKind::Unknown) return true;
        if (aNode.Stage.Extra || aNode.Start.Extra || aNode.Start.Kind == ScheduleChain::EStart::Unknown) return true;
        if (aNode.SeriesSound.Use == Sound::EUse::On && Sound::IsNewer(aNode.SeriesSound.Name)) return true;
        if (aNode.Schedule.IsSet() && aNode.Schedule.Sound.Use == Sound::EUse::On && Sound::IsNewer(aNode.Schedule.Sound.Name)) return true;
        for (const Line& l : aNode.Lines)
            if (l.Extra || !l.UnknownChannel.empty()) return true;
        return false;
    }

    bool HasNewerData(const Node& aNode)
    {
        if (HasNewerDataItself(aNode)) return true;
        for (const auto& c : aNode.Children)
            if (HasNewerData(*c)) return true;
        return false;
    }

    std::string UtcStamp(std::time_t aWhen)
    {
        std::tm utc{};
        if (gmtime_s(&utc, &aWhen) != 0) return {};
        char buf[32];
        std::strftime(buf, sizeof(buf), "%Y-%m-%dT%H:%M:%SZ", &utc);
        return buf;
    }

    bool ParseUtcStamp(const std::string& aText, std::time_t& aWhen)
    {
        // Exactly "YYYY-MM-DDTHH:MM:SSZ".
        if (aText.size() != 20 || aText[4] != '-' || aText[7] != '-' || aText[10] != 'T' || aText[13] != ':' ||
            aText[16] != ':' || aText[19] != 'Z')
            return false;
        auto num = [&aText](size_t aAt, size_t aLen, int& aOut)
        {
            aOut = 0;
            for (size_t i = aAt; i < aAt + aLen; i++)
            {
                if (aText[i] < '0' || aText[i] > '9') return false;
                aOut = aOut * 10 + (aText[i] - '0');
            }
            return true;
        };
        int y, mo, d, h, mi, s;
        if (!num(0, 4, y) || !num(5, 2, mo) || !num(8, 2, d) || !num(11, 2, h) || !num(14, 2, mi) || !num(17, 2, s))
            return false;
        if (y < 1970 || mo < 1 || mo > 12 || d < 1 || d > 31 || h > 23 || mi > 59 || s > 59) return false;
        std::tm tm{};
        tm.tm_year = y - 1900;
        tm.tm_mon  = mo - 1;
        tm.tm_mday = d;
        tm.tm_hour = h;
        tm.tm_min  = mi;
        tm.tm_sec  = s;
        const std::time_t t = _mkgmtime(&tm);
        if (t == static_cast<std::time_t>(-1)) return false;
        // A date that doesn't exist (February 31) is moved on by _mkgmtime: refuse it instead.
        std::tm back{};
        if (gmtime_s(&back, &t) != 0 || back.tm_year != y - 1900 || back.tm_mon != mo - 1 || back.tm_mday != d) return false;
        aWhen = t;
        return true;
    }

    namespace
    {
        // The Chains, Scheduled or Schedule Chains node.
        std::unique_ptr<Node> NewTopNode(uint64_t aId)
        {
            auto n = std::make_unique<Node>();
            n->Id       = aId;
            n->Type     = ENodeType::Folder;
            n->Expanded = true; // the library file doesn't have it: Ui.cpp keeps it in settings.json (KeepHeadings)
            return n;
        }
    }

    Tree::Tree() : m_Root(std::make_unique<Node>()), m_Chains(NewTopNode(kChainsNodeId)), m_Scheduled(NewTopNode(kScheduledNodeId)),
                   m_ScheduleChains(NewTopNode(kScheduleChainsNodeId))
    {
        m_Root->Type = ENodeType::Folder;
        m_Root->Expanded = true;
    }

    Node* Tree::Find(uint64_t aId) const
    {
        if (aId == 0) return nullptr;
        if (aId == kChainsNodeId) return m_Chains.get();
        if (aId == kScheduledNodeId) return m_Scheduled.get();
        if (aId == kScheduleChainsNodeId) return m_ScheduleChains.get();
        if (Node* n = FindIn(*m_Root, aId)) return n;
        if (Node* n = FindIn(*m_Chains, aId)) return n;
        if (Node* n = FindIn(*m_Scheduled, aId)) return n;
        return FindIn(*m_ScheduleChains, aId);
    }

    bool Tree::TrashHas(ESection aSection) const
    {
        for (const TrashItem& t : m_Trash)
            if (t.From == aSection) return true;
        return false;
    }

    bool Tree::HasChains() const { return !m_Chains->Children.empty() || m_ChainsExtra || TrashHas(ESection::Chains); }

    bool Tree::HasScheduled() const
    {
        return !m_Scheduled->Children.empty() || m_ScheduledExtra || TrashHas(ESection::Scheduled);
    }

    bool Tree::HasScheduleChains() const
    {
        return !m_ScheduleChains->Children.empty() || m_ScheduleChainsExtra || TrashHas(ESection::ScheduleChains);
    }

    const Node& Tree::Top(ESection aSection) const { return const_cast<Tree*>(this)->Top(aSection); }

    Node& Tree::Top(ESection aSection)
    {
        switch (aSection)
        {
        case ESection::Library:        break;
        case ESection::Chains:         return *m_Chains;
        case ESection::Scheduled:      return *m_Scheduled;
        case ESection::ScheduleChains: return *m_ScheduleChains;
        }
        return *m_Root;
    }

    ESection SectionOf(const Node& aNode)
    {
        const Node* n = &aNode;
        while (n->Parent) n = n->Parent;
        return n->Id == kChainsNodeId ? ESection::Chains : n->Id == kScheduledNodeId ? ESection::Scheduled
             : n->Id == kScheduleChainsNodeId ? ESection::ScheduleChains : ESection::Library;
    }

    bool CanBeFavourite(ESection aSection, const Node& aNode)
    {
        switch (aSection)
        {
        case ESection::Library:        return true;
        case ESection::Chains:         return aNode.IsChain();
        case ESection::Scheduled:      return aNode.IsMacro();
        case ESection::ScheduleChains: return aNode.IsSeries();
        }
        return false;
    }

    bool CanBeFavourite(const Node& aNode) { return aNode.Parent && CanBeFavourite(SectionOf(aNode), aNode); }

    bool InChains(const Node& aNode) { return SectionOf(aNode) == ESection::Chains; }

    bool InScheduled(const Node& aNode) { return SectionOf(aNode) == ESection::Scheduled; }

    const Node* ChainOf(const Node& aNode)
    {
        return aNode.IsMacro() && aNode.Parent && aNode.Parent->IsChain() ? aNode.Parent : nullptr;
    }

    bool InScheduleChains(const Node& aNode) { return SectionOf(aNode) == ESection::ScheduleChains; }

    const Node* SeriesOf(const Node& aNode)
    {
        return aNode.IsMacro() && aNode.Parent && aNode.Parent->IsSeries() ? aNode.Parent : nullptr;
    }

    ScheduleChain::Stage NewStage(const Node& aSeries, size_t aAt)
    {
        ScheduleChain::Stage s;
        s.Set = true;
        const size_t at = std::min(aAt, aSeries.Children.size());
        if (at > 0 && aSeries.Children[at - 1]->Stage.Set)
        {
            s.EveryMin = aSeries.Children[at - 1]->Stage.EveryMin;
            s.Times    = aSeries.Children[at - 1]->Stage.Times;
        }
        return s;
    }

    const Node& MessageOf(const Node& aNode)
    {
        if (!aNode.SameMessage || !SeriesOf(aNode)) return aNode;
        const auto& stages = aNode.Parent->Children;
        const Node* own = &aNode;
        for (const auto& c : stages)
        {
            if (c.get() == &aNode) break;
            if (!c->SameMessage) own = c.get();
        }
        return *own;
    }

    void OwnMessage(Node& aStage)
    {
        if (!aStage.SameMessage) return;
        const Node& from = MessageOf(aStage);
        if (&from != &aStage)
        {
            aStage.Lines      = from.Lines;
            aStage.RandomLine = from.RandomLine;
        }
        aStage.SameMessage = false;
    }

    namespace
    {
        bool SameLine(const Line& a, const Line& b)
        {
            return a.Channel == b.Channel && a.Message == b.Message && a.WhisperTo == b.WhisperTo && a.SquadBroadcast == b.SquadBroadcast &&
                   a.UnknownChannel == b.UnknownChannel && (a.Extra == b.Extra || (a.Extra && b.Extra && *a.Extra == *b.Extra));
        }

        bool SameLines(const std::vector<Line>& a, const std::vector<Line>& b)
        {
            return std::equal(a.begin(), a.end(), b.begin(), b.end(), SameLine);
        }
    }

    void FollowMessage(Node& aStage)
    {
        if (aStage.SameMessage || !SeriesOf(aStage)) return;
        const Node* before = nullptr;
        for (const auto& c : aStage.Parent->Children)
        {
            if (c.get() == &aStage) break;
            before = c.get();
        }
        if (!before) return;
        const Node& from = MessageOf(*before);
        if (from.RandomLine != aStage.RandomLine || !SameLines(from.Lines, aStage.Lines)) return;
        aStage.SameMessage = true;
        aStage.Lines.clear();
        aStage.RandomLine = false;
        aStage.LinkFile.clear();
    }

    KeptMessages::KeptMessages(Node* aSeries) : m_Series(aSeries && aSeries->IsSeries() ? aSeries : nullptr)
    {
        if (!m_Series) return;
        for (const auto& c : m_Series->Children)
            if (c->SameMessage) m_Texts[c->Id] = {MessageOf(*c).Lines, MessageOf(*c).RandomLine};
    }

    void KeptMessages::Restore()
    {
        if (!m_Series) return;
        for (const auto& c : m_Series->Children) // in order: a stage given its text here is the next one's
        {
            const auto text = m_Texts.find(c->Id);
            if (!c->SameMessage || text == m_Texts.end()) continue;
            const Node& from = MessageOf(*c);
            if (&from != c.get() && from.RandomLine == text->second.RandomLine && SameLines(from.Lines, text->second.Lines)) continue;
            c->Lines       = std::move(text->second.Lines);
            c->RandomLine  = text->second.RandomLine;
            c->SameMessage = false;
        }
    }

    ScheduleChain::Plan PlanOf(const Node& aSeries)
    {
        ScheduleChain::Plan p;
        p.Begin = aSeries.Start;
        for (const auto& c : aSeries.Children) p.Stages.push_back({c->Id, c->Stage});
        return p;
    }

    namespace
    {
        // A stage's own fields, which mean nothing anywhere else.
        void StripStage(Node& aMacro)
        {
            aMacro.Stage       = {};
            aMacro.SameMessage = false;
        }

        // The timer a macro brings into a schedule chain, before place aAt: a stage's own, a scheduled
        // macro's minutes and count, else as the stage before.
        ScheduleChain::Stage StageFor(const Node& aMacro, const Node& aSeries, size_t aAt)
        {
            if (aMacro.Stage.Set) return aMacro.Stage;
            ScheduleChain::Stage s = NewStage(aSeries, aAt);
            if (aMacro.Schedule.Kind == Schedule::EKind::Every)
            {
                s.EveryMin = aMacro.Schedule.EveryMin;
                s.Times    = aMacro.Schedule.Times > 0 ? aMacro.Schedule.Times : ScheduleChain::kDefaultTimes;
            }
            return s;
        }
    }

    void StripForSeries(Node& aMacro)
    {
        aMacro.Hotkey      = Hotkey::Combo();
        aMacro.CooldownSec = 0;
        aMacro.Favourite   = false;
        aMacro.Schedule    = {};
    }

    void StripForChain(Node& aMacro)
    {
        aMacro.Hotkey      = Hotkey::Combo();
        aMacro.CooldownSec = 0;
        aMacro.Favourite   = false;
        aMacro.RandomLine  = false;
        aMacro.Schedule    = {};
        StripStage(aMacro);
    }

    void StripForScheduled(Node& aMacro)
    {
        aMacro.Hotkey      = Hotkey::Combo();
        aMacro.CooldownSec = 0;
        StripStage(aMacro);
    }

    void FitSection(Node& aMacro, const Node& aPlace, ESection aFrom, size_t aAt)
    {
        const ESection to = SectionOf(aPlace);
        if (to == aFrom) return;
        switch (to)
        {
        case ESection::Library:
            aMacro.Schedule = {};
            StripStage(aMacro);
            break;
        case ESection::Chains: StripForChain(aMacro); break;
        case ESection::ScheduleChains:
            aMacro.Stage = StageFor(aMacro, aPlace, aAt);
            StripForSeries(aMacro);
            break;
        case ESection::Scheduled:
            StripForScheduled(aMacro);
            aMacro.Schedule = Schedule::Default();
            break;
        }
    }

    bool SendsRandomLine(const Node& aMacro) { return MessageOf(aMacro).RandomLine && !InChains(aMacro); }

    int Tree::FolderLevel(const Node& aNode)
    {
        const Node* n = aNode.IsFolder() ? &aNode : aNode.Parent;
        int level = 0;
        while (n && n->Parent) { level++; n = n->Parent; }
        return level;
    }

    int Tree::FolderHeight(const Node& aNode)
    {
        if (!aNode.IsFolder()) return 0;
        int deepest = 0;
        for (const auto& c : aNode.Children) deepest = std::max(deepest, FolderHeight(*c));
        return 1 + deepest;
    }

    bool Tree::IsAncestorOf(const Node& aAncestor, const Node& aNode)
    {
        for (const Node* n = aNode.Parent; n; n = n->Parent)
            if (n == &aAncestor) return true;
        return false;
    }

    size_t Tree::CountDescendants(const Node& aNode, size_t* aFolders, size_t* aMacros)
    {
        size_t total = 0;
        for (const auto& c : aNode.Children)
        {
            total++;
            if (c->IsFolder()) { if (aFolders) (*aFolders)++; }
            else if (aMacros) (*aMacros)++;
            total += CountDescendants(*c, aFolders, aMacros);
        }
        return total;
    }

    std::string Tree::CleanName(const std::string& aName)
    {
        std::string s = aName;
        for (char& c : s)
            if (static_cast<unsigned char>(c) < 0x20) c = ' '; // no newlines or tabs in names
        const size_t first = s.find_first_not_of(' ');
        if (first == std::string::npos) return {};
        s = s.substr(first, s.find_last_not_of(' ') - first + 1);
        if (s.size() > kMaxNameLength)
        {
            size_t cut = kMaxNameLength;
            // Don't split a UTF-8 sequence: back up over continuation bytes (10xxxxxx).
            while (cut > 0 && (static_cast<unsigned char>(s[cut]) & 0xC0) == 0x80) cut--;
            s.resize(cut);
            const size_t last = s.find_last_not_of(' ');
            s.resize(last == std::string::npos ? 0 : last + 1);
        }
        return s;
    }

    std::string Tree::CleanNote(const std::string& aNote, bool* aCut)
    {
        if (aCut) *aCut = false;
        std::string s;
        s.reserve(aNote.size());
        size_t lines = 1;
        for (size_t i = 0; i < aNote.size(); i++)
        {
            char c = aNote[i];
            if (c == '\r')
            {
                if (i + 1 < aNote.size() && aNote[i + 1] == '\n') continue; // "\r\n": the '\n' follows
                c = '\n';
            }
            if (c == '\n')
            {
                while (!s.empty() && s.back() == ' ') s.pop_back(); // no spaces at a line's end
                if (lines >= kMaxNoteLines) { s += ' '; continue; }
                lines++;
            }
            s += c;
        }
        // Everything but the line breaks: tabs and other control characters become spaces.
        std::string out;
        size_t start = 0;
        for (;;)
        {
            const size_t nl = s.find('\n', start);
            out += ChatLine::ControlsToSpaces(s.substr(start, nl == std::string::npos ? std::string::npos : nl - start));
            if (nl == std::string::npos) break;
            out += '\n';
            start = nl + 1;
        }
        const auto trimEnd = [&out] {
            while (!out.empty() && (out.back() == ' ' || out.back() == '\n')) out.pop_back();
        };
        trimEnd();
        if (out.size() > kMaxNoteLength)
        {
            if (aCut) *aCut = true;
            out = CutUtf8(std::move(out), kMaxNoteLength);
            trimEnd();
        }
        return out;
    }

    Result Tree::Duplicate(Node& aMacro)
    {
        if (!aMacro.IsMacro() || !aMacro.Parent) return Result::Fail(TR("Only a macro can be duplicated."));
        Node& parent = *aMacro.Parent;
        // "Hello (2)" -> "Hello (3)", not "Hello (2) (2)".
        std::string base = aMacro.Name;
        int n = 2;
        const size_t open = base.rfind(" (");
        if (open != std::string::npos && open > 0 && base.size() > open + 3 && base.back() == ')')
        {
            const std::string digits = base.substr(open + 2, base.size() - open - 3);
            if (digits.size() <= 6 && digits.find_first_not_of("0123456789") == std::string::npos && digits[0] != '0')
            {
                n = std::stoi(digits) + 1;
                base.resize(open);
            }
        }
        if (const std::string full = FullRefusal(parent); !full.empty()) return Result::Fail(full);
        // NumberedName gives a new name for every n, so this ends.
        std::string name = NumberedName(base, n);
        while (!CheckName(parent, ENodeType::Macro, name, nullptr).Ok) name = NumberedName(base, ++n);

        auto copy = std::make_unique<Node>();
        copy->Id          = NewId();
        copy->Type        = ENodeType::Macro;
        copy->Name        = name;
        copy->Parent      = &parent;
        copy->GameModes   = aMacro.GameModes;
        copy->MapIds      = aMacro.MapIds;
        copy->Lines       = aMacro.Lines;
        copy->CooldownSec = aMacro.CooldownSec;
        copy->Note        = aMacro.Note;
        copy->RandomLine  = aMacro.RandomLine;
        copy->Schedule    = aMacro.Schedule;
        copy->Stage       = aMacro.Stage;
        copy->SameMessage = aMacro.SameMessage;
        copy->Colour      = aMacro.Colour; // a newer version's, kept
        copy->Extra       = aMacro.Extra;
        // Left out: Hotkey (unique), Favourite (at most 10, your choice), LinkFile (one file, one macro).
        Result r;
        r.Target = copy.get();
        auto& siblings = parent.Children;
        siblings.insert(siblings.begin() + static_cast<std::ptrdiff_t>(IndexInParent(aMacro) + 1), std::move(copy));
        return r;
    }

    std::string Tree::NumberedName(const std::string& aName, int aN)
    {
        const std::string suffix = " (" + std::to_string(aN) + ")";
        std::string base = aName;
        if (base.size() + suffix.size() > kMaxNameLength)
        {
            size_t cut = kMaxNameLength - suffix.size();
            while (cut > 0 && (static_cast<unsigned char>(base[cut]) & 0xC0) == 0x80) cut--;
            base.resize(cut);
            while (!base.empty() && base.back() == ' ') base.pop_back();
        }
        return CleanName(base + suffix);
    }

    namespace
    {
        void CollectIds(const Node& aNode, std::set<uint64_t>& aOut)
        {
            for (const auto& c : aNode.Children)
            {
                aOut.insert(c->Id);
                CollectIds(*c, aOut);
            }
        }
    }

    uint64_t Tree::NewId() const
    {
        // One per thread: packs from the library have no ids and are read on the download thread, while
        // the render thread may be making ids for its own tree.
        thread_local std::mt19937_64 rng{std::random_device{}()};
        if (!m_UsedIdsReady)
        {
            m_UsedIds.clear();
            CollectIds(*m_Root, m_UsedIds);
            CollectIds(*m_Chains, m_UsedIds);
            CollectIds(*m_Scheduled, m_UsedIds);
            CollectIds(*m_ScheduleChains, m_UsedIds);
            for (const TrashItem& t : m_Trash)
            {
                m_UsedIds.insert(t.Item->Id);
                CollectIds(*t.Item, m_UsedIds);
            }
            m_UsedIdsReady = true;
        }
        for (;;)
        {
            const uint64_t id = rng();
            if (id != 0 && id != kReservedExamplesId && !IsTopNodeId(id) && m_UsedIds.insert(id).second)
                return id;
        }
    }

    bool Tree::ClaimReservedId(Node& aFolder)
    {
        if (!aFolder.IsFolder() || &aFolder == m_Root.get() || SectionOf(aFolder) != ESection::Library || Find(aFolder.Id) != &aFolder) return false;
        if (IdInUse(kReservedExamplesId)) return false;
        aFolder.Id = kReservedExamplesId;
        if (m_UsedIdsReady) m_UsedIds.insert(kReservedExamplesId);
        return true;
    }

    bool Tree::ReleaseReservedId()
    {
        Node* holder = Find(kReservedExamplesId);
        for (TrashItem& t : m_Trash)
        {
            if (holder) break;
            if (t.Item->Id == kReservedExamplesId) holder = t.Item.get();
            else holder = FindIn(*t.Item, kReservedExamplesId);
        }
        if (!holder) return false;
        holder->Id = NewId(); // NewId never returns the reserved id
        return true;
    }

    bool Tree::IdInUse(uint64_t aId) const
    {
        if (Find(aId)) return true;
        for (const TrashItem& t : m_Trash)
            if (t.Item->Id == aId || FindIn(*t.Item, aId)) return true;
        return false;
    }

    std::string Tree::FreeName(const Node& aFolder, ENodeType aType, const std::string& aName) const
    {
        if (CheckName(aFolder, aType, aName, nullptr).Ok) return aName;
        // NumberedName, not CleanName(aName + " (n)"): for a long name that cut every candidate
        // back to the same taken name and the loop never ended (SEC-018).
        for (int n = 2;; n++)
        {
            const std::string candidate = NumberedName(aName, n);
            if (CheckName(aFolder, aType, candidate, nullptr).Ok) return candidate;
        }
    }

    Result Tree::CheckName(const Node& aParent, ENodeType aType, const std::string& aName, const Node* aIgnore) const
    {
        if (aName.empty()) return Result::Fail(TR("The name can't be empty."));
        const std::string lower = Lower(aName);
        for (const auto& c : aParent.Children)
            if (c.get() != aIgnore && c->Type == aType && Lower(c->Name) == lower)
                return Result::Fail(Localization::Fmt(c->IsChain() ? TR("There is already a chain called \"%s\" here.")
                                                      : c->IsSeries() ? TR("There is already a schedule chain called \"%s\" here.")
                                                      : aType == ENodeType::Folder ? TR("There is already a folder called \"%s\" here.")
                                                                                   : TR("There is already a macro called \"%s\" here."),
                                                      c->Name.c_str()));
        return {};
    }

    namespace
    {
        // Whether a node of this kind may be put into aDest (docs/design.md, "Chained macros", "Schedule
        // chains"). Null: it may; else why not. aGroup: which kind of folder-type node.
        const char* PlaceRefusal(const Node& aDest, ENodeType aType, EGroup aGroup)
        {
            const ESection in = SectionOf(aDest);
            const bool inChains = in == ESection::Chains;
            if (aType == ENodeType::Folder && aGroup == EGroup::Series)
            {
                if (in != ESection::ScheduleChains)
                    return TR("A schedule chain can only be in the Schedule Chains section, at its top or in a folder there.");
                if (aDest.IsSeries()) return TR("A schedule chain can't be put inside another one.");
                return nullptr;
            }
            if (aType == ENodeType::Folder && aGroup == EGroup::Chain)
            {
                if (!inChains) return TR("A chain can only be in the Chains section, at its top or in a folder there.");
                if (aDest.IsChain()) return TR("A chain can't be put inside another chain.");
                return nullptr;
            }
            if (aType == ENodeType::Folder)
            {
                if (inChains && aDest.IsChain()) return TR("A folder can't be put inside a chain.");
                if (aDest.IsSeries()) return TR("A folder can't be put inside a schedule chain.");
                return nullptr;
            }
            if (inChains && !aDest.IsChain()) return TR("In the Chains section, a macro has to be inside a chain.");
            if (in == ESection::ScheduleChains && !aDest.IsSeries())
                return TR("In the Schedule Chains section, a macro has to be inside a schedule chain.");
            return nullptr;
        }
    }

    Result Tree::Add(Node* aParent, ENodeType aType, const std::string& aName, bool aCheckName, EGroup aGroup)
    {
        Node& parent = aParent ? *aParent : *m_Root;
        if (!parent.IsFolder()) return Result::Fail(TR("Items can only be added to a folder."));
        if (const char* why = PlaceRefusal(parent, aType, aGroup)) return Result::Fail(why);
        if (const std::string full = FullRefusal(parent); !full.empty()) return Result::Fail(full);
        if (aType == ENodeType::Folder && FolderLevel(parent) + 1 > kMaxFolderDepth)
            return Result::Fail(Localization::Fmt(TR("Folders can be nested at most %d levels deep."), kMaxFolderDepth));

        const std::string name = CleanName(aName);
        if (aCheckName)
        {
            Result check = CheckName(parent, aType, name, nullptr);
            if (!check.Ok) return check;
        }
        else if (name.empty()) return Result::Fail(TR("The name can't be empty."));

        auto node = std::make_unique<Node>();
        node->Id     = NewId();
        node->Type   = aType;
        node->Chain  = aGroup == EGroup::Chain && aType == ENodeType::Folder;
        node->Series = aGroup == EGroup::Series && aType == ENodeType::Folder;
        node->Name   = name;
        node->Parent = &parent;
        if (node->IsMacro() && InScheduled(parent)) node->Schedule = Schedule::Default();
        if (node->IsMacro() && parent.IsSeries()) node->Stage = NewStage(parent, parent.Children.size());
        Result r;
        r.Target = node.get();
        parent.Children.push_back(std::move(node));
        parent.Expanded = true;
        return r;
    }

    Result Tree::AddFolder(Node* aParent, const std::string& aName) { return Add(aParent, ENodeType::Folder, aName); }
    Result Tree::AddMacro(Node* aParent, const std::string& aTitle) { return Add(aParent, ENodeType::Macro, aTitle); }
    Result Tree::AddChain(Node* aParent, const std::string& aName)
    {
        return Add(aParent ? aParent : m_Chains.get(), ENodeType::Folder, aName, true, EGroup::Chain);
    }
    Result Tree::AddSeries(Node* aParent, const std::string& aName)
    {
        return Add(aParent ? aParent : m_ScheduleChains.get(), ENodeType::Folder, aName, true, EGroup::Series);
    }
    Result Tree::AddKnownFree(Node* aParent, ENodeType aType, const std::string& aName, EGroup aGroup)
    {
        return Add(aParent, aType, aName, false, aGroup);
    }

    std::unique_ptr<Node> Tree::ChainCopy(const Node& aMacro, Node& aChain) const
    {
        auto copy = std::make_unique<Node>();
        copy->Id         = NewId();
        copy->Type       = ENodeType::Macro;
        copy->Name       = FreeName(aChain, ENodeType::Macro, aMacro.Name);
        copy->Parent     = &aChain;
        copy->GameModes  = aMacro.GameModes;
        copy->MapIds     = aMacro.MapIds;
        copy->Lines      = MessageOf(aMacro).Lines; // a stage's, as it shows it
        copy->Note       = aMacro.Note;
        copy->Colour     = aMacro.Colour; // a newer version's, kept
        copy->Extra      = aMacro.Extra;
        // Left out, as StripForChain: Hotkey, CooldownSec, Favourite, RandomLine and Schedule. And
        // LinkFile (one file, one macro).
        return copy;
    }

    Result Tree::CopyToChain(const Node& aMacro, Node& aChain)
    {
        if (!aMacro.IsMacro()) return Result::Fail(TR("Only a macro can be copied to a chain."));
        if (!aChain.IsChain() || !InChains(aChain)) return Result::Fail(TR("That chain no longer exists."));
        auto copy = ChainCopy(aMacro, aChain);
        Result r;
        if (copy->Name != aMacro.Name)
            r.Note = Localization::Fmt(TR("There was already a macro called \"%s\" in the chain, so the copy is called \"%s\"."),
                                       aMacro.Name.c_str(), copy->Name.c_str());
        r.Target = copy.get();
        aChain.Children.push_back(std::move(copy));
        aChain.Expanded = true;
        return r;
    }

    Result Tree::CopyToScheduled(const Node& aMacro, Node* aFolder)
    {
        Node& folder = aFolder ? *aFolder : *m_Scheduled;
        if (!aMacro.IsMacro()) return Result::Fail(TR("Only a macro can be copied to Scheduled."));
        if (!folder.IsFolder() || !InScheduled(folder)) return Result::Fail(TR("That folder no longer exists."));
        auto copy = std::make_unique<Node>();
        copy->Id         = NewId();
        copy->Type       = ENodeType::Macro;
        copy->Name       = FreeName(folder, ENodeType::Macro, aMacro.Name);
        copy->Parent     = &folder;
        copy->GameModes  = aMacro.GameModes;
        copy->MapIds     = aMacro.MapIds;
        copy->Lines      = MessageOf(aMacro).Lines; // a stage's, as it shows it
        copy->Note       = aMacro.Note;
        copy->RandomLine = SendsRandomLine(aMacro); // never a chain's macro's
        copy->Schedule   = InScheduled(aMacro) ? aMacro.Schedule : Schedule::Default();
        copy->Colour     = aMacro.Colour; // a newer version's, kept
        copy->Extra      = aMacro.Extra;
        // Left out: Hotkey and CooldownSec (StripForScheduled), Favourite (your choice, as in Duplicate), and
        // LinkFile (one file, one macro).
        Result r;
        if (copy->Name != aMacro.Name)
            r.Note = Localization::Fmt(TR("There was already a macro called \"%s\" there, so the copy is called \"%s\"."),
                                       aMacro.Name.c_str(), copy->Name.c_str());
        r.Target = copy.get();
        folder.Children.push_back(std::move(copy));
        for (Node* f = &folder; f; f = f->Parent) f->Expanded = true;
        return r;
    }

    Result Tree::SetSameMessage(Node& aStage, bool aOn)
    {
        if (!SeriesOf(aStage)) return Result::Fail(TR("Only a stage of a schedule chain can have the message of the stage before it."));
        if (aOn && aStage.Parent->Children.front().get() == &aStage) return Result::Fail(TR("The first stage has no stage before it."));
        if (!aOn) OwnMessage(aStage);
        else
        {
            aStage.SameMessage = true;
            aStage.Lines.clear();
            aStage.RandomLine = false;
            aStage.LinkFile.clear();
        }
        Result r;
        r.Target = &aStage;
        return r;
    }

    Result Tree::CopyToSeries(const Node& aMacro, Node& aSeries)
    {
        if (!aMacro.IsMacro()) return Result::Fail(TR("Only a macro can be copied to a schedule chain."));
        if (!aSeries.IsSeries() || !InScheduleChains(aSeries)) return Result::Fail(TR("That schedule chain no longer exists."));
        if (const std::string full = FullRefusal(aSeries); !full.empty()) return Result::Fail(full);
        auto copy = std::make_unique<Node>();
        copy->Id         = NewId();
        copy->Type       = ENodeType::Macro;
        copy->Name       = FreeName(aSeries, ENodeType::Macro, aMacro.Name);
        copy->Parent     = &aSeries;
        copy->GameModes  = aMacro.GameModes;
        copy->MapIds     = aMacro.MapIds;
        copy->Lines      = MessageOf(aMacro).Lines; // a stage's, as it shows it
        copy->Note       = aMacro.Note;
        copy->RandomLine = SendsRandomLine(aMacro); // never a chain's macro's
        copy->Stage      = StageFor(aMacro, aSeries, aSeries.Children.size());
        copy->Colour     = aMacro.Colour; // a newer version's, kept
        copy->Extra      = aMacro.Extra;
        // Left out: as StripForSeries, and LinkFile (one file, one macro).
        Result r;
        if (copy->Name != aMacro.Name)
            r.Note = Localization::Fmt(TR("There was already a macro called \"%s\" there, so the copy is called \"%s\"."),
                                       aMacro.Name.c_str(), copy->Name.c_str());
        r.Target = copy.get();
        aSeries.Children.push_back(std::move(copy));
        for (Node* f = &aSeries; f; f = f->Parent) f->Expanded = true;
        return r;
    }

    namespace
    {
        // A node's filter set from a Reach: as close as the two fields can say it (a Reach that's
        // never active keeps the node's own fields, which the editor then warns about).
        void SetFilter(Node& aNode, const Reach& aReach)
        {
            if (aReach.Modes != GM_None) aNode.GameModes = aReach.Modes;
            if (aReach.AnyMap) aNode.MapIds.clear();
            else if (!aReach.Maps.empty())
            {
                aNode.MapIds = aReach.Maps;
                if (aNode.MapIds.size() > kMaxMapIds) aNode.MapIds.resize(kMaxMapIds);
            }
        }

        void MacrosIn(const Node& aFolder, std::vector<const Node*>& aOut)
        {
            for (const auto& c : aFolder.Children)
            {
                if (c->IsMacro()) aOut.push_back(c.get());
                else MacrosIn(*c, aOut);
            }
        }
    }

    Result Tree::MakeChainFromFolder(const Node& aFolder, Node* aParent)
    {
        if (!aFolder.IsFolder() || aFolder.IsChain() || !aFolder.Parent || SectionOf(aFolder) != ESection::Library)
            return Result::Fail(TR("Only a folder in the library can be made into a chain."));
        Node& parent = aParent ? *aParent : *m_Chains;
        if (!parent.IsFolder() || !InChains(parent) || parent.IsChain())
            return Result::Fail(TR("A chain can only be in the Chains section, at its top or in a folder there."));
        if (FolderLevel(parent) + 1 > kMaxFolderDepth)
            return Result::Fail(Localization::Fmt(TR("Folders can be nested at most %d levels deep."), kMaxFolderDepth));
        std::vector<const Node*> macros;
        MacrosIn(aFolder, macros);
        auto chain = std::make_unique<Node>();
        chain->Id        = NewId();
        chain->Type      = ENodeType::Folder;
        chain->Chain     = true;
        chain->Name      = FreeName(parent, ENodeType::Folder, aFolder.Name);
        chain->Parent    = &parent;
        chain->Expanded  = true;
        chain->GameModes = aFolder.GameModes;
        chain->MapIds    = aFolder.MapIds;
        chain->Colour    = aFolder.Colour;
        for (const Node* m : macros)
        {
            auto copy = ChainCopy(*m, *chain);
            // The sub-folders it was in go: their filters become part of its own.
            if (m->Parent != &aFolder) SetFilter(*copy, ReachBelow(*m, &aFolder));
            chain->Children.push_back(std::move(copy));
        }
        Result r;
        if (chain->Name != aFolder.Name)
            r.Note = Localization::Fmt(TR("There was already a chain or folder called \"%s\" there, so the chain is called \"%s\"."),
                                       aFolder.Name.c_str(), chain->Name.c_str());
        r.Target = chain.get();
        parent.Children.push_back(std::move(chain));
        for (Node* f = &parent; f; f = f->Parent) f->Expanded = true;
        return r;
    }

    Result Tree::Rename(Node& aNode, const std::string& aName)
    {
        if (!aNode.Parent) return Result::Fail(TR("The top level can't be renamed."));
        const std::string name = CleanName(aName);
        Result check = CheckName(*aNode.Parent, aNode.Type, name, &aNode);
        if (!check.Ok) return check;
        aNode.Name = name;
        Result r;
        r.Target = &aNode;
        return r;
    }

    bool Tree::IsPinned(uint64_t aId) const
    {
        return aId != 0 && std::find(m_Pinned.begin(), m_Pinned.end(), aId) != m_Pinned.end();
    }

    bool Tree::Pin(uint64_t aId)
    {
        if (aId == 0 || IsPinned(aId) || m_Pinned.size() >= kMaxPinned) return false;
        m_Pinned.push_back(aId);
        return true;
    }

    bool Tree::Unpin(uint64_t aId)
    {
        auto it = std::find(m_Pinned.begin(), m_Pinned.end(), aId);
        if (aId == 0 || it == m_Pinned.end()) return false;
        m_Pinned.erase(it);
        return true;
    }

    bool Tree::MovePinned(uint64_t aId, int aDelta)
    {
        auto it = std::find(m_Pinned.begin(), m_Pinned.end(), aId);
        if (aId == 0 || it == m_Pinned.end() || (aDelta != -1 && aDelta != 1)) return false;
        const auto idx = static_cast<std::ptrdiff_t>(it - m_Pinned.begin());
        const std::ptrdiff_t to = idx + aDelta;
        if (to < 0 || to >= static_cast<std::ptrdiff_t>(m_Pinned.size())) return false;
        std::swap(m_Pinned[static_cast<size_t>(idx)], m_Pinned[static_cast<size_t>(to)]);
        return true;
    }

    bool Tree::MovePinnedTo(uint64_t aId, uint64_t aTargetId)
    {
        if (aId == 0 || aId == aTargetId) return false;
        auto from = std::find(m_Pinned.begin(), m_Pinned.end(), aId);
        auto to   = std::find(m_Pinned.begin(), m_Pinned.end(), aTargetId);
        if (from == m_Pinned.end() || to == m_Pinned.end()) return false;
        const auto toAt = to - m_Pinned.begin(); // read before the erase moves things
        m_Pinned.erase(from);
        // Moving down, the erase shifted the target up one, so this lands just after it; moving up
        // it lands just before it.
        m_Pinned.insert(m_Pinned.begin() + toAt, aId);
        return true;
    }

    bool Tree::PrunePinned()
    {
        const size_t before = m_Pinned.size();
        m_Pinned.erase(std::remove_if(m_Pinned.begin(), m_Pinned.end(),
                                      [this](uint64_t aId)
                                      {
                                          const Node* n = Find(aId);
                                          return !n || !n->Favourite;
                                      }),
                       m_Pinned.end());
        return m_Pinned.size() != before;
    }

    namespace
    {
        void UnpinSubtree(Tree& aTree, const Node& aNode)
        {
            aTree.Unpin(aNode.Id);
            for (const auto& c : aNode.Children) UnpinSubtree(aTree, *c);
        }
    }

    Result Tree::Delete(Node& aNode)
    {
        if (!aNode.Parent) return Result::Fail(TR("The top level can't be deleted."));
        if (!m_Pinned.empty()) UnpinSubtree(*this, aNode);
        KeptMessages kept(aNode.Parent);
        auto& siblings = aNode.Parent->Children;
        siblings.erase(siblings.begin() + static_cast<std::ptrdiff_t>(IndexInParent(aNode)));
        kept.Restore();
        return {};
    }

    Result Tree::CanMove(const Node& aNode, const Node& aTarget, EDrop aDrop) const
    {
        if (!aNode.Parent) return Result::Fail(TR("The top level can't be moved."));
        const Node* dest = aDrop == EDrop::Into ? &aTarget : aTarget.Parent;
        if (!dest) return Result::Fail(TR("Items can't be placed there."));
        if (!dest->IsFolder()) return Result::Fail(TR("Items can only be moved into a folder."));
        if (&aNode == &aTarget) return aDrop == EDrop::Into ? Result::Fail(TR("A folder can't be moved into itself.")) : Result();
        if (dest == &aNode || IsAncestorOf(aNode, *dest))
            return Result::Fail(TR("A folder can't be moved into one of its own subfolders."));
        if (const char* why = PlaceRefusal(*dest, aNode.Type, GroupOf(aNode))) return Result::Fail(why);
        if (const std::string full = FullRefusal(*dest); dest != aNode.Parent && !full.empty()) return Result::Fail(full);
        if (const ESection from = SectionOf(aNode), to = SectionOf(*dest); aNode.IsPlainFolder() && from != to)
            return Result::Fail(from == ESection::ScheduleChains ? TR("A folder of schedule chains can't be moved out of Schedule Chains.")
                                : to == ESection::ScheduleChains ? TR("A folder can't be moved into Schedule Chains.")
                                : from == ESection::Scheduled ? TR("A folder in Scheduled can't be moved out of it. Move its macros instead.")
                                : to == ESection::Scheduled ? TR("A folder can't be moved into Scheduled. Move its macros instead.")
                                : from == ESection::Chains  ? TR("A folder of chains can't be moved into the library.")
                                                            : TR("A folder can't be moved into the Chains section. Right-click it and use "
                                                                 "\"Make a chain from this folder\" instead."));
        if (aNode.IsFolder() && FolderLevel(*dest) + FolderHeight(aNode) > kMaxFolderDepth)
            return Result::Fail(Localization::Fmt(TR("That would nest folders more than %d levels deep."), kMaxFolderDepth));
        if (dest != aNode.Parent)
        {
            Result check = CheckName(*dest, aNode.Type, aNode.Name, &aNode);
            if (!check.Ok) return check;
        }
        return {};
    }

    Result Tree::Move(Node& aNode, Node& aTarget, EDrop aDrop)
    {
        Result check = CanMove(aNode, aTarget, aDrop);
        if (!check.Ok) return check;
        if (&aNode == &aTarget) { Result r; r.Target = &aNode; return r; }

        Node* dest = aDrop == EDrop::Into ? &aTarget : aTarget.Parent;

        // The stages of the schedule chains it leaves and goes into keep their texts, and so does it.
        KeptMessages keptFrom(aNode.Parent), keptTo(dest);
        if (dest != aNode.Parent) OwnMessage(aNode);
        const ESection fromSection = SectionOf(aNode); // before it's taken out
        auto& from = aNode.Parent->Children;
        const size_t fromIndex = IndexInParent(aNode);
        std::unique_ptr<Node> moving = std::move(from[fromIndex]);
        from.erase(from.begin() + static_cast<std::ptrdiff_t>(fromIndex));

        auto& to = dest->Children;
        size_t at = to.size();
        if (aDrop != EDrop::Into)
        {
            at = IndexInParent(aTarget); // aTarget is still in dest; aNode is already out
            if (aDrop == EDrop::After) at++;
        }
        moving->Parent = dest;
        // Into a chain: no hotkey, cooldown, favourite mark or random line; into Scheduled no hotkey or
        // cooldown, and a new schedule; out of it no schedule (the UI asks first). Into a schedule chain no
        // hotkey, cooldown or favourite mark, and a timer.
        // Coming out, nothing comes back.
        if (moving->IsMacro())
        {
            FitSection(*moving, *dest, fromSection, at);
            if (!CanBeFavourite(*moving)) Unpin(moving->Id);
        }
        Result r;
        r.Target = moving.get();
        to.insert(to.begin() + static_cast<std::ptrdiff_t>(at), std::move(moving));
        keptFrom.Restore();
        keptTo.Restore();
        if (aDrop == EDrop::Into) dest->Expanded = true;
        return r;
    }

    bool Tree::Shift(Node& aNode, int aDelta)
    {
        if (!aNode.Parent || aDelta == 0) return false;
        auto& siblings = aNode.Parent->Children;
        const size_t i = IndexInParent(aNode);
        const long long j = static_cast<long long>(i) + aDelta;
        if (j < 0 || j >= static_cast<long long>(siblings.size())) return false;
        KeptMessages kept(aNode.Parent);
        std::swap(siblings[i], siblings[static_cast<size_t>(j)]);
        kept.Restore();
        return true;
    }

    Result Tree::Step(Node& aNode, int aDelta)
    {
        if (!aNode.Parent || (aDelta != -1 && aDelta != 1)) return {};
        if (Shift(aNode, aDelta)) { Result r; r.Target = &aNode; return r; }
        Node& folder = *aNode.Parent;
        if (!folder.Parent) return {}; // first or last at the top level: nowhere to go
        if (!folder.IsPlainFolder()) return {}; // first or last in a chain (or schedule chain): its macro stays in it
        Result r = Move(aNode, folder, aDelta < 0 ? EDrop::Before : EDrop::After);
        if (r.Ok) r.Target = &aNode;
        return r;
    }

    void Tree::SortChildren(Node& aFolder, bool aRecursive)
    {
        if (!aFolder.IsPlainFolder()) return; // a chain's order is the order it's sent in, and so are the stages
        std::stable_sort(aFolder.Children.begin(), aFolder.Children.end(),
            [](const std::unique_ptr<Node>& a, const std::unique_ptr<Node>& b)
            {
                if (a->Type != b->Type) return a->IsFolder();
                return Lower(a->Name) < Lower(b->Name);
            });
        if (aRecursive)
            for (auto& c : aFolder.Children)
                if (c->IsPlainFolder()) SortChildren(*c, true);
    }

    namespace
    {
        // A node's own fields, without its children or parent (TreeCopier links those; CopyToTrash leaves them out).
        std::unique_ptr<MacroTree::Node> CopyFields(const MacroTree::Node& aSrc, MacroTree::Node* aParent)
        {
            auto n = std::make_unique<MacroTree::Node>();
            n->Id          = aSrc.Id;
            n->Type        = aSrc.Type;
            n->Favourite   = aSrc.Favourite;
            n->Colour      = aSrc.Colour;
            n->Pack        = aSrc.Pack;
            n->Name        = aSrc.Name;
            n->Parent      = aParent;
            n->Expanded    = aSrc.Expanded;
            n->GameModes   = aSrc.GameModes;
            n->MapIds      = aSrc.MapIds;
            n->Lines       = aSrc.Lines;
            n->LinkFile    = aSrc.LinkFile;
            n->Hotkey      = aSrc.Hotkey;
            n->CooldownSec = aSrc.CooldownSec;
            n->Note        = aSrc.Note;
            n->RandomLine  = aSrc.RandomLine;
            n->Chain       = aSrc.Chain;
            n->Schedule    = aSrc.Schedule; // its Extra is shared too
            n->Series      = aSrc.Series;
            n->Start       = aSrc.Start;
            n->SeriesSound = aSrc.SeriesSound;
            n->Stage       = aSrc.Stage;
            n->SameMessage = aSrc.SameMessage;
            n->Extra       = aSrc.Extra; // shared and never changed
            n->Children.reserve(aSrc.Children.size());
            return n;
        }
    }

    std::unique_ptr<Node> CopyOf(const Node& aNode)
    {
        auto copy = CopyFields(aNode, nullptr);
        for (const auto& c : aNode.Children)
        {
            copy->Children.push_back(CopyOf(*c));
            copy->Children.back()->Parent = copy.get();
        }
        return copy;
    }

    // --- Trash bin ---------------------------------------------------------------------------

    Result Tree::MoveToTrash(Node& aNode, const std::string& aWhen)
    {
        if (!aNode.Parent) return Result::Fail(TR("The top level can't be deleted."));
        if (!m_Pinned.empty()) UnpinSubtree(*this, aNode);
        TrashItem t;
        t.From = SectionOf(aNode);
        for (const Node* n = aNode.Parent; n && n->Parent; n = n->Parent)
        {
            t.FromIds.insert(t.FromIds.begin(), n->Id);
            t.FromNames.insert(t.FromNames.begin(), n->Name);
        }
        t.FromIndex = IndexInParent(aNode);
        t.DeletedAt = aWhen;
        Node& parent = *aNode.Parent;
        KeptMessages kept(&parent);
        OwnMessage(aNode); // in the bin there's no stage before it
        auto& siblings = parent.Children;
        t.Item = std::move(siblings[t.FromIndex]);
        siblings.erase(siblings.begin() + static_cast<std::ptrdiff_t>(t.FromIndex));
        t.Item->Parent = nullptr;
        kept.Restore();
        m_Trash.insert(m_Trash.begin(), std::move(t));
        return {};
    }

    Result Tree::CopyToTrash(const Node& aNode, const std::string& aWhen)
    {
        if (!aNode.Parent) return Result::Fail(TR("The top level can't be deleted."));
        auto copy = CopyFields(aNode, nullptr);
        copy->Id        = NewId();
        copy->Favourite = false;
        copy->Hotkey    = {};
        copy->LinkFile.clear();
        copy->Pack.reset();
        if (copy->SameMessage) // in the bin there's no stage before it
        {
            copy->Lines       = MessageOf(aNode).Lines;
            copy->RandomLine  = MessageOf(aNode).RandomLine;
            copy->SameMessage = false;
        }
        TrashItem t;
        t.From = SectionOf(aNode);
        for (const Node* n = aNode.Parent; n && n->Parent; n = n->Parent)
        {
            t.FromIds.insert(t.FromIds.begin(), n->Id);
            t.FromNames.insert(t.FromNames.begin(), n->Name);
        }
        t.FromIndex = IndexInParent(aNode) + 1;
        t.DeletedAt = aWhen;
        t.Item      = std::move(copy);
        m_Trash.insert(m_Trash.begin(), std::move(t));
        return {};
    }

    int Tree::TrashIndexOf(uint64_t aId) const
    {
        for (size_t i = 0; i < m_Trash.size(); i++)
            if (aId != 0 && m_Trash[i].Item->Id == aId) return static_cast<int>(i);
        return -1;
    }

    bool Tree::OriginalFolderExists(size_t aIndex) const
    {
        if (aIndex >= m_Trash.size()) return false;
        const TrashItem& t = m_Trash[aIndex];
        // A chain's macro always came from a chain (never from the Chains node itself), and a stage from
        // a schedule chain.
        const bool grouped = t.From == ESection::Chains || t.From == ESection::ScheduleChains;
        if (t.FromIds.empty()) return !(grouped && t.Item->IsMacro());
        const Node* f = Find(t.FromIds.back());
        if (!f || !f->IsFolder() || SectionOf(*f) != t.From) return false;
        return !grouped || !f->IsPlainFolder() == t.Item->IsMacro();
    }

    std::string Tree::FromPathText(const TrashItem& aItem)
    {
        if (aItem.FromNames.empty())
            return aItem.From == ESection::Chains      ? TR("the top of Chains")
                 : aItem.From == ESection::ScheduleChains ? TR("the top of Schedule Chains")
                 : aItem.From == ESection::Scheduled ? TR("the top of Scheduled") : TR("the top level");
        std::string s = aItem.From == ESection::Chains      ? TR("Chains")
                      : aItem.From == ESection::ScheduleChains ? TR("Schedule Chains")
                      : aItem.From == ESection::Scheduled ? TR("Scheduled") : "";
        for (const std::string& n : aItem.FromNames) s += (s.empty() ? "" : " > ") + n;
        return s;
    }

    Result Tree::Restore(size_t aIndex, ERestoreTo aTo)
    {
        if (aIndex >= m_Trash.size()) return Result::Fail(TR("That item is no longer in the trash bin."));
        TrashItem& t = m_Trash[aIndex];
        Node& item = *t.Item;
        // A chain's macro (or a stage) sent to the top level goes to the library's (it can't be loose
        // in the Chains tree); everything else goes back into its own tree.
        const bool chainMacro = (t.From == ESection::Chains || t.From == ESection::ScheduleChains) && item.IsMacro();
        Node* top  = chainMacro && aTo == ERestoreTo::TopLevel ? m_Root.get() : &Top(t.From);
        Node* dest = top;
        bool atOriginalPlace = false;
        if (aTo == ERestoreTo::Original)
        {
            if (!OriginalFolderExists(aIndex))
                return Result::Fail(Localization::Fmt(chainMacro ? TR("The chain it came from (%s) no longer exists.")
                                                                 : TR("The folder it came from (%s) no longer exists."),
                                                      FromPathText(t).c_str()));
            if (!t.FromIds.empty()) dest = Find(t.FromIds.back());
            atOriginalPlace = true;
        }
        else if (aTo == ERestoreTo::RecreateFolders)
        {
            // The old path's folders keep their old levels, so the item fits as it did. Walk down it:
            // reuse a folder with the same id, or else the same name, or else recreate it.
            // A macro has no height, but a file can list more folders for it than there can be (SEC-090).
            if (static_cast<int>(t.FromIds.size()) + FolderHeight(item) > kMaxFolderDepth)
                return Result::Fail(Localization::Fmt(TR("Restored there, folders would be nested more than %d levels deep. "
                                                         "Restore it to the top level instead."), kMaxFolderDepth));
            if (chainMacro && t.FromIds.empty())
                return Result::Fail(TR("It has no chain to go back into. Restore it to the top level instead."));
            for (size_t i = 0; i < t.FromIds.size(); i++)
            {
                // A chain's macro: the last one on its way is its chain (a stage's: its schedule chain).
                const EGroup wanted = !chainMacro || i + 1 != t.FromIds.size() ? EGroup::Folder
                                    : t.From == ESection::Chains ? EGroup::Chain : EGroup::Series;
                const std::string want = !CleanName(t.FromNames[i]).empty() ? CleanName(t.FromNames[i])
                                       : wanted == EGroup::Chain ? std::string(TR("Restored chain"))
                                       : wanted == EGroup::Series ? std::string(TR("Restored schedule chain")) : std::string(TR("Restored folder"));
                Node* next = nullptr;
                for (const auto& c : dest->Children)
                    if (c->IsFolder() && GroupOf(*c) == wanted && c->Id == t.FromIds[i]) next = c.get();
                if (!next)
                    for (const auto& c : dest->Children)
                        if (c->IsFolder() && GroupOf(*c) == wanted && Lower(c->Name) == Lower(want)) next = c.get();
                if (!next)
                {
                    auto folder = std::make_unique<Node>();
                    // A folder rebuilt for a restore never takes the reserved Examples id: it isn't
                    // the Examples folder, only a place for the restored item.
                    folder->Id       = t.FromIds[i] == 0 || t.FromIds[i] == kReservedExamplesId || IdInUse(t.FromIds[i])
                                           ? NewId() : t.FromIds[i];
                    if (m_UsedIdsReady) m_UsedIds.insert(folder->Id); // an old id back in use
                    folder->Type     = ENodeType::Folder;
                    folder->Chain    = wanted == EGroup::Chain;
                    folder->Series   = wanted == EGroup::Series;
                    // A name a chain or folder already has there: " (2)", as for any restore.
                    folder->Name     = FreeName(*dest, ENodeType::Folder, want);
                    folder->Parent   = dest;
                    folder->Expanded = true;
                    next = folder.get();
                    dest->Children.push_back(std::move(folder));
                }
                dest = next;
            }
        }

        if (item.IsFolder() && FolderLevel(*dest) + FolderHeight(item) > kMaxFolderDepth)
            return Result::Fail(Localization::Fmt(TR("Restored there, folders would be nested more than %d levels deep. "
                                                     "Restore it to the top level instead."), kMaxFolderDepth));
        if (const std::string full = FullRefusal(*dest); !full.empty()) return Result::Fail(full);

        Result r;
        const std::string name = FreeName(*dest, item.Type, item.Name);
        if (name != item.Name)
        {
            r.Note = Localization::Fmt(item.Type == ENodeType::Folder
                                           ? TR("There was already a folder called \"%s\" there, so it was restored as \"%s\".")
                                           : TR("There was already a macro called \"%s\" there, so it was restored as \"%s\"."),
                                       item.Name.c_str(), name.c_str());
            item.Name = name;
        }
        const size_t at = atOriginalPlace ? std::min(t.FromIndex, dest->Children.size()) : dest->Children.size();
        if (item.IsMacro()) FitSection(item, *dest, t.From, at); // a stage back in the library has no timer
        item.Parent = dest;
        r.Target = &item;
        KeptMessages kept(dest);
        dest->Children.insert(dest->Children.begin() + static_cast<std::ptrdiff_t>(at), std::move(t.Item));
        kept.Restore();
        for (Node* f = dest; f; f = f->Parent) f->Expanded = true;
        m_Trash.erase(m_Trash.begin() + static_cast<std::ptrdiff_t>(aIndex));
        return r;
    }

    Result Tree::DeleteFromTrash(size_t aIndex)
    {
        if (aIndex >= m_Trash.size()) return Result::Fail(TR("That item is no longer in the trash bin."));
        m_Trash.erase(m_Trash.begin() + static_cast<std::ptrdiff_t>(aIndex));
        return {};
    }

    json Tree::ToJson(const char* aKind) const
    {
        json root = json::object();
        json children = json::array();
        for (const auto& c : m_Root->Children) children.push_back(NodeJson(*c));
        root["children"] = std::move(children);
        MergeExtra(root, m_RootExtra);
        json out{{"format", Format()}, {"saved_by", CHATMSG_VER_TEXT}, {"kind", aKind ? aKind : "library"},
                 {"root", std::move(root)}};
        MergeExtra(out, m_Root->Extra);
        // The pinned order is yours: saved with the library and its backups, never in an export.
        // Ids that are gone, in the bin or no longer a favourite are left out.
        if (!m_Pinned.empty() && (!aKind || std::string(aKind) == "library"))
        {
            json pinned = json::array();
            for (uint64_t id : m_Pinned)
            {
                const Node* n = Find(id);
                if (n && n->Favourite) pinned.push_back(IdToString(id));
            }
            if (!pinned.empty()) out["pinned"] = std::move(pinned);
        }
        // The bin, newest first: library items under "trash", the Chains tree's in the "chains"
        // section's own list, so an older build never meets a chain in its bin (it keeps the
        // whole "chains" section as a newer version's field, or drops it: docs/design.md). The
        // Scheduled and Schedule Chains trees' are in their sections', by the same rule.
        json trash = json::array(), chainTrash = json::array(), scheduledTrash = json::array(), seriesTrash = json::array();
        for (const TrashItem& t : m_Trash)
        {
            json ids = json::array();
            for (uint64_t id : t.FromIds) ids.push_back(IdToString(id));
            json je{{"item", NodeJson(*t.Item)}, {"from_ids", std::move(ids)}, {"from_names", t.FromNames},
                    {"from_index", t.FromIndex}, {"deleted_at", t.DeletedAt}};
            MergeExtra(je, t.Extra);
            (t.From == ESection::Chains ? chainTrash : t.From == ESection::Scheduled ? scheduledTrash
             : t.From == ESection::ScheduleChains ? seriesTrash : trash).push_back(std::move(je));
        }
        if (!trash.empty()) out["trash"] = std::move(trash);
        // "chains", "scheduled" and "schedule_chains": their trees, only when there's something in them (or in their bin).
        const auto section = [](const Node& aTop, json& aTrash, const Extra& aExtra)
        {
            json s = json::object();
            json children = json::array();
            for (const auto& c : aTop.Children) children.push_back(NodeJson(*c));
            s["children"] = std::move(children);
            if (!aTrash.empty()) s["trash"] = std::move(aTrash);
            MergeExtra(s, aExtra);
            return s;
        };
        if (HasChains()) out["chains"] = section(*m_Chains, chainTrash, m_ChainsExtra);
        if (HasScheduled()) out["scheduled"] = section(*m_Scheduled, scheduledTrash, m_ScheduledExtra);
        if (HasScheduleChains()) out["schedule_chains"] = section(*m_ScheduleChains, seriesTrash, m_ScheduleChainsExtra);
        return out;
    }

    bool Tree::FromJson(const json& aJson, std::vector<std::string>* aWarnings)
    {
        if (!aJson.is_object()) return false;
        auto root = aJson.find("root");
        if (root == aJson.end() || !root->is_object()) return false;

        // "format" is untrusted. Null, text, an object or an array isn't a file we can read.
        // Missing (a hand-written file) or below 1: read as format 1, the first one. A number
        // too big for an int is a newer one (never narrowed, so it can't read as old).
        auto jf = aJson.find("format");
        if (jf != aJson.end() && !jf->is_number() && !jf->is_boolean()) return false;
        int format = 1; // missing: a hand-written file, read as the first format
        if (jf != aJson.end())
        {
            constexpr double kMaxFormat = 1000000.0;
            const double f = jf->is_boolean() ? (jf->get<bool>() ? 1.0 : 0.0) : jf->get<double>();
            format = f >= kMaxFormat ? static_cast<int>(kMaxFormat) : f < 1.0 ? 1 : static_cast<int>(f);
        }
        // A newer format is told by the caller (FromNewerVersion): read-only for the library, a
        // warning for an import.
        const std::string savedBy = ChatLine::ControlsToSpaces(CutUtf8(StringField(aJson, "saved_by"), 64));

        auto fresh = std::make_unique<Node>();
        fresh->Type = ENodeType::Folder;
        Parser p;
        p.Warnings = aWarnings;
        p.Format   = format;
        p.ParseChildren(*root, *fresh, 0);
        fresh->Extra = p.KeepExtra(aJson, kTopKeys, nullptr);
        Extra rootExtra = p.KeepExtra(*root, kRootKeys, nullptr);

        // The Chains tree (docs/design.md, "Chained macros"), with the same parser so an id can't
        // be in both trees.
        auto chainsNode = NewTopNode(kChainsNodeId);
        Extra chainsExtra;
        auto jch = aJson.find("chains");
        const bool haveChains = jch != aJson.end() && jch->is_object();
        if (haveChains)
        {
            p.Section = ESection::Chains;
            p.ParseChildren(*jch, *chainsNode, 0);
            p.Section = ESection::Library;
            chainsExtra = p.KeepExtra(*jch, kChainsKeys, nullptr);
        }
        else if (jch != aJson.end()) p.Warn(TR("Skipped the chains: they weren't saved in a form this version can read."));

        // The Scheduled tree (docs/design.md, "Scheduled macros"), the same way.
        auto scheduledNode = NewTopNode(kScheduledNodeId);
        Extra scheduledExtra;
        auto jsc = aJson.find("scheduled");
        const bool haveScheduled = jsc != aJson.end() && jsc->is_object();
        if (haveScheduled)
        {
            p.Section = ESection::Scheduled;
            p.ParseChildren(*jsc, *scheduledNode, 0);
            p.Section = ESection::Library;
            scheduledExtra = p.KeepExtra(*jsc, kScheduledKeys, nullptr);
        }
        else if (jsc != aJson.end()) p.Warn(TR("Skipped the scheduled macros: they weren't saved in a form this version can read."));

        // The Schedule Chains tree (docs/design.md, "Schedule chains"), the same way.
        auto seriesNode = NewTopNode(kScheduleChainsNodeId);
        Extra seriesExtra;
        auto jsr = aJson.find("schedule_chains");
        const bool haveSeries = jsr != aJson.end() && jsr->is_object();
        if (haveSeries)
        {
            p.Section = ESection::ScheduleChains;
            p.ParseChildren(*jsr, *seriesNode, 0);
            p.Section = ESection::Library;
            seriesExtra = p.KeepExtra(*jsr, kScheduleChainsKeys, nullptr);
        }
        else if (jsr != aJson.end()) p.Warn(TR("Skipped the schedule chains: they weren't saved in a form this version can read."));

        // The trash bin, parsed with the same parser so an id can't be both in the tree and the bin.
        std::vector<TrashItem> trash;
        const auto readTrash = [&](const json& aList, ESection aFrom, std::vector<TrashItem>& aOut)
        {
            for (const json& je : aList)
            {
                if (!je.is_object()) continue;
                auto item = je.find("item");
                if (item == je.end() || !item->is_object()) continue;
                TrashItem t;
                auto ids   = je.find("from_ids");
                auto names = je.find("from_names");
                const bool paired  = ids != je.end() && ids->is_array() && names != je.end() && names->is_array() && ids->size() == names->size();
                const bool tooLong = paired && ids->size() > static_cast<size_t>(kMaxParseDepth); // more than a file's folders are read to
                if (paired && !tooLong)
                {
                    for (size_t i = 0; i < ids->size(); i++)
                    {
                        const json& ji = (*ids)[i];
                        const json& jn = (*names)[i];
                        t.FromIds.push_back(ji.is_string() ? IdFromString(ji.get<std::string>()) : 0);
                        t.FromNames.push_back(jn.is_string() ? jn.get<std::string>() : std::string());
                    }
                }
                auto idx = je.find("from_index");
                if (idx != je.end() && idx->is_number_unsigned()) t.FromIndex = idx->get<size_t>();
                t.DeletedAt = StringField(je, "deleted_at");
                t.Extra     = p.KeepExtra(je, kTrashKeys, nullptr);
                t.From      = aFrom;
                Node holder;
                holder.Type = ENodeType::Folder;
                // From the Chains tree, a macro came from a chain and anything else from the top
                // or a folder there: the holder stands in for that place.
                // The same for a stage and its schedule chain.
                holder.Chain  = aFrom == ESection::Chains && StringField(*item, "type") == "macro";
                holder.Series = aFrom == ESection::ScheduleChains && StringField(*item, "type") == "macro";
                p.Section = aFrom;
                p.ParseNode(*item, holder, static_cast<int>(t.FromIds.size())); // in place: no json copy
                p.Section = ESection::Library;
                if (holder.Children.empty()) continue;
                t.Item = std::move(holder.Children.front());
                t.Item->Parent = nullptr;
                if (tooLong)
                    p.Warn(Localization::Fmt(TR("\"%s\" in the trash bin: the list of folders it came from was too long and was removed."),
                                             t.Item->Name.c_str()));
                aOut.push_back(std::move(t));
            }
        };
        auto jt = aJson.find("trash");
        if (jt != aJson.end() && jt->is_array()) readTrash(*jt, ESection::Library, trash);
        const auto addSectionTrash = [&](const json& aSection, ESection aFrom)
        {
            auto jst = aSection.find("trash");
            if (jst == aSection.end() || !jst->is_array()) return;
            // Both lists are newest first: merge them by when they were deleted (the times are
            // all "YYYY-MM-DDTHH:MM:SSZ", so text order is time order), library items first on a tie.
            std::vector<TrashItem> more;
            readTrash(*jst, aFrom, more);
            std::vector<TrashItem> merged;
            merged.reserve(trash.size() + more.size());
            size_t a = 0, b = 0;
            while (a < trash.size() || b < more.size())
            {
                const bool takeB = a >= trash.size() || (b < more.size() && more[b].DeletedAt > trash[a].DeletedAt);
                merged.push_back(std::move(takeB ? more[b++] : trash[a++]));
            }
            trash = std::move(merged);
        };
        if (haveChains) addSectionTrash(*jch, ESection::Chains);
        if (haveScheduled) addSectionTrash(*jsc, ESection::Scheduled);
        if (haveSeries) addSectionTrash(*jsr, ESection::ScheduleChains);

        // "pinned": a list of 16-digit hex ids. Anything else, a repeat or an id with nothing
        // behind it is skipped, and more than kMaxPinned are cut (QuickLists shows only favourites).
        std::vector<uint64_t> pinned;
        auto jp = aJson.find("pinned");
        if (jp != aJson.end() && jp->is_array())
        {
            for (const json& ji : *jp)
            {
                if (pinned.size() >= kMaxPinned) break;
                if (!ji.is_string()) continue;
                const uint64_t id = IdFromString(ji.get<std::string>());
                if (id != 0 && std::find(pinned.begin(), pinned.end(), id) == pinned.end()) pinned.push_back(id);
            }
        }

        m_Root    = std::move(fresh);
        m_Chains  = std::move(chainsNode);
        m_ChainsExtra = std::move(chainsExtra);
        m_Scheduled      = std::move(scheduledNode);
        m_ScheduledExtra = std::move(scheduledExtra);
        m_ScheduleChains      = std::move(seriesNode);
        m_ScheduleChainsExtra = std::move(seriesExtra);
        m_Pinned  = std::move(pinned);
        m_Trash   = std::move(trash);
        m_RootExtra  = std::move(rootExtra);
        m_FormatRead = format;
        m_SavedBy    = savedBy;
        // The parser saw every id kept in the tree and the bin: NewId starts from those instead of
        // walking the tree once per new id, which froze the game on many id-less nodes (SEC-017).
        m_UsedIds      = std::move(p.SeenIds);
        m_UsedIdsReady = true;
        if (!p.NeedIdNodes.empty())
        {
            for (Node* n : p.NeedIdNodes) n->Id = NewId();
            if (aWarnings) aWarnings->push_back(Localization::Fmt(NewIdsFormat(), p.NeedIdNodes.size()));
        }
        if (aWarnings && p.Dropped) aWarnings->push_back(MoreWarnings(p.Dropped));
        return true;
    }

    const char* NewIdsFormat() { return TR("Gave new ids to %zu item(s) with a missing or repeated id."); }

    bool IsNewIdsWarning(const std::string& aWarning)
    {
        // The text around the number, in the language it was made in (the active one).
        const std::string f = NewIdsFormat();
        const size_t at = f.find("%zu");
        if (at == std::string::npos) return false;
        const std::string before = f.substr(0, at), after = f.substr(at + 3);
        return aWarning.size() > before.size() + after.size() && aWarning.compare(0, before.size(), before) == 0 &&
               aWarning.compare(aWarning.size() - after.size(), after.size(), after) == 0;
    }

    std::string MoreWarnings(size_t aCount)
    {
        return Localization::Fmt(TR("...and %zu more problem(s) like these."), aCount);
    }
}

namespace
{
    void CollectHotkey(MacroTree::Node& aNode, const Hotkey::Combo& aCombo, std::vector<MacroTree::Node*>& aOut)
    {
        for (const auto& c : aNode.Children)
        {
            if (c->IsMacro() && c->Hotkey == aCombo) aOut.push_back(c.get());
            else if (c->IsFolder()) CollectHotkey(*c, aCombo, aOut);
        }
    }
}

std::vector<MacroTree::Node*> MacroTree::Tree::MacrosWithHotkey(const Hotkey::Combo& aCombo) const
{
    std::vector<Node*> out;
    if (!aCombo.Empty()) CollectHotkey(*m_Root, aCombo, out);
    return out;
}

uint8_t MacroTree::GameModeOfMapType(uint32_t aMapType)
{
    switch (aMapType)
    {
    case 2: case 3: case 6: case 8:                                  // PvP, GvG, Tournament, UserTournament
        return GM_PvP;
    case 9: case 10: case 11: case 12: case 13: case 14: case 15: case 18: // WvW maps, Edge of the Mists, lounge
        return GM_WvW;
    case 4: case 5: case 7: case 16: case 17:                        // Instance, Public, Tutorial, PublicMini, BigBattle
        return GM_PvE;
    default:                                                         // redirect, character creation, unknown
        return GM_None;
    }
}

MacroTree::Reach MacroTree::ReachOf(const Node& aNode) { return ReachBelow(aNode, nullptr); }

MacroTree::Reach MacroTree::ReachBelow(const Node& aNode, const Node* aStop)
{
    Reach r;
    for (const Node* n = &aNode; n && n != aStop; n = n->Parent)
    {
        // GM_None in a file means "not set": every mode, as for a macro.
        const uint8_t modes = n->GameModes == GM_None ? static_cast<uint8_t>(GM_All) : n->GameModes;
        r.Modes = static_cast<uint8_t>(r.Modes & modes);
        if (n->MapIds.empty()) continue;
        std::vector<int> own;
        for (int id : n->MapIds)
            if (id > 0) own.push_back(id); // only real ids can match a map
        std::sort(own.begin(), own.end());
        own.erase(std::unique(own.begin(), own.end()), own.end());
        if (r.AnyMap)
        {
            r.AnyMap = false;
            r.Maps   = std::move(own);
        }
        else
        {
            std::vector<int> both;
            std::set_intersection(r.Maps.begin(), r.Maps.end(), own.begin(), own.end(), std::back_inserter(both));
            r.Maps = std::move(both);
        }
    }
    return r;
}

bool MacroTree::HasFilter(const Node& aNode)
{
    const uint8_t modes = aNode.GameModes == GM_None ? static_cast<uint8_t>(GM_All) : aNode.GameModes;
    return modes != GM_All || !aNode.MapIds.empty();
}

bool MacroTree::IsActive(const Node& aNode, uint8_t aMode, uint32_t aMapId)
{
    const Reach r = ReachOf(aNode);
    if (r.Modes != GM_All && (r.Modes & aMode) == 0) return false;
    if (r.AnyMap) return true;
    return aMapId > 0 && aMapId <= static_cast<uint32_t>(INT32_MAX) &&
           std::binary_search(r.Maps.begin(), r.Maps.end(), static_cast<int>(aMapId));
}

bool MacroTree::NeverActive(const Node& aNode) { return ReachOf(aNode).Never(); }

bool MacroTree::FiltersOverlap(const Node& aA, const Node& aB)
{
    const Reach a = ReachOf(aA);
    const Reach b = ReachOf(aB);
    if (a.Never() || b.Never() || (a.Modes & b.Modes) == 0) return false;
    if (a.AnyMap || b.AnyMap) return true;
    std::vector<int> both;
    std::set_intersection(a.Maps.begin(), a.Maps.end(), b.Maps.begin(), b.Maps.end(), std::back_inserter(both));
    return !both.empty();
}

void MacroTree::TreeCopier::Start(const Tree& aSource)
{
    Cancel();
    m_Source = &aSource;
    m_Copy   = std::make_shared<Tree>();
    m_Copy->m_Root      = CopyFields(*aSource.m_Root, nullptr);
    m_Copy->m_Chains    = CopyFields(*aSource.m_Chains, nullptr);
    m_Copy->m_RootExtra = aSource.m_RootExtra;
    m_Copy->m_ChainsExtra = aSource.m_ChainsExtra;
    m_Copy->m_Scheduled = CopyFields(*aSource.m_Scheduled, nullptr);
    m_Copy->m_ScheduledExtra = aSource.m_ScheduledExtra;
    m_Copy->m_ScheduleChains = CopyFields(*aSource.m_ScheduleChains, nullptr);
    m_Copy->m_ScheduleChainsExtra = aSource.m_ScheduleChainsExtra;
    m_Copy->m_FormatRead = aSource.m_FormatRead;
    m_Copy->m_SavedBy   = aSource.m_SavedBy;
    m_Copy->m_Pinned    = aSource.m_Pinned;
    m_Copy->m_Trash.reserve(aSource.m_Trash.size());
    m_Stack.push_back({aSource.m_Root.get(), m_Copy->m_Root.get(), 0});
}

bool MacroTree::TreeCopier::Step(size_t aNodes)
{
    if (!m_Source) return false;
    if (m_Done) return true;
    while (aNodes > 0)
    {
        if (!m_Stack.empty())
        {
            Frame& f = m_Stack.back();
            if (f.Next >= f.Src->Children.size())
            {
                m_Stack.pop_back();
                continue;
            }
            const Node& src = *f.Src->Children[f.Next++];
            Node* parent = f.Dst;
            parent->Children.push_back(CopyFields(src, parent));
            Node* dst = parent->Children.back().get();
            aNodes--;
            if (!src.Children.empty()) m_Stack.push_back({&src, dst, 0}); // f is not used after this
            continue;
        }
        constexpr ESection kOtherTrees[] = {ESection::Chains, ESection::Scheduled, ESection::ScheduleChains};
        if (m_NextTree < static_cast<int>(std::size(kOtherTrees))) // the library is done: then the others, one by one
        {
            const ESection next = kOtherTrees[m_NextTree++];
            m_Stack.push_back({&m_Source->Top(next), &m_Copy->Top(next), 0});
            continue;
        }
        if (m_TrashNext < m_Source->m_Trash.size())
        {
            const TrashItem& src = m_Source->m_Trash[m_TrashNext++];
            TrashItem t;
            t.Item      = CopyFields(*src.Item, nullptr);
            t.FromIds   = src.FromIds;
            t.FromNames = src.FromNames;
            t.FromIndex = src.FromIndex;
            t.DeletedAt = src.DeletedAt;
            t.Extra     = src.Extra;
            t.From      = src.From;
            Node* dst = t.Item.get();
            m_Copy->m_Trash.push_back(std::move(t));
            aNodes--;
            if (!src.Item->Children.empty()) m_Stack.push_back({src.Item.get(), dst, 0});
            continue;
        }
        m_Done = true;
        return true;
    }
    return false;
}

std::shared_ptr<MacroTree::Tree> MacroTree::TreeCopier::Take()
{
    if (!m_Source || !m_Done) return nullptr;
    std::shared_ptr<Tree> out = std::move(m_Copy);
    Cancel();
    return out;
}

void MacroTree::TreeCopier::Cancel()
{
    m_Source = nullptr;
    m_Copy.reset();
    m_Stack.clear();
    m_NextTree  = 0;
    m_TrashNext = 0;
    m_Done      = false;
}
