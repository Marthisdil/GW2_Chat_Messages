# Characters and symbols in Guild Wars 2 chat

Research for the special character picker (`docs/todo.md`, section 3, "Special character
picker"), gathered 2026-11-26. ArenaNet has never published a list of what the chat font can
draw, so everything here comes from players' tests. **Treat it as a starting point: each group
the picker offers still needs an in-game check** (see "Still to check in game" below).

## The short version

- **Works (community-tested):** almost everything in Latin-1 (accented letters,
  `£ ¥ ¢ © ® ° ± × ÷ ¿ ¡` ...; our own test found `¤ · ¸ ÿ` blank, see below), general punctuation (`– — ‘ ’ “ ” • … ‰ ′ ″ ‹ › ‼`), letterlike symbols (`™ № ℃ Ω`),
  arrows, maths operators, technical symbols, circled and bracketed numbers and letters
  (`① ⑳ Ⓐ ⓩ`), box drawing, geometric shapes (`■ □ ▲ ▼ ◆ ● ○`), the first part of
  Miscellaneous Symbols up to ♪ (`☀ ☁ ★ ☆ ☠ ☮ ☯ ☺ ♀ ♂ ♔-♟ ♠ ♣ ♥ ♦ ♪`), a few currency signs
  (`€ ₣ ₤ ₹ ₽ ...`), and CJK ideographs U+4E00 to U+9FA5.
- **Our own test of every character (session AG, 2026-12-12, largest font, see "Pasted, every
  character" below) is the list to trust:** about 1,130 characters outside the code page show
  when pasted (shapes, arrows, maths, circled numbers and letters, ★ ♥ ♪ ☠, CJK brackets and
  the CJK ideographs tried), and it disagrees with the players' list in places: ☀ ☺ ☎ the
  zodiac signs, half the chess pieces, Dingbats, fractions, Roman numerals, most currency signs
  and most box drawing are blank. The players' tests were done at the smallest chat font size,
  which draws more of them (AG2, see "The smallest font size" below).
- **Doesn't work:** Miscellaneous Symbols from U+266B on (`♫ ♬ ♭ ♮ ♯ ⚔ ⚡ ⛔ ...`), Dingbats
  (`✓ ✔ ✗ ✦ ✯ ❤`), Cyrillic, Greek, Hangul, Japanese kana, fullwidth letters, and colour emoji
  (😀 🎉 👍 and the rest of U+1F000 and up). Hebrew, Arabic and Thai were blank in the first
  test by hand.
- **A character the font can't draw** shows as an empty space, a small rectangle or a tall
  rectangle. It's still sent: a player who copies the line out of chat gets the real character
  back. So a wrong pick doesn't fail the send, it just looks broken to everyone.
- **Font size matters:** the two sizes use different fonts, and the **smallest** draws more
  (AG2: ☀ ☎, all box drawing, Hangul ...). Everything that showed at the largest size also
  showed at the smallest, so the largest size's list is what works at every size, and that's
  all the picker can rely on. The chat input box draws like the largest size, so a pasted
  character can look blank while typing and still show once sent.
- **Other boxes:** most of the working characters also show in the LFG panel, the squad message
  and the guild message of the day.

## The tested groups in detail

From the GW2 Wiki user page *User:MithranArkanere/Charset* (tested in the smallest chat font).
Code points are Unicode; every character below U+10000 is one UTF-16 unit, so it counts as one
of the 199.

| Block | Range | Result | Notes |
|---|---|---|---|
| Basic Latin (ASCII) | U+0020-007E | Works | Plain keyboard text. |
| Latin-1 Supplement | U+00A0-00FF | All but `¤ · ¸ ÿ` (our test, 2026-12-10) | U+0080-009F (control codes) turn into other letters: never offer them. |
| General Punctuation | U+2000-206F | All work | U+2000-200F and U+2028-202F (spaces, joiners, direction marks) turn into letters: never offer them. |
| Currency Symbols | U+20A0-20CF | Listed ones work | `₣ ₤ ₧ € ₸ ₹ ₺ ₻ ₼ ₽ ₾`, plus `£ ¥ ¢ $` from Latin-1/ASCII (`¤` only at the smallest size, in our test). |
| Letterlike Symbols | U+2100-214F | Whole block listed | `℃ ℉ № ™ Ω ℮ ℹ ⅋` ... |
| Arrows | U+2190-21FF | Whole block listed | `← ↑ → ↓ ↔ ↕ ↖ ↗ ↘ ↙ ⇐ ⇒ ⇦ ⇧ ⇨ ⇩ ↺ ↻` ... |
| Mathematical Operators | U+2200-22FF | Whole block listed | `∞ √ ≈ ≠ ≤ ≥ ∑ ∆ ∴ ⊕ ⋆` ... |
| Miscellaneous Technical | U+2300-23FA | Whole range listed | `⌂ ⌘ ⌚ ⌛ ⏎ ⏩ ⏪ ⏰ ⏳ ⏸ ⏹ ⏺` ... (the emoji-looking ones show as plain text glyphs). |
| Enclosed Alphanumerics | U+2460-24FF | Whole block listed | `① - ⑳`, `⑴ - ⒇`, `⒈ - ⒛`, `⒜ - ⒵`, `Ⓐ - Ⓩ`, `ⓐ - ⓩ`, `⓪ ⓫ - ⓿`. |
| Box Drawing | U+2500-257F | Whole block listed | `─ │ ┌ ┐ └ ┘ ├ ┤ ┬ ┴ ┼ ═ ║ ╔ ╗ ╚ ╝ ╭ ╮ ╯ ╰ ╱ ╲ ╳`. |
| Geometric Shapes | U+25A0-25FF | Whole block listed | `■ □ ▪ ▫ ▬ ▲ △ ► ▼ ▽ ◄ ◆ ◇ ○ ◎ ● ◐ ◑ ◢ ◣ ◤ ◥ ◯`. |
| Miscellaneous Symbols | U+2600-266A | Works | `☀ ☁ ☂ ☃ ☄ ★ ☆ ☎ ☐ ☑ ☒ ☕ ☘ ☚ ☛ ☜ ☝ ☞ ☟ ☠ ☢ ☣ ☮ ☯ ☹ ☺ ☻ ☼ ☽ ☾ ♀ ♂ ♈-♓ ♔-♟ ♠ ♡ ♢ ♣ ♤ ♥ ♦ ♧ ♨ ♩ ♪`. |
| Miscellaneous Symbols | U+266B-26FF | **Doesn't work** | `♫ ♬ ♭ ♮ ♯ ♻ ⚐ ⚑ ⚔ ⚠ ⚡ ⛔ ⛪` ... |
| CJK Unified Ideographs | U+4E00-9FA5 | Included | From the Chinese client's font. Japanese kana (U+3040-30FF) aren't, so Japanese text mostly breaks. |

A guild forum post (doncpauli.com, 2015) also lists, as usable, a few characters from groups the
wiki page doesn't cover: `✓ ✯` (Dingbats), `웃 유` (Hangul), `٩ ۶` (Arabic-Indic), `†` (General
Punctuation, so covered) and `© ™ ®`. These are one player's list, more than ten years old.

## Tested in game: Windows-1252

In-game session AE (`docs/in-game-tests.md`, 2026-12-10, build `a8017f3`, a Western PC) sent
every printable Windows-1252 character above ASCII (121) from
[charset-test-1252.json](charset-test-1252.json) in Say, at the smallest and the largest chat
font size. The file was generated from Python's `cp1252` codec (the five undefined codes, the
no-break space and the soft hyphen left out). The addon typed all of them (no red line); what
the chat font drew:

