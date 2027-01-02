// SPDX-License-Identifier: LGPL-3.0-only
#include "Sender.h"

#include <windows.h>

#include <algorithm>
#include <atomic>
#include <chrono>
#include <condition_variable>
#include <functional>
#include <mutex>
#include <optional>
#include <utility>
#include <thread>

#include <random>

#include "Advanced.h"
#include "Clipboard.h"
#include "CodePage.h"
#include "GameBinds.h"
#include "Globals.h"
#include "KeyFiles.h"
#include "Localization.h"
#include "MapNames.h"
#include "Mumble.h"
#include "PasteRules.h"
#include "Placeholders.h"
#include "SendPlan.h"
#include "SetupCheck.h"

namespace
{
    using Clock = std::chrono::steady_clock;
    using SendPlan::EStep;

    constexpr int kChatOpenTimeoutMs   = 750;
    constexpr int kChatCloseTimeoutMs  = 750;
    constexpr int kModifierWaitMs      = 500;
    constexpr int kWindowCallTimeoutMs = 1000;
    constexpr int kBindHoldMs          = 30;
    constexpr int kPollMs              = 10;
    constexpr int kFrameWaitTimeoutMs  = 1500; // a pause's frames must be drawn within this
    constexpr int kKeyFilesWaitMs      = 2000; // a pasted line waits this long for the key files' read

    // --- Game state ----------------------------------------------------------------------------

    Mumble::Data*     s_Mumble   = nullptr;
    Mumble::Identity* s_Identity = nullptr;
    NexusLinkData_t*  s_Nexus    = nullptr;

    // Mumble is shared memory the game rewrites every frame: copy the bits we read.
    bool TextboxFocused() { return s_Mumble && s_Mumble->Context.IsTextboxFocused; }
    bool GameFocused()    { return s_Mumble && s_Mumble->Context.IsGameFocused; }
    bool InGameplay()     { return s_Nexus && s_Nexus->IsGameplay; }
    bool IsCommander()    { return s_Identity && s_Identity->IsCommander; }

    // MumbleLink only says who the commander is, so a lieutenant ticks a box (Sender::SetLieutenant).
    std::atomic<bool> s_Lieutenant{false};
    bool CanBroadcast() { return IsCommander() || s_Lieutenant.load(); }

    bool AnyModifierHeld()
    {
        const int keys[] = {VK_SHIFT, VK_CONTROL, VK_MENU, VK_LWIN, VK_RWIN};
        for (int k : keys)
            if (GetAsyncKeyState(k) & 0x8000) return true;
        return false;
    }

    template <class Pred>
    bool WaitUntil(Pred aPred, int aTimeoutMs, const std::atomic<bool>& aStop)
    {
        const auto until = Clock::now() + std::chrono::milliseconds(aTimeoutMs);
        while (!aPred())
        {
            if (aStop || Clock::now() >= until) return false;
            std::this_thread::sleep_for(std::chrono::milliseconds(kPollMs));
        }
        return true;
    }

    // --- Running code on the game's window thread ----------------------------------------------
    // The worker posts a private message to the game window; our WndProc hook (which runs on the
    // window thread) picks it up, runs the queued call, and consumes the message. Keys and text
    // then reach the game exactly as from its own message loop, with nothing touching the OS
    // input state.

    std::atomic<HWND> s_Hwnd{nullptr};
    UINT              s_CallMsg = 0;

    std::mutex              s_CallMutex;
    std::condition_variable s_CallCv;
    std::function<void()>   s_Call;
    uint64_t                s_CallSeq  = 0; // id of the call waiting in s_Call
    uint64_t                s_CallDone = 0; // id of the last finished call
    uint64_t                s_CallFail = 0; // id of the last call that threw (counts as failed)

    UINT OnWndProc(HWND hWnd, UINT uMsg, WPARAM wParam, LPARAM lParam)
    {
        (void)wParam;
        (void)lParam;
        if (!s_Hwnd.load()) s_Hwnd = hWnd;
        if (uMsg != s_CallMsg || s_CallMsg == 0) return uMsg; // everything else passes through untouched

        std::function<void()> call;
        uint64_t seq;
        {
            std::lock_guard<std::mutex> lock(s_CallMutex);
            call = std::move(s_Call);
            s_Call = nullptr;
            seq = s_CallSeq;
        }
        // We're inside the game's window procedure: an exception escaping here would end the game.
        // Catch everything; the worker sees the step as failed and aborts the macro safely.
        bool threw = false;
        try { if (call) call(); }
        catch (...) { threw = true; }
        {
            std::lock_guard<std::mutex> lock(s_CallMutex);
            s_CallDone = seq;
            if (threw) s_CallFail = seq;
        }
        s_CallCv.notify_all();
        return 0; // ours: don't pass it to the game
    }

    // Runs aCall on the window thread and waits for it. aCall must own its data (capture by value):
    // after a timeout the worker moves on while the call may still run later.
    bool OnWindowThread(std::function<void()> aCall)
    {
        const HWND hwnd = s_Hwnd.load();
        if (!hwnd || !s_CallMsg) return false;
        uint64_t seq;
        {
            std::lock_guard<std::mutex> lock(s_CallMutex);
            s_Call = std::move(aCall);
            seq = ++s_CallSeq;
        }
        if (!PostMessageW(hwnd, s_CallMsg, 0, 0))
        {
            std::lock_guard<std::mutex> lock(s_CallMutex);
            s_Call = nullptr;
            return false;
        }
        std::unique_lock<std::mutex> lock(s_CallMutex);
        const bool done = s_CallCv.wait_for(lock, std::chrono::milliseconds(kWindowCallTimeoutMs),
                                            [seq] { return s_CallDone >= seq; });
        if (!done && s_CallSeq == seq) s_Call = nullptr; // too late: don't run it
        return done && s_CallFail != seq;
    }

    // Window-thread helpers (only called inside OnWindowThread).
    void PostToGame(HWND h, UINT msg, WPARAM w, LPARAM l) { g_Api->WndProc_SendToGameOnly(h, msg, w, l); }

