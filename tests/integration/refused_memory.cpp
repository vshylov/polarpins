// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include "refused_memory.hpp"

#include <atomic>
#include <cstdlib>
#include <new>

namespace {

constexpr std::size_t kNothingCounts = static_cast<std::size_t>(-1);

std::atomic<std::size_t> g_atLeast{kNothingCounts};
std::atomic<std::size_t> g_which{0};
std::atomic<std::size_t> g_asked{0};
std::atomic<std::size_t> g_refused{0};

bool IsRefused(std::size_t size) {
    if (size < g_atLeast.load()) {
        return false;
    }
    const std::size_t number = g_asked.fetch_add(1);
    const std::size_t which = g_which.load();
    if (which != polarpins::test::RefusedMemory::kEvery && which != number) {
        return false;
    }
    g_refused.fetch_add(1);
    return true;
}

}  // namespace

// These take the place of the ones of the library in the whole test program. The array forms
// and the ones that do not throw are the library's still, and they call these.
void* operator new(std::size_t size) {
    if (!IsRefused(size)) {
        if (void* const memory = std::malloc(size > 0 ? size : 1)) {
            return memory;
        }
    }
    throw std::bad_alloc();
}

void operator delete(void* memory) noexcept {
    std::free(memory);
}

void operator delete(void* memory, std::size_t) noexcept {
    std::free(memory);
}

namespace polarpins::test {

RefusedMemory::RefusedMemory(std::size_t atLeast, std::size_t which) {
    g_asked = 0;
    g_refused = 0;
    g_which = which;
    g_atLeast = atLeast;
}

RefusedMemory::~RefusedMemory() {
    g_atLeast = kNothingCounts;
}

std::size_t RefusedMemory::asked() const {
    return g_asked.load();
}

std::size_t RefusedMemory::refused() const {
    return g_refused.load();
}

}  // namespace polarpins::test
