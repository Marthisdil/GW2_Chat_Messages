// SPDX-License-Identifier: LGPL-3.0-only
#include "FakeNexus.h"

#include <windows.h>
#include <mmsystem.h>
#include <shellapi.h>
#include <shlobj.h>
#include <winhttp.h>

#include <algorithm>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <iterator>
#include <map>
#include <mutex>
#include <stdexcept>
#include <vector>

#include "Mumble.h"
#include "Nexus.h"
#include "Renderer.h"

namespace
{
    FakeNexus::Options s_Options;
    std::string        s_Home; // for the API, which wants char*
    std::wstring       s_Documents;
    bool               s_ChatBound = true;
    bool               s_Opens     = false;
    HMODULE            s_Dll = nullptr;
    AddonDefinition_t* s_Def = nullptr;
    AddonAPI_t         s_Api{};
    NexusLinkData_t    s_Link{};
    Mumble::Data       s_Mumble{};
    Mumble::Identity   s_Identity{};

    GUI_RENDER                                s_Render = nullptr, s_OptionsRender = nullptr, s_MenuRender = nullptr;
    std::vector<WNDPROC_CALLBACK>             s_Hooks;
    std::map<std::string, INPUTBINDS_PROCESS> s_Binds;
    std::map<std::string, Texture_t>          s_Textures;

    // --- Fonts -----------------------------------------------------------------------------------

    struct Font
    {
        std::string  Id;
        std::string  Data; // the file: ImGui reads it at every build
        float        Size = 0.0f;
        ImFontConfig Config;
        FONTS_RECEIVECALLBACK Receive = nullptr; // the addon's own fonts
        ImFont*      Built = nullptr;
    };
    std::vector<Font> s_Fonts;
    std::string       s_Texts; // everything the addon gave Nexus to show: its characters are built too
    bool              s_FontsDirty = true;
    std::string       s_Clipboard; // ours: never the PC's

    // Nexus' font sizes at the game's normal interface size, and its default font's.
    constexpr float kDefault = 15.0f, kNormal = 18.0f, kBig = 24.0f, kUi = 16.0f, kCaption = 26.0f, kTitle = 50.0f;

    const Font* FindFont(const char* aId)
    {
        for (const Font& f : s_Fonts)
            if (f.Id == aId) return &f;
        return nullptr;
    }

    void BuildFonts()
    {
        s_FontsDirty = false;
        for (const Font& f : s_Fonts)
            if (f.Receive) f.Receive(f.Id.c_str(), nullptr); // as Nexus does before a rebuild
        ImFontAtlas& atlas = *ImGui::GetIO().Fonts;
        atlas.Clear();
        static ImVector<ImWchar> s_Ranges; // the atlas keeps a pointer to it
        s_Ranges.clear();
        const ImWchar extended[] = {0x0100, 0x024F, 0};
        ImFontGlyphRangesBuilder builder;
        builder.AddRanges(atlas.GetGlyphRangesDefault());
        builder.AddRanges(extended);
        builder.AddText(s_Texts.c_str());
        builder.BuildRanges(&s_Ranges);
        for (Font& f : s_Fonts)
        {
            ImFontConfig config = f.Config;
            config.FontDataOwnedByAtlas = false;
            f.Built = atlas.AddFontFromMemoryTTF(f.Data.data(), static_cast<int>(f.Data.size()), f.Size, &config, s_Ranges.Data);
        }
        if (!atlas.Build()) throw std::runtime_error("The fonts couldn't be built");
        Renderer::FontsChanged();
        for (const Font& f : s_Fonts)
            if (f.Receive) f.Receive(f.Id.c_str(), f.Built);
        ImGui::GetIO().FontDefault = FindFont("default")->Built;
        s_Link.Font    = FindFont("normal")->Built;
        s_Link.FontBig = FindFont("big")->Built;
        s_Link.FontUI  = FindFont("ui")->Built;
    }

    std::string ReadFile(const std::filesystem::path& aFile)
    {
        std::ifstream in(aFile, std::ios::binary);
        if (!in) throw std::runtime_error("Can't read " + aFile.u8string());
        return std::string(std::istreambuf_iterator<char>(in), {});
    }

