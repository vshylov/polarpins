// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#pragma once

#include <windows.h>
#include <wincodec.h>
#include <wrl/client.h>

#include <algorithm>
#include <filesystem>
#include <vector>

namespace polarpins::test {

// A black PNG with one bit for each pixel and nothing done to its rows before they are packed:
// a small file that is quickly written, for a picture of any size. Read as a picture of the
// program, each of its pixels takes four bytes. Needs COM on the thread.
inline bool SaveBlankPng(const std::filesystem::path& path, UINT width, UINT height) {
    using Microsoft::WRL::ComPtr;
    ComPtr<IWICImagingFactory> factory;
    ComPtr<IWICStream> stream;
    ComPtr<IWICBitmapEncoder> encoder;
    ComPtr<IWICBitmapFrameEncode> frame;
    ComPtr<IPropertyBag2> properties;
    if (FAILED(CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER,
                                IID_PPV_ARGS(&factory))) ||
        FAILED(factory->CreateStream(&stream)) ||
        FAILED(stream->InitializeFromFilename(path.c_str(), GENERIC_WRITE)) ||
        FAILED(factory->CreateEncoder(GUID_ContainerFormatPng, nullptr, &encoder)) ||
        FAILED(encoder->Initialize(stream.Get(), WICBitmapEncoderNoCache)) ||
        FAILED(encoder->CreateNewFrame(&frame, &properties))) {
        return false;
    }
    wchar_t name[] = L"FilterOption";
    PROPBAG2 option{};
    option.pstrName = name;
    VARIANT filter;
    VariantInit(&filter);
    filter.vt = VT_UI1;
    filter.bVal = WICPngFilterNone;
    WICPixelFormatGUID format = GUID_WICPixelFormatBlackWhite;
    if (FAILED(properties->Write(1, &option, &filter)) ||
        FAILED(frame->Initialize(properties.Get())) || FAILED(frame->SetSize(width, height)) ||
        FAILED(frame->SetPixelFormat(&format)) ||
        !IsEqualGUID(format, GUID_WICPixelFormatBlackWhite)) {
        return false;
    }
    constexpr UINT kRowsAtATime = 256;
    const UINT stride = (width + 7) / 8;
    std::vector<BYTE> rows(static_cast<size_t>(stride) * kRowsAtATime);
    for (UINT y = 0; y < height; y += kRowsAtATime) {
        const UINT count = std::min(kRowsAtATime, height - y);
        if (FAILED(frame->WritePixels(count, stride, stride * count, rows.data()))) {
            return false;
        }
    }
    return SUCCEEDED(frame->Commit()) && SUCCEEDED(encoder->Commit());
}

}  // namespace polarpins::test
