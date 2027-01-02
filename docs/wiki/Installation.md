# Installation

## What you need

- Guild Wars 2 (64-bit, as it is today).
- [Nexus](https://raidcore.gg/Nexus), the addon loader by Raidcore.

## Install

1. Install Nexus and start the game once, so it creates `<GW2>\addons\`.
2. Get the addon in one of two ways:
   - install **Chat Messages** from the addon library in Nexus (Nexus names the file
     `Chat_Messages.dll`), or
   - download `GW2_Chat_Messages.dll` from the
     [latest release](https://github.com/Marthisdil/GW2_Chat_Messages/releases/latest) and copy
     it into `<GW2>\addons\`.
3. Start the game. Nexus loads the addon, and a chat bubble icon appears in the Nexus bar
   (Quick Access).

![The chat bubble icon in the Nexus bar](../images/nexus-quick-access.png)

Nexus checks for updates from then on and offers each new release. Test builds are published
as GitHub pre-releases, which Nexus only offers if you opt in to them.

Every release is scanned on [VirusTotal](https://www.virustotal.com) before it's published: the
release's text on GitHub shows the DLL's SHA-256 and links to the scan report. To check that
your download is the same file, compare its hash with the one in the release text (for a library
install, use `Chat_Messages.dll` in the command):

```powershell
Get-FileHash "<GW2>\addons\GW2_Chat_Messages.dll" -Algorithm SHA256
```

A Nexus update downloads the same file as the release.

## If Windows Defender warns about the addon

An antivirus can wrongly flag a new, unsigned DLL like this one. If Windows Defender warns about
the file or blocks it:

1. Update its definitions: **Windows Security > Virus & threat protection > Protection updates >
   Check for updates**. Then install the addon again if Defender removed it.
2. Compare the file's hash with the one in the release text (above). If they differ, don't use it.
3. If it still warns, [report it](Reporting-a-Problem) with the version and the detection's name.

This happened once: Microsoft flagged 2026.12.26.0130, checked the file, answered that it isn't
malware and removed the detection.

## Set your chat keys in Nexus

The addon opens chat with your own game keys, through Nexus. It never guesses a key. Check these
in **Nexus > Options > Game Keybinds**, and make them match your game settings:

- **Chat** (needed for every macro).
- **Squad Broadcast** chat (only needed for squad broadcast lines, as commander or lieutenant).

<!-- screenshot: nexus-game-keybinds.png (docs/screenshots.md) -->
> 📷 *Screenshot to come: the Chat key in Nexus > Options > Game Keybinds.*

If a key isn't set, the macro isn't sent and you get a message telling you which key is missing.

## Optional Nexus keybinds

In **Nexus > Options > Keybinds** you can set keys for:

- **Show/hide Chat Messages library**
- **Open Chat Messages quick menu** (opens the [quick menu window](Sending-Macros#the-quick-menu-window); press it again to close it)
- **Show/hide Chat Messages settings** (the addon's [Settings window](The-Macro-Library#settings))
- **Show/hide on-screen buttons** (every [on-screen button](Sending-Macros#on-screen-buttons) and chain window)
- **Chained macros: previous step** and **Chained macros: next step** (Prev and Next of the
  [chain window](Chained-Macros#keys-for-prev-and-next) you used last; they never send)

None has a key by default. Your macro hotkeys are set in the addon itself (see
[Sending macros](Sending-Macros)), not here.

## Updating and removing

- To update, replace the DLL (or let Nexus update it). Your macros are kept, because they're
  stored in a separate folder (see [Files and data](Files-and-Data)).
- **What's new:** once after each update, a window lists what changed since the version you
  were running before (in English; it scrolls when it's long). A regular release shows the
  regular releases' notes only; a Dev test build (a pre-release) shows them all. Untick **Show what's new after each update**, in the window
  or on the addon's page in Nexus options, to turn it off.

- To remove the addon, uninstall it in Nexus or delete the DLL. Your macros and settings stay in
  `<GW2>\addons\GW2_Chat_Messages\` (they're back if you install it again) until you delete that
  folder: see [Uninstalling](Uninstalling).

![The What's new window after an update](../images/whats-new.png)
