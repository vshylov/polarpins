// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include "ui/help_host.hpp"

#include <objbase.h>

#include <mutex>
#include <string>
#include <utility>

#include "win/failure.hpp"

namespace polarpins::ui {
namespace {

constexpr DWORD kShutdownWaitMs = 3000;

}  // namespace

struct HelpHost::State {
    std::mutex lock;
    std::optional<std::wstring> pendingTopic;
    std::optional<HelpGeometry> closedGeometry;
    HelpGeometry geometry;
    HelpSceneSetting scenes;
    HWND window = nullptr;
    bool running = false;
    bool stopping = false;

    std::optional<std::wstring> TakeTopic() {
        const std::scoped_lock guard(lock);
        std::optional<std::wstring> topic = std::move(pendingTopic);
        pendingTopic.reset();
        return topic;
    }
};

namespace {

template <class State>
void RunHelpWindow(State& state, const std::wstring& topic, HWND notifyWindow, UINT notifyMessage) {
    HelpGeometry geometry;
    HelpSceneSetting scenes;
    {
        const std::scoped_lock guard(state.lock);
        geometry = state.geometry;
        scenes = state.scenes;
    }
    HelpWindow window(geometry, std::move(scenes));
    window.SetClosedHandler([] { PostQuitMessage(0); });
    if (window.Open(topic)) {
        bool stopping = false;
        // What was asked for while the window was opening. Left where it is, it would stay
        // until the window has closed, and open the help again then.
        std::optional<std::wstring> asked;
        HelpSceneSetting latest;
        {
            const std::scoped_lock guard(state.lock);
            state.window = window.hwnd();
            stopping = state.stopping;
            asked = std::move(state.pendingTopic);
            state.pendingTopic.reset();
            latest = state.scenes;
        }
        if (stopping) {
            PostMessageW(window.hwnd(), WM_CLOSE, 0, 0);
        } else {
            // What was set while the window was opening.
            window.SetScenes(std::move(latest));
            if (asked) {
                window.ShowTopic(*asked);
            }
        }
        MSG message{};
        while (GetMessageW(&message, nullptr, 0, 0) > 0) {
            if (message.hwnd == window.hwnd() && message.message == kHelpShowTopicMessage) {
                if (const auto next = state.TakeTopic()) {
                    window.ShowTopic(*next);
                }
                continue;
            }
            if (message.hwnd == window.hwnd() && message.message == kHelpScenesMessage) {
                HelpSceneSetting changed;
                {
                    const std::scoped_lock guard(state.lock);
                    changed = state.scenes;
                }
                window.SetScenes(std::move(changed));
                continue;
            }
            if (window.HandleKey(message) || SdiWindow::RouteMessage(message)) {
                continue;
            }
            TranslateMessage(&message);
            DispatchMessageW(&message);
        }
    }
    {
        const std::scoped_lock guard(state.lock);
        state.window = nullptr;
        state.geometry = window.CurrentGeometry();
        state.closedGeometry = state.geometry;
    }
    PostMessageW(notifyWindow, notifyMessage, 0, 0);
}

}  // namespace

HelpHost::HelpHost(HWND notifyWindow, UINT notifyMessage)
    : state_(std::make_shared<State>()),
      notifyWindow_(notifyWindow),
      notifyMessage_(notifyMessage) {}

HelpHost::~HelpHost() {
    Shutdown();
}

void HelpHost::Show(std::wstring_view topic, const HelpGeometry& geometry) {
    bool start = false;
    {
        const std::scoped_lock guard(state_->lock);
        if (state_->stopping) {
            return;
        }
        state_->pendingTopic = std::wstring(topic);
        if (state_->window) {
            PostMessageW(state_->window, kHelpShowTopicMessage, 0, 0);
        } else if (!state_->running) {
            state_->running = true;
            state_->geometry = geometry;
            start = true;
        }
        // Otherwise the thread is opening a window, which goes to the topic once it is open,
        // or closing one, and opens the next with the topic.
    }
    if (!start) {
        return;
    }
    if (thread_.joinable()) {
        thread_.join();  // it has already finished
    }
    thread_ = win::StartThread(
        [state = state_, notifyWindow = notifyWindow_, notifyMessage = notifyMessage_] {
            const HRESULT com =
                CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED | COINIT_DISABLE_OLE1DDE);
            for (;;) {
                std::optional<std::wstring> topic;
                {
                    const std::scoped_lock guard(state->lock);
                    if (!state->stopping) {
                        topic = std::move(state->pendingTopic);
                    }
                    state->pendingTopic.reset();
                    if (!topic) {
                        state->running = false;
                        break;
                    }
                }
                RunHelpWindow(*state, *topic, notifyWindow, notifyMessage);
            }
            if (SUCCEEDED(com)) {
                CoUninitialize();
            }
        });
}

void HelpHost::SetScenes(HelpSceneSetting scenes) {
    const std::scoped_lock guard(state_->lock);
    state_->scenes = std::move(scenes);
    if (state_->window) {
        PostMessageW(state_->window, kHelpScenesMessage, 0, 0);
    }
    // A window that is opening has taken the ones before. It is told of these once it is
    // open: see RunHelpWindow.
}

std::optional<HelpGeometry> HelpHost::TakeGeometry() {
    const std::scoped_lock guard(state_->lock);
    std::optional<HelpGeometry> geometry = state_->closedGeometry;
    state_->closedGeometry.reset();
    return geometry;
}

void HelpHost::Shutdown() {
    {
        const std::scoped_lock guard(state_->lock);
        state_->stopping = true;
        state_->pendingTopic.reset();
        if (state_->window) {
            PostMessageW(state_->window, WM_CLOSE, 0, 0);
        }
    }
    if (!thread_.joinable()) {
        return;
    }
    // A help window that hangs must not keep the program from exiting. The thread owns a
    // reference to its state, so it can safely outlive this object.
    if (WaitForSingleObject(thread_.native_handle(), kShutdownWaitMs) == WAIT_OBJECT_0) {
        thread_.join();
    } else {
        thread_.detach();
    }
}

}  // namespace polarpins::ui
