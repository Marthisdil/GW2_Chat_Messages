// SPDX-License-Identifier: LGPL-3.0-only
#include "OfficialPacks.h"

#include <ctime>
#include <map>
#include <set>

#include "Exchange.h"
#include "MacroTree.h"
#include "PathText.h"
#include "SendPlan.h"

using namespace MacroTree;

namespace
{
    // The languages, and how a pack's folder in the library is marked (English isn't).
    const std::map<std::string, std::string>& Marks()
    {
        static const std::map<std::string, std::string> kMarks = {{"en", ""}, {"de", " (DE)"}, {"fr", " (FR)"}, {"es", " (ES)"}, {"pt-br", " (PT-BR)"}};
        return kMarks;
    }

    bool EndsWith(const std::string& aText, const std::string& aEnd)
    {
        return aText.size() > aEnd.size() && aText.compare(aText.size() - aEnd.size(), aEnd.size(), aEnd) == 0;
    }

    // The problems of one file.
    class Checker
    {
    public:
        Checker(const OfficialPacks::File& aFile, std::vector<std::string>& aProblems)
            : m_File(PathText::Utf8(aFile.Path)), m_Problems(aProblems) {}

        // Both note a problem unless aOk, and return aOk. Need: aRule is what should be so.
        bool Need(bool aOk, const std::string& aRule) { return Or(aOk, "expected: " + aRule); }
        // Or: aProblem is what's wrong.
        bool Or(bool aOk, const std::string& aProblem)
        {
            if (!aOk) m_Problems.push_back(m_File + ": " + aProblem);
            return aOk;
        }

    private:
        std::string               m_File;
        std::vector<std::string>& m_Problems;
    };

    // Its one folder of chains, or nullptr.
    const Node* FolderOf(const Exchange::Package& aPack)
    {
        const auto& top = aPack.Items.Chains().Children;
        return aPack.Ok() && top.size() == 1 && top[0]->IsFolder() && !top[0]->IsChain() ? top[0].get() : nullptr;
    }

    void CheckStep(Checker& aCheck, const Node& aMacro, const std::string& aWhere, bool aFirst, const std::string& aLang)
    {
        aCheck.Need(aMacro.IsMacro() && !aMacro.Lines.empty(), aWhere + "a step is a macro with at least one line");
        aCheck.Need(aMacro.Hotkey.Empty() && !aMacro.RandomLine, aWhere + "a step has no hotkey and sends every line");
        aCheck.Need(aMacro.Note.empty(), aWhere + "a step has no note (the note is the chain's own)");
        for (const Line& l : aMacro.Lines)
        {
            aCheck.Need(l.UnknownChannel.empty() && l.Channel == (aFirst ? EChannel::Map : EChannel::Squad),
                        aWhere + (aFirst ? "the first step (the formup) is in map chat" : "every step after the first is in squad chat"));
            aCheck.Need(!l.SquadBroadcast, aWhere + "no step is a squad broadcast");
        }
        // As a send checks it: typed, never pasted. English is plain text, on any code page; the
        // accented letters are on Western European PCs (1252).
        for (const unsigned cp : {1252u, 1251u})
        {
            if (cp == 1251u && aLang != "en") continue;
            const SendPlan::Plan plan = SendPlan::Build(aMacro.Lines, false, {}, cp);
            aCheck.Need(plan.Error.empty() && plan.LinesToSend == aMacro.Lines.size() && plan.LinesPasted == 0,
                        aWhere + "every line can be typed with code page " + std::to_string(cp) +
                            (plan.Error.empty() ? "" : " (" + plan.Error + ")"));
        }
    }

    // The same chains as the English pack, in the same order: their maps and numbers of steps.
    void CheckLikeEnglish(Checker& aCheck, const Node& aFolder, const Node& aEnglish)
    {
        if (!aCheck.Need(aFolder.Children.size() == aEnglish.Children.size(), "it has as many chains as the English pack")) return;
        for (size_t i = 0; i < aEnglish.Children.size(); i++)
        {
            const Node& mine = *aFolder.Children[i];
            const Node& theirs = *aEnglish.Children[i];
            aCheck.Need(mine.MapIds == theirs.MapIds && mine.Children.size() == theirs.Children.size(),
                        mine.Name + ": it has the map and the number of steps of the English pack's \"" + theirs.Name + "\"");
        }
    }