| Character | Code | Alt code | Smallest size | Largest size |
|---|---|---|---|---|
| `ˆ` modifier circumflex | U+02C6 | 0136 | Blank | Blank |
| `˜` small tilde | U+02DC | 0152 | Blank | Blank |
| `¤` currency sign | U+00A4 | 0164 | Shown | Blank |
| `·` middle dot | U+00B7 | 0183 | Blank | Blank |
| `¸` cedilla | U+00B8 | 0184 | Blank | Barely (a tiny mark) |
| `ƒ` florin | U+0192 | 0131 | Blank | Blank |
| `ÿ` y with diaeresis | U+00FF | 0255 | Blank | Blank |

The other 114 showed at both sizes: `€ ‚ „ … † ‡ ‰ ‹ ‘ ’ “ ” • – — ™ › ¡ ¢ £ ¥ ¦ § ¨ © ª « ¬ ® ¯
° ± ² ³ ´ ¶ ¹ º » ¼ ½ ¾ ¿ × ÷`, `Š Œ Ž Ÿ` and `À` to `Þ`, `š œ ž µ ß` and `à` to `þ`. `‚ ‹ ›`
are small and easy to mistake for a comma or `< >`. A missing character shows as a blank space,
not a box. What another player sees (AE4) isn't checked yet; it's most likely the same, as the
font is the game's.

So the picker and the wiki's chart leave those seven out. The addon still types them (they're in
the code page); a later idea could warn about them in the editor.

## Pasted by hand (2026-12-12)