    // aBytes are already in the PC's code page (CodePage::ToBytes): GW2's window isn't a Unicode
    // window and reads WM_CHAR as one code page byte, as Windows hands it a keyboard's characters.
    // A whole UTF-16 unit lost its high byte there (SEC-045: č became Enter).
    void TypeBytes(HWND h, const std::string& aBytes)
    {
        for (char c : aBytes) PostToGame(h, WM_CHAR, static_cast<WPARAM>(static_cast<unsigned char>(c)), 1);
    }

    // A full key press as the game's message loop would see it: down, char, up.
    void PressKey(HWND h, UINT aVk, wchar_t aChar)
    {
        LPARAM scan = static_cast<LPARAM>(MapVirtualKeyW(aVk, MAPVK_VK_TO_VSC)) << 16;
        // End is an extended key: without the flag its scan code is the number pad's 1 key.
        if (aVk == VK_END) scan |= LPARAM(1) << 24;
        PostToGame(h, WM_KEYDOWN, aVk, 1 | scan);
        if (aChar) PostToGame(h, WM_CHAR, static_cast<WPARAM>(aChar), 1 | scan);
        PostToGame(h, WM_KEYUP, aVk, 1 | scan | (LPARAM(1) << 30) | (LPARAM(1) << 31));
    }

    // Converts on the worker, before anything is typed: a character the code page doesn't have is
    // never typed as something else. SendPlan already refused such a line; this is the backstop.
    enum class ETyped { Done, NoWindow, Untypeable };
    ETyped Type(const std::string& aText)
    {
        std::string bytes;
        if (!CodePage::ToBytes(aText, CodePage::kThisPc, bytes)) return ETyped::Untypeable;
        const HWND h = s_Hwnd.load();
        // Copying the bytes may throw (out of memory) here on the worker, where WorkerMain catches
        // it; the call itself runs inside OnWndProc's catch.
        return OnWindowThread([h, bytes] { TypeBytes(h, bytes); }) ? ETyped::Done : ETyped::NoWindow; // NOLINT(bugprone-exception-escape): see above
    }

    bool Key(UINT aVk, wchar_t aChar)
    {
        const HWND h = s_Hwnd.load();
        return OnWindowThread([h, aVk, aChar] { PressKey(h, aVk, aChar); });
    }

    // Backspace aCount times in one window-thread call (a chunk of SendPlan's ClearBox), as real
    // presses: down, the '\b' character, up.
    bool Backspaces(int aCount)
    {
        const HWND h = s_Hwnd.load();
        return OnWindowThread([h, aCount] { for (int k = 0; k < aCount; k++) PressKey(h, VK_BACK, L'\b'); });
    }

    // --- The worker ----------------------------------------------------------------------------

    std::thread             s_Thread;
    std::atomic<bool>       s_Stop{false};
    std::atomic<uint64_t>   s_Frames{0}; // frames drawn so far (FrameRendered), for the whisper pauses
    std::atomic<bool>       s_Busy{false};
    std::mutex              s_JobMutex;
    std::condition_variable s_JobCv;
    std::optional<std::vector<MacroTree::Line>> s_Job; // the macro's lines, placeholders not filled in yet
    uint64_t                s_JobMacro = 0;
    PasteRules::EClear      s_JobClear = PasteRules::EClear::AdvancedOff; // Start's aClear (s_JobMutex)
#ifdef CHATMSG_CHAR_LAB
    std::function<void()>   s_LabJob; // a character lab try (Sender::StartLab), instead of a macro
    bool HasLabJob() { return static_cast<bool>(s_LabJob); }
#else
    constexpr bool HasLabJob() { return false; }
#endif

    // The running macro's: the setting it started with, and what it cleared. Used by the sender
    // thread only while s_Busy; Start resets s_Cleared after it took s_Busy, before the job is posted.
    PasteRules::EClear s_Clear   = PasteRules::EClear::AdvancedOff;
    PasteRules::ELost  s_Cleared = PasteRules::ELost::None;

    std::mutex      s_StatusMutex;
    Sender::Status  s_Status;
    std::atomic<uint64_t> s_StatusSeq{0}; // s_Status.Seq, readable without the lock

    void SetStatus(Sender::EState aState, size_t aLine, size_t aLines, const std::string& aMsg, uint64_t aMacro)
    {
        std::lock_guard<std::mutex> lock(s_StatusMutex);
        s_Status.State   = aState;
        s_Status.Line    = aLine;
        s_Status.Lines   = aLines;
        s_Status.Message = aMsg;
        s_Status.MacroId = aMacro;
        s_Status.Cleared = s_Cleared;
        if (aState == Sender::EState::Done || aState == Sender::EState::Failed) s_StatusSeq = ++s_Status.Seq;
    }

    // Why the game isn't ready for us to type, or empty if it is.
    std::string NotReadyReason()
    {
        if (!s_Mumble || !s_Nexus)   return TR("Game data isn't available yet.");
        if (!InGameplay())           return TR("Not in game (loading screen or character select).");
        if (!GameFocused())          return TR("The game window isn't focused.");
        if (TextboxFocused())        return TR("A text box is open in game. Close it (or finish typing) and try again.");
        if (!s_Hwnd.load())          return TR("The game window isn't known yet. Try again in a moment.");
        return {};
    }

    // Closes chat if *we* left it open, so the game is back to normal. Never touches a chat box
    // the user opened themselves (e.g. a send refused because they're typing). At most one Escape
    // per macro: Mumble lags a frame behind, and a second Escape on the open game opens its menu.
    bool s_EscapeSent    = false;
    bool s_WeOpenedChat  = false; // set when we press the chat key, cleared once chat has closed

    void CloseChatIfOpen()
    {
        if (!s_WeOpenedChat || s_EscapeSent || !TextboxFocused()) return;
        s_EscapeSent = true;
        Key(VK_ESCAPE, 0x1B);
    }

