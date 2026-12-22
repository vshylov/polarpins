// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include "win/startup_task.hpp"

#include <windows.h>
#include <roapi.h>
#include <windows.applicationmodel.h>
#include <wrl/client.h>
#include <wrl/wrappers/corewrappers.h>

#include <chrono>
#include <condition_variable>
#include <deque>
#include <format>
#include <mutex>
#include <optional>
#include <thread>
#include <utility>

#include "win/failure.hpp"

namespace polarpins::win {
namespace {

namespace model = ABI::Windows::ApplicationModel;
using ABI::Windows::Foundation::IAsyncOperation;
using Microsoft::WRL::ComPtr;
using Microsoft::WRL::Wrappers::HStringReference;

// How long the window of the settings waits for Windows before it opens with the last answer.
constexpr std::chrono::milliseconds kPatienceOfWindow{250};
constexpr ULONGLONG kPatienceMs = 5000;
constexpr DWORD kPauseMs = 5;

// Waits on the thread of the task for what Windows does on another one.
template <typename Operation>
HRESULT WaitFor(const ComPtr<Operation>& operation) {
    ComPtr<IAsyncInfo> info;
    HRESULT result = operation.As(&info);
    const ULONGLONG since = GetTickCount64();
    while (SUCCEEDED(result)) {
        AsyncStatus status = AsyncStatus::Started;
        result = info->get_Status(&status);
        if (FAILED(result) || status == AsyncStatus::Completed) {
            return result;
        }
        if (status != AsyncStatus::Started) {
            HRESULT error = E_FAIL;
            info->get_ErrorCode(&error);
            return FAILED(error) ? error : E_FAIL;
        }
        if (GetTickCount64() - since > kPatienceMs) {
            return HRESULT_FROM_WIN32(ERROR_TIMEOUT);
        }
        Sleep(kPauseMs);
    }
    return result;
}

HRESULT FindTask(const std::wstring& id, ComPtr<model::IStartupTask>& task) {
    ComPtr<model::IStartupTaskStatics> statics;
    HRESULT result = RoGetActivationFactory(
        HStringReference(RuntimeClass_Windows_ApplicationModel_StartupTask).Get(),
        IID_PPV_ARGS(&statics));
    ComPtr<IAsyncOperation<model::StartupTask*>> operation;
    if (SUCCEEDED(result)) {
        result = statics->GetAsync(HStringReference(id.c_str()).Get(), &operation);
    }
    if (SUCCEEDED(result)) {
        result = WaitFor(operation);
    }
    return SUCCEEDED(result) ? operation->GetResults(&task) : result;
}

bool IsOn(model::StartupTaskState state) {
    return state == model::StartupTaskState_Enabled ||
           state == model::StartupTaskState_EnabledByPolicy;
}

}  // namespace

class StartupTask::Worker {
public:
    Worker(std::wstring id, std::function<void(const std::string&)> report)
        : id_(std::move(id)), report_(std::move(report)), thread_(StartThread([this] { Run(); })) {}

    ~Worker() {
        {
            const std::scoped_lock lock(mutex_);
            ending_ = true;
        }
        changed_.notify_all();
        thread_.join();
    }
    Worker(const Worker&) = delete;
    Worker& operator=(const Worker&) = delete;

    // Nothing to turn on or off: only a look at the state.
    void Ask(std::optional<bool> on) {
        {
            const std::scoped_lock lock(mutex_);
            asked_.push_back({on});
            ++asks_;
        }
        changed_.notify_all();
    }

    bool StateNow() {
        Ask(std::nullopt);
        std::unique_lock lock(mutex_);
        const unsigned mine = asks_;
        changed_.wait_for(lock, kPatienceOfWindow, [this, mine] { return answers_ >= mine; });
        return isOn_;
    }

private:
    struct Request {
        std::optional<bool> on;
    };

    void Run() {
        const HRESULT joined = RoInitialize(RO_INIT_MULTITHREADED);
        while (const std::optional<Request> request = Next()) {
            Answer(Handle(request->on));
        }
        if (SUCCEEDED(joined)) {
            RoUninitialize();
        }
    }

    // Waits for the next thing that is asked. Nothing at the end, when all of it is done.
    std::optional<Request> Next() {
        std::unique_lock lock(mutex_);
        changed_.wait(lock, [this] { return ending_ || !asked_.empty(); });
        if (asked_.empty()) {
            return std::nullopt;
        }
        const Request request = asked_.front();
        asked_.pop_front();
        return request;
    }

    void Answer(std::optional<bool> state) {
        {
            const std::scoped_lock lock(mutex_);
            isOn_ = state.value_or(isOn_);
            ++answers_;
        }
        changed_.notify_all();
    }

    std::optional<bool> Handle(std::optional<bool> on) const {
        ComPtr<model::IStartupTask> task;
        model::StartupTaskState state = model::StartupTaskState_Disabled;
        HRESULT result = FindTask(id_, task);
        if (SUCCEEDED(result)) {
            result = task->get_State(&state);
        }
        if (SUCCEEDED(result) && on && *on != IsOn(state)) {
            result = *on ? TurnOn(task, state) : task->Disable();
            if (SUCCEEDED(result) && !*on) {
                result = task->get_State(&state);
            }
        }
        if (FAILED(result)) {
            report_(std::format("The startup task does not answer, error {:#010x}",
                                static_cast<unsigned>(result)));
            return std::nullopt;
        }
        if (on && *on != IsOn(state)) {
            report_(std::format("Windows keeps the startup task {}, state {}", *on ? "off" : "on",
                                static_cast<int>(state)));
        }
        return IsOn(state);
    }

    static HRESULT TurnOn(const ComPtr<model::IStartupTask>& task, model::StartupTaskState& state) {
        ComPtr<IAsyncOperation<model::StartupTaskState>> operation;
        HRESULT result = task->RequestEnableAsync(&operation);
        if (SUCCEEDED(result)) {
            result = WaitFor(operation);
        }
        return SUCCEEDED(result) ? operation->GetResults(&state) : result;
    }

    const std::wstring id_;
    const std::function<void(const std::string&)> report_;
    std::mutex mutex_;
    std::condition_variable changed_;
    std::deque<Request> asked_;
    unsigned asks_ = 0;
    unsigned answers_ = 0;
    bool isOn_ = false;
    bool ending_ = false;
    std::thread thread_;  // the last one: it uses all of the above
};

StartupTask::StartupTask(std::wstring id, std::function<void(const std::string&)> report)
    : worker_(std::make_unique<Worker>(std::move(id), std::move(report))) {}

StartupTask::~StartupTask() = default;

bool StartupTask::IsRegistered() const {
    return worker_->StateNow();
}

bool StartupTask::Register() const {
    worker_->Ask(true);
    return true;
}

bool StartupTask::Unregister() const {
    worker_->Ask(false);
    return true;
}

}  // namespace polarpins::win
