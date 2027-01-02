// SPDX-License-Identifier: LGPL-3.0-only
#pragma once

// Chat lines as text: the raw edit format, what gets typed into chat, and length checks.
// No Nexus or ImGui dependency (tested by tests/ChatLineTests.cpp).
//
// Raw format, one line per row, as you'd type it in game:
//   hello                 -> current channel
//   /s hello              -> Say            (also /say, and the German, French and Spanish forms)
//   /w [Some Name] hi     -> Whisper to "Some Name"
//   /d ! Stack on tag     -> Squad broadcast (sent as a broadcast only when you can broadcast)
//   /d ! /3 Move to B     -> Squad broadcast to subgroup 3
//   /g3 hi                -> Guild 3
// Any other "/..." text (e.g. "/wave") stays a current-channel message, so emotes and game
// commands still work.

#include <cstdint>
#include <string>
#include <vector>

#include "MacroTree.h"

namespace ChatLine
{
    // GW2's chat box limit, counted like the game counts: UTF-16 code units of the typed text.
    constexpr size_t kMaxChatLength = 199;
    // Longest whisper recipient we load or send (SEC-035): GW2 character names are at most 19
    // characters, plus 10 to spare. Counted in UTF-16 units, like kMaxChatLength.
    constexpr size_t kMaxRecipientLength = 19 + 10;

    using MacroTree::EChannel;
    using MacroTree::Line;

    // Short English command for a channel ("" for Current): "/s", "/g3"...
    const char* ShortCommand(EChannel aChannel);

    // Channel heading colour from the game's chat (as bhm-chat-macros uses), 0xRRGGBB.
    uint32_t ChannelColor(EChannel aChannel);

    // Chat text is one line of printable characters: every control character (C0 0x00-0x1F, DEL
    // 0x7F, and C1 U+0080-U+009F, UTF-8 0xC2 0x80-0x9F) becomes one space, so stored text can't
    // type an Enter, Tab or Escape of its own. Other bytes are kept as they are.
    std::string ControlsToSpaces(const std::string& aText);

    // Control characters in the row become spaces first (ControlsToSpaces).
    Line              ParseLine(const std::string& aText);
    std::string       SerializeLine(const Line& aLine);
    // Splits on newlines; blank rows are dropped. Inside a row, control characters become spaces.
    std::vector<Line> ParseRaw(const std::string& aText);
    std::string       SerializeRaw(const std::vector<Line>& aLines);

    // The text typed into the chat box for this line: "/s hello", or just "hello" for Current.
    // For whispers the recipient goes in a separate box, so it isn't included.
    std::string TypedText(const Line& aLine);

    // A squad broadcast to one subgroup (docs/design.md, "Broadcast to a subgroup"): the message
    // starts with "/3 ", which the game takes out. "/" and 1 to 15 at the very start, without a
    // leading zero, then a space or the end of the text.
    constexpr int kSubgroups = 15;
    struct Target
    {
        int    Subgroup = 0; // 0: no target, the whole squad
        size_t Length   = 0; // bytes of the text it takes up, with the space after it
    };
    // What a text typed into the broadcast box starts with, and the same for a line: only a Squad
    // line with Broadcast ticked has a target. Read from what the player wrote, never from a
    // placeholder's value (SendPlan refuses a value that would make one).
    Target TargetIn(const std::string& aText);
    Target BroadcastTarget(const Line& aLine);
    // The message without its target.
    std::string AfterTarget(const Line& aLine);
    // Nothing to send: no message, or only a target (and spaces).
    bool IsEmpty(const Line& aLine);
    // The editor's choices. SetSubgroup writes, changes or (0) removes the target; a line that isn't a
    // broadcast is left alone. Unticking Broadcast and picking another channel take it out.
    void SetSubgroup(Line& aLine, int aSubgroup);
    void SetBroadcast(Line& aLine, bool aOn);
    void SetChannel(Line& aLine, EChannel aChannel);

    // The UTF-8 code point at s[i] and its length in bytes. A byte that doesn't start a valid
    // sequence counts as one character U+FFFD (what the game gets), never as a space or "/".
    size_t CodePointAt(const std::string& s, size_t i, uint32_t& aCp);

    // Spaces the game might skip before a command: ASCII and Unicode white space and the
    // invisible spaces and joiners (on purpose more than Unicode's White_Space list). Used by
    // SendPlan (SEC-013) and SplitLong.
    bool IsSpaceLike(uint32_t cp);

    // Length as the game counts it (UTF-16 code units of UTF-8 text).
    size_t Utf16Length(const std::string& aUtf8);

    // The longest start of aUtf8 that is at most aMaxUnits UTF-16 units, never cutting a
    // character in two. Text that already fits is returned as it is.
    std::string CutToUtf16(const std::string& aUtf8, size_t aMaxUnits);

    // Splits a line that's too long for chat into two lines (docs/design.md, "Split a long line"):
    // the first keeps as much of the message as fits with its channel command, the second gets
    // the rest, on the same channel with the same recipient and Broadcast box (not the original's
    // Extra fields). It breaks at the last space that fits; never inside { } (a placeholder, up to
    // 64 bytes) or [ ] (a chat link: no spaces), and never so the second line starts with "/",
    // even after spaces or invisible characters (IsSpaceLike): that would type a command. With no such space it cuts
    // after the last whole character that fits, never before an accent or other combining mark,
    // next to a zero-width joiner, or inside a flag's pair of letters. Counted on the raw
    // text: placeholders are filled in later. A broadcast's subgroup (BroadcastTarget) is repeated on
    // the second line and counted in both. Returns false, leaving the outputs alone, when the
    // line already fits, has a newer version's channel, or has no place to break.
    bool SplitLong(const Line& aLine, Line& aFirst, Line& aSecond);

    // Makes raw text from a file or the clipboard valid UTF-8, as a macro's lines must be (they're
    // saved as JSON): every byte sequence that isn't UTF-8 (a stray byte, a cut-off character, an
    // overlong form, a surrogate, past U+10FFFF) becomes one U+FFFD replacement character, per
    // maximal invalid sequence as the Unicode standard recommends. Valid text is left as it is.
    // Returns true if anything was replaced (e.g. a file saved as Windows-1252: its accented
    // letters are replaced).
    bool RepairUtf8(std::string& aText);

    // The character counter's colour steps (docs/design.md, "Character counter").
    constexpr size_t kLengthWarnAt  = 150; // yellow from here
    constexpr size_t kLengthAlertAt = 180; // bright red from here
    enum class ELengthLevel { Normal, Near, Close, Over };
    ELengthLevel LengthLevel(size_t aLength);

    // Whether the line, as typed, is over kMaxChatLength (placeholders counted as they're written).
    // Cheap for any length: the import preview asks it for every line in every frame.
    bool IsTooLong(const Line& aLine);
}
