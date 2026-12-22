// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include <windows.h>

#include <array>
#include <cctype>
#include <chrono>
#include <filesystem>
#include <format>
#include <string>
#include <string_view>
#include <thread>
#include <vector>

#include "disk_calls.hpp"
#include "scratch_folder.hpp"
#include "test_framework.hpp"
#include "test_pictures.hpp"
#include "win/logger.hpp"

using namespace polarpins;

namespace {

constexpr unsigned kWaitMs = 20000;
constexpr std::chrono::milliseconds kWait{kWaitMs};
// Long enough for a disk that answers at all, and short for a test that waits it out.
constexpr std::chrono::milliseconds kShortWait{50};

constexpr std::string_view kTimeShape = "00:00:00.000 ";

// Whether the line begins with a time of day, as 09:41:07.250, and a space.
bool BeginsWithATime(std::string_view line) {
    if (line.size() < kTimeShape.size()) {
        return false;
    }
    for (size_t i = 0; i < kTimeShape.size(); ++i) {
        const bool digit = std::isdigit(static_cast<unsigned char>(line[i])) != 0;
        if (kTimeShape[i] == '0' ? !digit : line[i] != kTimeShape[i]) {
            return false;
        }
    }
    return true;
}

// The lines of a log as they are, without the ends of the lines. A line that does not end as
// a line of a text file does on Windows begins with a question mark.
std::vector<std::string> WholeLinesOf(const std::filesystem::path& file) {
    const std::string bytes = test::ReadBytes(file);
    std::vector<std::string> lines;
    size_t at = 0;
    while (at < bytes.size()) {
        const size_t end = bytes.find('\n', at);
        std::string_view line(bytes.data() + at,
                              (end == std::string::npos ? bytes.size() : end) - at);
        at = end == std::string::npos ? bytes.size() : end + 1;
        if (end != std::string::npos && line.ends_with('\r')) {
            line.remove_suffix(1);
            lines.emplace_back(line);
        } else {
            lines.push_back("?" + std::string(line));
        }
    }
    return lines;
}

// The lines without their times. A line that has no time begins with a question mark.
std::vector<std::string> LinesOf(const std::filesystem::path& file) {
    std::vector<std::string> lines = WholeLinesOf(file);
    for (std::string& line : lines) {
        line = BeginsWithATime(line) ? line.substr(kTimeShape.size()) : "?" + line;
    }
    return lines;
}

// For a check that shows what the log has when it fails.
std::string Joined(const std::vector<std::string>& lines) {
    std::string joined;
    for (const std::string& line : lines) {
        joined += joined.empty() ? "" : "|";
        joined += line;
    }
    return joined;
}

int MillisecondsOfDay(const SYSTEMTIME& time) {
    return ((time.wHour * 60 + time.wMinute) * 60 + time.wSecond) * 1000 + time.wMilliseconds;
}

// Of a line that begins with a time.
int MillisecondsOfDay(std::string_view line) {
    const auto number = [line](size_t at, size_t digits) {
        int value = 0;
        for (const char digit : line.substr(at, digits)) {
            value = value * 10 + (digit - '0');
        }
        return value;
    };
    return ((number(0, 2) * 60 + number(3, 2)) * 60 + number(6, 2)) * 1000 + number(9, 3);
}

}  // namespace

// The program writes to its log on the thread of the photo windows, which share their input
// queue with Explorer. Until 2026-12 the line went to the file there, so a disk that did not
// answer kept the desktop waiting. Now the log has a thread of its own for the file.
TEST(LineOfTheLogDoesNotWaitForTheDisk) {
    const test::ScratchFolder folder;
    const std::filesystem::path file = folder / L"held.log";
    test::HeldWrites writes(file);
    writes.Hold();
    {
        win::Logger log(file);
        log.Write("first");
        log.Write("second");
        // Both are asked for, and the disk has not answered yet.
        CHECK_EQ(writes.onItsThread(), 0);
        CHECK(writes.WaitForOne(kWaitMs));
        CHECK_EQ(test::ReadBytes(file), std::string());
        log.Write("third");
        writes.LetGo();
    }
    CHECK_EQ(writes.onItsThread(), 0);
    CHECK(writes.onOtherThreads() > 0);
    CHECK_EQ(Joined(LinesOf(file)), std::string("first|second|third"));
}

