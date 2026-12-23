# Building from source

Most players should [install the release](Installation): it's scanned on VirusTotal and Nexus keeps
it up to date. This page is for you if you'd rather compile the addon yourself, for example to
read the code first or to try a change. You don't need to know C++ to follow the steps.

## What you need

- **Windows 10 or 11, 64-bit.** The addon is a 64-bit DLL; Guild Wars 2 can't load a 32-bit one.
- **Visual Studio 2022 or newer** (the free Community edition is fine) with the
  **Desktop development with C++** workload ticked in the installer. Releases are built with the
  Visual Studio 2022 toolset (`v143`).
- **Git**, to fetch the code and its libraries.
- **PowerShell.** It's part of Windows. Every build runs two small scripts from `tools\` through it
  (one writes the [build stamp](#whats-different-about-a-build-you-made)).

## Get the code

Fetch the code *with* its libraries:

```powershell
git clone --recurse-submodules https://github.com/Marthisdil/GW2_Chat_Messages.git
```

If you cloned without `--recurse-submodules`, run this inside the folder:

```powershell
git submodule update --init
```

The libraries live in `vendor\` as git submodules: the Nexus and MumbleLink headers, Dear ImGui
(pinned at version 1.80, so don't update it) and nlohmann/json. Use `git clone` rather than
GitHub's "Download ZIP": a ZIP has no submodules, and the build needs them.

## Build it

**In Visual Studio:** open `GW2_Chat_Messages.sln`, choose **Release** and **x64** in the toolbar,
then **Build > Build Solution**.

**Or on the command line**, from the "x64 Native Tools Command Prompt for VS" (or any prompt where
`msbuild` works):

```powershell
msbuild GW2_Chat_Messages.sln /m /p:Configuration=Release /p:Platform=x64
```

If you have a newer Visual Studio than 2022 and it complains about a missing toolset, build with
the toolset it has by adding `/p:PlatformToolset=v145` (that's the one for Visual Studio 2026), or
let Visual Studio retarget the project when it offers.

The DLL is written to `build\Release\GW2_Chat_Messages.dll`.

## Optional: run the tests

The addon has unit tests for its rules (the macro library, chat lines, sending steps and so on).
From the folder with the code:

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File tools\run_tests.ps1
```

It builds and runs them and ends with a pass or fail. You don't need this to use your build. If it
fails with a "command line too long" error, move the code to a folder with a shorter path.

## Install your build

1. Close the game.
2. Copy `build\Release\GW2_Chat_Messages.dll` into `<GW2>\addons\`.
3. If you installed the addon from the Nexus library, its file is `Chat_Messages.dll` in the same
   folder. **Remove it first** (uninstall it in Nexus): Nexus loads only one copy and refuses the
   second, so your build may not be the one that runs.

Your macros and settings are in a folder of their own (see [Files and data](Files-and-Data)), so
switching between your build and a release keeps them. It's still worth making a
[backup](Backups-and-Restore) first.

## What's different about a build you made

- **The build stamp.** Your build knows which commit it came from, and it's shown in the Nexus
  log, under the version on the addon's options page and in copied
  [error reports](Reporting-a-Problem). It reads like `db84a1e, 2026-11-21 19:20 UTC`, with
  `+changes` after the commit if you had edited any tracked file (`db84a1e+changes`). The time is
  UTC. The version number itself is the one the code carries, the same as the release's.
- **Test-only tools.** A build made on your own PC (not on GitHub's build servers) also includes
  the frame recorder, the in-game test checklists and the character lab. They're how I test the
  addon, they're in English only and they're hidden unless you tick
  [Advanced options](Advanced-Options). The checklists read their lists from a folder you choose
  in their window: the `docs` folder of your clone. Published releases never have them. To leave them out of
  your build too, add `/p:ChatMsgNoPerfRecorder=true` to the `msbuild` command.
- **Updates.** Nexus can offer a release as an update and replace your DLL with it. If you want to
  keep your own build, don't accept the update (and turn off the update check for the addon in
  Nexus if you don't want to be asked). To go back to a release, delete your DLL and
  [install it again](Installation).

## If something goes wrong

- **Errors about missing files under `vendor\`** (an `imgui.h`, `json.hpp` or `Nexus.h` that
  can't be found): the submodules weren't fetched. Run `git submodule update --init`.
- **"Platform toolset v143 not found"**, or the project asks to be upgraded: you don't have the
  2022 toolset. Add `/p:PlatformToolset=v145` or retarget in Visual Studio, as above.
- **The build can't start or the project doesn't load:** check that the *Desktop development with
  C++* workload is installed (Visual Studio Installer > Modify).
- **A PowerShell or script error before the build:** run the command from a normal PowerShell
  window to see its message. A machine that blocks scripts can still run them here, because the
  build starts PowerShell with `-ExecutionPolicy Bypass`. The stamp shows `unknown` as the commit
  if Git isn't installed; that's harmless.
- **Anything else:** [report it](Reporting-a-Problem) with the build output.

## Licence

The addon is licensed under the GNU LGPL v3 (LGPL-3.0-only); see
[COPYING.LESSER](https://github.com/Marthisdil/GW2_Chat_Messages/blob/main/COPYING.LESSER) and
[COPYING](https://github.com/Marthisdil/GW2_Chat_Messages/blob/main/COPYING). The libraries in
`vendor\` keep their own MIT licences.
