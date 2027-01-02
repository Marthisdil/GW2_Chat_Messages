// SPDX-License-Identifier: LGPL-3.0-only
// Standalone tests for src/PasteRules.cpp (the paste path: docs/design.md, "Pasting characters the
// code page lacks") and the paste steps SendPlan builds with it. Code pages are given explicitly.

#include <cstdint>
#include <string>
#include <vector>

#include "ChatLine.h"
#include "CodePage.h"
#include "PasteRules.h"
#include "SendPlan.h"
#include "TestCheck.h"

using MacroTree::EChannel;
using MacroTree::Line;
using PasteRules::EClip;
using PasteRules::Format;
using SendPlan::EStep;

namespace
{
    Line MakeLine(EChannel aChannel, const std::string& aMessage, const std::string& aTo = {})
    {
        Line l;
        l.Channel   = aChannel;
        l.Message   = aMessage;
        l.WhisperTo = aTo;
        return l;
    }

    // The steps of a plan, without the leftover-clearing ones, as short text: "T:/s |P1|V:★ hi|E|W".
    std::string Shape(const SendPlan::Plan& aPlan)
    {
        std::string s;
        for (const SendPlan::Step& st : aPlan.Steps)
        {
            std::string one;
            switch (st.Type)
            {
            case EStep::OpenChat:           one = "O"; break;
            case EStep::OpenSquadBroadcast: one = "B"; break;
            case EStep::WaitChatOpen:
            case EStep::KeyEnd:
            case EStep::ClearBox:           continue; // the waits and the leftover clearing
            case EStep::Type:               one = "T:" + st.Text; break;
            case EStep::Paste:              one = "V:" + st.Text; break;
            case EStep::KeyTab:             one = "Tab"; break;
            case EStep::KeyEnter:           one = "E"; break;
            case EStep::WaitChatClosed:     one = "W"; break;
            case EStep::Pause:              one = "P" + std::to_string(st.Frames); break;
            }
            if (!s.empty()) s += "|";
            s += one;
        }
        return s;
    }
}

static void TestAllowList()
{
    // What sessions AG and AG2 found showing at every chat font size.
    CHECK(PasteRules::Allowed(0x2605)); // ★
    CHECK(PasteRules::Allowed(0x2665)); // ♥
    CHECK(PasteRules::Allowed(0x2620)); // ☠
    CHECK(PasteRules::Allowed(0x2190)); // ←
    CHECK(PasteRules::Allowed(0x2460)); // ①
    CHECK(PasteRules::Allowed(0x0141)); // Ł
    CHECK(PasteRules::Allowed(0x2126)); // Ω (the ohm sign)
    CHECK(PasteRules::Allowed(0x4E2D)); // 中
    CHECK(PasteRules::Allowed(0x2581) && PasteRules::Allowed(0x2587)); // ▁ to ▇
    // Blank at the largest size, or never tested: refused.
    CHECK(!PasteRules::Allowed(0x2600)); // ☀
    CHECK(!PasteRules::Allowed(0x263A)); // ☺
    CHECK(!PasteRules::Allowed(0x21A8)); // ↨
    CHECK(!PasteRules::Allowed(0x24F5)); // ⓵
    CHECK(!PasteRules::Allowed(0x266B)); // ♫
    CHECK(!PasteRules::Allowed(0x03A9)); // Greek Ω
    CHECK(!PasteRules::Allowed(0x010D)); // č
    CHECK(!PasteRules::Allowed(0x2502)); // │ (tall)
    CHECK(!PasteRules::Allowed(0x2588)); // █ (tall)
    CHECK(!PasteRules::Allowed(0x1F600)); // an emoji
    CHECK(!PasteRules::Allowed(0x4E00)); // 一: only the 16 ideographs tried
    CHECK(!PasteRules::Allowed(0) && !PasteRules::Allowed('a') && !PasteRules::Allowed(0x10FFFF));
    // The reference doc's count ("about 1,130").
    CHECK(PasteRules::AllowedCount() == 1132);
    // Nothing on it is a control character, a space-like character (SEC-013) or a line break.
    for (uint32_t cp = 0; cp < 0x10000; cp++)
    {
        if (!PasteRules::Allowed(cp)) continue;
        CHECK(cp >= 0x100);
        CHECK(!ChatLine::IsSpaceLike(cp));
        CHECK(cp != 0x2028 && cp != 0x2029 && cp != 0xFFFD);
    }

    const PasteRules::Sorted s = PasteRules::Sort({0x2605, 0x2600, 0x2665, 0x010D});
    CHECK(s.Pasted == std::vector<uint32_t>({0x2605, 0x2665}));
    CHECK(s.Refused == std::vector<uint32_t>({0x2600, 0x010D}));
    CHECK(PasteRules::Sort({}).Pasted.empty() && PasteRules::Sort({}).Refused.empty());
}

