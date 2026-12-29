// SPDX-License-Identifier: LGPL-3.0-only
#include "ButtonPicker.h"

namespace
{
    void Add(const MacroTree::Node& aFolder, int aDepth, const Search::Result& aResult,
             std::vector<ButtonPicker::Row>& aOut)
    {
        for (const auto& c : aFolder.Children)
        {
            if (!c || !aResult.Shows(c->Id)) continue;
            ButtonPicker::Row row;
            row.Id     = c->Id;
            row.Name   = c->Name;
            row.Folder = c->IsFolder();
            row.Depth  = aDepth;
            row.Match  = aResult.Active && aResult.Matches.count(c->Id) != 0;
            if (row.Folder) row.Colour = c->Colour;
            aOut.push_back(std::move(row));
            if (c->IsFolder()) Add(*c, aDepth + 1, aResult, aOut);
        }
    }
}

namespace
{
    // True when a chain was added (folders of chains without a shown chain are left out).
    bool AddChainRows(const MacroTree::Node& aFolder, int aDepth, const Search::Result& aResult,
                      std::vector<ButtonPicker::Row>& aOut)
    {
        bool any = false;
        for (const auto& c : aFolder.Children)
        {
            if (!c || !c->IsFolder() || !aResult.Shows(c->Id)) continue;
            ButtonPicker::Row row;
            row.Id     = c->Id;
            row.Name   = c->Name;
            row.Chain  = c->IsChain();
            row.Folder = !row.Chain;
            row.Depth  = aDepth;
            row.Match  = aResult.Active && aResult.Matches.count(c->Id) != 0;
            row.Colour = c->Colour;
            row.Pickable = row.Chain; // a folder of chains has no button of its own
            const size_t at = aOut.size();
            aOut.push_back(std::move(row));
            if (aOut[at].Chain || AddChainRows(*c, aDepth + 1, aResult, aOut)) any = true;
            else aOut.resize(at); // a folder of chains with no chain to show
        }
        return any;
    }
}

void ButtonPicker::AddChains(const MacroTree::Node& aChains, const Search::Result& aResult, std::vector<Row>& aOut)
{
    const size_t at = aOut.size();
    Row heading;
    heading.Heading  = true;
    heading.Pickable = false;
    aOut.push_back(heading);
    if (!AddChainRows(aChains, 1, aResult, aOut)) aOut.resize(at);
}

namespace
{
    // True when a macro or schedule chain was added (a folder without a shown one is left out).
    bool AddScheduledRows(const MacroTree::Node& aFolder, int aDepth, const Search::Result& aResult,
                          std::vector<ButtonPicker::Row>& aOut)
    {
        bool any = false;
        for (const auto& c : aFolder.Children)
        {
            if (!c || !aResult.Shows(c->Id)) continue;
            ButtonPicker::Row row;
            row.Id        = c->Id;
            row.Name      = c->Name;
            row.Series    = c->IsSeries();
            row.Folder    = c->IsPlainFolder();
            row.Scheduled = true;
            row.Pickable  = !row.Folder;
            row.Depth     = aDepth;
            row.Match     = aResult.Active && aResult.Matches.count(c->Id) != 0;
            if (c->IsFolder()) row.Colour = c->Colour;
            const size_t at = aOut.size();
            aOut.push_back(std::move(row));
            if (aOut[at].Pickable || AddScheduledRows(*c, aDepth + 1, aResult, aOut)) any = true;
            else aOut.resize(at);
        }
        return any;
    }
}

void ButtonPicker::AddScheduled(const MacroTree::Node& aScheduled, const MacroTree::Node& aScheduleChains,
                                const Search::Result& aResult, std::vector<Row>& aOut)
{
    const size_t at = aOut.size();
    Row heading;
    heading.Heading   = true;
    heading.Scheduled = true;
    heading.Pickable  = false;
    aOut.push_back(heading);
    const bool macros = AddScheduledRows(aScheduled, 1, aResult, aOut);
    const bool chains = AddScheduledRows(aScheduleChains, 1, aResult, aOut);
    if (!macros && !chains) aOut.resize(at);
}

void ButtonPicker::AddScheduled(const MacroTree::Node& aScheduled, const Search::Result& aResult, std::vector<Row>& aOut)
{
    AddScheduled(aScheduled, MacroTree::Node(), aResult, aOut);
}

void ButtonPicker::Build(const MacroTree::Node& aRoot, const Search::Result& aResult, std::vector<Row>& aOut)
{
    aOut.clear();
    Add(aRoot, 0, aResult, aOut);
}

ButtonPicker::EPick ButtonPicker::Decide(bool aHasButton, bool aAllShown)
{
    if (!aHasButton) return EPick::Tick;
    return aAllShown ? EPick::Nothing : EPick::ShowAll;
}