    // --- Pasting (docs/design.md, "Pasting characters the code page lacks") -------------------
    // Only for a message with characters the PC's code page lacks, all on PasteRules' allow-list
    // (SendPlan's Paste step). The one place the addon uses SendInput (CLAUDE.md, "Input safety"):
    // only Ctrl+V, tagged, with no key held, the game in front and our chat box focused right
    // before, Ctrl+V free in the key files, and every key it pressed let go by a scope guard.

    // Every key and mouse button physically down now (GetAsyncKeyState, read only).
    bool AnyKeyHeld()
    {
        for (int vk = 1; vk < 0xFF; vk++)
        {
            if (vk == VK_PACKET) continue;
            if (GetAsyncKeyState(vk) & 0x8000) return true;
        }
        return false;
    }

    // One SendInput call with our tag; how many events Windows inserted.
    size_t SendKeys(const std::vector<PasteRules::KeyEvent>& aEvents)
    {
        if (aEvents.empty()) return 0;
        std::vector<INPUT> in(aEvents.size());
        for (size_t i = 0; i < aEvents.size(); i++)
        {
            INPUT& x = in[i];
            x.type           = INPUT_KEYBOARD;
            x.ki.wVk         = aEvents[i].Vk;
            x.ki.wScan       = static_cast<WORD>(MapVirtualKeyW(aEvents[i].Vk, MAPVK_VK_TO_VSC));
            x.ki.dwFlags     = aEvents[i].Up ? KEYEVENTF_KEYUP : 0;
            x.ki.dwExtraInfo = PasteRules::kInputTag;
        }
        return SendInput(static_cast<UINT>(in.size()), in.data(), static_cast<int>(sizeof(INPUT)));
    }

    // Lets go of every key the paste pressed and hasn't let go yet, whatever happens.
    struct KeysUp
    {
        std::vector<uint16_t> Down; // pressed by us, still down (PasteRules::StillDown keeps it)
        KeysUp() { Down.reserve(4); } // so StillDown never allocates while a key is down
        KeysUp(const KeysUp&) = delete;
        KeysUp& operator=(const KeysUp&) = delete;
        ~KeysUp() { Release(); }
        static bool Up(uint16_t aVk) noexcept
        {
            INPUT x{};
            x.type           = INPUT_KEYBOARD;
            x.ki.wVk         = aVk;
            x.ki.wScan       = static_cast<WORD>(MapVirtualKeyW(aVk, MAPVK_VK_TO_VSC));
            x.ki.dwFlags     = KEYEVENTF_KEYUP;
            x.ki.dwExtraInfo = PasteRules::kInputTag;
            return SendInput(1, &x, static_cast<int>(sizeof(INPUT))) == 1 || SendInput(1, &x, static_cast<int>(sizeof(INPUT))) == 1;
        }
        // True when every owed key-up went in. Nothing allocated: it runs from the destructor.
        bool Release() noexcept
        {
            bool ok = true;
            for (size_t i = Down.size(); i > 0; i--) ok = Up(Down[i - 1]) && ok;
            if (!ok) LogF(LOGL_WARNING, "Paste: a key-up could not be sent to Windows.");
            Down.clear();
            return ok;
        }
    };

    bool GameInFront()
    {
        const HWND game = s_Hwnd.load();
        return game && GetForegroundWindow() == game;
    }

    // Waits up to aTimeoutMs for aPred, handling the clipboard owner's messages meanwhile.
    template <class Pred>
    bool WaitPumping(Clipboard::Owner& aOwner, Pred aPred, int aTimeoutMs)
    {
        const auto until = Clock::now() + std::chrono::milliseconds(aTimeoutMs);
        for (;;)
        {
            aOwner.Pump();
            if (aPred()) return true;
            if (s_Stop || Clock::now() >= until) return false;
            std::this_thread::sleep_for(std::chrono::milliseconds(5));
        }
    }

    // Why the player's clipboard can't be used for a paste, or "" when it can: it's put back whole,
    // or it's cleared right before the paste because the player's setting says so (PasteRules::Decide).
    std::string ClipboardRefusal(const Clipboard::Saved& aSaved)
    {
        if (!aSaved.Opened) return TR("it's pasted into chat, and the clipboard couldn't be opened (another program is using it). Try again in a moment.");
        const PasteRules::EUse use = PasteRules::Decide(aSaved.Kind, aSaved.Lost, s_Clear);
        if (use == PasteRules::EUse::Clear) return {};
        if (use == PasteRules::EUse::Refuse)
        {
            std::string why = TR("it's pasted into chat, and your clipboard holds something that isn't plain text (a picture or a file, for example), "
                                 "which the paste would lose. Copy some text instead, or clear the clipboard, then send it again.");
            const char* label = Localization::Translate(Advanced::ClearLabel());
            if (aSaved.Lost == PasteRules::ELost::None) // text with more: the setting never clears it
            {
                if (s_Clear == PasteRules::EClear::On)
                    why += " " + std::string(TR("It wasn't cleared for you because there's text on it too."));
            }
            else if (s_Clear == PasteRules::EClear::Off)
                why += " " + Localization::Fmt(TR("The addon can clear it for you: tick \"%s\" at the bottom of the settings' General tab."), label);
            else
                why += " " + Localization::Fmt(TR("The addon can clear it for you: turn on Advanced options in the settings' Advanced tab, "
                                                  "then tick \"%s\" at the bottom of the General tab."), label);
            return why;
        }
        if (aSaved.TooBig) return TR("it's pasted into chat, and the text on your clipboard is too big to keep. Copy something shorter, then send it again.");
        if (aSaved.Unreadable) return TR("it's pasted into chat, and the text on your clipboard couldn't be read, so it couldn't be put back.");
        return {};
    }

