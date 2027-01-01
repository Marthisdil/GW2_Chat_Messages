# Files and data

Everything the addon saves is in `<GW2>\addons\GW2_Chat_Messages\`. The addon creates this folder
when it loads.

| File | What it is |
|---|---|
| `macros.json` | Your library: folders, macros, hotkeys, favourites (and the order of the pinned ones), filters, notes, your [chains](Chained-Macros) (in a `"chains"` section), your [scheduled macros](Scheduled-Macros) (in a `"scheduled"` section), your [schedule chains](Schedule-Chains) (in a `"schedule_chains"` section), and the trash bin. A folder from the [macro pack library](Get-Packs) keeps which pack it is, with its version and author. |
| `macros.json.bak` | The previous version of `macros.json`, kept on every save. |
| `settings.json` | Addon settings (listed below the table). Safe to delete (back to the defaults; the "Maps you've been to" list starts over). |
| `settings.json.bak` | The previous version of `settings.json`, kept on every save. |
| `maps.json` | Map names and regions from the GW2 API (in the addon's language) and the API's full list of map ids for the map search. Safe to delete: it's fetched again. |
| `exports\` | Files saved by Export. Created when the addon loads; **Import and export** > **Exports folder** in the toolbar opens it. |
| `imports\` | Put files here to see them in the Import window. Created when the addon loads; **Open imports folder** in the Import window opens it. |
| `backups\` | Copies of your library, named with the date and time in UTC (see [Backups and restore](Backups-and-Restore)). Created when the addon loads. |
| `links\` | Text files linked to macros (when you give just a file name; see [Advanced options](Advanced-Options#text-file-links)). |
| `sounds\` | Your own sounds for scheduled macros, as WAV files (see [Scheduled macros](Scheduled-Macros#your-own-sounds)). Made by **Open sounds folder** in the list of sounds. The addon only reads them, and only from a drive of your PC, not from a network drive. |
| `localization\` | Extra language files (see [Languages](Languages)). |
| `macros.json.v<N>.bak` | Your library as it was before an update changed the file's format. Kept once. |
| `macros.json.unreadable-<date>`, `settings.json.unreadable-<date>` | A damaged file the addon put aside (see below). |

`settings.json` keeps:

- the text size, the language and whether to use your own language files;
- Pie UI's colours, and whether channels show after a macro's name;
- whether you arrange the library by hand, and the **Only active in ...** box;
- whether the trash bin is on, and the backup schedule;
- the quick menu's recently sent macros and how many are listed;
- the quick menu window's settings (keep it open until a send, the idle seconds, Keep it here
  and its spot);
- the on-screen buttons (which macros, folders and chains have one, where, locked or not, and
  whether they're all shown), and which step each [chain](Chained-Macros) is on;
- your [button boxes](Button-Boxes): their names, squares, colours, letters and symbols, place, size, and whether they're shown or
  locked; and the last 10 symbols you picked and which groups of symbols are folded;
- the open boxes of [scheduled macros](Scheduled-Macros) and [schedule chains](Schedule-Chains) (which, where, locked or hidden
  until due, the day each is for, its count, and the stage a schedule chain is at), and whether a sound plays when one is due, which
  one and how loud;
- the maps you've been to;
- whether the welcome was shown, the examples were added and the game keys steps were shown;
- which version's "What's new" you saw last (and whether to show it);
- the **Advanced options** box, and whether a pasted line may clear a picture or file from your
  clipboard;
- waiting until you've finished typing in chat (and its delay);
- which of the macro editor's sections are open, and the last 16 special characters you picked;
- the type, language and sorting you chose in the [Get packs](Get-Packs) window, the stars you gave packs, and the folders you
  didn't want to connect to a pack;
- the name to credit you typed last in the [Share to the pack library](Share-a-Pack) window.

## Saving

- Changes are saved automatically, a moment after you make them, and when the addon unloads.
- Saving is safe against crashes: the new file is written first and then swapped in, and the
  old one is kept as `macros.json.bak` (and `settings.json.bak` for the settings).
- If saving fails, the library window says so and keeps retrying. Check the Nexus log for the
  reason.

## Older and newer versions of the addon

- **After an update**, your library keeps working: every older file is read and brought up to
  date. When the file's format changes, the old file is kept once as `macros.json.v<N>.bak`
  before the first save.
- **If you go back to an older version**, nothing is lost: what it doesn't know (new settings,
  a new channel) is kept and saved back untouched. A line for a channel it doesn't know is
  shown as **? name** in red and isn't sent. While you have [chains](Chained-Macros) or
  [scheduled macros](Scheduled-Macros) or [schedule chains](Schedule-Chains), your library is saved in a newer format, which a version from
  before them opens read-only (below).
- **If your library was saved by a newer version** in a way this one can't fully read, the
  library window says it's **read-only**: you can send your macros, but changes aren't saved,
  so the newer file is never damaged. Update the addon to edit it.
- Each file records which version of the addon saved it.

## For tools that read or write these files

The format of `macros.json` and of exported .json files is described by a
[JSON Schema](https://github.com/Marthisdil/GW2_Chat_Messages/blob/main/docs/macros.schema.json),
so a web editor or converter can check its files before you import them. With
[check-jsonschema](https://pypi.org/project/check-jsonschema/), for example:

```
check-jsonschema --schemafile https://raw.githubusercontent.com/Marthisdil/GW2_Chat_Messages/main/docs/macros.schema.json my-export.json
```

## If `macros.json` can't be read

The addon never overwrites a file it can't read. It renames it aside
(`macros.json.unreadable-<date>`), loads `macros.json.bak` instead, and tells you in the error
window; changes from the last save may be missing. If the backup can't be read either, the
library starts empty: the **Restore** tab lists your backups (see
[Backups and restore](Backups-and-Restore)).

## If `settings.json` can't be read

The addon renames it aside (`settings.json.unreadable-<date>`), uses `settings.json.bak` instead,
and tells you in the error window; changes from the last save may be missing. If the backup
can't be read either, it starts with the default settings. Your macros aren't affected either
way. A `settings.json` you deleted yourself isn't treated as damaged: the addon starts with the
defaults, as before.

## When you uninstall

Uninstalling (in Nexus or by deleting the DLL) never removes this folder: your macros and
settings are still here if you install the addon again. Delete the folder yourself to remove
them (see [Uninstalling](Uninstalling)).

## Backups and moving to another PC

The addon keeps backups in `backups\` on a schedule you choose, or a weekly safety copy if you
leave them off (see [Backups and restore](Backups-and-Restore)).

To move to another PC, copy the whole `GW2_Chat_Messages` folder, or use **Export all** and import the file on the other PC
(see [Import and export](Import-and-Export)).

## Internet use

The addon only goes online for:

- map names, from `https://api.guildwars2.com/v2/maps` (no API key, nothing about you is sent):
  the map you arrive on, when its name isn't saved yet, and the full map list (about 10 short
  requests) on the first run, once a week, when you change the language, after a game update
  (and a day later), and when you click
  **Refresh map list** (an [advanced option](Advanced-Options));
- the [macro pack library](Get-Packs), from GitHub: its list (`packs.json` and `ratings.json` from
  `https://marthisdil.github.io/GW2_Chat_Messages_Macro_Packs/`) the first time you open the **Get packs**
  window after starting the game and when you click **Check for updates**, and a pack's files (from
  `https://github.com/Marthisdil/GW2_Chat_Messages_Macro_Packs/releases/`) when you click **Get this pack** or
  **Update...**, or say **Yes** to connecting a folder.
  Never by itself. Nothing about you or your macros is sent. As with every download, GitHub sees your IP address, and it
  counts how often each pack was downloaded.

No macro and no pack can make it go anywhere else.

**Share to the pack library...** sends nothing itself: it opens a page in your web browser, with the texts you typed in its
address. See [Share a pack](Share-a-Pack).
