// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#pragma once

#include <functional>
#include <memory>
#include <string>

#include "win/auto_start.hpp"

namespace polarpins::win {

// The startup task that the manifest of the package names. The registry that a package writes is
// its own, and Windows starts nothing from there. Windows answers about the task when it likes,
// so a thread of its own asks, one thing after another. The destructor waits for what was asked.
class StartupTask final : public StartupEntry {
public:
    // The report gets a line for the log, on the thread of the task.
    StartupTask(std::wstring id, std::function<void(const std::string&)> report);
    ~StartupTask() override;
    StartupTask(const StartupTask&) = delete;
    StartupTask& operator=(const StartupTask&) = delete;

    // Asks Windows, where the user can change it at any time, but only for a moment: after that
    // the last answer counts.
    bool IsRegistered() const override;
    // Both only ask. Windows refuses to turn on what the user has turned off in its settings.
    bool Register() const override;
    bool Unregister() const override;
    bool CanBeTurnedOnInWindows() const override { return true; }

private:
    class Worker;
    std::unique_ptr<Worker> worker_;
};

}  // namespace polarpins::win
