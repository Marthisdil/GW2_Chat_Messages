// SPDX-License-Identifier: LGPL-3.0-only
// Tests for src/PackUpdate.* (updating a pack of the macro pack library without losing the player's own changes).

#include <algorithm>
#include <ctime>
#include <functional>
#include <string>

#include "Exchange.h"
#include "MacroTree.h"
#include "PackUpdate.h"
#include "TestCheck.h"

namespace
{
    using MacroTree::EChannel;
    using MacroTree::Node;
    using MacroTree::Tree;
    using PackUpdate::SameContent;
    using PackUpdate::SameNote;

    const std::string& SourceLine()
    {
        static const std::string s_Line = Exchange::SourceNoteLine(Exchange::ESource::PackLibrary, 1798279200);
        return s_Line;
    }

    void TestSameNote()
    {
        const std::string  p    = "The camp's champions.\nStart at the north gate.";
        const std::string& line = SourceLine();
        CHECK(SameNote(p, p) && SameNote("", ""));
        CHECK(SameNote(line + "\n" + p, p) && SameNote(line, ""));
        CHECK(!SameNote(line + "\nmine", p) && !SameNote("mine", p) && !SameNote("", p) && !SameNote(p, ""));
        // The addon's language changed since: IsSourceLine doesn't know the line any more.
        const std::string german = "Importiert 2026-12-26 10:00 UTC aus der Makropaket-Bibliothek.";
        CHECK(!Exchange::IsSourceLine(german));
        CHECK(SameNote(german + "\n" + p, p) && SameNote(german, ""));
        CHECK(!SameNote(german + "\n" + p + "!", p));
        // A first line of the player's own.
        CHECK(!SameNote("Meet at the camp\n" + p, p));
        CHECK(!SameNote("Meet at the camp", ""));
        // Accepted: one with a time in exactly that form can't be told from ours.
        CHECK(SameNote("Raid 2026-12-26 10:00 UTC\n" + p, p));
        CHECK(!SameNote("Raid 2026-12-26 10:00\n" + p, p));
        // The note was cut to make room for the line.
        const std::string longNote(MacroTree::kMaxNoteLength, 'x');
        CHECK(Exchange::NoteWithSource(longNote, line) != line + "\n" + longNote);
        CHECK(SameNote(Exchange::NoteWithSource(longNote, line), longNote));
        CHECK(SameNote("a\nb", "a\r\nb  ")); // the pack's is cleaned as an import's is
    }

    void TestHasSourceTime()
    {
        using Exchange::HasSourceTime;
        CHECK(HasSourceTime(SourceLine()) && HasSourceTime("2026-12-26 10:00 UTC") && HasSourceTime("x2026-12-26 10:00 UTCx"));
        CHECK(!HasSourceTime("") && !HasSourceTime("2026-12-26 10:00") && !HasSourceTime("2026-1-26 10:00 UTC"));
        CHECK(!HasSourceTime(std::string(Exchange::kMaxSourceLineBytes, 'x') + " 2026-12-26 10:00 UTC"));
    }

    // Whether a macro is still the pack's after aEdit.
    bool SameAfter(const std::function<void(Node&)>& aEdit)
    {
        Tree  tree;
        Node& pack = *tree.AddMacro(nullptr, "Formup").Target;
        pack.Lines  = {{EChannel::Squad, "Form up!", "", true}, {EChannel::Whisper, "Now", "Bob", false}};
        pack.MapIds = {15, 50};
        pack.Note   = "The pack's";
        Node& mine  = *tree.Duplicate(pack).Target;
        CHECK(SameContent(mine, pack));
        aEdit(mine);
        const bool same = SameContent(mine, pack);
        CHECK(same == SameContent(pack, mine) || mine.Note != pack.Note);
        return same;
    }

    void TestSameContent()
    {
        // Always the player's: not a change.
        CHECK(SameAfter([](Node& m) { m.Hotkey.Key = 'K'; }));
        CHECK(SameAfter([](Node& m) { m.Favourite = true; }));
        CHECK(SameAfter([](Node& m) { m.Colour = "blue"; }));
        CHECK(SameAfter([](Node& m) { m.Name = "Mine"; }));
        CHECK(SameAfter([](Node& m) { m.CooldownSec = 30; }));
        CHECK(SameAfter([](Node& m) { m.Schedule.EveryMin = 45; }));
        CHECK(SameAfter([](Node& m) { m.LinkFile = "a.txt"; }));
        CHECK(SameAfter([](Node& m) { m.Note = SourceLine() + "\nThe pack's"; }));
        CHECK(SameAfter([](Node& m) { std::reverse(m.MapIds.begin(), m.MapIds.end()); }));
        CHECK(SameAfter([](Node& m) { m.GameModes = MacroTree::GM_None; })); // no mode ticked: every mode
        // Fields a line's channel doesn't use.
        CHECK(SameAfter([](Node& m) { m.Lines[0].WhisperTo = "Bob"; m.Lines[1].SquadBroadcast = true; }));

        CHECK(!SameAfter([](Node& m) { m.Lines[0].Message = "Form up?"; }));
        CHECK(!SameAfter([](Node& m) { m.Lines[0].Channel = EChannel::Party; }));
        CHECK(!SameAfter([](Node& m) { m.Lines[0].UnknownChannel = "newer"; }));
        CHECK(!SameAfter([](Node& m) { m.Lines[1].WhisperTo = "Bobby"; }));
        CHECK(!SameAfter([](Node& m) { m.Lines[0].SquadBroadcast = false; }));
        CHECK(!SameAfter([](Node& m) { std::swap(m.Lines[0], m.Lines[1]); }));
        CHECK(!SameAfter([](Node& m) { m.Lines.pop_back(); }));
        CHECK(!SameAfter([](Node& m) { m.MapIds.push_back(18); }));
        CHECK(!SameAfter([](Node& m) { m.MapIds.clear(); }));
        CHECK(!SameAfter([](Node& m) { m.GameModes = MacroTree::GM_WvW; }));
        CHECK(!SameAfter([](Node& m) { m.RandomLine = true; }));
        CHECK(!SameAfter([](Node& m) { m.Note = "Mine"; }));

        // A folder: its filter. A chain: its note too. Not what's inside.
        Tree  tree;
        Node& a = *tree.AddFolder(nullptr, "A").Target;
        Node& b = *tree.AddFolder(nullptr, "B").Target;
        tree.AddMacro(&a, "Only in A");
        a.Colour = "red";
        CHECK(SameContent(a, b));
        a.GameModes = MacroTree::GM_PvE;
        CHECK(!SameContent(a, b));
        Node& c = *tree.AddChain(nullptr, "C").Target;
        Node& d = *tree.AddChain(nullptr, "D").Target;
        CHECK(SameContent(c, d));
        c.Note = "Bring blockers";
        CHECK(!SameContent(c, d));
        // Different kinds of item are never the same.
        CHECK(!SameContent(b, d) && !SameContent(b, *a.Children[0]));
    }
}

void RunPackUpdateTests()
{
    TestSameNote();
    TestHasSourceTime();
    TestSameContent();
}