The owner pasted four batches into Say with a real Ctrl+V (Windows-1252 PC; chat font size not
noted). None of these characters is on the code page, so the addon can't type them (session AF).

| Group | Showed | Blank or broken |
|---|---|---|
| Miscellaneous Symbols | ★ ☆ ♥ ♠ ♣ ♦ ♪ ☠ ☮ ☯ (☠ in another style) | ☀ ☺ ♫ ♬ ♭ ♯ ⚔ ⚡ ⚠ ⛔ |
| Arrows | ← ↑ → ↓ ↔ ⇒ | |
| Mathematical Operators | ∞ √ ≈ ≠ ≤ ≥ (√ in another style) | |
| Enclosed Alphanumerics | ① ⑳ Ⓐ ⓩ | |
| Box Drawing | ─ ┌ ╔ ═, small and not joined | │ |
| Geometric Shapes | ■ □ ▲ ● ◆ ○ | |
| Dingbats | | ✓ ✔ ✗ ✦ ✯ ❤ |
| Hangul, Greek, Hebrew, Thai, Arabic | | 웃 유, α β γ Ω, א, ก, ا (five showed a small mark, the rest nothing) |

The fuller test below (session AG) agrees with every one of these.

## Pasted, every character (session AG, 2026-12-12)

The owner pasted all 143 lines of [paste-test.txt](paste-test.txt) by hand (Notepad, Ctrl+C,
then Ctrl+V in the game's chat), at the **largest** chat font size, on a Western PC
(Windows-1252). Each character has a label in front of it, so a blank still shows which one it
was. Of 2,245 characters tried, 1,162 showed and 1,083 were blank (nothing drawn, only the
label). About 1,130 of those that showed aren't on the Windows-1252 code page, so only a paste
can send them.

- **A pasted chat command works:** every line starts with `/s` and went to Say, the `/s` taken
  as the command and not shown. After about a dozen lines the game said "Your message was
  suppressed due to excessive messaging"; the owner then made a squad and the rest went there
  (with "No one hears you." when they were alone in it). Pasting many lines quickly hits the
  game's spam limit, as typing would.
- **The font is patchy inside a block:** ☠ shows but ☀ doesn't; ♖ ♙ ♜ ♟ show, the other chess
  pieces don't. Only characters tested one by one can be allowed.
- **Tall box and block characters are missing:** in Box Drawing and Block Elements, characters
  that reach the top of the line (│ └ ┘ ├ ┤ ┴ ┼ ║ ╚ ╝ ▀ █ ░ ▒ ▓, the left and right blocks)
  are blank, while those that stay in the middle or lower part show (─ ┌ ┐ ┬ ═ ╔ ╗ ▁ to ▇ ▖ ▗);
  ┳ shows and ┻ doesn't. It looks as if the game drops glyphs taller than a chat line (a guess
  from the pattern). Lines drawn with box characters therefore can't be joined.
- **A look-alike can stand in:** the ohm sign Ω (U+2126) shows, Greek Ω (U+03A9) doesn't; the
  Kelvin sign K (U+212A) shows. The "nearest character" idea (`docs/todo.md`, removed 2026-12-14) could have used this.
- **Thin pieces:** the bracket pieces in U+239B to U+23B3 (⎛ ⎜ ⎝ ...) are thin or blank; only
  the ones listed below as showing were clearly seen.