    // 8: RT_FONT, which is an ANSI name in a build without UNICODE.
    std::string FontResource(HMODULE aModule, int aId)
    {
        const HRSRC found = FindResourceW(aModule, MAKEINTRESOURCEW(aId), MAKEINTRESOURCEW(8));
        const HGLOBAL loaded = found ? LoadResource(aModule, found) : nullptr;
        const void* data = loaded ? LockResource(loaded) : nullptr;
        if (!data) throw std::runtime_error("This Nexus has no font " + std::to_string(aId) + ": it may be a newer version");
        return std::string(static_cast<const char*>(data), SizeofResource(aModule, found));
    }

    std::string FromBase64(const std::string& aText)
    {
        std::string out;
        unsigned bits = 0;
        int count = 0;
        for (const char c : aText)
        {
            const char* digits = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
            const char* at = c ? std::strchr(digits, c) : nullptr;
            if (!at) break;
            bits = (bits << 6) | static_cast<unsigned>(at - digits);
            count += 6;
            if (count >= 8)
            {
                count -= 8;
                out += static_cast<char>((bits >> count) & 0xFF);
            }
        }
        return out;
    }

    void ReadNexus()
    {
        // As data only: none of its code runs.
        const HMODULE nexus = LoadLibraryExW(s_Options.Nexus.c_str(), nullptr, LOAD_LIBRARY_AS_DATAFILE | LOAD_LIBRARY_AS_IMAGE_RESOURCE);
        if (!nexus) throw std::runtime_error("Can't open Nexus: " + s_Options.Nexus.u8string());
        const std::string menomonia = FontResource(nexus, 101), fira = FontResource(nexus, 102), inter = FontResource(nexus, 103);
        FreeLibrary(nexus);
        const auto add = [](const char* aId, const std::string& aData, float aSize) {
            Font f;
            f.Id   = aId;
            f.Data = aData;
            f.Size = aSize;
            s_Fonts.push_back(std::move(f));
        };
        // The default font keeps its size: the addon scales its layout by the chosen font's size
        // against it, so a bigger chosen font makes everything bigger.
        add("default", inter, kDefault);
        add("normal", menomonia, kNormal * s_Options.Scale);
        add("big", menomonia, kBig * s_Options.Scale);
        add("ui", fira, kUi * s_Options.Scale);
        add("caption", menomonia, kCaption * s_Options.Scale);
        if (s_Options.Title) add("title", menomonia, kTitle * s_Options.Scale);
        add("options", inter, kDefault * s_Options.Scale); // its options page has the default font

        // Nexus keeps its look as ImGui's whole style in base64; this is how the one it starts with
        // begins (its window padding and rounding).
        const std::string file  = ReadFile(s_Options.Nexus);
        const size_t      at    = file.find("AACAPwAAoEAAAKBAAADAQAAAgD8AAMBAAACAQ");
        const std::string style = at == std::string::npos ? std::string() : FromBase64(file.substr(at, 4096));
        if (style.size() != sizeof(ImGuiStyle)) throw std::runtime_error("This Nexus' look wasn't found: it may be a newer version");
        std::memcpy(&ImGui::GetStyle(), style.data(), sizeof(ImGuiStyle));
        if (s_Options.Scale != 1.0f) ImGui::GetStyle().ScaleAllSizes(s_Options.Scale);
    }

    // --- What the addon may not reach --------------------------------------------------------------

    HRESULT WINAPI NoKnownFolder(REFKNOWNFOLDERID, DWORD, HANDLE, PWSTR* aOut)
    {
        // Documents (the game's saved key bindings, Blish HUD's macros): an empty folder of ours.
        const size_t bytes = (s_Documents.size() + 1) * sizeof(wchar_t);
        *aOut = static_cast<PWSTR>(CoTaskMemAlloc(bytes));
        if (!*aOut) return E_OUTOFMEMORY;
        std::memcpy(*aOut, s_Documents.c_str(), bytes);
        return S_OK;
    }

    // The internet: only what Serve was given. The addon uses WinHTTP without waiting for it (src/Http.cpp),
    // so each step ends in its callback: here at once, inside the call.
    std::mutex                          s_ServedLock; // the addon downloads on its own threads
    std::map<std::wstring, std::string> s_Served;     // an address' end -> its file

