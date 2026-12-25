// SPDX-License-Identifier: LGPL-3.0-only
// The meta chain packs in packs/<language>/ (docs/design.md, "Chain packs in four languages";
// built by tools/meta_pack/), which hold nothing but packs a player imports:
// each one is read by the addon's own import (Exchange::FromPath), previewed (BuildPlan) and
// applied into an empty library, and every line goes through SendPlan::Build as a send would.
// A pack must be a format 2 export with one folder of chains at the top of Chains and nothing in
// the library part; map chat for the first step (the formup), squad without broadcast after.
// A translated pack has the English pack's chains, maps and steps, and its folder says its language.

#include <ctime>
#include <filesystem>
#include <map>
#include <set>
#include <string>

#include "Exchange.h"
#include "MacroTree.h"
#include "SendPlan.h"
#include "TestCheck.h"

using namespace MacroTree;
namespace fs = std::filesystem;

namespace
{
    bool EndsWith(const std::string& aText, const std::string& aEnd)
    {
        return aText.size() > aEnd.size() && aText.compare(aText.size() - aEnd.size(), aEnd.size(), aEnd) == 0;
    }

    // The languages, and how a pack's folder in the library is marked (English isn't).
    const std::map<std::string, std::string> kMarks = {{"en", ""}, {"de", " (DE)"}, {"fr", " (FR)"}, {"es", " (ES)"}};

    // "heart-of-thorns" from packs/en/heart-of-thorns.json and packs/de/heart-of-thorns_de.json; empty
    // when the file isn't named for its language.
    std::string PackName(const fs::path& aPath, const std::string& aLang)
    {
        const std::string stem = aPath.stem().string();
        if (aLang == "en") return stem.find_first_of("_.") == std::string::npos ? stem : "";
        const std::string end = "_" + aLang;
        return EndsWith(stem, end) ? stem.substr(0, stem.size() - end.size()) : "";
    }

    // The same chains as the English pack, in the same order: their maps and numbers of steps.
    void CheckLikeEnglish(const Node& aFolder, const std::string& aPack)
    {
        const Exchange::Package p = Exchange::FromPath(fs::path("packs") / "en" / (aPack + ".json"));
        CHECK(p.Ok() && p.Items.Chains().Children.size() == 1);
        if (!p.Ok() || p.Items.Chains().Children.size() != 1) return;
        const auto& english = p.Items.Chains().Children[0]->Children;
        CHECK(aFolder.Children.size() == english.size());
        for (size_t i = 0; i < english.size() && i < aFolder.Children.size(); i++)
        {
            CHECK(aFolder.Children[i]->MapIds == english[i]->MapIds);
            CHECK(aFolder.Children[i]->Children.size() == english[i]->Children.size());
        }
    }

