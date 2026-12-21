// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include "core/crc32.hpp"
#include "packed_data.hpp"
#include "test_framework.hpp"

using namespace polarpins::core;
using namespace polarpins::test;

TEST(Crc32HasTheKnownValues) {
    CHECK(Crc32({}) == 0);
    CHECK(Crc32(ToBytes("123456789")) == 0xCBF43926);
    CHECK(Crc32(DynamicText()) == 0x48016E70);
    CHECK(Crc32(FarWords()) == 0x92F6CA6E);
    // In two parts.
    CHECK(Crc32(ToBytes("6789"), Crc32(ToBytes("12345"))) == 0xCBF43926);
}
