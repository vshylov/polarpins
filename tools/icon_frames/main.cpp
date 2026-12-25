// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

// Draws the frames of the toolbar icons from their drawings. Run it through
// tools\draw_toolbar_icons.py, which writes the drawings and says which frame comes from which.
//
//     polarpins_icon_frames <list>
//
// The list is a text file in UTF-8 with a line for each frame: its size in pixels, the drawing
// and the PNG file to write, with a tab between them.
//
// Direct2D draws the drawings, with the SVG support it has had since Windows 10 1703: shapes,
// paths, gradients and clip paths, and no text, filters, masks or style sheets. The program
// itself reads the frames and draws nothing, see docs/decisions/0115.

#include <windows.h>
#include <d2d1_3.h>
#include <objbase.h>
#include <wincodec.h>
#include <wrl/client.h>

#include <algorithm>
#include <charconv>
#include <cstdint>
#include <cstdio>
#include <exception>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <stdexcept>
#include <string>
#include <string_view>

#include "core/pixel_buffer.hpp"
#include "render/image_codec.hpp"

using namespace polarpins;
using Microsoft::WRL::ComPtr;

namespace {

// What went wrong, in words for whoever runs the script.
class Failure : public std::runtime_error {
public:
    using std::runtime_error::runtime_error;
};

std::string ReadAll(const std::filesystem::path& path) {
    std::ifstream file(path, std::ios::binary);
    if (!file) {
        throw Failure("Cannot read " + path.string());
    }
    return {std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>()};
}

std::filesystem::path PathOf(std::string_view utf8) {
    return {std::u8string(utf8.begin(), utf8.end())};
}

// Draws SVG drawings into pixels. A drawing whose root has a viewBox and no size of its own
// fills the size it is drawn at.
class Painter {
public:
    Painter() {
        if (FAILED(CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER,
                                    IID_PPV_ARGS(&wic_))) ||
            FAILED(
                D2D1CreateFactory(D2D1_FACTORY_TYPE_SINGLE_THREADED, direct2d_.GetAddressOf()))) {
            throw Failure("WIC or Direct2D did not start");
        }
    }

    // The drawing in size x size premultiplied pixels, clear where it paints nothing.
    core::PixelBuffer Draw(std::string_view svg, int size) const {
        ComPtr<IWICStream> stream;
        ComPtr<IWICBitmap> bitmap;
        const auto side = static_cast<UINT>(size);
        // WIC only reads from the memory, so the const cast is safe.
        if (FAILED(wic_->CreateStream(&stream)) ||
            FAILED(
                stream->InitializeFromMemory(reinterpret_cast<BYTE*>(const_cast<char*>(svg.data())),
                                             static_cast<DWORD>(svg.size()))) ||
            FAILED(wic_->CreateBitmap(side, side, GUID_WICPixelFormat32bppPBGRA,
                                      WICBitmapCacheOnLoad, &bitmap))) {
            throw Failure("WIC gave no bitmap");
        }
        {
            // Direct2D draws into the bitmap of WIC, in which a unit of the target is a pixel.
            // The target has let go of the bitmap before its pixels are read.
            const D2D1_RENDER_TARGET_PROPERTIES properties = D2D1::RenderTargetProperties(
                D2D1_RENDER_TARGET_TYPE_SOFTWARE,
                D2D1::PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM, D2D1_ALPHA_MODE_PREMULTIPLIED), 96.0f,
                96.0f);
            ComPtr<ID2D1RenderTarget> target;
            ComPtr<ID2D1DeviceContext5> context;
            ComPtr<ID2D1SvgDocument> drawing;
            if (FAILED(direct2d_->CreateWicBitmapRenderTarget(bitmap.Get(), properties, &target)) ||
                FAILED(target.As(&context))) {
                throw Failure("This Windows has no Direct2D that reads SVG");
            }
            const auto extent = static_cast<float>(size);
            if (FAILED(context->CreateSvgDocument(stream.Get(), D2D1::SizeF(extent, extent),
                                                  &drawing))) {
                throw Failure("Direct2D cannot read the drawing");
            }
            context->BeginDraw();
            context->Clear(D2D1::ColorF(0, 0.0f));
            context->DrawSvgDocument(drawing.Get());
            if (FAILED(context->EndDraw())) {
                throw Failure("Direct2D could not draw the drawing");
            }
        }
        core::PixelBuffer image{size, size, {}};
        image.pixels.resize(static_cast<size_t>(size) * size);
        const UINT stride = side * sizeof(std::uint32_t);
        if (FAILED(bitmap->CopyPixels(nullptr, stride, stride * side,
                                      reinterpret_cast<BYTE*>(image.pixels.data())))) {
            throw Failure("WIC gave no pixels");
        }
        return image;
    }

private:
    ComPtr<IWICImagingFactory> wic_;
    ComPtr<ID2D1Factory> direct2d_;
};

// Returns how many frames were made.
int MakeFrames(const std::filesystem::path& list) {
    constexpr int kLargestFrame = 1024;
    const Painter painter;
    render::ImageCodec codec;
    if (!codec.ok()) {
        throw Failure("WIC did not start");
    }
    const std::string lines = ReadAll(list);
    int made = 0;
    for (size_t start = 0; start < lines.size();) {
        const size_t end = std::min(lines.find('\n', start), lines.size());
        std::string_view line(lines.data() + start, end - start);
        start = end + 1;
        if (!line.empty() && line.back() == '\r') {
            line.remove_suffix(1);
        }
        if (line.empty()) {
            continue;
        }
        const size_t first = line.find('\t');
        const size_t second = line.find('\t', first == std::string_view::npos ? 0 : first + 1);
        if (first == std::string_view::npos || second == std::string_view::npos) {
            throw Failure("A line of the list has no three parts");
        }
        int size = 0;
        const std::from_chars_result number =
            std::from_chars(line.data(), line.data() + first, size);
        if (number.ec != std::errc{} || number.ptr != line.data() + first || size < 1 ||
            size > kLargestFrame) {
            throw Failure("A frame cannot have the size the list gives it");
        }
        const std::filesystem::path drawing = PathOf(line.substr(first + 1, second - first - 1));
        const std::filesystem::path frame = PathOf(line.substr(second + 1));
        try {
            const core::PixelBuffer image = painter.Draw(ReadAll(drawing), size);
            // The frames can be made again, so nothing waits for the disk.
            if (!codec.SavePng(frame, image, render::WaitForDisk::No)) {
                throw Failure("Cannot save " + frame.string());
            }
        } catch (const Failure& failure) {
            throw Failure(drawing.string() + ": " + failure.what());
        }
        ++made;
    }
    return made;
}

}  // namespace

int wmain(int argc, wchar_t** argv) {
    if (argc != 2) {
        std::fprintf(stderr,
                     "Usage: polarpins_icon_frames <list>\n"
                     "tools\\draw_toolbar_icons.py writes the list and runs this.\n");
        return 2;
    }
    int result = 1;
    const HRESULT com = CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED | COINIT_DISABLE_OLE1DDE);
    try {
        if (FAILED(com)) {
            throw Failure("COM did not start");
        }
        std::printf("%d frames\n", MakeFrames(argv[1]));
        result = 0;
    } catch (const std::exception& failure) {
        std::fprintf(stderr, "%s\n", failure.what());
    }
    if (SUCCEEDED(com)) {
        CoUninitialize();
    }
    return result;
}
