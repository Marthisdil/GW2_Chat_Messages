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
