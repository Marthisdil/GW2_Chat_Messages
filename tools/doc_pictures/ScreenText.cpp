// SPDX-License-Identifier: LGPL-3.0-only
#include "ScreenText.h"

#include <algorithm>
#include <cmath>
#include <map>
#include <utility>

#include "imgui_internal.h"

namespace
{
    struct Known
    {
        const ImFont*      Font;
        const ImFontGlyph* Glyph;
    };
    using Corner = std::pair<float, float>; // a glyph's top left in the font texture

    std::map<Corner, Known> Glyphs()
    {
        std::map<Corner, Known> out;
        for (const ImFont* f : ImGui::GetIO().Fonts->Fonts)
            for (const ImFontGlyph& g : f->Glyphs)
                if (g.Visible) out.emplace(Corner{g.U0, g.V0}, Known{f, &g});
        return out;
    }

    void AddUtf8(ScreenText::Run& aRun, unsigned aChar, float aX)
    {
        const size_t before = aRun.Text.size();
        if (aChar < 0x80) aRun.Text += static_cast<char>(aChar);
        else if (aChar < 0x800)
        {
            aRun.Text += static_cast<char>(0xC0 | (aChar >> 6));
            aRun.Text += static_cast<char>(0x80 | (aChar & 0x3F));
        }
        else
        {
            aRun.Text += static_cast<char>(0xE0 | (aChar >> 12));
            aRun.Text += static_cast<char>(0x80 | ((aChar >> 6) & 0x3F));
            aRun.Text += static_cast<char>(0x80 | (aChar & 0x3F));
        }
        aRun.Starts.insert(aRun.Starts.end(), aRun.Text.size() - before, aX);
    }

    // Whether a window in front of the text's own one is over this point. A tooltip is in front of
    // everything, but clicks go through it: it only counts with aTooltips.
    bool Covered(const std::string& aWindow, const ImVec2& aPoint, bool aTooltips)
    {
        const ImGuiWindow* own = ImGui::FindWindowByName(aWindow.c_str());
        if (!own || (own->RootWindow->Flags & ImGuiWindowFlags_Tooltip)) return false;
        bool front = false;
        for (const ImGuiWindow* w : GImGui->Windows) // the front one is last
        {
            if (w == own->RootWindow) front = true;
            else if (((w->Flags & ImGuiWindowFlags_Tooltip) ? aTooltips : front) && w->Active && !w->Hidden && w->RootWindow != own->RootWindow &&
                     !(w->Flags & (ImGuiWindowFlags_ChildWindow | ImGuiWindowFlags_NoBackground)) && w->Rect().Contains(aPoint))
                return true;
        }
        return false;
    }
}

std::vector<ScreenText::Run> ScreenText::Read()
{
    std::vector<Run> out;
    const ImDrawData* data = ImGui::GetDrawData();
    if (!data || !data->Valid) return out;
    const std::map<Corner, Known> glyphs = Glyphs();
    const ImDrawList* behind = ImGui::GetBackgroundDrawList();
    const ImDrawList* front  = ImGui::GetForegroundDrawList();

    for (int n = 0; n < data->CmdListsCount; ++n)
    {
        const ImDrawList* list = data->CmdLists[n];
        if (list == behind || list == front) continue;
        Run   run;
        float next = 0.0f, line = 0.0f; // where the run's next character would begin, and its top
        const auto finish = [&] {
            if (!run.Text.empty())
            {
                run.Starts.push_back(next);
                out.push_back(std::move(run));
            }
            run = Run();
        };
        for (const ImDrawCmd& cmd : list->CmdBuffer)
        {
            if (cmd.UserCallback) continue;
            const ImDrawIdx*  idx = list->IdxBuffer.Data + cmd.IdxOffset;
            const ImDrawVert* vtx = list->VtxBuffer.Data + cmd.VtxOffset;
            for (unsigned i = 0; i + 6 <= cmd.ElemCount;)
            {
                const unsigned a = idx[i];
                const bool quad = idx[i + 1] == a + 1 && idx[i + 2] == a + 2 && idx[i + 3] == a && idx[i + 4] == a + 2 && idx[i + 5] == a + 3;
                const auto it = quad ? glyphs.find({vtx[a].uv.x, vtx[a].uv.y}) : glyphs.end();
                if (it == glyphs.end())
                {
                    i += quad ? 6 : 3;
                    continue;
                }
                i += 6;
                const ImFontGlyph& g = *it->second.Glyph;
                const ImVec2 min = vtx[a].pos, max = vtx[a + 2].pos;
                if (max.x <= cmd.ClipRect.x || min.x >= cmd.ClipRect.z || max.y <= cmd.ClipRect.y || min.y >= cmd.ClipRect.w) continue;
                const float scale = (max.y - min.y) / (g.Y1 - g.Y0);
                const float pen   = min.x - g.X0 * scale;
                const float top   = min.y - g.Y0 * scale;
                const ImFontGlyph* blank = it->second.Font->FindGlyph(' '); // the symbols' font has none
                const float space = std::max(1.0f, (blank ? blank->AdvanceX : it->second.Font->FontSize * 0.25f) * scale);
                const float gap   = pen - next;
                const int   spaces = static_cast<int>(std::lround(gap / space));
                const bool  goesOn = !run.Text.empty() && std::fabs(top - line) < 0.75f && spaces >= 0 && spaces <= 2 &&
                                     std::fabs(gap - static_cast<float>(spaces) * space) < 0.75f;
                if (!goesOn)
                {
                    finish();
                    run.Window = list->_OwnerName ? list->_OwnerName : "";
                    run.Top    = top;
                    run.Bottom = top + it->second.Font->FontSize * scale;
                    line       = top;
                }
                else
                    for (int s = 0; s < spaces; ++s) AddUtf8(run, ' ', next + static_cast<float>(s) * space);
                AddUtf8(run, g.Codepoint, pen);
                next = pen + g.AdvanceX * scale;
            }
        }
        finish();
    }
    return out;
}

bool ScreenText::Find(const std::string& aText, const std::string& aWindow, int aNth, bool aPart, bool aCovered, Place& aOut, bool aTooltips)
{
    std::vector<Place> found;
    for (const Run& r : Read())
    {
        if (!aWindow.empty() && r.Window.find(aWindow) == std::string::npos) continue;
        const size_t at = r.Text.find(aText);
        if (at == std::string::npos || (!aPart && r.Text != aText)) continue;
        const Place p{{r.Starts[at], r.Top}, {r.Starts[at + aText.size()], r.Bottom}};
        if (aCovered || !Covered(r.Window, {(p.Min.x + p.Max.x) * 0.5f, (p.Min.y + p.Max.y) * 0.5f}, aTooltips)) found.push_back(p);
    }
    if (aNth > 0)
        std::stable_sort(found.begin(), found.end(), [](const Place& a, const Place& b) { return a.Min.y < b.Min.y; });
    if (found.empty() || aNth > static_cast<int>(found.size())) return false;
    aOut = aNth > 0 ? found[static_cast<size_t>(aNth) - 1] : found.back();
    return true;
}
