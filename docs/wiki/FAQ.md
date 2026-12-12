# FAQ

## If I uninstall the addon, are my macros and settings deleted?

No. Uninstalling, whether through Nexus or by deleting the DLL, only removes
`GW2_Chat_Messages.dll`. The folder `<GW2>\addons\GW2_Chat_Messages\`, with your macros, settings
and backups, stays where it is. If you install the addon again, your macros and settings are
back as you left them. To remove them too, delete that folder yourself. See
[Uninstalling](Uninstalling).

## Where do I report a problem or suggest a feature?

On GitHub. In game, click the **?** button at the end of the library's toolbar (just before the
gear): **Report a problem** opens the bug report form, **Suggest a feature** the idea form. You
need a (free) GitHub account to send one. See [Reporting a problem](Reporting-a-Problem).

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
outside that set (★, ♥, emoji...) gets a red line in the editor and isn't sent. A special
character picker for the macro editor is planned.

## Why can't I send stars, hearts and other symbols when Blish HUD can?

Guild Wars 2 takes characters in two ways:

- **Typed:** each key press reaches the game as one character from your PC's code page, a set
  of about 200 characters (on Western PCs: letters with accents, € and some punctuation). The
  game's window still works the old way, so Windows turns every typed character into that set
  first. ★ or ♥ aren't in it, so they can't be typed: not on your keyboard, and not by an addon.
  (An early version tried, and the game read other characters instead; č even acted as Enter.
  That was fixed by refusing such lines.)
- **Pasted:** with Ctrl+V the game reads the whole text from the clipboard itself, in full
  Unicode, so ★ arrives as it is. That's what Blish HUD's Chat Shorts does: it puts each line on
  your clipboard and presses Ctrl+V for you.

This addon types and never uses your clipboard to send, because pasting a macro means:

- **Taking over your clipboard.** Whatever you had copied is replaced while the macro is sent. A
  tool can put text back afterwards, but not always an image or a copied file (Chat Shorts only
  puts text back).
- **A risk of pasting the wrong thing.** If the timing goes wrong, or another program changes
  the clipboard in between, the game pastes what's on it, which could be something you copied
  yourself (even a password) into a public chat.
- **Clipboard history.** Windows' clipboard history (Win+V) and clipboard managers would record
  every line you send.
- **Pressing keys through Windows.** Chat Shorts presses Ctrl+V the way a real keyboard does.
  Keys pressed that way can mix with the ones you're holding, which is how some macro tools leave
  keys stuck. This addon only sends keys to the game's window and never presses or releases your
  Ctrl, Shift or Alt (see [Safety and troubleshooting](Safety-and-Troubleshooting#how-sending-stays-safe)).

Even pasted, the game doesn't show every character: some (☀, ♫, ⚔, emoji, Cyrillic) show as
blanks or boxes for everyone.

I tested other ways to send the symbols the game can show (arrows, stars, hearts, shapes,
circled numbers) in December 2026: none works. The game takes no other kind of typed message
for them, and it only pastes on a real Ctrl+V key press, which this addon will never fake (that
would mean pressing keys for you, as above). So characters your PC's code page doesn't have
can't be sent by this addon: use the characters in the
[chart](Editing-Macros#special-characters).