    // Whether Ctrl+V is free in the player's key files, for a macro with a pasted line. Sender
    // thread, once per send, before anything is sent. The render thread asked for a fresh read
    // right before Start (KeyFiles::Refresh), so this waits for that read (bounded) and checks
    // the table it made: a key saved in the game just before the send counts (AJ9), never the
    // table from an earlier read. Still reading after kKeyFilesWaitMs: refused (Reading).
    Sender::CtrlV CtrlVNow()
    {
        Sender::CtrlV c;
        if (!WaitUntil([] { return !KeyFiles::Reading(); }, kKeyFilesWaitMs, s_Stop)) return c;
        const std::shared_ptr<const GameBinds::Table> table = KeyFiles::Current();
        GameBinds::Use use;
        if (GameBinds::CtrlVTaken(*table, use))
        {
            c.State = Sender::ECtrlV::Bound;
            c.Bound = use.Translated ? std::string(Localization::Translate(use.Name.c_str())) : use.Name;
            return c;
        }
        static std::atomic<bool> s_LoggedNoAddonKeys{false}; // once per session
        if (!table->AddonsRead && !s_LoggedNoAddonKeys.exchange(true))
            LogF(LOGL_WARNING, "Nexus' InputBinds.json couldn't be read, so a pasted line's Ctrl+V can't rule out a Nexus or addon key on Ctrl+V.");
        c.State = Sender::ECtrlV::Free;
        return c;
    }

    // Why Ctrl+V can't be pressed (it would also do something else), or "" when it's free.
    std::string CtrlVRefusal(const Sender::CtrlV& aCtrlV)
    {
        switch (aCtrlV.State)
        {
        case Sender::ECtrlV::Free:    return {};
        case Sender::ECtrlV::Reading: return TR("it's pasted into chat with Ctrl+V, and your key files are still being read. Try again in a moment.");
        case Sender::ECtrlV::Bound:
            return Localization::Fmt(TR("it's pasted into chat with Ctrl+V, and Ctrl+V is a key here (%s), so the paste would do that too. "
                                        "Give that action another key in the game's Control Options or in Nexus."),
                                     aCtrlV.Bound.c_str());
        }
        return TR("it's pasted into chat with Ctrl+V, and your key files are still being read. Try again in a moment.");
    }

    // Waits until no key or mouse button is held (a hotkey's keys or a click are waited for, never
    // let go of), then checks that the paste would go into our chat box. "" when it may.
    std::string PasteNotReady(Clipboard::Owner& aOwner)
    {
        if (!WaitPumping(aOwner, [] { return !AnyKeyHeld(); }, PasteRules::kKeysUpWaitMs))
            return s_Stop ? std::string(TR("Stopped."))
                          : std::string(TR("a key or mouse button was still held down 2 seconds later, so nothing was pasted. Let go of every key, then send it again."));
        if (!InGameplay() || !GameFocused() || !GameInFront()) return TR("the game window wasn't in front when the line was to be pasted.");
        if (!TextboxFocused()) return TR("chat closed before pasting.");
        return {};
    }

