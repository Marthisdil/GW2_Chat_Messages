// SPDX-License-Identifier: LGPL-3.0-only
#include "FolderDialog.h"

// Only in builds made on the owner's PC (FolderDialog.h). Otherwise this file is empty.
#ifdef CHATMSG_PERF_RECORDER

#include <atomic>
#include <cstdio>
#include <exception>
#include <process.h>

#include <windows.h>
#include <objbase.h>
#include <shobjidl.h>
#include <wrl/client.h>

#include "Globals.h"
#include "PathText.h"

const char FolderDialog::kMarker[] = "CHATMSG-FOLDER-DIALOG: built locally";

namespace
{
    using FolderDialog::EResult;
    using Microsoft::WRL::ComPtr;

    // Written before the thread starts, read by it.
    std::wstring s_Title;
    std::wstring s_StartIn;

    std::atomic<bool> s_Stop{false}; // unloading: don't show the dialog any more

    // Written by the thread, read only once it has ended.
    std::wstring s_Folder;
    HRESULT      s_Error = S_OK;

    // The render thread (and Shutdown, once nothing is drawn any more).
    HANDLE   s_Thread   = nullptr;
    unsigned s_ThreadId = 0;

    // The dialog itself. S_OK with the folder, ERROR_CANCELLED as a HRESULT, or what failed.
    HRESULT Show(std::wstring& aFolder)
    {
        ComPtr<IFileOpenDialog> dialog;
        HRESULT hr = CoCreateInstance(CLSID_FileOpenDialog, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&dialog));
        if (FAILED(hr)) return hr;
        FILEOPENDIALOGOPTIONS options = 0;
        hr = dialog->GetOptions(&options);
        if (FAILED(hr)) return hr;
        // NOCHANGEDIR: the current folder belongs to the whole game.
        hr = dialog->SetOptions(options | FOS_PICKFOLDERS | FOS_FORCEFILESYSTEM | FOS_PATHMUSTEXIST | FOS_NOCHANGEDIR |
                                FOS_DONTADDTORECENT);
        if (FAILED(hr)) return hr;
        (void)dialog->SetTitle(s_Title.c_str()); // only its looks
        if (!s_StartIn.empty())
        {
            ComPtr<IShellItem> start;
            if (SUCCEEDED(SHCreateItemFromParsingName(s_StartIn.c_str(), nullptr, IID_PPV_ARGS(&start))))
                (void)dialog->SetFolder(start.Get()); // else it opens where Windows likes
        }
        if (s_Stop.load()) return HRESULT_FROM_WIN32(ERROR_CANCELLED);
        hr = dialog->Show(nullptr);
        if (FAILED(hr)) return hr;
        ComPtr<IShellItem> picked;
        hr = dialog->GetResult(&picked);
        if (FAILED(hr)) return hr;
        PWSTR path = nullptr;
        hr = picked->GetDisplayName(SIGDN_FILESYSPATH, &path);
        if (SUCCEEDED(hr) && path) aFolder = path;
        CoTaskMemFree(path);
        return hr;
    }

    unsigned __stdcall Main(void*)
    {
        std::wstring folder;
        HRESULT hr = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED | COINIT_DISABLE_OLE1DDE);
        if (SUCCEEDED(hr))
        {
            try { hr = Show(folder); }
            catch (const std::exception&) { hr = E_OUTOFMEMORY; }
            CoUninitialize();
        }
        s_Error  = hr;
        s_Folder.swap(folder);
        return 0;
    }

    // The thread's visible dialog windows that take input (not one waiting for a message box).
    template <class Fn>
    void ForDialogs(Fn aFn)
    {
        EnumThreadWindows(s_ThreadId, [](HWND aWindow, LPARAM aCall) -> BOOL {
            wchar_t name[16] = {};
            if (IsWindowVisible(aWindow) && IsWindowEnabled(aWindow) && GetClassNameW(aWindow, name, 16) > 0 &&
                wcscmp(name, L"#32770") == 0)
                (*reinterpret_cast<Fn*>(aCall))(aWindow);
            return TRUE;
        }, reinterpret_cast<LPARAM>(&aFn));
    }

    void CloseThread()
    {
        if (s_Thread) CloseHandle(s_Thread);
        s_Thread   = nullptr;
        s_ThreadId = 0;
    }
}

bool FolderDialog::Open(const std::string& aTitle, const std::string& aStartIn)
{
    if (s_Thread) return false;
    s_Title   = PathText::ToWide(aTitle);
    s_StartIn = PathText::ToWide(aStartIn);
    s_Stop.store(false);
    s_Folder.clear();
    s_Error = S_OK;
    s_Thread = reinterpret_cast<HANDLE>(_beginthreadex(nullptr, 0, Main, nullptr, 0, &s_ThreadId));
    return s_Thread != nullptr;
}

bool FolderDialog::IsOpen() { return s_Thread != nullptr; }

void FolderDialog::ToFront()
{
    if (s_Thread) ForDialogs([](HWND aWindow) { SetForegroundWindow(aWindow); });
}

FolderDialog::EResult FolderDialog::Take(std::string& aFolder, std::string& aError)
{
    if (!s_Thread || WaitForSingleObject(s_Thread, 0) != WAIT_OBJECT_0) return EResult::None;
    CloseThread(); // it has ended: nothing of it runs our code any more
    aFolder = PathText::FromWide(s_Folder);
    char code[16];
    std::snprintf(code, sizeof(code), "0x%08lX", static_cast<unsigned long>(s_Error));
    aError = code;
    if (SUCCEEDED(s_Error)) return EResult::Picked;
    return s_Error == HRESULT_FROM_WIN32(ERROR_CANCELLED) ? EResult::Cancelled : EResult::Failed;
}

void FolderDialog::Shutdown()
{
    if (!s_Thread) return;
    s_Stop.store(true);
    for (int i = 0; i < 100; i++) // 5 s; asked again each time: it may only just be opening
    {
        ForDialogs([](HWND aWindow) { PostMessageW(aWindow, WM_CLOSE, 0, 0); });
        if (WaitForSingleObject(s_Thread, 50) == WAIT_OBJECT_0)
        {
            CloseThread();
            return;
        }
    }
    // Still open (another program's extension in it hangs, say). Its thread runs our code, so the
    // DLL has to stay.
    HMODULE self = nullptr;
    GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_PIN,
                       reinterpret_cast<LPCWSTR>(&Main), &self);
    LogF(LOGL_WARNING, "Test checklists: the folder dialog didn't close; the DLL stays loaded until the game is closed.");
}

#endif
