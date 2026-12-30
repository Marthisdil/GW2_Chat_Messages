// SPDX-License-Identifier: LGPL-3.0-only
#include "Storage.h"

#include <atomic>
#include <cstring>
#include <ctime>
#include <fstream>
#include <memory>
#include <mutex>
#include <sstream>
#include <system_error>
#include <utility>

#include <windows.h>
#include <shellapi.h>
#include <shlobj.h>

#include <nlohmann/json.hpp>

#include "Backups.h"
#include "Globals.h"
#include "Localization.h"
#include "MacroTree.h"
#include "PackLibrary.h"
#include "PackShare.h"
#include "PathText.h"
#include "ReportForm.h"
#include "SettingsFile.h"
#include "WorkQueue.h"

namespace fs = std::filesystem;

namespace
{
    constexpr const char* kLibraryFile  = "macros.json";
    constexpr const char* kSettingsFile = "settings.json";
    constexpr const char* kSettingsBackupFile = "settings.json.bak";

    // Set by Init (before any other thread starts) and cleared by Shutdown: read-only between.
    fs::path  s_Dir;
    WorkQueue s_Writer;

    // settings.json, read once (LoadSettings) and changed in memory (SaveSetting).
    std::mutex     s_SettingsMutex;
    nlohmann::json s_Settings = nlohmann::json::object();
    bool           s_SettingsLoaded = false;
    // What the player should be told about the first read (guarded by s_SettingsMutex).
    Storage::SettingsLoadNote s_SettingsNote;
    // settings.json couldn't be read and couldn't be renamed aside: until a save replaces it, a
    // save must not copy it over settings.json.bak (the good copy we may have just read).
    std::atomic<bool> s_SettingsBackupHeld{false};
    // The same for macros.json (LoadMacros / WriteLibrary).
    std::atomic<bool> s_MacrosBackupHeld{false};

#ifdef CHATMSG_PERF_RECORDER
    // The screenshot mode. s_Home and s_DemoRun are set by Init only: read-only while loaded, and
    // s_DemoRun stays set after Shutdown, so nothing late can fall back to the player's own files.
    fs::path               s_Home;
    std::atomic<bool>      s_DemoRun{false};
    std::mutex             s_DemoMutex; // guards the two below; held for moments, never during file work
    ScreenshotMode::Switch s_DemoSwitch;
    Storage::DemoState     s_DemoState; // its Mode isn't used: s_DemoSwitch has it

    // A demo run never writes the player's own files, whichever code asks.
    bool Refused(const fs::path& aFile)
    {
        if (!s_DemoRun || ScreenshotMode::MayWrite(s_Home, aFile)) return false;
        LogF(LOGL_WARNING, "Screenshot mode: refused to write %s (not in the demo folder).", PathText::Utf8(aFile).c_str());
        return true;
    }
#endif

    // The macros.json saves (SaveMacrosLater).
    std::atomic<uint64_t> s_MacrosSeq{0};
    std::mutex            s_ResultMutex;
    Storage::SaveResult   s_LastMacros;

    // "Check my setup"'s test write (CheckFolderLater).
    std::atomic<uint64_t> s_FolderSeq{0};
    Storage::FolderCheck  s_LastFolder; // guarded by s_ResultMutex
    std::atomic<bool>     s_SoundsReady{false}; // MakeSoundsFolderLater's folder was made

    fs::path LookUpAddonDir()
    {
        const char* dir = g_Api ? g_Api->Paths_GetAddonDirectory(kDataFolder) : nullptr;
        if (!dir) return {};
        fs::path path = PathText::FromUtf8(dir);
        std::error_code ec;
        fs::create_directories(path, ec);
        return path;
    }

    // The folder a file goes in, made again if it was deleted while the game runs.
    void MakeParent(const fs::path& aFile)
    {
        std::error_code ec;
        if (aFile.has_parent_path()) fs::create_directories(aFile.parent_path(), ec);
    }

    fs::path LibraryFile()
    {
        fs::path dir = Storage::AddonDir();
        return dir.empty() ? dir : dir / kLibraryFile;
    }

    fs::path WithSuffix(const fs::path& aFile, const std::string& aSuffix)
    {
        fs::path p = aFile;
        p += aSuffix;
        return p;
    }

    enum class ERead { Missing, Ok, Unreadable };

    // Reads a library file into aTree. aTree is only changed on Ok.
    ERead ReadLibrary(const fs::path& aFile, MacroTree::Tree& aTree, std::vector<std::string>& aWarnings)
    {
        std::error_code ec;
        if (aFile.empty() || !fs::exists(aFile, ec)) return ERead::Missing;
        try
        {
            std::ifstream in(aFile, std::ios::binary);
            if (!in) throw std::runtime_error("could not open the file");
            const nlohmann::json j = nlohmann::json::parse(in);
            if (!aTree.FromJson(j, &aWarnings)) throw std::runtime_error("the file is not a macro library");
            return ERead::Ok;
        }
        catch (const std::exception& e)
        {
            LogF(LOGL_WARNING, "Could not read %s: %s", PathText::Utf8(aFile).c_str(), e.what());
            return ERead::Unreadable;
        }
    }