| Group (range) | Showed | Blank |
|---|---|---|
| Miscellaneous Symbols (U+2600-26FF) | 80 of 256 | ☀ ☎ ☔ ☕ ☹ ☺ ☻ ☼ ♄, the zodiac ♈-♐ ♓, ♔ ♕ ♗ ♘ ♚ ♛ ♝ ♞, everything from ♫ (U+266B) on |
| Geometric Shapes (U+25A0-25FF) | 95 of 96 | ◯ |
| Arrows (U+2190-21FF) | 109 of 112 | ↨ ↩ ↪ |
| Enclosed Alphanumerics (U+2460-24FF) | 150 of 160 | ⓵ to ⓾ (double-circled) |
| Latin Extended-A (U+0100-017F) | 10 of 128 | all but ı Ł ł and the seven already on Windows-1252 (Œ œ Š š Ÿ Ž ž) |
| Dingbats (U+2700-27BF) | 0 of 192 | all |
| Misc Symbols and Arrows (U+2B00-2B5F) | 0 of 96 | all (⬅ ⬆ ⭐ ...) |
| General Punctuation (U+2010-205E) | 65 of 71 | ‖ ‾ ⁀ ⁂ ⁐ ⁑ |
| Letterlike Symbols (U+2100-214F) | 69 of 80 | ℌ ℏ ℔ ℟ ℣ ℨ Å (U+212B) ⅆ ⅈ ⅉ ⅊ |
| Number Forms (U+2150-218B) | 0 of 60 | all (⅓ ⅛ Ⅰ Ⅻ ...) |
| Superscripts and Subscripts (U+2070-209C) | 32 of 42 | ⁰ ⁱ ⁵ ⁶ ⁷ ⁸ ⁹ ⁺ ⁽ ⁾ (shown: ⁴ ⁻ ⁼ ⁿ and every subscript) |
| Currency Symbols (U+20A0-20C0) | 1 of 33 | all but € (₣ ₤ ₹ ₽ too, which the players listed) |
| Mathematical Operators (U+2200-22FF) | 243 of 256 | ∄ ∛ ∜ ∬ ∭ ∮ ∯ ∰ ∱ ∲ ∳ ⋚ ⋛ |
| Miscellaneous Technical (U+2300-23FF) | 199 of 256 | ⌃ ⌇ ⌚ ⌛ ⌠ ⌡ ⌬ ⌽ ⍉ ⍋ ⍑ ⍒ ⍡ ⍢ ⍥ ⍭ ⍻ ⍼ ⎅ ⎈ ⎙, most bracket pieces, ⏐ ⏚ ⏜-⏡ ⏰-⏳ ⏻-⏿ |
| Box Drawing and Block Elements (U+2500-259F) | 56 of 160 | the tall ones (see above) |
| CJK Symbols and Punctuation (U+3000-303F) | 31 of 57 | U+3020 to U+303F (〠 〡 ... 〰 〽) |
| Halfwidth and Fullwidth Forms (U+FF01-FF5F) | 0 of 95 | all |
| Greek, Cyrillic, Hangul, kana, emoji (one line each) | 0 | all |
| CJK ideographs (人 大 中 日 月 山 火 水 木 金 土 王 心 力 口 女) | 16 of 16 | |
| Face pieces (ʖ ಠ ツ ¯ ° ᐛ ( ノ ) ヽ ┻ ━ ┳ ᕕ ᕗ) | ¯ ° ( ) ━ ┳ | the rest |

**The characters that showed, outside Windows-1252** (the paste path's allow-list,
`PasteRules::Allowed` in `src/PasteRules.cpp`, 1,132 characters: change both together; AG2 found
none of them blank at the smallest size):

