// SPDX-License-Identifier: LGPL-3.0-only
#include "PackCheck.h"

#include <memory>
#include <utility>

#include <nlohmann/json.hpp>

#include "Advanced.h"
#include "ChatLine.h"
#include "CodePage.h"
#include "Exchange.h"
#include "MacroTree.h"
#include "PasteRules.h"
#include "Placeholders.h"
#include "Schedule.h"
#include "SendPlan.h"

using namespace MacroTree;
using nlohmann::json;

namespace
{
    // Windows' number for UTF-8: SendPlan finds no character missing from it, so what it still
    // refuses is wrong on every PC.
    constexpr unsigned kUtf8 = 65001;
    constexpr unsigned kWestern = 1252; // Western Europe and the Americas

    // Errors for the submitter, at most kMaxErrors of at most kMaxErrorBytes; the rest is only
    // counted. They go into a comment on GitHub, which has a limit.
    class ErrorList
    {
    public:
        void Add(std::string aText)
        {
            if (m_Items.size() >= PackCheck::kMaxErrors) { m_More++; return; }
            if (aText.size() > PackCheck::kMaxErrorBytes)
            {
                size_t cut = PackCheck::kMaxErrorBytes;
                while (cut > 0 && (static_cast<unsigned char>(aText[cut]) & 0xC0) == 0x80) cut--; // not inside a character
                aText.resize(cut);
                aText += "...";
            }
            m_Items.push_back(std::move(aText));
        }
        bool Empty() const { return m_Items.empty(); }
        std::vector<std::string> Take()
        {
            if (m_More > 0) m_Items.push_back("...and " + std::to_string(m_More) + " more.");
            m_More = 0;
            return std::move(m_Items);
        }

    private:
        std::vector<std::string> m_Items;
        size_t                   m_More = 0;
    };

    constexpr ESection kSections[] = {ESection::Library, ESection::Chains, ESection::Scheduled, ESection::ScheduleChains};

    // Every item below aTop with its path ("Raids > Pull"). Called only for a tree the import read
    // without a warning, so it's at most kMaxFolderDepth folders deep.
    template <typename N, typename Fn>
    void ForEach(N& aTop, const std::string& aPath, const Fn& aFn)
    {
        for (const auto& child : aTop.Children)
        {
            const std::string path = aPath.empty() ? child->Name : aPath + " > " + child->Name;
            aFn(*child, path);
            ForEach(static_cast<N&>(*child), path, aFn);
        }
    }

    template <typename T, typename Fn>
    void ForEachItem(T& aTree, const Fn& aFn)
    {
        for (const ESection s : kSections) ForEach(aTree.Top(s), std::string(), aFn);
    }

    void CheckName(const std::string& aName, ErrorList& aErrors)
    {
        std::string valid = aName;
        if (ChatLine::RepairUtf8(valid)) aErrors.Add("The pack's name isn't valid text.");
        else if (aName.size() > kMaxNameLength)
            aErrors.Add("The pack's name is too long: a folder's name has room for " + std::to_string(kMaxNameLength) +
                        " bytes (fewer characters in some languages).");
        else if (aName.empty() || Tree::CleanName(aName) != aName)
            aErrors.Add("The pack's name is empty or has spaces around it.");
    }

    // Whether a whisper's recipient has any text of its own, beside what placeholders fill in: a name.
    bool HasWrittenName(const std::string& aRecipient)
    {
        Placeholders::Context any;
        any.Random  = [](long long aMin, long long) { return aMin; };
        any.MapName = [](std::string& aName, std::string&) { aName = "X"; return true; };
        const Placeholders::Result r = Placeholders::Expand(aRecipient, any);
        if (!r.Error.empty()) return true; // it can't be sent either
        for (size_t i = 0; i < r.Text.size(); i++)
            if (!r.FromValue[i] && r.Text[i] != ' ') return true;
        return false;
    }

    // A scheduled macro's or a schedule chain's sound.
    void CheckSound(const Sound::Choice& aSound, const std::string& aPath, ErrorList& aErrors)
    {
        if (aSound.Use != Sound::EUse::On) return;
        if (Sound::IsNewer(aSound.Name)) aErrors.Add(aPath + ": its sound is from a newer version of the addon.");
        else if (Sound::IsFile(aSound.Name))
            aErrors.Add(aPath + ": its sound is a file of yours (" + Sound::Label(aSound.Name) + "), and nobody else has it. "
                        "Pick Default or one of Windows' sounds.");
    }

    void CheckSeries(const Node& aSeries, const std::string& aPath, ErrorList& aErrors)
    {
        if (aSeries.Start.Kind == ScheduleChain::EStart::Unknown)
            aErrors.Add(aPath + ": its start time is from a newer version of the addon.");
        CheckSound(aSeries.SeriesSound, aPath, aErrors);
    }