    // Text that isn't UTF-8 is written as U+FFFD, so one bad string can't stop every save.
    std::string Dump(const nlohmann::json& aJson)
    {
        return aJson.dump(2, ' ', false, nlohmann::json::error_handler_t::replace);
    }

    // A file directly in aDir (Storage::ReadAddonFile).
    bool ReadFileIn(const fs::path& aDir, const char* aName, size_t aMaxBytes, std::string& aText, bool& aMissing);

    // The path of a backup in the backups folder, or empty when aName isn't a backup's name.
    fs::path BackupFile(const std::string& aName)
    {
        Backups::EKind kind;
        std::time_t when = 0;
        if (!Backups::ParseFileName(aName, kind, when)) return {};
        const fs::path dir = Storage::BackupsDir();
        return dir.empty() ? dir : dir / PathText::FromUtf8(aName);
    }

    std::string TimeStamp()
    {
        std::time_t now = std::time(nullptr);
        std::tm local{};
        localtime_s(&local, &now);
        char buf[32];
        std::strftime(buf, sizeof(buf), "%Y%m%d-%H%M%S", &local);
        return buf;
    }

#ifdef CHATMSG_PERF_RECORDER
    // Whether aHome's demo folder is a real folder there, not a link to another one (which could be
    // the player's own). Checked before anything is written in it, too.
    bool OwnDemoFolder(const fs::path& aHome)
    {
        const fs::path demo = aHome / ScreenshotMode::kDemoFolder;
        std::error_code ec;
        if (!fs::is_directory(demo, ec)) return false;
        const fs::path home = fs::canonical(aHome, ec);
        if (ec) return false;
        const fs::path real = fs::canonical(demo, ec);
        return !ec && real.parent_path() == home && _wcsicmp(real.filename().c_str(), demo.filename().c_str()) == 0;
    }

    // aHome's demo folder, if it can be used: its own folder, with a library and settings this
    // build can read. Else empty.
    fs::path UsableDemo(const fs::path& aHome)
    {
        const fs::path demo = aHome / ScreenshotMode::kDemoFolder;
        if (!OwnDemoFolder(aHome)) return {};
        std::string library, settings;
        bool missing = false;
        if (!ReadFileIn(demo, kLibraryFile, Storage::kMaxBackupBytes, library, missing) ||
            !ReadFileIn(demo, kSettingsFile, Storage::kMaxSettingsBytes, settings, missing) ||
            !ScreenshotMode::DemoUsable(library, settings))
            return {};
        return demo;
    }

    bool WriteSwitch(const ScreenshotMode::Switch& aSwitch)
    {
        return Storage::WriteText(s_Home / ScreenshotMode::kSwitchFile, ScreenshotMode::SwitchText(aSwitch));
    }

    // At load, before anything is read: which folder this start uses. s_Dir is the real one; it
    // only becomes the demo folder once "running" is on the disk, so a crash is seen next time.
    void PickFolder()
    {
        s_Home    = s_Dir;
        s_DemoRun = false;
        ScreenshotMode::Switch sw;
        ScreenshotMode::ENote  note = ScreenshotMode::ENote::None;
        fs::path demo;
        try
        {
            std::string text;
            bool missing = false;
            if (!s_Home.empty() && ReadFileIn(s_Home, ScreenshotMode::kSwitchFile, ScreenshotMode::kMaxSwitchFile, text, missing))
                sw = ScreenshotMode::ParseSwitch(text);
            if (sw.Mode == ScreenshotMode::EMode::On) demo = UsableDemo(s_Home);
            const ScreenshotMode::Start start = ScreenshotMode::Decide(sw.Mode, !demo.empty());
            sw.Mode = start.Next;
            note    = start.Note;
            if (start.UseDemo && !WriteSwitch(sw))
            {
                sw.Mode = ScreenshotMode::EMode::Back;
                note    = ScreenshotMode::ENote::NoSwitch;
                demo.clear();
            }
            if (!start.UseDemo) demo.clear();
        }
        catch (const std::exception& e)
        {
            LogF(LOGL_WARNING, "Screenshot mode: the switch couldn't be used (%s).", e.what());
            demo.clear();
            if (sw.Mode != ScreenshotMode::EMode::Off) sw.Mode = ScreenshotMode::EMode::Back;
            note = ScreenshotMode::ENote::NoDemo;
        }
        if (!demo.empty())
        {
            s_Dir     = demo;
            s_DemoRun = true;
            LogF(LOGL_INFO, "Screenshot mode: this start uses the demo library in %s.", PathText::Utf8(demo).c_str());
        }
        else if (note != ScreenshotMode::ENote::None)
            LogF(LOGL_WARNING, "Screenshot mode: back to your own library (reason %d).", static_cast<int>(note));
        std::lock_guard<std::mutex> lock(s_DemoMutex);
        s_DemoSwitch     = std::move(sw);
        s_DemoState      = {};
        s_DemoState.Note = note;
    }