static void TestStartsCommand()
{
    CHECK(PasteRules::StartsCommand("/s hi"));
    CHECK(PasteRules::StartsCommand("  /s hi"));
    CHECK(PasteRules::StartsCommand(u8"\u3000/w x")); // an ideographic space is skipped too
    CHECK(PasteRules::StartsCommand(u8"\u200B/g")); // and a zero-width space
    CHECK(!PasteRules::StartsCommand(u8"★ /s"));
    CHECK(!PasteRules::StartsCommand("a/b"));
    CHECK(!PasteRules::StartsCommand(u8"\u2044 fraction slash"));
    CHECK(!PasteRules::StartsCommand(""));
}

static void TestClipboardCheck()
{
    std::string others;
    // Nothing on it: emptied again afterwards.
    CHECK(PasteRules::Check({}, others) == EClip::Empty && others.empty());
    // Text from a classic program: Windows adds the other text formats and the locale.
    CHECK(PasteRules::Check({{13, ""}, {16, ""}, {1, ""}, {7, ""}}, others) == EClip::Text);
    // Windows 11 Notepad and Chromium browsers (in-game session AH: refused by the lab's check).
    CHECK(PasteRules::Check({{13, ""}, {0xC001, "DataObject"}, {0xC002, "Ole Private Data"}, {16, ""}, {1, ""}, {7, ""}}, others) == EClip::Text);
    CHECK(PasteRules::Check({{0xC010, "HTML Format"}, {13, ""}, {0xC011, "EnterpriseDataProtectionId"}}, others) == EClip::Text);
    // Our own marks with the text.
    CHECK(PasteRules::Check({{13, ""}, {0xC020, PasteRules::kExcludeFromMonitors}, {0xC021, PasteRules::kNoHistory},
                             {0xC022, PasteRules::kNoCloud}}, others) == EClip::Text);
    // Marks only, no text: nothing to lose.
    CHECK(PasteRules::Check({{0xC021, PasteRules::kNoHistory}}, others) == EClip::Empty);
    CHECK(PasteRules::Check({{0xC001, "DataObject"}, {0xC002, "Ole Private Data"}}, others) == EClip::Empty);
    // SEC-081: HTML with no plain text beside it is text that can't be put back. Refused, and the
    // "clear it for me" setting never clears it.
    CHECK(PasteRules::Check({{0xC010, "HTML Format"}}, others) == EClip::Other && others == "HTML Format");
    CHECK(PasteRules::Check({{0xC001, "DataObject"}, {0xC010, "HTML Format"}, {0xC021, PasteRules::kNoHistory}}, others) == EClip::Other);
    CHECK(PasteRules::Clearable({{0xC010, "HTML Format"}}) == PasteRules::ELost::None);
    CHECK(PasteRules::Clearable({{0xC001, "DataObject"}, {0xC010, "HTML Format"}}) == PasteRules::ELost::None);
    // A picture, a file or rich text would be lost: refused, and named.
    CHECK(PasteRules::Check({{2, ""}}, others) == EClip::Other && others == "CF 2");         // CF_BITMAP
    CHECK(PasteRules::Check({{15, ""}, {13, ""}}, others) == EClip::Other && others == "CF 15"); // CF_HDROP
    CHECK(PasteRules::Check({{13, ""}, {0xC030, "Rich Text Format"}, {0xC031, "PNG"}}, others) == EClip::Other &&
          others == "Rich Text Format, PNG");
    // A registered format with no name isn't trusted as text.
    CHECK(PasteRules::Check({{13, ""}, {0xC040, ""}}, others) == EClip::Other);
}

