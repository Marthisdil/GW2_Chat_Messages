// SPDX-License-Identifier: LGPL-3.0-only
// The licence notices built into the DLL (docs/design.md, "Licence notices in the DLL"): the files
// are there, embedded by the .rc, short plain lines the window can draw, and they name everything
// from outside that's compiled in.

#include <fstream>
#include <iterator>
#include <string>

#include "TestCheck.h"

namespace
{
    std::string ReadAll(const char* aPath)
    {
        std::ifstream in(aPath, std::ios::binary);
        return std::string(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>());
    }

    bool Has(const std::string& aText, const std::string& aPart) { return aText.find(aPart) != std::string::npos; }
}

void RunLicencesTests()
{
    struct File { const char* Path; const char* InRc; };
    const File files[] = {{"THIRD-PARTY-NOTICES.txt", "IDR_NOTICES       LICENCE \"..\\\\THIRD-PARTY-NOTICES.txt\""},
                          {"resources/fonts/LICENSE-JuliaMono.txt",
                           "IDR_OFL_JULIAMONO LICENCE \"..\\\\resources\\\\fonts\\\\LICENSE-JuliaMono.txt\""},
                          {"resources/fonts/LICENSE-MPLUS1p.txt",
                           "IDR_OFL_MPLUS1P   LICENCE \"..\\\\resources\\\\fonts\\\\LICENSE-MPLUS1p.txt\""}};
    const std::string rc = ReadAll("src/GW2_Chat_Messages.rc");
    for (const File& f : files)
    {
        const std::string text = ReadAll(f.Path);
        CHECK(text.size() > 1000);
        CHECK(Has(rc, f.InRc));
        size_t line = 0, longest = 0;
        bool plain = true; // ASCII: every Nexus font draws it
        for (const char c : text)
        {
            const unsigned char u = static_cast<unsigned char>(c);
            if (c == '\n') { line = 0; continue; }
            if (c == '\r') continue;
            if (u < 0x20 || u > 0x7E) plain = false;
            if (++line > longest) longest = line;
        }
        CHECK(plain);
        CHECK(longest <= 110); // the window doesn't wrap them
    }

    // Every submodule's address is in the notices.
    const std::string notices = ReadAll("THIRD-PARTY-NOTICES.txt");
    const std::string modules = ReadAll(".gitmodules");
    size_t found = 0;
    for (size_t at = modules.find("url = "); at != std::string::npos; at = modules.find("url = ", at + 1))
    {
        const size_t begin = at + 6;
        std::string url = modules.substr(begin, modules.find_first_of("\r\n", begin) - begin);
        if (url.size() > 4 && url.compare(url.size() - 4, 4, ".git") == 0) url.resize(url.size() - 4);
        found++;
        CHECK(Has(notices, url));
    }
    CHECK(found == 4);
    CHECK(Has(notices, "Permission is hereby granted, free of charge"));
    CHECK(Has(notices, "JuliaMono") && Has(notices, "M PLUS 1p"));
    CHECK(Has(ReadAll("resources/fonts/LICENSE-JuliaMono.txt"), "SIL OPEN FONT LICENSE Version 1.1"));
    CHECK(Has(ReadAll("resources/fonts/LICENSE-MPLUS1p.txt"), "SIL OPEN FONT LICENSE Version 1.1"));
}
