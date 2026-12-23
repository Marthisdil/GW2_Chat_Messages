// SPDX-License-Identifier: LGPL-3.0-only
#pragma once

// The Windows clipboard for the paste path (PasteRules.h, docs/design.md, "Pasting characters the
// code page lacks"): the player's text read and put back, ours written with the marks that keep it
// out of clipboard history and the cloud clipboard. Sender thread only (never the render thread:
// another program can hold the clipboard open). windows.h only in Clipboard.cpp.

#include <cstdint>
#include <string>

#include "PasteRules.h"

namespace Clipboard
{
    // What the clipboard held before a paste, kept to be put back.
    struct Saved
    {
        bool              Opened = false; // false: it couldn't be opened (another program holds it)
        PasteRules::EClip Kind   = PasteRules::EClip::Empty;
        std::string       Others;         // Kind Other: the formats that aren't text (for the log)
        PasteRules::ELost Lost = PasteRules::ELost::None; // Kind Other: what clearing it would lose
        bool              TooBig = false; // Kind Text: over PasteRules::kMaxSavedUnits, not kept
        bool              Unreadable = false; // Kind Text: its text couldn't be read
        std::u16string    Text;           // Kind Text: the text
        uint32_t          Seq = 0;        // GetClipboardSequenceNumber once it was read
    };
    // Reads the clipboard, changing nothing.
    Saved Read();
    // Whether Saved can be put back whole: Opened, and Empty or readable Text that isn't too big.
    bool CanKeep(const Saved& aSaved);

    uint32_t Sequence(); // GetClipboardSequenceNumber

    // The clipboard's owner while our text is on it: a message-only window of our own on the
    // calling thread, so the game's window never owns our text. Another program that empties the
    // clipboard sends it a message and waits for the answer, so the thread calls Pump() while it
    // waits. Destroyed as soon as the player's text is back.
    class Owner
    {
    public:
        Owner();
        ~Owner();
        Owner(const Owner&) = delete;
        Owner& operator=(const Owner&) = delete;
        void* Hwnd() const { return m_Hwnd; }
        // Whether our text is still what's on the clipboard: aSeq is Write's, and we own it. The
        // number alone isn't enough (SEC-080): Write can only read it after closing the clipboard
        // (closing moves it), and a program writing right then would have its number taken for ours.
        bool  Holds(uint32_t aSeq) const;
        void  Pump();    // handles the window's waiting messages
        void  Destroy();

    private:
        void* m_Hwnd = nullptr;
    };

    // Everything below empties the clipboard, so each takes the sequence number of what the caller
    // knows is on it (aExpected) and compares it once the clipboard is open, when no other program
    // can write any more. Changed: something newer is on it and was left alone (SEC-079).
    enum class EResult { Done, Changed, Failed };

    // Puts aText on the clipboard, owned by aOwner, with PasteRules' marks. Once the clipboard was
    // emptied, aSeq gets the sequence number after the write, even when the write failed, so the
    // player's text is still put back; until then aSeq isn't touched.
    EResult Write(void* aOwner, const std::u16string& aText, uint32_t aExpected, uint32_t& aSeq);
    // Puts aSaved back over our own text (aExpected: Write's aSeq; CanKeep must be true): its text
    // with the same marks, or an empty clipboard.
    EResult PutBack(void* aOwner, const Saved& aSaved, uint32_t aExpected);
    // Empties the clipboard. For the player's setting (PasteRules::Decide's Clear; aExpected:
    // Saved::Seq) what was on it is gone for good.
    EResult Clear(void* aOwner, uint32_t aExpected);

    // UTF-8 to UTF-16 (CF_UNICODETEXT). A broken sequence becomes U+FFFD.
    std::u16string FromUtf8(const std::string& aUtf8);
}
