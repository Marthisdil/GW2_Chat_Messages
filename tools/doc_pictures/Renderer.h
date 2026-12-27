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

    void  Draw();  // what ImGui::Render left
    Image Read();  // the picture drawn last

    void SavePng(const Image& aImage, const std::wstring& aFile, int aX, int aY, int aWidth, int aHeight);

    // An H.264 video through ffmpeg (on the PATH), a frame at a time.
    class Video
    {
    public:
        ~Video();
        void Open(const std::wstring& aFile, int aWidth, int aHeight, int aFps);
        void Add(const Image& aFrame);
        void Close(); // throws if ffmpeg failed
        bool IsOpen() const { return m_Pipe != nullptr; }

    private:
        FILE* m_Pipe = nullptr;
    };
}
