# Pictures and clips without the game

`DocPictures.exe` takes the pictures for the README and the wiki, and makes short clips, without
the game. It loads the real addon DLL with a stand-in for Nexus (`FakeNexus.*`), fills in the
screenshot mode's made-up library, and runs a script that clicks, types and takes the pictures. So
they show the addon's real windows, not drawings of them.

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File tools\doc_pictures\run.ps1 -Script library-window
```

Without `-Script` it runs them all. The results go to `build\doc_pictures\out\`. Look at them, then
copy the good ones to `docs\images\` by hand (`docs/screenshots.md` says what each has to show). The
clips' scripts start with `clip-` (`docs/videos.md`, which also says when a feature needs a new one and
how to make it).

A script with `due` or `started` needs `clock` before `load`: from 23:00 to 00:20 the times would run past
midnight, and the script stops.

It needs Visual Studio, `ffmpeg` on the PATH (for clips) and Nexus installed on the PC. Nothing is
sent, and the player's files, clipboard, keyboard and the internet are out of its reach (the top
of `FakeNexus.h`).

## What it can't show

- The game itself: chat, the map, other players.
- Nexus' own windows (its options, keybinds and alerts) and its bar with our icon. Our own page in Nexus' options can be shown
  (`open options`), and the menu on our icon (`open iconmenu`): only what the addon draws, with nothing of
  Nexus around it.
- A send that worked: every send is refused.

Never make such a picture up. Those are taken in the game.

## Nexus' look

Nexus' fonts and colours are read from the Nexus on the PC at each run. They're not ours to share, so
don't add them to the repository. A newer Nexus may keep them elsewhere: then the program stops and
says so (`ReadNexus` in `FakeNexus.cpp`).

## Files

`files/` has what the import and export pictures need. `make_files.py` writes the made-up Blish HUD
macros, the made-up pack with two versions and a folder that's too big for a share code (its first lines say what's what). `end-of-dragons.json`
(CC BY 4.0) and `ratings.json` are copies from the
[macro pack library](https://github.com/Marthisdil/GW2_Chat_Messages_Macro_Packs), so taking a
picture never counts as a download there. `FILE` in a script is seen from the `scripts` folder.

`map-ids.json` has the ids of the game's maps (`https://api.guildwars2.com/v2/maps`, 2026-12-27),
`maps-de.json` the names of the pictures' maps in German (the same address with `lang=de`, 2026-12-27),
`nexus-keybinds.json` a few made-up Nexus keybinds, `nexus-keybinds-clash.json` one on a macro's hotkey, and `nl.json` the start of a made-up translation.

## Scripts

One command a line, `#` starts a comment, texts with spaces go in quotes. A script stops at the first
thing that isn't as it says, and leaves a picture ending in `_failed.png`. So a picture whose screen
has changed fails instead of coming out wrong: use `expect` for what it has to show.

Before `load`:

| Command | What it does |
|---|---|
| `screen W H` | The screen's size in pixels |
| `scale N` | Everything N times as big. All other numbers in a script are for scale 1 |
| `setup "2. The library window"` | The library and settings of that group in `docs/screenshots.md` |
| `map ID` | Where the player is (50, Lion's Arch, without it) |
| `setting NAME "JSON"` | One of `settings.json`'s settings, instead of the set-up's |
| `buttonbox "NAME" X Y COLUMNS SQUARE "ITEM"...` | A button box that's there from the start, with a square for each item: `"WvW rally"`, or with its label and colour `"WvW rally\|WR\|blue"`. `SQUARE` is the squares' size (28 to 56) |
| `sound "FILE" SECONDS` | A silent WAV file in the player's `sounds` folder |
| `file "WHERE" "FILE"` | A file of ours in the addon's folder, like `"imports/Alex.json"`. `no_documents/` in it is the player's Documents |
| `maplist "FILE"` | The ids of every map, for "Map list: N maps" (`files/map-ids.json`). Without it the list only has the few maps the pictures name |
| `savedkeys` | The player has saved their game keys (Save Bindings): the game's own, but for Autorun |
| `nochatkey` | The game's Chat key isn't set in Nexus (it is without this) |
| `opens` | The addon is told that a web page or folder it opens did open, for what it shows then. Nothing is opened; without this it's told so |
| `gamefolder` | The addon's folder is in `C:\Users\Public\Games\Guild Wars 2`, which must not be there yet and is deleted at the end. For a picture that shows a path: the work folder's has your Windows user name in it |
| `clock HH:MM` | It's that time of the day for the addon (24 hours), as if the PC were in another time zone. It waits for an early moment in a minute (up to 20 seconds) |
| `due "MACRO"` | That scheduled macro's box is due when the next minute begins. A schedule chain's: its second stage's first message is |
| `started "MACRO"` | That scheduled macro's run began this minute, every 15 minutes: its box counts down. A schedule chain's event begins this minute: its box can be started |
| `serve "ADDRESS" "FILE"` | The addon gets this file when it downloads from an address that ends like that (`"packs.json"`). Every other download fails. Also after `load`, for a newer file |
| `background "FILE"` | A picture behind everything, instead of the plain one |
| `load` | Loads the addon |

After it:

| Command | What it does |
|---|---|
| `open library`, `menu` or `settings` | As with its key |
| `open options` | Our page in Nexus' options, as a window without a title called `##options_page` |
| `open iconmenu` | The menu a right-click on our icon opens, where the mouse is |
| `chat open`, `chat closed` | The addon is told that the game's chat box is open, or not: for what it shows then. The box itself is the game's, so it's never drawn |
| `place "WINDOW" X Y [W H]` | Moves a window, and sizes it |
| `move PLACE`, `click PLACE`, `rightclick PLACE` | The mouse |
| `drag PLACE to PLACE` | With the left button. `hold` instead of `drag` keeps it down for a picture, until `drop` |
| `park` | The mouse goes off the screen |
| `wheel N`, `type "TEXT"`, `key NAME` | `key ctrl+a`, `ctrl+z`, `enter`, `escape`, `down` ... |
| `clipboard "FILE"` | That file's text is on the clipboard: the addon's own here, never the PC's. **Copy share code** and Ctrl+C use the same one |
| `typetime SECONDS` | Types the first full minute that's at least that far away, like `7:15 pm`: for a scheduled macro that has to become due |
| `press F1` | A key pressed in the game, `F1` to `F12`: for the addon's hotkeys, not for its text boxes |
| `wait MS`, `waitfor "TEXT" SECONDS` | Time passes as it does in the game |
| `expect "TEXT"`, `never "TEXT"` | Stops unless the text is, or isn't, on the screen. Behind another window or a tooltip isn't enough for `expect`, but too much for `never` |
| `pointer on` | Shows the mouse in pictures (a clip always does) |
| `playmark` | A plain play mark in the middle, over everything: for a picture that links to a video |
| `shot FILE [pad N] ["WINDOW"...]` | A PNG of the screen, or just around those windows |
| `shot FILE at X Y W H` | A PNG of that part of the screen |
| `record FILE [WIDTH [smooth]]`, `caption ["TEXT"]`, `stop` | A clip, 30 frames a second. A name ending in `.gif` makes a GIF: 12.5 frames a second and `WIDTH` pixels wide (960 without it). `smooth` is for a clip with a colour wheel: a GIF has 256 colours, and this hides the steps between them, in a bigger file |
| `pause`, `resume` | The clip leaves out what happens in between, like a long wait |
| `view X Y WIDTH [MS]`, `view all [MS]` | The part of the screen a clip shows, for a closer view; its height follows. It moves there in 0.7 seconds, or in `MS`; before `record`, the clip starts with it. The caption keeps its size |
| `card [icon] "TITLE" ["TEXT"...] [small "TEXT"]`, `card` | A title or an end card over everything, with the addon's icon; `small` is wrapped. `card` alone takes it away |
| `texts` | Lists every text and window on the screen, to write a script with |

A `PLACE` is `at X Y`, or a text on the screen: `"New"`, and after it any of `in "WINDOW"`, `nth N`
(from the top), `left` or `right` (just beside it, for a tick box), `by X Y` and `partly` (the text
may be a part of a longer one). A `WINDOW` is its title, a part of its name in ImGui, or a text in it. `"##tree"` and `"##details"` are the library's two halves.