```
Misc Symbols    ☁ ☂ ☃ ☄ ★ ☆ ☇ ☈ ☉ ☊ ☋ ☌ ☍ ☏ ☐ ☑ ☒ ☓ ☖ ☗ ☘ ☙ ☚ ☛ ☜ ☝ ☞ ☟ ☠ ☡ ☢ ☣ ☤ ☥
                ☦ ☧ ☨ ☩ ☪ ☫ ☬ ☭ ☮ ☯ ☰ ☱ ☲ ☳ ☴ ☵ ☶ ☷ ☸ ☽ ☾ ☿ ♀ ♁ ♂ ♃ ♅ ♆ ♇ ♑ ♒ ♖ ♙ ♜
                ♟ ♠ ♡ ♢ ♣ ♤ ♥ ♦ ♧ ♨ ♩ ♪
Shapes          ■ □ ▢ ▣ ▤ ▥ ▦ ▧ ▨ ▩ ▪ ▫ ▬ ▭ ▮ ▯ ▰ ▱ ▲ △ ▴ ▵ ▶ ▷ ▸ ▹ ► ▻ ▼ ▽ ▾ ▿ ◀ ◁
                ◂ ◃ ◄ ◅ ◆ ◇ ◈ ◉ ◊ ○ ◌ ◍ ◎ ● ◐ ◑ ◒ ◓ ◔ ◕ ◖ ◗ ◘ ◙ ◚ ◛ ◜ ◝ ◞ ◟ ◠ ◡ ◢ ◣
                ◤ ◥ ◦ ◧ ◨ ◩ ◪ ◫ ◬ ◭ ◮ ◰ ◱ ◲ ◳ ◴ ◵ ◶ ◷ ◸ ◹ ◺ ◻ ◼ ◽ ◾ ◿
Arrows          U+2190 to U+21FF except ↨ ↩ ↪
Enclosed        U+2460 to U+24FF except ⓵ to ⓾
Latin           ı Ł ł
Punctuation     ‐ ‑ ‒ ― ‗ ‛ ‟ ‣ ․ ‥ ‧ ‱ ′ ″ ‴ ‵ ‶ ‷ ‸ ※ ‼ ‽ ‿ ⁁ ⁃ ⁄ ⁅ ⁆ ⁇ ⁈ ⁉ ⁊ ⁋ ⁌
                ⁍ ⁎ ⁏ ⁒ ⁓ ⁔ ⁕ ⁖ ⁗ ⁘ ⁙ ⁚ ⁛ ⁜ ⁝ ⁞
Letterlike      U+2100 to U+214F except ℌ ℏ ℔ ℟ ℣ ℨ Å ⅆ ⅈ ⅉ ⅊
Super/subscript ⁴ ⁻ ⁼ ⁿ ₀ ₁ ₂ ₃ ₄ ₅ ₆ ₇ ₈ ₉ ₊ ₋ ₌ ₍ ₎ ₐ ₑ ₒ ₓ ₔ ₕ ₖ ₗ ₘ ₙ ₚ ₛ ₜ
Maths           U+2200 to U+22FF except ∄ ∛ ∜ ∬ ∭ ∮ ∯ ∰ ∱ ∲ ∳ ⋚ ⋛
Technical       ⌀ ⌁ ⌂ ⌄ ⌅ ⌆ ⌈ ⌉ ⌊ ⌋ ⌌ ⌍ ⌎ ⌏ ⌐ ⌑ ⌒ ⌓ ⌔ ⌕ ⌖ ⌗ ⌘ ⌙ ⌜ ⌝ ⌞ ⌟ ⌢ ⌣ ⌤ ⌥ ⌦ ⌧
                ⌨ 〈 〉 ⌫ ⌭ ⌮ ⌯ ⌰ ⌱ ⌲ ⌳ ⌴ ⌵ ⌶ ⌷ ⌸ ⌹ ⌺ ⌻ ⌼ ⌾ ⌿ ⍀ ⍁ ⍂ ⍃ ⍄ ⍅ ⍆ ⍇ ⍈ ⍊ ⍌
                ⍍ ⍎ ⍏ ⍐ ⍓ ⍔ ⍕ ⍖ ⍗ ⍘ ⍙ ⍚ ⍛ ⍜ ⍝ ⍞ ⍟ ⍠ ⍣ ⍤ ⍦ ⍧ ⍨ ⍩ ⍪ ⍫ ⍬ ⍮ ⍯ ⍰ ⍱ ⍲
                ⍳ ⍴ ⍵ ⍶ ⍷ ⍸ ⍹ ⍺ ⍽ ⍾ ⍿ ⎀ ⎁ ⎂ ⎃ ⎄ ⎆ ⎇ ⎉ ⎊ ⎋ ⎌ ⎍ ⎎ ⎏ ⎐ ⎑ ⎒ ⎓ ⎔ ⎕ ⎖
                ⎗ ⎘ ⎚ ⎛ ⎞ ⎡ ⎤ ⎧ ⎫ ⎯ ⎰ ⎱ ⎲ ⎵ ⎶ ⎺ ⎻ ⎼ ⎽ ⎾ ⎿ ⏀ ⏁ ⏂ ⏃ ⏄ ⏅ ⏆ ⏇ ⏈ ⏉
                ⏊ ⏋ ⏌ ⏍ ⏎ ⏏ ⏑ ⏒ ⏓ ⏔ ⏕ ⏖ ⏗ ⏘ ⏙ ⏛ ⏢ ⏣ ⏤ ⏥ ⏦ ⏧ ⏨ ⏩ ⏪ ⏫ ⏬ ⏭ ⏮ ⏯
                ⏴ ⏵ ⏶ ⏷ ⏸ ⏹ ⏺
Box and blocks  ─ ━ ┄ ┅ ┈ ┉ ┌ ┍ ┎ ┏ ┐ ┑ ┒ ┓ ┬ ┭ ┮ ┯ ┰ ┱ ┲ ┳ ╌ ╍ ═ ╒ ╓ ╔ ╕ ╖ ╗ ╤
                ╥ ╦ ╭ ╮ ╱ ╲ ╳ ╴ ╶ ╷ ╸ ╺ ╻ ╼ ╾ ▁ ▂ ▃ ▄ ▅ ▆ ▇ ▖ ▗
CJK             、 。 〃 〄 々 〆 〇 〈 〉 《 》 「 」 『 』 【 】 〒 〓 〔 〕 〖 〗 〘 〙 〚 〛 〜 〝 〞 〟
                人 大 中 日 月 山 火 水 木 金 土 王 心 力 口 女 (only these 16 tried)
```

## The smallest font size (session AG2, 2026-12-12)