    // At unload, after the last write: a demo run goes on at the next start, unless Back to my own
    // library was clicked. If this can't be written, "running" stays and the next start goes back.
    void LeaveDemo()
    {
        if (!s_DemoRun) return;
        ScreenshotMode::Switch sw;
        {
            std::lock_guard<std::mutex> lock(s_DemoMutex);
            sw = s_DemoSwitch;
        }
        sw.Mode = ScreenshotMode::AfterUnload(sw.Mode);
        WriteSwitch(sw);
    }
#endif
}

void Storage::Init()
{
    s_Dir = LookUpAddonDir();
#ifdef CHATMSG_PERF_RECORDER
    PickFolder(); // the screenshot mode: the demo folder instead, when that was asked for
#endif
    {
        std::lock_guard<std::mutex> lock(s_SettingsMutex);
        s_Settings = nlohmann::json::object();
        s_SettingsLoaded = false;
        s_SettingsNote = {};
    }
    s_SettingsBackupHeld = false;
    s_MacrosBackupHeld = false;
    s_Writer.Start();
}

void Storage::Shutdown()
{
    s_Writer.Stop(); // runs every write still waiting
    if (const size_t n = s_Writer.Failures())
        LogF(LOGL_WARNING, "%zu background write(s) failed with an internal error.", n);
    {
        std::lock_guard<std::mutex> lock(s_SettingsMutex);
        s_Settings = nlohmann::json::object();
        s_SettingsLoaded = false; // a reload reads the file again
        s_SettingsNote = {};
    }
    s_SettingsBackupHeld = false;
    s_MacrosBackupHeld = false;
#ifdef CHATMSG_PERF_RECORDER
    LeaveDemo();
#endif
    s_Dir.clear();
}

void Storage::Post(std::function<void()> aJob, const std::string& aKey) { s_Writer.Post(std::move(aJob), aKey); }

void Storage::Flush() { s_Writer.Flush(); }

fs::path Storage::AddonDir()
{
    // Looked up once: Nexus' answer never changes while the addon is loaded, and asking (and
    // creating the folder) every frame cost a file-system call each time.
    if (!s_Dir.empty()) return s_Dir;
#ifdef CHATMSG_PERF_RECORDER
    if (s_DemoRun) return {}; // after a demo run's Shutdown: never the player's own folder
#endif
    return LookUpAddonDir(); // before Init (or after Shutdown)
}

namespace
{
    fs::path SubDir(const char* aName)
    {
        const fs::path dir = Storage::AddonDir();
        if (dir.empty()) return {};
        fs::path sub = dir / aName;
        std::error_code ec;
        fs::create_directories(sub, ec);
        return sub;
    }
}

fs::path Storage::ExportsDir() { return SubDir("exports"); }
fs::path Storage::ImportsDir() { return SubDir("imports"); }
fs::path Storage::LocalizationDir() { return SubDir("localization"); }
fs::path Storage::BackupsDir() { return SubDir("backups"); }
fs::path Storage::PerfDir() { return SubDir("perf"); }

fs::path Storage::SoundsDir()
{
    const fs::path dir = AddonDir();
    return dir.empty() ? dir : dir / "sounds";
}

fs::path Storage::DocumentsDir()
{
    PWSTR path = nullptr;
    fs::path out;
    if (SUCCEEDED(SHGetKnownFolderPath(FOLDERID_Documents, KF_FLAG_DEFAULT, nullptr, &path)) && path) out = fs::path(path);
    CoTaskMemFree(path);
    return out;
}

bool Storage::AppendText(const fs::path& aFile, const std::string& aText, bool aStart)
{
    if (aFile.empty()) return false;
#ifdef CHATMSG_PERF_RECORDER
    if (Refused(aFile)) return false;
#endif
    MakeParent(aFile);
    std::ofstream out(aFile, std::ios::binary | (aStart ? std::ios::trunc : std::ios::app));
    if (!out) return false;
    out.write(aText.data(), static_cast<std::streamsize>(aText.size()));
    out.flush();
    return static_cast<bool>(out);
}

fs::path Storage::FreeFile(const fs::path& aDir, const std::string& aFileName)
{
    const fs::path name = PathText::FromUtf8(aFileName);
    fs::path candidate = aDir / name;
    std::error_code ec;
    for (int n = 2; fs::exists(candidate, ec) && n < 10000; n++)
    {
        fs::path next = name.stem();
        next += " (" + std::to_string(n) + ")";
        next += name.extension();
        candidate = aDir / next;
    }
    return candidate;
}

bool Storage::WriteText(const fs::path& aFile, const std::string& aText)
{
    if (aFile.empty()) return false;
#ifdef CHATMSG_PERF_RECORDER
    if (Refused(aFile)) return false;
#endif
    MakeParent(aFile);
    const fs::path tmp = WithSuffix(aFile, ".tmp");
    {
        std::ofstream out(tmp, std::ios::binary | std::ios::trunc);
        out << aText;
        out.flush();
        if (!out)
        {
            LogF(LOGL_WARNING, "Could not write %s.", PathText::Utf8(aFile).c_str());
            std::error_code ec;
            fs::remove(tmp, ec);
            return false;
        }
    }
    std::error_code ec;
    fs::rename(tmp, aFile, ec);
    if (ec)
    {
        LogF(LOGL_WARNING, "Could not write %s: %s", PathText::Utf8(aFile).c_str(), ec.message().c_str());
        fs::remove(tmp, ec);
        return false;
    }
    return true;
}

