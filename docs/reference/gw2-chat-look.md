# How the game's chat looks

What a line of each channel looks like in Guild Wars 2's chat, for **Preview**
(`docs/design.md`, "Preview in the chat look"; the code is `src/ChatLook.*`). From the owner's
pictures of the English client, 2026-12-23.

![One line per channel, with the names covered](gw2-chat-look.png)

Names and the guild's tag are covered with a bar in the name's colour. The whisper's picture isn't
here: it had another player's name and message in it.

The colours are the average of the brightest pixels of each part, so the edges of the letters and
the see-through background don't darken them.

| Channel | Tag | Before the message | Name | Message |
|---|---|---|---|---|
| Say | `[S]` | name | `#90FF90` | `#FFFFFF` |
| Map | `[M]` | name | `#FB6F57` | `#FFE8D8` |
| Party | `[P]` | name | `#4BC8FF` | `#C5EAFF` |
| Squad | `[Squad]` | name | `#DBFF70` | `#D8FFFD` |
| Squad broadcast | `[Squad]` | `Squad` in the message's colour, no name | | `#D8FFFD` |
| Squad broadcast to a subgroup | `[Squad]` (not confirmed) | `Subgroup` instead of `Squad`, no name (owner, in game, 2027-01-01) | | `#D8FFFD` (not measured) |
| Team | `[T]`, and the map in WvW (`[EBG]`) | name | `#FE3535` | `#FFFFFF` |
| Guild (`/g`) | `[G]` | the guild's tag and the name | `#FFC444` | `#FFFCB1` |
| Guild 1 to 6 | `[G1]`... | the guild's tag and the name | `#A2955D` | `#FFFCB3` |
| Whisper | `[W]` | `To` or `From` in the message's colour, then the other player's name | `#FF70FC` | `#FFA8FC` |
| Emote (`/e`, `/wave`) | none | name, no colon | `#B5B5B5` | `#B5B5B5` |

- Every tag is `#D4D4D4`. The colon has the message's colour.
- With a commander tag up, "Commander" stands before the name in the message's colour.
- Only Guild 1 was in the pictures: 2 to 6 are taken to look the same.
- The tags are the English client's. What the German, French and Spanish clients write isn't known.
- With the broadcast, the picture also has a line "Incoming Broadcast" from the commander. Whether the
  game adds it by itself wasn't settled, so Preview doesn't show it.

**What Preview does differently, on purpose:** the player is always **You**, never the character's
name (owner, 2026-12-23), and the time, "Commander", the WvW map and the guild's tag are left out.