    // Pastes aUtf8 into our focused chat box. "" when it's in the box and the player's clipboard
    // is back, else why not (the caller closes chat). The clipboard goes back right after the
    // paste, before Enter: in-game session AH (E3) showed the game reads it during the Ctrl+V.
    std::string PasteText(const std::string& aUtf8)
    {
        Clipboard::Saved saved = Clipboard::Read();
        if (std::string why = ClipboardRefusal(saved); !why.empty()) return why;
        Clipboard::Owner owner;
        if (!owner.Hwnd()) return TR("it's pasted into chat, and the clipboard couldn't be used.");

        // The player's setting: a picture or a file is cleared, only here, with every check of the
        // press passed first (and made again below), so a send that fails earlier loses nothing.
        // Then it's read again and goes on as an empty clipboard (put back as empty). Anything else
        // on it by now is newer: never cleared too, and text is kept as always.
        if (PasteRules::Decide(saved.Kind, saved.Lost, s_Clear) == PasteRules::EUse::Clear)
        {
            if (std::string why = PasteNotReady(owner); !why.empty()) return why;
            if (s_Stop) return TR("Stopped."); // the addon unloads: nothing is sent, so nothing is lost
            const Clipboard::EResult cleared = Clipboard::Clear(owner.Hwnd(), saved.Seq);
            if (cleared == Clipboard::EResult::Failed)
                return TR("it's pasted into chat, and your clipboard couldn't be cleared (another program is using it). Try again in a moment.");
            if (cleared == Clipboard::EResult::Done)
            {
                s_Cleared = saved.Lost;
                LogF(LOGL_INFO, "Paste: the clipboard was cleared (%s), as the player's setting says.",
                     saved.Lost == PasteRules::ELost::Picture ? "a picture" : saved.Lost == PasteRules::ELost::File ? "a file" : "not text");
                saved = Clipboard::Read();
            }
            if (cleared == Clipboard::EResult::Changed || saved.Kind == PasteRules::EClip::Other)
                return TR("another program changed the clipboard just before the paste, so nothing was pasted.");
            if (std::string why = ClipboardRefusal(saved); !why.empty()) return why;
        }

        // From our write on: the player's clipboard goes back on every way out, if it's still ours.
        struct PutBack
        {
            Clipboard::Owner&       Owner;
            const Clipboard::Saved& Saved;
            uint32_t                Ours   = 0; // 0: nothing of ours on the clipboard
            bool                    Failed = false;
            ~PutBack() { Run(); }
            void Run()
            {
                if (Ours == 0) return;
                // Compared again inside PutBack, with the clipboard open: opening it can take a while.
                Clipboard::EResult r = Clipboard::EResult::Changed;
                if (Owner.Holds(Ours)) r = Clipboard::PutBack(Owner.Hwnd(), Saved, Ours);
                if (r == Clipboard::EResult::Changed) LogF(LOGL_INFO, "Paste: the clipboard was changed by something else, so it was left as it is.");
                else if (r == Clipboard::EResult::Failed)
                {
                    Failed = true;
                    LogF(LOGL_WARNING, "Paste: the clipboard's previous contents could not be put back.");
                }
                Ours = 0;
            }
        } back{owner, saved};

        // Only over what was read above: something copied since then is never lost.
        const Clipboard::EResult written = Clipboard::Write(owner.Hwnd(), Clipboard::FromUtf8(aUtf8), saved.Seq, back.Ours);
        if (written == Clipboard::EResult::Changed)
            return TR("another program changed the clipboard just before the paste, so nothing was pasted.");
        if (written != Clipboard::EResult::Done) return TR("the line couldn't be put on the clipboard to paste it.");

        // Right before the press: nothing held down, only into our chat box, and only our text.
        if (std::string why = PasteNotReady(owner); !why.empty()) return why;
        if (!owner.Holds(back.Ours)) return TR("another program changed the clipboard just before the paste, so nothing was pasted.");

        // SEC-082: the addon unloads. It draws no more frames, so after a press the player's text
        // couldn't go back (the wait for a drawn frame below); without one it goes back at once.
        if (s_Stop) return TR("Stopped.");

        KeysUp keys;
        const std::vector<PasteRules::KeyEvent> press   = PasteRules::PressEvents();
        const std::vector<PasteRules::KeyEvent> release = PasteRules::ReleaseEvents();
        const auto     start   = Clock::now();
        const uint64_t frames0 = s_Frames.load();
        const size_t   pressed = SendKeys(press);
        PasteRules::StillDown(press, pressed, keys.Down);
        if (pressed != press.size())
        {
            keys.Release();
            return TR("Windows didn't take the Ctrl+V (another program may block simulated keys), so nothing was pasted.");
        }
        // Ctrl held past the game's next frames and a minimum time (PasteRules::Hold).
        PasteRules::EHold hold = PasteRules::EHold::Holding;
        while (!s_Stop)
        {
            owner.Pump();
            const long long ms = std::chrono::duration_cast<std::chrono::milliseconds>(Clock::now() - start).count();
            hold = PasteRules::Hold(ms, s_Frames.load() - frames0);
            if (hold != PasteRules::EHold::Holding) break;
            std::this_thread::sleep_for(std::chrono::milliseconds(2));
        }
        PasteRules::StillDown(release, SendKeys(release), keys.Down);
        keys.Release(); // the key-ups SendInput didn't take, at once
        // One more drawn frame, whatever happened (a stop too): the game has handled the queued keys
        // and read the clipboard. Only then may the player's text go back, or a stalled game could
        // still paste it into the chat box.
        const uint64_t after = s_Frames.load();
        bool drawn = false;
        for (const auto until = Clock::now() + std::chrono::milliseconds(kFrameWaitTimeoutMs); Clock::now() < until;)
        {
            owner.Pump();
            if (s_Frames.load() >= after + 1)
            {
                drawn = true;
                break;
            }
            std::this_thread::sleep_for(std::chrono::milliseconds(5));
        }
        if (!drawn)
        {
            back.Ours = 0; // the game may still read it: leave our line there, never the player's text
            LogF(LOGL_WARNING, "Paste: the game drew no frame after Ctrl+V, so the clipboard was left holding the line.");
            return TR("the game stopped drawing frames during the paste. Nothing was sent, and to be safe your clipboard still holds "
                      "the line: what you had copied couldn't be put back.");
        }
        if (s_Stop) return TR("Stopped.");
        if (hold == PasteRules::EHold::TooLong)
            return TR("the game didn't draw its frames while Ctrl+V was held, so the paste may not have worked. Nothing was sent.");
        if (!owner.Holds(back.Ours))
        {
            back.Ours = 0; // not ours any more: leave it
            return TR("another program changed the clipboard during the paste, so the line wasn't sent (it might not be what was pasted).");
        }
        back.Run();
        owner.Destroy(); // ours no more: nobody waits on it
        if (back.Failed) return TR("the line was pasted, but what was on your clipboard before couldn't be put back, so the line wasn't sent.");
        return {};
    }

