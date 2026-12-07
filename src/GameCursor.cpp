#include "GameCursor.h"

#include "CursorSize.h"
#include "WorkQueue.h"
#include "imgui.h"

#include <windows.h>

#include <algorithm>
#include <mutex>
#include <vector>

namespace
{
    struct Seen
    {
        HCURSOR Cursor;
        float   Scale; // 0: the read failed (Windows' cursor size is used)
    };

    constexpr size_t kMaxSeen   = 32;  // the game uses a handful; forget them all past this
    constexpr int    kMaxBitmap = 512; // a bigger bitmap isn't read (the fallback is used)

    constexpr ULONGLONG kForgetMs = 30000;

    // Render thread only.
    std::vector<Seen>  s_Seen;
    ULONGLONG          s_SeenSince = 0;
    HCURSOR            s_Last     = nullptr;
    HCURSOR            s_Asked    = nullptr; // the cursor whose measurement is waiting or running
    bool               s_EverSeen = false;   // a cursor was seen showing at least once
    float              s_Scale    = 1.0f;
    float              s_Fallback = 0.0f;    // from Windows' cursor size, read once
    std::vector<float> s_Saved;              // Nexus' MouseCursorScale, per Push

    // The measuring thread hands its answers over here; the lock is held only to add or take
    // them, never while a bitmap is read. The thread is declared last, so it's destroyed first.
    std::mutex        s_DoneLock;
    std::vector<Seen> s_Done;
    WorkQueue         s_Thread;

    float Fallback()
    {
        if (s_Fallback <= 0.0f)
        {
            CursorSize::Extent e;
            e.Right    = GetSystemMetrics(SM_CXCURSOR);
            e.Down     = GetSystemMetrics(SM_CYCURSOR);
            s_Fallback = CursorSize::ScaleFor(e);
        }
        return s_Fallback;
    }

    float ScaleOf(const Seen& aSeen) { return aSeen.Scale > 0.0f ? aSeen.Scale : Fallback(); }

    // A bitmap's pixels as 32-bit values, rows from the top. Empty on failure.
    std::vector<uint32_t> ReadBits(HDC aDc, HBITMAP aBitmap, int aWidth, int aRows)
    {
        std::vector<uint32_t> bits(static_cast<size_t>(aWidth) * static_cast<size_t>(aRows));
        BITMAPINFO bi{};
        bi.bmiHeader.biSize        = sizeof(bi.bmiHeader);
        bi.bmiHeader.biWidth       = aWidth;
        bi.bmiHeader.biHeight      = -aRows; // top-down
        bi.bmiHeader.biPlanes      = 1;
        bi.bmiHeader.biBitCount    = 32;
        bi.bmiHeader.biCompression = BI_RGB;
        if (GetDIBits(aDc, aBitmap, 0, static_cast<UINT>(aRows), bits.data(), &bi, DIB_RGB_COLORS) != aRows) bits.clear();
        return bits;
    }

    // The measuring thread. 0 when the cursor can't be read (it may be gone by now: the game
    // frees cursors it replaces, and then GetIconInfo just fails).
    float Measure(HCURSOR aCursor)
    {
        ICONINFO ii{};
        if (!GetIconInfo(aCursor, &ii)) return 0.0f;
        struct Free // GetIconInfo hands us copies of both bitmaps
        {
            ICONINFO& I;
            ~Free()
            {
                if (I.hbmMask) DeleteObject(I.hbmMask);
                if (I.hbmColor) DeleteObject(I.hbmColor);
            }
        } free{ii};

        BITMAP bm{};
        if (!ii.hbmMask || !GetObject(ii.hbmMask, sizeof(bm), &bm)) return 0.0f;
        const bool mono  = ii.hbmColor == nullptr;
        const int  w     = bm.bmWidth;
        const int  maskH = bm.bmHeight;
        const int  h     = mono ? maskH / 2 : maskH;
        if (w <= 0 || h <= 0 || w > kMaxBitmap || maskH > kMaxBitmap) return 0.0f;

        HDC dc = GetDC(nullptr);
        if (!dc) return 0.0f;
        std::vector<uint8_t> visible;
        const std::vector<uint32_t> mask = ReadBits(dc, ii.hbmMask, w, maskH);
        if (!mask.empty())
        {
            if (mono)
            {
                const auto half = mask.begin() + static_cast<std::ptrdiff_t>(static_cast<size_t>(w) * static_cast<size_t>(h));
                visible = CursorSize::VisibleFromMono(std::vector<uint32_t>(mask.begin(), half),
                                                      std::vector<uint32_t>(half, half + (half - mask.begin())));
            }
            else
            {
                const std::vector<uint32_t> colour = ReadBits(dc, ii.hbmColor, w, h);
                if (!colour.empty()) visible = CursorSize::VisibleFromColour(colour, mask);
            }
        }
        ReleaseDC(nullptr, dc);
        if (visible.empty()) return 0.0f;
        const CursorSize::Extent e = CursorSize::Measure(visible, w, h, static_cast<int>(ii.xHotspot), static_cast<int>(ii.yHotspot));
        if (e.Right <= 0 && e.Down <= 0) return 0.0f;
        return CursorSize::ScaleFor(e);
    }