    struct Download
    {
        bool        Found = false;
        std::string File;
        size_t      At = 0;
        DWORD_PTR   Context = 0;
        WINHTTP_STATUS_CALLBACK Tell = nullptr;
    };
    int s_Connection; // its address stands for the session and the connection

    BOOL Told(HINTERNET aRequest, DWORD aStatus, void* aInfo = nullptr, DWORD aLength = 0)
    {
        const auto* d = static_cast<const Download*>(aRequest);
        if (d->Tell) d->Tell(aRequest, d->Context, aStatus, aInfo, aLength);
        return TRUE;
    }
    HINTERNET WINAPI WebOpen(LPCWSTR, DWORD, LPCWSTR, LPCWSTR, DWORD)
    {
        const std::lock_guard<std::mutex> lock(s_ServedLock);
        if (!s_Served.empty()) return &s_Connection;
        SetLastError(ERROR_WINHTTP_CANNOT_CONNECT);
        return nullptr;
    }
    HINTERNET WINAPI WebConnect(HINTERNET, LPCWSTR, INTERNET_PORT, DWORD) { return &s_Connection; }
    HINTERNET WINAPI WebRequest(HINTERNET, LPCWSTR, LPCWSTR aTarget, LPCWSTR, LPCWSTR, LPCWSTR*, DWORD)
    {
        const std::wstring target = aTarget;
        auto* d = new Download;
        const std::lock_guard<std::mutex> lock(s_ServedLock);
        for (const auto& [end, file] : s_Served)
            if (target.size() >= end.size() && target.compare(target.size() - end.size(), end.size(), end) == 0)
            {
                d->Found = true;
                d->File  = file;
            }
        return d;
    }
    BOOL WINAPI WebTimeouts(HINTERNET, int, int, int, int) { return TRUE; }
    BOOL WINAPI WebOption(HINTERNET aHandle, DWORD aOption, LPVOID aValue, DWORD)
    {
        if (aOption == WINHTTP_OPTION_CONTEXT_VALUE) static_cast<Download*>(aHandle)->Context = *static_cast<const DWORD_PTR*>(aValue);
        return TRUE;
    }
    WINHTTP_STATUS_CALLBACK WINAPI WebCallback(HINTERNET aRequest, WINHTTP_STATUS_CALLBACK aTell, DWORD, DWORD_PTR)
    {
        static_cast<Download*>(aRequest)->Tell = aTell;
        return nullptr;
    }
    BOOL WINAPI WebSend(HINTERNET aRequest, LPCWSTR, DWORD, LPVOID, DWORD, DWORD, DWORD_PTR)
    {
        return Told(aRequest, WINHTTP_CALLBACK_STATUS_SENDREQUEST_COMPLETE);
    }
    BOOL WINAPI WebReceive(HINTERNET aRequest, LPVOID) { return Told(aRequest, WINHTTP_CALLBACK_STATUS_HEADERS_AVAILABLE); }
    BOOL WINAPI WebHeaders(HINTERNET aRequest, DWORD, LPCWSTR, LPVOID aStatus, LPDWORD, LPDWORD) // asked for the status only
    {
        *static_cast<DWORD*>(aStatus) = static_cast<const Download*>(aRequest)->Found ? 200 : 404;
        return TRUE;
    }
    BOOL WINAPI WebAvailable(HINTERNET aRequest, LPDWORD)
    {
        const auto* d = static_cast<const Download*>(aRequest);
        DWORD left = static_cast<DWORD>(d->File.size() - d->At);
        return Told(aRequest, WINHTTP_CALLBACK_STATUS_DATA_AVAILABLE, &left, sizeof(left));
    }
    BOOL WINAPI WebRead(HINTERNET aRequest, LPVOID aTo, DWORD aSize, LPDWORD)
    {
        auto* d = static_cast<Download*>(aRequest);
        const auto n = static_cast<DWORD>(std::min<size_t>(aSize, d->File.size() - d->At));
        std::memcpy(aTo, d->File.data() + d->At, n);
        d->At += n;
        return Told(aRequest, WINHTTP_CALLBACK_STATUS_READ_COMPLETE, aTo, n);
    }
    BOOL WINAPI WebClose(HINTERNET aHandle)
    {
        if (aHandle == &s_Connection) return TRUE;
        const Download d = *static_cast<Download*>(aHandle);
        delete static_cast<Download*>(aHandle);
        if (d.Tell) d.Tell(aHandle, d.Context, WINHTTP_CALLBACK_STATUS_HANDLE_CLOSING, nullptr, 0); // the last one
        return TRUE;
    }

