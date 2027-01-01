// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#pragma once

#include <windows.h>

namespace probe {

// What a probe ends with when it is started anywhere else.
inline constexpr int kNotInProbeSession = 9;

// A probe sends touches to the desktop that it runs on, or opens windows of the program by the
// hundred. So it does its work only in the session that tools\probe_in_sandbox.ps1 makes in
// Windows Sandbox, which has this user together with the folder that the tool gives the sandbox.
// tools\probes\session.ps1 asks the same before it starts a probe.
inline bool InProbeSession() {
    wchar_t user[64]{};
    DWORD size = 64;
    return GetUserNameW(user, &size) && lstrcmpiW(user, L"probe") == 0 &&
           GetFileAttributesW(L"C:\\probe\\in\\settings.json") != INVALID_FILE_ATTRIBUTES;
}

}  // namespace probe
