// SPDX-License-Identifier: LGPL-3.0-only
#include "ChatLook.h"

#include "ChatLine.h"
#include "Localization.h"

namespace ChatLook
{
    using MacroTree::EChannel;

    namespace
    {
        constexpr uint32_t kTag   = 0xD4D4D4;
        constexpr uint32_t kWhite = 0xFFFFFF;

        size_t SkipSpaces(const std::string& s, size_t i)
        {
            while (i < s.size())
            {
                uint32_t cp = 0;
                const size_t len = ChatLine::CodePointAt(s, i, cp);
                if (!ChatLine::IsSpaceLike(cp)) break;
                i += len;
            }
            return i;
        }

        size_t WordEnd(const std::string& s, size_t i)
        {
            while (i < s.size())
            {
                uint32_t cp = 0;
                const size_t len = ChatLine::CodePointAt(s, i, cp);
                if (ChatLine::IsSpaceLike(cp)) break;
                i += len;
            }
            return i;
        }

        // Current when the word isn't a channel's command.
        EChannel ChannelOf(const std::string& aWord)
        {
            // Our raw text format's own marks ("/d!", "/w[Name]") mean nothing to the game.
            if (aWord.find_first_of("[!") != std::string::npos) return EChannel::Current;
            return ChatLine::ParseLine(aWord).Channel;
        }

        void Add(Look& aLook, const std::string& aText, uint32_t aColour)
        {
            if (aText.empty()) return;
            aLook.Text += aText;
            if (!aLook.Runs.empty() && aLook.Runs.back().Colour == aColour) aLook.Runs.back().End = aLook.Text.size();
            else aLook.Runs.push_back({aLook.Text.size(), aColour});
        }

        std::string TypedLine(const SendPlan::Typed& t)
        {
            std::string out = t.Text;
            if (t.Tab) out = Localization::Fmt(TR("%s (then Tab, then) %s"), t.Text.c_str(), t.AfterTab.c_str());
            else if (t.Broadcast) out = Localization::Fmt(TR("In the squad broadcast box: %s"), t.Text.c_str());
            if (t.Pasted) out += std::string(" ") + TR("(the message is pasted with Ctrl+V, not typed)");
            return out;
        }
    }

    Colours ColoursOf(EChannel c)
    {
        switch (c)
        {
        case EChannel::Emote:   return {0xB5B5B5, 0xB5B5B5, 0xB5B5B5};
        case EChannel::Say:     return {kTag, 0x90FF90, kWhite};
        case EChannel::Map:     return {kTag, 0xFB6F57, 0xFFE8D8};
        case EChannel::Party:   return {kTag, 0x4BC8FF, 0xC5EAFF};
        case EChannel::Squad:   return {kTag, 0xDBFF70, 0xD8FFFD};
        case EChannel::Team:    return {kTag, 0xFE3535, kWhite};
        case EChannel::Reply:
        case EChannel::Whisper: return {kTag, 0xFF70FC, 0xFFA8FC};
        case EChannel::Guild:   return {kTag, 0xFFC444, 0xFFFCB1};
        case EChannel::Guild1:
        case EChannel::Guild2:
        case EChannel::Guild3:
        case EChannel::Guild4:
        case EChannel::Guild5:
        case EChannel::Guild6:  return {kTag, 0xA2955D, 0xFFFCB3};
        default:                return {kTag, kWhite, kWhite};
        }
    }

    const char* TagOf(EChannel c)
    {
        switch (c)
        {
        case EChannel::Say:     return "[S]";
        case EChannel::Map:     return "[M]";
        case EChannel::Party:   return "[P]";
        case EChannel::Squad:   return "[Squad]";
        case EChannel::Team:    return "[T]";
        case EChannel::Reply:
        case EChannel::Whisper: return "[W]";
        case EChannel::Guild:   return "[G]";
        case EChannel::Guild1:  return "[G1]";
        case EChannel::Guild2:  return "[G2]";
        case EChannel::Guild3:  return "[G3]";
        case EChannel::Guild4:  return "[G4]";
        case EChannel::Guild5:  return "[G5]";
        case EChannel::Guild6:  return "[G6]";
        default:                return "";
        }
    }

    Look Build(const SendPlan::Typed& t)
    {
        Look look;
        look.Typed = TypedLine(t);
        bool broadcast = t.Broadcast;
        look.Channel   = t.Tab ? EChannel::Whisper : broadcast ? EChannel::Squad : EChannel::Current;
        const std::string& box = t.Tab ? t.AfterTab : t.Text;

        // A channel command empties the box and the next one starts again ("/s /g hi" is guild
        // chat): the rule SendPlan's ValueStartsCommand follows too (SEC-013).
        // A broadcast's subgroup isn't shown: the game takes it out.
        const ChatLine::Target target = broadcast ? ChatLine::TargetIn(box) : ChatLine::Target{};
        size_t at = SkipSpaces(box, target.Length);
        while (at < box.size() && box[at] == '/')
        {
            const size_t   end = WordEnd(box, at);
            const EChannel c   = ChannelOf(box.substr(at, end - at));
            // Not a channel, or a whisper typed by hand (who gets it isn't known).
            if (c == EChannel::Current || c == EChannel::Whisper)
            {
                look.Kind    = EKind::Unknown;
                look.Channel = EChannel::Current;
                Add(look, TR("(a chat command: the game shows its own text)"), ColoursOf(EChannel::Emote).Message);
                return look;
            }
            look.Channel = c;
            broadcast    = false;
            at           = SkipSpaces(box, end);
        }
        if (at >= box.size())
        {
            look.Kind = EKind::Blank;
            Add(look, TR("(nothing: the message is empty)"), ColoursOf(EChannel::Emote).Message);
            return look;
        }

        const std::string message = box.substr(at);
        const Colours     col     = ColoursOf(look.Channel);
        if (look.Channel == EChannel::Current)
            look.Typed += std::string(" ") + TR("(goes to the channel your chat is on)");
        if (look.Channel == EChannel::Emote) // "You waves hello": no tag, no colon, one grey
        {
            Add(look, std::string(TR("You")) + " " + message, col.Message);
            return look;
        }
        if (*TagOf(look.Channel)) Add(look, std::string(TagOf(look.Channel)) + " ", col.Tag);
        if (broadcast) // no name in the game either
            Add(look, target.Subgroup ? TR("Subgroup") : TR("Squad"), col.Message);
        else if (look.Channel == EChannel::Whisper || look.Channel == EChannel::Reply)
        {
            Add(look, std::string(TR("To")) + " ", col.Message);
            const std::string own = std::string(ChatLine::ShortCommand(EChannel::Whisper)) + " ";
            Add(look, look.Channel == EChannel::Reply ? std::string(TR("the last player who whispered you"))
                      : t.Text.compare(0, own.size(), own) == 0 ? t.Text.substr(own.size()) : t.Text,
                col.Name);
        }
        else
            Add(look, TR("You"), col.Name);
        Add(look, ": " + message, col.Message);
        return look;
    }
}
