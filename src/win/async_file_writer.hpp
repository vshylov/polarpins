// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#pragma once

#include <windows.h>

#include <chrono>
#include <condition_variable>
#include <cstdint>
#include <filesystem>
#include <map>
#include <mutex>
#include <optional>
#include <string>
#include <thread>

namespace polarpins::win {

struct WriterTiming {
    // A text that cannot be written is tried again this often.
    std::chrono::milliseconds retry{1000};
    // A failure that lasts this long is reported. From then on this is also
    // how often the text is tried again.
    std::chrono::milliseconds report{5000};
};

struct WriteFailure {
    std::filesystem::path path;
    DWORD error = ERROR_SUCCESS;
};

// Does file writes on a background thread, because photo windows share an
// input queue with Explorer and the UI thread must never wait for the disk.
// Operations run in order. A newer text for a queued file replaces the old one.
// A text that cannot be written, as on a full disk, keeps its place and is
// tried again. Only what depends on it waits for it.
class AsyncFileWriter {
public:
    explicit AsyncFileWriter(WriterTiming timing = {});
    // Tries once more what has failed. If that fails too, it is given up, and
    // so are the removals that wait for it.
    ~AsyncFileWriter();
    AsyncFileWriter(const AsyncFileWriter&) = delete;
    AsyncFileWriter& operator=(const AsyncFileWriter&) = delete;

    // The window gets the message when a lasting failure begins and when it ends.
    void SetNotification(HWND window, UINT message);

    void WriteText(std::filesystem::path path, std::wstring text);
    // The file goes only when all the texts queued so far for the file `after`
    // are on disk.
    void Remove(std::filesystem::path path, std::filesystem::path after);

    // The last failure, while there is a text that could not be written.
    std::optional<WriteFailure> failure() const;
    // The same once it has lasted long enough to be reported.
    std::optional<WriteFailure> lastingFailure() const;

    // Waits until everything queued so far is done, however long that takes.
    // But what fails is tried again only for so long. If it still fails, the
    // result is false and everything that is left stays queued.
    bool Flush(std::chrono::milliseconds patience = std::chrono::milliseconds(2000));

private:
    using Clock = std::chrono::steady_clock;

    struct Operation {
        std::filesystem::path path;
        std::optional<std::wstring> text;  // nullopt removes the file
        std::filesystem::path after;       // for a removal
        bool failed = false;
        Clock::time_point tryAt{};  // not before that
    };
    // By their order. An operation that fails goes back to its place.
    using Operations = std::map<std::uint64_t, Operation>;

    void Add(Operation&& operation);
    void RetryNow();
    void Notify() const;
    Operations::iterator NextOperation(Clock::time_point now);
    void UpdateFailure(Clock::time_point now);
    void WaitForWork(std::unique_lock<std::mutex>& lock, Clock::time_point now);
    void ThreadMain();

    const WriterTiming timing_;
    // Everything below is guarded by the mutex.
    mutable std::mutex mutex_;
    std::condition_variable wake_;
    std::condition_variable idle_;
    HWND notifyWindow_ = nullptr;
    UINT notifyMessage_ = 0;
    Operations operations_;
    std::uint64_t nextOrder_ = 0;
    bool busy_ = false;
    bool waiting_ = false;  // nothing can be done now, but something may be left
    int flushing_ = 0;
    std::optional<WriteFailure> failure_;
    Clock::time_point failingSince_{};
    bool reported_ = false;
    bool stopping_ = false;
    std::thread thread_;
};

}  // namespace polarpins::win
