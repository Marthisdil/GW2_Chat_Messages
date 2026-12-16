// SPDX-License-Identifier: LGPL-3.0-only
#include "CharLabRun.h"

// Only in builds made on the owner's PC (CharLabRun.h). Without CHATMSG_CHAR_LAB this file is empty.
#ifdef CHATMSG_CHAR_LAB

#include <windows.h>

#include <atomic>
#include <chrono>
#include <cstring>
#include <memory>
#include <mutex>
#include <thread>

#include "GameBinds.h"
#include "Globals.h"
#include "Hotkey.h"
#include "KeyFiles.h"
#include "Sender.h"

namespace
{
    using CharLab::ETry;

    constexpr size_t kMaxLines       = 30;
    constexpr size_t kMaxClipUnits   = 1024 * 1024; // E3 refuses a bigger text (it must be kept whole)
    constexpr int    kOpenTries      = 10;          // OpenClipboard: another program may hold it
    constexpr int    kOpenRetryMs    = 20;
    constexpr int    kE3ReadWaitMs   = 1000;        // E3: how long the after-text stays before the restore
    constexpr int    kE3ReadWaitFrames = 10;

    std::mutex               s_Mutex;
    std::vector<std::string> s_Lines;
    std::atomic<uint64_t>    s_Seq{0};

    void Report(ETry aTry, const std::string& aWhat, const std::string& aResult, bool aFailed)
    {
        const std::string line = CharLab::LogLine(aTry, aWhat, aResult);
        LogF(aFailed ? LOGL_WARNING : LOGL_INFO, "%s", line.c_str());
        std::lock_guard<std::mutex> lock(s_Mutex);
        s_Lines.push_back(line);
        if (s_Lines.size() > kMaxLines) s_Lines.erase(s_Lines.begin());
        s_Seq.fetch_add(1);
    }

    constexpr const char* kLeftOpen = "Chat left open, nothing sent: read the box, then press Escape";

    // --- The clipboard (sender thread) ---------------------------------------------------------

    bool OpenClip(HWND aOwner)
    {
        for (int i = 0; i < kOpenTries; i++)
        {
            if (OpenClipboard(aOwner)) return true;
            std::this_thread::sleep_for(std::chrono::milliseconds(kOpenRetryMs));
        }
        return false;
    }

    struct ClipCloser
    {
        ~ClipCloser() { CloseClipboard(); }
    };

    struct Clip
    {
        bool                         Opened  = false;
        bool                         HasText = false;
        bool                         TooBig  = false;
        std::u16string               Text;
        std::vector<CharLab::Format> Formats;
        DWORD                        Seq = 0; // GetClipboardSequenceNumber when it was read
    };

    // Reads the clipboard's text and its formats, changing nothing.
    Clip ReadClip()
    {
        Clip c;
        if (!OpenClip(nullptr)) return c;
        ClipCloser closer;
        c.Opened = true;
        c.Seq = GetClipboardSequenceNumber();
        for (UINT f = EnumClipboardFormats(0); f != 0; f = EnumClipboardFormats(f))
        {
            CharLab::Format fmt;
            fmt.Id = f;
            if (f >= 0xC000)
            {
                char name[256] = {};
                if (GetClipboardFormatNameA(f, name, static_cast<int>(sizeof(name))) > 0) fmt.Name = name;
            }
            c.Formats.push_back(fmt);
        }
        HANDLE h = GetClipboardData(CF_UNICODETEXT);
        if (!h) return c;
        const SIZE_T bytes = GlobalSize(h);
        const auto* p = static_cast<const char16_t*>(GlobalLock(h));
        if (!p) return c;
        const size_t maxUnits = bytes / sizeof(char16_t);
        size_t n = 0;
        while (n < maxUnits && p[n] != 0) n++;
        if (n > kMaxClipUnits) c.TooBig = true;
        else c.Text.assign(p, n);
        GlobalUnlock(h);
        c.HasText = !c.TooBig;
        return c;
    }

