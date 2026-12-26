// SPDX-License-Identifier: LGPL-3.0-only
#include "Http.h"

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <winhttp.h>

#include <algorithm>
#include <chrono>
#include <cstddef>
#include <iterator>
#include <memory>

#include "Localization.h"
#include "Version.h"

namespace
{
    std::wstring Widen(const std::string& aStr)
    {
        if (aStr.empty()) return {};
        const int len = MultiByteToWideChar(CP_UTF8, 0, aStr.data(), static_cast<int>(aStr.size()), nullptr, 0);
        std::wstring out(static_cast<size_t>(len), L'\0');
        MultiByteToWideChar(CP_UTF8, 0, aStr.data(), static_cast<int>(aStr.size()), out.data(), len);
        return out;
    }

    using Clock = std::chrono::steady_clock;

    constexpr DWORD kSliceMs   = 50;   // how often Stopped is asked
    constexpr DWORD kClosingMs = 5000; // how long a closed request may take to say its last word
    constexpr DWORD kReadBytes = 16 * 1024;

    // Closes a session or connection handle when it goes out of scope. They have no callback.
    struct Handle
    {
        HINTERNET H = nullptr;
        ~Handle() { if (H) WinHttpCloseHandle(H); }
    };

    // What the callback and Get share. WinHTTP's threads write to it until the request's last
    // callback (HANDLE_CLOSING), so it's on the heap and only freed after that one.
    struct Context
    {
        HANDLE Step   = CreateEventW(nullptr, FALSE, FALSE, nullptr); // a step ended (Error, Size)
        HANDLE Closed = CreateEventW(nullptr, TRUE, FALSE, nullptr);  // the last callback came
        DWORD  Error  = 0; // of the step that ended; 0: it worked
        DWORD  Size   = 0; // bytes available, or read
        char   Buffer[kReadBytes] = {};

        Context() = default;
        Context(const Context&) = delete;
        Context& operator=(const Context&) = delete;
        ~Context()
        {
            if (Step) CloseHandle(Step);
            if (Closed) CloseHandle(Closed);
        }
    };

    // Runs on WinHTTP's threads, or inside one of our own calls. Get reads Error and Size only
    // after waiting for Step, and starts the next step after that: never both at once.
    void CALLBACK OnStatus(HINTERNET, DWORD_PTR aContext, DWORD aStatus, LPVOID aInfo, DWORD aLength)
    {
        Context* c = reinterpret_cast<Context*>(aContext);
        if (!c) return;
        switch (aStatus)
        {
        case WINHTTP_CALLBACK_STATUS_SENDREQUEST_COMPLETE:
        case WINHTTP_CALLBACK_STATUS_HEADERS_AVAILABLE:
            c->Error = 0;
            break;
        case WINHTTP_CALLBACK_STATUS_DATA_AVAILABLE:
            c->Error = 0;
            c->Size = *static_cast<const DWORD*>(aInfo);
            break;
        case WINHTTP_CALLBACK_STATUS_READ_COMPLETE:
            c->Error = 0;
            c->Size = aLength;
            break;
        case WINHTTP_CALLBACK_STATUS_REQUEST_ERROR:
            c->Error = static_cast<const WINHTTP_ASYNC_RESULT*>(aInfo)->dwError;
            if (c->Error == 0) c->Error = ERROR_WINHTTP_INTERNAL_ERROR;
            break;
        case WINHTTP_CALLBACK_STATUS_HANDLE_CLOSING:
            // Nothing may follow: Get frees the context, and the DLL may be unloaded. In a Release
            // build this is a jump into Windows, so not even a return of ours runs after it.
            SetEvent(c->Closed);
            return;
        default:
            return;
        }
        SetEvent(c->Step);
    }

    // A request with its context. Closing it is what stops a step that's under way.
    class Request
    {
    public:
        Request() : m_Context(std::make_unique<Context>()) {}
        Request(const Request&) = delete;
        Request& operator=(const Request&) = delete;

