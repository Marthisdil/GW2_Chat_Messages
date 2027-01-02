# Get packs

A pack is a folder of ready-made macros or [chains](Chained-Macros): the callouts for a meta event,
squad messages, greetings. The **Get packs** window finds them in the
[macro pack library](https://marthisdil.github.io/GW2_Chat_Messages_Macro_Packs/) and adds them to
yours, without leaving the game. My own packs, like the [meta chain packs](Chain-Packs), are marked
**Official**. The others are from players, and each one was checked and approved before it was listed.
Yours can be one of them: see [Share a pack](Share-a-Pack).

Open it in one of these ways:

- **Get packs** in the library's toolbar, or **Import and export** > **Get packs...** beside it;
- right-click **Chains** > **Get packs...**.

![Clip: a pack is found with the search, its lines are read in the preview, and it's added and shown in the library](../images/clip-get-packs.gif)

![The Get packs window with a pack selected](../images/get-packs.png)

## Find a pack

- **Search** looks at a pack's name, description, author, tags, type and maps, and at the names of
  its folders, chains and macros. Every word has to be found, in any order. Case and accents don't
  matter. When the match isn't in the name, the row says where it is.
- **Type** and **Language** show only packs of that kind. **Language** starts on the addon's own
  language, and on English when the library has no packs in it (**Portuguese (Brazil)** is one of
  the languages it has). When your search is only found in other languages, the window says how many and has a
  **Show all languages** button.
- **Only for the map I'm on** shows packs with something for your map.
- **Only my packs** shows the packs that are in your library.
- **Only packs I don't have** leaves those out, so you see what's new to you. Ticking one of these two
  unticks the other.
- **Sort**: most downloaded, newest, A-Z, or best rated.

The type, language and sorting are remembered. The ticks aren't, so the window never opens nearly
empty after a restart.

![Get packs with "Only packs I don't have" ticked](../images/get-packs-not-mine.png)

Click a pack to see what's in it: its description, maps, tags, version, and the names of its folders,
chains and macros.

## What the marks mean

Point at a mark to read what it means.

| Mark | Means |
|---|---|
| **Official** | Made by the maker of this addon. |
| **New** | It came to the library in the last 30 days. |
| **Added** | It's in your library. |
| **Newer version** | It's in your library, and there's a newer version ([Update a pack](#update-a-pack)). |
| **Machine-translated** | Translated by a program, so read its messages before you use them. |
| **Uses Advanced options** | Some of its macros use an [advanced option](Advanced-Options). They can't be sent while that box is off. |
| **Needs a newer addon** | Your version of the addon can't read it. Update the addon first. |

## Get a pack

1. Select the pack and click **Get this pack**.
2. The import preview opens. **Point at a macro to read its lines.** Untick what you don't want.
3. Click **Import selected**. Nothing is added before that, and **Undo import** takes it back.

A pack always goes into **new folders**: its macros at the top level, its chains under **Chains**, its
scheduled macros under **Scheduled**. It never changes a folder you have. If you already have a folder
with that name, the new one gets " (2)", and the preview says so. [Schedule chains](Schedule-Chains) aren't in packs yet.

Packs never bring hotkeys, and importing never sends anything. After that the macros are yours: read
them before you use them, and change what you like.

![A pack's import preview, with a macro's lines](../images/get-packs-preview.png)

A pack that's in your library shows **Show in library** and **Check for updates** instead. To get it
afresh, delete its folder first.

## Packs you downloaded from the website

They work the same way: import the file with **Import and export** > **Import...**. The packs' files
say which pack they are, so the window shows them as **Added** too. The oldest files (version 1 of my own
packs) don't say it: see [Connect a folder](#connect-a-folder-to-its-pack).

## Update a pack

**Your own changes are kept.** An update shows you what it would do first, and only what's ticked
changes.

1. Click **Check for updates**. It's at the top of the window, in the details of a pack you have, and in
   the right-click menu of a pack's folder in your library. The window then says how many of your packs
   have a newer version. If the list doesn't show one of them, click **Show them**.
2. Select a pack marked **Newer version** and click **Update...**.
3. Look through the list. **Point at a row** to compare your macro with the pack's. Tick or untick what you
   want.
4. Click **Update**. **Undo import** in the library takes it all back.

![Get packs with a newer version of a pack you have](../images/get-packs-newer.png)

![The Update a pack window](../images/pack-update.png)

| Macro | Ticked at first | What happens |
|---|---|---|
| The pack changed it, you didn't | Yes | It's updated |
| **You changed it, and the pack's is different** | **No** | **Yours stays. Tick it to take the pack's** |
| New in this version | Yes | It's added |
| You deleted it | No | It stays gone |
| Taken out of the pack, you hadn't changed it | Yes | It goes to the trash bin |
| Taken out of the pack, but you changed it | No | Yours stays |
| You added it, or only you changed it | Not in the list | It's never touched |

- **Always yours:** hotkeys, favourites, on-screen buttons, names, colours and places. A cooldown,
  schedule or sound you changed stays too.
- **Changed by you** means its lines, where it's active, **Send one line at random**, or its note.
- **A macro you renamed or moved out of the pack's folder** counts as one of your own. The pack's is then one
  you deleted: it stays gone.
- **A macro linked to a [text file](Advanced-Options#text-file-links)** starts unticked, because the update
  would change the file too.
- **A chain's macros** take the pack's new order. If you had put them in an order of your own, yours stays. Macros
  you added stay behind the one they followed.
- **An open box** of a [scheduled macro](Scheduled-Macros) that's updated stays where it is and starts
  again (not when only its sound is new). Nothing is sent by it.
- After **Update** the folder has the new version, also when you unticked things, so the same update isn't
  offered again.

**The trash bin.** What an update replaces or takes out goes to the
[trash bin](The-Macro-Library#trash-bin): when you tick a macro you had changed, a copy of yours is put
there first. If your trash bin is off, macros taken out of the pack start unticked too, and **Update** asks
before anything of yours is lost: **Turn on the trash bin and update**, **Update without it**, or **Cancel**.

To know what you changed, the addon downloads the version you have again. If that one can't be had, the
window says so and nothing starts ticked. Compare the rows and tick what you want.

![The question when the trash bin is off](../images/pack-update-bin-off.png)

## Connect a folder to its pack

A pack you imported with an older version of the addon doesn't know which pack it is, so it can't be
updated yet. Select the pack in the window. If one of your folders looks like it, the details say:
*Your folder "..." looks like this pack. Connect it, so it can be updated?*

- **Yes** finds out which version your folder is and notes it on the folder. Your macros stay as they are.
- **No** leaves it, and you aren't asked again. A small **Connect** button stays, if you change your mind.
- If you click **Get this pack** while it asks, **Get a new copy** is there too. It adds the pack next to the
  folder you have.

A folder looks like a pack when it has at least half of its macros, with the same names in the same chains or
folders. The name and the place of the folder itself don't matter.

![The question whether to connect a folder to its pack](../images/pack-connect.png)

## Rate a pack

A pack that players have rated shows a star, its average and the number of votes in the list. Its details say the
same in words, and **Not rated yet** if nobody has. **Best rated** in **Sort** puts the best ones first. A pack with only
one or two votes counts for less there, so a single 5 doesn't beat a 4.6 from 40 players.

![A pack's details with its rating, the Read comments button and Your rating](../images/pack-rating.png)

To rate a pack, it has to be in your library:

1. Select the pack and click one of the stars next to **Your rating**.
2. GitHub's form opens in your web browser, with the pack and your stars filled in. Add a comment if you like.
3. Send the form there. You need a free [GitHub](https://github.com) account.

Your rating counts a few minutes after you send the form, not with the click. Everyone can read it, with your GitHub name.
Each account has one vote for a pack: click other stars and send the form again to change yours. You can't rate a pack you
shared yourself.

The window remembers the stars you clicked, on this PC only. It can't know whether you sent the form.

**Read comments** is there when players wrote something. It opens their ratings on GitHub: the addon never shows
other people's comments in the game.

## Report a problem with a pack

Select the pack and click **Report a problem**. GitHub's form opens in your web browser with the pack
filled in. You need a (free) GitHub account.

## Share a pack of your own

Players can send in packs too:
[Share a pack](https://github.com/Marthisdil/GW2_Chat_Messages_Macro_Packs#share-a-pack) says how.

## When it goes online

Only when you ask it to:

- the first time you open the window after starting the game, it loads the library's list;
- **Check for updates** loads the list again;
- **Get this pack** downloads that pack;
- **Update...** downloads the new version, and the one you have, to compare them;
- **Yes** or **Connect** downloads up to six versions, to find out which one your folder is.

It never does so by itself. All of it comes from GitHub, and nothing about you or your macros is sent. As
with every download, GitHub sees your IP address. It also counts how often each pack was downloaded, and
that number is the one in the list. Without internet, the window says why the list couldn't be loaded and has a
**Try again** button.

Closing the window stops a pack that's still being downloaded.

## Credits

Each pack belongs to its author, who shares it under
[CC BY 4.0](https://creativecommons.org/licenses/by/4.0/): you may use, change and pass it on, as long
as you name the author. The addon keeps that for you: select a pack's folder in your library to see
the pack, its author and its version. The credit goes along when you export the folder to a file.

The facts in my own packs are credited on [Meta chain packs](Chain-Packs#credits).
