# Button boxes

A button box is a small window on the screen that holds many [on-screen buttons](Sending-Macros#on-screen-buttons) as
coloured squares. It takes the place of a row of separate buttons, and you can have several: one for WvW and one for
raids, say.

![A button box with squares for macros, folders and chains, and one without its name](../images/button-box.png)

**A square does what the button does.** A click on a macro's square sends it, once, with every check a normal button has.
Nothing is ever sent without your click, and dragging a square never sends.

![Clip: two on-screen buttons are dragged into a button box, a square is moved to another place, and a click on a chain's square opens its window](../images/clip-button-boxes.gif)

## Make one and fill it

1. In the library, click **New** > **Button box...**, type a name and click **Create**. An empty box appears near the
   middle of the screen. If the library covers it, move the library.
2. Put something in it, in one of two ways:
   - **Drag a button in.** Drag an on-screen button by the grip on its left, or a chain's window or a scheduled macro's box by
     its title too. The button box lights up and a line shows where the square goes. Let go, and the button becomes a square.
   - **Right-click the box > Add...** and pick macros, folders, chains, scheduled macros and schedule chains from the list. You
     can type to search. The list stays open, so you can pick several. A button that's on the screen already stays there.

![New > Button box..., with the list of your button boxes](../images/button-box-new.png)

One macro, folder or chain has one square in a box, and it can be in several boxes.

## What a click does

| Square | A click |
|---|---|
| Macro | Sends it. |
| Folder | Opens the list of what's in it, beside the box. Click again to close it. |
| Chain | Opens the [chain's window](Chained-Macros#the-chain-window-on-the-screen) beside the box. It stays open while you play. Click again to tuck it away. |
| Scheduled macro, schedule chain | Opens its [box](Scheduled-Macros#the-box-on-the-screen) beside the button box, which turns its schedule on. Click again to tuck the box away: the schedule stays on. |

- **A small mark in the corner** means that a click opens something. A square without it sends.
- **A dimmed square** isn't set for the map or game mode you're in. **A grey one** can't be used, because its macro is in
  the trash bin, for example. Point at a square to see its name, what it sends, and why it can't be used.
- **Chain windows** go beside the box, on the side that has room, and move with it. Several can be open at once. They're
  tucked away after a restart of the game.
- When a folder or chain also has its own button on the screen, a click on the square makes that one's border shine
  instead.

![A chain's window open beside a button box](../images/button-box-chain.png)

## Scheduled macros and schedule chains

![A button box with a gold square, and the scheduled macro's box with its Send button open beside it](../images/button-box-schedule.png)

Their square shows how the schedule is doing, so the box itself can stay away until you need it:

| The square | What it means |
|---|---|
| Dimmed, with a bright mark in the corner | The schedule is off. A click opens the box, and that turns it on. |
| Its own colour, with a small countdown | The schedule is on, and the next message comes in that time. At a small **Square size** there's no room for the countdown: point at the square to see it. |
| Gold, with a dark line inside its edge | It's time: a message waits for your click. |

**When it's time, the box opens by itself** beside the button box. Click **Send** in it, or **Skip**, and it's gone again. If the
message couldn't be sent, the box stays. A click on the gold square tucks the box away without an answer: the square stays gold,
and the box comes back for the next message. **The box never sends by itself.**

- **Only Cancel in the box (and Cancel all...) turns a schedule off.** Moving the square, taking it out, removing it, or hiding or
  removing the button box never does.
- **When the button box is hidden or removed, or only the square is,** the scheduled macro's box is on the screen by itself again,
  so you don't miss a message.
- **In two button boxes,** both squares turn gold, and the box opens beside one of them.
- **On a map it isn't set for,** the square looks as always. The box says so, and has its **Force** button.
- **Go to stage** is in the right-click menu of a schedule chain's square too.

## Colour, letters and symbols

Right-click a square > **Change look...**. The square at the top shows how it will look.

- **Colour:** one of eight, or **Default**: a folder's or chain's own colour, or the colour of the channel its first line
  goes to. For any other colour, click the colour wheel at the end of the row
  ([Your own colours](The-Macro-Library#your-own-colours)).
- **Letters:** up to 3 letters, digits or signs. Leave it empty for the first letters of its name.
- **Symbol colour:** **White**, **Black** or, with the colour wheel, any other colour for the symbol or letters, with the
  countdown and the small corner mark.
  **Automatic** picks whichever is easier to read on the square's colour. White is hard to see on the light colours: look at the
  square at the top before you close the window. A gold or grey square always uses **Automatic**.
- **Symbol:** one of 338, in place of the letters. Point at one to see its name and how it looks on the square, and click it
  to pick it. The window stays open, so you can try another.
- **Default look** puts the colour and the first letters of its name back, and the symbol colour on **Automatic**.

The same item can look different in another box.

![Change look... for a square: the square as it will be, the colours, the symbol colour, the letters and the list of symbols](../images/button-box-square-look.png)

### Find a symbol

- **The groups:** calls, messages and announcements (horns and bells, talking, letters and notes, signals and signs), World vs World, Player vs Player, Player vs Environment, raids, fractals, roleplaying, and fighting and
  elements. Under them are **Other** (animals, creatures, nature, food, things, armour, people and signs) and **Shapes, arrows
  and numbers**, which start folded. Click a heading to fold or unfold it. The addon remembers which ones are folded.
- **Search:** type part of a name. It looks in every group, folded ones too. The names are in English only.
- **Recent:** the last 10 symbols you picked, at the top of the list.

Typing letters takes the symbol away, and picking a symbol empties the letters box.

![A search for "heart" in the list of symbols, with the symbol under the mouse shown on the square](../images/button-box-symbols.png)

The symbols are only for the squares: they can't be sent in chat. For those, see the
[special character window](Editing-Macros#the-special-character-window). The icons come from
[game-icons.net](https://game-icons.net) ([credits](#credits)).

## Move things around

- **The box:** drag it by the grip or its name.
- **A square:** drag it to another place in the box, or onto another button box, which moves it there.
- **Out of the box:** drag a square off it and let go. It's a normal button there. Or right-click it > **Take out of the
  box**, which puts the button beside the box. If it has a button on the screen already, only the square goes. For a scheduled
  macro that's on, its box is there instead. When it's off, only the square goes.
- **Remove from the box** only takes the square away.

None of this changes or deletes your macros.

## The box itself

Right-click the box:

- **Add...** opens the list of things to add.
- **Rename...** changes its name.
- **Look...** sets the **Columns** (how many squares are next to each other, 1 to 10), the **Square size**, and whether the
  name shows. On a small screen fewer are shown next to each other, so the box always fits.
- **Lock** hides the grip, so nothing in it can be moved by mistake. Clicks still work. **Unlock** brings the grip back.
- **Hide this button box** takes it off the screen. Bring it back with **Shown** under **New** > **Button box...**.
- **Remove this button box...** asks what happens to its squares: **Turn them into buttons**, or **Take them off the
  screen**. The macros stay in your library either way, and schedules that are on stay on.

![Look... for a button box](../images/button-box-look.png)

**Show/hide on-screen buttons**, a key you can set in Nexus, hides and shows the button boxes together with the buttons.
They're also hidden on loading screens, at character select and in cutscenes.

## Limits

- 10 button boxes.
- 50 things on the screen in all: on-screen buttons, squares (in hidden boxes too) and the open boxes of scheduled macros without
  a square.

A macro that's moved into a chain, **Scheduled** or a schedule chain loses its squares, as it loses its on-screen button. So does a
scheduled macro that's moved out of **Scheduled**. You're asked first.

Button boxes aren't an [advanced option](Advanced-Options): they work the same with **Advanced options** on or off.
They're saved in `settings.json`, on this PC only, and aren't part of exports or share codes.

## Credits

The icons on the squares come from [game-icons.net](https://game-icons.net), under
[CC BY 3.0](https://creativecommons.org/licenses/by/3.0/). Icons made by Lorc, Delapouite, Skoll, Sbed, Caro Asercion, Aussiesim,
Carl Olsen, DarkZaitzev, HeavenlyDog and John Colburn. Changed: turned into a font, without their black background. Who made which
icon is in the
[third-party notices](https://github.com/Marthisdil/GW2_Chat_Messages/blob/main/THIRD-PARTY-NOTICES.txt), and in the addon under
**Licences**. Thank you for sharing them.
