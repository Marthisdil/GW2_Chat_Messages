# Reporting a problem

Found a bug, or have an idea? Tell me on GitHub. The easiest way is **from the game**: the addon
fills in most of the report for you. You need a (free) GitHub account to send one.

## From the game

1. Open the form: click the **?** button at the end of the library's toolbar (just before the
   gear), then **Report a problem** or **Suggest a feature**.
   **After an error,** click **Copy to clipboard** in the error window instead, then **Open the bug
   report form**: the error is in the form already.
2. Write what happened, the steps and how often it happens (or your idea, and why it would help).
   What you leave empty you can fill in on GitHub.
3. Look through what the addon adds (see below). Untick what you don't want to share, or click
   **Edit** to change it.
4. Click **Open it on GitHub**. GitHub's form opens in your web browser, filled in. Sign in if it
   asks you to, check it, add pictures if you like, and press the button at the end of the page.

In full screen, the browser opens behind the game: switch to it with Alt+Tab.

<!-- screenshot: report-form.png (docs/screenshots.md) -->
> 📷 *Screenshot to come: the Report a problem form with an error in it.*

<!-- screenshot: report-github.png (docs/screenshots.md) -->
> 📷 *Screenshot to come: the Report it on GitHub? window.*

**If the page comes up empty** (this can happen after signing in), go back to the game, click
**Copy it all** in the form and paste it into the page with Ctrl+V.

**If the report is too long** for the page's address, the form says which parts are missing. The
whole report is then on your clipboard: paste it into **Error report** with Ctrl+V.

## What a report contains

**The addon never sends anything by itself.** Nothing leaves your PC until you click **Open it on
GitHub**, and nothing is posted until you submit GitHub's form. Everything that goes along is on the
form first. **Everyone can read a report once it's posted.**

| Part | What's in it |
|---|---|
| Always | The addon's version and build, the Nexus version and the time (you can change the time). |
| The error | What went wrong, what you did, where you were in game (the mode and the map), your system (Windows, or Wine or Proton) and Nexus' and the addon's language. |
| Your settings | Text size, language, whether [Advanced options](Advanced-Options) is on, and your system. |
| Setup check | The list from [Check my setup](Safety-and-Troubleshooting#check-my-setup). It can name macros and their hotkeys. |
| Your last sends | Up to 10 entries of the [send log](Sending-Macros#send-log): the time, the macro's name, its hotkey and channels, and what happened. |

**Not in it:** what your lines say, whisper names, character or account names, passwords or API
keys. Two things to look out for: the names of your macros and folders can be in it, and an error
about a placeholder can quote that placeholder. If a file's path has your Windows account name in it,
the addon replaces the name with `...`.

An idea only carries the addon's version.

The addon can't see the game's own language, so say it in the report if it isn't the same as Nexus'.

## Without the game

Open the [bug report form](https://github.com/Marthisdil/GW2_Chat_Messages/issues/new?template=bug_report.yml)
or the [idea form](https://github.com/Marthisdil/GW2_Chat_Messages/issues/new?template=idea.yml)
yourself. If you copied an error earlier, paste it into **Error report**. Otherwise fill in **Addon
version** and **Build** by hand: they're at the end of every tab of the addon's settings (scroll
down; the gear at the end of the library's toolbar, or Nexus > Options > Chat Messages), for example
"Chat Messages 2026.12.09.1951" and "Build abc1234, 2026-12-09 07:17 UTC".

## What helps most

- **The steps**, from opening the library: what you clicked and pressed, in order.
- **How often:** every time, sometimes, or once so far.
- **The macro's lines,** if it's about sending: each line with its channel (or, with
  [Advanced options](Advanced-Options) on, the macro's Raw text).
- **A screenshot,** with character names hidden.

Take out anything private first. Whisper recipients can be replaced with `Name.1234`, and never
paste passwords or API keys.

## Ideas

<!-- screenshot: suggest-feature.png (docs/screenshots.md) -->
> 📷 *Screenshot to come: the Suggest a feature form.*

Use the **Idea or request** form. Ideas are collected and discussed before anything is built,
and some won't fit, for example anything close to what
[ArenaNet's macro policy](ArenaNet-Policies) doesn't allow.
