// SPDX-License-Identifier: LGPL-3.0-only
#pragma once

// How a sent line reads in the game's chat, for Preview (docs/design.md, "Preview in the chat
// look"): the channel's tag, the name and the message in the game's own colours, measured from
// pictures of the chat (docs/reference/gw2-chat-look.md). The player is always "You", never the
// character's name. No Nexus or ImGui dependency (tested by tests/ChatLookTests.cpp).

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

#include "SendPlan.h"

namespace ChatLook
{
    // A line's three colours, 0xRRGGBB.
    struct Colours
    {
        uint32_t Tag;     // "[S]"
        uint32_t Name;
        uint32_t Message; // also "To" and the colon
    };
    Colours ColoursOf(MacroTree::EChannel aChannel);

    // "[S]", "[G1]"... as the English client writes it; "" for Current, Emote and Reply's unknowns.
    const char* TagOf(MacroTree::EChannel aChannel);

    enum class EKind
    {
        Said,    // a line of chat
        Unknown, // a command such as /wave: the game writes its own text, which we can't know
        Blank,   // only spaces: nothing to show
    };

    struct Look
    {
        EKind              Kind    = EKind::Said;
        MacroTree::EChannel Channel = MacroTree::EChannel::Current; // where it ends up
        std::string        Text;
        // Text's colours: each covers the bytes from the end of the one before up to its End.
        struct Run { size_t End; uint32_t Colour; };
        std::vector<Run>   Runs;
        std::string        Typed; // what's typed for it, for the small line under it
    };

    // aTyped comes from SendPlan::Describe (placeholders filled in). A channel command written at
    // the start of a message decides the channel, as in the game: the last one counts.
    Look Build(const SendPlan::Typed& aTyped);
}
