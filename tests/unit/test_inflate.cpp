// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include <algorithm>
#include <cstdint>
#include <span>
#include <utility>

#include "core/inflate.hpp"
#include "packed_data.hpp"
#include "test_framework.hpp"

using namespace polarpins::core;
using namespace polarpins::test;

namespace {

// Gives the packed data in pieces of this size.
Inflated InflateAll(std::span<const std::uint8_t> packed, size_t pieceSize = 4096) {
    Inflated result;
    result.status = Inflate(
        [&packed, pieceSize] {
            const auto piece = packed.first(std::min(pieceSize, packed.size()));
            packed = packed.subspan(piece.size());
            return piece;
        },
        [&result](std::span<const std::uint8_t> bytes) {
            result.data.insert(result.data.end(), bytes.begin(), bytes.end());
            return true;
        });
    return result;
}

}  // namespace

TEST(InflateReadsStoredBlocks) {
    // Two blocks, and the second is the last. Each begins at a whole byte.
    const Bytes packed{0, 3, 0, 0xFC, 0xFF, 'a', 'b', 'c', 1, 2, 0, 0xFD, 0xFF, 'd', 'e'};
    const Inflated inflated = InflateAll(packed);
    CHECK(inflated.status == UnpackStatus::Ok);
    CHECK(inflated.data == ToBytes("abcde"));
    const Bytes nothing{1, 0, 0, 0xFF, 0xFF};
    CHECK(InflateAll(nothing).status == UnpackStatus::Ok);
    CHECK(InflateAll(nothing).data.empty());
}

TEST(InflateReadsBlocksWithEveryKindOfCode) {
    for (const size_t pieceSize : {size_t{1}, size_t{7}, size_t{4096}}) {
        const Inflated fixed = InflateAll(kFixedBlock, pieceSize);
        CHECK(fixed.status == UnpackStatus::Ok);
        CHECK(fixed.data == ToBytes(kFixedText));
        const Inflated dynamic = InflateAll(kDynamicBlocks, pieceSize);
        CHECK(dynamic.status == UnpackStatus::Ok);
        CHECK(dynamic.data == DynamicText());
    }
}

TEST(InflateReachesBackOverTheWholeWindow) {
    const Inflated far = InflateAll(kFarMatches);
    CHECK(far.status == UnpackStatus::Ok);
    CHECK(far.data == FarWords());
}

TEST(InflateFindsDamage) {
    // Cut short anywhere, the data is damaged.
    for (size_t size = 0; size < std::size(kDynamicBlocks); ++size) {
        const auto cut = std::span(kDynamicBlocks).first(size);
        CHECK(InflateAll(cut).status == UnpackStatus::Damaged);
    }
    // A block of the fourth kind, and a stored one with a wrong check.
    CHECK(InflateAll(Bytes{7, 0, 0}).status == UnpackStatus::Damaged);
    CHECK(InflateAll(Bytes{1, 3, 0, 0, 0, 'a', 'b', 'c'}).status == UnpackStatus::Damaged);
    // A match that reaches back before the beginning.
    CHECK(InflateAll(Bytes{0x03, 0x02, 0x00}).status == UnpackStatus::Damaged);
    // Whatever is changed, the work comes to an end.
    for (size_t at = 0; at < std::size(kDynamicBlocks); ++at) {
        Bytes changed(std::begin(kDynamicBlocks), std::end(kDynamicBlocks));
        changed[at] ^= 0x55;
        const Inflated inflated = InflateAll(changed);
        CHECK(inflated.status != UnpackStatus::Stopped);
        CHECK(inflated.status == UnpackStatus::Damaged || inflated.data != DynamicText());
    }
}

TEST(InflateStopsWhenAsked) {
    std::span<const std::uint8_t> packed = kFarMatches;
    int pieces = 0;
    const UnpackStatus status =
        Inflate([&packed] { return std::exchange(packed, {}); },
                [&pieces](std::span<const std::uint8_t>) { return ++pieces < 2; });
    CHECK(status == UnpackStatus::Stopped);
    CHECK(pieces == 2);
}