    std::string Run(const SendPlan::Plan& aPlan, uint64_t aMacro)
    {
        // Ctrl+V in the key files: read once, before anything is sent, only for a pasted line.
        const Sender::CtrlV ctrlV = aPlan.LinesPasted > 0 ? CtrlVNow() : Sender::CtrlV{};
        // Before anything is sent: a macro with a pasted line needs Ctrl+V free and a clipboard
        // that can be put back, or that the player's setting lets the paste clear (checked again
        // before each paste; cleared only there).
        if (aPlan.LinesPasted > 0)
        {
            size_t first = 0;
            for (const SendPlan::Step& step : aPlan.Steps)
                if (step.Type == EStep::Paste)
                {
                    first = step.Line;
                    break;
                }
            const std::string where = Localization::Fmt(TR("Line %zu: "), static_cast<size_t>(first + 1));
            if (std::string why = CtrlVRefusal(ctrlV); !why.empty()) return where + why;
            if (std::string why = ClipboardRefusal(Clipboard::Read()); !why.empty()) return where + why;
        }

        size_t sent = 0;
        size_t currentLine = static_cast<size_t>(-1);
        size_t lineNumber = 0;
        bool broadcastBox = false; // the box opened last is the squad broadcast one

        for (const SendPlan::Step& step : aPlan.Steps)
        {
            if (s_Stop) return TR("Stopped.");
            if (step.Line != currentLine)
            {
                currentLine = step.Line;
                lineNumber++;
                SetStatus(Sender::EState::Sending, lineNumber, aPlan.LinesToSend, {}, aMacro);
            }
            const std::string where = Localization::Fmt(TR("Line %zu: "), static_cast<size_t>(step.Line + 1));

            switch (step.Type)
            {
            case EStep::OpenChat:
            case EStep::OpenSquadBroadcast:
            {
                // Never act while the user holds a modifier: Shift+Enter, Ctrl+... would change what our keys do.
                if (!WaitUntil([] { return !AnyModifierHeld(); }, kModifierWaitMs, s_Stop))
                    return where + TR("a Shift, Ctrl, Alt or Windows key is held down. Release it and try again.");
                const std::string why = NotReadyReason();
                if (!why.empty()) return where + why;

                const EGameBinds bind = step.Type == EStep::OpenChat ? GB_UiChatFocus : GB_UiSquadBroadcastChatFocus;
                if (!g_Api->GameBinds_IsBound(bind))
                    return step.Type == EStep::OpenChat
                        ? TR("Nexus doesn't know your \"Chat\" key. Set it in Nexus > Options > Game Keybinds.")
                        : TR("Nexus doesn't know your \"Squad Broadcast\" chat key. Set it in Nexus > Options > Game Keybinds.");
                g_Api->GameBinds_Press(bind);
                std::this_thread::sleep_for(std::chrono::milliseconds(kBindHoldMs));
                g_Api->GameBinds_Release(bind);
                s_WeOpenedChat = true;
                broadcastBox   = step.Type == EStep::OpenSquadBroadcast;
                break;
            }
            case EStep::WaitChatOpen:
                if (!WaitUntil(TextboxFocused, kChatOpenTimeoutMs, s_Stop))
                {
                    std::string why = where + TR("chat didn't open. Check your chat key in Nexus > Options > Game Keybinds.");
                    // The broadcast box only opens for a commander or a lieutenant, and only the player
                    // knows whether they're still one.
                    if (broadcastBox && s_Lieutenant && !IsCommander())
                        why += " " + Localization::Fmt(TR("This was the squad broadcast box: if you're no longer a lieutenant, untick \"%s\" in "
                                                          "the settings' General tab."), Localization::Translate(SetupCheck::LieutenantLabel()));
                    return why;
                }
                break;
            case EStep::KeyEnd:
                // Only inside a focused chat box: End and Backspace mean nothing to us outside it.
                if (!TextboxFocused()) return where + TR("chat closed before typing.");
                if (!Key(VK_END, 0)) { CloseChatIfOpen(); return where + TR("couldn't reach the game window."); }
                break;
            case EStep::ClearBox:
            {
                if (!TextboxFocused()) return where + TR("chat closed before typing.");
                const uint64_t start = s_Frames.load();
                if (!Backspaces(std::clamp(step.Keys, 0, SendPlan::kClearChunk))) { CloseChatIfOpen(); return where + TR("couldn't reach the game window."); }
                // A frame between chunks: the game updates the box as it draws, and no frame does it all.
                if (step.Frames > 0 &&
                    !WaitUntil([start, n = static_cast<uint64_t>(step.Frames)] { return s_Frames.load() >= start + n; },
                               kFrameWaitTimeoutMs, s_Stop))
                {
                    if (s_Stop) return TR("Stopped.");
                    CloseChatIfOpen();
                    return where + TR("the game stopped drawing frames while typing; nothing more was typed and chat was closed.");
                }
                break;
            }
            case EStep::Type:
            {
                if (!TextboxFocused()) { return where + TR("chat closed while typing."); }
                const ETyped typed = Type(step.Text);
                if (typed == ETyped::Untypeable)
                {
                    CloseChatIfOpen();
                    return where + TR("it has characters that can't be typed into chat on this PC. Nothing more was typed and chat was closed.");
                }
                if (typed != ETyped::Done) { CloseChatIfOpen(); return where + TR("couldn't reach the game window."); }
                break;
            }
            case EStep::Paste:
            {
                if (!TextboxFocused()) return where + TR("chat closed while typing.");
                if (std::string why = CtrlVRefusal(ctrlV); !why.empty()) return where + why;
                std::string why = PasteText(step.Text);
                if (!why.empty())
                {
                    CloseChatIfOpen();
                    return where + why;
                }
                break;
            }
            case EStep::KeyTab:
                // Only ever inside a focused chat box, never on the open game (where Tab targets enemies).
                if (!TextboxFocused()) return where + TR("chat closed before the whisper message.");
                if (!Key(VK_TAB, L'\t')) { CloseChatIfOpen(); return where + TR("couldn't reach the game window."); }
                break;
            case EStep::KeyEnter:
                if (!TextboxFocused()) return where + TR("chat closed before sending.");
                if (!Key(VK_RETURN, L'\r')) { CloseChatIfOpen(); return where + TR("couldn't reach the game window."); }
                break;
            case EStep::WaitChatClosed:
                if (!WaitUntil([] { return !TextboxFocused(); }, kChatCloseTimeoutMs, s_Stop))
                {
                    CloseChatIfOpen();
                    return where + TR("the game didn't take the message; chat was closed.");
                }
                s_WeOpenedChat = false; // the game closed it: it's no longer ours to close
                sent++;
                break;
            case EStep::Pause:
            {
                // The time first (WaitUntil wakes early on a stop), then the frames: the game
                // processes our keys in its message loop and updates its chat boxes as it draws.
                const uint64_t start = s_Frames.load();
                WaitUntil([] { return false; }, step.Ms, s_Stop);
                if (s_Stop) return TR("Stopped.");
                if (step.Frames > 0 &&
                    !WaitUntil([start, n = static_cast<uint64_t>(step.Frames)] { return s_Frames.load() >= start + n; },
                               kFrameWaitTimeoutMs, s_Stop))
                {
                    if (s_Stop) return TR("Stopped.");
                    CloseChatIfOpen();
                    return where + TR("the game stopped drawing frames while typing; nothing more was typed and chat was closed.");
                }
                break;
            }
            }
        }
        (void)sent;
        return {};
    }

    // --- Placeholders: the outside world for Placeholders::Expand -------------------------------

    std::string Utf8(const wchar_t* aText, int aLen)
    {
        const int n = WideCharToMultiByte(CP_UTF8, 0, aText, aLen, nullptr, 0, nullptr, nullptr);
        if (n <= 0) return {};
        std::string s(static_cast<size_t>(n), '\0');
        WideCharToMultiByte(CP_UTF8, 0, aText, aLen, s.data(), n, nullptr, nullptr);
        return s;
    }