    HINSTANCE WINAPI NoShell(HWND, LPCWSTR, LPCWSTR, LPCWSTR, LPCWSTR, INT)
    {
        return reinterpret_cast<HINSTANCE>(static_cast<INT_PTR>(s_Opens ? 42 : SE_ERR_ACCESSDENIED)); // over 32: it opened
    }
    UINT  WINAPI NoInput(UINT, LPINPUT, int) { return 0; }
    BOOL  WINAPI NoClipboard(HWND) { return FALSE; }
    SHORT WINAPI NoKeys(int) { return 0; }
    // The addon asks Windows for a hotkey for an instant, to see if another program has it: the answer
    // would be this PC's, and the key would be ours while the game may be running.
    BOOL  WINAPI FreeHotKey(HWND, int, UINT, UINT) { return TRUE; }
    BOOL  WINAPI NoHotKey(HWND, int) { return TRUE; }
    // Tooltips open clear of the mouse cursor, by its size: always a normal one, not the one this PC
    // shows while the picture is taken.
    BOOL  WINAPI NoCursor(CURSORINFO*) { return FALSE; }
    int   WINAPI NormalCursor(int) { return 32; } // asked for the cursor's size only
    BOOL  WINAPI NoBeep(UINT) { return TRUE; }
    MMRESULT WINAPI NoSpeakers(LPHWAVEOUT, UINT, LPCWAVEFORMATEX, DWORD_PTR, DWORD_PTR, DWORD) { return MMSYSERR_NODRIVER; }
    // Local time, for a picture that needs a certain time of the day (`clock` in a script).
    BOOL  WINAPI LocalTime(const TIME_ZONE_INFORMATION* aZone, const SYSTEMTIME* aUtc, LPSYSTEMTIME aLocal)
    {
        if (!s_Options.FakeZone) return SystemTimeToTzSpecificLocalTime(aZone, aUtc, aLocal);
        FILETIME f{};
        if (!SystemTimeToFileTime(aUtc, &f)) return FALSE;
        const int64_t t = ((static_cast<int64_t>(f.dwHighDateTime) << 32) | f.dwLowDateTime) + static_cast<int64_t>(s_Options.ZoneSec) * 10000000;
        f.dwLowDateTime  = static_cast<DWORD>(t & 0xFFFFFFFF);
        f.dwHighDateTime = static_cast<DWORD>(t >> 32);
        return FileTimeToSystemTime(&f, aLocal);
    }
    BOOL  WINAPI NoMessage(HWND, UINT, WPARAM, LPARAM) { return FALSE; }
    // The addon finds Nexus by its functions, which are in this program: it gets the real Nexus' file, for
    // the version its error texts name.
    DWORD WINAPI NexusFile(HMODULE aModule, LPWSTR aPath, DWORD aSize)
    {
        if (aModule != GetModuleHandleW(nullptr)) return GetModuleFileNameW(aModule, aPath, aSize);
        const std::wstring path = s_Options.Nexus.wstring();
        const DWORD n = std::min(static_cast<DWORD>(path.size()), aSize ? aSize - 1 : 0);
        if (aSize) { std::copy_n(path.data(), n, aPath); aPath[n] = L'\0'; }
        return n < path.size() ? aSize : n; // as Windows does when it doesn't fit
    }

