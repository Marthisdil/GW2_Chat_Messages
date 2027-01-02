// SPDX-License-Identifier: LGPL-3.0-only
#include "SendPlan.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>

#include "ChatLine.h"
#include "Localization.h"
#include "PasteRules.h"

namespace SendPlan
{
    using MacroTree::EChannel;
    using MacroTree::Line;
    using ChatLine::CodePointAt;
    using ChatLine::IsSpaceLike;

    namespace
    {
        void Add(Plan& p, EStep t, size_t line, std::string text = {}, int ms = 0, int frames = 0)
        {
            Step s;
            s.Type   = t;
            s.Line   = line;
            s.Text   = std::move(text);
            s.Ms     = ms;
            s.Frames = frames;
            p.Steps.push_back(std::move(s));
        }

        static_assert(kClearBackspaces > static_cast<int>(ChatLine::kMaxChatLength), "must empty a full chat box");
        static_assert(kClearChunk > 0 && kClearBackspaces % kClearChunk == 0, "whole chunks");

        // Empties the box that just opened: End, then Backspace in chunks (see kClearBackspaces).
        void AddClear(Plan& p, size_t line)
        {
            Add(p, EStep::KeyEnd, line);
            for (int done = 0; done < kClearBackspaces; done += kClearChunk)
            {
                Step s;
                s.Type   = EStep::ClearBox;
                s.Line   = line;
                s.Keys   = kClearChunk;
                s.Frames = kFramesAfterClearChunk;
                p.Steps.push_back(std::move(s));
            }
        }

        bool HasControlChar(const std::string& s) { return ChatLine::ControlsToSpaces(s) != s; }

        constexpr size_t kMissingListed = 8; // characters named in the error, then "..."

        // Whether a "/" chat could read as a command came from a placeholder value. aText is what's
        // typed into one box (from its start); aFromValue marks the bytes that came from a value
        // (shorter or empty = the rest was written by the user). Every "/" at the start, or right
        // after a command word and its spaces, must be the user's: a channel command empties the
        // box, so the next "/" starts a new command ("/g /w Name" whispers).
        bool ValueStartsCommand(const std::string& aText, const std::vector<bool>& aFromValue)
        {
            auto fromValue = [&](size_t k) { return k < aFromValue.size() && aFromValue[k]; };
            size_t i = 0;
            for (;;)
            {
                uint32_t cp = 0;
                while (i < aText.size())
                {
                    const size_t len = CodePointAt(aText, i, cp);
                    if (!IsSpaceLike(cp)) break;
                    i += len;
                }
                if (i >= aText.size() || aText[i] != '/') return false;
                if (fromValue(i)) return true;
                while (i < aText.size()) // the command word, up to the next space
                {
                    const size_t len = CodePointAt(aText, i, cp);
                    if (IsSpaceLike(cp)) break;
                    i += len;
                }
            }
        }

        // Whether the text starts like a subgroup ("/3") that a placeholder value made or finished: a
        // byte of that first word, or the character that ends it, came from a value.
        bool ValueMakesTarget(const std::string& aText, const std::vector<bool>& aFromValue)
        {
            size_t at = 0;
            uint32_t cp = 0;
            while (at < aText.size())
            {
                const size_t len = CodePointAt(aText, at, cp);
                if (!IsSpaceLike(cp)) break;
                at += len;
            }
            if (at >= aText.size() || aText[at] != '/') return false;
            size_t end = at + 1;
            while (end < aText.size() && aText[end] >= '0' && aText[end] <= '9') end++;
            if (end == at + 1) return false; // no number
            if (end < aText.size())
            {
                CodePointAt(aText, end, cp);
                if (!IsSpaceLike(cp)) return false; // "/3rd": a word, not a subgroup
            }
            for (size_t k = at; k <= end && k < aFromValue.size(); k++)
                if (aFromValue[k]) return true;
            return false;
        }

