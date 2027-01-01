// SPDX-License-Identifier: LGPL-3.0-only
#include "Renderer.h"

#include <windows.h>
#include <d3d11.h>
#include <shlwapi.h>
#include <wincodec.h>
#include <wrl/client.h>

#include <stdexcept>

#include "imgui.h"
#include "backends/imgui_impl_dx11.h"

using Microsoft::WRL::ComPtr;

namespace
{
    ComPtr<ID3D11Device>           s_Device;
    ComPtr<ID3D11DeviceContext>    s_Context;
    ComPtr<ID3D11Texture2D>        s_Target, s_Staging;
    ComPtr<ID3D11RenderTargetView> s_View;
    ComPtr<IWICImagingFactory>     s_Wic;
    std::vector<ComPtr<ID3D11ShaderResourceView>> s_Textures; // kept until Stop
    int s_Width = 0, s_Height = 0;

    void Check(HRESULT aResult, const char* aWhat)
    {
        if (SUCCEEDED(aResult)) return;
        char text[160];
        std::snprintf(text, sizeof(text), "%s failed (0x%08lx)", aWhat, static_cast<unsigned long>(aResult));
        throw std::runtime_error(text);
    }
}

void Renderer::Start(int aWidth, int aHeight)
{
    s_Width  = aWidth;
    s_Height = aHeight;
    Check(CoInitializeEx(nullptr, COINIT_MULTITHREADED), "CoInitializeEx");
    Check(CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&s_Wic)), "Windows' image reader");

    // Windows' own software renderer, not the graphics card: the same picture on every PC, and
    // nothing taken from a game that's running.
    Check(D3D11CreateDevice(nullptr, D3D_DRIVER_TYPE_WARP, nullptr, 0, nullptr, 0, D3D11_SDK_VERSION, &s_Device, nullptr, &s_Context),
          "Direct3D 11");

    D3D11_TEXTURE2D_DESC d{};
    d.Width            = static_cast<UINT>(aWidth);
    d.Height           = static_cast<UINT>(aHeight);
    d.MipLevels        = 1;
    d.ArraySize        = 1;
    d.Format           = DXGI_FORMAT_B8G8R8A8_UNORM;
    d.SampleDesc.Count = 1;
    d.BindFlags        = D3D11_BIND_RENDER_TARGET;
    Check(s_Device->CreateTexture2D(&d, nullptr, &s_Target), "The picture's texture");
    Check(s_Device->CreateRenderTargetView(s_Target.Get(), nullptr, &s_View), "The picture's view");
    d.BindFlags      = 0;
    d.Usage          = D3D11_USAGE_STAGING;
    d.CPUAccessFlags = D3D11_CPU_ACCESS_READ;
    Check(s_Device->CreateTexture2D(&d, nullptr, &s_Staging), "The copy's texture");
    if (!ImGui_ImplDX11_Init(s_Device.Get(), s_Context.Get())) throw std::runtime_error("ImGui's Direct3D 11 backend failed");
}

void Renderer::Stop()
{
    ImGui_ImplDX11_Shutdown();
    s_Textures.clear();
    s_View.Reset();
    s_Target.Reset();
    s_Staging.Reset();
    s_Context.Reset();
    s_Device.Reset();
    s_Wic.Reset();
}

void Renderer::FontsChanged()
{
    ImGui_ImplDX11_InvalidateDeviceObjects();
    if (!ImGui_ImplDX11_CreateDeviceObjects()) throw std::runtime_error("The font texture couldn't be made");
}

Renderer::Texture Renderer::LoadPng(const void* aData, size_t aSize)
{
    ComPtr<IStream> stream;
    stream.Attach(SHCreateMemStream(static_cast<const BYTE*>(aData), static_cast<UINT>(aSize)));
    if (!stream) throw std::runtime_error("No memory for a picture");
    ComPtr<IWICBitmapDecoder>     decoder;
    ComPtr<IWICBitmapFrameDecode> frame;
    ComPtr<IWICFormatConverter>   rgba;
    Check(s_Wic->CreateDecoderFromStream(stream.Get(), nullptr, WICDecodeMetadataCacheOnDemand, &decoder), "Reading a picture");
    Check(decoder->GetFrame(0, &frame), "Reading a picture");
    Check(s_Wic->CreateFormatConverter(&rgba), "Reading a picture");
    Check(rgba->Initialize(frame.Get(), GUID_WICPixelFormat32bppRGBA, WICBitmapDitherTypeNone, nullptr, 0.0, WICBitmapPaletteTypeCustom),
          "Reading a picture");
    Texture t;
    Check(rgba->GetSize(&t.Width, &t.Height), "Reading a picture");
    std::vector<uint8_t> pixels(static_cast<size_t>(t.Width) * t.Height * 4);
    Check(rgba->CopyPixels(nullptr, t.Width * 4, static_cast<UINT>(pixels.size()), pixels.data()), "Reading a picture");

    D3D11_TEXTURE2D_DESC d{};
    d.Width            = t.Width;
    d.Height           = t.Height;
    d.MipLevels        = 1;
    d.ArraySize        = 1;
    d.Format           = DXGI_FORMAT_R8G8B8A8_UNORM;
    d.SampleDesc.Count = 1;
    d.BindFlags        = D3D11_BIND_SHADER_RESOURCE;
    const D3D11_SUBRESOURCE_DATA data{pixels.data(), t.Width * 4, 0};
    ComPtr<ID3D11Texture2D>          texture;
    ComPtr<ID3D11ShaderResourceView> view;
    Check(s_Device->CreateTexture2D(&d, &data, &texture), "A picture's texture");
    Check(s_Device->CreateShaderResourceView(texture.Get(), nullptr, &view), "A picture's view");
    t.View = view.Get();
    s_Textures.push_back(std::move(view));
    return t;
}

