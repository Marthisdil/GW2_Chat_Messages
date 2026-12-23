// SPDX-License-Identifier: LGPL-3.0-only
// The meta chain packs in packs/ (docs/todo.md, section 1a, item b; built by tools/meta_pack/):
// each one is read by the addon's own import (Exchange::FromPath), previewed (BuildPlan) and
// applied into an empty library, and every line goes through SendPlan::Build as a send would.
// A pack must be a format 2 export with one folder of chains at the top of Chains and nothing in
// the library part; map chat for the first step (the formup), squad without broadcast after.

#include <ctime>
#include <filesystem>
#include <string>

#include "Exchange.h"
#include "MacroTree.h"
#include "SendPlan.h"
#include "TestCheck.h"

using namespace MacroTree;
namespace fs = std::filesystem;

namespace
{
    bool IsPackFile(const fs::path& aPath)
    {
        const std::string name = aPath.filename().string();
        const std::string facts = ".facts.json";
        return aPath.extension() == ".json" &&
               !(name.size() > facts.size() && name.compare(name.size() - facts.size(), facts.size(), facts) == 0);
    }

    void CheckPack(const fs::path& aPath)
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
                // As a send checks it, on two code pages: plain text, typed (never pasted).
                for (unsigned cp : {1252u, 1251u})
                {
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
    const fs::path dir = "packs";
    size_t packs = 0;
    for (const auto& e : fs::directory_iterator(dir))
        if (e.is_regular_file() && IsPackFile(e.path()))
        {
            CheckPack(e.path());
            packs++;
        }
    CHECK(packs >= 1);
}