// A program that ends without a word for its threads waits for its last lines: after an
// exception, and when Windows shuts down. The disk may never answer, so that has an end.
TEST(LogIsWaitedForUntilItsLinesAreInTheFileButNoLongerThanAsked) {
    const test::ScratchFolder folder;
    const std::filesystem::path file = folder / L"waited.log";
    test::HeldWrites writes(file);
    writes.Hold();
    win::Logger log(file);
    // Nothing is asked for yet, so there is nothing to wait for.
    CHECK(log.Flush(std::chrono::milliseconds(0)));

    log.Write("held");
    CHECK(!log.Flush(kShortWait));
    CHECK(writes.WaitForOne(kWaitMs));
    // On its way to the file is not in the file.
    CHECK(!log.Flush(kShortWait));
    CHECK_EQ(test::ReadBytes(file), std::string());

    writes.LetGo();
    CHECK(log.Flush(kWait));
    // There while the log goes on, for whoever reads the file after the program was ended.
    CHECK_EQ(Joined(LinesOf(file)), std::string("held"));
    log.Write("later");
    CHECK(log.Flush(kWait));
    CHECK_EQ(Joined(LinesOf(file)), std::string("held|later"));
}

// The log says when something happened. When the disk got to the line says nothing.
TEST(LineOfTheLogHasTheTimeItWasAskedFor) {
    const test::ScratchFolder folder;
    const std::filesystem::path file = folder / L"times.log";
    test::HeldWrites writes(file);
    writes.Hold();
    win::Logger log(file);
    log.Write("earlier");
    CHECK(writes.WaitForOne(kWaitMs));
    // The disk is busy with that line, and the next one waits for it.
    SYSTEMTIME before{};
    GetLocalTime(&before);
    log.Write("asked");
    SYSTEMTIME after{};
    GetLocalTime(&after);
    Sleep(150);  // far more than the two times are apart
    writes.LetGo();
    CHECK(log.Flush(kWait));

    const std::vector<std::string> lines = WholeLinesOf(file);
    REQUIRE(lines.size() == 2 && BeginsWithATime(lines[1]));
    CHECK(lines[1].ends_with(" asked"));
    const int from = MillisecondsOfDay(before);
    const int to = MillisecondsOfDay(after);
    const int written = MillisecondsOfDay(lines[1]);
    // Around midnight the day starts anew, and the two times say nothing.
    if (from <= to) {
        CHECK(from <= written && written <= to);
    }
}

// The last line of a program that closes is "Exit".
TEST(LogWritesWhatIsLeftWhenItEnds) {
    const test::ScratchFolder folder;
    const std::filesystem::path file = folder / L"ending.log";
    test::HeldWrites writes(file);
    writes.Delay(100);
    {
        win::Logger log(file);
        log.Write("first");
        CHECK(writes.WaitForOne(kWaitMs));
        // These come while the disk is busy with the first.
        log.Write("second");
        log.Write("Exit");
    }
    CHECK_EQ(Joined(LinesOf(file)), std::string("first|second|Exit"));
}

// The loader and the task of a backup do not write to the log, but an exception that ends the
// program is written from whichever thread it has come to the end of.
TEST(LinesOfSeveralThreadsAllReachTheLogInTheOrderOfTheirThread) {
    constexpr int kThreads = 4;
    constexpr int kLinesOfEach = 250;
    const test::ScratchFolder folder;
    const std::filesystem::path file = folder / L"threads.log";
    {
        win::Logger log(file);
        std::vector<std::thread> threads;
        for (int thread = 0; thread < kThreads; ++thread) {
            threads.emplace_back([&log, thread] {
                for (int line = 0; line < kLinesOfEach; ++line) {
                    log.Write(std::format("{} {}", thread, line));
                }
            });
        }
        for (std::thread& thread : threads) {
            thread.join();
        }
    }
    const std::vector<std::string> lines = LinesOf(file);
    CHECK_EQ(lines.size(), size_t{kThreads * kLinesOfEach});
    std::array<int, kThreads> next{};
    int outOfOrder = 0;
    for (const std::string& line : lines) {
        // "?" for a line without a time gives a thread that is not there.
        const int thread = std::isdigit(static_cast<unsigned char>(line[0])) ? line[0] - '0' : -1;
        if (thread < 0 || thread >= kThreads ||
            line != std::format("{} {}", thread, next[static_cast<size_t>(thread)]++)) {
            ++outOfOrder;
        }
    }
    CHECK_EQ(outOfOrder, 0);
}

// A new profile has no folder yet when the program writes its first line.
TEST(LogMakesTheFolderThatItIsIn) {
    const test::ScratchFolder folder;
    const std::filesystem::path file = folder / L"new" / L"profile" / L"first.log";
    win::Logger log(file);
    log.Write("first");
    CHECK(log.Flush(kWait));
    CHECK(test::ReadBytes(file).ends_with(" first\r\n"));
}

// The folder of the profile may not be writable. Then there is no log, and everything else
// works.
TEST(LogThatCannotBeOpenedTakesItsLinesNowhere) {
    const test::ScratchFolder folder;
    test::WriteBytes(folder / L"taken", "a file, not a folder");
    const std::filesystem::path file = folder / L"taken" / L"none.log";
    {
        win::Logger log(file);
        log.Write("lost");
        CHECK(log.Flush(kWait));
        log.Write("lost as well");
    }
    CHECK(!std::filesystem::exists(file));
}
