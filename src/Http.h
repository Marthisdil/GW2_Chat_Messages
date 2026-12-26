// SPDX-License-Identifier: LGPL-3.0-only
#pragma once

// A small blocking HTTP(S) GET built on WinHTTP. Used for GW2 API map names and the macro pack
// library, with addresses built into the addon: never one written in a macro or read from a file.
// Call it from worker threads only, never from the render thread: it can take up to TotalMs.
// Inside, WinHTTP runs asynchronously, because a request that runs synchronously can't be closed
// from outside: that's what lets a download end on time and stop at once (docs/design.md, "Macro
// pack library", "Rules for the window").

#include <cstddef>
#include <functional>
#include <string>

namespace Http
{
    struct Response
    {
        int         Status = 0; // HTTP status, or 0 if the request didn't get that far
        std::string Body;
        std::string Error;      // why it failed, in words the user can read
        bool        Cancelled = false; // Options::Stopped said so (Error is set too)

        bool Ok() const { return Status >= 200 && Status < 300 && Error.empty(); }
    };

    constexpr size_t kDefaultMaxBytes = 512 * 1024;

    struct Options
    {
        int    StepMs    = 3000;  // each step (finding the address, connecting, one read...)
        int    TotalMs   = 30000; // the whole download, redirects included
        size_t MaxBytes  = kDefaultMaxBytes; // a bigger body is refused
        bool   HttpsOnly = false; // refuse an http:// address
        std::function<bool()> Stopped; // asked at least every 50 ms, on the caller's thread; true ends the download
    };

    // aUrl must start with http:// or https://.
    Response Get(const std::string& aUrl, const Options& aOptions = {});
}
