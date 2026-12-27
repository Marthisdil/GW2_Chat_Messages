// SPDX-License-Identifier: LGPL-3.0-only
#include "SoundPlayer.h"

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <mmsystem.h>

#include <exception>
#include <mutex>
#include <optional>
#include <set>
#include <system_error>
#include <thread>
#include <utility>
#include <vector>

#pragma comment(lib, "winmm.lib")
#pragma comment(lib, "advapi32.lib")
#pragma comment(lib, "user32.lib")

namespace SoundPlayer
{
    namespace
    {
        constexpr ULONGLONG kGraceMs   = 2000; // a sound is over this long after its length, whatever the device says
        constexpr size_t    kMaxLogged = 100;

        struct Wanted
        {
            uint64_t    Id = 0;
            std::string Name;
            int         Volume = 0;
        };

        Parts                                   s_Parts;
        std::function<void(const std::string&)> s_Log;

        std::mutex                         s_Mutex; // down to s_Current; never held while reading or playing
        std::optional<Wanted>              s_Wanted;
        bool                               s_ListWanted = false;
        bool                               s_Stop       = false;
        std::shared_ptr<const Sound::List> s_List;
        uint64_t                           s_LastId  = 0;
        uint64_t                           s_Current = 0; // the sound that waits or plays; anything else is over

        std::thread s_Thread;
        HANDLE      s_Wake = nullptr; // wakes the thread: something is wanted, or the device is done

        std::set<std::string> s_Logged; // the player's thread only

        void Log(const std::string& aName, const std::string& aText)
        {
            if (s_Log && s_Logged.size() < kMaxLogged && s_Logged.insert(aName).second) s_Log(aText);
        }

        // --- Files --------------------------------------------------------------------------------------

        class File
        {
        public:
            explicit File(const std::wstring& aPath)
                : m_File(CreateFileW(aPath.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr))
            {
                if (m_File == INVALID_HANDLE_VALUE)
                {
                    const DWORD e = GetLastError();
                    State.Problem = e == ERROR_FILE_NOT_FOUND || e == ERROR_PATH_NOT_FOUND ? Sound::EProblem::NotFound : Sound::EProblem::CantOpen;
                    return;
                }
                LARGE_INTEGER size{};
                if (GetFileType(m_File) != FILE_TYPE_DISK || !GetFileSizeEx(m_File, &size) || size.QuadPart < 0) State.Problem = Sound::EProblem::CantOpen;
                else Size = static_cast<uint64_t>(size.QuadPart);
            }
            ~File()
            {
                if (m_File != INVALID_HANDLE_VALUE) CloseHandle(m_File);
            }
            File(const File&)            = delete;
            File& operator=(const File&) = delete;

            bool Read(uint64_t aOffset, void* aOut, size_t aBytes) const
            {
                LARGE_INTEGER at{};
                at.QuadPart = static_cast<LONGLONG>(aOffset);
                DWORD got   = 0;
                return SetFilePointerEx(m_File, at, nullptr, FILE_BEGIN) && ReadFile(m_File, aOut, static_cast<DWORD>(aBytes), &got, nullptr) && got == aBytes;
            }

            Sound::Check State;
            uint64_t     Size = 0;

        private:
            HANDLE m_File;
        };

        // The file of one of Windows' sounds: a fixed name in a fixed folder. Empty: not one of them.
        std::wstring WindowsPath(const std::string& aName)
        {
            const Sound::WindowsSound* sound = Sound::FindWindows(aName);
            wchar_t folder[MAX_PATH];
            const UINT n = GetSystemWindowsDirectoryW(folder, MAX_PATH);
            if (!sound || n == 0 || n >= MAX_PATH) return {};
            const std::string file = sound->File; // plain ASCII
            return std::wstring(folder, n) + L"\\Media\\" + std::wstring(file.begin(), file.end());
        }

        Sound::Check LoadFile(const std::wstring& aPath, Sound::Wave& aOut)
        {
            if (aPath.empty()) return {Sound::EProblem::NotFound};
            const File file(aPath);
            if (!file.State.Ok()) return file.State;
            if (file.Size > Sound::kMaxFileBytes) return {Sound::EProblem::TooBig}; // before any of it is read
            std::vector<uint8_t> bytes(static_cast<size_t>(file.Size));
            if (!bytes.empty() && !file.Read(0, bytes.data(), bytes.size())) return {Sound::EProblem::CantOpen};
            return Sound::ReadWave(bytes, aOut);
        }

