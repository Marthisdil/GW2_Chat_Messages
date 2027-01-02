// SPDX-License-Identifier: LGPL-3.0-only
// Tests for HotkeyList (the Hotkeys window's rows and the hotkey checks it shares with the editor).

#include <string>

#include "HotkeyList.h"
#include "TestCheck.h"

using namespace HotkeyList;
using namespace MacroTree;

namespace
{
    Node* Macro(Tree& aTree, Node* aFolder, const char* aName, const char* aKey, EChannel aChannel = EChannel::Say)
    {
        Node* m = aTree.AddMacro(aFolder, aName).Target;
        m->Hotkey = Hotkey::FromString(aKey);
        Line l;
        l.Channel = aChannel;
        l.Message = "Hi";
        m->Lines  = {l};
        return m;
    }

    std::vector<Row> Rows(const Tree& aTree, const Keys& aKeys = {}) { return HotkeyList::Build(aTree, aKeys, nullptr); }

    bool Has(const std::vector<Problem>& aList, EProblem aKind)
    {
        for (const Problem& p : aList)
            if (p.Kind == aKind) return true;
        return false;
    }

    void TestRows()
    {
        Tree t;
        CHECK(Rows(t).empty());
        Node* wvw  = t.AddFolder(nullptr, "WvW").Target;
        Node* tags = t.AddFolder(wvw, "Tags").Target;
        wvw->GameModes = GM_WvW;
        Node* a = Macro(t, tags, "Stack on tag", "Ctrl+Shift+F9", EChannel::Squad);
        a->Lines[0].SquadBroadcast = true;
        a->MapIds = {38, 95};
        Macro(t, nullptr, "No hotkey", "");
        Node* b = Macro(t, nullptr, "Secret friend", "Ctrl+Mouse 4", EChannel::Whisper); // mouse buttons too
        b->Lines[0].WhisperTo = "Some.1234";
        Node* c = Macro(t, nullptr, "Binned", "Ctrl+Shift+F10");
        CHECK(t.MoveToTrash(*c, "2027-01-01 10:00").Ok); // not the trash bin

        const std::vector<Row> r = Rows(t);
        CHECK(r.size() == 2);
        CHECK(r[0].Id == a->Id && r[0].Key == "Ctrl+Shift+F9" && r[0].Macro == "Stack on tag");
        CHECK(r[0].Folder == "WvW > Tags" && r[0].SendsTo == "Squad broadcast");
        CHECK(r[0].WorksIn == "WvW on 2 maps"); // the folder's filter and its own together
        CHECK(r[0].Problems.empty());
        CHECK(r[1].Folder == "Top level" && r[1].SendsTo == "Whisper" && r[1].WorksIn == "Everywhere"); // no name
        a->GameModes = GM_PvE; // in a WvW folder
        CHECK(Rows(t)[0].WorksIn == "Nowhere");
        CHECK(WhereWords(GM_All, false, 1) == "On 1 map" && WhereWords(GM_PvE | GM_PvP, true, 0) == "PvE, PvP");
    }

    void TestProblems()
    {
        const GameBinds::Table none; // GW2's defaults
        Tree t;
        Node* a = Macro(t, nullptr, "A", "Ctrl+Shift+F9");
        Node* b = Macro(t, nullptr, "B", "Ctrl+Shift+F9");
        Node* c = Macro(t, nullptr, "C", "Ctrl+Shift+F9");
        b->GameModes = GM_WvW;
        c->GameModes = GM_PvE;
        const std::vector<const Node*> same = {a, b, c};
        CHECK(SharedWith(*a, same) == "B, C");
        CHECK(SharedWith(*b, same) == "A"); // never active together with C
        CHECK(Problems(*a, {a}, none, Hotkey::EShortcut::Unknown).empty());
        std::vector<Problem> p = Problems(*b, same, none, Hotkey::EShortcut::Taken);
        CHECK(p.size() == 2 && p[0].Kind == EProblem::Windows && p[1].Kind == EProblem::Shared);

        // A plain mouse button never fires: only that is said.
        Node* m = Macro(t, nullptr, "M", "Mouse 4");
        p = Problems(*m, {m, a}, none, Hotkey::EShortcut::Taken);
        CHECK(p.size() == 1 && p[0].Kind == EProblem::NeedsModifier);
        a->Hotkey = {};
        CHECK(Problems(*a, same, none, Hotkey::EShortcut::Taken).empty());

        // Nexus' keybinds and the game's keys.
        GameBinds::Table keys;
        keys.Source = GameBinds::ESource::Saved;
        keys.Game.push_back({Hotkey::FromString("F2"), 1, "Dodge", false});
        keys.Addons.push_back({"KB_MENU", Hotkey::FromString("F2"), false});
        keys.Addons.push_back({"TIMERS", Hotkey::FromString("F3"), true});
        a->Hotkey = Hotkey::FromString("F2");
        p = Problems(*a, {}, keys, Hotkey::EShortcut::Free);
        CHECK(p.size() == 2 && p[0].Kind == EProblem::NexusKeeps && p[0].What == "KB_MENU");
        CHECK(p[1].Kind == EProblem::Game && p[1].What == "\"Dodge\"");
        CHECK(Has(KeyUses(keys, Hotkey::FromString("F3")), EProblem::NexusShares));
        CHECK(KeyUses(keys, {}).empty());
        CHECK(Never(EProblem::Shared) && Never(EProblem::NexusKeeps) && Never(EProblem::Windows) && Never(EProblem::NeedsModifier));
        CHECK(!Never(EProblem::Game) && !Never(EProblem::NexusShares));

        // The words, with where the keys come from.
        const Keys from{&keys, "Nexus, 2026-02-24"};
        CHECK(Words(p[1], a->Hotkey, from) == "F2 is \"Dodge\" in your game keys (from Nexus, 2026-02-24), so pressing it does both.");
        CHECK(Words(p[1], a->Hotkey, {}).find("GW2's default keys") != std::string::npos);
        CHECK(Words({EProblem::Shared, "B"}, a->Hotkey, from) == "Also set on: B. Where both are active, this hotkey sends nothing.");
        const std::vector<Row> rows = Rows(t, from);
        CHECK(rows[0].Problems.size() == 2 && rows[0].Problems[0].Never && !rows[0].Problems[1].Never);
    }

