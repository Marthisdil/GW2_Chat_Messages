#pragma once

// Keeps our tooltips clear of the game's mouse cursor (docs/design.md, "Tooltips and the cursor").
// Once a frame it asks Windows which cursor is showing (one cheap call); a cursor it hasn't seen
// is measured once (its bitmap, src/CursorSize.*) and remembered. Around our own windows and
// Nexus' options page, Push sets ImGui's style.MouseCursorScale from it, so every tooltip opens
// beside or below the cursor, never under it; Pop puts Nexus' value back. Render thread only.

namespace GameCursor
{
    bool NewFrame(); // start of Ui::Render; true when a cursor not seen before was measured (the frame recorder's event)
    void Push();     // every Push needs a Pop
    void Pop();
}
