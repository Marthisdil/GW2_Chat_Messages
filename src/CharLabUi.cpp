// SPDX-License-Identifier: LGPL-3.0-only
#include "CharLabUi.h"

// Only in builds made on the owner's PC (CharLabUi.h). Without CHATMSG_CHAR_LAB this file is empty.
#ifdef CHATMSG_CHAR_LAB

#include <cstdint>
#include <vector>

#include "imgui.h"

#include "CharLab.h"
#include "CharLabRun.h"
#include "UiFont.h"

namespace
{
    using CharLab::ETry;

    bool              s_Open = false;
    UiFont::WindowFit s_Fit;
    bool              s_Worked[sizeof(CharLab::kWays) / sizeof(CharLab::kWays[0])] = {}; // E2's "it worked" marks (memory only)
    int               s_Way = -1;     // which of them E3 to E5 paste with (an index into kWays)
    uint64_t          s_SeenSeq = ~0ull;
    std::vector<std::string> s_Lines; // the tries' log lines, copied when a new one came in
    std::string       s_CodePages;    // worked out once

    const ImVec4 kWarnColor{1.0f, 0.78f, 0.35f, 1.0f};

    constexpr int kWayCount = static_cast<int>(sizeof(CharLab::kWays) / sizeof(CharLab::kWays[0]));

    void Start(ETry aTry, ETry aWay, const CharLab::Text* aText, CharLabUi::ShowErrorFn aShowError)
    {
        std::string error;
        if (CharLabRun::Start(aTry, aWay, aText, error)) return;
        const std::string what = aText ? aText->Code : std::string(CharLab::Code(aTry));
        if (aShowError) aShowError("Clicked " + what + " in the character lab", error);
    }

    // The first E2 way marked as working, if the chosen one isn't.
    void FixWay()
    {
        if (s_Way >= 0 && s_Way < kWayCount && s_Worked[s_Way]) return;
        s_Way = -1;
        for (int i = 0; i < kWayCount; i++)
            if (s_Worked[i])
            {
                s_Way = i;
                return;
            }
    }

    void TryButton(ETry aTry, CharLabUi::ShowErrorFn aShowError)
    {
        ImGui::PushID(static_cast<int>(aTry));
        if (ImGui::Button(CharLab::Code(aTry))) Start(aTry, ETry::PasteMsg, nullptr, aShowError);
        ImGui::SameLine();
        ImGui::TextUnformatted(CharLab::Title(aTry));
        ImGui::PopID();
    }
}

void CharLabUi::DrawButton(bool aAdvancedOn)
{
    if (!aAdvancedOn) return;
    ImGui::Spacing();
    ImGui::Separator();
    ImGui::TextUnformatted("Character lab (only in builds made on your own PC)");
    ImGui::TextWrapped("Experiments E1 to E6 for characters this PC's code page lacks (docs/in-game-tests.md, sessions AF "
                       "and AH). Each one opens chat and stops before Enter.");
    if (ImGui::Button("Character lab")) s_Open = true;
}