void Renderer::Draw(float aX, float aY, float aZoom)
{
    ImDrawData* data = ImGui::GetDrawData();
    std::vector<ImVector<ImDrawVert>> corners;
    std::vector<ImVector<ImDrawCmd>>  commands;
    const bool closer = aX != 0.0f || aY != 0.0f || aZoom != 1.0f;
    for (int i = 0; closer && i < data->CmdListsCount; ++i)
    {
        ImDrawList* list = data->CmdLists[i];
        corners.push_back(list->VtxBuffer);
        commands.push_back(list->CmdBuffer);
        for (ImDrawVert& v : list->VtxBuffer) v.pos = {(v.pos.x - aX) * aZoom, (v.pos.y - aY) * aZoom};
        for (ImDrawCmd& c : list->CmdBuffer)
            c.ClipRect = {(c.ClipRect.x - aX) * aZoom, (c.ClipRect.y - aY) * aZoom, (c.ClipRect.z - aX) * aZoom, (c.ClipRect.w - aY) * aZoom};
    }

    const float clear[4] = {0.0f, 0.0f, 0.0f, 1.0f};
    s_Context->OMSetRenderTargets(1, s_View.GetAddressOf(), nullptr);
    s_Context->ClearRenderTargetView(s_View.Get(), clear);
    ImGui_ImplDX11_RenderDrawData(data);

    for (size_t i = 0; i < corners.size(); ++i)
    {
        data->CmdLists[i]->VtxBuffer.swap(corners[i]);
        data->CmdLists[i]->CmdBuffer.swap(commands[i]);
    }
}

Renderer::Image Renderer::Read()
{
    s_Context->CopyResource(s_Staging.Get(), s_Target.Get());
    D3D11_MAPPED_SUBRESOURCE map{};
    Check(s_Context->Map(s_Staging.Get(), 0, D3D11_MAP_READ, 0, &map), "Reading the picture back");
    Image out;
    out.Width  = s_Width;
    out.Height = s_Height;
    const size_t row = static_cast<size_t>(s_Width) * 4;
    out.Bgra.resize(row * static_cast<size_t>(s_Height));
    for (int y = 0; y < s_Height; ++y)
        std::memcpy(&out.Bgra[row * static_cast<size_t>(y)], static_cast<const uint8_t*>(map.pData) + map.RowPitch * static_cast<size_t>(y), row);
    s_Context->Unmap(s_Staging.Get(), 0);
    return out;
}

