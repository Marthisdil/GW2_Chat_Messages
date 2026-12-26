# Get packs

A pack is a folder of ready-made macros or [chains](Chained-Macros): the callouts for a meta event,
squad messages, greetings. The **Get packs** window finds them in the
[macro pack library](https://marthisdil.github.io/GW2_Chat_Messages_Macro_Packs/) and adds them to
yours, without leaving the game. My own packs, like the [meta chain packs](Chain-Packs), are marked
**Official**. The others are from players, and each one was checked and approved before it was listed.

Open it in one of these ways:

- **Import and export** > **Get packs...** in the library's toolbar;
- right-click **Chains** > **Get packs...**.

<!-- screenshot: get-packs.png (docs/screenshots.md) -->
> 📷 *Screenshot to come: the Get packs window with a pack selected.*

## Find a pack

- **Search** looks at a pack's name, description, author, tags, type and maps, and at the names of
  its folders, chains and macros. Every word has to be found, in any order. Case and accents don't
  matter. When the match isn't in the name, the row says where it is.
- **Type** and **Language** show only packs of that kind. **Language** starts on the addon's own
  language. When your search is only found in other languages, the window says how many and has a
  **Show all languages** button.
- **Only for the map I'm on** shows packs with something for your map.
- **Only my packs** shows the packs that are in your library.
- **Sort**: most downloaded, newest, or A-Z.

The type, language and sorting are remembered. The two ticks aren't, so the window never opens
nearly empty.

Click a pack to see what's in it: its description, maps, tags, version, and the names of its folders,
chains and macros.

## What the marks mean

Point at a mark to read what it means.

| Mark | Means |
|---|---|
| **Official** | Made by the maker of this addon. |
| **New** | It came to the library in the last 30 days. |
| **Added** | It's in your library. |
| **Machine-translated** | Translated by a program, so read its messages before you use them. |
| **Uses Advanced options** | Some of its macros use an [advanced option](Advanced-Options). They can't be sent while that box is off. |
| **Needs a newer addon** | Your version of the addon can't read it. Update the addon first. |

## Get a pack

1. Select the pack and click **Get this pack**.
2. The import preview opens. **Point at a macro to read its lines.** Untick what you don't want.
3. Click **Import selected**. Nothing is added before that, and **Undo import** takes it back.

A pack always goes into **new folders**: its macros at the top level, its chains under **Chains**, its
scheduled macros under **Scheduled**. It never changes a folder you have. If you already have a folder
with that name, the new one gets " (2)", and the preview says so.

Packs never bring hotkeys, and importing never sends anything. After that the macros are yours: read
them before you use them, and change what you like.

<!-- screenshot: get-packs-preview.png (docs/screenshots.md) -->
> 📷 *Screenshot to come: a pack's import preview, with a macro's lines.*

A pack that's in your library shows **Show in library** instead. To get it afresh, delete its folder
first.

## Packs you downloaded from the website

They work the same way: import the file with **Import and export** > **Import...**. The packs' files
say which pack they are, so the window shows them as **Added** too. The oldest files (version 1 of my own
packs) don't say it, so the window doesn't know those.

## Newer versions

The window doesn't update a pack by itself, or tell you yet when there's a newer version. You can compare:
the pack's details show the library's version, and the pack's folder in your library shows yours. To get
the newer one, delete the folder and get the pack again. Export anything you changed in it first.

## Report a problem with a pack

Select the pack and click **Report a problem**. GitHub's form opens in your web browser with the pack
filled in. You need a (free) GitHub account.

## Share a pack of your own

Players can send in packs too:
[Share a pack](https://github.com/Marthisdil/GW2_Chat_Messages_Macro_Packs#share-a-pack) says how.

## When it goes online

Only when you ask it to:

- the first time you open the window after starting the game, it loads the library's list;
- **Get this pack** downloads that pack.

It never does so by itself. Both come from GitHub, and nothing about you or your macros is sent. As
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