static void TestClearing()
{
    using PasteRules::Clearable;
    using PasteRules::Decide;
    using PasteRules::EClear;
    using PasteRules::ELost;
    using PasteRules::EUse;
    // Without any text: a picture, files, or something else.
    CHECK(Clearable({{2, ""}, {8, ""}, {17, ""}}) == ELost::Picture);
    CHECK(Clearable({{0xC031, "PNG"}}) == ELost::Picture);
    CHECK(Clearable({{0xC010, "HTML Format"}, {8, ""}}) == ELost::Picture); // a browser's Copy image
    CHECK(Clearable({{0xC050, "Shell IDList Array"}, {15, ""}, {0xC051, "FileNameW"}}) == ELost::File);
    CHECK(Clearable({{8, ""}, {15, ""}}) == ELost::File);
    CHECK(Clearable({{12, ""}}) == ELost::Else); // CF_WAVE
    CHECK(Clearable({{0xC050, "Some Program's Shapes"}}) == ELost::Else);
    // A registered format whose name couldn't be read may be text.
    CHECK(Clearable({{0xC040, ""}}) == ELost::None);
    CHECK(Clearable({{0xC040, ""}, {8, ""}}) == ELost::None);
    // Any text format, in any place: never clearable (Excel cells, Word text).
    for (unsigned text : {1u, 7u, 13u})
    {
        CHECK(Clearable({{text, ""}, {2, ""}}) == ELost::None);
        CHECK(Clearable({{2, ""}, {15, ""}, {text, ""}}) == ELost::None);
    }
    CHECK(Clearable({{13, ""}, {0xC030, "Rich Text Format"}}) == ELost::None);
    // Rich text alone is text as well.
    CHECK(Clearable({{0xC030, "Rich Text Format"}}) == ELost::None);
    CHECK(Clearable({{2, ""}, {0xC032, "Rich Text Format Without Objects"}}) == ELost::None);
    // So is HTML with no picture or file beside it (a web page's own Copy button), and CSV.
    CHECK(Clearable({{0xC010, "HTML Format"}, {0xC060, "Chromium internal source URL"}}) == ELost::None);
    CHECK(Clearable({{0xC061, "text/html"}}) == ELost::None);
    CHECK(Clearable({{0xC010, "HTML Format"}, {15, ""}}) == ELost::File);
    CHECK(Clearable({{0xC062, "text/_moz_htmlcontext"}, {0xC010, "HTML Format"}, {8, ""}}) == ELost::Picture);
    CHECK(Clearable({{8, ""}, {0xC063, "text/plain"}}) == ELost::None);
    CHECK(Clearable({{0xC064, "Csv"}}) == ELost::None);
    for (unsigned text : {4u, 5u, 0x81u}) CHECK(Clearable({{text, ""}}) == ELost::None); // CF_SYLK, CF_DIF, CF_DSPTEXT
    // Format names ignore case.
    CHECK(Clearable({{0xC030, "rich text format"}}) == ELost::None);
    CHECK(Clearable({{0xC010, "Html format"}, {0xC060, "x"}}) == ELost::None);
    CHECK(Clearable({{0xC031, "png"}}) == ELost::Picture);
    // Nothing on it, only marks, or plain text: nothing to clear.
    CHECK(Clearable({}) == ELost::None);
    CHECK(Clearable({{0xC021, PasteRules::kNoHistory}}) == ELost::None);
    CHECK(Clearable({{13, ""}, {16, ""}}) == ELost::None);

    // Cleared only with the setting on, and only what holds no text.
    for (EClear s : {EClear::AdvancedOff, EClear::Off, EClear::On})
    {
        CHECK(Decide(EClip::Empty, ELost::None, s) == EUse::Use);
        CHECK(Decide(EClip::Text, ELost::None, s) == EUse::Use);
        CHECK(Decide(EClip::Other, ELost::None, s) == EUse::Refuse);
        for (ELost lost : {ELost::Picture, ELost::File, ELost::Else})
            CHECK(Decide(EClip::Other, lost, s) == (s == EClear::On ? EUse::Clear : EUse::Refuse));
    }
}