    // Puts aText on the clipboard (owned by aOwner, which must be ours) with the marks that keep
    // it out of Windows' clipboard history and the cloud clipboard (docs/todo.md, "No ghost
    // copies"). Once the clipboard was emptied, the sequence number after the write goes to aSeq
    // even when the write failed, so E3's restore still puts the player's text back.
    bool WriteClip(HWND aOwner, const std::u16string& aText, DWORD& aSeq)
    {
        if (!OpenClip(aOwner)) return false;
        bool emptied = false;
        struct SeqAfter
        {
            const bool& Emptied;
            DWORD&      Seq;
            ~SeqAfter()
            {
                if (Emptied) Seq = GetClipboardSequenceNumber(); // after CloseClipboard: the closer's block ends first
            }
        } seqAfter{emptied, aSeq};
        {
            ClipCloser closer;
            if (!EmptyClipboard()) return false;
            emptied = true; // NOLINT(clang-analyzer-deadcode.DeadStores): read by SeqAfter's destructor through its reference
            HGLOBAL g = GlobalAlloc(GMEM_MOVEABLE, (aText.size() + 1) * sizeof(char16_t));
            if (!g) return false;
            auto* p = static_cast<char16_t*>(GlobalLock(g));
            if (!p)
            {
                GlobalFree(g);
                return false;
            }
            if (!aText.empty()) std::memcpy(p, aText.data(), aText.size() * sizeof(char16_t));
            p[aText.size()] = 0;
            GlobalUnlock(g);
            if (!SetClipboardData(CF_UNICODETEXT, g))
            {
                GlobalFree(g);
                return false;
            }
            const wchar_t* const kHints[] = {L"ExcludeClipboardContentFromMonitorProcessing", L"CanIncludeInClipboardHistory",
                                             L"CanUploadToCloudClipboard"};
            for (const wchar_t* name : kHints)
            {
                const UINT f = RegisterClipboardFormatW(name);
                HGLOBAL d = f ? GlobalAlloc(GMEM_MOVEABLE, sizeof(DWORD)) : nullptr;
                if (!d) continue;
                if (auto* v = static_cast<DWORD*>(GlobalLock(d)))
                {
                    *v = 0; // "don't include", "don't upload"; the first one only needs to be there
                    GlobalUnlock(d);
                    if (SetClipboardData(f, d)) continue;
                }
                GlobalFree(d);
            }
        }
        return true;
    }

    // E3's clipboard owner: a message-only window of our own, on the sender thread, so the game's
    // window never owns our text. Destroyed at the end of the try, so it never holds up another
    // program that empties the clipboard later.
    struct OwnerWindow
    {
        HWND Hwnd = CreateWindowExW(0, L"STATIC", L"", 0, 0, 0, 0, 0, HWND_MESSAGE, nullptr, nullptr, nullptr);
        ~OwnerWindow()
        {
            if (Hwnd) DestroyWindow(Hwnd);
        }
        void Destroy()
        {
            if (Hwnd) DestroyWindow(Hwnd);
            Hwnd = nullptr;
        }
        OwnerWindow() = default;
        OwnerWindow(const OwnerWindow&) = delete;
        OwnerWindow& operator=(const OwnerWindow&) = delete;
    };

    // E3's wait while our text is on the clipboard. The owner window's thread (this one) handles
    // its messages meanwhile: another program's EmptyClipboard sends it WM_DESTROYCLIPBOARD and
    // waits for the answer. Then the frames, as Sender::Lab::Wait does.
    void WaitPumping(int aMs, int aFrames)
    {
        const auto until = std::chrono::steady_clock::now() + std::chrono::milliseconds(aMs);
        while (std::chrono::steady_clock::now() < until && !Sender::Lab::Stopping())
        {
            MSG m;
            while (PeekMessageW(&m, nullptr, 0, 0, PM_REMOVE)) DispatchMessageW(&m);
            Sender::Lab::Wait(10, 0);
        }
        Sender::Lab::Wait(0, aFrames);
    }

    // --- On the game's window thread (inside Sender::Lab::OnWindow) ----------------------------

