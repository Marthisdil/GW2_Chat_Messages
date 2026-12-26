// SPDX-License-Identifier: LGPL-3.0-only
#include "PackUpdate.h"

#include <algorithm>
#include <set>

#include "Exchange.h"

namespace PackUpdate
{
    namespace
    {
        using MacroTree::EChannel;
        using MacroTree::Line;
        using MacroTree::Node;

        bool SameLine(const Line& aA, const Line& aB)
        {
            if (aA.UnknownChannel != aB.UnknownChannel || aA.Message != aB.Message) return false;
            if (!aA.UnknownChannel.empty()) return true;
            return aA.Channel == aB.Channel
                && (aA.Channel != EChannel::Whisper || aA.WhisperTo == aB.WhisperTo)
                && (aA.Channel != EChannel::Squad || aA.SquadBroadcast == aB.SquadBroadcast);
        }

        bool SameFilter(const Node& aA, const Node& aB)
        {
            const auto modes = [](const Node& n) { return n.GameModes == MacroTree::GM_None ? MacroTree::GM_All : n.GameModes; };
            return modes(aA) == modes(aB)
                && std::set<int>(aA.MapIds.begin(), aA.MapIds.end()) == std::set<int>(aB.MapIds.begin(), aB.MapIds.end());
        }
    }

    bool SameNote(const std::string& aMine, const std::string& aPack)
    {
        if (aMine == MacroTree::Tree::CleanNote(aPack)) return true;
        const std::string first = aMine.substr(0, aMine.find('\n'));
        return Exchange::HasSourceTime(first) && aMine == Exchange::NoteWithSource(aPack, first);
    }

    bool SameContent(const Node& aMine, const Node& aPack)
    {
        if (aMine.Type != aPack.Type || aMine.IsChain() != aPack.IsChain() || !SameFilter(aMine, aPack)) return false;
        if (aMine.IsFolder()) return !aMine.IsChain() || SameNote(aMine.Note, aPack.Note);
        return aMine.RandomLine == aPack.RandomLine
            && std::equal(aMine.Lines.begin(), aMine.Lines.end(), aPack.Lines.begin(), aPack.Lines.end(), SameLine)
            && SameNote(aMine.Note, aPack.Note);
    }
}