    // Puts aOurs in the place of a function the addon imports by name. False if it doesn't import it.
    bool Replace(HMODULE aModule, const char* aName, void* aOurs)
    {
        auto* base = reinterpret_cast<BYTE*>(aModule);
        const auto* nt = reinterpret_cast<const IMAGE_NT_HEADERS*>(base + reinterpret_cast<const IMAGE_DOS_HEADER*>(base)->e_lfanew);
        const IMAGE_DATA_DIRECTORY& dir = nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT];
        bool found = false;
        for (auto* d = reinterpret_cast<const IMAGE_IMPORT_DESCRIPTOR*>(base + dir.VirtualAddress); dir.Size && d->Name; ++d)
        {
            const auto* names = reinterpret_cast<const IMAGE_THUNK_DATA*>(base + d->OriginalFirstThunk);
            auto*       slots = reinterpret_cast<IMAGE_THUNK_DATA*>(base + d->FirstThunk);
            for (; names->u1.AddressOfData; ++names, ++slots)
            {
                if (IMAGE_SNAP_BY_ORDINAL(names->u1.Ordinal)) continue;
                const auto* import = reinterpret_cast<const IMAGE_IMPORT_BY_NAME*>(base + names->u1.AddressOfData);
                if (std::strcmp(import->Name, aName) != 0) continue;
                DWORD old = 0;
                if (!VirtualProtect(slots, sizeof(*slots), PAGE_READWRITE, &old)) return false;
                slots->u1.Function = reinterpret_cast<ULONGLONG>(aOurs);
                VirtualProtect(slots, sizeof(*slots), old, &old);
                found = true;
            }
        }
        return found;
    }

    void Guard(HMODULE aModule)
    {
        const struct { const char* Name; void* Ours; } guards[] = {
            {"SHGetKnownFolderPath", reinterpret_cast<void*>(NoKnownFolder)},
            {"WinHttpOpen", reinterpret_cast<void*>(WebOpen)},
            {"WinHttpConnect", reinterpret_cast<void*>(WebConnect)},
            {"WinHttpOpenRequest", reinterpret_cast<void*>(WebRequest)},
            {"WinHttpSetTimeouts", reinterpret_cast<void*>(WebTimeouts)},
            {"WinHttpSetOption", reinterpret_cast<void*>(WebOption)},
            {"WinHttpSetStatusCallback", reinterpret_cast<void*>(WebCallback)},
            {"WinHttpSendRequest", reinterpret_cast<void*>(WebSend)},
            {"WinHttpReceiveResponse", reinterpret_cast<void*>(WebReceive)},
            {"WinHttpQueryHeaders", reinterpret_cast<void*>(WebHeaders)},
            {"WinHttpQueryDataAvailable", reinterpret_cast<void*>(WebAvailable)},
            {"WinHttpReadData", reinterpret_cast<void*>(WebRead)},
            {"WinHttpCloseHandle", reinterpret_cast<void*>(WebClose)},
            {"ShellExecuteW", reinterpret_cast<void*>(NoShell)},
            {"SendInput", reinterpret_cast<void*>(NoInput)},
            {"OpenClipboard", reinterpret_cast<void*>(NoClipboard)},
            {"GetAsyncKeyState", reinterpret_cast<void*>(NoKeys)},
            {"GetKeyState", reinterpret_cast<void*>(NoKeys)}, // the Ctrl, Alt and Shift of a hotkey
            {"RegisterHotKey", reinterpret_cast<void*>(FreeHotKey)},
            {"UnregisterHotKey", reinterpret_cast<void*>(NoHotKey)},
            {"GetCursorInfo", reinterpret_cast<void*>(NoCursor)},
            {"GetSystemMetrics", reinterpret_cast<void*>(NormalCursor)},
            {"SystemTimeToTzSpecificLocalTime", reinterpret_cast<void*>(LocalTime)},
            {"MessageBeep", reinterpret_cast<void*>(NoBeep)},
            {"waveOutOpen", reinterpret_cast<void*>(NoSpeakers)},
            {"PostMessageW", reinterpret_cast<void*>(NoMessage)},
            {"GetModuleFileNameW", reinterpret_cast<void*>(NexusFile)},
        };
        for (const auto& g : guards)
            if (!Replace(aModule, g.Name, g.Ours))
                throw std::runtime_error(std::string("The addon doesn't import ") + g.Name +
                                         " any more: check what it uses instead, and keep it away from the PC here");
    }

    // --- The API -----------------------------------------------------------------------------------

    void* Nothing() { return nullptr; } // every function the addon has no use for here

    void Keep(const char* aId, uint32_t aResource, HMODULE aModule)
    {
        const HRSRC found = FindResourceW(aModule, MAKEINTRESOURCEW(aResource), L"PNG");
        const HGLOBAL loaded = found ? LoadResource(aModule, found) : nullptr;
        if (!loaded) return;
        const Renderer::Texture t = Renderer::LoadPng(LockResource(loaded), SizeofResource(aModule, found));
        s_Textures[aId] = Texture_t{t.Width, t.Height, t.View};
    }

    void FillApi()
    {
        void** all = reinterpret_cast<void**>(&s_Api);
        for (size_t i = 0; i < sizeof(s_Api) / sizeof(void*); ++i) all[i] = reinterpret_cast<void*>(Nothing);
        ImGuiIO& io = ImGui::GetIO();
        io.SetClipboardTextFn = [](void*, const char* aText) { s_Clipboard = aText; };
        io.GetClipboardTextFn = [](void*) -> const char* { return s_Clipboard.c_str(); };

        s_Api.SwapChain    = nullptr;
        s_Api.ImguiContext = ImGui::GetCurrentContext();
        s_Api.ImguiMalloc  = reinterpret_cast<void*>(+[](size_t aSize, void*) { return std::malloc(aSize); });
        s_Api.ImguiFree    = reinterpret_cast<void*>(+[](void* aData, void*) { std::free(aData); });
        s_Api.GUI_Register = [](ERenderType aType, GUI_RENDER aRender) {
            if (aType == RT_Render) s_Render = aRender;
            if (aType == RT_OptionsRender) s_OptionsRender = aRender;
        };
        s_Api.GUI_Deregister = [](GUI_RENDER aRender) {
            if (s_Render == aRender) s_Render = nullptr;
            if (s_OptionsRender == aRender) s_OptionsRender = nullptr;
        };
        s_Api.QuickAccess_AddContextMenu = [](const char*, const char*, GUI_RENDER aRender) { s_MenuRender = aRender; };
        s_Api.Log = [](ELogLevel aLevel, const char*, const char* aText) {
            if (aLevel <= LOGL_WARNING) std::printf("  addon: %s\n", aText);
        };
        s_Api.Paths_GetGameDirectory   = []() -> const char* { return s_Home.c_str(); };
        s_Api.Paths_GetCommonDirectory = s_Api.Paths_GetGameDirectory;
        s_Api.Paths_GetAddonDirectory  = [](const char*) -> const char* { return s_Home.c_str(); };
        s_Api.WndProc_Register   = [](WNDPROC_CALLBACK aHook) { s_Hooks.push_back(aHook); };
        s_Api.WndProc_Deregister = [](WNDPROC_CALLBACK aHook) { s_Hooks.erase(std::remove(s_Hooks.begin(), s_Hooks.end(), aHook), s_Hooks.end()); };
        s_Api.InputBinds_RegisterWithString = [](const char* aId, INPUTBINDS_PROCESS aProcess, const char*) { s_Binds[aId] = aProcess; };
        s_Api.GameBinds_IsBound = [](EGameBinds aBind) { return s_ChatBound || aBind != GB_UiChatFocus; };
        s_Api.DataLink_Get = [](const char* aId) -> void* {
            if (!std::strcmp(aId, DL_NEXUS_LINK)) return &s_Link;
            if (!std::strcmp(aId, DL_MUMBLE_LINK)) return &s_Mumble;
            if (!std::strcmp(aId, DL_MUMBLE_LINK_IDENTITY)) return &s_Identity;
            return nullptr;
        };
        s_Api.Textures_LoadFromResource = [](const char* aId, uint32_t aResource, HMODULE aModule, TEXTURES_RECEIVECALLBACK) { Keep(aId, aResource, aModule); };
        s_Api.Textures_Get = [](const char* aId) -> Texture_t* {
            const auto it = s_Textures.find(aId);
            return it == s_Textures.end() ? nullptr : &it->second;
        };
        s_Api.Localization_Set = [](const char*, const char*, const char* aText) {
            s_Texts += aText;
            s_FontsDirty = true;
        };
        s_Api.Localization_Translate   = [](const char* aId) -> const char* { return aId; };
        s_Api.Localization_TranslateTo = [](const char* aId, const char*) -> const char* { return aId; };
        s_Api.Fonts_AddFromMemory = [](const char* aId, float aSize, void* aData, uint64_t aBytes, FONTS_RECEIVECALLBACK aReceive, void* aConfig) {
            Font f;
            f.Id   = aId;
            f.Data.assign(static_cast<const char*>(aData), static_cast<size_t>(aBytes));
            f.Size = aSize;
            if (aConfig) f.Config = *static_cast<const ImFontConfig*>(aConfig);
            f.Receive = aReceive;
            s_Fonts.push_back(std::move(f));
            s_FontsDirty = true;
        };
        s_Api.Fonts_Release = [](const char* aId, FONTS_RECEIVECALLBACK) {
            s_Fonts.erase(std::remove_if(s_Fonts.begin(), s_Fonts.end(), [&](const Font& f) { return f.Receive && f.Id == aId; }), s_Fonts.end());
            s_FontsDirty = true;
        };
    }
}