namespace
{
    // ShellExecuteW's result is an error code of 32 or less when it failed (its documentation).
    bool ShellOpened(HINSTANCE aResult) { return reinterpret_cast<INT_PTR>(aResult) > 32; }
}

bool Storage::OpenFolder(const fs::path& aDir)
{
    if (aDir.empty()) return false;
    return ShellOpened(ShellExecuteW(nullptr, L"open", aDir.wstring().c_str(), nullptr, nullptr, SW_SHOWNORMAL));
}

bool Storage::OpenWebPage(const char* aUrl)
{
    if (!aUrl || std::strncmp(aUrl, "https://", 8) != 0) return false;
    const std::wstring url = PathText::FromUtf8(aUrl).wstring();
    return ShellOpened(ShellExecuteW(nullptr, L"open", url.c_str(), nullptr, nullptr, SW_SHOWNORMAL));
}

bool Storage::OpenReportForm(const std::string& aUrl)
{
    return ReportForm::IsFormAddress(aUrl) && OpenWebPage(aUrl.c_str());
}

bool Storage::OpenPackReport(const std::string& aPackId)
{
    return OpenWebPage(PackLibrary::ReportUrl(aPackId).c_str()); // "" for an id that isn't valid: refused
}

bool Storage::OpenPackRating(const std::string& aPackId, int aStars)
{
    return OpenWebPage(PackLibrary::RateUrl(aPackId, aStars).c_str()); // "" unless both are valid: refused
}

bool Storage::OpenPackComments(const std::string& aPackId)
{
    return OpenWebPage(PackLibrary::CommentsUrl(aPackId).c_str());
}

bool Storage::OpenPackShare(const std::string& aUrl)
{
    return PackShare::IsFormAddress(aUrl) && OpenWebPage(aUrl.c_str());
}

bool Storage::WriteJson(const fs::path& aFile, const nlohmann::json& aJson, bool aKeepBackup)
{
    if (aFile.empty()) return false;
#ifdef CHATMSG_PERF_RECORDER
    if (Refused(aFile)) return false;
#endif
    MakeParent(aFile);
    const fs::path tmp = WithSuffix(aFile, ".tmp");
    try
    {
        {
            std::ofstream out(tmp, std::ios::binary | std::ios::trunc);
            out << Dump(aJson);
            out.flush();
            if (!out) throw std::runtime_error("write failed");
        }
        std::error_code ec;
        if (aKeepBackup && fs::exists(aFile, ec))
        {
            fs::copy_file(aFile, WithSuffix(aFile, ".bak"), fs::copy_options::overwrite_existing, ec);
            if (ec) LogF(LOGL_WARNING, "Could not back up %s: %s", PathText::Utf8(aFile).c_str(), ec.message().c_str());
        }
        fs::rename(tmp, aFile, ec); // replaces an existing file on Windows (MoveFileEx semantics)
        if (ec) throw std::runtime_error(ec.message());
        return true;
    }
    catch (const std::exception& e)
    {
        LogF(LOGL_WARNING, "Could not write %s: %s", PathText::Utf8(aFile).c_str(), e.what());
        std::error_code ec;
        fs::remove(tmp, ec);
        return false;
    }
}

bool Storage::LoadMacros(MacroTree::Tree& aTree, std::vector<std::string>& aMessages)
{
    const fs::path file = LibraryFile();
    if (file.empty())
    {
        aMessages.push_back(TR("The addon folder isn't available, so macros can't be loaded or saved."));
        return false;
    }

    std::vector<std::string> warnings;
    switch (ReadLibrary(file, aTree, warnings))
    {
    case ERead::Ok:
        if (aTree.FromNewerVersion())
            aMessages.push_back(Localization::Fmt(TR("Your macros were saved by a newer version of the addon (%s). They're open "
                                                     "read-only: you can send them, but changes aren't saved. Update the addon "
                                                     "to edit them."),
                                                  aTree.SavedBy().empty() ? "?" : aTree.SavedBy().c_str()));
        for (auto& w : warnings) aMessages.push_back(std::move(w));
        return false;
    case ERead::Missing:
    {
        // First run, or the user removed the file on purpose. With a .bak still there it's not
        // a first run: saving examples would soon overwrite that backup.
        std::error_code ec;
        return !fs::exists(WithSuffix(file, ".bak"), ec) && !ec;
    }
    case ERead::Unreadable:
    {
        // Keep the unreadable file for the user, under a name we will never overwrite.
        const fs::path aside = WithSuffix(file, ".unreadable-" + TimeStamp());
        std::error_code ec;
        fs::rename(file, aside, ec);
        // Still there: until a save replaces it, a save must not copy it over macros.json.bak.
        if (ec) s_MacrosBackupHeld = true;
        aMessages.push_back(Localization::Fmt(TR("Your macros file couldn't be read. It was kept as \"%s\"."),
                                              PathText::Utf8(aside.filename()).c_str()));
        break;
    }
    }

    const fs::path backup = WithSuffix(file, ".bak");
    warnings.clear();
    MacroTree::Tree fromBackup;
    if (ReadLibrary(backup, fromBackup, warnings) == ERead::Ok)
    {
        aTree = std::move(fromBackup);
        aMessages.push_back(Localization::Fmt(TR("Your macros were restored from the backup (%s). Changes from the "
                                                 "last save may be missing."), PathText::Utf8(backup.filename()).c_str()));
        for (auto& w : warnings) aMessages.push_back(std::move(w));
    }
    return false;
}

