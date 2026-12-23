// SPDX-License-Identifier: LGPL-3.0-only
#pragma once

// Advanced options (docs/design.md, "Advanced options"): features most players never need, kept
// out of sight behind one checkbox (the settings' Advanced tab) so the addon stays simple to learn. While
// the box is off, those features are hidden and don't work; nothing the user set is deleted. No
// Nexus or ImGui dependency. Tested by tests/AdvancedTests.cpp.
//
// Behind the box (the UI side is in Ui.cpp):
// - link files: a linked macro can't be sent while it's off (Blocks, Blocked);
// - a macro's hotkey cooldown: ignored while it's off (CooldownSec);
// - the Raw text tab, importing a whole library, Keep hotkeys on import, the Refresh map list
//   button: hidden while it's off;
// - "Clear a picture or file from my clipboard...": hidden and not used while it's off, its value
//   kept (ClearClipboard);
// - the frame recorder (only in builds made on the owner's PC, src/PerfRecorder.h): hidden, and
//   a recording stops, while it's off.
// Your own language files have their own opt-in instead (Localization::kOwnFilesSetting).

#include <cstddef>
#include <cstdint>
#include <vector>

#include <nlohmann/json_fwd.hpp>

#include "MacroTree.h"
#include "PasteRules.h"

namespace Advanced
{
    constexpr const char* kSetting = "advanced_options"; // settings.json: true or false

    // Whether the macro can only be sent with the box on (it's linked to a text file). Folders never.
    bool Blocks(const MacroTree::Node& aNode);
    // Whether the macro has a hotkey cooldown, which only applies with the box on.
    bool HasCooldown(const MacroTree::Node& aNode);
    // Whether the macro uses anything behind the box.
    bool Uses(const MacroTree::Node& aNode);

    // Whether the macro can't be sent now: Blocks, and the box is off.
    bool Blocked(const MacroTree::Node& aNode, bool aAdvancedOn);
    // The cooldown in effect: the macro's own with the box on, none with it off.
    int CooldownSec(const MacroTree::Node& aNode, bool aAdvancedOn);

    // What the library (not the trash bin) uses that's behind the box.
    struct InUse
    {
        size_t Linked    = 0; // macros linked to a text file
        size_t Cooldowns = 0; // macros with a cooldown
        bool Any() const { return Linked + Cooldowns > 0; }
    };
    InUse Count(const MacroTree::Tree& aTree);
    bool AnyUses(const MacroTree::Tree& aTree);

    // Where features behind the box show once it's on, besides the Advanced tab itself: a settings
    // tab's Advanced section, or a window. A new one gets a value here and its row in Places().
    enum class EPlace : uint8_t { GeneralTab, LibraryTab, MacroEditor, ImportWindow, Count };
    struct Place
    {
        EPlace      Where;
        const char* Text; // the place and what it shows, a TX text (look it up before drawing)
    };
    // The Advanced tab's note, in the order it lists them.
    const std::vector<Place>& Places();
    // Whether the note names this place. A tab's Advanced section only shows when it does
    // (Ui.cpp, AdvancedHeading), so the note can't miss one.
    bool Listed(EPlace aPlace);

    // The setting as saved: off unless it's saved as true (the default for everyone).
    bool FromSettings(const nlohmann::json& aSettings);

    // Clearing a clipboard the paste can't put back (docs/design.md, "Pasting characters the code
    // page lacks"): settings.json, off unless saved as true.
    constexpr const char* kClearSetting = "clear_clipboard";
    bool ClearFromSettings(const nlohmann::json& aSettings);
    // The box's label, a TX text: the settings draw it and the refusal names it.
    const char* ClearLabel();
    // The setting in effect for a send: nothing is ever cleared with Advanced options off.
    PasteRules::EClear ClearClipboard(bool aTicked, bool aAdvancedOn);
}
