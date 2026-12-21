// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include <stdexcept>
#include <string>

#include "screen_checks.hpp"
#include "test_framework.hpp"

using namespace polarpins;
using test::OnHiddenDesktop;

// A failed REQUIRE in a body on the hidden desktop ends the test that made
// it, as anywhere else. Left on the thread of the desktop, it would end the
// whole program, and with it the tests after it.
TEST(HiddenDesktopHandsWhatItsBodyThrowsToTheTest) {
    bool aborted = false;
    try {
        OnHiddenDesktop([] { throw test::AbortTest{}; });
    } catch (const test::AbortTest&) {
        aborted = true;
    }
    CHECK(aborted);

    std::string message;
    try {
        OnHiddenDesktop([] { throw std::runtime_error("from the hidden desktop"); });
    } catch (const std::runtime_error& error) {
        message = error.what();
    }
    CHECK(message == "from the hidden desktop");

    // The desktop goes on with the next body.
    bool ran = false;
    CHECK(OnHiddenDesktop([&ran] { ran = true; }));
    CHECK(ran);
}
