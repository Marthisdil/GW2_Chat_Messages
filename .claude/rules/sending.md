---
paths:
  - "src/{ChatLine,Hotkey,Hotkeys,TextQueue,TextInput,Cooldown,RandomLine,ChatWait,Placeholders}.*"
  - "src/{SendPlan,CodePage,PasteRules,Clipboard,Sender,ChatLook,SendLog}.*"
  - "src/{Ui,entry}.cpp"
  - "tests/{ChatLine,Hotkey,TextQueue,Cooldown,RandomLine,ChatWait,Placeholder}Tests.cpp"
  - "tests/{SendPlan,CodePage,PasteRules,Clipboard,ChatLook,SendLog}Tests.cpp"
---

# Sending and the input path

- `src/ChatLine.*`: the raw text format (parse and serialize, with English, German, French and
  Spanish commands), the text typed into chat, channel colours, and the 199-unit length (UTF-16
  units, as the game counts), splitting a long line (`SplitLong`), and the space-like characters
  skipped before a `/` (`IsSpaceLike`, also used by `SendPlan` for SEC-013). A broadcast's subgroup ("/3 " at the start of the message;
  `docs/design.md`, "Broadcast targets"): `BroadcastTarget` is the only parser, `IsEmpty` is the question "anything to send?" (never
  `Message.empty()`), and the editor changes a line through `SetSubgroup`, `SetBroadcast` and `SetChannel`. No Nexus or ImGui
  dependency. Tested by `tests/ChatLineTests.cpp`.
