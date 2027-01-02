// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

// A part of the probe of the button on the taskbar, not of the program: the DLL that the probe
// has Windows put into the program that it has started, with a hook for the thread of its
// windows. Windows calls it there after a window has answered a message. It notes the messages
// of the windows that have a button on the taskbar, for the probe to read, and on request it
// holds the thread up once, as a slow computer would. That cannot be done from outside: only
// the thread itself knows when the question of the taskbar has come.

#include "shared.hpp"

namespace {

taskbar_icon::Shared* g_shared = nullptr;
bool g_asked = false;

}  // namespace

extern "C" __declspec(dllexport) LRESULT CALLBACK Returned(int code, WPARAM sent, LPARAM data) {
    if (code == HC_ACTION) {
        // Once: memory that cannot be opened is not asked for with every message.
        if (!g_asked) {
            g_asked = true;
            g_shared = taskbar_icon::OpenShared();
        }
        const auto* returned = reinterpret_cast<const CWPRETSTRUCT*>(data);
        wchar_t name[32]{};
        if (g_shared && GetClassNameW(returned->hwnd, name, 32) != 0 &&
            (lstrcmpW(name, L"PolarPins.Sdi") == 0 || lstrcmpW(name, L"PolarPins.Dialog") == 0)) {
            const LONG at = InterlockedIncrement(&g_shared->count) - 1;
            if (at < taskbar_icon::kEvents) {
                LARGE_INTEGER now;
                QueryPerformanceCounter(&now);
                g_shared->events[at] = {
                    now.QuadPart,     returned->message, static_cast<UINT>(sent), returned->wParam,
                    returned->lParam, returned->lResult, returned->hwnd};
            }
            // The answer has not gone back yet: whoever has asked waits as long as this thread
            // does.
            const LONG hold = g_shared->hold;
            const bool now = hold >= taskbar_icon::kAtTheQuestion
                                 ? returned->message == WM_GETICON && sent != 0
                                 : IsWindowVisible(returned->hwnd) != FALSE;
            if (hold != 0 && now && InterlockedCompareExchange(&g_shared->held, 1, 0) == 0) {
                Sleep(static_cast<DWORD>(hold % taskbar_icon::kAtTheQuestion));
            }
        }
    }
    return CallNextHookEx(nullptr, code, sent, data);
}

BOOL WINAPI DllMain(HINSTANCE, DWORD, LPVOID) {
    return TRUE;
}
