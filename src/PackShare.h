// SPDX-License-Identifier: LGPL-3.0-only
#pragma once

// "Share to the pack library..." (docs/design.md, "Sharing a pack"): what the player typed about a pack,
// turned into the address of the macro pack library's form on GitHub with those fields filled in. The pack
// itself never goes into the address: it's pasted as a share code, or dragged in as a file. The player
// checks the form there and presses Submit: the addon submits nothing.
//
// Made like a report's address (src/ReportForm.h), with the same caps: one built-in address, only the
// fields listed here, every value percent-encoded, and IsFormAddress checks the result again before it's
// opened (Storage::OpenPackShare). No Nexus or ImGui dependency. Tested by tests/PackShareTests.cpp.

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace PackShare
{
    constexpr const char* kFormUrl =
        "https://github.com/Marthisdil/GW2_Chat_Messages_Macro_Packs/issues/new?template=share-a-pack.yml";

    // The longest code the window offers to paste. GitHub takes 65,536 characters for an issue, with the
    // form's other texts. Tried 2026-12-28: a code of 59,981 characters arrived whole.
    constexpr size_t kMaxPasteCode = 60000;
    constexpr size_t kMaxFile      = 1024 * 1024; // the library's limit for a file, in bytes

    // The library's limits (scripts/packlib.py in its repository), in characters as Python counts them.
    constexpr size_t kMinName = 3, kMaxName = 60, kMaxDescription = 300, kMaxTags = 15, kMaxTag = 30, kMaxAuthor = 60;

    // settings.json: the name to credit, a string. Read it back through Clean and CutTo(kMaxAuthor).
    constexpr const char* kCreditSetting = "pack_credit";

    struct Form
    {
        std::string Name, Description, Tags, Author; // as typed; any of them may be empty
        std::string UpdateOf;                        // the id of the pack this is a new version of, or ""
    };

    // In the order in which they go into the address, the most important first.
    enum class EField : uint8_t { UpdateOf, Name, Author, Description, Tags };
    constexpr EField kFields[] = {EField::UpdateOf, EField::Name, EField::Author, EField::Description, EField::Tags};
    const char*        FieldName(EField aField); // translated (TR)
    const std::string& TextOf(const Form& aForm, EField aField);

    // One line, its white space joined, without characters nobody sees: PackMark::CleanText, and without
    // the zero-width joiner, which the library refuses too.
    std::string Clean(const std::string& aText);
    size_t      CharsIn(const std::string& aUtf8); // code points
    std::string CutTo(const std::string& aUtf8, size_t aMaxChars);

    // Why the library would refuse the field, translated; "" when it wouldn't, or when it's empty (GitHub
    // asks for the ones it needs).
    std::string ProblemWith(const Form& aForm, EField aField);

    struct Page
    {
        std::string         Url;     // always within both caps, and always IsFormAddress
        std::vector<EField> LeftOut; // whole fields that didn't fit: the player copies them
    };
    Page Build(const Form& aForm);

    // Exactly what Build makes: kFormUrl, then "&id=value" with known ids, each once, and nothing in a
    // value but unreserved characters and %XX (no control character).
    bool IsFormAddress(const std::string& aUrl);
}