    void CheckPack(const fs::path& aPath, const std::string& aLang)
    {
        Exchange::Package p = Exchange::FromPath(aPath);
        CHECK(p.Ok() && !p.NotOurFormat);
        CHECK(p.Warnings.empty()); // read as it is: nothing renamed, cut or dropped
        CHECK(p.Items.Root().Children.empty());
        CHECK(p.Items.Chains().Children.size() == 1);
        if (!p.Ok() || p.Items.Chains().Children.size() != 1) return;
        const Node& folder = *p.Items.Chains().Children[0];
        CHECK(folder.IsFolder() && !folder.IsChain() && !folder.Name.empty());
        CHECK(!folder.Children.empty());
        for (const auto& [lang, mark] : kMarks)
            if (!mark.empty()) CHECK(EndsWith(folder.Name, mark) == (lang == aLang));
        if (aLang != "en") CheckLikeEnglish(folder, PackName(aPath, aLang));

        size_t macros = 0;
        for (const auto& chain : folder.Children)
        {
            CHECK(chain->IsChain() && chain->MapIds.size() == 1 && chain->Children.size() >= 2);
            CHECK(!chain->Note.empty()); // the note is the chain's own
            for (size_t i = 0; i < chain->Children.size(); i++)
            {
                const Node& m = *chain->Children[i];
                macros++;
                CHECK(m.IsMacro() && !m.Lines.empty() && m.Hotkey.Empty() && !m.RandomLine);
                CHECK(m.Note.empty());
                for (const Line& l : m.Lines)
                {
                    CHECK(l.Channel == (i == 0 ? EChannel::Map : EChannel::Squad));
                    CHECK(!l.SquadBroadcast && l.UnknownChannel.empty());
                }
                // As a send checks it: typed, never pasted. English is plain text, on any code page;
                // the accented letters are on Western European PCs (1252).
                for (unsigned cp : {1252u, 1251u})
                {
                    if (cp == 1251u && aLang != "en") continue;
                    const SendPlan::Plan plan = SendPlan::Build(m.Lines, false, {}, cp);
                    CHECK(plan.Error.empty() && plan.LinesToSend == m.Lines.size() && plan.LinesPasted == 0);
                }
            }
        }

        // The import preview into an empty library: everything new, nothing flagged, notes not cut
        // by the "Imported ... from" line the import puts on top.
        Tree mine;
        Exchange::Options o;
        o.SourceNote = Exchange::SourceNoteLine(Exchange::ESource::JsonFile, std::time_t(1766170000));
        const Exchange::Plan plan = Exchange::BuildPlan(mine, mine.Root(), p.Items, o);
        CHECK(plan.Items.empty() && plan.ChainItems.size() == 1);
        CHECK(plan.ChainItems.size() == 1 && plan.ChainItems[0].Outcome == Exchange::EOutcome::New);
        CHECK(plan.NewMacros == macros && plan.Conflicts == 0 && plan.Skipped == 0 && plan.TooDeep == 0);
        CHECK(plan.UsesRemoved == 0 && plan.FromNewer == 0 && plan.NotesCut == 0);
        CHECK(Exchange::Apply(mine, mine.Root(), plan, o) > 0);
        CHECK(mine.Chains().Children.size() == 1 && mine.Chains().Children[0]->Name == folder.Name);
        CHECK(mine.Root().Children.empty() && mine.Format() == kFormatWithChains);
        // The chains' notes arrive as written (only macros get the "Imported ... from" line).
        if (mine.Chains().Children.size() != 1) return;
        const Node& added = *mine.Chains().Children[0];
        CHECK(added.Children.size() == folder.Children.size());
        for (size_t i = 0; i < added.Children.size() && i < folder.Children.size(); i++)
            CHECK(added.Children[i]->Note == folder.Children[i]->Note);
    }
}

void RunPackTests()
{
    // Run from the repository root (tools\run_tests.ps1).
    std::map<std::string, std::set<std::string>> packs; // language -> pack names
    Tree everything; // every pack of every language in one library
    size_t files = 0;
    for (const auto& dir : fs::directory_iterator("packs"))
    {
        const std::string lang = dir.path().filename().string();
        CHECK(dir.is_directory() && kMarks.count(lang) == 1); // only language folders in packs/
        if (!dir.is_directory() || kMarks.count(lang) != 1) continue;
        for (const auto& e : fs::directory_iterator(dir.path()))
        {
            const std::string name = PackName(e.path(), lang);
            CHECK(e.is_regular_file() && e.path().extension() == ".json" && !name.empty()); // only packs in there
            if (!e.is_regular_file() || name.empty()) continue;
            packs[lang].insert(name);
            files++;
            CheckPack(e.path(), lang);

            const Exchange::Package p = Exchange::FromPath(e.path());
            const Exchange::Options o;
            const Exchange::Plan plan = Exchange::BuildPlan(everything, everything.Root(), p.Items, o);
            CHECK(plan.Conflicts == 0); // no two packs share a folder's name
            Exchange::Apply(everything, everything.Root(), plan, o);
        }
    }
    CHECK(packs["en"].size() == 12);
    for (const auto& [lang, names] : packs) CHECK(names == packs["en"]);
    CHECK(everything.Chains().Children.size() == files);
}