void CharLabUi::Draw(bool aAdvancedOn, ShowErrorFn aShowError)
{
    if (!s_Open) return;
    if (!aAdvancedOn)
    {
        s_Open = false; // behind Advanced options, like the frame recorder
        return;
    }
    UiFont::BeforeBegin(s_Fit, ImVec2(600.0f, 700.0f), ImVec2(380.0f, 300.0f));
    const bool shown = ImGui::Begin("Character lab###chatmsg_charlab", &s_Open, ImGuiWindowFlags_NoCollapse);
    UiFont::AfterBegin(s_Fit);
    if (!shown)
    {
        ImGui::End();
        return;
    }
    ImGui::PushTextWrapPos(0.0f);
    if (s_CodePages.empty()) s_CodePages = CharLabRun::CodePageInfo();
    ImGui::TextColored(kWarnColor, "Each button opens chat (your Chat key), clears it, does one thing and stops: it never "
                                   "presses Enter. Read the chat box, then press Escape. Steps: docs/in-game-tests.md, sessions AF and AH.");
    ImGui::TextDisabled("%s", s_CodePages.c_str());
    const bool running = CharLabRun::Running();
    if (running) ImGui::TextColored(kWarnColor, "Running (or a macro is being sent)...");

    if (ImGui::CollapsingHeader("E1. Messages", ImGuiTreeNodeFlags_DefaultOpen))
    {
        TryButton(ETry::UniChar, aShowError);
        TryButton(ETry::ImeChar, aShowError);
        TryButton(ETry::PostCharW, aShowError);
    }

    if (ImGui::CollapsingHeader("E2. Ctrl+V without SendInput", ImGuiTreeNodeFlags_DefaultOpen))
    {
        ImGui::TextWrapped("First copy the E2 text from Notepad (star, heart, c with caron, \"test\"): the lab doesn't write "
                           "the clipboard here. Tick \"It worked\" for a way that put the text in the box.");
        for (int i = 0; i < CharLab::kE2Ways; i++)
        {
            ImGui::PushID(100 + i);
            TryButton(CharLab::kWays[i], aShowError);
            ImGui::SameLine();
            ImGui::Checkbox("It worked", &s_Worked[i]);
            ImGui::PopID();
        }
    }

    if (ImGui::CollapsingHeader("E6. Ctrl+V with SendInput (guarded)", ImGuiTreeNodeFlags_DefaultOpen))
    {
        ImGui::TextWrapped("Copy the E2 text from Notepad first, as for E2. Each button opens chat, waits until no key or "
                           "mouse button is held (up to 2 s), checks that the game is in front and chat is open, then presses "
                           "Ctrl+V through Windows' input (SendInput) and lets go of Ctrl again, whatever happens. Refused if "
                           "Ctrl+V is a game or Nexus key. Keep your hands off the keyboard and mouse until the log line shows.");
        for (int i = CharLab::kE2Ways; i < kWayCount; i++)
        {
            ImGui::PushID(100 + i);
            TryButton(CharLab::kWays[i], aShowError);
            ImGui::SameLine();
            ImGui::Checkbox("It worked", &s_Worked[i]);
            ImGui::PopID();
        }
    }

    FixWay();
    if (s_Way < 0)
    {
        ImGui::TextDisabled("E3, E4 and E5 show once an E2 or E6 way is ticked as working.");
    }
    else
    {
        const ETry way = CharLab::kWays[s_Way];
        if (ImGui::CollapsingHeader("Paste with", ImGuiTreeNodeFlags_DefaultOpen))
        {
            for (int i = 0; i < kWayCount; i++)
                if (s_Worked[i])
                {
                    ImGui::PushID(200 + i);
                    if (ImGui::RadioButton(CharLab::Title(CharLab::kWays[i]), s_Way == i)) s_Way = i;
                    ImGui::PopID();
                }
        }
        if (ImGui::CollapsingHeader("E3. When does the game read the clipboard?", ImGuiTreeNodeFlags_DefaultOpen))
        {
            ImGui::TextWrapped("Copy the E2 text from Notepad again (only text: anything else is refused). E3 pastes it, then "
                               "puts \"%s\" on the clipboard at once, and your text back a second later.",
                               CharLab::kE3After);
            if (ImGui::Button("E3")) Start(ETry::PasteChange, way, nullptr, aShowError);
            ImGui::SameLine();
            ImGui::TextUnformatted(CharLab::Title(ETry::PasteChange));
        }
        if (ImGui::CollapsingHeader("E4 and E5. Pasted texts", ImGuiTreeNodeFlags_DefaultOpen))
        {
            ImGui::TextWrapped("Copy puts the text on the clipboard (your click, as Copy report does); Paste then pastes it "
                               "and checks first that the clipboard still holds it.");
            const std::vector<CharLab::Text>& texts = CharLab::Texts();
            for (size_t i = 0; i < texts.size(); i++)
            {
                const CharLab::Text& t = texts[i];
                ImGui::PushID(300 + static_cast<int>(i));
                ImGui::Separator();
                ImGui::Text("%s. %s", t.Code.c_str(), t.Title.c_str());
                if (ImGui::SmallButton("Copy")) ImGui::SetClipboardText(t.Utf8.c_str());
                ImGui::SameLine();
                if (ImGui::SmallButton("Paste")) Start(ETry::PasteText, way, &t, aShowError);
                ImGui::TextWrapped("%s", t.Utf8.c_str());
                if (!t.Note.empty()) ImGui::TextDisabled("%s", t.Note.c_str());
                ImGui::PopID();
            }
        }
    }

    if (ImGui::CollapsingHeader("Log (also in the Nexus log, \"Char lab\")", ImGuiTreeNodeFlags_DefaultOpen))
    {
        const uint64_t seq = CharLabRun::Seq();
        if (seq != s_SeenSeq)
        {
            s_Lines   = CharLabRun::Lines();
            s_SeenSeq = seq;
        }
        if (s_Lines.empty()) ImGui::TextDisabled("No try yet.");
        for (const std::string& l : s_Lines) ImGui::TextWrapped("%s", l.c_str());
    }
    ImGui::PopTextWrapPos();
    ImGui::End();
}

#endif
