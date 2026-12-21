// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#pragma once

#include <windows.h>

#include <functional>
#include <string>
#include <thread>
#include <utility>

namespace polarpins::win {

class Logger;

// What the program ends with after FailWithException.
inline constexpr unsigned kFailureExitCode = 70;

// What was thrown, for the log: the text of the exception and its type. Of an error of the
// system only its number, because the text of one may name a file. Call it in the handler of
// the exception.
std::string DescribeException() noexcept;

// For an exception that has come to where it cannot go on: the end of a procedure that Windows
// calls, which passes no exception on, or the end of a thread. What was being done is left half
// done, and nothing after it can be trusted. Call this in the handler of the exception. It writes
// what was thrown to the log and ends the program at once, without saving anything: see
// decision 0049. Only the line is waited for, since the log writes on a thread of its own, and
// for no more than two seconds. The work of a thread that can fail without harm to the rest, as
// a task of the loader can, catches its exceptions before they come here.
void FailWithException() noexcept;

// The same for the handler at the end of a procedure that Windows calls for a window. Such a
// procedure is noexcept, since nothing may leave it. In a test the procedure goes on, and
// returns this.
inline LRESULT FailInWindowProcedure() noexcept {
    FailWithException();
    return 0;
}

// What a thread of the program runs: the work, and FailWithException for whatever leaves it.
template <typename Work>
void RunOrFail(Work& work) noexcept {
    try {
        work();
    } catch (...) {
        FailWithException();
    }
}

// Starts a thread of the program with the work. Without this, whatever is thrown and comes to
// the end of the thread would end the program without a word.
template <typename Work>
std::thread StartThread(Work work) {
    return std::thread([work = std::move(work)]() mutable { RunOrFail(work); });
}

// Names the log that FailWithException writes to, for as long as this lives. Without one, the
// program ends without a line.
class FailureLog {
public:
    explicit FailureLog(Logger& log);
    ~FailureLog();
    FailureLog(const FailureLog&) = delete;
    FailureLog& operator=(const FailureLog&) = delete;
};

// For tests: what FailWithException does in place of ending the program, with what was thrown.
// It returns, and must not throw. An empty one gives the program its own again. Returns the one
// that was set before.
using FailureReaction = std::function<void(const std::string& thrown)>;
FailureReaction SetFailureReaction(FailureReaction reaction);

}  // namespace polarpins::win
