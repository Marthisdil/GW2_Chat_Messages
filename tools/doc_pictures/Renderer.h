// SPDX-License-Identifier: LGPL-3.0-only
#pragma once

// Draws ImGui's frames off screen with Direct3D 11 (the way Nexus draws them in the game, with
// ImGui's own backend from vendor/imgui) and turns them into PNG files or a video. No window.

#include <cstdint>
#include <cstdio>
#include <string>
#include <vector>

namespace Renderer
{
    struct Texture
    {
        uint32_t Width = 0, Height = 0;
        void*    View  = nullptr; // ID3D11ShaderResourceView*, null if it couldn't be made
    };

    struct Image
    {
        int Width = 0, Height = 0;
        std::vector<uint8_t> Bgra; // top row first
    };

    void Start(int aWidth, int aHeight); // throws std::runtime_error, as everything here does
    void Stop();
    void FontsChanged(); // the atlas was built again

    Texture LoadPng(const void* aData, size_t aSize); // also JPEG: whatever Windows can read

    // What ImGui::Render left. aZoom times as big from aX, aY on, for a closer view: what ImGui left
    // stays as it was, so a text is still found where it is on the whole screen.
    void  Draw(float aX = 0.0f, float aY = 0.0f, float aZoom = 1.0f);
    Image Read();  // the picture drawn last

    void SavePng(const Image& aImage, const std::wstring& aFile, int aX, int aY, int aWidth, int aHeight);

    // An H.264 video through ffmpeg (on the PATH), a frame at a time. Or a GIF, if the name ends in
    // .gif: aGifWidth pixels wide, with fewer frames.
    class Video
    {
    public:
        ~Video();
        void Open(const std::wstring& aFile, int aWidth, int aHeight, int aFps, int aGifWidth, bool aSmooth);
        void Add(const Image& aFrame);
        void Close(); // throws if ffmpeg failed
        bool IsOpen() const { return m_Pipe != nullptr; }

    private:
        FILE*        m_Pipe = nullptr;
        std::wstring m_Gif;            // the GIF to make at the end, else empty
        int          m_GifWidth = 0;
        bool         m_Smooth   = false; // the GIF's colours are mixed from dots
    };
}
