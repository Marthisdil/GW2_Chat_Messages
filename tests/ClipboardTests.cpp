// SPDX-License-Identifier: LGPL-3.0-only
// Standalone tests for src/Clipboard.cpp on a real Windows clipboard, but never the one of the
// person running them: a window station of our own has its own clipboard. If the tests can't get
// one, they're skipped (and say so) rather than touch the real one. They're skipped on a locked PC
// too: Windows then refuses every OpenClipboard, on any window station.

#include <windows.h>

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include <thread>

#include "Clipboard.h"
#include "TestCheck.h"

#pragma comment(lib, "user32.lib")

using Clipboard::EResult;
using PasteRules::EClip;

namespace
{
    // What another program would do: empties the clipboard and puts aText on it (nothing for "").
    void OtherCopies(HWND aOther, const std::u16string& aText)
    {
        CHECK(OpenClipboard(aOther));
        EmptyClipboard();
        if (!aText.empty())
        {
            const size_t bytes = (aText.size() + 1) * sizeof(char16_t);
            HGLOBAL g = GlobalAlloc(GMEM_MOVEABLE, bytes);
            void* p = g ? GlobalLock(g) : nullptr;
            CHECK(p != nullptr);
            if (p)
            {
                std::memcpy(p, aText.c_str(), bytes);
                GlobalUnlock(g);
                SetClipboardData(CF_UNICODETEXT, g);
            }
        }
        CloseClipboard();
    }

    // The way a paste goes when nothing disturbs it.
    void TestRoundTrip(HWND aOther)
    {
        for (const std::u16string& mine : {std::u16string(u"my own text"), std::u16string()})
        {
            OtherCopies(aOther, mine);
            const Clipboard::Saved saved = Clipboard::Read();
            CHECK(Clipboard::CanKeep(saved));
            CHECK(saved.Kind == (mine.empty() ? EClip::Empty : EClip::Text) && saved.Text == mine);
            CHECK(saved.Seq == GetClipboardSequenceNumber()); // reading changes nothing
            Clipboard::Owner owner;
            uint32_t ours = 0;
            CHECK(Clipboard::Write(owner.Hwnd(), u"\u2605 line", saved.Seq, ours) == EResult::Done);
            CHECK(ours != 0 && ours == GetClipboardSequenceNumber());
            CHECK(Clipboard::Read().Text == u"\u2605 line");
            CHECK(owner.Holds(ours)); // the game reading it changes nothing
            CHECK(Clipboard::PutBack(owner.Hwnd(), saved, ours) == EResult::Done);
            const Clipboard::Saved after = Clipboard::Read();
            CHECK(after.Kind == saved.Kind && after.Text == mine);
        }
    }

    // SEC-079: something copied since the clipboard was looked at is never emptied.
    void TestNewerCopyKept(HWND aOther)
    {
        Clipboard::Owner owner;
        OtherCopies(aOther, u"old");
        const Clipboard::Saved saved = Clipboard::Read();
        OtherCopies(aOther, u"new"); // between the read and our write
        uint32_t ours = 0;
        CHECK(Clipboard::Write(owner.Hwnd(), u"line", saved.Seq, ours) == EResult::Changed);
        CHECK(ours == 0); // nothing of ours on it, so nothing is put back
        CHECK(Clipboard::Read().Text == u"new");
        CHECK(Clipboard::Clear(owner.Hwnd(), saved.Seq) == EResult::Changed);
        CHECK(Clipboard::Read().Text == u"new");

        for (const std::u16string& before : {std::u16string(u"old"), std::u16string()})
        {
            OtherCopies(aOther, before);
            const Clipboard::Saved kept = Clipboard::Read();
            CHECK(Clipboard::Write(owner.Hwnd(), u"line", kept.Seq, ours) == EResult::Done);
            OtherCopies(aOther, u"newer"); // between the paste and the put-back
            CHECK(Clipboard::PutBack(owner.Hwnd(), kept, ours) == EResult::Changed);
            CHECK(Clipboard::Read().Text == u"newer");
        }
    }

