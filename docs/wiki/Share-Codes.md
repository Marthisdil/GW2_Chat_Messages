# Share codes

A share code is a macro (a [scheduled](Scheduled-Macros) one too), a folder, a
[chain](Chained-Macros) or a [schedule chain](Schedule-Chains) as **one line of text**. Copy it,
paste it into Discord, and your friend pastes it into their Import window. No file to send, no
website in between: everything is in the code itself.

![Clip: a macro is copied as a share code, and a friend's code is pasted, checked in the preview and added](../images/clip-share-codes.gif)

## Share something

1. In the library, right-click the macro, folder or chain.
2. Pick **Export** > **Copy share code**.
3. Paste it into Discord (or a mail, or anywhere that takes text).

![The message after Copy share code](../images/share-code.png)

The message at the top of the library says how many characters the code has:

- **Up to 2,000 characters** fits in one Discord message. That's most macros, and many chains.
- **Longer** codes are copied too, but don't fit in one Discord message, and the message says so.
  Send a file instead: right-click > **Export** > **Save as a .json file** (see
  [Import and export](Import-and-Export#export)).
- A code can have at most 262,144 characters (256 KB). For anything bigger, only the file works.
- No code fits in the game's own chat, where a message has at most 199 characters.

To share it with every player and not only with a friend, put it into the pack library: see [Share a pack](Share-a-Pack).
Its form takes a share code of up to 60,000 characters.

## Use a code you got

1. Copy the **whole** code, from `CHATMSG` to its end, and nothing else.
2. Open **Import and export** > **Import...** in the library and click **Paste from clipboard**.
3. Check the [preview](Import-and-Export#3-check-the-preview) as for any import, and click
   **Import selected**.

Nothing changes in your library before that click, and **Undo import** puts it back.

![The Import window after Paste from clipboard, with the code's preview](../images/share-code-paste.png)

## What's in a code

| In the code | Not in the code |
|---|---|
| Names, folders and their order | Hotkeys |
| Every line with its channel, whisper recipient and squad broadcast tick | Notes, on macros and on chains |
| [Filters](Filters) (game modes and maps) | [Text file links](Advanced-Options#text-file-links) |
| A [scheduled macro's](Scheduled-Macros) times (in the reader's own local time) and its own [sound](Scheduled-Macros#a-sound-when-its-time) | Whether a scheduled macro's or schedule chain's box is open |
| A [schedule chain's](Schedule-Chains) stages, their timers and its start time (in the reader's own local time) | |
| Folder colours | Favourites, on-screen buttons, a chain's current step |
| Cooldown and [Send one line at random](Editing-Macros#send-one-line-at-random) | The addon's internal ids and your addon's version |

**Whisper recipients are in it**, because they're part of the line: look before you post a macro
that whispers someone.

Notes stay out for two reasons: they're for yourself and never sent, so you may not want to pass
them on, and they often make a chain's code too long for Discord. To share a macro with its note,
send a .json file.

A code isn't secret or encrypted. Anyone who has it can read what's inside.

## How a code is made and read

You don't need this to use codes. It's here if you'd like to check one yourself, or write a tool
that makes them.

A code has two parts:

```
CHATMSG1:eyJmb3JtYXQiOjEs...
|      | |
|      | +-- the contents, in base64
|      +---- the version of the code (1)
+----------- says it's a code of this addon
```

### Encoding

1. The macro, folder or chain is written as JSON, in the same format as an
   [exported file](Import-and-Export#export), without what's in the right column above. It's
   written compactly, with no spaces or line breaks between the fields, as UTF-8.
2. Those bytes are written in **base64**: every 3 bytes become 4 characters from `A-Z`, `a-z`,
   `0-9`, `+` and `/`, and `=` fills up the last group (the standard alphabet of
   [RFC 4648](https://www.rfc-editor.org/rfc/rfc4648#section-4), not the one for web addresses).
   So a code is about a third longer than its JSON.
3. `CHATMSG1:` goes in front.

It isn't compressed or encrypted, and there's no checksum.

### Decoding

The addon refuses a code at the first step that fails, and then imports nothing:

1. Spaces and line breaks around the text are ignored. It's a share code if it starts with
   `CHATMSG` and a digit (capital letters matter).
2. Anything over 262,144 characters is refused before it's read any further.
3. The number up to the `:` is the version. A version above 1 is refused with "It was made by a
   newer version of the addon".
4. The rest is decoded as strict base64. Spaces, tabs and line breaks inside are skipped (mail
   programs wrap long lines). Any other character, a missing or extra `=`, or a length that isn't
   a multiple of 4 means the code is damaged.
5. The result must be complete, correct JSON. A code that was cut off anywhere fails here or in
   step 4.
6. It's then read exactly like an exported file, with the same
   [limits](Import-and-Export#limits). A hotkey or a text file link that someone put into a code
   by hand is dropped, also with **Keep hotkeys** ticked.
7. The preview shows what's in it.

### An example

This macro is called `Hello` and says "Hello!" in Say:

```
CHATMSG1:eyJmb3JtYXQiOjEsInJvb3QiOnsiY2hpbGRyZW4iOlt7ImxpbmVzIjpbeyJjaGFubmVsIjoic2F5IiwibWVzc2FnZSI6IkhlbGxvISJ9XSwibmFtZSI6IkhlbGxvIiwidHlwZSI6Im1hY3JvIn1dfX0=
```

Decoded, it's:

```json
{"format":1,"root":{"children":[{"lines":[{"channel":"say","message":"Hello!"}],"name":"Hello","type":"macro"}]}}
```

To look inside a code yourself, copy it and run this in PowerShell on your PC:

```powershell
[Text.Encoding]::UTF8.GetString([Convert]::FromBase64String((Get-Clipboard -Raw).Trim().Substring(9)))
```

The fields are described in the format's
[JSON Schema](https://github.com/Marthisdil/GW2_Chat_Messages/blob/main/docs/macros.schema.json).

## If a code doesn't work

| The Import window says | What to do |
|---|---|
| The code is damaged or only part of it was copied. | Copy the whole code again, without the text around it. If it was split over two Discord messages, ask for a file. |
| It was made by a newer version of the addon. | Update the addon. |
| It's too big. | Ask for a .json file. |
| Your friend sees one macro full of odd text. | Their addon is older than share codes. They need to update it. |
