// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#pragma once

// What the probe of the button on the taskbar shares with the DLL that it puts into the
// program: a piece of memory that both open by its name.

#include <windows.h>

namespace taskbar_icon {

// A message that a window of the program has answered, as the hook saw it.
struct Event {
    LONGLONG at;  // of QueryPerformanceCounter
    UINT message;
    // Not 0 for a message that another program has sent, as the taskbar does, and 0 for one of
    // the program itself: so it was in every log of 2026-12 and of 2027-01.
    UINT sent;
    WPARAM wParam;
    LPARAM lParam;
    LRESULT result;
    HWND window;
};

inline constexpr LONG kEvents = 60000;
// A hold from this number on is for the answer to the first question of the taskbar, and the
// rest of it says for how many milliseconds. Below it, the thread is held up as soon as the
// window can be seen.
inline constexpr LONG kAtTheQuestion = 10000;

struct Shared {
    volatile LONG count;  // the messages of this opening, also those that found no room
    volatile LONG hold;   // 0 for a hook that only takes notes
    volatile LONG held;   // 1 once the thread has been held up for this opening
    Event events[kEvents];
};

// The same memory for whoever asks, the first of them makes it. Nobody lets go of it: it is
// gone with the last of the two programs.
inline Shared* OpenShared() {
    const HANDLE mapping = CreateFileMappingW(INVALID_HANDLE_VALUE, nullptr, PAGE_READWRITE, 0,
                                              sizeof(Shared), L"Local\\PolarPinsProbeTaskbarIcon");
    if (!mapping) {
        return nullptr;
    }
    auto* shared =
        static_cast<Shared*>(MapViewOfFile(mapping, FILE_MAP_ALL_ACCESS, 0, 0, sizeof(Shared)));
    if (!shared) {
        CloseHandle(mapping);
    }
    return shared;
}

}  // namespace taskbar_icon