    // SEC-080: a program that wrote right after our write closed the clipboard, before its number
    // was read: the number is that program's, so only the owner tells them apart.
    void TestHolds(HWND aOther)
    {
        Clipboard::Owner owner;
        uint32_t ours = 0;
        CHECK(Clipboard::Write(owner.Hwnd(), u"line", GetClipboardSequenceNumber(), ours) == EResult::Done);
        CHECK(owner.Holds(ours));
        OtherCopies(aOther, u"theirs");
        CHECK(!owner.Holds(ours));
        CHECK(!owner.Holds(GetClipboardSequenceNumber()));
        OtherCopies(nullptr, u"theirs"); // a program without a window: the clipboard has no owner
        CHECK(!owner.Holds(GetClipboardSequenceNumber()));
        owner.Destroy();
        CHECK(!owner.Holds(GetClipboardSequenceNumber())); // no window of ours is not "no owner"
    }

    void TestClear(HWND aOther)
    {
        Clipboard::Owner owner;
        OtherCopies(aOther, u"gone");
        CHECK(Clipboard::Clear(owner.Hwnd(), GetClipboardSequenceNumber()) == EResult::Done);
        CHECK(Clipboard::Read().Kind == EClip::Empty);
    }

    bool OnTheRealStation()
    {
        wchar_t name[128] = {};
        DWORD need = 0;
        return !GetUserObjectInformationW(GetProcessWindowStation(), UOI_NAME, name, sizeof(name), &need) ||
               _wcsicmp(name, L"WinSta0") == 0; // the one with the screen, the keyboard and the user's clipboard
    }
}

void RunClipboardTests()
{
    // The station below is shared by everything that asks for one in the same Windows logon: two
    // test runs at once (two worktrees) take turns, or each would see the other's copies.
    struct Turn
    {
        HANDLE Mutex = CreateMutexW(nullptr, FALSE, L"Local\\GW2ChatMessagesClipboardTests");
        bool   Mine  = false;
        Turn()
        {
            const DWORD r = Mutex ? WaitForSingleObject(Mutex, 60000) : WAIT_FAILED;
            Mine = r == WAIT_OBJECT_0 || r == WAIT_ABANDONED; // abandoned: the other run crashed
        }
        ~Turn()
        {
            if (Mine) ReleaseMutex(Mutex);
            if (Mutex) CloseHandle(Mutex);
        }
    } turn;
    CHECK(turn.Mine);
    if (!turn.Mine) return;
    const HWINSTA before = GetProcessWindowStation();
    const HWINSTA station = CreateWindowStationW(nullptr, 0, WINSTA_ALL_ACCESS, nullptr);
    if (!station || !SetProcessWindowStation(station) || OnTheRealStation())
    {
        SetProcessWindowStation(before);
        if (station) CloseWindowStation(station);
        std::printf("Clipboard tests SKIPPED: no window station of our own.\n");
        return;
    }
    // On its own thread: only a thread without windows can change its desktop.
    std::thread([] {
        const HDESK desk = CreateDesktopW(L"ChatMessagesTests", nullptr, nullptr, 0, GENERIC_ALL, nullptr);
        HWND other = nullptr;
        if (desk && SetThreadDesktop(desk))
            other = CreateWindowExW(0, L"STATIC", L"", 0, 0, 0, 0, 0, HWND_MESSAGE, nullptr, nullptr, nullptr);
        CHECK(other != nullptr);
        if (!other) return;
        if (!OpenClipboard(other) && GetLastError() == ERROR_ACCESS_DENIED)
        {
            std::printf("Clipboard tests SKIPPED: Windows refuses the clipboard (is the PC locked?).\n");
            DestroyWindow(other);
            return;
        }
        CloseClipboard();
        TestRoundTrip(other);
        TestNewerCopyKept(other);
        TestHolds(other);
        TestClear(other);
        DestroyWindow(other);
    }).join();
    SetProcessWindowStation(before);
    CloseWindowStation(station);
}