    LRESULT ToGame(HWND h, UINT aMsg, WPARAM w, LPARAM l) { return g_Api->WndProc_SendToGameOnly(h, aMsg, w, l); }

    LPARAM KeyParam(UINT aVk, bool aUp)
    {
        LPARAM l = 1 | (static_cast<LPARAM>(MapVirtualKeyW(aVk, MAPVK_VK_TO_VSC)) << 16);
        if (aUp) l |= (LPARAM(1) << 30) | (LPARAM(1) << 31);
        return l;
    }

    // E6's facts, for the log.
    struct SendFacts
    {
        bool        Ran = false;              // SendInput was called (the checks before it passed)
        size_t      First = 0, FirstOf = 0;   // SendInput's first call: inserted, asked
        size_t      Second = 0, SecondOf = 0; // its second (E6b, E6c)
        long long   HeldMs = 0;               // from the first call to the last
        bool        CtrlUpAfter = true;       // Ctrl up as Windows sees it, a frame after
        std::string Owed;                     // key-ups the guard had to send ("" if none)
    };

    struct WindowFacts
    {
        LRESULT   R1 = 0, R2 = 0;
        bool      Unicode = false;
        bool      CtrlTook = false;     // E2c: the thread's key state said Ctrl down after the change
        bool      CtrlRestored = false; // E2c: and as it was after the guard
        SendFacts Send;                 // E6
    };

    // E2's four ways (also used by E3 to E5). Undoes what it changed before it returns.
    void PasteOn(HWND h, ETry aWay, WindowFacts& aFacts)
    {
        const UINT kV = 'V';
        switch (aWay)
        {
        case ETry::PasteMsg:
            aFacts.R1 = ToGame(h, WM_PASTE, 0, 0);
            break;
        case ETry::PasteCtrlV:
            aFacts.R1 = ToGame(h, WM_CHAR, 0x16, KeyParam(kV, false));
            break;
        case ETry::PasteState:
        {
            // Ctrl down in this (the window) thread's own key state only, never the physical or
            // async state (SetKeyboardState). Only the two Ctrl bytes are put back, whatever happens.
            BYTE saved[256] = {};
            if (!GetKeyboardState(saved))
            {
                aFacts.CtrlRestored = true; // nothing was changed (and nothing pasted)
                return;
            }
            struct Restore
            {
                BYTE Ctrl, LCtrl;
                bool& Done;
                ~Restore()
                {
                    BYTE now[256] = {};
                    if (!GetKeyboardState(now)) return;
                    now[VK_CONTROL]  = Ctrl;
                    now[VK_LCONTROL] = LCtrl;
                    Done = SetKeyboardState(now) && ((GetKeyState(VK_CONTROL) & 0x8000) != 0) == ((Ctrl & 0x80) != 0);
                }
            } restore{saved[VK_CONTROL], saved[VK_LCONTROL], aFacts.CtrlRestored};
            BYTE changed[256];
            std::memcpy(changed, saved, sizeof(changed));
            changed[VK_CONTROL]  |= 0x80;
            changed[VK_LCONTROL] |= 0x80;
            if (!SetKeyboardState(changed)) return;
            aFacts.CtrlTook = (GetKeyState(VK_CONTROL) & 0x8000) != 0;
            aFacts.R1 = ToGame(h, WM_KEYDOWN, kV, KeyParam(kV, false));
            aFacts.R2 = ToGame(h, WM_KEYUP, kV, KeyParam(kV, true));
            break;
        }
        case ETry::PasteKeys:
        {
            // Ctrl down as a message; its Ctrl up is guaranteed by the guard.
            struct CtrlUp
            {
                HWND H;
                ~CtrlUp() { g_Api->WndProc_SendToGameOnly(H, WM_KEYUP, VK_CONTROL, KeyParam(VK_CONTROL, true)); }
            };
            ToGame(h, WM_KEYDOWN, VK_CONTROL, KeyParam(VK_CONTROL, false));
            const CtrlUp up{h};
            aFacts.R1 = ToGame(h, WM_KEYDOWN, kV, KeyParam(kV, false));
            aFacts.R2 = ToGame(h, WM_KEYUP, kV, KeyParam(kV, true));
            break;
        }
        default:
            break;
        }
    }

