// SPDX-License-Identifier: LGPL-3.0-only
// Unit tests for src/ChatLook.* (Preview in the chat look). Run by tools/run_tests.ps1.

#include <string>
#include <vector>

#include "ChatLook.h"
#include "TestCheck.h"

using namespace ChatLook;
using MacroTree::EChannel;
using MacroTree::Line;

namespace
{
    Look Of(EChannel aChannel, const std::string& aMessage, const std::string& aTo = "", bool aBroadcast = false, bool aCommander = false)
    {
        Line l;
        l.Channel = aChannel; l.Message = aMessage; l.WhisperTo = aTo; l.SquadBroadcast = aBroadcast;
        const std::vector<Line> lines{l};
        const auto typed = SendPlan::Describe(SendPlan::Build(lines, aCommander, {}, 1252), lines);
        CHECK(typed.size() == 1);
        return typed.empty() ? Look{} : Build(typed[0]);
    }

    // The part of the text drawn in run i.
    std::string RunText(const Look& l, size_t i)
    {
        if (i >= l.Runs.size()) return "<none>";
        const size_t from = i ? l.Runs[i - 1].End : 0;
        return l.Text.substr(from, l.Runs[i].End - from);
    }
}

void RunChatLookTests()
{
    // Every channel: its tag, "You", the message; the typed command under it.
    Look l = Of(EChannel::Say, "hello!");
    CHECK(l.Kind == EKind::Said && l.Text == "[S] You: hello!" && l.Typed == "/s hello!");
    CHECK(l.Runs.size() == 3 && RunText(l, 0) == "[S] " && RunText(l, 1) == "You" && RunText(l, 2) == ": hello!");
    CHECK(l.Runs[1].Colour == ColoursOf(EChannel::Say).Name && l.Runs[2].Colour == ColoursOf(EChannel::Say).Message);
    CHECK(Of(EChannel::Map, "zzz").Text == "[M] You: zzz");
    CHECK(Of(EChannel::Party, "hello").Text == "[P] You: hello");
    CHECK(Of(EChannel::Squad, "hello").Text == "[Squad] You: hello");
    CHECK(Of(EChannel::Team, "hi").Text == "[T] You: hi");
    CHECK(Of(EChannel::Guild, "hi").Text == "[G] You: hi");
    CHECK(Of(EChannel::Guild1, "hi").Text == "[G1] You: hi");
    CHECK(Of(EChannel::Guild6, "hi").Text == "[G6] You: hi" && Of(EChannel::Guild6, "hi").Typed == "/g6 hi");
    // All of the text has a colour, for every channel.
    for (int i = 0; i < static_cast<int>(EChannel::Count); i++)
    {
        const Look x = Of(static_cast<EChannel>(i), "hi", "Some Name");
        CHECK(!x.Runs.empty() && x.Runs.back().End == x.Text.size() && x.Text.find("hi") != std::string::npos);
    }

    // A broadcast has no name; without a commander tag it's an ordinary squad line.
    l = Of(EChannel::Squad, "stack", "", true, true);
    CHECK(l.Text == "[Squad] Squad: stack" && l.Typed == "In the squad broadcast box: stack");
    l = Of(EChannel::Squad, "stack", "", true, false);
    CHECK(l.Text == "[Squad] You: stack" && l.Typed == "/d stack");

    // To one subgroup: the game takes the "/3" out and writes "Subgroup".
    l = Of(EChannel::Squad, "/3 stack", "", true, true);
    CHECK(l.Kind == EKind::Said && l.Text == "[Squad] Subgroup: stack" && l.Typed == "In the squad broadcast box: /3 stack");
    l = Of(EChannel::Squad, "/3 stack", "", true, false);
    CHECK(l.Text == "[Squad] You: stack" && l.Typed == "/d stack");

    // Whispers: "To", the recipient, and the Tab step under it.
    l = Of(EChannel::Whisper, "on my way", "Some Name");
    CHECK(l.Text == "[W] To Some Name: on my way" && l.Typed == "/w Some Name (then Tab, then) on my way");
    CHECK(RunText(l, 2) == "Some Name");
    CHECK(Of(EChannel::Reply, "thanks").Text == "[W] To the last player who whispered you: thanks");

    // Emotes: one grey line, no tag and no colon. Other commands are never shown as spoken text.
    l = Of(EChannel::Emote, "waves hello");
    CHECK(l.Text == "You waves hello" && l.Runs.size() == 1);
    for (const char* cmd : {"/wave", "/dance *", "/w Some Name hi", "/d! hi", "/squadinfo"})
    {
        l = Of(EChannel::Current, cmd);
        CHECK(l.Kind == EKind::Unknown && l.Typed == cmd && l.Text.find("You") == std::string::npos);
    }
    CHECK(Of(EChannel::Say, "/wave").Kind == EKind::Unknown); // chat takes "/s " first, then "/wave"
    CHECK(Of(EChannel::Whisper, "/wave", "Some Name").Kind == EKind::Unknown);

    // Current has no known channel: no tag. A command in the message picks one, the last one counts.
    l = Of(EChannel::Current, "hello");
    CHECK(l.Channel == EChannel::Current && l.Text == "You: hello");
    CHECK(l.Typed == "hello (goes to the channel your chat is on)");
    CHECK(Of(EChannel::Current, "/g hi").Text == "[G] You: hi");
    CHECK(Of(EChannel::Current, "/G3 hi").Text == "[G3] You: hi");
    CHECK(Of(EChannel::Say, "/p hi").Text == "[P] You: hi");
    CHECK(Of(EChannel::Squad, "/s hi", "", true, true).Text == "[S] You: hi");
    // A "/" further on is ordinary text, and so is a lone "!" after a command.
    CHECK(Of(EChannel::Current, "1 / 2").Text == "You: 1 / 2");
    CHECK(Of(EChannel::Current, "/d ! hi").Text == "[Squad] You: ! hi");

    // Nothing to show.
    CHECK(Of(EChannel::Say, "   ").Kind == EKind::Blank);
    CHECK(Of(EChannel::Current, "/g").Kind == EKind::Blank);

    // A pasted line says so, and keeps its characters.
    l = Of(EChannel::Say, "\xE2\x98\x85 ready");
    CHECK(l.Text == "[S] You: \xE2\x98\x85 ready");
    CHECK(l.Typed == "/s \xE2\x98\x85 ready (the message is pasted with Ctrl+V, not typed)");
}
