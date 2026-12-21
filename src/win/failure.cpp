// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include "win/failure.hpp"

#include <chrono>
#include <cstdlib>
#include <exception>
#include <format>
#include <mutex>
#include <system_error>
#include <typeinfo>

#include "win/logger.hpp"

namespace polarpins::win {
namespace {

// How long FailWithException waits for its line to reach the file of the log.
constexpr std::chrono::milliseconds kLastLinePatience{2000};

// What FailWithException does, which any thread may ask for while another sets it.
struct Failure {
    std::mutex lock;
    Logger* log = nullptr;
    FailureReaction reaction;
};

Failure& TheFailure() {
    static Failure failure;
    return failure;
}

// A text for the log. If memory is refused for the text itself, one short enough to need none.
template <typename... Args>
std::string Text(std::format_string<Args...> format, Args&&... args) noexcept {
    try {
        return std::format(format, std::forward<Args>(args)...);
    } catch (...) {
        return "no memory";
    }
}

}  // namespace

std::string DescribeException() noexcept {
    const std::exception_ptr thrown = std::current_exception();
    if (!thrown) {
        return "none";
    }
    try {
        std::rethrow_exception(thrown);
    } catch (const std::system_error& error) {
        // Its text may name a file, which the log never does, and is in the language of
        // Windows, while the log has plain letters only.
        return Text("error {} ({})", error.code().value(), typeid(error).name());
    } catch (const std::exception& error) {
        return Text("{} ({})", error.what(), typeid(error).name());
    } catch (...) {
        return "unknown";
    }
}

void FailWithException() noexcept {
    const std::string thrown = DescribeException();
    Logger* log = nullptr;
    FailureReaction reaction;
    {
        Failure& failure = TheFailure();
        const std::lock_guard guard(failure.lock);
        log = failure.log;
        reaction = failure.reaction;
    }
    if (reaction) {
        reaction(thrown);
        return;
    }
    if (log) {
        try {
            log->Write("Exception, the program ends: " + thrown);
            // The log writes on a thread of its own, which the end of the program would not
            // wait for. A disk that does not answer must not keep the program from ending.
            log->Flush(kLastLinePatience);
        } catch (...) {
            // Without the line in the log, then, but not without a word for a debugger.
            OutputDebugStringA("Polar Pins: an exception ends the program, and the log failed\n");
        }
    }
    // Not exit: it would run what is left of the program in a state that nobody has foreseen.
    TerminateProcess(GetCurrentProcess(), kFailureExitCode);
    std::abort();
}

FailureLog::FailureLog(Logger& log) {
    Failure& failure = TheFailure();
    const std::lock_guard guard(failure.lock);
    failure.log = &log;
}

FailureLog::~FailureLog() {
    Failure& failure = TheFailure();
    const std::lock_guard guard(failure.lock);
    failure.log = nullptr;
}

FailureReaction SetFailureReaction(FailureReaction reaction) {
    Failure& failure = TheFailure();
    const std::lock_guard guard(failure.lock);
    return std::exchange(failure.reaction, std::move(reaction));
}

}  // namespace polarpins::win
