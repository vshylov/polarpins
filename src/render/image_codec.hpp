// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#pragma once

#include <windows.h>
#include <wincodec.h>
#include <wrl/client.h>

#include <filesystem>
#include <string_view>

#include "core/photo.hpp"
#include "core/pixel_buffer.hpp"

namespace polarpins::render {

// TooNarrow never comes from the codec: the loader gives it to a picture that
// is too long and narrow to become a photo (core::IsAcceptableShape). TooLarge is a picture
// that was refused the memory for its pixels, by the program or by WIC, or whose pixels take
// more bytes than WIC counts. Its file is in order, so the user is told of memory and not of
// a file that cannot be read.
enum class ImageError { None, NotFound, Unreadable, Unsupported, TooNarrow, TooLarge };

struct DecodedImage {
    core::PixelBuffer pixels;
    // Size of the picture as shown, after EXIF rotation and cropping, before scaling.
    int fullWidth = 0;
    int fullHeight = 0;
    ImageError error = ImageError::None;
};

// What came of saving a picture. It counts as true if the file is there. Of a failure it says
// whether the picture was too large, as ImageError::TooLarge does of one that is read. Any
// other failure is of the disk or of the file.
struct SaveResult {
    bool saved = false;
    bool tooLarge = false;
    explicit operator bool() const { return saved; }
};

// Whether saving waits until the file is on disk before the file gets its name. A file that is
// kept, such as the picture of a photo, is waited for: it may take the place of the only copy
// there was, and after a power failure its name must not stand for nothing
// (win::MoveFileOnceOnDisk). A file that the program can make again, such as a thumbnail, is
// not, since waiting takes some milliseconds each time.
enum class WaitForDisk { Yes, No };

// Reads and writes pictures through WIC. Create one per thread, after COM has
// been initialized on that thread.
class ImageCodec {
public:
    ImageCodec();

    bool ok() const { return factory_ != nullptr; }

    // The longer side of the result does not exceed maxSide. For a maxSide below one, the
    // result still has a pixel. A picture that is too large at that size, for the memory of
    // the computer or for what WIC hands over at once, is TooLarge.
    DecodedImage Decode(const std::filesystem::path& path, int maxSide,
                        const core::CropRatio& crop);
    // Decodes a picture held in memory, such as a built-in file, at its own
    // size. Empty on failure.
    core::PixelBuffer DecodeBytes(std::string_view bytes);
    // The same picture made `width` by `height` pixels, with every pixel of it taken into
    // account, as a picture that is shown smaller than it was made needs it. At its own size if
    // one of the two is not above zero. Empty on failure, and for a size that 32 bits do not
    // hold the bytes of.
    core::PixelBuffer DecodeBytes(std::string_view bytes, int width, int height);
    // How large a picture held in memory is, which takes no decoding. False if WIC cannot read
    // it.
    bool SizeOfBytes(std::string_view bytes, int& width, int& height) const;
    // Pixels made `width` by `height`, with every pixel of them taken into account, as
    // DecodeBytes does it for a file. Empty on failure, and for a size below one.
    core::PixelBuffer Resized(const core::PixelBuffer& image, int width, int height);

    // Both write to a temporary file first, so a failure leaves no broken file, and wait
    // until it is on disk unless they are told not to. Being refused the memory for the
    // pixels as the format wants them is a failure, and so is a picture that takes more
    // bytes than WIC counts: the result then says that the picture was too large.
    SaveResult SaveJpeg(const std::filesystem::path& path, const core::PixelBuffer& image,
                        float quality = 0.9f, WaitForDisk wait = WaitForDisk::Yes);
    SaveResult SavePng(const std::filesystem::path& path, const core::PixelBuffer& image,
                       WaitForDisk wait = WaitForDisk::Yes);

private:
    // The first frame of a picture held in memory, and its size.
    Microsoft::WRL::ComPtr<IWICBitmapFrameDecode> FrameOfBytes(std::string_view bytes, UINT& width,
                                                               UINT& height) const;
    bool Encode(const std::filesystem::path& path, const GUID& container, WICPixelFormatGUID format,
                UINT stride, const BYTE* data, UINT dataSize, UINT width, UINT height,
                float quality, WaitForDisk wait);

    Microsoft::WRL::ComPtr<IWICImagingFactory> factory_;
};

}  // namespace polarpins::render
