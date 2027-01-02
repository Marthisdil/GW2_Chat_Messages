// SPDX-License-Identifier: LGPL-3.0-only
#pragma once

// The Hotkeys window's rows (docs/design.md, "Hotkey overview"): every macro with a hotkey, where
// it sends and works, and what else uses its key. The checks here are the only ones: the macro
// editor's warnings and Check my setup use them too. Reads only: nothing here changes a macro or
// asks Windows for a key (the caller hands in the answers). Render thread only (the game keys'
// names come from Localization::LookupText). No Nexus or ImGui dependency. Tested by
// tests/HotkeyListTests.cpp.

#include <cstddef>
#include <cstdint>
#include <functional>
#include <array>
#include <string>
#include <unordered_map>
#include <vector>

#include "GameBinds.h"
#include "Hotkey.h"
#include "MacroTree.h"

namespace HotkeyList
{
    constexpr size_t kMaxSharedNames = 10; // macros named in one "Also set on", then ", ..."

    // What's wrong with a hotkey, or what else its key does.
    enum class EProblem : uint8_t
    {
        NeedsModifier, // a plain mouse button, saved before they needed Ctrl, Alt or Shift
        Windows,       // another program's Windows shortcut: the key never reaches the game
        Shared,        // on another macro that can be active at the same time. What: its name(s)
        NexusKeeps,    // a Nexus keybind that keeps the key. What: the keybind
        NexusShares,   // a Nexus keybind that lets it through. What: the keybind
        Game,          // a game key. What: the actions, quoted
    };
    struct Problem
    {
        EProblem    Kind = EProblem::Game;
        std::string What;
    };
    // The hotkey sends nothing because of it (everywhere, or where both macros are active).
    bool Never(EProblem aKind);

    // Where the game keys come from, as the texts say it ("your saved bindings, 2026-12-03").
    struct Keys
    {
        const GameBinds::Table* Table = nullptr;
        std::string             Source;
    };

    // Every game action on a key, in quotes ("Dodge", "Mount ability 1"), or "": not a game key.
    std::string GameActions(const GameBinds::Table& aTable, const Hotkey::Combo& aCombo);
    // What else uses a key, whatever macro it's for: a Nexus keybind, then the game.
    std::vector<Problem> KeyUses(const GameBinds::Table& aTable, const Hotkey::Combo& aCombo);
    // The names of the other macros in aSameKey that can be active together with aMacro, or "".
    std::string SharedWith(const MacroTree::Node& aMacro, const std::vector<const MacroTree::Node*>& aSameKey);

    // SharedWith for every macro on one hotkey. It sorts them by game modes and map first, so a macro is never
    // compared with each of the others: a file can put thousands on one key (SEC-098). Points into the library:
    // only for use while that doesn't change.
    class SameKey
    {
    public:
        explicit SameKey(const std::vector<const MacroTree::Node*>& aMacros);
        SameKey(const SameKey&) = delete; // built in place (try_emplace), never copied or moved
        SameKey& operator=(const SameKey&) = delete;
        // The same text as SharedWith. "" for a macro that isn't one of them.
        std::string SharedWith(const MacroTree::Node& aMacro) const;

    private:
        // Places in m_Macros, in order, for each set of game modes (MacroTree::EGameMode bits).
        using ByModes = std::array<std::vector<size_t>, MacroTree::GM_All + 1>;
        std::vector<const MacroTree::Node*>              m_Macros;
        std::vector<MacroTree::Reach>                    m_Reach; // m_Macros'
        std::unordered_map<const MacroTree::Node*, size_t> m_At;
        ByModes                                          m_Any;    // active on every map
        ByModes                                          m_Limited; // only on some maps
        std::unordered_map<int, ByModes>                 m_OnMap;  // those again, by each of their maps
    };
    // Every problem of aMacro's hotkey, in the order they're shown. A hotkey that needs a modifier
    // has only that one. aSameKey: the macros with the same hotkey, aMacro too.
    std::vector<Problem> Problems(const MacroTree::Node& aMacro, const SameKey& aSameKey,
                                  const GameBinds::Table& aTable, Hotkey::EShortcut aShortcut);
    // A problem in words, as under the hotkey in the macro editor.
    std::string Words(const Problem& aProblem, const Hotkey::Combo& aCombo, const Keys& aKeys);

    // Where something works: "Everywhere", "WvW", "PvE, PvP", "On 1 map", "PvE on 2 maps".
    // aMaps: how many maps it's limited to (aAnyMap: none).
    std::string ModesWords(uint8_t aModes); // "" for every game mode
    std::string WhereWords(uint8_t aModes, bool aAnyMap, size_t aMaps);

    struct Row
    {
        uint64_t    Id = 0; // the macro's
        std::string Key;    // "Ctrl+1"
        std::string Macro;
        std::string Folder; // "Guild > Raids", or "Top level"
        std::string SendsTo; // its channels, never a whisper's name (the list can be copied)
        std::string WorksIn; // its own filter and its folders' together; "Nowhere" when they never meet
        struct Line
        {
            std::string Text;
            bool        Never = false;
        };
        std::vector<Line> Problems;
    };

    // One row for each macro in the library (not the trash bin) that has a hotkey, mouse buttons
    // included, in tree order. aShortcut: what's known about a key as a Windows shortcut; asked for
    // Hotkey::kShortcutListMax different keys at most.
    std::vector<Row> Build(const MacroTree::Tree& aTree, const Keys& aKeys,
                           const std::function<Hotkey::EShortcut(const Hotkey::Combo&)>& aShortcut);

    enum class EColumn : uint8_t { Key, Macro, Folder, SendsTo, WorksIn };
    // Sorts by a column: numbers in number order, upper and lower case and accents alike. Rows that are
    // the same there go by key, then by macro, always upwards.
    void Sort(std::vector<Row>& aRows, EColumn aColumn, bool aDescending);

    // The rows as text, one a line (CRLF): "Ctrl+1  Stack on tag  [Squad broadcast]  WvW".
    // aOnlyProblems: only the rows with a problem, as in the window.
    std::string ToText(const std::vector<Row>& aRows, bool aOnlyProblems);
}