The owner pasted the 22 lines with blanks or tall characters again at the **smallest** chat font
size: P01 to P07, P11, P39, P83, P118 to P127, P138 and P141. **The smallest size draws more,
not less:** every character that showed at the largest size showed here too, and many that were
blank there show here. So the two sizes use different fonts, and the players' lists (made at the
smallest size) aren't wrong, only made at the other size.

| Line | Blank at the largest size (AG4) | At the smallest size (AG2) |
|---|---|---|
| P01 (U+2600) | ☀ ☎ | all 16 show |
| P02 (U+2610) | ☔ ☕ | ☔ ☕ still blank |
| P03 (U+2620) | none | all 16 show |
| P04 (U+2630) | ☹ ☺ ☻ ☼ | ☻ ☼ show; ☹ ☺ still blank |
| P05 (U+2640) | ♄ ♈ ♉ ♊ ♋ ♌ ♍ ♎ ♏ | ♄ ♊ ♌ ♍ ♏ show; ♈ ♉ ♋ ♎ still blank |
| P06 (U+2650) | ♐ ♓ ♔ ♕ ♗ ♘ ♚ ♛ ♝ ♞ | ♕ ♘ ♛ ♞ show; ♐ ♓ ♔ ♗ ♚ ♝ still blank |
| P07 (U+2660) | ♫ ♬ ♭ ♮ ♯ | still blank |
| P11 (U+26A0) | all | still all blank |
| P39 (U+24F0) | ⓵ to ⓾ | all 16 show |
| P83 (U+20A0) | all but € | ₣ ₤ ₧ show too; the rest still blank |
| P118 to P125 (U+2500-257F) | the tall ones (│ └ ┘ ├ ┤ ┴ ┼ ║ ╚ ╝ ...) | all 128 show |
| P126 (U+2580) | ▀ █ ▉ ▊ ▋ ▌ ▍ ▎ ▏ | all 16 show |
| P127 (U+2590) | all but ▖ ▗ | all but ▓ show |
| P138 (Greek) | all | still all blank |
| P141 (Hangul) | all | all 16 show |

- **The allow-list stays as drafted** (the list above): nothing on it was blank at the smallest
  size. A character that shows only at the smallest size (☀ ☎, the tall box drawing, Hangul
  ...) isn't added, because a player at a larger size would see a blank. The other 121 lines
  weren't pasted at the smallest size; going by these 22, they show there too.
