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
        uint32_t          Seq = 0;        // GetClipboardSequenceNumber when it was read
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
        void  Pump();    // handles the window's waiting messages
        void  Destroy();

    private:
        void* m_Hwnd = nullptr;
    };

    // Puts aText on the clipboard, owned by aOwner, with PasteRules' marks. Once the clipboard was
    // emptied, aSeq gets the sequence number after the write, even when the write failed, so the
    // player's text is still put back.
    bool Write(void* aOwner, const std::u16string& aText, uint32_t& aSeq);
    // Puts aSaved back (CanKeep must be true): its text with the same marks, or an empty clipboard.
    bool PutBack(void* aOwner, const Saved& aSaved, uint32_t& aSeq);

    // Empties the clipboard, only while it still holds what Read saw (aSeq, Saved::Seq), checked
    // with the clipboard open so nothing newer can be lost. Only for the player's setting
    // (PasteRules::Decide's Clear): what was on it is gone for good.
    enum class ECleared { Done, Changed, Failed };
    ECleared Clear(void* aOwner, uint32_t aSeq);

    // UTF-8 to UTF-16 (CF_UNICODETEXT). A broken sequence becomes U+FFFD.
    std::u16string FromUtf8(const std::string& aUtf8);
}