    // --- E6: Ctrl+V through SendInput (sender thread) -------------------------------------------

    // Every key and mouse button physically down now (GetAsyncKeyState, read only).
    std::vector<uint16_t> HeldKeys()
    {
        std::vector<uint16_t> held;
        for (int vk = 1; vk < 0xFF; vk++)
        {
            if (vk == VK_PACKET) continue;
            if (GetAsyncKeyState(vk) & 0x8000) held.push_back(static_cast<uint16_t>(vk));
        }
        return held;
    }

    // One SendInput call; how many events it inserted.
    size_t SendKeys(const std::vector<CharLab::KeyEvent>& aEvents)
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
            x.ki.time        = 0;
            x.ki.dwExtraInfo = CharLab::kInputTag;
        }
        return SendInput(static_cast<UINT>(in.size()), in.data(), static_cast<int>(sizeof(INPUT)));
    }

    // Lets go of every key E6 pressed and hasn't let go yet, whatever happens.
    struct KeysUp
    {
        std::vector<uint16_t> Down; // pressed by us, still down (CharLab::StillDown keeps it)
        std::string&          Owed;
        explicit KeysUp(std::string& aOwed) : Owed(aOwed) {}
        KeysUp(const KeysUp&) = delete;
        KeysUp& operator=(const KeysUp&) = delete;
        ~KeysUp() { Release(); }
        // One key-up, nothing allocated (it runs from the destructor too).
        static bool Up(uint16_t aVk)
        {
            INPUT x{};
            x.type           = INPUT_KEYBOARD;
            x.ki.wVk         = aVk;
            x.ki.wScan       = static_cast<WORD>(MapVirtualKeyW(aVk, MAPVK_VK_TO_VSC));
            x.ki.dwFlags     = KEYEVENTF_KEYUP;
            x.ki.dwExtraInfo = CharLab::kInputTag;
            return SendInput(1, &x, static_cast<int>(sizeof(INPUT))) == 1 || SendInput(1, &x, static_cast<int>(sizeof(INPUT))) == 1;
        }
        void Release() noexcept
        {
            // Every key-up first; only then the words for the log, which may allocate.
            bool ok[8] = {};
            const size_t n = Down.size() < 8 ? Down.size() : 8; // E6 presses two keys at most
            for (size_t i = 0; i < n; i++) ok[i] = Up(Down[n - 1 - i]);
            try
            {
                for (size_t i = 0; i < n; i++)
                {
                    const std::string name = CharLab::KeyNames({Down[n - 1 - i]});
                    if (!Owed.empty()) Owed += ", ";
                    Owed += name + (ok[i] ? " up sent by the guard" : " up could NOT be sent");
                    if (!ok[i]) LogF(LOGL_WARNING, "Char lab E6: a key-up could not be sent (%s).", name.c_str());
                }
            }
            catch (...) // NOLINT(bugprone-empty-catch): on purpose; the key-ups are already sent, only the log words may throw
            {
            }
            Down.clear();
        }
    };

    // E6a to E6c. "" when the events went in, else why not (nothing left pressed either way).
    // aSettle: wait a frame afterwards and check Ctrl is up (E3 checks it itself later, so its
    // clipboard change follows the paste at once).
    std::string SendCtrlV(ETry aWay, SendFacts& aFacts, bool aSettle)
    {
        // Nothing held down: wait for a hotkey's keys or a click to be let go, never let go of them.
        const auto until = std::chrono::steady_clock::now() + std::chrono::milliseconds(CharLab::kKeysUpWaitMs);
        std::vector<uint16_t> held = HeldKeys();
        while (!held.empty() && std::chrono::steady_clock::now() < until && !Sender::Lab::Stopping())
        {
            Sender::Lab::Wait(20, 0);
            held = HeldKeys();
        }
        if (!held.empty()) return "a key or button was still held after 2 s (" + CharLab::KeyNames(held) + ")";
        // Only into our chat box.
        const HWND game = static_cast<HWND>(Sender::Lab::Window());
        if (!game || GetForegroundWindow() != game) return "the game isn't the window in front";
        if (!Sender::Lab::ChatOpen()) return "chat closed before the try";

        KeysUp keys(aFacts.Owed);
        const std::vector<CharLab::KeyEvent> first = CharLab::Events(aWay, true);
        const auto start = std::chrono::steady_clock::now();
        aFacts.Ran     = true;
        aFacts.FirstOf = first.size();
        aFacts.First   = SendKeys(first);
        CharLab::StillDown(first, aFacts.First, keys.Down);
        std::string why;
        if (aFacts.First != first.size())
            why = "SendInput inserted " + std::to_string(aFacts.First) + " of " + std::to_string(first.size()) + " events";
        const std::vector<CharLab::KeyEvent> second = CharLab::Events(aWay, false);
        if (why.empty() && !second.empty())
        {
            // Two frame ticks: the tick can come right after SendInput returns, before the game has
            // read V; the second one means a whole frame (its messages, then its render) went by.
            if (aWay == ETry::SendFrame) Sender::Lab::Wait(0, 2);
            else Sender::Lab::Wait(CharLab::kHoldMs, 0);
            aFacts.SecondOf = second.size();
            aFacts.Second   = SendKeys(second);
            CharLab::StillDown(second, aFacts.Second, keys.Down);
        }
        aFacts.HeldMs = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - start).count();
        keys.Release();
        if (aSettle)
        {
            Sender::Lab::Wait(0, 1);
            aFacts.CtrlUpAfter = (GetAsyncKeyState(VK_CONTROL) & 0x8000) == 0;
        }
        return why;
    }

    // Runs aWhat on the window thread with the facts kept in a shared copy (the call may still
    // run after a timeout).
    template <class F>
    bool OnWindow(const std::shared_ptr<WindowFacts>& aFacts, F aWhat)
    {
        return Sender::Lab::OnWindow([aFacts, aWhat](void* aHwnd) {
            const HWND h = static_cast<HWND>(aHwnd);
            aFacts->Unicode = IsWindowUnicode(h) != FALSE;
            aWhat(h, *aFacts);
        });
    }

    // Pastes with aWay: E2's on the window thread, E6's here. "" when done, else why not.
    std::string DoPaste(ETry aWay, const std::shared_ptr<WindowFacts>& aFacts, bool aSettle = true)
    {
        if (CharLab::UsesSendInput(aWay)) return SendCtrlV(aWay, aFacts->Send, aSettle);
        if (OnWindow(aFacts, [aWay](HWND h, WindowFacts& f) { PasteOn(h, aWay, f); })) return {};
        return "couldn't reach the game window";
    }

    std::string WayText(ETry aWay) { return std::string(CharLab::Code(aWay)) + " " + CharLab::Title(aWay); }

    // A failed paste: E6's facts only if SendInput ran; E2's call may not have run at all.
    std::string FailText(ETry aWay, const WindowFacts& f);

    std::string StateText(ETry aWay, const WindowFacts& f)
    {
        if (aWay == ETry::PasteState)
            return std::string("; the thread's Ctrl ") + (f.CtrlTook ? "went down" : "did NOT go down") + " and " +
                   (f.CtrlRestored ? "is back as it was" : "may NOT be back as it was");
        if (aWay == ETry::PasteKeys) return "; Ctrl up sent";
        if (CharLab::UsesSendInput(aWay))
        {
            const SendFacts& s = f.Send;
            if (!s.Ran) return {};
            std::string t = "; SendInput inserted " + std::to_string(s.First) + " of " + std::to_string(s.FirstOf);
            if (s.SecondOf) t += ", then " + std::to_string(s.Second) + " of " + std::to_string(s.SecondOf);
            t += "; Ctrl down for " + std::to_string(s.HeldMs) + " ms";
            if (!s.Owed.empty()) t += "; " + s.Owed;
            t += s.CtrlUpAfter ? "; Ctrl is up again" : "; Ctrl still reads as DOWN (check your keyboard)";
            return t;
        }
        return {};
    }

    // Opens chat; on a failure closes what we opened and reports it.
    bool Open(ETry aTry, const std::string& aWhat)
    {
        const std::string why = Sender::Lab::OpenChat();
        if (why.empty()) return true;
        Sender::Lab::CloseChatIfOpen();
        Report(aTry, aWhat, "Not done: " + why, true);
        return false;
    }

    // Right before the try's one action, as Sender checks before each step: the box we opened must
    // still be the focused one (the player may have closed it or clicked away).
    bool StillOpen(ETry aTry, const std::string& aWhat)
    {
        if (Sender::Lab::ChatOpen()) return true;
        Report(aTry, aWhat, "Not done: chat closed before the try", true);
        return false;
    }

    // --- The tries (sender thread) -------------------------------------------------------------

    void RunMessage(ETry aTry)
    {
        const std::string star = CharLab::CodePoint(CharLab::kStar);
        if (!Open(aTry, star) || !StillOpen(aTry, star)) return;
        auto facts = std::make_shared<WindowFacts>();
        const bool ran = OnWindow(facts, [aTry](HWND h, WindowFacts& f) {
            switch (aTry)
            {
            case ETry::UniChar:
                f.R1 = ToGame(h, WM_UNICHAR, UNICODE_NOCHAR, 0); // TRUE: the window says it takes WM_UNICHAR
                f.R2 = ToGame(h, WM_UNICHAR, CharLab::kStar, 1);
                break;
            case ETry::ImeChar:
                f.R1 = ToGame(h, WM_IME_CHAR, CharLab::kStar, 1);
                break;
            case ETry::PostCharW:
                // Through the window's own queue (and every addon's hook), as Windows would convert it.
                f.R1 = PostMessageW(h, WM_CHAR, CharLab::kStar, 1) ? 1 : 0;
                break;
            default:
                break;
            }
        });
        if (!ran)
        {
            Sender::Lab::CloseChatIfOpen();
            Report(aTry, star, "Not done: couldn't reach the game window", true);
            return;
        }
        std::string what = star + "; game window Unicode: " + (facts->Unicode ? "yes" : "no");
        if (aTry == ETry::UniChar)
            what += "; UNICODE_NOCHAR returned " + std::to_string(facts->R1) + ", U+2605 returned " + std::to_string(facts->R2);
        else if (aTry == ETry::ImeChar) what += "; returned " + std::to_string(facts->R1);
        else what += facts->R1 ? "; posted" : "; PostMessageW failed";
        Report(aTry, what, kLeftOpen, false);
    }

    // E2 (aTry is the way), E4 and E5 (PasteText with aText): pastes whatever the owner copied.
    void RunPaste(ETry aTry, ETry aWay, const std::string& aTextCode, const std::string& aTextUtf8)
    {
        const Clip clip = ReadClip();
        std::string what = "with " + WayText(aWay) + "; the clipboard holds " +
                           (clip.Opened ? CharLab::Describe(clip.Text, clip.HasText) : std::string("(couldn't be read)"));
        if (aTry == ETry::PasteText && !clip.TooBig && !(clip.HasText && CharLab::Holds(clip.Text, aTextUtf8)))
        {
            Report(aTry, aTextCode + " " + what, "Not done: copy the " + aTextCode + " text first (its Copy button)", true);
            return;
        }
        if (aTry == ETry::PasteText) what = aTextCode + " " + what;
        if (!clip.HasText)
        {
            Report(aTry, what, clip.TooBig ? "Not done: the clipboard's text is too big" : "Not done: copy the E2 text from Notepad first", true);
            return;
        }
        if (!Open(aTry, what) || !StillOpen(aTry, what)) return;
        auto facts = std::make_shared<WindowFacts>();
        const std::string why = DoPaste(aWay, facts);
        if (!why.empty())
        {
            Sender::Lab::CloseChatIfOpen();
            Report(aTry, what + FailText(aWay, *facts), "Not done: " + why, true);
            return;
        }
        Report(aTry, what + StateText(aWay, *facts), kLeftOpen, false);
    }

    // E3: paste, then change the clipboard at once; which text shows says when the game reads it.
    void RunChange(ETry aWay)
    {
        const ETry t = ETry::PasteChange;
        const std::string what = "with " + WayText(aWay);
        const Clip clip = ReadClip();
        if (!clip.Opened)
        {
            Report(t, what, "Not done: the clipboard couldn't be opened", true);
            return;
        }
        std::string others;
        if (!CharLab::OnlyText(clip.Formats, others))
        {
            Report(t, what, "Not done: the clipboard holds more than text (" + others + "), which E3 couldn't put back. Copy the E2 text from Notepad", true);
            return;
        }
        if (!clip.HasText || clip.Text.empty())
        {
            Report(t, what, clip.TooBig ? "Not done: the clipboard's text is too big to keep" : "Not done: copy the E2 text from Notepad first", true);
            return;
        }
        OwnerWindow owner;
        if (!owner.Hwnd)
        {
            Report(t, what, "Not done: no clipboard owner window", true);
            return;
        }
        if (!Open(t, what)) return;

        // From the paste to the restore: the player's text is always put back, also on a stop.
        struct Restore
        {
            HWND        Owner;
            const Clip& Saved;
            DWORD       OurSeq = 0; // 0: nothing of ours on the clipboard
            std::string Result;
            ~Restore()
            {
                try { Run(); } catch (...) {} // NOLINT(bugprone-empty-catch): a destructor must not throw (out of memory)
            }
            void Run()
            {
                if (OurSeq == 0) return;
                DWORD seq = 0;
                if (GetClipboardSequenceNumber() != OurSeq) Result = "the clipboard changed meanwhile, so it was left as it is";
                else if (WriteClip(Owner, Saved.Text, seq)) Result = "your text is back on the clipboard";
                else
                {
                    Result = "your text could NOT be put back";
                    LogF(LOGL_WARNING, "Char lab E3: the clipboard's text could not be put back.");
                }
                OurSeq = 0;
            }
        } restore{owner.Hwnd, clip};

        auto facts = std::make_shared<WindowFacts>();
        if (!StillOpen(t, what)) return;
        if (GetClipboardSequenceNumber() != clip.Seq)
        {
            Sender::Lab::CloseChatIfOpen();
            Report(t, what, "Not done: the clipboard changed after it was read", true);
            return;
        }
        const std::string why = DoPaste(aWay, facts, false);
        if (!why.empty())
        {
            Sender::Lab::CloseChatIfOpen();
            Report(t, what + FailText(aWay, *facts), "Not done: " + why, true);
            return;
        }
        const auto pasted = std::chrono::steady_clock::now();
        std::string changed;
        if (GetClipboardSequenceNumber() != clip.Seq) changed = "the clipboard changed by itself during the paste, so it wasn't changed";
        else if (!WriteClip(owner.Hwnd, CharLab::ToUtf16(CharLab::kE3After), restore.OurSeq))
            changed = "the clipboard could NOT be changed";
        else
        {
            const auto ms = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - pasted).count();
            changed = std::string("the clipboard was changed to \"") + CharLab::kE3After + "\" " + std::to_string(ms) + " ms after the paste";
        }
        WaitPumping(kE3ReadWaitMs, kE3ReadWaitFrames); // a game that reads it later gets the new text
        if (CharLab::UsesSendInput(aWay)) facts->Send.CtrlUpAfter = (GetAsyncKeyState(VK_CONTROL) & 0x8000) == 0;
        restore.Run();
        owner.Destroy(); // ours no more: nobody waits on it
        Report(t, what + StateText(aWay, *facts) + "; " + changed + "; " + restore.Result,
               "Chat left open, nothing sent: the E2 text in the box means the game read the clipboard at once, \"" +
                   std::string(CharLab::kE3After) + "\" means later. Then press Escape",
               false);
    }

    std::string FailText(ETry aWay, const WindowFacts& f)
    {
        return CharLab::UsesSendInput(aWay) ? StateText(aWay, f) : std::string();
    }

    void RunTry(ETry aTry, ETry aWay, const std::string& aTextCode, const std::string& aTextUtf8)
    {
        switch (aTry)
        {
        case ETry::UniChar:
        case ETry::ImeChar:
        case ETry::PostCharW:   RunMessage(aTry); break;
        case ETry::PasteMsg:
        case ETry::PasteCtrlV:
        case ETry::PasteState:
        case ETry::PasteKeys:
        case ETry::SendOne:
        case ETry::SendFrame:
        case ETry::SendHold:    RunPaste(aTry, aTry, {}, {}); break;
        case ETry::PasteChange: RunChange(aWay); break;
        case ETry::PasteText:   RunPaste(aTry, aWay, aTextCode, aTextUtf8); break;
        }
    }
}