    Placeholders::Context PlaceholderContext()
    {
        SYSTEMTIME st{};
        GetLocalTime(&st);
        Placeholders::Context c;
        c.Year = st.wYear;
        c.Month = st.wMonth;
        c.Day = st.wDay;
        c.Hour = st.wHour;
        c.Minute = st.wMinute;
        wchar_t day[64] = {};
        const int n = GetDateFormatEx(LOCALE_NAME_USER_DEFAULT, 0, &st, L"dddd", day, 64, nullptr);
        c.Weekday = n > 1 ? Utf8(day, n - 1) : std::string("Today");
        c.AddonVersion = std::string(kAddonName) + " " + kVersionText;
        c.Random = [](long long aMin, long long aMax) {
            // One per thread: the sender worker and Preview (render thread) can both roll at once.
            thread_local std::mt19937_64 rng{std::random_device{}()};
            return std::uniform_int_distribution<long long>(aMin, aMax)(rng);
        };
        c.MapName = [](std::string& aName, std::string& aError) {
            const uint32_t id = s_Mumble ? s_Mumble->Context.MapID : 0;
            return MapNames::Get(id, aName, aError);
        };
        return c;
    }

    // Fills in placeholders, then builds the steps (SendPlan::Prepare). Runs on the worker: {map}
    // may wait on the network. Returns the error, or "" with aPlan ready.
    std::string Prepare(const std::vector<MacroTree::Line>& aLines, SendPlan::Plan& aPlan)
    {
        aPlan = SendPlan::Prepare(aLines, CanBroadcast(), PlaceholderContext(), [] { return s_Stop.load(); });
        return aPlan.Error;
    }

    void WorkerMain()
    {
        for (;;)
        {
            std::vector<MacroTree::Line> lines;
            uint64_t macro = 0;
#ifdef CHATMSG_CHAR_LAB
            std::function<void()> lab;
#endif
            {
                std::unique_lock<std::mutex> lock(s_JobMutex);
                s_JobCv.wait(lock, [] { return s_Stop.load() || s_Job.has_value() || HasLabJob(); });
                if (s_Stop) return;
#ifdef CHATMSG_CHAR_LAB
                if (s_LabJob)
                {
                    lab = std::move(s_LabJob);
                    s_LabJob = nullptr;
                }
                else
#endif
                {
                    if (!s_Job) continue; // can't happen (the wait checks it), but never read an empty job
                    lines = std::move(*s_Job);
                    s_Job.reset();
                    macro = s_JobMacro;
                    s_Clear = s_JobClear;
                }
            }

            s_EscapeSent   = false;
            s_WeOpenedChat = false;
#ifdef CHATMSG_CHAR_LAB
            if (lab)
            {
                // The try reports and cleans up itself (CharLabRun); this only keeps an exception
                // from ending the game, and closes the chat box it may have left open.
                try { lab(); }
                catch (...)
                {
                    CloseChatIfOpen();
                    LogF(LOGL_WARNING, "Char lab: the try stopped with an internal error.");
                }
                s_Busy = false;
                continue;
            }
#endif
            SendPlan::Plan plan;
            std::string error;
            // An exception escaping this thread would end the game (std::terminate). Treat it as a
            // failed send: the same clean-up as any other failure below.
            try
            {
                error = Prepare(lines, plan);
                if (error.empty()) error = Run(plan, macro);
            }
            catch (const std::exception& e)
            {
                error = std::string(TR("Internal error while sending: ")) + e.what();
            }
            catch (...)
            {
                error = TR("Internal error while sending.");
            }
            if (error.empty())
            {
                SetStatus(Sender::EState::Done, plan.LinesToSend, plan.LinesToSend,
                          plan.LinesToSend == 1 ? std::string(TR("Sent 1 line."))
                                                : Localization::Fmt(TR("Sent %zu lines."), static_cast<size_t>(plan.LinesToSend)), macro);
            }
            else
            {
                CloseChatIfOpen();
                SetStatus(Sender::EState::Failed, 0, plan.LinesToSend, error, macro);
                LogF(LOGL_WARNING, "Send failed: %s", error.c_str());
            }
            s_Busy = false;
        }
    }
}

void Sender::Init()
{
    s_Mumble   = static_cast<Mumble::Data*>(g_Api->DataLink_Get(DL_MUMBLE_LINK));
    s_Identity = static_cast<Mumble::Identity*>(g_Api->DataLink_Get(DL_MUMBLE_LINK_IDENTITY));
    s_Nexus    = static_cast<NexusLinkData_t*>(g_Api->DataLink_Get(DL_NEXUS_LINK));
    s_CallMsg  = RegisterWindowMessageW(L"GW2ChatMessages.Sender.Call"); // unique; can't clash with the game's own
    s_Stop     = false;
    s_Busy     = false;
    s_Lieutenant = false; // never saved: off at every start
    SetStatus(EState::Idle, 0, 0, {}, 0);
    s_Thread   = std::thread(WorkerMain);
    g_Api->WndProc_Register(OnWndProc);
}

void Sender::Stop()
{
    {
        // Under the mutex, so the idle worker can't miss it between its check and its wait
        // (SEC-036): that wait has no timeout.
        std::lock_guard<std::mutex> lock(s_JobMutex);
        s_Stop = true;
    }
    s_JobCv.notify_all();
}

void Sender::Shutdown()
{
    Stop(); // already done by AddonUnload; harmless twice
    // Bounded: the idle wait wakes on Stop's notify, and every wait during a send times out
    // (game steps ~1 s, a {map} download ~3 s per stage).
    if (s_Thread.joinable()) s_Thread.join();
    g_Api->WndProc_Deregister(OnWndProc);
    {
        std::lock_guard<std::mutex> lock(s_CallMutex);
        s_Call = nullptr;
    }
#ifdef CHATMSG_CHAR_LAB
    {
        std::lock_guard<std::mutex> lock(s_JobMutex);
        s_LabJob = nullptr; // one that never started
    }
#endif
    s_Hwnd = nullptr;
    s_Mumble = nullptr;
    s_Identity = nullptr;
    s_Nexus = nullptr;
}

