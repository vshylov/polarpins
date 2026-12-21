// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#pragma once

#include <filesystem>

namespace polarpins::test {

// The program of the tests can be started as a program that an exception ends, which a test
// cannot be itself: `polarpins_integration_tests --fail-in-a-window <log file>` runs no test. It
// writes its log there and sends a message to a window that throws, as FailInAWindow does. The
// test that starts it looks at what it ended with and at the log.
inline constexpr wchar_t kFailInAWindowOption[] = L"--fail-in-a-window";
// The same, with a disk that never answers when the log is written.
inline constexpr wchar_t kFailWithoutADiskOption[] = L"--fail-without-a-disk";

// What the disk of the log is like in such a program. Slow, at best: the log writes on a thread
// of its own, and a quick disk would not show whether the program waits for its last line.
enum class DiskOfTheLog { Slow, NeverAnswers };

// Returns only if the exception has not ended the program.
int FailInAWindow(const std::filesystem::path& logFile, DiskOfTheLog disk);

}  // namespace polarpins::test
