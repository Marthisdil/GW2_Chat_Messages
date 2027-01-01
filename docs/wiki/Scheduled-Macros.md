# Scheduled macros

A **scheduled macro** has times: every 15 minutes between 7:30 and 10:00 pm, say, or 7:15 pm on
Thursdays. When one comes, a small box on the screen reminds you, with a big **Send** button.

**Nothing is ever sent without your click.** The addon only reminds you. It doesn't send on a timer,
after a restart or while you're away: each message needs its own click (see
[ArenaNet's policies](ArenaNet-Policies)).

**An event whose message and timer change as it goes on** (form up, then the first hour, then a last call)
is easier with a [schedule chain](Schedule-Chains): one box follows all its stages.

Scheduled macros aren't behind [Advanced options](Advanced-Options): they work the same with the box
off and on.

**On this page:** [How it works](#how-it-works-in-one-minute) - [Examples](#examples) -
[Making one](#making-a-scheduled-macro) - [The schedule](#the-schedule) -
[The box](#the-box-on-the-screen) - [Skip and Cancel](#skip-and-cancel) -
[A turn you don't answer](#a-turn-you-dont-answer) - [On other maps](#on-a-map-its-not-set-for) -
[Sound](#a-sound-when-its-time) - [Moving and hiding](#moving-locking-and-hiding-the-box) -
[After a restart](#after-you-close-the-game) - [Changing a macro](#changing-a-macro-while-its-box-is-open) -
[The Scheduled node](#the-scheduled-node) - [Quick menu](#quick-menu-search-and-new--button) -
[Send log](#send-log) - [Import and export](#import-and-export) -
[Saved files](#saved-files-and-older-versions)

## How it works in one minute

![Clip: a scheduled macro is made for a set time, its box is opened, and the box turns gold when it's time](../images/clip-scheduled-macro.gif)

1. In the library, click **New** > **Scheduled macro**, name it and write its line.
2. Choose its times in the **Schedule** section, at the top of its editor.
3. Click **Open box**. A small box appears in the game. **An open box means the schedule is on**;
   opening it never sends anything.
4. For a repeating macro, click **Start** when you want to begin: **that sends the first message**.
   The box then counts down to the next one.
5. When the box turns gold, click **Send**. Or click **Skip** to leave that one out.
6. **Cancel** closes the box and turns the schedule off.

## Examples

**A squad advert every 15 minutes, this evening only.** **Repeating**, **Every** 15 **minutes**,
nothing else ticked. Open the box, and click **Start** when your squad is up. Every 15 minutes the box
asks again. Click **Cancel** when you're done.

**A guild rally between 7:30 and 10:00 pm on Mondays and Thursdays.** **Repeating**, **Every** 15
**minutes**, **Only between** 7:30 pm **and** 10:00 pm, **Days:** **Chosen days** with Mon and Thu
ticked. Leave the box open: on Mondays and Thursdays its **Start** button wakes up at 7:30 pm.

**Guild missions at 7:15 pm.** **At a set time**, 7:15 pm, **Days:** **Every day** (or **Once**, or
**Chosen days**). At 7:15 pm the box turns gold with **Send**.

**Three calls for a group, five minutes apart.** **Repeating**, **Every** 5 **minutes**, **Stop
after** 3 **times**. The box shows "1/3", "2/3", "3/3", and **Start** again when it's done.

## Making a scheduled macro

Scheduled macros live under **Scheduled** in the library, between **Chains** and the
[trash bin](The-Macro-Library#trash-bin). There are three ways to make one:

- **New** > **Scheduled macro** in the toolbar. It goes into the folder of Scheduled that's
  selected, else at the top of Scheduled. It starts as "every 15 minutes".
- Right-click a macro you have > **Copy to Scheduled...** (the original stays as it is) or **Move to
  Scheduled...**.
- Drag a macro onto **Scheduled**, or onto a folder in it.

A macro you move or copy there has no schedule yet: its row says "not set", and its box can't be opened
until you pick one.

Scheduled macros have no hotkey, cooldown or on-screen button. Moving a macro in takes
these away, and the addon asks first. It stays a [favourite](Sending-Macros#favourites-and-recently-sent) if it was one. Moving one out takes its schedule away, and it asks too.
Everything else works as usual: several lines, [placeholders](Placeholders),
[filters](Filters), notes, and [Send one line at random](Editing-Macros#send-one-line-at-random).

![The question before a macro is moved into Scheduled](../images/scheduled-move-popup.png)

A scheduled macro has one schedule. For a second one, right-click it > **Duplicate** and change the
copy's times.

## The schedule

The **Schedule** section is the first one in the macro's editor. Its title says the schedule in short,
and a line under the choices says it in full ("Every Monday and Thursday, 7:30 pm to 10:00 pm: every 15
min.").

![The Schedule section of a macro that repeats every 15 minutes in the evening](../images/scheduled-section.png)

**Repeating:**

- **Every** 1 minute to 24 hours. (The game holds back messages sent too often, so don't make it
  shorter than you need.)
- **Only between** two times, on the days you choose. If the end is earlier than the start (10:00 pm
  and 1:00 am), it runs past midnight, and belongs to the day it began.
- **Stop after a number of times:** 1 to 99. Skipped and missed ones count too.

You can tick both, neither or one. With both, whichever comes first ends it.

**At a set time:** one time.

**Days:** **Once** (the first time it comes after you open the box), **Every day**, or **Chosen
days**.

![The Schedule section with At a set time](../images/scheduled-set-time.png)

**Times are your PC's local time**, shown the way Windows shows them (7:30 pm or 19:30). You can type
them either way: `7:30 pm`, `7pm`, `19:30` or `1930`. A time that can't be read is red until you fix
it. When the clocks change, the times stay the same on the clock.

**When the turns are:**

- **With hours** (**Only between**), they're on the marks from the start time: 7:30, 7:45, 8:00 and so
  on, 10:00 included. You can click **Start** at any time in between. If the next mark is less than
  half the interval away, it's left out: Start at 7:44 is followed by 8:00, not 7:45.
- **Without hours**, they count from your click on **Start**: 7:34, 7:49 and so on.
- Answering late never moves the next one.

## The box on the screen

Open it with **Open box** in the macro's editor, or right-click the macro > **Show a button on the screen**. The
[quick menu](#quick-menu-search-and-new--button) and **New** > **Button** open it too. **Opening a box
never sends.** Each macro has its own box, and you can have several open.

![A box with its Start button](../images/scheduled-box-ready.png)

What it shows:

| | The box | What a click does |
|---|---|---|
| **Before its time** | "Starts 7:30 pm, every 15 min", or "At 7:15 pm", with "tomorrow" or the day if it isn't today. The button is grey. | Nothing yet. |
| **Ready** | "Until 10:00 pm, every 15 min" and **Start** | **Start sends the first message** and starts the countdown. With hours, each day needs its own click on Start. |
| **Waiting** | Small, "next in 14:58" | |
| **Due** | A gold border, "due 7:45 pm" and a big gold **Send** | **Send** sends the macro, then it waits for the next one. |

![The small box counting down to the next message](../images/scheduled-box-waiting.png)

![A due box with its gold border and Send button](../images/scheduled-box-due.png)

With **Stop after ... times**, the turn is at the top right ("3/10"). When the last one is done, a
box for every day or chosen days waits for its next day, a **Once** box closes, and one without hours
says "Done: 10 of 10" and can be started again.

Hover the button to see the macro's note and lines, what a click does, and the schedule in words.

**A turn only counts when the macro was really sent.** If it couldn't be (you were typing, another
macro was going out, chat didn't open), the box stays as it was: click again. While the macro is
being sent, or [waits until you've finished typing](Sending-Macros#waiting-until-youve-finished-typing),
the box's buttons are faded.

**No accidental clicks:** a click only counts when it starts on the button, and when the button has
been there, unchanged, for half a second. So a click you make in the game can't land on a **Send** that
has just appeared. The box never takes your keys.

## Skip and Cancel

**Skip** leaves out one message; nothing is sent:

- when it's due: that one;
- while it counts down: the next one;
- before **Start**, for a schedule with days: that day. The box moves on to the next one.

It isn't there when there's nothing to skip to: before Start for **Once**, or without hours.

**Cancel** closes the box and turns the schedule off, for every day. The macro stays in the library:
open its box again whenever you like. Unticking **Show a button on the screen** in the macro's right-click menu does
the same. To close them all, also those of [schedule chains](Schedule-Chains), right-click **Scheduled** in the library >
**Cancel all...**; it asks first.

![The question before all boxes are cancelled](../images/scheduled-cancel-all.png)

## A turn you don't answer

Nothing is sent. When the next turn comes, it takes the old one's place, and the old one is listed as
**Missed** in the [send log](#send-log). With no next turn, the box waits for 30 minutes.

## On a map it's not set for

If the macro has a [filter](Filters) (its own or a folder's) that doesn't allow where you are, the box
says **Not set for this map** in yellow, and its button reads **Force Start** or **Force Send**. It
works: the click sends the macro here anyway. It only passes over the filter; all other checks are the
same.

![A box on a map it isn't set for, with its Force button](../images/scheduled-box-force.png)

## A sound when it's time

When a box becomes ready or due, its border pulses for 5 seconds. It can play a sound too, once. That's
off until you turn it on.

**For every scheduled macro:** in the settings' **General** tab, under **Scheduled macros**, tick **Play a
sound when a scheduled macro is due**. Below it, pick the **Default sound** and set the **Volume**.
**Play** lets you hear it, and reads **Stop** while it plays.

![The sound's settings in the General tab, with the tooltip](../images/scheduled-sound-setting.png)

**For one macro:** its **Schedule** section has the same choice, **Play a sound when it's due**, once it has a
schedule. So you can tell by ear which macro is due, and keep the others quiet.

| The macro's choice | What you hear |
|---|---|
| **as in General** (every macro until you change it) | What the General tab says |
| Ticked | A sound, also when General's box isn't ticked: the **Default** one, or one you pick for this macro |
| Not ticked | Nothing, also when General's box is ticked |

**Use General's** makes the macro follow the General tab again.

![A macro's own sound in its Schedule section](../images/scheduled-sound-macro.png)

**The sounds** are Windows' own, and [your own](#your-own-sounds): Windows' default sound (the one you chose in Windows), **Chimes**, **Ding**, **Tada**,
**Notify**, **Calendar**, **Message**, **Alarm** and **Ring**. One that isn't on your PC isn't listed.

- **The volume** counts for all of them. At 0 nothing plays: that's how to silence them all at once. The
  game's own volume sliders don't change it, but the game's volume in Windows' volume mixer does.
- **Two boxes due together** make one sound. A later one takes the place of a sound that's still playing.
- **A sound that can't be played** stays chosen and is shown in yellow, with the reason when you point at it.
  Windows' default sound plays instead. If you turned that one off in Windows, you hear nothing.
- **In exports, share codes and packs** a macro's own choice goes along. The import preview shows it beside the
  schedule ("sound: Chimes"). The General tab's settings never do.

### Your own sounds

![The list of sounds with your own files under Windows' sounds](../images/scheduled-own-sounds.png)

1. Open the list of sounds, in the General tab or on a macro, and click **Open sounds folder** at the bottom. It makes
   the folder the first time (`<GW2>\addons\GW2_Chat_Messages\sounds\`).
2. Put your WAV files in it. Folders inside it, shortcuts and links don't count.
   The folder has to be on a drive of your PC: on a network drive its files aren't used (see below).
3. Open the list again: your files are under **Your sounds**. **Play** lets you hear the one you picked.

| A file has to be | |
|---|---|
| Format | `.wav`, uncompressed (PCM), 16 or 24 bit, mono or stereo |
| Sample rate | 8,000 to 96,000 Hz |
| Length | up to 10 seconds |
| Size | up to 6 MB |
| Name | up to 120 characters (fewer with accents or other alphabets) |

A file that doesn't fit is grey in the list, and pointing at it says why. It's never cut to fit. The list shows
200 files at most.

**An MP3 or another format:** turn it into a WAV file first, with a free program such as
[Audacity](https://www.audacityteam.org/): open it, cut it to 10 seconds or less, and export it as WAV, 16-bit PCM.

**On a network drive:** if the `sounds` folder is on a network drive or a NAS (the game installed there, or a link that leads there), the
addon doesn't use its files: a drive that stops answering would keep the game waiting when the addon is unloaded or updated.
The list then says there are no WAV files. A sound you had picked says "can't be used", and Windows' default
sound plays instead. Windows' own sounds in the list work as always.

If only the `sounds` folder leads there, replace the link with a real folder and copy your files into it: your choices play again.

**Sharing:** an export, share code or link has the file's **name**, never the file. A reader without a file of
that name hears Windows' default sound, and the import preview tells them ("not on this PC"). Send them the file
too, and they can put it in their own `sounds` folder. Upper and lower case in the name don't matter.

**Where to get more sounds.** These sites have free WAV files in the public domain (CC0): no permission, payment or credit is
needed.

| Site | What to know |
|---|---|
| [BigSoundBank](https://bigsoundbank.com/) | Real bells and alarms. Take one marked "Free and royalty-free" ([what that means](https://bigsoundbank.com/droit.html)), and pick WAV on its page |
| [Freesound, CC0 only](https://freesound.org/search/?q=chime&f=license:%22Creative+Commons+0%22) | The biggest choice. A free account is needed to download. Other sounds there have other licences, so this link has the CC0 filter on. Not every sound is a WAV file |
| [Kenney's Interface Sounds, as WAV](https://github.com/Calinou/kenney-interface-sounds) | About 100 short clicks and tones. No account: **Code** > **Download ZIP** |

The addon has nothing to do with these sites, and sites change: check that the sound's own page still says CC0.

## Moving, locking and hiding the box

- Drag the dotted grip or the title to move it. It keeps its place, also for the next time you open it, and
  can't leave the screen.
- **Right-click** it for:
  - **Hide until due**: the box is hidden while it waits, and shows again when it's ready or due. To
    see it sooner, open it again from the library or the quick menu.
  - **Lock** / **Unlock**: hides or shows the grip, so it can't be moved by mistake.
  - **Open in the library**: selects the macro there.
- **Show/hide on-screen buttons** (its keybind, or the chat bubble icon's right-click menu) hides these
  boxes too. **While they're hidden, their time goes on** and turns you don't see are missed. Opening a box shows
  them all again.
- They're also hidden during loading screens, character select and cutscenes. A turn that came
  meanwhile is there when you're back.
- Open boxes count toward the 50 [on-screen buttons](Sending-Macros#on-screen-buttons) you can have.
- **Too many boxes?** Drag them into a [button box](Button-Boxes#scheduled-macros-and-schedule-chains). Each is a small square
  there that counts down, and its box only opens when it's time.

![The right-click menu of a box](../images/scheduled-box-menu.png)

## After you close the game

Boxes that were open are open again the next time, where you left them:

- One with hours goes on: if you had clicked **Start** and its hours aren't over, it waits for the next
  turn, with its count. Turns that passed while the game was closed are left out.
- One without hours is back at **Start**.
- A **Once** whose time passed is closed, with one **Missed** entry in the send log.

Nothing is sent when the game starts.

## Changing a macro while its box is open

- Its lines, name, note and filters: the box uses the new ones at once.
- Its schedule: the box starts again with the new times. If you had clicked Start, that run ends (the send log
  says **Cancelled**).
- Deleting it, or moving it out of Scheduled, closes the box. Restoring it from the trash bin doesn't
  open it again.

## The Scheduled node

**Scheduled (N)** (N is how many macros and schedule chains it has) can't be renamed, moved or deleted. Its first
entry is **Schedule Chains**, for [events made of stages](Schedule-Chains). Select it to
read what it's for, with **New scheduled macro**, **New schedule chain** and **New folder** buttons. Right-click it for **New scheduled macro**, **New folder**,
**Sort contents A-Z** (only with **Arrange the library by hand** ticked), **Expand all inside**,
**Collapse all inside** and **Cancel all...**.

Folders in it work like the library's: 6 levels, colours, filters, A-Z order. Library folders can't be
moved into Scheduled, nor folders of Scheduled out of it. A macro's row ends with its schedule in grey.

**Send now** and **Preview** work as for any macro. **Send now** sends it early and never touches the
schedule or the box.

![The tree with Scheduled open: a folder with two scheduled macros, each row with its schedule](../images/scheduled-tree.png)

## Quick menu, search and New > Button

- The [quick menu](Sending-Macros#quick-menu) has a **Scheduled** row after **Chains**, with all your
  scheduled macros, and your [schedule chains](Schedule-Chains) in a folder of their own. Each shows its schedule, or, while its box is open, what the box shows ("next in 4:12")
  and a tick. **A click opens the box and never sends.** If it's open already, its border pulses
  so you can find it.
- **Keep one at the top of the quick menu:** tick **Favourite** or **Pin to Favourites** in its editor, or right-click its
  row in the menu > **Pin to Favourites**. See [Favourites](Sending-Macros#favourites-and-recently-sent). A click there
  only opens its box too.
- The quick menu's **Recently sent** doesn't list what you send from a scheduled macro.
- The quick menu's search finds them by **name**, under a **Scheduled** heading. Enter and the arrow keys skip
  them.
- **New** > **Button** lists them too: picking one opens its box and selects the macro.
- When the macro has a square in a [button box](Button-Boxes) on the screen, its box opens beside it, from all of these.
- The library's [search](The-Macro-Library#search) finds them like any macro.

![The quick menu's Scheduled row open](../images/quick-menu-scheduled.png)

## Send log

The [send log](Sending-Macros#send-log) lists a box's sends as **Scheduled box** (**Scheduled box,
Start** for the first one), and what wasn't sent:

- **Skipped**: you clicked **Skip**;
- **Missed**: nobody answered, or nobody clicked **Start** while its hours lasted. The same macro's
  missed turns in a row are one entry that counts up ("Missed x3");
- **Cancelled**: the box was closed, or its schedule was changed.

<!-- screenshot: send-log-scheduled.png (docs/screenshots.md) -->
> 📷 *Screenshot to come: the send log with a scheduled macro's sent, skipped, missed and cancelled turns.*

## Import and export

- Exports and [share codes](Share-Codes) carry scheduled macros with their schedules. Which boxes
  are open is never exported.
- The import preview lists them under **Scheduled**, each with its times. **The times are the
  reader's own local time**: 7:30 pm stays 7:30 pm in another time zone.
- They go to the top of **Scheduled**, never into one you have: a taken name gets " (2)". Importing
  never opens a box and never sends.

## Saved files and older versions

While there's anything under Scheduled, or a scheduled macro in the trash bin, your library is saved in a
newer format. A version of the addon from before this feature opens it **read-only**, so nothing is lost:
update it to edit again (see [Files and data](Files-and-Data#older-and-newer-versions-of-the-addon)).