static void TestKeys()
{
    using PasteRules::KeyEvent;
    const std::vector<KeyEvent> press = PasteRules::PressEvents();
    CHECK(press.size() == 3);
    CHECK(press[0].Vk == 0xA2 && !press[0].Up); // left Ctrl down
    CHECK(press[1].Vk == 'V' && !press[1].Up && press[2].Vk == 'V' && press[2].Up);
    const std::vector<KeyEvent> release = PasteRules::ReleaseEvents();
    CHECK(release.size() == 1 && release[0].Vk == 0xA2 && release[0].Up);
    // Ctrl is never pressed again by the release, and V never stays down after the press.

    std::vector<uint16_t> down;
    CHECK(PasteRules::StillDown(press, 0, down).empty() && down.empty());
    down.clear();
    CHECK(PasteRules::StillDown(press, 1, down) == std::vector<uint16_t>({0xA2}));
    down.clear();
    CHECK(PasteRules::StillDown(press, 2, down) == std::vector<uint16_t>({'V', 0xA2})); // the last pressed first
    down.clear();
    CHECK(PasteRules::StillDown(press, 3, down) == std::vector<uint16_t>({0xA2}));
    // The release: taken, nothing owed; not taken, Ctrl still owed.
    std::vector<uint16_t> held = down;
    CHECK(PasteRules::StillDown(release, 1, held).empty() && held.empty());
    held = down;
    CHECK(PasteRules::StillDown(release, 0, held) == std::vector<uint16_t>({0xA2}));
    // More inserted than asked can't count twice.
    held = down;
    CHECK(PasteRules::StillDown(release, 5, held).empty());
}

static void TestHold()
{
    using PasteRules::EHold;
    CHECK(PasteRules::Hold(0, 0) == EHold::Holding);
    CHECK(PasteRules::Hold(2, 0) == EHold::Holding);      // session AH's E6a: 1-2 ms didn't paste
    CHECK(PasteRules::Hold(30, 1) == EHold::Holding);     // one frame isn't enough
    CHECK(PasteRules::Hold(29, 2) == EHold::Holding);     // two frames, but too soon
    CHECK(PasteRules::Hold(30, 2) == EHold::Done);
    CHECK(PasteRules::Hold(33, 2) == EHold::Done);        // AH's E6b
    CHECK(PasteRules::Hold(120, 5) == EHold::Done);       // a slow frame rate: done at its frames
    CHECK(PasteRules::Hold(499, 1) == EHold::Holding);
    CHECK(PasteRules::Hold(500, 1) == EHold::TooLong);    // the game stopped drawing
    CHECK(PasteRules::Hold(500, 2) == EHold::Done);
}