namespace
{
    // The writer thread's half of SaveMacrosLater.
    bool WriteLibrary(const nlohmann::json& aJson, int aFormatRead, int aFormatWritten)
    {
        const fs::path file = LibraryFile();
        // An older format, upgraded as it was read: keep the file as it was, once, before the first
        // save in a newer one (format 1 saved as format 1 again needs no copy).
        if (!file.empty() && aFormatRead < aFormatWritten)
        {
            const fs::path old = WithSuffix(file, ".v" + std::to_string(aFormatRead) + ".bak");
            std::error_code ec;
            if (fs::exists(file, ec) && !fs::exists(old, ec))
            {
                fs::copy_file(file, old, ec);
                if (ec) LogF(LOGL_WARNING, "Could not keep the old macros.json as %s: %s", PathText::Utf8(old.filename()).c_str(),
                             ec.message().c_str());
            }
        }
        const bool ok = Storage::WriteJson(file, aJson, !s_MacrosBackupHeld);
        if (ok) s_MacrosBackupHeld = false; // macros.json is ours now
        return ok;
    }
}

uint64_t Storage::SaveMacrosLater(std::shared_ptr<const MacroTree::Tree> aCopy)
{
    if (!aCopy) return 0;
    // A newer version's file is never written over: this build would lose what it doesn't
    // understand of a breaking change (docs/design.md, "Saved files").
    if (aCopy->FromNewerVersion())
    {
        LogF(LOGL_WARNING, "macros.json is from a newer version of the addon (format %d); it isn't saved.", aCopy->FormatRead());
        return 0;
    }
    // aCopy is the job's own (nothing else changes it), so it becomes JSON on the writer thread.
    const int formatRead = aCopy->FormatRead();
    const uint64_t seq = ++s_MacrosSeq;
    s_Writer.Post([copy = std::move(aCopy), formatRead, seq] {
        bool ok = false;
        try { ok = WriteLibrary(copy->ToJson(), formatRead, copy->Format()); }
        catch (const std::exception& e) { LogF(LOGL_WARNING, "Could not write macros.json: %s", e.what()); }
        std::lock_guard<std::mutex> lock(s_ResultMutex);
        s_LastMacros = {seq, ok};
    }, "macros");
    return seq;
}

Storage::SaveResult Storage::LastMacrosSave()
{
    std::lock_guard<std::mutex> lock(s_ResultMutex);
    return s_LastMacros;
}

namespace
{
    // The writer thread's half of CheckFolderLater: create the folder if needed, write a test
    // file, read its size back, delete it. Never throws.
    void CheckFolder(Storage::FolderCheck& aOut)
    {
        aOut.Ok = false;
        const fs::path dir = Storage::AddonDir();
        if (dir.empty())
        {
            aOut.Error = TR("Nexus didn't give the addon folder's path");
            return;
        }
        std::error_code ec;
        fs::create_directories(dir, ec);
        if (!fs::is_directory(dir, ec))
        {
            LogF(LOGL_WARNING, "Check my setup: the addon folder %s isn't there and can't be created: %s",
                 PathText::Utf8(dir).c_str(), ec.message().c_str());
            aOut.Error = TR("The folder isn't there and can't be created");
            return;
        }
        const fs::path file = dir / "setup_check.tmp";
        {
            std::ofstream out(file, std::ios::binary | std::ios::trunc);
            out << "Chat Messages setup check";
            out.flush();
            if (!out)
            {
                LogF(LOGL_WARNING, "Check my setup: could not write a test file in %s.", PathText::Utf8(dir).c_str());
                aOut.Error = TR("A test file couldn't be written there");
                fs::remove(file, ec);
                return;
            }
        }
        const uintmax_t size = fs::file_size(file, ec);
        const bool sizeOk = !ec && size == std::strlen("Chat Messages setup check");
        fs::remove(file, ec);
        if (!sizeOk)
        {
            aOut.Error = TR("A test file was written but didn't read back the same");
            return;
        }
        if (ec)
        {
            LogF(LOGL_WARNING, "Check my setup: could not delete the test file %s: %s", PathText::Utf8(file).c_str(),
                 ec.message().c_str());
            aOut.Error = TR("A test file was written but couldn't be deleted");
            return;
        }
        aOut.Error.clear();
        aOut.Ok = true;
    }
}

