// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include "render/svg_painter.hpp"

#include <d2d1_3.h>

#include <cstdint>

using Microsoft::WRL::ComPtr;

namespace polarpins::render {

SvgPainter::SvgPainter() {
    if (FAILED(CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER,
                                IID_PPV_ARGS(&wic_))) ||
        FAILED(D2D1CreateFactory(D2D1_FACTORY_TYPE_SINGLE_THREADED, direct2d_.GetAddressOf()))) {
        wic_.Reset();
        direct2d_.Reset();
    }
}

core::PixelBuffer SvgPainter::Draw(std::string_view svg, int width, int height) const {
    // No drawing that is built into the program is shown larger.
    constexpr int kLongestSide = 4096;
    if (!ok() || svg.empty() || svg.size() > MAXDWORD || width <= 0 || height <= 0 ||
        width > kLongestSide || height > kLongestSide) {
        return {};
    }
    ComPtr<IWICStream> stream;
    ComPtr<IWICBitmap> bitmap;
    // WIC only reads from the memory, so the const cast is safe.
    if (FAILED(wic_->CreateStream(&stream)) ||
        FAILED(stream->InitializeFromMemory(reinterpret_cast<BYTE*>(const_cast<char*>(svg.data())),
                                            static_cast<DWORD>(svg.size()))) ||
        FAILED(wic_->CreateBitmap(static_cast<UINT>(width), static_cast<UINT>(height),
                                  GUID_WICPixelFormat32bppPBGRA, WICBitmapCacheOnLoad, &bitmap))) {
        return {};
    }
    {
        // Direct2D draws into the bitmap of WIC, in which a unit of the target is a pixel. The
        // target has let go of the bitmap before its pixels are read.
        const D2D1_RENDER_TARGET_PROPERTIES properties = D2D1::RenderTargetProperties(
            D2D1_RENDER_TARGET_TYPE_SOFTWARE,
            D2D1::PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM, D2D1_ALPHA_MODE_PREMULTIPLIED), 96.0f,
            96.0f);
        ComPtr<ID2D1RenderTarget> target;
        ComPtr<ID2D1DeviceContext5> context;
        ComPtr<ID2D1SvgDocument> drawing;
        // Only the device context of Windows 10 1703 and later reads SVG: an earlier Windows
        // has none to give.
        if (FAILED(direct2d_->CreateWicBitmapRenderTarget(bitmap.Get(), properties, &target)) ||
            FAILED(target.As(&context)) ||
            FAILED(context->CreateSvgDocument(
                stream.Get(), D2D1::SizeF(static_cast<float>(width), static_cast<float>(height)),
                &drawing))) {
            return {};
        }
        context->BeginDraw();
        context->Clear(D2D1::ColorF(0, 0.0f));
        context->DrawSvgDocument(drawing.Get());
        if (FAILED(context->EndDraw())) {
            return {};
        }
    }
    core::PixelBuffer image{width, height, {}};
    image.pixels.resize(static_cast<size_t>(width) * height);
    const UINT stride = static_cast<UINT>(width) * sizeof(std::uint32_t);
    if (FAILED(bitmap->CopyPixels(nullptr, stride, stride * static_cast<UINT>(height),
                                  reinterpret_cast<BYTE*>(image.pixels.data())))) {
        return {};
    }
    return image;
}

}  // namespace polarpins::render
