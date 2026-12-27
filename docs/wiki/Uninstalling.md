# Uninstalling

Removing the addon takes away the DLL only. **Your macros and settings stay** in
`<GW2>\addons\GW2_Chat_Messages\` until you delete that folder yourself, so if you install the
addon again, everything is back as you left it.

## Uninstall through Nexus

1. Open Nexus' **Addons** page and find **Chat Messages**.
2. Choose **Uninstall** (in the addon's menu or its details) and confirm.

Nexus deletes the addon's DLL (`GW2_Chat_Messages.dll`, or `Chat_Messages.dll` if you installed
it from the Nexus library) and forgets its own settings for the addon (such as
whether it's enabled). If the addon can't be unloaded while the game runs, Nexus says so and
finishes removing it the next time you start the game.

<!-- screenshot: uninstall-nexus.png (docs/screenshots.md) -->
> 📷 *Screenshot to come: Uninstall for Chat Messages on Nexus' Addons page.*

## Uninstall by hand

1. Close the game.
2. Delete `GW2_Chat_Messages.dll` (or `Chat_Messages.dll`, if you installed it from the Nexus
   library) from `<GW2>\addons\`.

## What stays behind

Neither way touches the addon's own folder, `<GW2>\addons\GW2_Chat_Messages\`. It keeps:

- `macros.json` and `macros.json.bak`: your library (folders, macros, hotkeys, favourites,
  filters, notes and the trash bin);
- `settings.json` and `settings.json.bak`: your settings;
- `backups\`, `exports\`, `imports\`, `links\`, `sounds\` and `localization\`: your backups, the
  files you exported or put there to import, linked text files, your own sounds and your own
  language files;
- `maps.json`: a cache of map names.

[Files and data](Files-and-Data) explains each file.

## Installing it again

Copy the DLL back into `<GW2>\addons\` (see [Installation](Installation)) and start the game.
The addon finds the folder and opens your library and settings as they were. There's no welcome
and no example macros, because you already have a library.

## Removing everything

To remove every trace of the addon, uninstall it (either way above), close the game, and delete
the folder `<GW2>\addons\GW2_Chat_Messages\`.

Before you do, think about keeping a copy of your macros: copy `macros.json` or a file from
`backups\` somewhere else, or use **Export all** first (see [Import and export](Import-and-Export)).
Once the folder is deleted, the addon can't get them back.