    void TestLimits()
    {
        Tree t;
        std::vector<const Node*> same;
        for (int i = 0; i < 12; i++) same.push_back(Macro(t, nullptr, ("M" + std::to_string(i)).c_str(), "Ctrl+Shift+F9"));
        CHECK(SharedWith(*same[0], same) == "M1, M2, M3, M4, M5, M6, M7, M8, M9, M10, ...");
        same.pop_back();
        CHECK(SharedWith(*same[0], same) == "M1, M2, M3, M4, M5, M6, M7, M8, M9, M10");

        // Windows is asked about a limited number of keys, and never about a mouse button.
        Tree many;
        for (uint16_t key = 'A'; key <= 'Z'; key++)
            for (int mods = 1; mods < 8; mods++)
            {
                Node* m = many.AddMacro(nullptr, std::string(1, static_cast<char>(key)) + std::to_string(mods)).Target;
                m->Hotkey.Key   = key;
                m->Hotkey.Ctrl  = (mods & 1) != 0;
                m->Hotkey.Alt   = (mods & 2) != 0;
                m->Hotkey.Shift = (mods & 4) != 0;
            }
        for (uint16_t key = 0x70; key < 0x7C; key++) many.AddMacro(nullptr, "F" + std::to_string(key)).Target->Hotkey.Key = key;
        for (uint16_t key = 0x70; key < 0x7C; key++)
        {
            Node* m = many.AddMacro(nullptr, "CF" + std::to_string(key)).Target;
            m->Hotkey.Key  = key;
            m->Hotkey.Ctrl = true;
        }
        Macro(many, nullptr, "Mouse", "Ctrl+Mouse 5");
        size_t asked = 0;
        bool   mouse = false;
        const std::vector<Row> r = HotkeyList::Build(many, {}, [&](const Hotkey::Combo& c)
        {
            asked++;
            mouse = mouse || Hotkey::IsMouseKey(c.Key);
            return Hotkey::EShortcut::Taken;
        });
        CHECK(r.size() == 26 * 7 + 25 && asked == Hotkey::kShortcutListMax && !mouse);
    }

    std::string Order(const std::vector<Row>& aRows)
    {
        std::string s;
        for (const Row& r : aRows) s += (s.empty() ? "" : " ") + r.Macro;
        return s;
    }

    void TestSortAndText()
    {
        Tree t;
        Node* f = t.AddFolder(nullptr, "Guild").Target;
        Macro(t, f, "b", "Ctrl+Shift+F10", EChannel::Party);
        Macro(t, nullptr, "C", "Ctrl+Shift+F2");
        Macro(t, f, "A", "Ctrl+Shift+F9")->GameModes = GM_WvW;
        std::vector<Row> r = Rows(t);
        Sort(r, EColumn::Key, false);
        CHECK(Order(r) == "C A b"); // F2, F9, F10
        Sort(r, EColumn::Key, true);
        CHECK(Order(r) == "b A C");
        Sort(r, EColumn::Macro, false);
        CHECK(Order(r) == "A b C"); // case doesn't matter
        Sort(r, EColumn::Folder, false);
        CHECK(Order(r) == "A b C"); // the same folder: by key
        Sort(r, EColumn::Folder, true);
        CHECK(Order(r) == "C A b"); // ... also downwards
        Sort(r, EColumn::SendsTo, false);
        CHECK(Order(r) == "b C A"); // Party, Say, Say
        Sort(r, EColumn::WorksIn, false);
        CHECK(Order(r) == "C b A");

        CHECK(ToText(r, false) == "Ctrl+Shift+F2  C  [Say]  Everywhere\r\nCtrl+Shift+F10  b  [Party]  Everywhere\r\n"
                                  "Ctrl+Shift+F9  A  [Say]  WvW\r\n");
        CHECK(ToText(r, true).empty());
        r[1].Problems.push_back({"x", true});
        r[1].SendsTo.clear(); // a macro without lines
        CHECK(ToText(r, true) == "Ctrl+Shift+F10  b  Everywhere\r\n");
    }
}

void RunHotkeyListTests()
{
    TestRows();
    TestProblems();
    TestLimits();
    TestSortAndText();
}
