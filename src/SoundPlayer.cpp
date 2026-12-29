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

#include <algorithm>
#include <exception>
#include <mutex>
#include <optional>
#include <set>
#include <string_view>
#include <system_error>
#include <thread>
#include <utility>
#include <vector>

#include "LibraryOrder.h"
#include "PathText.h"

#pragma comment(lib, "winmm.lib")
#pragma comment(lib, "advapi32.lib")
#pragma comment(lib, "user32.lib")

namespace SoundPlayer
{
    namespace
    {
        constexpr ULONGLONG kGraceMs   = 2000; // a sound is over this long after its length, whatever the device says
        constexpr size_t    kMaxLogged = 100;
        constexpr int       kMaxLooked = 20000; // entries of the player's folder, whatever they are
        constexpr int       kMaxLinks  = 32; // on the way to a folder

        // Says that what's being done isn't wanted any more: a stop, a new sound, or the unload.
        using GiveUp = std::function<bool()>;

        struct Wanted
        {
            uint64_t    Id = 0;
            std::string Name;
            int         Volume = 0;
        };

        Parts                                   s_Parts;
        std::function<void(const std::string&)> s_Log;
        std::filesystem::path                   s_Folder; // the player's own files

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
            // aOwn: one of the player's, which may not be a link. Windows' own may be.
            explicit File(const std::wstring& aPath, bool aOwn = false)
                : m_File(CreateFileW(aPath.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING,
                                     FILE_ATTRIBUTE_NORMAL | (aOwn ? FILE_FLAG_OPEN_REPARSE_POINT : 0), nullptr))
            {
                if (m_File == INVALID_HANDLE_VALUE)
                {
                    const DWORD e = GetLastError();
                    State.Problem = e == ERROR_FILE_NOT_FOUND || e == ERROR_PATH_NOT_FOUND ? Sound::EProblem::NotFound : Sound::EProblem::CantOpen;
                    return;
                }
                LARGE_INTEGER              size{};
                BY_HANDLE_FILE_INFORMATION info{};
                const bool link = aOwn && (!GetFileInformationByHandle(m_File, &info) || (info.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT));
                if (link || GetFileType(m_File) != FILE_TYPE_DISK || !GetFileSizeEx(m_File, &size) || size.QuadPart < 0) State.Problem = Sound::EProblem::CantOpen;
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

        Sound::Check LoadFile(const std::wstring& aPath, Sound::Wave& aOut, bool aOwn = false)
        {
            if (aPath.empty()) return {Sound::EProblem::NotFound};
            const File file(aPath, aOwn);
            if (!file.State.Ok()) return file.State;
            if (file.Size > Sound::kMaxFileBytes) return {Sound::EProblem::TooBig}; // before any of it is read
            std::vector<uint8_t> bytes(static_cast<size_t>(file.Size));
            if (!bytes.empty() && !file.Read(0, bytes.data(), bytes.size())) return {Sound::EProblem::CantOpen};
            return Sound::ReadWave(bytes, aOut);
        }

        // --- The player's own files ----------------------------------------------------------------------

        // Upper case by the rules Windows' file names go by: a file is found however its name is written.
        std::string Fold(const std::string& aName)
        {
            const std::wstring name = PathText::ToWide(aName);
            std::wstring       upper(name.size(), L'\0'); // by these rules it never gets longer
            const int size = static_cast<int>(name.size());
            const int n    = size > 0 ? LCMapStringEx(LOCALE_NAME_INVARIANT, LCMAP_UPPERCASE, name.c_str(), size, upper.data(), size, nullptr, nullptr, 0) : 0;
            return n == size ? PathText::FromWide(upper) : aName;
        }

        struct Folder
        {
            Sound::List               List; // the files only, none looked into yet
            std::vector<std::wstring> Files; // the name on the disk of each
        };

        // The .wav files right in the player's folder, A to Z: no folders, no links. Not complete when aGiveUp said so in between.
        Folder ReadFolder(const GiveUp& aGiveUp)
        {
            struct Found
            {
                std::wstring File;
                std::string  Name, Order;
            };
            std::vector<Found> found;
            Folder             out;
            out.List.Fold = Fold;
            if (s_Folder.empty()) return out;
            if (OnNetwork(s_Folder)) // a call to a drive that stopped answering can't be ended, and Shutdown waits for this thread (SEC-087)
            {
                out.List.Network = true;
                return out;
            }
            WIN32_FIND_DATAW data{};
            const HANDLE     find = FindFirstFileExW((s_Folder / L"*").c_str(), FindExInfoBasic, &data, FindExSearchNameMatch, nullptr, FIND_FIRST_EX_LARGE_FETCH);
            if (find == INVALID_HANDLE_VALUE) return out; // no folder yet
            struct Closer
            {
                HANDLE Find;
                ~Closer() { FindClose(Find); }
            } const closer{find};
            int looked = 0;
            do
            {
                if (data.dwFileAttributes & (FILE_ATTRIBUTE_DIRECTORY | FILE_ATTRIBUTE_REPARSE_POINT)) continue;
                std::string name = PathText::FromWide(data.cFileName);
                if (!Sound::IsWav(name) || (name.size() <= Sound::kMaxFileName && !Sound::ValidName(Sound::kFilePrefix + name))) continue;
                std::string order = LibraryOrder::Key(name);
                found.push_back({data.cFileName, std::move(name), std::move(order)});
            } while (++looked < kMaxLooked && !aGiveUp() && FindNextFileW(find, &data));

            std::sort(found.begin(), found.end(), [](const Found& a, const Found& b) {
                const int c = LibraryOrder::CompareKeys(a.Order, b.Order);
                return c != 0 ? c < 0 : a.Name < b.Name;
            });
            out.List.More = found.size() > Sound::kMaxFiles || looked >= kMaxLooked;
            if (found.size() > Sound::kMaxFiles) found.resize(Sound::kMaxFiles);
            for (Found& f : found)
            {
                Sound::Check state;
                if (f.Name.size() > Sound::kMaxFileName) state.Problem = Sound::EProblem::NameTooLong;
                std::string name = Sound::kFilePrefix + f.Name;
                std::string key  = Fold(name);
                out.List.Items.push_back({std::move(name), state, std::move(key)});
                out.Files.push_back(std::move(f.File));
            }
            return out;
        }

        // aName is only looked up in the folder's list: the path that's opened is made from the listed file's name, never from aName.
        Sound::Check LoadOwn(const std::string& aName, Sound::Wave& aOut, const GiveUp& aGiveUp)
        {
            const Folder       folder = ReadFolder(aGiveUp);
            const Sound::Check state  = Sound::StateOf(aName, &folder.List);
            if (!state.Ok() || aGiveUp()) return state;
            const Sound::Entry* entry = folder.List.Find(aName);
            if (!entry) return {Sound::EProblem::NotFound};
            return LoadFile((s_Folder / folder.Files[static_cast<size_t>(entry - folder.List.Items.data())]).wstring(), aOut, true);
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
            if (OnNetwork(path)) return {Sound::EProblem::CantOpen};
            return LoadFile(path, aOut);
        }

        Sound::Check Load(const std::string& aName, Sound::Wave& aOut, const GiveUp& aGiveUp)
        {
            if (s_Parts.Load) return s_Parts.Load(aName, aOut);
            if (aName == Sound::kWindows) return LoadDefault(aOut);
            if (Sound::IsNewer(aName)) return {Sound::EProblem::Newer};
            if (Sound::IsFile(aName)) return LoadOwn(aName, aOut, aGiveUp);
            return LoadFile(WindowsPath(aName), aOut);
        }

        // Whether a file can be played, from its header.
        Sound::Check Look(const File& aFile)
        {
            if (!aFile.State.Ok()) return aFile.State;
            Sound::Format format;
            return Sound::ReadFormat([&aFile](uint64_t aAt, void* aTo, size_t aBytes) { return aFile.Read(aAt, aTo, aBytes); }, aFile.Size, format);
        }

        // Windows' own that are there, then the player's. Null when aGiveUp said so in between: up to 200 files on a slow drive take a while.
        std::shared_ptr<const Sound::List> ReadList(const GiveUp& aGiveUp)
        {
            auto list = std::make_shared<Sound::List>();
            list->Items.push_back({Sound::kWindows, {}, {}});
            for (const Sound::WindowsSound& s : Sound::WindowsSounds())
            {
                if (aGiveUp()) return nullptr;
                const Sound::Check state = Look(File(WindowsPath(s.Id)));
                if (state.Problem != Sound::EProblem::NotFound) list->Items.push_back({s.Id, state, {}});
            }
            Folder folder = ReadFolder(aGiveUp);
            if (aGiveUp()) return nullptr;
            list->Fold    = folder.List.Fold;
            list->More    = folder.List.More;
            list->Network = folder.List.Network;
            for (size_t i = 0; i < folder.Files.size(); i++)
            {
                if (aGiveUp()) return nullptr;
                Sound::Entry& entry = folder.List.Items[i];
                if (entry.State.Ok()) entry.State = Look(File((s_Folder / folder.Files[i]).wstring(), true));
                if (entry.State.Problem != Sound::EProblem::NotFound) list->Items.push_back(std::move(entry)); // not deleted since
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

        // aNow: the sound that plays, or 0. The list makes way for a new sound or a stop, and is read again after it.
        void ListIfWanted(uint64_t aNow)
        {
            {
                const std::lock_guard<std::mutex> lock(s_Mutex);
                if (!s_ListWanted || s_Stop) return;
                s_ListWanted = false;
            }
            std::shared_ptr<const Sound::List> list = ReadList([aNow] { return !Current(aNow); });
            const std::lock_guard<std::mutex> lock(s_Mutex);
            if (list) s_List = std::move(list);
            else s_ListWanted = true;
        }

        void PlayOne(const Wanted& aWanted)
        {
            const GiveUp gone = [&aWanted] { return !Current(aWanted.Id); };
            Sound::Wave  wave;
            Sound::Check check = Load(aWanted.Name, wave, gone);
            if (gone()) return;
            if (!check.Ok())
            {
                Log(aWanted.Name, "The sound \"" + aWanted.Name + "\" can't be played, so Windows' default sound plays instead: " + Sound::Why(check));
                wave = {};
                if (aWanted.Name != Sound::kWindows) check = Load(Sound::kWindows, wave, gone);
            }
            if (gone()) return;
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
                ListIfWanted(aWanted.Id); // before the wait: one wake-up may have been for the sound and the list
                const ULONGLONG now = GetTickCount64();
                if (now >= end) return;
                WaitForSingleObject(s_Wake, static_cast<DWORD>(end - now));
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
                    else ListIfWanted(0);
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

    bool OnNetwork(const std::filesystem::path& aPath)
    {
        namespace fs = std::filesystem;
        if (aPath.empty()) return false;
        std::error_code ec;
        fs::path path = fs::absolute(aPath, ec); // by its text only
        if (ec) return true;
        for (int links = 0; links <= kMaxLinks; links++)
        {
            std::wstring text = path.lexically_normal().wstring();
            const auto   disk = [&text](size_t aAt) {
                return text.size() > aAt + 1 && ((text[aAt] >= L'A' && text[aAt] <= L'Z') || (text[aAt] >= L'a' && text[aAt] <= L'z')) && text[aAt + 1] == L':';
            };
            if ((text.compare(0, 4, L"\\\\?\\") == 0 || text.compare(0, 4, L"\\??\\") == 0) && disk(4)) text.erase(0, 4);
            if (!disk(0)) return true; // \\server\share, never asked about: that waits for the server too
            path = text;

            // A letter that stands for a folder (subst) is followed like a link, before Windows is asked about it: behind a link to a
            // server that's gone, GetDriveTypeW waits too.
            const wchar_t letter[]             = {text[0], L':', L'\0'};
            wchar_t       device[MAX_PATH * 2] = {};
            if (QueryDosDeviceW(letter, device, MAX_PATH * 2) != 0 && std::wstring_view(device).substr(0, 4) == L"\\??\\")
            {
                path = fs::path(device) / path.relative_path();
                continue;
            }
            const wchar_t drive[] = {text[0], L':', L'\\', L'\0'};
            if (GetDriveTypeW(drive) == DRIVE_REMOTE) return true;

            // Each folder on the way, up to the first link: that one is only read, not followed.
            fs::path so_far = path.root_path(), target;
            const fs::path below = path.relative_path();
            auto part = below.begin();
            for (; part != below.end(); ++part)
            {
                so_far /= *part;
                const fs::file_type type = fs::symlink_status(so_far, ec).type();
                if (type == fs::file_type::not_found) return false; // nothing there to wait for
                // One that can't be read is a folder like any other: Windows still lets a program pass through it.
                if (type != fs::file_type::symlink && type != fs::file_type::junction) continue;
                target = fs::read_symlink(so_far, ec);
                if (ec || target.empty()) return true;
                const std::wstring to = target.wstring();
                if (to.find(L"\\Volume{") == 3) target.clear(); // a drive of this PC that's shown as a folder
                else break;
            }
            if (part == below.end()) return false;
            path = so_far.parent_path() / target; // target alone when it's a whole path
            for (++part; part != below.end(); ++part) path /= *part;
        }
        return true; // round in circles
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
    void SetFolder(std::filesystem::path aFolder) { s_Folder = std::move(aFolder); }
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
