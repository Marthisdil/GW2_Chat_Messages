# Editing macros

Select a macro in the library to edit it on the right. Changes are saved automatically.

A macro has a **title**, one or more **lines**, an optional **hotkey** (see
[Sending macros](Sending-Macros)), a **Favourite** box and a **Pin to Favourites** box (favourites are at the top of the
[quick menu](Sending-Macros#favourites-and-recently-sent)), a **Show a button on the screen**
box (see [On-screen buttons](Sending-Macros#on-screen-buttons); **New** > **Button** in the
toolbar ticks the same box), **where it's active** (see
[Filters](Filters)) and a **note**.

## The editor

From top to bottom:

- **The header:** the macro's name, with **Send now**, **Preview** (see
  [Sending macros](Sending-Macros)) and **...** on the same row. **...** has **Rename**,
  **Duplicate** and **Delete**. Under the name, in grey, in a few words: the folder it's in, its
  hotkey and where it's active, for example "In Examples > Basics. Hotkey Ctrl+F1. Active
  everywhere." A macro inside a [chain](Chained-Macros) also has **Make this the current step**
  here: it makes this macro the one the chain sends next, and sends nothing. A
  [scheduled macro](Scheduled-Macros) has **Open box**, which puts its box on the screen.
- **Schedule**, only for a scheduled macro: its times (see
  [Scheduled macros](Scheduled-Macros#the-schedule)). It has no **Hotkey and favourite** section: its
  **Favourite** and **Pin to Favourites** boxes are under **Where it's active**.
- **Lines (n):** one row per line (see [Lines](#lines)), and **Add line** under them.
- Three sections that fold open and closed, each showing a summary when closed:
  **Where it's active** (see [Filters](Filters)), **Hotkey and favourite**, and **Note**. A
  problem shows in yellow even when its section is closed, like "(the hotkey is shared)" or
  "(can't be active anywhere)". The addon remembers which sections you keep open, for every
  macro.
- **Advanced**, at the bottom, only with [Advanced options](Advanced-Options) ticked: Raw text,
  the hotkey cooldown and the text file link.

![The Advanced section of a macro, with Advanced options ticked](../images/editor-advanced.png)

A folder's details have the same header (with **...** for Rename and Delete), then its level,
what's in it, **Favourite**, **Pin to Favourites**, **Show a button on the screen** and **Where it's active**.

![The Hotkey and favourite section with Favourite, Pin to Favourites and Show a button on the screen ticked](../images/pin-to-favourites-box.png)

## Note

The **Note** section is a box for what the macro is for, or when to use it ("Before each boss,
needs a commander tag"). It's never typed into chat. You see it in grey above the lines when you
hover over the macro in the [quick menu](Sending-Macros#quick-menu), and the library's
[search](The-Macro-Library#search) finds it. A note can have up to 10 lines and 1000 bytes
(about 1000 letters, fewer with accents); it's exported and imported with the macro. A
[chain](Chained-Macros#a-chains-note) can have a note too.

![A macro's editor with a note](../images/editor-note.png)

## Duplicate

Right-click a macro in the library > **Duplicate** to make a variant of it. The copy goes right
below it and is selected, named "Hello (2)" (a copy of "Hello (2)" is "Hello (3)", or the next
free number). It has the same lines, filters, cooldown and note. It has **no hotkey** (a hotkey
belongs to one macro), isn't a favourite, and isn't linked to a text file. Folders can't be
duplicated.

![The ... menu in the editor's header](../images/editor-more-menu.png)

## Lines

Each line is one chat message, sent to its own channel. When the macro is sent, the lines go
out one after another, in order. A macro can have up to 50 lines.

There are two ways to edit lines. Switching between them loses nothing.

### Send one line at random

Tick **Send one line at random** (just above the lines) and the macro sends **one** of its lines
each time, instead of all of them: good for greetings and thank-yous with some variety. Say it
has 5 lines: each send picks one of the 5.

- It never sends the same line twice in a row, so with two lines they take turns.
- Empty lines are never picked. Each line keeps its own channel.
- Every line is still checked on every send: if one is too long or a whisper has no name, the
  macro isn't sent and the error says which line, even if that line wasn't going to be picked.
- **Split into two lines** isn't offered in this mode (half a message could be picked): shorten
  a long line instead.
- The library and the quick menu show `random (5)` after its name, and after a send the status
  line and the [Send log](Sending-Macros#send-log) say which line went ("Sent line 3 of 5").
- To share it, export it as a **.json** file: a .txt file only keeps the lines (see
  [Import and export](Import-and-Export)).

The starter library has one to try: Examples > Basics > **Welcome (random)**.

A macro in a [chain](Chained-Macros) doesn't have this box: a chain's step always sends all its
lines.

![The editor with Send one line at random ticked, and the tag in the library](../images/random-line.png)

### Editing the lines

Each line is one row: a grab handle, its number, a channel dropdown, the message box, its
**Ω** icon for [special characters](#the-special-character-window), its
[character count](#the-199-character-limit), arrows to move it up or down, and **X** to remove
it. Drag a line by its handle (the dots at the start of the row) to move it: a line shows where
it will go, and the tooltip says "Above line 2" or "Below line 3". The arrows do the same one
step at a time. A whisper line has its **Recipient** box in the row, and a squad line its **Broadcast** box
and, once that's ticked, who gets the broadcast.
In a narrow window the message box gets a row of its own. **Add line** adds one at the end, on
the same channel as the last line.

![A macro's lines](../images/macro-editor-lines.png)

![Dragging a line by its handle, with the drop line and the tooltip](../images/line-drag.png)

| Channel | Command | Notes |
|---|---|---|
| Current | (none) | Whichever channel chat opens on. Game commands like `/wave` go here. |
| Say | `/s` | |
| Map | `/m` | |
| Party | `/p` | |
| Squad | `/d` | Has a **Broadcast** box, see below. |
| Team | `/t` | PvP and WvW team chat. |
| Guild | `/g` | Your represented guild. |
| Guild 1–6 | `/g1` … `/g6` | A guild slot. |
| Whisper | `/w` | Has a **Recipient** box. |
| Reply | `/r` | Replies to the last whisper. |
| Emote | `/e` | |

- **Whisper:** type a character or account name in **Recipient** (at most 29 characters; a
  longer recipient gets a red note and the line isn't sent).
- **Squad broadcast:** tick **Broadcast** on a squad line. It's only sent as a broadcast while
  you're the commander, or [a lieutenant who says so](Sending-Macros#broadcast-as-a-lieutenant); otherwise it's a
  normal squad message. It needs the Squad Broadcast chat key (see [Installation](Installation)).

### Broadcast to a subgroup

Next to a ticked **Broadcast** box, pick who gets it: **Whole squad**, or **Subgroup 1** to
**Subgroup 15**. Only that subgroup gets the broadcast.

![The dropdown next to Broadcast, with Subgroup 3 picked](../images/broadcast-subgroup.png)

- The subgroup is written at the start of the message: `/3 Move to B`. You can type it there
  yourself, and the dropdown follows. The game takes it out, so nobody sees the `/3`.
- It has to be at the very start, from `/1` to `/15`, with a space after it. Anything else is
  ordinary text.
- **When you can't broadcast**, the subgroup is left out and the line goes out as a normal squad
  message, which the **whole squad** sees.
- A line with only a subgroup and no message is empty, so it isn't sent.
- Unticking **Broadcast** or picking another channel takes the subgroup out of the message.
- A [placeholder](Placeholders) can't pick the subgroup: a macro with `/{random 1 5} Go` isn't sent.

### Raw text

> **Advanced option:** only with **Advanced options** ticked on the addon's options page; see
> [Advanced options](Advanced-Options). Pick it in the editor's **Advanced** section, under
> **Edit the lines as:**.

Type one message per row, the way you'd type it in game:

```
/s Hello everyone!
/w [Some Name] Thanks for the help.
/d ! Stack on the commander
/g2 Guild missions in 5 minutes
Just a line in the current channel
```

![The lines as Raw text and the "Will send" list](../images/macro-editor-raw.png)

- `/w [Name] message` whispers to Name.
- `/d ! message` is a squad broadcast, and `/d ! /3 message` one to subgroup 3.
- A row without a known channel command goes to the current channel, as typed.
- German, French and Spanish commands work too (`/sagen`, `/karte`, `/dire`, `/carte`, `/mapa`,
  `/gruppe`, `/groupe`, `/grupo`, ...).
- Below the box, **Will send:** shows how the rows were understood.

## The 199-character limit

GW2 chat takes at most 199 characters per message, counting the channel command. Next to each
message box a counter shows `23/199`. It turns **yellow from 150** and **bright red from 180**,
so you see the limit coming. A line over 199 gets a red line under it, "Over 199 characters: this
line won't be sent", and is refused. In Raw text the count is next to each row of **Will send**. If a line has
placeholders, the count is shown with "~", because the real length is only known when it's sent.

### Splitting a long line

(Not in a macro that [sends one line at random](#send-one-line-at-random).)

Under a line that's too long, **Split into two lines** moves the end of the message to a new line
under it, on the same channel (a whisper keeps its recipient, a squad line its **Broadcast** box
and subgroup).
It breaks at the last space that fits, so words stay whole. It never breaks inside `{ }` (a
placeholder) or `[ ]` (a chat link), and never so the new line starts with `/`, which the game
would read as a command. A message with no space where it's needed is cut after the last
character that fits. If the new line is still too long, split it again. A macro already at its
line limit says so instead. In Raw text, just start a new row.

On the **Current** channel, a command at the start of the line (like `/e` for an emote) stays on
the first line only: the new line is plain chat in whichever tab is open. Add the command to it
yourself if you want both lines as emotes.

![A line over 199 characters with its Split into two lines button](../images/split-long-line.png)

## Special characters

The game only takes typed characters from your Windows **code page**: the set of about 200
characters your PC's language setting gives the keyboard. On most Western PCs that's "Western
European" (Windows-1252): letters with accents, – , “ ” , €, © and a few dozen more. The addon
types every character of that set as written.

A character outside it, like ★, ♥ or → on a Western PC, can't be typed into chat. A line with
one is **pasted** instead, if the game's chat can show every such character in it (see
[Pasted lines](#pasted-lines)). A character the game can't show even pasted, like ☀, ☺ or an
emoji, can't be sent at all: a red line under the line names it (for example "☀ (U+2600)"), and
**Preview** and **Send now** say the same. Take it out, use one from the charts below, or answer
**Yes** to the question at the end of that red line, "Replace characters that can't be sent with
a space?": each character it names becomes a space (spaces left at the start or end are
removed), and the line can be sent. ★, é and the other characters that can be typed or pasted
stay as they are. If that would make the message start with `/` (a chat command), or pick a broadcast's
subgroup, nothing is replaced: take those characters out yourself. **No** leaves the line as it is (it still won't be sent) and hides the
question until you change the line's text. How
pasting works and why it's done this way is under [Pasted lines](#pasted-lines).

### Characters you can use (Western PCs)

Everything in this chart is in Windows-1252 and shows in the game's chat at the smallest and the
largest chat font size (tested in game, 2026-12-10). Every one counts as one of the 199
characters.

| Group | Characters | Alt code (hold **Alt**, type the number on the **number pad**, let go of Alt) |
|---|---|---|
| Dashes and dots | – — • … | 0150 0151 0149 0133 |
| Quotes | “ ” ‘ ’ „ ‚ « » ‹ › | 0147 0148 0145 0146 0132 0130 0171 0187 0139 0155 |
| Marks | † ‡ § ¶ ¿ ¡ | 0134 0135 0167 0182 0191 0161 |
| Money | € £ ¥ ¢ | 0128 0163 0165 0162 |
| Signs | © ® ™ ° | 0169 0174 0153 0176 |
| Maths | ± × ÷ ½ ¼ ¾ ² ³ ¹ ‰ µ | 0177 0215 0247 0189 0188 0190 0178 0179 0185 0137 0181 |
| Letters with accents | à á â ä å æ ç è é ê ë ñ ö ø œ ß ü | 0224 0225 0226 0228 0229 0230 0231 0232 0233 0234 0235 0241 0246 0248 0156 0223 0252 |

Capital letters with accents work too (for example É is 0201, Ü is 0220).

**Leave these out:** `ˆ ˜ ¤ · ¸ ƒ ÿ` (Alt 0136, 0152, 0164, 0183, 0184, 0131, 0255) are in
Windows-1252, so the addon types them, but the game's chat font has no picture for them: they
show as a blank space (`¤` shows only at the smallest font size, `¸` only, barely, at the
largest). Other players most likely see the same blank. The capital `Ÿ` (0159) shows.

**Other PCs:** the chart is for Western European Windows. A PC set to another language has
another set: a Central European PC (Polish, Czech, Hungarian...) can type č ř ž ł ő but not
some of the Western ones. A macro shared between such PCs may be refused on one of them, with the
same red line. Cyrillic, Japanese and colour emoji don't show in the game's chat on any PC.

### The special character window

Click the **Ω** icon beside a line's message box. A small window opens with over 700 characters
the game's chat can show.

- **Click a character** to put it into the message, right where the text cursor is. If you had
  text selected, the character replaces it. The window stays open, so you can click several, or go
  on typing. **Ctrl+Z** takes the last one out again.
- **Recent** at the top has the last 16 you picked.
- The **tabs** are Punctuation, Money and signs, Maths, Arrows, Shapes, Symbols, Numbers, Letters,
  Lines and blocks, and CJK. If your PC can't send anything from a tab, the tab isn't shown.
- **Hover a character** to see it large, with its name (in English), its code and how it gets into
  chat on your PC: its **Alt code** if it has one, or "Pasted into chat". Each one counts as 1 of
  the 199 characters.
- **A yellow dot** means a line with it is [pasted, not typed](#pasted-lines). A greyed character
  can't be sent from your PC.
- To close it, press **Escape**, click the icon again, or click anywhere else.

![The special character window with the Symbols tab open and a character's tooltip](../images/special-characters.png)

**"?" in the message box:** the box's font doesn't have most of these characters, so it shows a
**?** for them. The **In chat:** line under the box shows the real ones, and those are what's sent.

**What isn't in it:** political and religious symbols (such as ☭, ☪ and ☦). They can upset people
in a shared chat, so the window doesn't offer them. ☮ and ☯ are there. It also only
has characters I tested in the game's chat, so some letters your PC can type (such as č or ő)
aren't in it. You can still type or paste those into a message yourself.

**The fonts it uses:** the window and the **In chat:** line draw these characters with a small font
built into the addon. I made it from two open source fonts, with thanks to their authors:

- [JuliaMono](https://github.com/cormullion/juliamono) by [cormullion](https://github.com/cormullion)
  (Copyright (c) 2020 - 2023, cormullion, with Reserved Font Name JuliaMono), for almost all of the
  characters;
- [M PLUS 1p](https://github.com/google/fonts/tree/main/ofl/mplus1p) by the M+ Project Authors
  (Copyright 2016 The M+ Project Authors), for the Chinese, Japanese and Korean punctuation.

Both are under the [SIL Open Font License 1.1](https://openfontlicense.org), and so is the font made
from them, called "Chat Symbols". The full licences:
[JuliaMono](https://github.com/Marthisdil/GW2_Chat_Messages/blob/main/resources/fonts/LICENSE-JuliaMono.txt),
[M PLUS 1p](https://github.com/Marthisdil/GW2_Chat_Messages/blob/main/resources/fonts/LICENSE-MPLUS1p.txt).
It only changes how the characters look in the addon: in chat, everyone sees the game's own font.

### Other ways to put them into a macro

- **Alt codes:** click into the line's text, hold **Alt**, type the four digits on the number pad
  (with Num Lock on), then let go of Alt.
- **Copy and paste:** copy the character from this page (or from Windows' **Character Map**) and
  press **Ctrl+V** in the line's text. That's your own paste into the editor; it has nothing to do
  with how the addon sends.
- **Raw text:** the same works in the Raw text editor, or in a `.txt` file you import.

If an Alt code gives a different character than the chart says, copy and paste it instead, and
please [report it](Reporting-a-Problem).

### Pasted lines

The game's chat can show more than your keyboard's set: arrows, stars, hearts, shapes, circled
numbers and about 1,130 other symbols, tested one by one at the smallest and the largest chat
font size. A line with any of them is sent by **pasting** its message instead of typing it.
There's nothing to turn on: only lines that need it are pasted, every other line is typed as
always.

Under each such line the editor shows a red line: "This line will be pasted into chat, not
typed: it has ★ (U+2605), which can't be typed on this PC..." (the red line itself shows
"?" for the character). Its **Why?** link opens this section. **Preview** says "(the message is
pasted with Ctrl+V, not typed)".

![A line with ★ and its red "will be pasted" line with the Why? link, and a line with ☀ whose red line asks to replace it with a space](../images/editor-pasted-line.png)

**Why paste?** Guild Wars 2 takes characters in two ways:

- **Typed:** each key press reaches the game as one character from your PC's code page, a set
  of about 200 characters (on Western PCs: letters with accents, € and some punctuation). The
  game's window still works the old way, so Windows turns every typed character into that set
  first. ★ or ♥ aren't in it, so they can't be typed: not on your keyboard, and not by an addon.
- **Pasted:** with Ctrl+V the game reads the whole text from the clipboard itself, in full
  Unicode, so ★ arrives as it is.

So the addon types every line it can, and pastes only the lines that need it. There's no setting
to turn pasting on or off.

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
names them.

What happens when it's sent:

1. Chat opens with your Chat key, and the channel command (`/s `, a whisper's name) is typed as
   always.
2. Your clipboard's text is kept, and the message is put on the clipboard (marked so Windows'
   clipboard history and the cloud clipboard skip it).
3. Once you hold no key or mouse button, the addon presses **Ctrl+V** (Ctrl held for two of the
   game's frames), only if the game is in front and its chat box is still open.
4. Your clipboard's text is put back at once, then the line is sent with Enter.

A pasted line can't be sent when:

- your **clipboard holds a picture, a file** or anything that isn't plain text (it would be
  lost): copy some text, or clear the clipboard, and send again, or let the addon
  [clear it for you](Advanced-Options#clearing-the-clipboard) (an advanced option);
- **Ctrl+V is one of your keys** in the game or in Nexus: give that action another key. The
  addon reads your game keys from the file the game writes when you click **Save Bindings**
  (Options > Control Options), again at every send, so save them after changing a key (see
  [Game keys](Game-Keys));
- you **hold a key** for more than 2 seconds after starting it (let go of the hotkey);
- its message **starts with `/`**: pick the channel in the list instead of writing the command;
- a **whisper's name** has such a character (names are always typed).

The error says which. The chat box may draw a pasted symbol as blank while it's in the box: it
still shows once sent (the box uses the largest font size's characters).

**The symbols that are pasted** (on a Western PC; ı Ł ł are typed on a Central European one):

| Group | Examples |
|---|---|
| Stars, hearts, cards, weather | ★ ☆ ♥ ♡ ♠ ♣ ♦ ♪ ♩ ☁ ☂ ☃ ☠ ☮ ☯ ☢ ☣ ☘ ☚ ☛ ☜ ☞ ♀ ♂ ♜ ♟ |
| Shapes | ■ □ ▲ △ ▶ ▼ ◀ ◆ ◇ ○ ● ◎ ◐ ◑ ▪ ▫ ◢ ◣ ◤ ◥ (all of U+25A0-25FF but ◯) |
| Arrows | ← ↑ → ↓ ↔ ↕ ⇐ ⇒ ⇔ ↖ ↗ ↘ ↙ (all of U+2190-21FF but ↨ ↩ ↪) |
| Circled and bracketed | ① ② ③ ⑳ ⑴ ⒜ Ⓐ ⓐ ⓿ (all of U+2460-24FF but ⓵ to ⓾) |
| Maths | ∞ √ ≈ ≠ ≤ ≥ ∑ ∏ ∫ ∂ ∆ ∇ ∈ ∩ ∪ ⊂ ⊃ ⊕ ⊗ ⊥ (nearly all of U+2200-22FF) |
| Technical | ⌂ ⌘ ⏎ ⏩ ⏪ ⏸ ⏹ ⏺ ⌨ ⎋ (most of U+2300-23FF) |
| Punctuation and letterlike | ‼ ‽ ※ ′ ″ ‣ ℃ ℉ № ℗ ℠ Ω K ℮ |
| Subscripts | ₀ ₁ ₂ ₃ ₄ ₅ ₆ ₇ ₈ ₉ ₊ ₋ ₌ ₍ ₎ ⁴ ⁻ ⁿ |
| Box drawing (the low ones) | ─ ━ ┌ ┐ ┬ ═ ╔ ╗ ╭ ╮ ╱ ╲ ╳ ▁ ▂ ▃ ▄ ▅ ▆ ▇ |
| CJK punctuation | 、 。 「 」 『 』 【 】 〈 〉 《 》 〜 |

The complete list is in the project's
[character reference](https://github.com/Marthisdil/GW2_Chat_Messages/blob/main/docs/reference/gw2-chat-characters.md#pasted-every-character-session-ag-2026-12-12).
Not on it, so refused even pasted: ☀ ☺ ♫ ⚔ ⚡, Dingbats (✓ ✔ ❤), emoji, Greek, Cyrillic, most
currency signs, fractions, and the tall box and block characters (│ █).

## Chat links

Waypoint, item and other chat links (like `[&BDAEAAA=]`) work as they are: paste them into the
message, and the game turns them into links when it's sent.

## Text file links

A macro can be kept in step with a `.txt` file, so you can edit it in Notepad while the game
runs. This is an advanced option: it only shows when **Advanced options** is ticked on the
addon's options page. See [Advanced options](Advanced-Options#text-file-links).

## Placeholders

Words in `{ }` like `{time}` or `{map}` are filled in when the message is sent. Hover over
**Placeholders (?)** in the editor for the list, or see [Placeholders](Placeholders).

## Credits

- The chat commands in the English, German, French and Spanish clients are facts I learnt from
  [Chat Shorts](https://github.com/agaertner/bhm-chat-macros), the [Blish HUD](https://www.blishhud.com)
module by Nekres. No code was copied.
- Research on which characters the chat can show started from
  [MithranArkanere's Charset page](https://wiki.guildwars2.com/wiki/User:MithranArkanere/Charset)
  on the [Guild Wars 2 Wiki](https://wiki.guildwars2.com/), then was tested in game.
- The special character window's fonts: see [above](#the-special-character-window).