void FakeNexus::Serve(const std::string& aEnd, std::string aFile)
{
    const std::lock_guard<std::mutex> lock(s_ServedLock);
    s_Served[std::filesystem::u8path(aEnd).wstring()] = std::move(aFile);
}

void FakeNexus::Load(const Options& aOptions)
{
    s_Options   = aOptions;
    s_Home      = aOptions.Home.u8string();
    s_ChatBound = aOptions.ChatBound;
    s_Opens     = aOptions.Opens;
    s_Documents = (aOptions.Home / "no_documents").wstring();
    ReadNexus();
    s_Link.Width      = static_cast<uint32_t>(aOptions.Width);
    s_Link.Height     = static_cast<uint32_t>(aOptions.Height);
    s_Link.Scaling    = 1.0f;
    s_Link.IsGameplay = true;
    s_Mumble.Context.MapID         = aOptions.MapId;
    s_Mumble.Context.MapType       = Mumble::EMapType::Public;
    s_Mumble.Context.IsGameFocused = 1;
    s_Identity.MapID  = aOptions.MapId;
    s_Identity.UISize = Mumble::EUIScale::Normal;
    FillApi();
    BuildFonts();

    s_Dll = LoadLibraryW(aOptions.Addon.c_str());
    if (!s_Dll) throw std::runtime_error("Can't load the addon: " + aOptions.Addon.u8string());
    Guard(s_Dll); // its DllMain does nothing, so nothing has run yet
    using GetDef = AddonDefinition_t* (*)();
    const auto get = reinterpret_cast<GetDef>(GetProcAddress(s_Dll, "GetAddonDef"));
    if (!get) throw std::runtime_error("That DLL isn't a Nexus addon");
    s_Def = get();
    s_Def->Load(&s_Api);
}

