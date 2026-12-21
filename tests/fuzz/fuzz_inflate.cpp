// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

// Raw Deflate data, as an entry of a backup holds it. The first byte says how the rest comes in:
// all at once, or in pieces of 1 to 255 bytes. Whatever the pieces, the result must be the same.

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <span>
#include <string_view>
#include <vector>

#include "core/inflate.hpp"
#include "fuzz_support.hpp"

using namespace polarpins;
using fuzz::Bytes;

namespace {

// More than any text of a profile has. Data that unpacks to more is stopped there.
constexpr size_t kMaxOutput = 4 * 1024 * 1024;

struct Inflated {
    core::UnpackStatus status = core::UnpackStatus::Damaged;
    Bytes data;
};

Inflated InflateInPieces(std::span<const std::uint8_t> packed, size_t pieceSize) {
    Inflated result;
    result.status = core::Inflate(
        [&packed, pieceSize] {
            const auto piece = packed.first(std::min(pieceSize, packed.size()));
            packed = packed.subspan(piece.size());
            return piece;
        },
        [&result](std::span<const std::uint8_t> bytes) {
            result.data.insert(result.data.end(), bytes.begin(), bytes.end());
            return result.data.size() <= kMaxOutput;
        });
    return result;
}

// One last block of bytes as they are, the simplest Deflate data.
Bytes Stored(std::uint8_t pieceSize, std::string_view text) {
    const auto length = static_cast<std::uint16_t>(text.size());
    Bytes bytes{pieceSize,
                0x01,
                static_cast<std::uint8_t>(length),
                static_cast<std::uint8_t>(length >> 8),
                static_cast<std::uint8_t>(~length),
                static_cast<std::uint8_t>(~length >> 8)};
    bytes.insert(bytes.end(), text.begin(), text.end());
    return bytes;
}

}  // namespace

extern "C" int LLVMFuzzerInitialize(int*, char***) {
    // tools/fuzz.ps1 adds data that a real compressor has made.
    fuzz::WriteSeedsIfAsked({
        Stored(0, "[Format]\r\nVersion=2\r\n"),
        Stored(3, "Polar Pins"),
        Stored(0, ""),
        // A last block with codes fixed by the format, at once at its end.
        Bytes{0, 0x03, 0x00},
    });
    return 0;
}

extern "C" int LLVMFuzzerTestOneInput(const std::uint8_t* data, size_t size) {
    if (size == 0) {
        return 0;
    }
    const std::span<const std::uint8_t> packed(data + 1, size - 1);
    const Inflated whole = InflateInPieces(packed, packed.size() + 1);
    if (data[0] != 0) {
        const Inflated pieces = InflateInPieces(packed, data[0]);
        // The receiver may stop each at another point inside the last piece it was given.
        if (whole.status != core::UnpackStatus::Stopped &&
            (pieces.status != whole.status || pieces.data != whole.data)) {
            fuzz::Fail("the data unpacks to the same in pieces of any size");
        }
    }
    return 0;
}
