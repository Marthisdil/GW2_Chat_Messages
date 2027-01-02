// SPDX-License-Identifier: LGPL-3.0-only
#pragma once

// The paste path's rules (docs/design.md, "Pasting characters the code page lacks"; docs/todo.md's section 7
// plan, step 4's B, decided 2026-12-12): a line with a character the PC's code page lacks
// (CodePage::Missing) is pasted into chat with a real Ctrl+V, but only when every such character
// is on the allow-list below; anything else is refused, as before.
//
// This part has no Nexus, ImGui or windows.h dependency, so every rule is unit-tested
// (tests/PasteRulesTests.cpp): the allow-list, which clipboard contents can be put back, the
// Ctrl+V events and their key-up rule, and how long Ctrl is held. The clipboard itself:
// Clipboard.*; the Ctrl+V press: Sender.cpp.

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

#include "MacroTree.h"

namespace PasteRules
{
    // --- The allow-list ---------------------------------------------------------------------------

    // Whether the game's chat draws aCp at every chat font size when it's pasted: the characters
    // in docs/reference/gw2-chat-characters.md, "Pasted, every character" (in-game sessions AG and
    // AG2, 2026-12-12: shown at the largest size, and none blank at the smallest). Only characters
    // tested one by one are on it: the game's font is patchy inside a block (☠ shows, ☀ doesn't).
    bool Allowed(uint32_t aCp);
    size_t AllowedCount(); // how many characters the list has (for the tests and the docs)

    // CodePage::Missing's characters, sorted: those that can be pasted, and those that can't be
    // sent at all (not on the list). Each keeps its order.
    struct Sorted
    {
        std::vector<uint32_t> Pasted;
        std::vector<uint32_t> Refused;
    };
    Sorted Sort(const std::vector<uint32_t>& aMissing);

    // The editor's "Replace characters that can't be sent with a space?" (owner, 2026-12-13): aUtf8
    // with every character that can't be sent by any method (not typable in code page aCodePage and
    // not on the allow-list: Sort's Refused, broken UTF-8 included) turned into one space, then the
    // spaces at the start and end trimmed (only when something was replaced). Other characters, and
    // spaces inside, are kept as they are.
    // aChanged (optional): how many characters were replaced.
    // SEC-046: a replacement may never bring a "/" to the start (after space-like characters) of a
    // message that didn't start with one ("▀/w Name hi" would start a whisper, the "/" only text
    // before): then aUtf8 comes back unchanged, aChanged is 0 and aCommand (optional) is true.
    std::string SpacesForRefused(const std::string& aUtf8, unsigned aCodePage, size_t* aChanged = nullptr,
                                 bool* aCommand = nullptr);
    // The same for a line's message. A broadcast's subgroup (ChatLine::BroadcastTarget) is kept, and what
    // follows it is checked as the message's start. A replacement never changes who gets the broadcast: a
    // space that would turn "/3" and a refused character into "/3 " comes back as aCommand too.
    std::string SpacesForRefused(const MacroTree::Line& aLine, unsigned aCodePage, size_t* aChanged = nullptr,
                                 bool* aCommand = nullptr);

    // Whether a pasted message starts with "/" (after any space-like characters): the game reads a
    // pasted chat command too (session AG), so pasted text may never start one (SEC-013's rule;
    // the channel command is always typed by us).
    bool StartsCommand(const std::string& aUtf8);

    // --- The clipboard ------------------------------------------------------------------------

    struct Format
    {
        unsigned    Id = 0;  // the clipboard format id
        std::string Name;    // a registered format's name ("" for the standard ones)
    };