- **The chat input box draws like the largest size:** at the smallest size, P127 typed into the
  box showed only ▖ ▗ (the largest size's pattern), while the sent line showed all but ▓. So a
  pasted character can look blank in the box and still show once sent. The paste path's help
  text could say so.

## What doesn't show, and the reports behind it

- **Cyrillic:** Russian- and Ukrainian-speaking players report having to switch to an English
  keyboard layout, because the chat font has no Cyrillic (official forum threads "Add Cyrillic
  Symbols" on the old forum, and "Cyrillic ingame", 2021).
- **Japanese:** kana and most kanji don't show (official forum "Can we have 日本語 text in
  game?", "Japanese language input support", 2021). A reply there points out GW2 has no Japanese
  client, so it has no Japanese font.
- **Chinese and Korean:** an old support thread ("Asian/Chinese text in chat box shows up
  blank") reports Traditional Chinese and Hangul showing while Simplified Chinese and Japanese
  didn't. That matches the wiki's CJK range but is mixed evidence; test before offering any.
- **Colour emoji:** there's no sign the chat has ever drawn them, and the official forum thread
  asking for them ("emoji update to ingame chat") is a request, not a change. They're outside
  U+FFFF, so each would also cost **two** of the 199 units.
- **A past bug:** one official forum thread ("chat horribly bugged and not taking many
  letters") describes a time when chat dropped most non-ASCII letters; a developer was looking
  into it. A game update can change the font, so the picker's list may need re-checking after
  big patches.

## How a player can type them

- **Alt codes give only the PC's code page.** Hold **Alt**, type `0` and the character's number
  on the **number pad** (Num Lock on), let go of Alt: Windows gives the character with that
  number in the PC's code page (Windows-1252 on a Western PC: Alt+0149 is `•`, Alt+0169 is `©`).
  That works in any program, so also in the addon's editor (in-game check V10) and most likely in
  the game's own chat (AG6 checks it). The wiki's chart (Editing macros, "Special characters")
  lists the useful ones with their codes.
- **A code without the leading 0** (Alt+3, Alt+14) uses the old DOS code page (437 on a Western
  PC: ♥ ♫ ☺ ► ...). The game's window isn't a Unicode window, so Windows turns that into the
  Windows-1252 byte it hands the game: most likely a `?`, nothing, or a look-alike, not ♥. AG6
  checks it; until then the picker and the wiki show no such codes.
- **Characters outside the code page have no Alt code that works in the game.** Windows' Unicode
  Alt input (Alt + `+` + hex, with the `EnableHexNumpad` registry setting) only reaches Unicode
  windows, and `KEYEVENTF_UNICODE` typing ends as a `?` (session AF). A player can only copy
  such a character and paste it with Ctrl+V; the addon could do the same only with a paste path
  (`docs/todo.md`, section 7, "Special characters the code page lacks", step 4).
- **Every code page is different:** Alt+0163 is `£` on a Western PC but `Ł` on a Central European
  one, and a Chinese or Japanese PC's code page uses two bytes for most characters above 127
  (no Alt+0 code for them). So the picker works out each character's Alt code on the player's own PC
  (`CodePage::ToBytes`: one byte from 128 up gives "Alt+0" and its number; anything else, no
  code), never from a table.

## What this means for the picker

**What it offers:**

- **Only tested characters:** the 114 Windows-1252 characters that show (session AE), and, if a
  paste path is built, the list from "Pasted, every character" above (session AG; AG2 took
  none out at the smallest size). Hand-picked, not whole blocks: leave out the
  near-duplicates (‐ ‑ ‒ beside – —), the political and religious symbols that can offend
  (☭ ☪ ☦ ... are a call for the owner), and the CJK ideographs (too many, and the addon's font
  would need them: see below).
- **Never offer** control codes (U+0000-001F, U+007F-009F), the invisible spaces, joiners and
  direction marks (U+2000-200F, U+2028-202F, U+2060-206F), variation selectors (U+FE00-FE0F), or
  the seven Windows-1252 characters that show blank (`ˆ ˜ ¤ · ¸ ƒ ÿ`).
- **Each cell says whether this PC can send it** (owner, 2026-12-10): a character on the PC's
  code page is clickable ("typed"); one on the paste list is clickable and marked "pasted" only
  once a paste path exists; anything else is dimmed and can't be clicked.
- **Length:** every offered character is one UTF-16 unit, one of the 199.

**Layout (owner, 2026-12-12: tabbed and grouped):**

- A small window opened from an icon beside the line's message box. A **Recent** row at the
  top (the last 16 picked, saved in `settings.json`), then **tabs**, one per family, so no tab
  needs paging; a tab longer than the window scrolls.
- **The tabs, in this order**, each split into small headed groups, in Unicode order within a
  group:

  | Tab | Groups (examples) |
  |---|---|
  | Punctuation | dashes and dots `– — • … ‣`; quotes `“ ” ‘ ’ „ « » ‹ ›`; marks `† ‡ § ¶ ¿ ¡ ‼ ‽ ※` |
  | Money and signs | money `€ £ ¥ ¢`; signs `© ® ™ ° № ℃ ℉ ℗ ℮` |
  | Maths | basic `± × ÷ ½ ¼ ¾ ‰ µ`; relations `≈ ≠ ≤ ≥ ≡ ∝`; sets and logic `∈ ∉ ⊂ ⊃ ∩ ∪ ∧ ∨ ∀ ∃`; operators `∑ ∏ √ ∞ ∫ ∂ ∆ ∇ ⊕ ⊗` |
  | Arrows | simple `← ↑ → ↓ ↔ ↕ ↖ ↗ ↘ ↙`; double `⇐ ⇑ ⇒ ⇓ ⇔`; round `↺ ↻ ↶ ↷`; others |
  | Shapes | squares `■ □ ▪ ▫ ▣`; triangles `▲ △ ▶ ▷ ▼ ▽ ◀ ◁`; diamonds and circles `◆ ◇ ◈ ● ○ ◎ ◐ ◑`; technical `⌂ ⌘ ⏎ ⏏ ⏩ ⏪ ⏸ ⏹` |
  | Symbols | cards `♠ ♥ ♦ ♣ ♤ ♡ ♢ ♧`; stars `★ ☆`; music `♩ ♪`; weather and sky `☁ ☂ ☃ ☄ ☽ ☾`; signs `☠ ☢ ☣ ☮ ☯ ♀ ♂`; chess `♖ ♙ ♜ ♟`; hands `☚ ☛ ☜ ☝ ☞ ☟`; boxes `☐ ☑ ☒` |
  | Numbers | circled `① - ⑳ ⓪ ⓫ - ⓴`; in brackets `⑴ - ⒇`; with a dot `⒈ - ⒛`; small `¹ ² ³ ⁴ ₀ - ₉` |
  | Letters | accented letters (the code page's); circled `Ⓐ - Ⓩ ⓐ - ⓩ`; in brackets `⒜ - ⒵`; letterlike `ℂ ℕ ℝ ℤ ℓ ℵ ℯ` |
  | Lines | box pieces that show `─ ━ ┌ ┐ ┬ ═ ╔ ╗ ╱ ╲ ╳`; blocks `▁ ▂ ▃ ▄ ▅ ▆ ▇` |
  | CJK | brackets and marks `、 。 「 」 『 』 【 】 〈 〉 《 》 〒` |

  On a Western PC without a paste path, most of Maths, Arrows, Shapes, Symbols, Numbers, Lines
  and CJK is dimmed: the tab still shows them (so a player sees what exists), and its name says
  how many can be used ("Arrows (0 of 109)"). A tab with nothing usable could also be hidden: to
  decide when it's built.
- **Hovering a character** shows a tooltip with:
  - the character, large, and its English name and code ("Black heart suit, U+2665");
  - how it gets into chat: **"Alt + 0 1 6 9"** (the keys to press on the number pad, worked
    out for this PC's code page) for a typed one; "Pasted into chat (no Alt code)" for a pasted
    one; "Can't be sent from this PC" for a dimmed one;
  - "1 of the 199 characters".
- **Clicking** inserts the character at the text cursor of the message box the picker was
  opened from (not at the end), and adds it to Recent. The window stays open until it loses
  focus or Escape, so several can be picked in a row.
- **Names:** the tooltip's names are a built-in table of short English names; they're `TX`
  texts like every other UI text, so translators can translate them (a few hundred short names; a
  name missing in a language falls back to English).

**The addon's own font:** the picker draws in Nexus' ImGui font. That font must have these glyph
ranges, or the picker shows "?" even where the game shows the character. The plan (`docs/todo.md`,
"Special character picker") is a built-in open-licence font loaded with just the picker's
characters; at start each one is checked with `ImFont::FindGlyphNoFallback` and any the font
lacks is hidden and logged. Never keep an `ImFont*` (`CLAUDE.md`).

**Advanced option?** No (already decided in `docs/todo.md`, kept 2026-12-12 for the tabs and
the hover): it only inserts text, and the dimming keeps it from offering what can't be sent.
Pasted characters follow the paste path, which step 5 put outside Advanced options too (owner, 2026-12-12).

## Still to check in game

**Typed characters: done (2026-12-10).** See "Tested in game: Windows-1252" above.

**Pasted characters: largest font done, smallest font checked (AG2) (2026-12-12),** see
"Pasted, every character" and "The smallest font size" above.
Still open in `docs/in-game-tests.md`, session AG:

- **AG5:** what another player sees: Part 3 of `paste-test.txt` is one line of characters that
  showed and one of characters that didn't, to paste in a party or squad with a friend.
- **AG6:** Alt codes typed straight into the game's chat (Alt+0169, and the DOS-style Alt+3).
- When the picker is built, its own session (the next free letter, priority tier 4) checks each
  tab's characters in chat at both font sizes.

## Sources

- GW2 Wiki, *User:MithranArkanere/Charset*:
  https://wiki.guildwars2.com/wiki/User:MithranArkanere/Charset (read 2026-11-26).
- GW2 Wiki, *Chat* (the 199-character limit): https://wiki.guildwars2.com/wiki/Chat
- doncpauli.com, "Some Cool Symbols usable in gw2 chat" (2015-09-02):
  https://doncpauli.com/topic/some-cool-symbols-usable-in-gw2-chat/
- Official forum, "Cyrillic ingame" (2021): https://en-forum.guildwars2.com/topic/96049-cyryllic-ingame
- Official forum, "Japanese language input support" (2021):
  https://en-forum.guildwars2.com/topic/97553-japanese-language-input-support-%E6%97%A5%E6%9C%AC%E8%AA%9E
- Official forum, "Can we have 日本語 text in game?":
  https://en-forum.guildwars2.com/topic/16434-
- Official forum, "chat horribly bugged and not taking many letters":
  https://en-forum.guildwars2.com/topic/141851-
- Official forum, "emoji update to ingame chat":
  https://en-forum.guildwars2.com/topic/41947-emoji-update-to-ingame-chat/
- Old official forum archive, "Add Cyrillic Symbols":
  https://forum-en.gw2archive.eu/forum/game/gw2/Add-Cyrillic-Symbols
- Old official forum archive, "Asian/Chinese text in chat box shows up blank":
  https://forum-en.gw2archive.eu/forum/support/support/Asian-Chinese-text-in-chat-box-shows-up-blank
- The official forum and the archive block automated reading (bot checks), so their threads are
  summarised from search results, not read in full.
