# Share a pack

Made some macros or a [chain](Chained-Macros) that others could use? Put them into the
[macro pack library](https://marthisdil.github.io/GW2_Chat_Messages_Macro_Packs/), where every player finds
them with [Get packs](Get-Packs). You start in the game and finish on GitHub, in your web browser.

You need a free [GitHub](https://github.com/signup) account. **Nothing is shared until you submit the form there.**

## From the game

1. In the library, right-click the folder, chain or macro and pick **Export** > **Share to the pack library...**.
2. Fill in what you like. The rest you can fill in on GitHub.
3. Click **Copy the pack and open GitHub's form**. The pack is on your clipboard now, as a
   [share code](Share-Codes), and the form opens in your browser with your texts in it. In full screen the browser
   is behind the game (Alt+Tab).
4. On the form, click into **Share code** and paste with Ctrl+V.
5. Choose **Type** and **Language**, and tick the boxes at the end. GitHub doesn't let the addon do that.
6. Check everything, then press the button at the end of the page.

![Clip: a chain is shared to the pack library, its name, description and tags are typed in, and the window lists what's left to do on GitHub's form](../images/clip-share-pack.gif)

![The Share to the pack library window, filled in](../images/pack-share.png)

<!-- screenshot: pack-share-form.png (docs/screenshots.md) -->
> 📷 *Screenshot to come: GitHub's form with the pack pasted.*

The window stays open and lists the steps. If you copied something else in between, click **Copy the pack again**.

| Field | What to write | At most |
|---|---|---|
| **Pack name** | The folder gets this name in the game. At least 3 characters. | 60 characters |
| **What is it for?** | One or two sentences. | 300 characters |
| **Tags** | Words people may search for, with commas between them. Maps and names in the pack are found without tags. | 15 tags of 30 characters |
| **Name to credit** | Shown with the pack. It doesn't have to be your account name. The addon remembers it. | 60 characters |

A red line says what the library wouldn't take, and the button is grey until it's right.

If you type a lot, or in a language like Chinese, not everything may fit into the link that fills in the form. The window
then names what's missing, with a button to copy each text.

## What's in the pack

- Everything in the folder, chain or macro: names, lines, filters, folder colours, cooldowns and the times of
  [scheduled macros](Scheduled-Macros). [Schedule chains](Schedule-Chains) can't be in a pack yet.
- **Not in it:** hotkeys, [links to text files](Advanced-Options#text-file-links), favourites and on-screen buttons. The
  window says how many hotkeys and links are left out.
- **Notes only if you tick them.** **Include the notes** is off at first, because everyone will be able to read them.
  **Show the notes** lists them all, so you can look before you tick. The line that says where you imported a macro from is
  always left out.

![The window with the notes shown](../images/pack-share-notes.png)

**No other player's name.** The library doesn't take whispers to a name you typed. The window says how many there are, so
you can change them first.

**No sounds of your own.** A scheduled macro's sound that's your own file isn't in the pack, only its name, so the library
doesn't take it. The window says how many there are: pick **Default** or one of Windows' sounds.

## When it's too long to paste

A pack over 60,000 characters doesn't fit into GitHub's form. The window says so, and the button becomes
**Save the file and open GitHub's form**: it saves the pack as a .json file, opens the folder it's in and the form.
Drag the file into **The pack's file** at the end of the form, and leave **Share code** empty. Sometimes the pack fits
without its notes; the window says that too.

![The window for a pack that's too long to paste](../images/pack-share-too-big.png)

The library takes files up to 1 MB. For anything bigger, share a part of it.

## A new version of your pack

Change the pack's folder in your library, then share it again and tick **This is a new version of "..."**. The tick is there
for a folder that came from the library ([Get packs](Get-Packs) marks it), so get your own pack from the library first and
change that one. Only the GitHub account that shared a pack can send a new version of it.

If the pack is somebody else's, leave the tick off and name its author under **What is it for?**. It's a new pack then.

## Without the window

You can also open the
[form](https://github.com/Marthisdil/GW2_Chat_Messages_Macro_Packs/issues/new?template=share-a-pack.yml) yourself and
paste a code from **Export** > **Copy share code**, which never has notes, or drag in a file from **Export** > **Save as a .json file**.
Use a file for a pack that has macros, chains and scheduled macros together: pick them in the
[Export window](Import-and-Export#export-a-selection).

A file from **Save as a .json file** has your notes in it. Look through them first.

## What happens then

1. A check answers in a comment on GitHub within a few minutes. If something is wrong, it says what. Edit your text there, and
   it checks again.
2. I, or someone who helps me, read every message before the pack is published.
3. Then it's in **Get packs** for everyone, under the name you gave, with the licence
   [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/): anyone may use, change and pass it on, and has to name you.