        // What's sent of a line: its message, and what's typed before it in the same box.
        struct Part
        {
            bool        Send      = false; // false: an empty line
            bool        Broadcast = false; // in the squad broadcast box
            bool        Pasted    = false;
            std::string Before;            // "/s ", or a broadcast's subgroup ("/3 ")
            std::string Message;
        };

        std::vector<bool> Prefixed(size_t aOwn, const std::vector<bool>& aFromValue)
        {
            std::vector<bool> out(aOwn, false);
            out.insert(out.end(), aFromValue.begin(), aFromValue.end());
            return out;
        }
    }

    Plan Build(const std::vector<Line>& aLines, bool aCanBroadcast, const std::vector<Origin>& aOrigins,
               unsigned aCodePage)
    {
        Plan plan;

        if (!aOrigins.empty() && aOrigins.size() != aLines.size())
        {
            plan.Error = TR("Internal error: the lines changed while placeholders were filled in.");
            return plan;
        }

        // Validate everything before planning anything.
        std::vector<Part> parts(aLines.size());
        for (size_t i = 0; i < aLines.size(); i++)
        {
            const Line& l = aLines[i];
            // A newer version's channel (MacroTree::Line::UnknownChannel): never sent, not even
            // empty, and never to the current channel instead.
            if (!l.UnknownChannel.empty())
            {
                plan.Error = Localization::Fmt(TR("Line %zu: its channel \"%s\" is from a newer version of the addon. "
                                                  "Update the addon, or pick another channel for it."),
                                               static_cast<size_t>(i + 1), l.UnknownChannel.c_str());
                return plan;
            }
            const std::string where = Localization::Fmt(TR("Line %zu: "), static_cast<size_t>(i + 1));
            // Before the empty check: "/3" from a value would count as a subgroup and nothing else.
            if (l.Channel == EChannel::Squad && l.SquadBroadcast && !aOrigins.empty() && ValueMakesTarget(l.Message, aOrigins[i].Message))
            {
                plan.Error = where + TR("a placeholder would pick the subgroup for the broadcast. Pick it in the list next to "
                                        "Broadcast, or write its number yourself.");
                return plan;
            }
            if (ChatLine::IsEmpty(l)) continue;
            Part& part = parts[i];
            part.Send  = true;
            if (ChatLine::Utf16Length(ChatLine::TypedText(l)) > ChatLine::kMaxChatLength)
            {
                plan.Error = where + Localization::Fmt(TR("too long for chat (over %zu characters)."), static_cast<size_t>(ChatLine::kMaxChatLength));
                return plan;
            }
            if (l.Channel == EChannel::Whisper && l.WhisperTo.empty())
            {
                plan.Error = where + TR("the whisper has no recipient.");
                return plan;
            }
            // A recipient is typed one character at a time on the game's window thread, and no
            // name is longer than this (SEC-035): a file could otherwise freeze the game.
            if (l.Channel == EChannel::Whisper && ChatLine::Utf16Length(l.WhisperTo) > ChatLine::kMaxRecipientLength)
            {
                plan.Error = where + Localization::Fmt(TR("the whisper recipient is too long (over %zu characters)."),
                                                       static_cast<size_t>(ChatLine::kMaxRecipientLength));
                return plan;
            }
            const bool whisper   = l.Channel == EChannel::Whisper;
            const bool broadcast = l.Channel == EChannel::Squad && l.SquadBroadcast && aCanBroadcast;
            // The broadcast box has no channels, only the subgroup the player wrote. In ordinary squad
            // chat that subgroup is left out. Else the command is what TypedText puts before the message.
            const size_t target = ChatLine::BroadcastTarget(l).Length;
            part.Broadcast = broadcast;
            part.Message   = l.Message.substr(target);
            if (broadcast) part.Before = l.Message.substr(0, target);
            else if (!whisper) part.Before = ChatLine::TypedText(l).substr(0, ChatLine::TypedText(l).size() - l.Message.size());
            // We type Message, and WhisperTo for whispers; the rest is our own text.
            if (HasControlChar(l.Message) || (whisper && HasControlChar(l.WhisperTo)))
            {
                plan.Error = where + TR("it has a control character (like a tab or a line break) that can't be typed into chat.");
                return plan;
            }
            // SEC-045: the game takes typed text only as the code page's bytes. A character the
            // code page doesn't have can't be typed (the sender refuses it too). In the message,
            // characters on the paste allow-list are pasted instead; a recipient is always typed.
            {
                const std::vector<uint32_t> to = whisper ? CodePage::Missing(l.WhisperTo, aCodePage, kMissingListed + 1)
                                                         : std::vector<uint32_t>{};
                if (!to.empty())
                {
                    plan.Error = where + Localization::Fmt(TR("the whisper recipient has characters that can't be typed into chat on "
                                                              "this PC: %s. Take them out, or use other characters."),
                                                           CodePage::Describe(to, kMissingListed).c_str());
                    return plan;
                }
                // Every missing character, not only the first few: one off the list refuses the line.
                const PasteRules::Sorted sorted = PasteRules::Sort(CodePage::Missing(l.Message, aCodePage));
                if (!sorted.Refused.empty())
                {
                    plan.Error = where + Localization::Fmt(TR("it has characters that can't be sent into chat on this PC, not even "
                                                              "pasted: %s. Take them out, or use other characters."),
                                                           CodePage::Describe(sorted.Refused, kMissingListed).c_str());
                    return plan;
                }
                if (!sorted.Pasted.empty())
                {
                    if (PasteRules::StartsCommand(part.Message))
                    {
                        plan.Error = where + TR("it's pasted into chat (it has characters that can't be typed on this PC), and "
                                                "pasted text can't start with \"/\". Pick the channel in the list instead of "
                                                "writing a chat command.");
                        return plan;
                    }
                    part.Pasted = true;
                }
            }
            if (!aOrigins.empty())
            {
                const Origin& o = aOrigins[i];
                bool message = false, to = false;
                if (whisper)
                {
                    to      = ValueStartsCommand(l.WhisperTo, o.WhisperTo); // the recipient box, after our "/w "
                    message = ValueStartsCommand(l.Message, o.Message);     // the message box, after Tab
                }
                else if (broadcast)
                    message = ValueStartsCommand(l.Message, o.Message);
                else
                {
                    // "/s hello": our own "/s " first, then the message, in one box. A subgroup that's
                    // left out is all the player's own (ValueMakesTarget).
                    const std::vector<bool> own(o.Message.begin() + static_cast<std::ptrdiff_t>(std::min(target, o.Message.size())), o.Message.end());
                    message = ValueStartsCommand(part.Before + part.Message, Prefixed(part.Before.size(), own));
                }
                if (message || to)
                {
                    plan.Error = where + (to ? TR("a placeholder would start a chat command in the whisper recipient (a \"/\" "
                                                  "at its start, or right after a command). Only a \"/\" you write yourself may do that.")
                                             : TR("a placeholder would start a chat command in the message (a \"/\" at its "
                                                  "start, or right after a command). Only a \"/\" you write yourself may do that."));
                    return plan;
                }
            }
        }

        bool clearedChat = false, clearedBroadcast = false; // each box is emptied once per macro
        for (size_t i = 0; i < aLines.size(); i++)
        {
            const Line& l    = aLines[i];
            const Part& part = parts[i];
            if (!part.Send) continue;

            if (plan.LinesToSend > 0) Add(plan, EStep::Pause, i, {}, kPauseBetweenLinesMs);
            plan.LinesToSend++;

            const bool broadcast = part.Broadcast;
            Add(plan, broadcast ? EStep::OpenSquadBroadcast : EStep::OpenChat, i);
            Add(plan, EStep::WaitChatOpen, i);
            bool& cleared = broadcast ? clearedBroadcast : clearedChat;
            if (!cleared)
            {
                AddClear(plan, i);
                cleared = true;
            }

            if (part.Pasted) plan.LinesPasted++;

            if (l.Channel == EChannel::Whisper)
            {
                // "/w " moves the cursor to the recipient box; Tab moves on to the message box.
                // Each move takes the game a few frames: pause before typing into the new box.
                Add(plan, EStep::Type, i, "/w ");
                Add(plan, EStep::Pause, i, {}, kPauseAfterWhisperCommandMs, kFramesAfterWhisperCommand);
                Add(plan, EStep::Type, i, l.WhisperTo);
                Add(plan, EStep::KeyTab, i);
                Add(plan, EStep::Pause, i, {}, kPauseAfterTabMs, kFramesAfterTab);
            }

            // The message: typed, or pasted after a drawn frame (so what's typed before it, a
            // command or a subgroup, is read first).
            if (!part.Pasted) Add(plan, EStep::Type, i, part.Before + part.Message);
            else
            {
                if (!part.Before.empty())
                {
                    Add(plan, EStep::Type, i, part.Before);
                    Add(plan, EStep::Pause, i, {}, 0, kFramesBeforePaste);
                }
                Add(plan, EStep::Paste, i, part.Message);
            }

            Add(plan, EStep::KeyEnter, i);
            Add(plan, EStep::WaitChatClosed, i);
        }

        if (plan.LinesToSend == 0) plan.Error = TR("There's nothing to send: every line is empty.");
        return plan;
    }