        bool Open(HINTERNET aConnect, const wchar_t* aTarget, DWORD aFlags)
        {
            if (!m_Context->Step || !m_Context->Closed) return false;
            H = WinHttpOpenRequest(aConnect, L"GET", aTarget, nullptr, WINHTTP_NO_REFERER,
                                   WINHTTP_DEFAULT_ACCEPT_TYPES, aFlags);
            if (!H) return false;
            // The context first: without one, HANDLE_CLOSING never comes.
            DWORD_PTR context = reinterpret_cast<DWORD_PTR>(m_Context.get());
            if (!WinHttpSetOption(H, WINHTTP_OPTION_CONTEXT_VALUE, &context, sizeof(context))) return false;
            constexpr DWORD kWanted = WINHTTP_CALLBACK_FLAG_ALL_COMPLETIONS | WINHTTP_CALLBACK_FLAG_HANDLES;
            m_Called = WinHttpSetStatusCallback(H, OnStatus, kWanted, 0) != WINHTTP_INVALID_STATUS_CALLBACK;
            return m_Called;
        }

        ~Request()
        {
            if (!H) return;
            WinHttpCloseHandle(H);
            if (!m_Called || WaitForSingleObject(m_Context->Closed, kClosingMs) == WAIT_OBJECT_0) return;
            // It may still call back: keep this DLL loaded and the context where it is, for good.
            HMODULE self = nullptr;
            GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_PIN | GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS,
                               reinterpret_cast<LPCWSTR>(&OnStatus), &self);
            m_Context.release(); // NOLINT(bugprone-unused-return-value): never freed, on purpose
        }

        Context& Shared() { return *m_Context; }

        HINTERNET H = nullptr;

    private:
        std::unique_ptr<Context> m_Context;
        bool m_Called = false; // the callback is set, so HANDLE_CLOSING comes
    };

    std::string Failed(const char* aWhat, DWORD aError)
    {
        if (aError == ERROR_WINHTTP_TIMEOUT) return TR("the address didn't answer in time.");
        if (aError == ERROR_WINHTTP_NAME_NOT_RESOLVED) return TR("the address couldn't be found (no internet?).");
        if (aError == ERROR_WINHTTP_CANNOT_CONNECT) return TR("couldn't connect to the address.");
        if (aError == ERROR_WINHTTP_SECURE_FAILURE) return TR("the secure connection failed.");
        return Localization::Fmt(TR("%s failed (error %lu)."), aWhat, static_cast<unsigned long>(aError));
    }
}