        // The sound that's chosen in Windows for "Default Beep". Only a file on a drive of this PC: Beep plays the rest. A network
        // drive that's gone could keep this thread waiting, and Shutdown with it.
        Sound::Check LoadDefault(Sound::Wave& aOut)
        {
            wchar_t value[MAX_PATH * 2] = {};
            DWORD   size                = sizeof(value);
            // A REG_EXPAND_SZ counts as REG_SZ here, and its variables are filled in.
            if (RegGetValueW(HKEY_CURRENT_USER, L"AppEvents\\Schemes\\Apps\\.Default\\.Default\\.Current", nullptr, RRF_RT_REG_SZ, nullptr, value, &size) != ERROR_SUCCESS)
                return {Sound::EProblem::NotFound};
            if (!value[0]) return {}; // "(None)"
            wchar_t path[MAX_PATH * 2] = {};
            const DWORD n = ExpandEnvironmentStringsW(value, path, MAX_PATH * 2);
            if (n == 0 || n > MAX_PATH * 2) return {Sound::EProblem::CantOpen};
            const bool letter = (path[0] >= L'A' && path[0] <= L'Z') || (path[0] >= L'a' && path[0] <= L'z');
            if (!letter || path[1] != L':' || path[2] != L'\\') return {Sound::EProblem::CantOpen};
            const wchar_t drive[] = {path[0], L':', L'\\', L'\0'};
            if (GetDriveTypeW(drive) == DRIVE_REMOTE) return {Sound::EProblem::CantOpen};
            return LoadFile(path, aOut);
        }

        Sound::Check Load(const std::string& aName, Sound::Wave& aOut)
        {
            if (s_Parts.Load) return s_Parts.Load(aName, aOut);
            if (aName == Sound::kWindows) return LoadDefault(aOut);
            if (Sound::IsNewer(aName)) return {Sound::EProblem::Newer};
            return LoadFile(WindowsPath(aName), aOut);
        }

        // Windows' own that are there. The player's files join them in the second part (docs/design.md).
        std::shared_ptr<const Sound::List> ReadList()
        {
            auto list = std::make_shared<Sound::List>();
            list->Items.push_back({Sound::kWindows, {}});
            for (const Sound::WindowsSound& s : Sound::WindowsSounds())
            {
                const File file(WindowsPath(s.Id));
                Sound::Check state = file.State;
                if (state.Problem == Sound::EProblem::NotFound) continue;
                Sound::Format format;
                if (state.Ok()) state = Sound::ReadFormat([&file](uint64_t aAt, void* aTo, size_t aBytes) { return file.Read(aAt, aTo, aBytes); }, file.Size, format);
                list->Items.push_back({s.Id, state});
            }
            return list;
        }

        // --- The device (the player's thread only) --------------------------------------------------------

        HWAVEOUT s_Device = nullptr;
        WAVEHDR  s_Header{};

        void Close()
        {
            if (s_Parts.Close) return s_Parts.Close();
            if (!s_Device) return;
            waveOutReset(s_Device); // gives the samples back
            waveOutUnprepareHeader(s_Device, &s_Header, sizeof(s_Header));
            waveOutClose(s_Device);
            s_Device = nullptr;
        }

        bool Start(const Sound::Wave& aWave)
        {
            if (s_Parts.Start) return s_Parts.Start(aWave, s_Wake);
            WAVEFORMATEX f{};
            f.wFormatTag      = WAVE_FORMAT_PCM;
            f.nChannels       = static_cast<WORD>(aWave.Channels);
            f.nSamplesPerSec  = static_cast<DWORD>(aWave.Rate);
            f.wBitsPerSample  = 16;
            f.nBlockAlign     = static_cast<WORD>(aWave.Channels * 2);
            f.nAvgBytesPerSec = f.nSamplesPerSec * f.nBlockAlign;
            if (waveOutOpen(&s_Device, WAVE_MAPPER, &f, reinterpret_cast<DWORD_PTR>(s_Wake), 0, CALLBACK_EVENT) != MMSYSERR_NOERROR)
            {
                s_Device = nullptr;
                return false;
            }
            s_Header                = {};
            s_Header.lpData         = reinterpret_cast<LPSTR>(const_cast<int16_t*>(aWave.Samples.data())); // only read
            s_Header.dwBufferLength = static_cast<DWORD>(aWave.Samples.size() * sizeof(int16_t));
            if (waveOutPrepareHeader(s_Device, &s_Header, sizeof(s_Header)) == MMSYSERR_NOERROR &&
                waveOutWrite(s_Device, &s_Header, sizeof(s_Header)) == MMSYSERR_NOERROR)
                return true;
            Close();
            return false;
        }

        bool Done()
        {
            if (s_Parts.Done) return s_Parts.Done();
            return (static_cast<const volatile WAVEHDR&>(s_Header).dwFlags & WHDR_DONE) != 0; // set by the driver
        }

        void Beep()
        {
            if (s_Parts.Beep) return s_Parts.Beep();
            MessageBeep(MB_OK);
        }

        // --- The thread ---------------------------------------------------------------------------------

        bool Current(uint64_t aId)
        {
            const std::lock_guard<std::mutex> lock(s_Mutex);
            return !s_Stop && s_Current == aId;
        }

