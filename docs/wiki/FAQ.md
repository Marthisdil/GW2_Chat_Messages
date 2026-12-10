# FAQ

## If I uninstall the addon, are my macros and settings deleted?

No. Uninstalling, whether through Nexus or by deleting the DLL, only removes
`GW2_Chat_Messages.dll`. The folder `<GW2>\addons\GW2_Chat_Messages\`, with your macros, settings
and backups, stays where it is. If you install the addon again, your macros and settings are
back as you left them. To remove them too, delete that folder yourself. See
[Uninstalling](Uninstalling).

## Do updates keep my macros?

Yes. An update only replaces the DLL; your macros and settings are in their own folder (see
[Files and data](Files-and-Data)).

## What if `macros.json` or `settings.json` gets damaged?

The addon never saves over a file it can't read. At launch it renames the damaged file aside
(`<name>.unreadable-<date>`), loads the copy from the previous save (`macros.json.bak` or
`settings.json.bak`), and tells you in the error window. If the backup can't be read either, your
macros start empty (the **Restore** tab lists your [backups](Backups-and-Restore)), or your
settings go back to the defaults. See [Files and data](Files-and-Data).

## How do I move my macros to another PC?

Copy the whole `GW2_Chat_Messages` folder, or use **Export all** and import the file on the
other PC (see [Import and export](Import-and-Export)).
