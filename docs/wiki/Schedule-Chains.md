# Schedule chains

A **schedule chain** is one event made of **stages**, one after another. Each stage has a message, a
timer and a count: every 3 minutes, 6 times, say, and then the next stage takes over. One box on the
screen follows the whole event.

![Clip: a schedule chain's box is ready to start, counts down, turns gold when a message is due, moves on to the second stage, and Go to stage picks the third](../images/clip-schedule-chain.gif)

**Nothing is ever sent without your click.** The addon only reminds you. Each message needs its own
click, and nothing is sent on a timer, after a restart or while you're away (see
[ArenaNet's policies](ArenaNet-Policies)).

Schedule chains aren't behind [Advanced options](Advanced-Options): they work the same with the box off
and on.

**Which one do I need?**

| | For |
|---|---|
| [Scheduled macro](Scheduled-Macros) | One message at certain times: an advert every 15 minutes, a guild rally at 7:15 pm |
| [Chain](Chained-Macros) | Messages in a fixed order, without times: you decide when the next one goes out |
| **Schedule chain** | An event whose messages and timers change as it goes on: "form up", then "come and join us", then the last call |

**On this page:** [An evening in WvW, step by step](#an-evening-in-wvw-step-by-step) -
[When the messages are due](#when-the-messages-are-due) - [Start and late starts](#start-and-late-starts) -
[The box](#the-box) - [Go to stage](#go-to-stage) - [Skip, Cancel and missed messages](#skip-cancel-and-missed-messages) -
[Same message](#same-message-as-the-stage-before) - [Stages](#adding-moving-and-copying-stages) -
[After a restart](#after-you-close-the-game) - [Changing it while its box is open](#changing-it-while-its-box-is-open) -
[Quick menu](#quick-menu-search-and-new--button) - [Send log](#send-log) -
[Import and export](#import-and-export) - [Limits](#limits) - [Older versions](#saved-files-and-older-versions)

## An evening in WvW, step by step

A guild goes to WvW at 8:00 pm. From 7:45 on it calls people together every 3 minutes, in the first hour it
posts every 10 minutes, and later every 15:

```
Stage 1  Form Up    every  3 min, 6 times    7:45 (Start) 7:48 7:51 7:54 7:57 8:00
Stage 2  1st Hour   every 10 min, 6 times    8:10 8:20 8:30 8:40 8:50 9:00
Stage 3  2nd Hour   every 15 min, 2 times    9:15 9:30, then it's done
```

1. Click **New** > **Schedule chain** in the library and name it, for example "WvW rally". It's made with one
   stage, **Stage 1**, under **Scheduled** > **Schedule Chains**.
2. On the chain's page, pick when **it begins**: **At a set time**, 7:45 pm, and **Chosen days** with Tue and
   Thu ticked. (Or **When I click Start**, for an event without a fixed time.)
3. Click **Stage 1** in the tree. Rename it to "Form Up", set its timer to every 3 minutes, 6 times, and write
   its lines. A stage can have several lines, so one click can post to more than one guild and channel.
4. Back on the chain's page, click **Add a stage** twice, and set the other two up the same way. For the last
   one tick [**Same message as the stage before**](#same-message-as-the-stage-before) if its text needn't change.
5. The chain's page now lists every stage with its times, and when the last message comes. Click **Open box**.
   **An open box means the schedule is on.** Opening it never sends anything.
6. At 7:45 pm the box wakes up. Click **Start**: **that sends the first message**. Then click **Send** each time the
   box turns gold.

![The page of a schedule chain with three stages and their times](../images/schedule-chain-page.png)

![A stage's page: its timer and count, then its lines](../images/schedule-chain-stage.png)

## When the messages are due

- **The first message** is due at the start: the start time, or your click on **Start** if there's none.
- **Every other message** comes one interval after the one before it, with the timer of the stage it belongs to.
  So the first message of a stage comes one of its own intervals after the last one of the stage before: Form
  Up ends at 8:00, and 1st Hour begins at 8:10.
- **A late click never moves the times.** Sent, skipped and missed messages all count toward the stage's
  number of times.
- After the last stage it's done.

Times are your PC's local time, shown the way Windows shows them. When the clocks change during an event, the
messages stay the same number of minutes apart.

## Start and late starts

**With a start time,** **Start** can be clicked from that time until 30 minutes after the last message. If you're
late, you join the event where it is: your click sends the message that's nearest to that moment, and the later times
stay as they are. For the evening above:

| You click Start at | It sends | The next one is due at |
|---|---|---|
| 7:46 | Form Up | 7:48 |
| 7:59 | Form Up (in place of 8:00) | 8:10 |
| 8:02 | Form Up, its last one, a little late | 8:10 |
| 8:06 | 1st Hour (in place of 8:10) | 8:20 |

The box shows the stage your click would send, and pointing at **Start** shows its text.

**Without a start time,** the click sends the first message of stage 1, and all times count from there.

**For an event that begins earlier or later than planned**, use [Go to stage](#go-to-stage).

## The box

It's the box of [scheduled macros](Scheduled-Macros#the-box-on-the-screen) with one more line, the stage:

![The box of a schedule chain, ready to start](../images/schedule-chain-box-start.png)

![The box when a message of the second stage is due](../images/schedule-chain-box-due.png)

| | The box | What a click does |
|---|---|---|
| **Before its time** | "Starts 7:45 pm", with "tomorrow" or the day if it isn't today. The button is grey. | Nothing yet. |
| **Ready** | "Until 9:30 pm" (or the first stage's timer, if there's no start time) and **Start** | **Start sends a message** and starts the countdown. |
| **Waiting** | Small, "next in 9:58" | |
| **Due** | A gold border, "due 8:10 pm" and a big gold **Send** | **Send** sends the message of the stage shown. |

- **The stage line** ("Stage 2 of 3: 1st Hour") is the stage of the message that's due or comes next.
- **The number** at the top right ("1/6") is that message's place in its stage.
- **Point at the box** to see the text that would be sent, and all stages with their times and "(you are here)".
- **To see what another stage sends,** right-click the box > **Go to stage** and point at the stage.
- **No accidental clicks:** as with a scheduled macro, a click only counts when it starts on the button and the
  button has been there, unchanged, for half a second. When the stage changes, that half second starts again, so a
  click can't send the wrong stage's message.
- A message only counts when it was really sent. If it couldn't be, the box stays as it was: click again.
- Each stage can have its own [filter](Filters). Where the current one isn't set for the map you're on, the box says so, and
  its button reads **Force Start** or **Force Send**.
- **Sound:** the chain's page has **Play a sound when it's due**, one for all its stages, as
  [scheduled macros have](Scheduled-Macros#a-sound-when-its-time).
- Moving, locking and hiding work as for [scheduled macros' boxes](Scheduled-Macros#moving-locking-and-hiding-the-box). The box
  remembers its place, and counts toward the 50 buttons and boxes you can have.
- It can be a square in a [button box](Button-Boxes#scheduled-macros-and-schedule-chains) too: the box then only opens when it's
  time, or when you click the square.

## Go to stage

The commander starts at 8:20 instead of 8:00? **Right-click the box** > **Go to stage**, and pick the stage you
want.

![The box's right-click menu with the stages under Go to stage, and the message of the stage the mouse is on](../images/schedule-chain-go-to-stage.png)

- **Point at a stage** to see its times, its note and the message it sends. Nothing changes until you click.
- **It never sends.** The first message of that stage becomes due at once: click **Send** when you're ready.
- The later times count from that moment.
- Any stage can be picked, also an earlier one, or the current one to begin it again.
- It works before **Start** too, for an event that begins early or to try it out.
- **It changes this evening only.** The next one begins at its own time again.
- A message that was due when you picked another stage is listed as skipped. Those you jumped over aren't listed.
- It's grey while a message is being sent, or waits until you've closed chat.

## Skip, Cancel and missed messages

- **Skip** leaves out one message: the one that's due, or the next one while it counts down. It never skips a whole
  stage. Before **Start**, for a chain with days, it skips that day's event.
- **Cancel** closes the box and turns the schedule off. The chain stays in the library. **Cancel all...** (right-click
  **Scheduled**) closes these boxes too.
- **A message you don't answer** is missed when the next one comes, also when that belongs to the next
  stage. The very last one waits for 30 minutes. Nothing is sent.

**When the event is over:** a chain with **Every day** or **Chosen days** waits for its next day. With **Once** the box
closes. Without a start time it goes back to **Start** and says "Done: 14 of 14".

## Same message as the stage before

Often only the timer changes, and the text stays. Tick **Same message as the stage before** on a stage's page: it then
sends the text of the stage above it, and follows every change you make there. Its own lines are grey.

![A stage with Same message as the stage before ticked, its lines greyed](../images/schedule-chain-same-message.png)

- Its name, timer, note and filter stay its own.
- If the stage has a text of its own, the addon asks before it's replaced.
- **Unticking it** keeps the text, for you to change from there.
- **Moving or deleting stages never changes a text silently:** a stage that would get another text this way keeps the
  one it had, and its tick goes.

## Adding, moving and copying stages

![Schedule Chains in the tree, with a chain and its three stages](../images/schedule-chain-tree.png)

- **Add a stage** (the chain's page or its right-click menu) puts a new one at the end, with the timer of the
  one before. **Duplicate** puts a copy right below a stage.
- **Drag a stage**, or use **Move up** and **Move down**, to change the order. Sorting A-Z never touches it.
- **Macros you have** can become stages: right-click one > **Copy to schedule chain...** or **Move to schedule
  chain...**, or drag it onto the chain. A stage has no hotkey, cooldown, favourite mark or on-screen button, so the
  addon asks before a move takes these away. A scheduled macro brings its "every ... minutes" and its number of times.
- Moving a stage out takes its timer away, after a question.
- **Folders** in Schedule Chains group your chains. They work like the library's.
- **Send now** and **Preview** work on a stage as on any macro. **Send now** never touches the box or its count.
- The trash bin keeps deleted chains and stages. Restoring one never opens a box.

## After you close the game

A box that was open is open again the next time, where you left it:

- **With a start time:** an event you had started goes on. Messages whose time passed while the game was closed are left
  out, and the box waits for the next one, also after **Go to stage**. If the last one has passed, the event is over.
- **Without a start time** it's back at **Start**.

Nothing is sent when the game starts.

## Changing it while its box is open

- **Texts, names, notes and filters** count at once.
- **Other stages:** you can change, add, move or delete the stages that aren't running, and the event goes on with them.
- **The running stage's timer or count, or the start time:** the event ends (the send log says **Cancelled**) and the box begins
  again. The same goes when you delete the running stage or move it out.
- Deleting the chain closes the box.

## Quick menu, search and New > Button

- The [quick menu](Sending-Macros#quick-menu) lists them under **Scheduled**, in a **Schedule Chains** folder. Each shows its
  start time or, while its box is open, what the box shows. **A click only opens the box, and never sends.** Its stages
  aren't listed.
- **Keep one at the top of the quick menu:** tick **Favourite** or **Pin to Favourites** on its page, or right-click its row
  in the menu > **Pin to Favourites**. See [Favourites](Sending-Macros#favourites-and-recently-sent). A click there only
  opens its box too.
- The quick menu's search finds them by **name**, under **Scheduled**.
- **New** > **Button** lists them too: picking one opens its box.
- The library's search finds chains and stages by name, text and note.

## Send log

The [send log](Sending-Macros#send-log) names the stage with its chain: "WvW rally: Form Up". The log
says **Skipped**, **Missed** and **Cancelled** as for [scheduled macros](Scheduled-Macros#send-log). Missed messages in
a row are one entry per stage. The quick menu's **Recently sent** doesn't list stages.

## Import and export

- Exports and [share codes](Share-Codes) carry schedule chains whole, with their start time and timers. **Your boxes are never
  exported.**
- The import preview lists them under **Schedule Chains**. **The times are the reader's own local time.** They
  go to the top of Schedule Chains, and a taken name gets " (2)". Importing never opens a box and never sends.
- A stage you export on its own becomes an ordinary macro.
- They can't be in packs of the [macro pack library](Get-Packs) yet.

![The import preview of a schedule chain](../images/schedule-chain-import.png)

## Limits

- At most 20 stages in a chain.
- A stage's timer: 1 minute to 24 hours, 1 to 99 times.
- With a start time, the last message must come at most 23 hours and 30 minutes after the first. The chain's page says so in
  red when it doesn't, and the box can't be opened.
- The box can't be opened either while a stage has no timer set.

## Saved files and older versions

While there's anything under Schedule Chains, or one in the trash bin, your library is saved in a newer format. A version
of the addon from before this feature opens it **read-only**, so nothing is lost: update it to edit again (see [Files and
data](Files-and-Data#older-and-newer-versions-of-the-addon)).