        void ListIfWanted()
        {
            {
                const std::lock_guard<std::mutex> lock(s_Mutex);
                if (!s_ListWanted || s_Stop) return;
                s_ListWanted = false;
            }
            std::shared_ptr<const Sound::List> list = ReadList();
            const std::lock_guard<std::mutex> lock(s_Mutex);
            s_List = std::move(list);
        }

        void PlayOne(const Wanted& aWanted)
        {
            Sound::Wave  wave;
            Sound::Check check = Load(aWanted.Name, wave);
            if (!check.Ok())
            {
                Log(aWanted.Name, "The sound \"" + aWanted.Name + "\" can't be played, so Windows' default sound plays instead: " + Sound::Why(check));
                wave = {};
                if (aWanted.Name != Sound::kWindows) check = Load(Sound::kWindows, wave);
            }
            if (!Current(aWanted.Id)) return;
            if (!check.Ok()) return Beep();
            if (wave.Samples.empty()) return; // turned off in Windows

            Sound::SetVolume(wave, aWanted.Volume);
            if (!Start(wave)) return Log("", "There's no sound device to play a sound on.");
            struct Closer
            {
                ~Closer() { Close(); }
            } const closer; // before the samples go
            const ULONGLONG end = GetTickCount64() + static_cast<ULONGLONG>(wave.Seconds() * 1000.0) + kGraceMs;
            while (Current(aWanted.Id) && !Done())
            {
                const ULONGLONG now = GetTickCount64();
                if (now >= end) return;
                WaitForSingleObject(s_Wake, static_cast<DWORD>(end - now));
                ListIfWanted();
            }
        }

        void ThreadMain()
        {
            for (;;)
            {
                std::optional<Wanted> wanted;
                {
                    const std::lock_guard<std::mutex> lock(s_Mutex);
                    if (s_Stop) return;
                    wanted.swap(s_Wanted);
                }
                try
                {
                    if (wanted) PlayOne(*wanted);
                    else ListIfWanted();
                }
                catch (const std::exception&) // out of memory, say: the sound is left out, the game goes on
                {
                    OutputDebugStringA("GW2_Chat_Messages: a sound was left out.\n"); // needs no memory
                }
                {
                    const std::lock_guard<std::mutex> lock(s_Mutex);
                    if (wanted && s_Current == wanted->Id) s_Current = 0;
                    if (s_Wanted || s_ListWanted || s_Stop) continue;
                }
                WaitForSingleObject(s_Wake, INFINITE); // set since the look above: it returns at once
            }
        }

        // With s_Mutex held. False: Windows has no event or thread left.
        bool Wake()
        {
            if (!s_Wake) s_Wake = CreateEventW(nullptr, FALSE, FALSE, nullptr);
            if (!s_Wake) return false;
            if (!s_Thread.joinable())
            {
                try
                {
                    s_Thread = std::thread(ThreadMain);
                }
                catch (const std::system_error&)
                {
                    return false;
                }
            }
            SetEvent(s_Wake);
            return true;
        }
    }

    uint64_t Play(const std::string& aName, int aVolume)
    {
        const std::lock_guard<std::mutex> lock(s_Mutex);
        const uint64_t id = ++s_LastId;
        if (aName.empty() || aVolume <= 0) return id;
        s_Wanted  = Wanted{id, aName, aVolume};
        s_Current = id;
        if (!Wake())
        {
            s_Wanted.reset();
            s_Current = 0;
        }
        return id;
    }

    void Stop()
    {
        const std::lock_guard<std::mutex> lock(s_Mutex);
        s_Wanted.reset();
        s_Current = 0;
        if (s_Wake) SetEvent(s_Wake);
    }

    uint64_t Playing()
    {
        const std::lock_guard<std::mutex> lock(s_Mutex);
        return s_Current;
    }

    void Refresh()
    {
        const std::lock_guard<std::mutex> lock(s_Mutex);
        s_ListWanted = true;
        if (!Wake()) s_ListWanted = false;
    }

    std::shared_ptr<const Sound::List> Listed()
    {
        const std::lock_guard<std::mutex> lock(s_Mutex);
        return s_List;
    }

    void SetLog(std::function<void(const std::string&)> aLog) { s_Log = std::move(aLog); }
    void SetParts(Parts aParts) { s_Parts = std::move(aParts); }

    void Shutdown()
    {
        {
            const std::lock_guard<std::mutex> lock(s_Mutex);
            s_Stop = true;
            if (s_Wake) SetEvent(s_Wake);
        }
        if (s_Thread.joinable()) s_Thread.join();
        const std::lock_guard<std::mutex> lock(s_Mutex);
        if (s_Wake) CloseHandle(s_Wake);
        s_Wake = nullptr;
        s_Wanted.reset();
        s_List.reset();
        s_Logged.clear();
        s_ListWanted = false;
        s_Current    = 0;
        s_Stop       = false;
    }
}