    void CheckMacro(const Node& aMacro, const std::string& aPath, ErrorList& aErrors)
    {
        if (aMacro.SameMessage) return; // its message is an earlier stage's, checked there
        if (aMacro.Schedule.Kind == Schedule::EKind::Unknown)
            aErrors.Add(aPath + ": its schedule is from a newer version of the addon.");
        if (aMacro.Schedule.IsSet()) CheckSound(aMacro.Schedule.Sound, aPath, aErrors);
        bool anyText = false;
        for (size_t i = 0; i < aMacro.Lines.size(); i++)
        {
            Line line = aMacro.Lines[i];
            const std::string where = aPath + ", line " + std::to_string(i + 1) + ": ";
            if (!line.UnknownChannel.empty())
            {
                aErrors.Add(where + "its channel is from a newer version of the addon.");
                continue;
            }
            const bool whisper = line.Channel == EChannel::Whisper;
            if (Placeholders::UsesRemoved(line.Message) || (whisper && Placeholders::UsesRemoved(line.WhisperTo)))
            {
                aErrors.Add(where + "{txt} and {json} aren't available any more.");
                continue;
            }
            if (whisper && HasWrittenName(line.WhisperTo))
                aErrors.Add(where + "it's a whisper to a name. Leave the name empty, so each player fills in their own.");
            if (line.Message.empty()) continue;
            anyText = true;
            // As a send checks it. A whisper without a name is fine here: the player fills it in.
            if (whisper && line.WhisperTo.empty()) line.WhisperTo = "X";
            const std::string error = SendPlan::Build({line}, true, {}, kUtf8).Error;
            if (!error.empty())
            {
                const std::string own = "Line 1: "; // its number in the one-line macro
                aErrors.Add(where + (error.compare(0, own.size(), own) == 0 ? error.substr(own.size()) : error));
            }
        }
        if (!anyText) aErrors.Add(aPath + ": it has nothing to send.");
    }

    // "1 hotkey was", "3 hotkeys were".
    std::string CountText(size_t aCount, const std::string& aThing)
    {
        return std::to_string(aCount) + " " + aThing + (aCount == 1 ? " was" : "s were");
    }

    // Takes out what a pack never brings: hotkeys, favourite marks, colours this version doesn't
    // know and fields of a newer version. (Link files went while it was read, and ExportAll leaves
    // out ids and saved_by.)
    void Clean(Tree& aTree, std::vector<std::string>& aCleaned)
    {
        size_t hotkeys = 0, favourites = 0, colours = 0, details = 0;
        const auto drop = [&details](Extra& aExtra) {
            if (!aExtra) return;
            details += aExtra->size();
            aExtra.reset();
        };
        ForEachItem(aTree, [&](Node& aItem, const std::string&) {
            if (!aItem.Hotkey.Empty()) hotkeys++;
            aItem.Hotkey = {};
            if (aItem.Favourite) favourites++;
            aItem.Favourite = false;
            aItem.Pack.reset(); // without a word: the packs repository writes the pack's own
            if (HasUnknownColour(aItem)) { colours++; aItem.Colour.clear(); }
            drop(aItem.Extra);
            drop(aItem.Schedule.Extra);
            drop(aItem.Stage.Extra);
            drop(aItem.Start.Extra);
            for (Line& l : aItem.Lines) drop(l.Extra);
        });
        if (hotkeys > 0) aCleaned.push_back(CountText(hotkeys, "hotkey") + " taken out: players choose their own.");
        if (favourites > 0) aCleaned.push_back(CountText(favourites, "favourite mark") + " taken out.");
        if (colours > 0) aCleaned.push_back(CountText(colours, "folder colour") + " taken out: this version doesn't know it.");
        if (details > 0) aCleaned.push_back(CountText(details, "detail") + " this version doesn't know taken out.");
    }

    // Gives a section its one folder with the pack's name: a single folder is renamed, anything else
    // goes into a new one. False when that would nest folders too deep.
    bool Shape(Tree& aTree, ESection aSection, const std::string& aName, std::vector<std::string>& aCleaned)
    {
        Node& top = aTree.Top(aSection);
        if (top.Children.empty()) return true;
        if (Node& only = *top.Children.front(); top.Children.size() == 1 && only.IsPlainFolder())
        {
            if (only.Name == aName) return true;
            aCleaned.push_back("The folder \"" + only.Name + "\" was renamed to the pack's name.");
            only.Name = aName; // nothing beside it, so the name is free
            return true;
        }
        for (const auto& c : top.Children)
            if (Tree::FolderHeight(*c) >= kMaxFolderDepth) return false;
        // Taken out first, so the new folder's name can't clash with one of them.
        std::vector<std::unique_ptr<Node>> items = std::move(top.Children);
        top.Children.clear();
        Node* folder = aTree.AddFolder(&top, aName).Target;
        if (!folder) return false;
        for (auto& item : items)
        {
            item->Parent = folder;
            folder->Children.push_back(std::move(item));
        }
        aCleaned.push_back("Everything in it was put into one folder with the pack's name.");
        return true;
    }

