// SPDX-License-Identifier: LGPL-3.0-only
#pragma once

// The character lab's rules (docs/todo.md, "Special characters the code page lacks", step 2;
// docs/in-game-tests.md, session AF): experiments E1 to E5 that find whether the game takes a
// character its code page lacks by some message, or by a paste that needs no SendInput.
//
// Only in builds made on the owner's PC, like the frame recorder: the .vcxproj defines
// CHATMSG_CHAR_LAB only where it defines CHATMSG_PERF_RECORDER (never on GitHub Actions), and CI
// checks every DLL for kMarker (tools\check_no_recorder.ps1). The unit tests compile it with
// CHATMSG_UNIT_TESTS. English only: it's a test tool.
//
// This part: the tries' names, the texts the lab pastes, the clipboard check (text only) and
// the log's wording, which never holds the clipboard's own text. No Nexus, ImGui or windows.h
// dependency. Tested by tests/CharLabTests.cpp. The tries themselves: CharLabRun.*; the window:
// CharLabUi.*.

#if defined(CHATMSG_CHAR_LAB) || defined(CHATMSG_UNIT_TESTS)

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace CharLab
{
    // In the DLL's text, so tools\check_no_recorder.ps1 can tell a build has the lab. Keep it the
    // same as in that script.
    extern const char kMarker[];

    // Every try. E2's four ways are also how E3 to E5 paste.
    enum class ETry : uint8_t
    {
        UniChar,      // E1a: WM_UNICHAR U+2605
        ImeChar,      // E1b: WM_IME_CHAR U+2605
        PostCharW,    // E1c: PostMessageW WM_CHAR U+2605 through the window's queue
        PasteMsg,     // E2a: WM_PASTE
        PasteCtrlV,   // E2b: WM_CHAR 0x16 (the character Ctrl+V types)
        PasteState,   // E2c: Ctrl down in the window thread's own key state, V down and up
        PasteKeys,    // E2d: Ctrl down, V down and up, Ctrl up, as messages
        PasteChange,  // E3: paste, then change the clipboard at once
        PasteText,    // E4, E5: paste one of Texts() (the owner copies it first)
    };

    // E2's ways to paste, in the order of the window's rows.
    constexpr ETry kWays[] = {ETry::PasteMsg, ETry::PasteCtrlV, ETry::PasteState, ETry::PasteKeys};
    bool IsWay(ETry aTry);

    const char* Code(ETry aTry);  // "E1a", "E2c", "E3"; "E4/E5" for PasteText
    const char* Title(ETry aTry); // what the button does, in a few words

    // The character E1 sends: ★ U+2605 (not in any Western code page).
    constexpr uint32_t kStar = 0x2605;

    // E2: what the owner copies from Notepad first (docs/in-game-tests.md, AF2).
    extern const char kE2Text[];   // "★♥č test", UTF-8
    // E3: what the lab puts on the clipboard straight after pasting. Plain ASCII, so it's told
    // apart from kE2Text at a glance.
    extern const char kE3After[];

    struct Text
    {
        std::string Code;  // "E4a", "E5-arrows"
        std::string Title; // "Arrows"
        std::string Utf8;  // what's pasted
        std::string Note;  // what to look for ("" if nothing special)
    };
    // E4's two texts (a line break, 250 characters), then E5's character groups
    // (docs/reference/gw2-chat-characters.md). None starts with "/" except E4a, which is meant to
    // (see its note); none has a control character except E4a's line break.
    const std::vector<Text>& Texts();

    // E4b: 250 characters as a ruler, so the chat box shows where it was cut: "....:....1" for
    // 1 to 10, then "....:....2" and so on (every tenth is the tens digit, 100 and 200 show "0").
    std::string Ruler(size_t aLength);

    // UTF-8 to UTF-16 (the clipboard's CF_UNICODETEXT). A broken sequence becomes U+FFFD.
    std::u16string ToUtf16(const std::string& aUtf8);

    // --- The clipboard -------------------------------------------------------------------------

    struct Format
    {
        unsigned    Id = 0;  // the clipboard format id
        std::string Name;    // a registered format's name ("" for the standard ones)
    };

    // Whether the clipboard holds only text, so E3 can put the player's text back as it was. Text:
    // CF_TEXT, CF_OEMTEXT, CF_UNICODETEXT, CF_LOCALE (Windows makes the others from one of them),
    // and the registered formats that only mark text for clipboard history and the cloud
    // clipboard. Anything else (a picture, a file, HTML, rich text...) isn't. aOthers lists what
    // isn't text ("CF 2", "HTML Format"), for the refusal.
    bool OnlyText(const std::vector<Format>& aFormats, std::string& aOthers);

    // What the clipboard holds, for the log, without its text: "the E2 text", "the E4a text
    // (line break)", "other text (12 UTF-16 units)", "no text".
    std::string Describe(const std::u16string& aClip, bool aHasText);
    // Whether the clipboard holds exactly aText (UTF-8), to check before a paste.
    bool Holds(const std::u16string& aClip, const std::string& aUtf8);

    // "U+2605" for the log.
    std::string CodePoint(uint32_t aCp);

    // One log line per try: "Char lab E1a (WM_UNICHAR U+2605): <what>. <result>".
    std::string LogLine(ETry aTry, const std::string& aWhat, const std::string& aResult);
}

#endif