    enum class EClip
    {
        Empty, // nothing on it: emptied again afterwards
        Text,  // text, maybe with formats that only describe it: its text is put back afterwards
        Other, // a picture, a file, rich text...: refused, so it's never lost (but see Decide)
    };
    // What the clipboard holds, by its formats. Text: CF_TEXT, CF_OEMTEXT, CF_UNICODETEXT,
    // CF_LOCALE (Windows makes the others from one of them), the marks for clipboard history and
    // the cloud clipboard, and what Windows 11 Notepad and Chromium browsers add to copied text
    // ("DataObject", "Ole Private Data", "EnterpriseDataProtectionId", "HTML Format": only the
    // plain text is put back, so a browser copy's formatting is lost, never its text). Text needs
    // one of the three text formats; "HTML Format" without one is Other, the rest of those alone are
    // Empty. aOthers lists what isn't text ("CF 2", "PNG"), for the log.
    EClip Check(const std::vector<Format>& aFormats, std::string& aOthers);

    // What a clipboard Check calls Other holds, when there's no text on it at all: the only kind
    // the player's setting below may clear. None: there's text (plain, rich, CSV, or HTML without
    // a picture or a file), a registered format whose name couldn't be read, or nothing that
    // Check calls Other; never cleared.
    enum class ELost { None, Picture, File, Else };
    ELost Clearable(const std::vector<Format>& aFormats);

    // The player's setting "clear_clipboard" (Advanced.h; docs/todo.md 1g, owner 2026-12-20), as
    // it stands when a send starts: AdvancedOff (not offered, does nothing), Off or On.
    enum class EClear { AdvancedOff, Off, On };
    // What a paste does with a clipboard before it uses it: Use (it's put back whole), Clear (its
    // contents are lost, as the player chose), Refuse.
    enum class EUse { Use, Clear, Refuse };
    EUse Decide(EClip aHeld, ELost aLost, EClear aSetting);

    // The registered formats that keep our text out of Windows' clipboard history and the cloud
    // clipboard, and out of clipboard managers that honour the first one.
    constexpr const char* kExcludeFromMonitors = "ExcludeClipboardContentFromMonitorProcessing";
    constexpr const char* kNoHistory           = "CanIncludeInClipboardHistory";
    constexpr const char* kNoCloud             = "CanUploadToCloudClipboard";

    // The longest player's text kept to be put back (UTF-16 units): a bigger one is refused.
    constexpr size_t kMaxSavedUnits = 4 * 1024 * 1024;

    // --- Ctrl+V -------------------------------------------------------------------------------

    // dwExtraInfo of every event the paste sends ("CHMG"), so our hotkey hook can tell them apart.
    // The character lab uses the same tag.
    constexpr uintptr_t kInputTag = 0x43484D47u;

    struct KeyEvent
    {
        uint16_t Vk = 0;
        bool     Up = false;
    };
    // The first SendInput call: left Ctrl down, V down, V up. Ctrl goes up in a second call once
    // the hold is over (in-game session AH: Ctrl let go in the same call pasted nothing, because
    // the game reads the keys once a frame).
    std::vector<KeyEvent> PressEvents();
    std::vector<KeyEvent> ReleaseEvents(); // left Ctrl up
    // The keys still down after SendInput inserted only aInserted of aSent (it inserts from the
    // front). aDown carries the keys still down from an earlier call and is updated; returned: the
    // key-ups owed, the last pressed first.
    std::vector<uint16_t> StillDown(const std::vector<KeyEvent>& aSent, size_t aInserted, std::vector<uint16_t>& aDown);

    // How long Ctrl stays down: until the game has drawn kHoldFrames frames AND kHoldMinMs have
    // passed (AH: 2 frames, 33 ms, pasted; 1-2 ms didn't; a fixed 50 ms would fail below about
    // 40 fps). Never longer than kHoldMaxMs: while Ctrl is down, a key the player presses reaches
    // the chat box as Ctrl+key.
    constexpr int kHoldFrames = 2;
    constexpr int kHoldMinMs  = 30;
    constexpr int kHoldMaxMs  = 500;
    enum class EHold { Holding, Done, TooLong };
    EHold Hold(long long aElapsedMs, uint64_t aFramesDrawn);

    // How long the paste waits for the player to let go of every key and mouse button before it
    // gives up (a hotkey's own keys are usually still down).
    constexpr int kKeysUpWaitMs = 2000;
}