void CharLabRun::Init()
{
    LogF(LOGL_INFO, "Character lab: in this build (%s). Open it on the options page (Advanced options).", CharLab::kMarker);
}

bool CharLabRun::Start(CharLab::ETry aTry, CharLab::ETry aWay, const CharLab::Text* aText, std::string& aError)
{
    if ((aTry == ETry::PasteChange || aTry == ETry::PasteText) && !CharLab::IsWay(aWay))
    {
        aError = "Mark an E2 or E6 way as working first.";
        return false;
    }
    if (aTry == ETry::PasteText && !aText)
    {
        aError = "No text picked.";
        return false;
    }
    if (CharLab::UsesSendInput(aTry) || ((aTry == ETry::PasteChange || aTry == ETry::PasteText) && CharLab::UsesSendInput(aWay)))
    {
        // Ctrl+V must do nothing else (docs/todo.md, step 4's B): not a game key, not Nexus' or an addon's.
        const std::shared_ptr<const GameBinds::Table> table = KeyFiles::Current();
        if (table->Source == GameBinds::ESource::Defaults && KeyFiles::Reading())
        {
            aError = "The key files are still being read. Try again in a moment.";
            return false;
        }
        if (!table->AddonsRead)
            LogF(LOGL_WARNING, "Char lab E6: Nexus' InputBinds.json couldn't be read, so an addon key on Ctrl+V can't be ruled out.");
        Hotkey::Combo ctrlV;
        ctrlV.Key  = 'V';
        ctrlV.Ctrl = true;
        const std::vector<GameBinds::Use> uses = GameBinds::FindGames(*table, ctrlV);
        if (!uses.empty())
        {
            aError = "Ctrl+V is a game key here (" + uses[0].Name + "): free it in the game's Control Options first.";
            return false;
        }
        if (const GameBinds::AddonBind* bind = GameBinds::FindAddon(*table, ctrlV))
        {
            aError = "Ctrl+V is a Nexus or addon key here (" + bind->Identifier + "): free it in Nexus first.";
            return false;
        }
    }
    std::string code = aText ? aText->Code : std::string();
    std::string utf8 = aText ? aText->Utf8 : std::string();
    return Sender::StartLab([aTry, aWay, code = std::move(code), utf8 = std::move(utf8)] { RunTry(aTry, aWay, code, utf8); }, aError);
}

bool CharLabRun::Running() { return Sender::IsBusy(); }

uint64_t CharLabRun::Seq() { return s_Seq.load(); }

std::vector<std::string> CharLabRun::Lines()
{
    std::lock_guard<std::mutex> lock(s_Mutex);
    return s_Lines;
}

std::string CharLabRun::CodePageInfo()
{
    const UINT acp = GetACP();
    std::string s = "This PC's code page: " + std::to_string(acp) + " (OEM " + std::to_string(GetOEMCP()) + "). ";
    s += acp == CP_UTF8 ? "Windows' \"Use Unicode UTF-8\" beta setting is ON." : "Windows' \"Use Unicode UTF-8\" beta setting is off.";
    return s;
}

#endif