    // The import preview into an empty library: everything new, nothing flagged, and the chains'
    // notes arrive as written.
    void CheckImport(Checker& aCheck, const Exchange::Package& aPack, const Node& aFolder, size_t aMacros)
    {
        Tree mine;
        Exchange::Options o;
        o.SourceNote = Exchange::SourceNoteLine(Exchange::ESource::JsonFile, std::time_t(1766170000));
        const Exchange::Plan plan = Exchange::BuildPlan(mine, mine.Root(), aPack.Items, o);
        aCheck.Need(plan.Items.empty() && plan.ChainItems.size() == 1 && plan.ChainItems[0].Outcome == Exchange::EOutcome::New,
                    "its import adds one new folder of chains");
        aCheck.Need(plan.NewMacros == aMacros && plan.Conflicts == 0 && plan.Skipped == 0 && plan.TooDeep == 0,
                    "its import adds every macro");
        aCheck.Need(plan.UsesRemoved == 0 && plan.FromNewer == 0 && plan.NotesCut == 0, "its import flags nothing and cuts no note");
        const bool applied = Exchange::Apply(mine, mine.Root(), plan, o) > 0;
        if (!aCheck.Need(applied && mine.Root().Children.empty() && mine.Format() == kFormatWithChains &&
                             mine.Chains().Children.size() == 1 && mine.Chains().Children[0]->Name == aFolder.Name &&
                             mine.Chains().Children[0]->Children.size() == aFolder.Children.size(),
                         "it arrives in an empty library as it is"))
            return;
        const Node& added = *mine.Chains().Children[0];
        for (size_t i = 0; i < added.Children.size(); i++)
            aCheck.Need(added.Children[i]->Note == aFolder.Children[i]->Note, aFolder.Children[i]->Name + ": its note arrives as written");
    }

    void CheckPack(Checker& aCheck, const Exchange::Package& aPack, const std::string& aLang)
    {
        if (!aCheck.Or(aPack.Ok() && !aPack.NotOurFormat, "it can't be imported: " + aPack.Error)) return;
        // Read as it is: nothing renamed, cut or dropped.
        for (const std::string& w : aPack.Warnings) aCheck.Or(false, "its import warns: " + w);
        aCheck.Need(aPack.Items.Root().Children.empty(), "everything in it is under Chains");
        const Node* folder = FolderOf(aPack);
        if (!aCheck.Need(folder && !folder->Name.empty() && !folder->Children.empty(), "it's one folder with chains in it")) return;
        for (const auto& [lang, mark] : Marks())
            if (!mark.empty())
                aCheck.Need(EndsWith(folder->Name, mark) == (lang == aLang),
                            "its folder's name ends in \"" + mark.substr(1) + "\" only in that language");

        size_t macros = 0;
        for (const auto& chain : folder->Children)
        {
            const std::string where = chain->Name + ": ";
            aCheck.Need(chain->IsChain(), where + "it's a chain");
            aCheck.Need(chain->MapIds.size() == 1, where + "it's for one map");
            aCheck.Need(chain->Children.size() >= 2, where + "it has at least two steps");
            aCheck.Need(!chain->Note.empty(), where + "it has a note");
            for (size_t i = 0; i < chain->Children.size(); i++)
            {
                macros++;
                CheckStep(aCheck, *chain->Children[i], chain->Name + " > " + chain->Children[i]->Name + ": ", i == 0, aLang);
            }
        }
        CheckImport(aCheck, aPack, *folder, macros);
    }
}

std::vector<std::string> OfficialPacks::Check(const std::vector<File>& aFiles)
{
    std::vector<std::string> problems;
    std::vector<Exchange::Package> packs;
    packs.reserve(aFiles.size());
    std::map<std::string, size_t> english;                 // pack -> its place in aFiles
    std::map<std::string, std::set<std::string>> languages; // language -> packs
    for (size_t i = 0; i < aFiles.size(); i++)
    {
        packs.push_back(Exchange::FromPath(aFiles[i].Path));
        if (aFiles[i].Lang == "en") english.emplace(aFiles[i].Pack, i);
        languages[aFiles[i].Lang].insert(aFiles[i].Pack);
    }

    Tree everything; // every pack of every language in one library
    for (size_t i = 0; i < aFiles.size(); i++)
    {
        const File& file = aFiles[i];
        Checker check(file, problems);
        if (!check.Or(Marks().count(file.Lang) == 1, "\"" + file.Lang + "\" isn't a language our packs come in")) continue;
        CheckPack(check, packs[i], file.Lang);
        if (!packs[i].Ok()) continue;

        if (file.Lang == "en")
        {
            // A language that has some of the packs has all of them.
            for (const auto& [lang, names] : languages)
                if (Marks().count(lang) == 1) check.Or(names.count(file.Pack) == 1, "there's no \"" + lang + "\" version of it");
        }
        else if (const auto it = english.find(file.Pack); check.Or(it != english.end(), "there's no English pack for it"))
        {
            const Node* mine = FolderOf(packs[i]);
            const Node* theirs = FolderOf(packs[it->second]);
            if (mine && theirs) CheckLikeEnglish(check, *mine, *theirs);
        }

        const Exchange::Options o;
        const Exchange::Plan plan = Exchange::BuildPlan(everything, everything.Root(), packs[i].Items, o);
        check.Or(plan.Conflicts == 0, "another pack has the same folder name");
        Exchange::Apply(everything, everything.Root(), plan, o);
    }
    return problems;
}