bool Sender::Start(uint64_t aMacroId, const std::vector<MacroTree::Line>& aLines, PasteRules::EClear aClear, std::string& aError)
{
    if (s_Busy.exchange(true))
    {
        aError = TR("Already sending a macro.");
        return false;
    }
    s_Cleared = PasteRules::ELost::None;
    // Placeholders and the plan are prepared on the worker (they may need the network); every
    // step there checks the game again, so this is only the quick "can we start at all" test.
    const std::string why = NotReadyReason();
    if (!why.empty())
    {
        s_Busy = false;
        aError = why;
        SetStatus(EState::Failed, 0, 0, aError, aMacroId);
        return false;
    }
    SetStatus(EState::Sending, 0, 0, {}, aMacroId); // Line 0: still preparing
    {
        std::lock_guard<std::mutex> lock(s_JobMutex);
        s_Job = aLines;
        s_JobMacro = aMacroId;
        s_JobClear = aClear;
    }
    s_JobCv.notify_one();
    return true;
}

void Sender::FrameRendered()
{
    s_Frames.fetch_add(1);
}

Sender::Status Sender::GetStatus()
{
    std::lock_guard<std::mutex> lock(s_StatusMutex);
    return s_Status;
}

uint64_t Sender::StatusSeq() { return s_StatusSeq.load(); }

bool Sender::IsBusy() { return s_Busy.load(); }

void Sender::SetLieutenant(bool aOn) { s_Lieutenant = aOn; }
bool Sender::IsLieutenant() { return s_Lieutenant.load(); }

SendPlan::Plan Sender::Preview(const std::vector<MacroTree::Line>& aLines)
{
    Placeholders::Context ctx = PlaceholderContext();
    // The render thread must never wait on the network: only names already in the cache.
    ctx.MapName = [](std::string& aName, std::string& aError) {
        const uint32_t id = s_Mumble ? s_Mumble->Context.MapID : 0;
        if (id == 0)
        {
            aError = TR("you're not on a map right now.");
            return false;
        }
        if (MapNames::Lookup(id, aName)) return true;
        MapNames::Request(id);
        aError = TR("the map's name is still being looked up. Try Preview again in a moment.");
        return false;
    };
    return SendPlan::Prepare(aLines, CanBroadcast(), ctx);
}

#ifdef CHATMSG_CHAR_LAB
// --- The character lab (CharLabRun.cpp): only in builds made on the owner's PC ---------------------

std::string Sender::Lab::OpenChat()
{
    // The same checks and order as a macro's OpenChat and WaitChatOpen steps (Run, above).
    if (!WaitUntil([] { return !AnyModifierHeld(); }, kModifierWaitMs, s_Stop))
        return "a Shift, Ctrl, Alt or Windows key is held down";
    const std::string why = NotReadyReason();
    if (!why.empty()) return why;
    if (!g_Api->GameBinds_IsBound(GB_UiChatFocus)) return "Nexus doesn't know your Chat key (Nexus > Options > Game Keybinds)";
    g_Api->GameBinds_Press(GB_UiChatFocus);
    std::this_thread::sleep_for(std::chrono::milliseconds(kBindHoldMs));
    g_Api->GameBinds_Release(GB_UiChatFocus);
    s_WeOpenedChat = true;
    if (!WaitUntil(TextboxFocused, kChatOpenTimeoutMs, s_Stop)) return "chat didn't open";
    // Leftover text from the last try (the game keeps what's in a box closed with Escape): End,
    // then Backspace in chunks a frame apart, as SendPlan's ClearBox does for a macro.
    if (!Key(VK_END, 0)) return "couldn't reach the game window";
    for (int left = SendPlan::kClearBackspaces; left > 0; left -= SendPlan::kClearChunk)
    {
        if (!TextboxFocused()) return "chat closed before the try";
        const uint64_t start = s_Frames.load();
        if (!Backspaces(std::min(left, SendPlan::kClearChunk))) return "couldn't reach the game window";
        if (!WaitUntil([start] { return s_Frames.load() >= start + SendPlan::kFramesAfterClearChunk; },
                       kFrameWaitTimeoutMs, s_Stop))
            return "the game stopped drawing frames";
    }
    if (!TextboxFocused()) return "chat closed before the try";
    return {};
}

bool Sender::Lab::ChatOpen() { return TextboxFocused(); }

bool Sender::Lab::OnWindow(std::function<void(void*)> aCall)
{
    const HWND h = s_Hwnd.load();
    if (!h || !aCall) return false;
    return OnWindowThread([h, call = std::move(aCall)] { call(h); });
}

void Sender::Lab::CloseChatIfOpen() { ::CloseChatIfOpen(); }

bool Sender::Lab::Stopping() { return s_Stop.load(); }

void* Sender::Lab::Window() { return s_Hwnd.load(); }

bool Sender::Lab::Wait(int aMs, int aFrames)
{
    const uint64_t start = s_Frames.load();
    WaitUntil([] { return false; }, aMs, s_Stop);
    if (s_Stop) return false;
    return aFrames <= 0 ||
           WaitUntil([start, n = static_cast<uint64_t>(aFrames)] { return s_Frames.load() >= start + n; }, kFrameWaitTimeoutMs, s_Stop);
}

bool Sender::StartLab(std::function<void()> aTry, std::string& aError)
{
    if (s_Busy.exchange(true))
    {
        aError = "A macro or another try is running.";
        return false;
    }
    const std::string why = NotReadyReason();
    if (!why.empty())
    {
        s_Busy = false;
        aError = why;
        return false;
    }
    {
        std::lock_guard<std::mutex> lock(s_JobMutex);
        s_LabJob = std::move(aTry);
    }
    s_JobCv.notify_one();
    return true;
}
#endif
