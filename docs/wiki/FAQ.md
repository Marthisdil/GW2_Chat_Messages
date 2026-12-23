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
outside that set (★, ♥, ←...) is pasted instead, if the game's chat can show it (a red line in
the editor says so); one it can't show (☀, emoji...) gets a red line and isn't sent (see
[the next question](#how-does-the-addon-send-stars-hearts-and-other-symbols)). A special
character picker for the macro editor is planned.

## How does the addon send stars, hearts and other symbols?

Guild Wars 2 takes characters in two ways:

- **Typed:** each key press reaches the game as one character from your PC's code page, a set
  of about 200 characters (on Western PCs: letters with accents, € and some punctuation). The
  game's window still works the old way, so Windows turns every typed character into that set
  first. ★ or ♥ aren't in it, so they can't be typed: not on your keyboard, and not by an addon.
- **Pasted:** with Ctrl+V the game reads the whole text from the clipboard itself, in full
  Unicode, so ★ arrives as it is.

So the addon types every line it can, and **pastes only the lines that need it**: a line with a
symbol your code page doesn't have, when the game's chat can show every such symbol in it (about
1,130 of them, tested one by one: arrows, stars, hearts, shapes, circled numbers, maths and
technical signs and more; the list is in
[Editing macros](Editing-Macros#pasted-lines)). The macro editor shows a red line under each such
line, so you always know. There's no setting to turn pasting on or off: a line is pasted only
when it can't be sent
otherwise.

Pasting means using your clipboard and pressing Ctrl+V through Windows, which this addon avoids
everywhere else. That's why it's done with care:

- **Your clipboard comes back.** The addon keeps what you had copied, puts the line there for a
  moment, and puts your text back right after the paste (before the line is sent). If your
  clipboard holds a picture, a file or anything that isn't plain text, the addon refuses instead
  of losing it, and tells you. Only if you ticked the advanced option for it does it
  [clear a picture or a file](Advanced-Options#clearing-the-clipboard) instead. (Text copied from
  a web page loses its formatting, not its text.)
- **Nothing in your clipboard history.** The pasted line is marked so Windows' clipboard history
  (Win+V), the cloud clipboard and clipboard managers that honour the mark skip it.
- **Never your own text into chat.** If another program changes the clipboard just before or
  during the paste, the addon stops and sends nothing.
- **Only Ctrl+V, only into its own chat box.** It presses only Ctrl and V, and only when you're
  not holding any key or mouse button (it waits up to 2 seconds for a hotkey's keys to be let
  go), the game is the window in front and the chat box it opened is still open. Ctrl stays down
  for two of the game's frames (the game reads keys once a frame) and is always let go, also if
  something goes wrong. If Ctrl+V does something in your game or Nexus keys, the line is refused.
  Your own Shift, Ctrl and Alt are never pressed or released for you. One limit: if you press
  and hold the left Ctrl key during those few frames, the addon's Ctrl up lets it go too.
- **The chat command is still typed.** Only the message is pasted; `/s `, `/p ` or a whisper's
  name are typed as always, and a pasted message can't start with `/`.

Even pasted, the game doesn't show every character: some (☀, ♫, ⚔, emoji, Greek, Cyrillic)
show as blanks for everyone, so a line with one of those is still refused, with a red line that
names them. The chat box itself may show a pasted symbol as blank while you type: it still shows
once the line is sent.

Blish HUD's Chat Shorts pastes every line, command included, and doesn't check most of the
above; the comparison is in the project's design notes.