void Storage::MakeSoundsFolderLater()
{
    s_Writer.Post([dir = SoundsDir()] {
        std::error_code ec;
        if (!dir.empty()) fs::create_directories(dir, ec);
        if (ec) LogF(LOGL_WARNING, "The sounds folder couldn't be made: %s", ec.message().c_str());
        s_SoundsReady = true;
    }, "sounds_folder");
}

bool Storage::SoundsFolderReady() { return s_SoundsReady.load() && s_SoundsReady.exchange(false); }

uint64_t Storage::CheckFolderLater()
{
    const uint64_t seq = ++s_FolderSeq;
    s_Writer.Post([seq] {
        Storage::FolderCheck r;
        try { CheckFolder(r); }
        catch (const std::exception& e)
        {
            LogF(LOGL_WARNING, "Check my setup: the folder check failed: %s", e.what());
            r.Ok    = false;
            r.Error = TR("The check itself failed (see the Nexus log)");
        }
        r.Seq = seq;
        std::lock_guard<std::mutex> lock(s_ResultMutex);
        s_LastFolder = r;
    }, "folder_check");
    return seq;
}

Storage::FolderCheck Storage::LastFolderCheck()
{
    std::lock_guard<std::mutex> lock(s_ResultMutex);
    return s_LastFolder;
}

bool Storage::SaveMacros(const MacroTree::Tree& aTree)
{
    // At unload nothing is drawn any more, so the whole copy is made at once.
    MacroTree::TreeCopier copier;
    copier.Start(aTree);
    copier.Step(SIZE_MAX);
    const uint64_t seq = SaveMacrosLater(copier.Take());
    if (seq == 0) return false;
    Flush();
    const SaveResult r = LastMacrosSave();
    return r.Seq == seq && r.Ok;
}

bool Storage::ReadLibraryText(std::string& aText)
{
    aText.clear();
    const fs::path file = LibraryFile();
    std::error_code ec;
    if (file.empty()) return false;
    const auto size = fs::file_size(file, ec);
    if (ec || size > kMaxBackupBytes) return false;
    std::ifstream in(file, std::ios::binary);
    if (!in) return false;
    aText.resize(static_cast<size_t>(size));
    in.read(aText.data(), static_cast<std::streamsize>(aText.size()));
    aText.resize(static_cast<size_t>(in.gcount()));
    return !in.bad();
}

std::string Storage::LibraryText(const MacroTree::Tree& aTree) { return Dump(aTree.ToJson()); }

std::string Storage::JsonText(const nlohmann::json& aJson) { return Dump(aJson); }

std::vector<std::string> Storage::BackupNames()
{
    std::vector<std::string> names;
    const fs::path dir = BackupsDir();
    if (dir.empty()) return names;
    std::error_code ec;
    for (fs::directory_iterator it(dir, ec), end; !ec && it != end; it.increment(ec))
    {
        std::error_code fec;
        if (it->is_regular_file(fec)) names.push_back(PathText::Utf8(it->path().filename()));
        if (names.size() >= 10000) break; // a folder full of other files: stop looking
    }
    return names;
}

bool Storage::WriteBackup(const std::string& aName, const std::string& aText)
{
    const fs::path file = BackupFile(aName);
    std::error_code ec;
    if (file.empty() || fs::exists(file, ec)) return false;
    return WriteText(file, aText);
}

bool Storage::DeleteBackup(const std::string& aName)
{
    const fs::path file = BackupFile(aName);
    if (file.empty()) return false;
    std::error_code ec;
    if (!fs::remove(file, ec) || ec)
    {
        LogF(LOGL_WARNING, "Could not delete the old backup %s: %s", aName.c_str(), ec ? ec.message().c_str() : "it's gone");
        return false;
    }
    return true;
}

bool Storage::ReadBackupText(const std::string& aName, std::string& aText)
{
    aText.clear();
    const fs::path file = BackupFile(aName);
    if (file.empty()) return false;
    std::error_code ec;
    const auto size = fs::file_size(file, ec);
    if (ec || size > kMaxBackupBytes) return false;
    std::ifstream in(file, std::ios::binary);
    if (!in) return false;
    aText.resize(static_cast<size_t>(size));
    in.read(aText.data(), static_cast<std::streamsize>(aText.size()));
    aText.resize(static_cast<size_t>(in.gcount()));
    return !in.bad();
}

namespace
{
    bool ReadFileIn(const fs::path& aDir, const char* aName, size_t aMaxBytes, std::string& aText, bool& aMissing)
    {
        aText.clear();
        aMissing = false;
        if (aDir.empty() || !aName) return false;
        const fs::path file = aDir / aName;
        std::error_code ec;
        if (!fs::exists(file, ec))
        {
            aMissing = !ec;
            return false;
        }
        const auto size = fs::file_size(file, ec);
        if (ec || size > aMaxBytes) return false;
        std::ifstream in(file, std::ios::binary);
        if (!in) return false;
        aText.resize(static_cast<size_t>(size));
        in.read(aText.data(), static_cast<std::streamsize>(aText.size()));
        aText.resize(static_cast<size_t>(in.gcount()));
        return !in.bad();
    }
}