- `src/Hotkey.*`: the hotkey combo (key + Ctrl/Alt/Shift), its text form for `macros.json`, and
  which keys are refused (`Refusal`; plain Mouse 3/4/5 are kept on load but never fire:
  `KeepOnLoad`, `Fires`), `MissedKey` (a key pressed while setting a hotkey that never
  reached the hook), and `ShortcutArgs`/`ShortcutCache` (another program's Windows shortcut). `ToString` is the stored (English) form; `Display` is what the user
  sees, translated. No Nexus or ImGui dependency. Tested by `tests/HotkeyTests.cpp`.
- `src/Hotkeys.*`: the WndProc hook that reads presses and captures a new hotkey. It only queues
  presses; the render thread (`Ui.cpp`) matches them to macros and starts the sender.
  `SeenPresses` counts the mouse presses and Escapes that reach the hook (ImGui never sees a
  click on the game world: Nexus only hands it what it wants), for the quick menu window and the
  on-screen folder window to close on; nothing is stopped. `PopMissed` (render thread, only during a capture) reads key states with `GetAsyncKeyState`
  to spot a key that Nexus, another addon or another program's shortcut kept from the hook.
  `WindowsShortcut` (render thread, cached) checks on its own probe thread whether another
  program holds a combo as a Windows global shortcut (`RegisterHotKey`, let go at once); its
  thread starts in `Init` and is joined in `Shutdown`.
- `src/TextQueue.*`: the rules for typing in our own text fields (`docs/design.md`, "Typing in
  our text fields"): which messages are taken or stop the taking (`Decide`), whether a field
  drawn by us has the keyboard (`OursDuringDraw`), the `Gate` (opened by the render thread once
  a frame, closed by the window thread at once) and the single-producer `Ring`. No Nexus, ImGui
  or windows.h dependency. Tested by `tests/TextQueueTests.cpp`. `src/TextInput.*`: its WndProc
  hook (registered after `Hotkeys`, removed first on unload), `BeginFrame` (start of
  `AddonRender`) and `Watch` around each of our draws in `entry.cpp`.
- `src/Cooldown.*`: the hotkey cooldown and the 1-second guard after a send (`Tracker`), per
  macro; only hotkeys wait. No Nexus or ImGui dependency. Tested by `tests/CooldownTests.cpp`.
- `src/RandomLine.*`: "Send one line at random" (`Node::RandomLine`, saved as `"random_line"`):
  which line a send picks (`Pick`: a line with text, never the last pick while another can be
  picked) and the lines handed to the sender with the others emptied (`Only`), so `Sender` and
  `SendPlan` are unchanged. `Ui.cpp`'s `SendMacro` checks every line first (`SendPlan::Build`),
  picks, and keeps the last pick per macro in memory only. No Nexus or ImGui dependency. Tested
  by `tests/RandomLineTests.cpp` (`docs/design.md`, "Send one line at random").
- `src/ChatWait.*`: "Wait until I've finished typing in chat": holds one macro started from Send
  now or the quick menu while the game's chat box is open (`Waiter`: `Hold`, `Tick` with the
  frame's facts, `Drop`; the delay, the 60 s give-up, a map change), its two settings
  (`"wait_for_chat"`, `"wait_for_chat_sec"`) and the drop reasons. `Ui.cpp` ticks it once a frame
  only while a macro waits, draws the box (`###chatmsg_chatwait`) and sends the macro through
  `SendMacro` when it's due; `Sender`/`SendPlan` are unchanged and hotkeys are never held. No
  Nexus or ImGui dependency. Tested by `tests/ChatWaitTests.cpp` (`docs/design.md`, "Waiting for
  chat").
- `src/Placeholders.*`: fills in `{time}`, `{random}`, `{map}` and the other placeholders. The
  clock, random numbers and the map name come in through a `Context`. No Nexus or ImGui
  dependency. Tested by `tests/PlaceholderTests.cpp`. `{txt}` and `{json}` were removed
  (2026-11-23): a line that still uses one is refused, never sent as typed (`UsesRemoved`). Don't
  add a placeholder that reads files or fetches an address written in a macro.
- `src/SendPlan.*`: turns a macro's lines into the exact send steps (open chat, wait, clear leftover text with End + Backspace once per box, type, Tab
  for whispers, Enter, wait) and validates them. A subgroup is typed before a pasted message, left out when the player can't
  broadcast, and refused when a placeholder's value would make it (`ValueMakesTarget`). No Nexus or ImGui dependency. Tested by
  `tests/SendPlanTests.cpp`.
- `src/CodePage.*`: text as the game gets it when typed (SEC-045): GW2's window isn't a Unicode
  window, so typed text goes as the PC's code page bytes (`ToBytes`, no best-fit guesses, never
  a control byte); a character the code page doesn't have can't be typed (`Missing`, `CanType`,
  cached per character for the editor), and `SendPlan` refuses the line. windows.h only in the
  .cpp; no Nexus or ImGui dependency. Tested by `tests/CodePageTests.cpp` with explicit code
  pages.
- `src/PasteRules.*`: the paste path's rules (`docs/design.md`, "Pasting characters the code page
  lacks"): the allow-list (`Allowed`, from `docs/reference/gw2-chat-characters.md`, "Pasted,
  every character": change both together), `Sort`, `StartsCommand`, the clipboard check
  (`Check`; `Clearable` and `Decide` for the `"clear_clipboard"` setting), the Ctrl+V events and
  key-up rule (`PressEvents`, `StillDown`) and the hold (`Hold`). No Nexus, ImGui or windows.h
  dependency. Tested by `tests/PasteRulesTests.cpp` (with
  `SendPlan`'s `Paste` steps). `src/Clipboard.*`: the Windows clipboard for it (read, write with
  the marks, put back, clear, the owner window), sender thread only. Every emptying compares the
  sequence number with the clipboard open (SEC-079). Tested by `tests/ClipboardTests.cpp` on a
  window station of its own (never the user's clipboard; skipped without one).
- `src/Sender.*`: runs a plan on its own thread. Keys and text are executed on the game's window
  thread via a private posted message handled in our WndProc hook (`WndProc_SendToGameOnly`).
  `CanBroadcast` is the commander flag or `SetLieutenant`, which is never saved.
  In-game checks live in `docs/in-game-tests.md`.
- `src/ChatLook.*`: how a sent line reads in the game's chat, for **Preview** (`docs/design.md`,
  "Preview in the chat look"): the tag, "You" (never the character's name) and the message with their
  colours (from `docs/reference/gw2-chat-look.md`: change both together), and the grey line of what's
  typed (`Build`, from `SendPlan::Typed`). No Nexus or ImGui dependency. Tested by
  `tests/ChatLookTests.cpp`. `Ui.cpp` draws it (`DrawPreview`, `LayOutText`).
- `src/SendLog.*`: the send log's rules (the last 50 sends in memory, `Log::Add`/`Finish`,
  repeated ignored presses counted up, `ToText` for the clipboard and a send failure's report)
  and `ChannelSummary` (a macro's channels in words: the log, and the library's and quick menu's
  channel tags). Never holds a line's text. `Ui.cpp` adds the entries on the render thread (from
  `SendMacro` and the sender's status in `PollSender`; the sender itself doesn't know about it)
  and draws the window. No Nexus or ImGui dependency. Tested by `tests/SendLogTests.cpp`.
