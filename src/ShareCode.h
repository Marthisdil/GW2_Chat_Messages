// SPDX-License-Identifier: LGPL-3.0-only
#pragma once
// Share codes (docs/design.md, "Share codes"): a macro, folder or chain as one line of text to
// paste into Discord: "CHATMSG1:" and then the base64 of its compact export JSON. This file is the
// envelope only (the prefix, the version, base64, the size cap); Exchange makes and reads the JSON
// in it (Exchange::ShareCodeText, FromShareCode).
// A pasted code is an untrusted input (docs/security-review.md). No Nexus or ImGui dependency.
// Tested by tests/ShareCodeTests.cpp.

#include <cstddef>
#include <string>

namespace ShareCode
{
    // The version after "CHATMSG". Raised when the part after the ':' is made another way
    // (compressed, say); a newer addon still reads the older ones. A change to the JSON inside is
    // the saved files' format number instead.
    constexpr int    kVersion      = 1;
    constexpr size_t kMaxCodeBytes = 256 * 1024; // a whole code, checked before it's decoded
    constexpr size_t kDiscordLimit = 2000;       // characters in one Discord message (without Nitro)

    enum class EProblem
    {
        None,
        TooBig,  // over kMaxCodeBytes
        Newer,   // a version above kVersion
        Damaged, // not a complete, correct code: cut off, or characters lost or added
    };

    // Whether aText (spaces and line breaks around it ignored) is meant as a share code: it starts
    // with "CHATMSG" and a digit. It may still be damaged or too new: Decode says.
    bool IsCode(const std::string& aText);

    // "CHATMSG1:" + base64 of aPayload. Empty if the code would be over kMaxCodeBytes.
    std::string Encode(const std::string& aPayload);

    // The bytes in a code. Spaces, tabs and line breaks around and inside it are skipped (a mail
    // program wraps long lines); anything else that isn't strict base64 is EProblem::Damaged:
    // another character, a length that isn't a multiple of 4, wrong or missing '=' padding,
    // unused bits that aren't zero. aPayload is empty unless it returns None.
    EProblem Decode(const std::string& aText, std::string& aPayload);
}