Http::Response Http::Get(const std::string& aUrl, const Options& aOptions)
{
    Http::Response r;
    const Clock::time_point deadline = Clock::now() + std::chrono::milliseconds(aOptions.TotalMs);
    const std::wstring url = Widen(aUrl);

    URL_COMPONENTS parts{};
    parts.dwStructSize = sizeof(parts);
    wchar_t host[256] = {};
    wchar_t path[2048] = {};
    wchar_t extra[2048] = {};
    parts.lpszHostName = host;
    parts.dwHostNameLength = static_cast<DWORD>(std::size(host));
    parts.lpszUrlPath = path;
    parts.dwUrlPathLength = static_cast<DWORD>(std::size(path));
    parts.lpszExtraInfo = extra;
    parts.dwExtraInfoLength = static_cast<DWORD>(std::size(extra));
    if (url.empty() || !WinHttpCrackUrl(url.c_str(), static_cast<DWORD>(url.size()), 0, &parts) ||
        (parts.nScheme != INTERNET_SCHEME_HTTPS && (aOptions.HttpsOnly || parts.nScheme != INTERNET_SCHEME_HTTP)))
    {
        r.Error = TR("that isn't a valid web address.");
        return r;
    }

    const auto stopped = [&]
    {
        if (!aOptions.Stopped || !aOptions.Stopped()) return false;
        r.Cancelled = true;
        r.Error = TR("the download was stopped.");
        return true;
    };
    if (stopped()) return r;

    const std::wstring agent = Widen(std::string("GW2-Chat-Messages/") + CHATMSG_VER_TEXT + " (Nexus addon)");
    Handle session{WinHttpOpen(agent.c_str(), WINHTTP_ACCESS_TYPE_DEFAULT_PROXY, WINHTTP_NO_PROXY_NAME,
                               WINHTTP_NO_PROXY_BYPASS, WINHTTP_FLAG_ASYNC)};
    if (!session.H) { r.Error = Failed(TR("Starting the download"), GetLastError()); return r; }
    WinHttpSetTimeouts(session.H, aOptions.StepMs, aOptions.StepMs, aOptions.StepMs, aOptions.StepMs);
    DWORD redirects = WINHTTP_OPTION_REDIRECT_POLICY_DISALLOW_HTTPS_TO_HTTP;
    WinHttpSetOption(session.H, WINHTTP_OPTION_REDIRECT_POLICY, &redirects, sizeof(redirects));

    Handle connect{WinHttpConnect(session.H, host, parts.nPort, 0)};
    if (!connect.H) { r.Error = Failed("Connecting", GetLastError()); return r; }

    const std::wstring target = std::wstring(path) + extra;
    Request req; // after the other two: it's closed before them, and closing waits for its last callback
    if (!req.Open(connect.H, target.c_str(), parts.nScheme == INTERNET_SCHEME_HTTPS ? WINHTTP_FLAG_SECURE : 0))
    {
        r.Error = Failed(TR("Opening the request"), GetLastError());
        return r;
    }
    Context& shared = req.Shared();

    // Waits for the step just started (aStarted: its call's answer). False: r says why it's over.
    const auto step = [&](BOOL aStarted, const char* aWhat)
    {
        if (!aStarted) { r.Error = Failed(aWhat, GetLastError()); return false; }
        for (;;)
        {
            const auto left = std::chrono::duration_cast<std::chrono::milliseconds>(deadline - Clock::now()).count();
            const DWORD slice = static_cast<DWORD>(std::clamp<long long>(left, 0, kSliceMs));
            const DWORD waited = WaitForSingleObject(shared.Step, slice);
            if (stopped()) return false;
            // The time is up also when every step comes in time, only never the last one.
            if (left <= 0) { r.Error = Failed(aWhat, ERROR_WINHTTP_TIMEOUT); return false; }
            if (waited == WAIT_TIMEOUT) continue;
            if (waited != WAIT_OBJECT_0) { r.Error = Failed(aWhat, GetLastError()); return false; }
            if (shared.Error != 0) { r.Error = Failed(aWhat, shared.Error); return false; }
            return true;
        }
    };

    if (!step(WinHttpSendRequest(req.H, WINHTTP_NO_ADDITIONAL_HEADERS, 0, WINHTTP_NO_REQUEST_DATA, 0, 0,
                                 reinterpret_cast<DWORD_PTR>(&shared)), TR("The request")) ||
        !step(WinHttpReceiveResponse(req.H, nullptr), TR("The request")))
        return r;

    DWORD status = 0, size = sizeof(status);
    WinHttpQueryHeaders(req.H, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER, WINHTTP_HEADER_NAME_BY_INDEX,
                        &status, &size, WINHTTP_NO_HEADER_INDEX);
    r.Status = static_cast<int>(status);

    for (;;)
    {
        if (!step(WinHttpQueryDataAvailable(req.H, nullptr), TR("Reading the answer"))) return r;
        if (shared.Size == 0) break;
        if (r.Body.size() + shared.Size > aOptions.MaxBytes) { r.Error = TR("the answer is too big."); return r; }
        const DWORD want = std::min(shared.Size, kReadBytes);
        if (!step(WinHttpReadData(req.H, shared.Buffer, want, nullptr), TR("Reading the answer"))) return r;
        if (shared.Size == 0) break;
        r.Body.append(shared.Buffer, std::min(shared.Size, kReadBytes));
    }
    if (r.Status < 200 || r.Status >= 300) r.Error = Localization::Fmt(TR("the address answered with HTTP %d."), r.Status);
    return r;
}
