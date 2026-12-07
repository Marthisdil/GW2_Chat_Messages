#pragma once

// Keeps our tooltips clear of the game's mouse cursor (docs/design.md, "Tooltips and the cursor").
// Once a frame it asks Windows which cursor is showing (one cheap call). A cursor it hasn't seen
// is measured (its bitmap, src/CursorSize.*) on GameCursor's own thread, since reading a game
// cursor's bitmap took up to 42 ms (X6 with 9b2c948); the size it had before is kept until the
// answer comes, and the answer is remembered. Around our own windows and Nexus' options page, Push
// sets ImGui's style.MouseCursorScale from it, so every tooltip opens beside or below the cursor,
// never under it; Pop puts Nexus' value back. Everything but Init and Shutdown: render thread only.

namespace GameCursor
{
    void Init();     // AddonLoad: starts the measuring thread
    void Shutdown(); // AddonUnload, after the last frame: lets a measurement finish, ends the thread
    bool NewFrame(); // start of Ui::Render; true when a new cursor's measurement came in (the frame recorder's event)
    void Push();     // every Push needs a Pop
    void Pop();
}