    Plan Prepare(const std::vector<Line>& aLines, bool aCanBroadcast, const Placeholders::Context& aContext,
                 const std::function<bool()>& aStop, unsigned aCodePage)
    {
        // A line that can't be sent at all is refused before any placeholder is filled in.
        for (const Line& l : aLines)
            if (!l.UnknownChannel.empty()) return Build(aLines, aCanBroadcast, {}, aCodePage);
        std::vector<Line> lines = aLines;
        std::vector<Origin> origins(lines.size()); // which bytes came from values
        for (size_t i = 0; i < lines.size(); i++)
        {
            std::pair<std::string*, std::vector<bool>*> fields[] = {{&lines[i].Message, &origins[i].Message},
                                                                     {&lines[i].WhisperTo, &origins[i].WhisperTo}};
            for (auto& [field, fromValue] : fields)
            {
                Plan stopped;
                if (aStop && aStop())
                {
                    stopped.Error = TR("Stopped.");
                    return stopped;
                }
                Placeholders::Result r = Placeholders::Expand(*field, aContext);
                if (!r.Error.empty())
                {
                    stopped.Error = Localization::Fmt(TR("Line %zu: "), static_cast<size_t>(i + 1)) + r.Error;
                    return stopped;
                }
                *field     = std::move(r.Text);
                *fromValue = std::move(r.FromValue);
            }
        }
        // Built from the filled-in text, so the 199-character and control character checks are on
        // what's really typed, and a value can't start a command (SEC-013).
        return Build(lines, aCanBroadcast, origins, aCodePage);
    }

    std::vector<Typed> Describe(const Plan& aPlan, const std::vector<Line>& aLines)
    {
        std::vector<Typed> out;
        if (!aPlan.Error.empty()) return out;
        for (const Step& s : aPlan.Steps)
        {
            if (s.Type == EStep::OpenChat || s.Type == EStep::OpenSquadBroadcast)
            {
                Typed t;
                t.Line      = s.Line;
                t.Channel   = s.Line < aLines.size() ? aLines[s.Line].Channel : EChannel::Current;
                t.Broadcast = s.Type == EStep::OpenSquadBroadcast;
                out.push_back(std::move(t));
            }
            else if (out.empty())
                continue; // every line starts by opening chat; nothing to attach this to
            else if (s.Type == EStep::KeyTab)
                out.back().Tab = true;
            else if (s.Type == EStep::Type || s.Type == EStep::Paste)
            {
                (out.back().Tab ? out.back().AfterTab : out.back().Text) += s.Text;
                if (s.Type == EStep::Paste) out.back().Pasted = true;
            }
        }
        return out;
    }
}