bool Storage::ReadAddonFile(const char* aName, size_t aMaxBytes, std::string& aText, bool& aMissing)
{
    return ReadFileIn(AddonDir(), aName, aMaxBytes, aText, aMissing);
}

#ifdef CHATMSG_PERF_RECORDER
fs::path Storage::HomeDir() { return s_Home; }

bool Storage::ReadHomeFile(const char* aName, size_t aMaxBytes, std::string& aText, bool& aMissing)
{
    return ReadFileIn(s_Home, aName, aMaxBytes, aText, aMissing);
}

bool Storage::DemoRun() { return s_DemoRun; }

Storage::DemoState Storage::DemoNow()
{
    std::lock_guard<std::mutex> lock(s_DemoMutex);
    DemoState s = s_DemoState;
    s.Mode = s_DemoSwitch.Mode;
    return s;
}

std::vector<ScreenshotMode::Place> Storage::DemoPlaces()
{
    std::lock_guard<std::mutex> lock(s_DemoMutex);
    return s_DemoSwitch.Places;
}

void Storage::StartDemoLater(std::vector<ScreenshotMode::Place> aPlaces, std::string aLibrary, std::string aSettings)
{
    if (s_DemoRun || s_Home.empty()) return;
    {
        std::lock_guard<std::mutex> lock(s_DemoMutex);
        if (s_DemoState.Working || s_DemoSwitch.Mode != ScreenshotMode::EMode::Off) return;
        s_DemoState.Working = true;
        s_DemoState.Failed  = false;
        s_DemoState.Note    = ScreenshotMode::ENote::None;
    }
    s_Writer.Post([places = std::move(aPlaces), library = std::move(aLibrary), settings = std::move(aSettings)]() mutable {
        ScreenshotMode::Switch sw;
        sw.Mode   = ScreenshotMode::EMode::On;
        sw.Places = std::move(places);
        bool ok = false;
        try
        {
            const fs::path demo = s_Home / ScreenshotMode::kDemoFolder;
            std::error_code ec;
            fs::create_directory(demo, ec); // there already: no error
            // The switch last, and only once the folder reads back as one a start would take.
            ok = OwnDemoFolder(s_Home) && WriteText(demo / kLibraryFile, library) && WriteText(demo / kSettingsFile, settings) &&
                 !UsableDemo(s_Home).empty() && WriteSwitch(sw);
        }
        catch (const std::exception& e) { LogF(LOGL_WARNING, "Screenshot mode: %s", e.what()); }
        if (!ok) LogF(LOGL_WARNING, "Screenshot mode: the demo folder couldn't be made; nothing changes.");
        std::lock_guard<std::mutex> lock(s_DemoMutex);
        s_DemoState.Working = false;
        s_DemoState.Failed  = !ok;
        if (ok) s_DemoSwitch = std::move(sw);
    });
}

void Storage::EndDemoLater()
{
    if (!s_DemoRun) return;
    ScreenshotMode::Switch sw;
    {
        std::lock_guard<std::mutex> lock(s_DemoMutex);
        s_DemoSwitch.Mode = ScreenshotMode::EMode::Back;
        sw = s_DemoSwitch;
    }
    // Shutdown writes it again; written now too, so it holds even if the game closes first.
    s_Writer.Post([sw = std::move(sw)] { WriteSwitch(sw); });
}

void Storage::ClearDemoLater()
{
    if (s_DemoRun || s_Home.empty()) return;
    {
        std::lock_guard<std::mutex> lock(s_DemoMutex);
        s_DemoSwitch = {};
    }
    s_Writer.Post([] {
        std::error_code ec;
        fs::remove(s_Home / ScreenshotMode::kSwitchFile, ec);
        if (ec) LogF(LOGL_WARNING, "Screenshot mode: %s couldn't be deleted: %s", ScreenshotMode::kSwitchFile, ec.message().c_str());
    });
}
#endif

bool Storage::ReadBackup(const std::string& aName, MacroTree::Tree& aTree, std::string& aError)
{
    std::string text;
    if (!ReadBackupText(aName, text))
    {
        aError = Localization::Fmt(TR("The file couldn't be read, or it's bigger than %zu MB."),
                                   static_cast<size_t>(kMaxBackupBytes / (1024 * 1024)));
        return false;
    }
    try
    {
        const nlohmann::json j = nlohmann::json::parse(text);
        MacroTree::Tree tree;
        std::vector<std::string> warnings;
        if (!tree.FromJson(j, &warnings))
        {
            aError = TR("The file isn't a macro library.");
            return false;
        }
        aTree = std::move(tree);
        return true;
    }
    catch (const std::exception&)
    {
        aError = TR("The file isn't a macro library.");
        return false;
    }
}

namespace
{
    nlohmann::json ReadSettingsFile();
    void WriteSettingsFile(const nlohmann::json& aSettings);

    // Caller holds s_SettingsMutex.
    void EnsureSettingsLoaded()
    {
        if (s_SettingsLoaded) return;
        s_Settings = ReadSettingsFile();
        s_SettingsLoaded = true;
    }