void Renderer::SavePng(const Image& aImage, const std::wstring& aFile, int aX, int aY, int aWidth, int aHeight)
{
    if (aX < 0 || aY < 0 || aWidth <= 0 || aHeight <= 0 || aX + aWidth > aImage.Width || aY + aHeight > aImage.Height)
        throw std::runtime_error("The crop is outside the picture");
    // Without the alpha channel: the picture is solid, and the file smaller.
    std::vector<uint8_t> bgr(static_cast<size_t>(aWidth) * aHeight * 3);
    for (int y = 0; y < aHeight; ++y)
        for (int x = 0; x < aWidth; ++x)
            std::memcpy(&bgr[(static_cast<size_t>(y) * aWidth + x) * 3],
                        &aImage.Bgra[(static_cast<size_t>(aY + y) * aImage.Width + aX + x) * 4], 3);

    ComPtr<IWICStream>            stream;
    ComPtr<IWICBitmapEncoder>     encoder;
    ComPtr<IWICBitmapFrameEncode> frame;
    Check(s_Wic->CreateStream(&stream), "Writing a PNG");
    Check(stream->InitializeFromFilename(aFile.c_str(), GENERIC_WRITE), "Opening the PNG file");
    Check(s_Wic->CreateEncoder(GUID_ContainerFormatPng, nullptr, &encoder), "Writing a PNG");
    Check(encoder->Initialize(stream.Get(), WICBitmapEncoderNoCache), "Writing a PNG");
    Check(encoder->CreateNewFrame(&frame, nullptr), "Writing a PNG");
    Check(frame->Initialize(nullptr), "Writing a PNG");
    Check(frame->SetSize(static_cast<UINT>(aWidth), static_cast<UINT>(aHeight)), "Writing a PNG");
    WICPixelFormatGUID format = GUID_WICPixelFormat24bppBGR;
    Check(frame->SetPixelFormat(&format), "Writing a PNG");
    if (!IsEqualGUID(format, GUID_WICPixelFormat24bppBGR)) throw std::runtime_error("Windows can't write 24-bit PNGs");
    Check(frame->WritePixels(static_cast<UINT>(aHeight), static_cast<UINT>(aWidth) * 3, static_cast<UINT>(bgr.size()), bgr.data()), "Writing a PNG");
    Check(frame->Commit(), "Writing a PNG");
    Check(encoder->Commit(), "Writing a PNG");
}

// --- Video -------------------------------------------------------------------------------------

Renderer::Video::~Video()
{
    if (m_Pipe) _pclose(m_Pipe);
}

void Renderer::Video::Open(const std::wstring& aFile, int aWidth, int aHeight, int aFps, int aGifWidth, bool aSmooth)
{
    if (aFile.find_first_of(L"\"%") != std::wstring::npos) throw std::runtime_error("The video's name can't have a quote or a % in it");
    const bool gif = aFile.size() > 4 && aFile.compare(aFile.size() - 4, 4, L".gif") == 0;
    m_Gif      = gif ? aFile : std::wstring();
    m_GifWidth = aGifWidth;
    m_Smooth   = aSmooth;
    // A GIF's colours are picked from all of its frames, so those go to a lossless video first.
    const std::wstring format = gif ? L" -i - -an -c:v libx264rgb -preset ultrafast -qp 0 \"" + aFile + L".mkv\""
                                    : L" -i - -an -c:v libx264 -preset medium -crf 18 -vf scale=out_color_matrix=bt709 -colorspace bt709"
                                      L" -color_primaries bt709 -color_trc bt709 -pix_fmt yuv420p -movflags +faststart \"" + aFile + L"\"";
    const std::wstring command = L"ffmpeg -hide_banner -loglevel error -y -f rawvideo -pixel_format bgra -video_size " +
                                 std::to_wstring(aWidth) + L"x" + std::to_wstring(aHeight) + L" -framerate " + std::to_wstring(aFps) + format;
    m_Pipe = _wpopen(command.c_str(), L"wb");
    if (!m_Pipe) throw std::runtime_error("ffmpeg couldn't be started");
}

void Renderer::Video::Add(const Image& aFrame)
{
    if (std::fwrite(aFrame.Bgra.data(), 1, aFrame.Bgra.size(), m_Pipe) != aFrame.Bgra.size())
        throw std::runtime_error("ffmpeg stopped taking frames");
}

void Renderer::Video::Close()
{
    FILE* pipe = m_Pipe;
    m_Pipe     = nullptr;
    const bool failed = pipe && _pclose(pipe) != 0;
    if (m_Gif.empty())
    {
        if (failed) throw std::runtime_error("ffmpeg failed");
        return;
    }
    const std::wstring gif = std::move(m_Gif), frames = gif + L".mkv", colours = gif + L".png";
    m_Gif.clear();
    // 12.5 frames a second: a GIF counts in hundredths of a second, and this is 8 of them.
    const std::wstring size  = L"fps=25/2,scale=" + std::to_wstring(m_GifWidth) + L":-1:flags=lanczos";
    const std::wstring start = L"ffmpeg -hide_banner -loglevel error -y -i \"" + frames + L"\" ";
    // A GIF has 256 colours. Dots in a fixed pattern hide the steps in a colour wheel, and make a bigger file.
    const std::wstring dither = m_Smooth ? L"bayer:bayer_scale=2" : L"none";
    const bool made = !failed && _wsystem((start + L"-vf " + size + L",palettegen \"" + colours + L"\"").c_str()) == 0 &&
                      _wsystem((start + L"-i \"" + colours + L"\" -lavfi " + size + L"[v];[v][1:v]paletteuse=dither=" + dither + L":diff_mode=rectangle \"" + gif + L"\"").c_str()) == 0;
    _wremove(frames.c_str());
    _wremove(colours.c_str());
    if (!made) throw std::runtime_error("ffmpeg failed");
}
