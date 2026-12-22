// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#pragma once

#include <windows.h>

#include <roapi.h>
#include <windows.applicationmodel.h>
#include <winstring.h>
#include <wrl/client.h>

#include <atomic>
#include <string_view>

#include "import_table.hpp"
#include "win/com_object.hpp"

namespace polarpins::test {

// The startup task of a package, as win::StartupTask asks Windows for it. The test program is in
// no package, so Windows itself would refuse. While this lives, the code of the program that is
// linked into the test program gets this task, which does what Windows does with a real one: a
// program can turn on only what is simply off, and turn off only what is simply on. What the user
// or a policy has decided stays.
//
// Only one at a time. End the win::StartupTask first: its thread asks this one.
class StandInStartupTask {
public:
    using State = ABI::Windows::ApplicationModel::StartupTaskState;

    explicit StandInStartupTask(State state) {
        state_ = state;
        status_ = AsyncStatus::Completed;
        error_ = S_OK;
        changes_ = 0;
        factory_ =
            ExchangeImport("RoGetActivationFactory", reinterpret_cast<void*>(&ActivationFactory));
    }
    ~StandInStartupTask() {
        if (factory_) {
            ExchangeImport("RoGetActivationFactory", factory_);
            factory_ = nullptr;
        }
    }
    StandInStartupTask(const StandInStartupTask&) = delete;
    StandInStartupTask& operator=(const StandInStartupTask&) = delete;

    // False if the test program has no place for the function. Then the code asks Windows.
    bool placed() const { return factory_ != nullptr; }
    State state() const { return state_; }
    // As when the user turns it on or off in the settings of Windows.
    void Set(State state) const { state_ = state; }
    // How often the code has asked for the task to be turned on or off.
    int changes() const { return changes_; }

    // From now on, whatever is asked stays without an answer, until AnswerAgain.
    void KeepWaiting() const { status_ = AsyncStatus::Started; }
    void AnswerAgain() const { status_ = AsyncStatus::Completed; }
    // From now on, whatever is asked ends so, with the error that Windows names for it.
    void EndWith(AsyncStatus status, HRESULT error) const {
        error_ = error;
        status_ = status;
    }

private:
    template <typename T>
    using Operation = ABI::Windows::Foundation::IAsyncOperation<T>;
    template <typename T>
    using Handler = ABI::Windows::Foundation::IAsyncOperationCompletedHandler<T>;
    using TaskClass = ABI::Windows::ApplicationModel::StartupTask*;
    using TaskInterface = ABI::Windows::ApplicationModel::IStartupTask;
    using TaskStatics = ABI::Windows::ApplicationModel::IStartupTaskStatics;
    template <typename T>
    using ViewOf = ABI::Windows::Foundation::Collections::IVectorView<T>;

    // What every object of the Windows Runtime can be asked, and the program never asks.
    template <typename... Interfaces>
    class Inspectable : public win::ComObject<Interfaces...> {
    public:
        IFACEMETHODIMP GetIids(ULONG*, IID**) override { return E_NOTIMPL; }
        IFACEMETHODIMP GetRuntimeClassName(HSTRING*) override { return E_NOTIMPL; }
        IFACEMETHODIMP GetTrustLevel(TrustLevel*) override { return E_NOTIMPL; }
    };

    template <typename Result>
    class Asked : public Inspectable<Operation<Result>, IAsyncInfo> {
    public:
        IFACEMETHODIMP put_Completed(Handler<Result>*) override { return E_NOTIMPL; }
        IFACEMETHODIMP get_Completed(Handler<Result>**) override { return E_NOTIMPL; }
        IFACEMETHODIMP get_Id(unsigned*) override { return E_NOTIMPL; }
        IFACEMETHODIMP get_Status(AsyncStatus* status) override {
            *status = status_;
            return S_OK;
        }
        IFACEMETHODIMP get_ErrorCode(HRESULT* error) override {
            *error = error_;
            return S_OK;
        }
        IFACEMETHODIMP Cancel() override { return E_NOTIMPL; }
        IFACEMETHODIMP Close() override { return E_NOTIMPL; }
    };

    class AskedToTurnOn final : public Asked<State> {
    public:
        IFACEMETHODIMP GetResults(State* state) override {
            *state = state_;
            return S_OK;
        }
    };

    class Task final : public Inspectable<TaskInterface> {
    public:
        IFACEMETHODIMP RequestEnableAsync(Operation<State>** operation) override {
            ++changes_;
            Replace(State::StartupTaskState_Disabled, State::StartupTaskState_Enabled);
            *operation = new AskedToTurnOn;
            return S_OK;
        }
        IFACEMETHODIMP Disable() override {
            ++changes_;
            Replace(State::StartupTaskState_Enabled, State::StartupTaskState_Disabled);
            return S_OK;
        }
        IFACEMETHODIMP get_State(State* state) override {
            *state = state_;
            return S_OK;
        }
        IFACEMETHODIMP get_TaskId(HSTRING*) override { return E_NOTIMPL; }

    private:
        static void Replace(State from, State to) { state_.compare_exchange_strong(from, to); }
    };

    class AskedForTask final : public Asked<TaskClass> {
    public:
        IFACEMETHODIMP GetResults(TaskInterface** task) override {
            *task = new Task;
            return S_OK;
        }
    };

    class Statics final : public Inspectable<TaskStatics> {
    public:
        IFACEMETHODIMP GetForCurrentPackageAsync(Operation<ViewOf<TaskClass>*>**) override {
            return E_NOTIMPL;
        }
        IFACEMETHODIMP GetAsync(HSTRING, Operation<TaskClass>** operation) override {
            *operation = new AskedForTask;
            return S_OK;
        }
    };

    static HRESULT WINAPI ActivationFactory(HSTRING name, REFIID iid, void** factory) {
        UINT32 length = 0;
        const wchar_t* const letters = WindowsGetStringRawBuffer(name, &length);
        if (std::wstring_view(letters, length) !=
            RuntimeClass_Windows_ApplicationModel_StartupTask) {
            using Real = HRESULT(WINAPI*)(HSTRING, REFIID, void**);
            return reinterpret_cast<Real>(factory_)(name, iid, factory);
        }
        Microsoft::WRL::ComPtr<Statics> statics;
        statics.Attach(new Statics);
        return statics.CopyTo(iid, factory);
    }

    // The thread of the win::StartupTask asks while the test changes them.
    static inline std::atomic<State> state_{};
    static inline std::atomic<AsyncStatus> status_{};
    static inline std::atomic<HRESULT> error_{};
    static inline std::atomic<int> changes_{};
    static inline void* factory_ = nullptr;
};

}  // namespace polarpins::test