    // Writes the settings as they are when the job runs: several changes in a row write once.
    void PostSettingsWrite()
    {
        s_Writer.Post([] {
            nlohmann::json copy;
            {
                std::lock_guard<std::mutex> lock(s_SettingsMutex);
                copy = s_Settings;
            }
            WriteSettingsFile(copy);
        }, "settings");
    }
}

nlohmann::json Storage::LoadSettings()
{
    std::lock_guard<std::mutex> lock(s_SettingsMutex);
    EnsureSettingsLoaded();
    return s_Settings;
}

Storage::SettingsLoadNote Storage::TakeSettingsLoadNote()
{
    SettingsLoadNote note;
    {
        std::lock_guard<std::mutex> lock(s_SettingsMutex);
        EnsureSettingsLoaded();
        note = s_SettingsNote;
        s_SettingsNote = {};
    }
    // The unreadable file was moved aside: write the settings we use now at once, so a crash
    // before the next change doesn't leave no settings.json (a missing one means the defaults).
    if (note.Unreadable) PostSettingsWrite();
    return note;
}

bool Storage::SaveSetting(const char* aKey, const nlohmann::json& aValue)
{
    {
        std::lock_guard<std::mutex> lock(s_SettingsMutex);
        EnsureSettingsLoaded(); // so one setting never overwrites another
        s_Settings[aKey] = aValue;
    }
    PostSettingsWrite();
    return true; // a failed write is logged by the writer
}

bool Storage::SaveSettings(const nlohmann::json& aSettings)
{
    if (!aSettings.is_object()) return false;
    {
        std::lock_guard<std::mutex> lock(s_SettingsMutex);
        s_Settings = aSettings;
        s_SettingsLoaded = true;
    }
    PostSettingsWrite();
    return true;
}

namespace
{
    // settings.json from disk (LoadSettings keeps it in memory after the first read).
    // Caller holds s_SettingsMutex. Never loses the player's settings: a settings.json that can't
    // be read is renamed aside ("settings.json.unreadable-<time>") and settings.json.bak is used
    // instead; s_SettingsNote says what happened (docs/design.md, "Saved files").
    nlohmann::json ReadSettingsFile()
    {
        const fs::path dir = Storage::AddonDir();
        if (dir.empty()) return nlohmann::json::object();
        const fs::path file = dir / kSettingsFile;

        std::string mainText, backupText;
        bool mainMissing = false, backupMissing = false;
        const bool mainRead   = Storage::ReadAddonFile(kSettingsFile, Storage::kMaxSettingsBytes, mainText, mainMissing);
        const bool backupRead = Storage::ReadAddonFile(kSettingsBackupFile, Storage::kMaxSettingsBytes, backupText, backupMissing);
        if (!mainRead) mainText.clear(); // there but unreadable (or too big): an empty text
        SettingsFile::Result r = SettingsFile::Choose(mainMissing ? nullptr : &mainText, backupRead ? &backupText : nullptr);
        if (!r.MainUnreadable) return std::move(r.Settings);

        s_SettingsNote.Unreadable = true;
        s_SettingsNote.FromBackup = r.From == SettingsFile::EFrom::Backup;
        const fs::path aside = WithSuffix(file, ".unreadable-" + TimeStamp());
        std::error_code ec;
        fs::rename(file, aside, ec);
        if (ec)
        {
            s_SettingsBackupHeld = true;
            LogF(LOGL_WARNING, "%s couldn't be read or renamed aside (%s).", PathText::Utf8(file).c_str(), ec.message().c_str());
        }
        else
        {
            s_SettingsNote.KeptAs = PathText::Utf8(aside.filename());
            LogF(LOGL_WARNING, "%s couldn't be read; it was kept as %s.", PathText::Utf8(file).c_str(), s_SettingsNote.KeptAs.c_str());
        }
        LogF(LOGL_WARNING, s_SettingsNote.FromBackup ? "The settings were restored from %s."
                                                     : "%s couldn't be read either: using the default settings.",
             kSettingsBackupFile);
        return std::move(r.Settings);
    }

    void WriteSettingsFile(const nlohmann::json& aSettings)
    {
        const fs::path dir = Storage::AddonDir();
        if (dir.empty()) return;
        // "format": added when missing; a newer number is kept (each setting is checked on its own
        // and unknown ones are kept, so a newer file reads fine).
        // The previous file is kept as settings.json.bak, unless it's one we couldn't read.
        const bool keepBackup = !s_SettingsBackupHeld;
        bool ok;
        if (aSettings.is_object() && !aSettings.contains("format"))
        {
            nlohmann::json withFormat = aSettings;
            withFormat["format"] = Storage::kSettingsFormat;
            ok = Storage::WriteJson(dir / kSettingsFile, withFormat, keepBackup);
        }
        else
            ok = Storage::WriteJson(dir / kSettingsFile, aSettings, keepBackup);
        if (ok)
            s_SettingsBackupHeld = false; // settings.json is ours now
        else
            LogF(LOGL_WARNING, "settings.json couldn't be written; your settings are kept until the next change or unload.");
    }
}
