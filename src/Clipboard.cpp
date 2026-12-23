// SPDX-License-Identifier: LGPL-3.0-only
#include "Clipboard.h"

#include <windows.h>

#include <chrono>
#include <cstring>
#include <thread>
#include <vector>

namespace Clipboard
{
    namespace
    {
        constexpr int kOpenTries   = 10; // OpenClipboard: another program may hold it for a moment
        constexpr int kOpenRetryMs = 20;

        bool OpenClip(HWND aOwner)
        {
            for (int i = 0; i < kOpenTries; i++)
            {
                if (OpenClipboard(aOwner)) return true;
                std::this_thread::sleep_for(std::chrono::milliseconds(kOpenRetryMs));
            }
            return false;
        }

        struct Closer
        {
            ~Closer() { CloseClipboard(); }
        };
    }

    Saved Read()
    {
        Saved s;
        if (!OpenClip(nullptr)) return s;
        Closer closer;
        s.Opened = true;
        s.Seq    = GetClipboardSequenceNumber();
        std::vector<PasteRules::Format> formats;
        for (UINT f = EnumClipboardFormats(0); f != 0; f = EnumClipboardFormats(f))
        {
            PasteRules::Format fmt;
            fmt.Id = f;
            if (f >= 0xC000)
            {
                char name[256] = {};
                if (GetClipboardFormatNameA(f, name, static_cast<int>(sizeof(name))) > 0) fmt.Name = name;
            }
            formats.push_back(std::move(fmt));
        }
        s.Kind = PasteRules::Check(formats, s.Others);
        s.Lost = PasteRules::Clearable(formats);
        if (s.Kind != PasteRules::EClip::Text) return s;
        HANDLE h = GetClipboardData(CF_UNICODETEXT);
        if (!h)
        {
            s.Unreadable = true;
            return s;
        }
        s.Seq = GetClipboardSequenceNumber(); // again: a program that makes its text only when it's read may move it
        const SIZE_T bytes = GlobalSize(h);
        const auto* p = static_cast<const char16_t*>(GlobalLock(h));
        if (!p)
        {
            s.Unreadable = true;
            return s;
        }
        const size_t maxUnits = bytes / sizeof(char16_t);
        size_t n = 0;
        while (n < maxUnits && p[n] != 0) n++;
        if (n > PasteRules::kMaxSavedUnits) s.TooBig = true;
        else
        {
            try { s.Text.assign(p, n); }
            catch (...) { s.Unreadable = true; } // out of memory: never leave the clipboard locked
        }
        GlobalUnlock(h);
        return s;
    }

    bool CanKeep(const Saved& aSaved)
    {
        if (!aSaved.Opened) return false;
        if (aSaved.Kind == PasteRules::EClip::Empty) return true;
        return aSaved.Kind == PasteRules::EClip::Text && !aSaved.TooBig && !aSaved.Unreadable;
    }

    uint32_t Sequence() { return GetClipboardSequenceNumber(); }

    Owner::Owner()
        : m_Hwnd(CreateWindowExW(0, L"STATIC", L"", 0, 0, 0, 0, 0, HWND_MESSAGE, nullptr, nullptr, nullptr))
    {
    }

    Owner::~Owner() { Destroy(); }

    bool Owner::Holds(uint32_t aSeq) const
    {
        // In this order: a write after the first check moves the number, which the next caller sees.
        return m_Hwnd && GetClipboardSequenceNumber() == aSeq && GetClipboardOwner() == static_cast<HWND>(m_Hwnd);
    }

    void Owner::Pump()
    {
        if (!m_Hwnd) return;
        MSG m;
        // Sent messages (another program's WM_DESTROYCLIPBOARD) are handled inside PeekMessage.
        while (PeekMessageW(&m, static_cast<HWND>(m_Hwnd), 0, 0, PM_REMOVE)) DispatchMessageW(&m);
    }

    void Owner::Destroy()
    {
        if (m_Hwnd) DestroyWindow(static_cast<HWND>(m_Hwnd));
        m_Hwnd = nullptr;
    }

    EResult Write(void* aOwner, const std::u16string& aText, uint32_t aExpected, uint32_t& aSeq)
    {
        if (!aOwner || !OpenClip(static_cast<HWND>(aOwner))) return EResult::Failed;
        bool emptied = false;
        struct SeqAfter
        {
            const bool& Emptied;
            uint32_t&   Seq;
            ~SeqAfter()
            {
                if (Emptied) Seq = GetClipboardSequenceNumber(); // after CloseClipboard: the closer's block ends first
            }
        } seqAfter{emptied, aSeq};
        {
            Closer closer;
            if (GetClipboardSequenceNumber() != aExpected) return EResult::Changed;
            if (!EmptyClipboard()) return EResult::Failed;
            emptied = true; // NOLINT(clang-analyzer-deadcode.DeadStores): read by seqAfter's destructor
            HGLOBAL g = GlobalAlloc(GMEM_MOVEABLE, (aText.size() + 1) * sizeof(char16_t));
            if (!g) return EResult::Failed;
            auto* p = static_cast<char16_t*>(GlobalLock(g));
            if (!p)
            {
                GlobalFree(g);
                return EResult::Failed;
            }
            if (!aText.empty()) std::memcpy(p, aText.data(), aText.size() * sizeof(char16_t));
            p[aText.size()] = 0;
            GlobalUnlock(g);
            if (!SetClipboardData(CF_UNICODETEXT, g))
            {
                GlobalFree(g);
                return EResult::Failed;
            }
            const char* const kMarks[] = {PasteRules::kExcludeFromMonitors, PasteRules::kNoHistory, PasteRules::kNoCloud};
            for (const char* name : kMarks)
            {
                const UINT f = RegisterClipboardFormatA(name);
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
        return EResult::Done;
    }

    EResult PutBack(void* aOwner, const Saved& aSaved, uint32_t aExpected)
    {
        if (!CanKeep(aSaved)) return EResult::Failed;
        if (aSaved.Kind != PasteRules::EClip::Text) return Clear(aOwner, aExpected); // it was empty
        uint32_t seq = 0; // nothing of ours to guard any more
        return Write(aOwner, aSaved.Text, aExpected, seq);
    }

    EResult Clear(void* aOwner, uint32_t aExpected)
    {
        if (!aOwner || !OpenClip(static_cast<HWND>(aOwner))) return EResult::Failed;
        Closer closer;
        if (GetClipboardSequenceNumber() != aExpected) return EResult::Changed;
        return EmptyClipboard() ? EResult::Done : EResult::Failed;
    }

    std::u16string FromUtf8(const std::string& aUtf8)
    {
        if (aUtf8.empty()) return {};
        const int n = MultiByteToWideChar(CP_UTF8, 0, aUtf8.data(), static_cast<int>(aUtf8.size()), nullptr, 0);
        if (n <= 0) return {};
        std::u16string out(static_cast<size_t>(n), u'\0');
        MultiByteToWideChar(CP_UTF8, 0, aUtf8.data(), static_cast<int>(aUtf8.size()), reinterpret_cast<wchar_t*>(out.data()), n);
        return out;
    }
}