static void TestSendPlanPastes()
{
    // A Say line: the command typed, a drawn frame, then the message pasted.
    SendPlan::Plan p = SendPlan::Build({MakeLine(EChannel::Say, u8"★ hi")}, false, {}, 1252);
    CHECK(p.Error.empty() && p.LinesToSend == 1 && p.LinesPasted == 1);
    CHECK(Shape(p) == u8"O|T:/s |P1|V:★ hi|E|W");
    std::vector<SendPlan::Typed> typed = SendPlan::Describe(p, {MakeLine(EChannel::Say, u8"★ hi")});
    CHECK(typed.size() == 1 && typed[0].Pasted && typed[0].Text == u8"/s ★ hi");

    // The current channel: no command, only the paste.
    p = SendPlan::Build({MakeLine(EChannel::Current, u8"go ★")}, false, {}, 1252);
    CHECK(p.Error.empty() && Shape(p) == u8"O|V:go ★|E|W");

    // A whisper: the recipient typed, the message pasted after Tab.
    p = SendPlan::Build({MakeLine(EChannel::Whisper, u8"♥ thanks", "Some Name")}, false, {}, 1252);
    CHECK(p.Error.empty() && p.LinesPasted == 1);
    CHECK(Shape(p) == u8"O|T:/w |P2|T:Some Name|Tab|P3|V:♥ thanks|E|W");
    typed = SendPlan::Describe(p, {MakeLine(EChannel::Whisper, u8"♥ thanks", "Some Name")});
    CHECK(typed.size() == 1 && typed[0].Pasted && typed[0].Text == "/w Some Name" && typed[0].AfterTab == u8"♥ thanks");

    // Squad broadcast (as commander): the message pasted into the broadcast box.
    Line b = MakeLine(EChannel::Squad, u8"★ stack ★");
    b.SquadBroadcast = true;
    p = SendPlan::Build({b}, true, {}, 1252);
    CHECK(p.Error.empty() && Shape(p) == u8"B|V:★ stack ★|E|W");

    // To a subgroup: the target is typed, then the rest pasted after a drawn frame.
    b.Message = u8"/3 ★ stack";
    p = SendPlan::Build({b}, true, {}, 1252);
    CHECK(p.Error.empty() && Shape(p) == u8"B|T:/3 |P1|V:★ stack|E|W" && p.LinesPasted == 1);
    typed = SendPlan::Describe(p, {b});
    CHECK(typed.size() == 1 && typed[0].Broadcast && typed[0].Pasted && typed[0].Text == u8"/3 ★ stack");
    p = SendPlan::Build({b}, false, {}, 1252); // can't broadcast: an ordinary squad message
    CHECK(p.Error.empty() && Shape(p) == u8"O|T:/d |P1|V:★ stack|E|W");
    for (const char* text : {u8"/3 /s ★", u8"/3  /s ★", u8"/16 ★", u8"/s ★"}) // the rest can't start a command
    {
        b.Message = text;
        CHECK(!SendPlan::Build({b}, true, {}, 1252).Error.empty() && !SendPlan::Build({b}, false, {}, 1252).Error.empty());
    }

    // Only the lines that need it: the others are typed as before.
    p = SendPlan::Build({MakeLine(EChannel::Say, "plain"), MakeLine(EChannel::Party, u8"→ here")}, false, {}, 1252);
    CHECK(p.Error.empty() && p.LinesToSend == 2 && p.LinesPasted == 1);
    CHECK(Shape(p) == u8"O|T:/s plain|E|W|P0|O|T:/p |P1|V:→ here|E|W");

    // Ł is typed on a Central European PC (its code page has it), pasted on a Western one.
    p = SendPlan::Build({MakeLine(EChannel::Say, u8"Łódź")}, false, {}, 1250);
    CHECK(p.Error.empty() && p.LinesPasted == 0);
    p = SendPlan::Build({MakeLine(EChannel::Say, u8"Łx")}, false, {}, 1252);
    CHECK(p.Error.empty() && p.LinesPasted == 1);

    // One character off the list refuses the whole macro, and the error names only it.
    p = SendPlan::Build({MakeLine(EChannel::Say, "fine"), MakeLine(EChannel::Say, u8"★☀♥")}, false, {}, 1252);
    CHECK(!p.Error.empty() && p.Steps.empty());
    CHECK(p.Error.find("Line 2") != std::string::npos && p.Error.find("U+2600") != std::string::npos &&
          p.Error.find("U+2605") == std::string::npos);
    // Every character is checked, not only the first few listed.
    p = SendPlan::Build({MakeLine(EChannel::Say, u8"★★★★★★★★★★★★☀")}, false, {}, 1252);
    CHECK(!p.Error.empty() && p.Error.find("U+2600") != std::string::npos);

    // Pasted text never starts a chat command.
    p = SendPlan::Build({MakeLine(EChannel::Current, u8"/s ★")}, false, {}, 1252);
    CHECK(!p.Error.empty() && p.Steps.empty());
    p = SendPlan::Build({MakeLine(EChannel::Say, u8" /w x ★")}, false, {}, 1252);
    CHECK(!p.Error.empty());
    // A typed line may still (the user's own "/", as before).
    p = SendPlan::Build({MakeLine(EChannel::Current, "/s hi")}, false, {}, 1252);
    CHECK(p.Error.empty() && p.LinesPasted == 0);

    // The 199-character limit and control characters hold for pasted lines too.
    std::string star199;
    for (int i = 0; i < 197; i++) star199 += u8"★";
    p = SendPlan::Build({MakeLine(EChannel::Say, star199)}, false, {}, 1252); // "/s " + 197 = 200
    CHECK(!p.Error.empty());
    p = SendPlan::Build({MakeLine(EChannel::Say, star199.substr(0, 196 * 3))}, false, {}, 1252); // 199
    CHECK(p.Error.empty() && p.LinesPasted == 1);
    p = SendPlan::Build({MakeLine(EChannel::Say, u8"★\nx")}, false, {}, 1252);
    CHECK(!p.Error.empty());

    // A whisper recipient is always typed: ★ there is refused.
    p = SendPlan::Build({MakeLine(EChannel::Whisper, "hi", u8"Na★me")}, false, {}, 1252);
    CHECK(!p.Error.empty() && p.Error.find("U+2605") != std::string::npos);

    // A placeholder value can't start a command in a pasted message either (SEC-013 still runs).
    SendPlan::Origin o;
    o.Message = std::vector<bool>(5, true); // "/g ★" + ...: from a value
    p = SendPlan::Build({MakeLine(EChannel::Say, u8"/g ★")}, false, {o}, 1252);
    CHECK(!p.Error.empty());
}

