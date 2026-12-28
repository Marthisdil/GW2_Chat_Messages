# FAQ

## If I uninstall the addon, are my macros and settings deleted?

No. Uninstalling, whether through Nexus or by deleting the DLL, only removes
`GW2_Chat_Messages.dll` (or `Chat_Messages.dll`, if you installed it from the Nexus library).
The folder `<GW2>\addons\GW2_Chat_Messages\`, with your macros, settings
and backups, stays where it is. If you install the addon again, your macros and settings are
back as you left them. To remove them too, delete that folder yourself. See
[Uninstalling](Uninstalling).

## Where do I report a problem or suggest a feature?

On GitHub. In game, click the **?** button at the end of the library's toolbar (just before the
gear), then **Report a problem** or **Suggest a feature**. A form opens in the game; the addon fills
in what it knows, shows you all of it, and opens GitHub's form in your browser for you to submit. You
need a (free) GitHub account. See [Reporting a problem](Reporting-a-Problem).

To talk about the addon on Discord, choose **Discord Post** in the same menu, or open
[its post on the Raidcore Discord](https://discord.com/channels/410828272679518241/1580590791758323772).
You need to be signed in to Discord and in the Raidcore server.

## Does the addon send reports or data by itself?

No. A report only goes along when you fill in the form, click **Open it on GitHub** and submit it
there. [What a report contains](Reporting-a-Problem#what-a-report-contains) lists every part.

The addon only goes online for map names and, when you open its [Get packs](Get-Packs) window, for packs.
Neither sends anything about you: see [Internet use](Files-and-Data#internet-use).

## Are there ready-made macros?

Yes. In the library's toolbar, click **Import and export** > **Get packs...** for chains for meta events
and world bosses, and packs from other players. See [Get packs](Get-Packs).

## Do I lose my changes when a pack is updated?

No. A pack is only updated when you click **Update...**, and you see first what would change. A macro you
changed stays as it is unless you tick it, and then a copy of yours goes to the trash bin. Your hotkeys, names,
colours and places are never touched. See [Update a pack](Get-Packs#update-a-pack).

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

## Which special characters can I use in a macro?

Any character in your Windows code page: on a Western PC, letters with accents, – — • … “ ” « »
€ £ © ® ™ ° ± × ½ and a few more. The chart, with each one's Alt code and how to put it into a
macro, is in [Editing macros](Editing-Macros#special-characters). A line with a character
outside that set (★, ♥, ←...) is pasted instead, if the game's chat can show it (a red line in
the editor says so); one it can't show (☀, emoji...) gets a red line and isn't sent (see
[the next question](#how-does-the-addon-send-stars-hearts-and-other-symbols)).

The easiest way to add one is the **Ω** icon beside a line's message: it opens
[a window of characters](Editing-Macros#the-special-character-window) to click.

## How does the addon send stars, hearts and other symbols?

It types every line it can. A line with a symbol your PC can't type (★, ♥, →...) has its message
**pasted** with Ctrl+V instead, if the game's chat can show every such symbol in it; the macro
editor shows a red line under each such line, so you always know.

The addon keeps your clipboard's text and puts it back right after the paste. It presses only
Ctrl and V, only into the chat box it opened, and only while you hold no key or mouse button.
One limit: if you press and hold the left Ctrl key during those few frames, the addon's Ctrl up
lets it go too.

Why it's done this way, what's done to make it safe, when a pasted line is refused and which
symbols work are in [Editing macros](Editing-Macros#pasted-lines).

Blish HUD's Chat Shorts pastes every line, command included, and doesn't check most of the
above; the comparison is in the project's
[design notes](https://github.com/Marthisdil/GW2_Chat_Messages/blob/main/docs/design.md).