    // The top items of every section as an export, without what the import fills in by itself: so
    // the same pack is always the same file.
    json ExportAll(const Tree& aTree)
    {
        std::vector<const Node*> all;
        for (const ESection s : kSections)
            for (const auto& c : aTree.Top(s).Children) all.push_back(c.get());
        json out = Exchange::ExportJson(all);
        out.erase("saved_by");
        std::vector<json*> stack;
        const auto push = [&stack](json& aHolder) {
            if (const auto children = aHolder.find("children"); children != aHolder.end())
                for (json& c : *children) stack.push_back(&c);
        };
        for (const char* section : {"root", "chains", "scheduled", "schedule_chains"})
            if (const auto part = out.find(section); part != out.end()) push(*part);
        while (!stack.empty())
        {
            json& item = *stack.back();
            stack.pop_back();
            item.erase("id");
            item.erase("expanded");
            push(item);
        }
        return out;
    }

    // What a reviewer should know that takes the addon's rules to see.
    std::vector<PackCheck::Point> Points(const Tree& aTree)
    {
        std::vector<PackCheck::Point> out;
        size_t more = 0;
        const auto add = [&](const char* aKind, const std::string& aWhere, const std::string& aText) {
            if (out.size() < PackCheck::kMaxPoints) out.push_back({aKind, aWhere, aText});
            else more++;
        };
        ForEachItem(aTree, [&](const Node& aItem, const std::string& aPath) {
            if (!aItem.IsMacro()) return;
            if (Advanced::HasCooldown(aItem)) add("advanced", aPath, "It has a hotkey cooldown, which needs Advanced options.");
            for (size_t i = 0; i < aItem.Lines.size(); i++)
            {
                const Line& l = aItem.Lines[i];
                const std::string where = aPath + ", line " + std::to_string(i + 1);
                if (l.Channel == EChannel::Whisper && l.WhisperTo.empty())
                    add("recipient", where, "The whisper has no name: each player fills it in.");
                // On a Western PC. Others differ, but these are the ones most players can't type.
                const PasteRules::Sorted missing = PasteRules::Sort(CodePage::Missing(l.Message, kWestern));
                if (!missing.Refused.empty())
                    add("characters", where, "Can't be sent from a Western PC: " + CodePage::Describe(missing.Refused));
                else if (!missing.Pasted.empty())
                    add("characters", where, "Pasted instead of typed on a Western PC: " + CodePage::Describe(missing.Pasted));
            }
        });
        if (more > 0) out.push_back({"more", "", "...and " + std::to_string(more) + " more."});
        return out;
    }
}

PackCheck::Result PackCheck::Run(const std::string& aJson, const std::string& aName, int aMaxFormat)
{
    Result result;
    ErrorList errors;
    const auto refused = [&]() {
        if (errors.Empty()) return false;
        result.Errors = errors.Take();
        return true;
    };

    CheckName(aName, errors);
    if (aJson.size() > kMaxFileBytes) errors.Add("The file is over 1 MB.");
    if (refused()) return result;

    // The addon's own import. Anything it would warn about isn't published.
    Exchange::Package pack = Exchange::FromJsonText(aJson);
    if (!pack.Ok()) errors.Add(pack.Error);
    for (const std::string& w : pack.Warnings) errors.Add(w);
    if (refused()) return result;
    const json file = json::parse(aJson, nullptr, false);
    if (const auto kind = file.find("kind"); kind != file.end() && *kind == "library")
        errors.Add("This is your whole library. Export only what you want to share (Import and export > Export...) "
                   "and send that file.");
    if (refused()) return result;

    size_t macros = 0;
    ForEachItem(static_cast<const Tree&>(pack.Items), [&](const Node& aItem, const std::string& aPath) {
        if (aItem.IsSeries()) CheckSeries(aItem, aPath, errors);
        if (!aItem.IsMacro()) return;
        macros++;
        CheckMacro(aItem, aPath, errors);
    });
    if (macros == 0) errors.Add("There are no macros in it.");
    if (macros > kMaxMacros)
        errors.Add("It has " + std::to_string(macros) + " macros. A pack can have at most " + std::to_string(kMaxMacros) + " macros.");
    if (refused()) return result;

    // From here on it's the pack as it will be published.
    Clean(pack.Items, result.Cleaned);
    for (const ESection s : kSections)
        if (!Shape(pack.Items, s, aName, result.Cleaned))
            errors.Add("Its folders are nested too deep: with the pack's own folder around them there would be more than " +
                       std::to_string(kMaxFolderDepth) + " levels.");
    if (refused()) return result;
    result.Points = Points(pack.Items);

    const json out = ExportAll(pack.Items);
    if (const int format = out["format"].get<int>(); format > aMaxFormat)
        errors.Add("It needs a newer version of the addon than the released one (scheduled macros or schedule chains, for example).");
    std::string text = out.dump(2, ' ', false, json::error_handler_t::replace) + "\n";
    if (text.size() > kMaxFileBytes) errors.Add("The pack is over 1 MB.");
    if (refused()) return result;
    result.PackJson = std::move(text);
    return result;
}
