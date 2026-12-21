// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#pragma once

#include <cstdint>
#include <functional>
#include <span>

namespace polarpins::core {

enum class UnpackStatus {
    Ok,
    Damaged,  // the data is broken, cut short or packed in an unknown way
    Stopped,  // the receiver asked for no more
};

// Gives the next piece of the packed data, or nothing at its end. The bytes
// have to stay in place until the next call.
using PackedBytes = std::function<std::span<const std::uint8_t>()>;

// Takes the next piece of the unpacked data. False stops the work.
using ByteReceiver = std::function<bool(std::span<const std::uint8_t>)>;

// Unpacks data packed with Deflate (RFC 1951), the usual method of zip
// archives. The data comes and goes in pieces, so it may be of any size.
UnpackStatus Inflate(const PackedBytes& nextBytes, const ByteReceiver& receive);

}  // namespace polarpins::core