    void Remember(const Seen& aSeen)
    {
        if (s_Seen.size() >= kMaxSeen) s_Seen.clear();
        s_Seen.push_back(aSeen);
    }

    // Takes the measuring thread's answers; true when one came in.
    bool TakeDone()
    {
        std::vector<Seen> done;
        {
            const std::lock_guard<std::mutex> lock(s_DoneLock);
            done.swap(s_Done);
        }
        for (const Seen& d : done)
        {
            if (d.Cursor == s_Asked) s_Asked = nullptr;
            Remember(d);
            if (d.Cursor == s_Last) s_Scale = ScaleOf(d);
        }
        return !done.empty();
    }
}

void GameCursor::Init()
{
    s_Thread.Start();
}

void GameCursor::Shutdown()
{
    s_Thread.Stop();
    const std::lock_guard<std::mutex> lock(s_DoneLock);
    s_Done.clear();
}

bool GameCursor::NewFrame()
{
    // The game makes new cursors when the interface size or mouse contrast changes, and a new one
    // could get a freed handle's value: forget what was measured every 30 s (cheap to redo).
    const ULONGLONG now = GetTickCount64();
    if (now - s_SeenSince >= kForgetMs)
    {
        s_Seen.clear();
        s_SeenSince = now;
        s_Last      = nullptr;
        s_Asked     = nullptr; // an answer that never came (a job that failed) doesn't block a cursor for good
    }
    const bool came = TakeDone();

    CURSORINFO ci{};
    ci.cbSize = sizeof(ci);
    // Hidden (mouse look) or unknown: keep the last size, or Windows' cursor size before the first.
    if (!GetCursorInfo(&ci) || !(ci.flags & CURSOR_SHOWING) || !ci.hCursor)
    {
        if (!s_EverSeen) s_Scale = Fallback();
        return came;
    }
    if (ci.hCursor == s_Last) return came;
    s_Last = ci.hCursor;
    if (!s_EverSeen) s_Scale = Fallback(); // until the first measurement comes in
    s_EverSeen = true;
    const auto it = std::find_if(s_Seen.begin(), s_Seen.end(), [&](const Seen& s) { return s.Cursor == ci.hCursor; });
    if (it != s_Seen.end())
    {
        s_Scale = ScaleOf(*it);
        return came;
    }
    // Not seen: measure it on the thread and keep the size we have meanwhile. One at a time: a
    // newer cursor replaces the one still waiting (an animated cursor changes every few frames).
    if (ci.hCursor != s_Asked)
    {
        s_Asked              = ci.hCursor;
        const HCURSOR cursor = ci.hCursor;
        s_Thread.Post(
            [cursor]()
            {
                const Seen d{cursor, Measure(cursor)};
                const std::lock_guard<std::mutex> lock(s_DoneLock);
                s_Done.push_back(d);
            },
            "measure");
    }
    return came;
}

void GameCursor::Push()
{
    ImGuiStyle& st = ImGui::GetStyle();
    s_Saved.push_back(st.MouseCursorScale);
    st.MouseCursorScale = std::max(st.MouseCursorScale, s_Scale);
}

void GameCursor::Pop()
{
    if (s_Saved.empty()) return;
    ImGui::GetStyle().MouseCursorScale = s_Saved.back();
    s_Saved.pop_back();
}