void FakeNexus::Unload()
{
    if (s_Def) s_Def->Unload();
    s_Def = nullptr;
    if (s_Dll) FreeLibrary(s_Dll);
    s_Dll = nullptr;
}

void FakeNexus::BeforeFrame()
{
    if (s_FontsDirty) BuildFonts();
    ++s_Mumble.UITick;
}

void FakeNexus::DrawAddon() { if (s_Render) s_Render(); }

void FakeNexus::DrawOptions()
{
    if (!s_OptionsRender) return;
    ImGui::PushFont(FindFont("options")->Built);
    s_OptionsRender();
    ImGui::PopFont();
}

void FakeNexus::DrawIconMenu() { if (s_MenuRender) s_MenuRender(); }
void FakeNexus::ChatBox(bool aOpen) { s_Mumble.Context.IsTextboxFocused = aOpen ? 1 : 0; }

void FakeNexus::Press(const char* aBind)
{
    const auto it = s_Binds.find(aBind);
    if (it == s_Binds.end()) throw std::runtime_error(std::string("The addon has no input bind ") + aBind);
    it->second(aBind, false);
}

void FakeNexus::Message(unsigned aMessage, uint64_t aParam)
{
    for (const WNDPROC_CALLBACK hook : s_Hooks) hook(nullptr, aMessage, static_cast<WPARAM>(aParam), 0); // no window: see the header
}

bool FakeNexus::TakesCharacter(uint16_t aUnit)
{
    for (const WNDPROC_CALLBACK hook : s_Hooks)
        if (hook(nullptr, WM_CHAR, aUnit, 0) == 0) return true;
    return false;
}

void FakeNexus::SetClipboard(std::string aText) { s_Clipboard = std::move(aText); }
ImFont* FakeNexus::CaptionFont() { return FindFont("caption")->Built; }
ImFont* FakeNexus::TitleFont() { return FindFont("title")->Built; }