static void TestSpacesForRefused()
{
    size_t n = 99;
    // The owner's guild message (2026-12-13): ▀ (U+2580) can't be sent; ★ and ☆ are pasted and stay,
    // and so does the double space typed inside.
    const std::string guild = u8"▀☆Calling all squirrels!★[ViP] Squirrel Nut Fever  is happening!☆Join!▀";
    CHECK(PasteRules::SpacesForRefused(guild, 1252, &n) ==
          u8"☆Calling all squirrels!★[ViP] Squirrel Nut Fever  is happening!☆Join!");
    CHECK(n == 2);
    // The result is sent: SendPlan pastes it.
    CHECK(PasteRules::Sort(CodePage::Missing(PasteRules::SpacesForRefused(guild, 1252), 1252)).Refused.empty());

    // Inside, each becomes one space; typable (é) and pasted (♥) characters are kept.
    CHECK(PasteRules::SpacesForRefused(u8"a☀b☀☀c é ♥", 1252, &n) == u8"a b  c é ♥");
    CHECK(n == 3);
    // Nothing to replace: unchanged, its own spaces too.
    CHECK(PasteRules::SpacesForRefused("  plain  ", 1252, &n) == "  plain  " && n == 0);
    // But once something is replaced, the ends are trimmed.
    CHECK(PasteRules::SpacesForRefused(u8" ☀ hi ", 1252) == "hi");
    // Only refused characters: empty.
    CHECK(PasteRules::SpacesForRefused(u8"☀☀", 1252, &n).empty() && n == 2);
    CHECK(PasteRules::SpacesForRefused("", 1252, &n).empty() && n == 0);
    // Broken UTF-8 can't be sent either.
    CHECK(PasteRules::SpacesForRefused(std::string("a\xFF") + "b", 1252) == "a b");
    // An emoji (4 bytes) becomes one space.
    CHECK(PasteRules::SpacesForRefused(u8"go\U0001F600go", 1252) == "go go");
    // On a code page that has č, it's typed and kept.
    CHECK(PasteRules::SpacesForRefused(u8"č☀", 1250) == u8"č");
    CHECK(PasteRules::SpacesForRefused(u8"č☀", 1252) == "");

    // SEC-046: never a "/" brought to the start: unchanged, and said so.
    bool command = false;
    CHECK(PasteRules::SpacesForRefused(u8"▀/w Name hi", 1252, &n, &command) == u8"▀/w Name hi");
    CHECK(n == 0 && command);
    CHECK(PasteRules::SpacesForRefused(u8"▀ /g hi", 1252, &n, &command) == u8"▀ /g hi" && n == 0 && command);
    CHECK(PasteRules::SpacesForRefused(u8"\u200B▀/g", 1252, &n, &command) == u8"\u200B▀/g" && command); // after a zero-width space
    // A "/" further in, or one the message already started with, is fine.
    CHECK(PasteRules::SpacesForRefused(u8"a▀/w x", 1252, &n, &command) == "a /w x" && n == 1 && !command);
    CHECK(PasteRules::SpacesForRefused(u8"/wave ▀", 1252, &n, &command) == "/wave" && n == 1 && !command);

    // A broadcast's subgroup stays, and what follows it counts as the start.
    Line cast = MakeLine(EChannel::Squad, u8"/3 ☀go☀");
    cast.SquadBroadcast = true;
    CHECK(PasteRules::SpacesForRefused(cast, 1252, &n, &command) == "/3 go" && n == 2 && !command);
    cast.Message = u8"/3 ▀/g hi";
    CHECK(PasteRules::SpacesForRefused(cast, 1252, &n, &command) == cast.Message && n == 0 && command);
    // It never makes one: "/3☀Move" goes to the whole squad, "/3 Move" wouldn't.
    for (const char* text : {u8"/3☀Move to B", u8"/12☀", u8"/3☀ hi ☀"})
    {
        cast.Message = text;
        CHECK(PasteRules::SpacesForRefused(cast, 1252, &n, &command) == text && n == 0 && command);
    }
    cast.Message = u8"/16☀hi"; // no subgroup either way
    CHECK(PasteRules::SpacesForRefused(cast, 1252, &n, &command) == "/16 hi" && n == 1 && !command);
    cast.Message        = u8"/3☀hi"; // an ordinary squad line has none
    cast.SquadBroadcast = false;
    CHECK(PasteRules::SpacesForRefused(cast, 1252, &n, &command) == "/3 hi" && n == 1 && !command);
}

void RunPasteRulesTests()
{
    TestSpacesForRefused();
    TestAllowList();
    TestStartsCommand();
    TestClipboardCheck();
    TestClearing();
    TestKeys();
    TestHold();
    TestSendPlanPastes();
}
