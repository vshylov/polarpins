// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

// A probe, not a part of the program: injects touches of one and two fingers, and writes down
// what windows of its own and the windows of Polar Pins get of them. The touches go to the
// desktop that the probe runs on. So it runs in Windows Sandbox, where
// tools\probe_in_sandbox.ps1 starts it, and does nothing anywhere else: see probe_session.hpp.
//
//     polarpins_probe_touch FOLDER RESULTS LOG [MODE]
//
// FOLDER has PolarPins.exe as a portable copy, with a folder Data for its profile. RESULTS
// gets the pictures of the screen, at half their size, and the lists of the photos. LOG gets
// every line, with its moment in milliseconds. MODE:
//
// all    (by default) windows of the probe with and without scroll bars, each with three
//        settings of the gestures, then the photos, the toolbars, the Photo Manager, the
//        options, a Crop Board and the help of the program
// menu   windows of the probe with a menu bar: what a tap on a title of the menu does
// shake  what a message of a finger knows of the other finger, how steadily a photo follows
//        two fingers, and a finger beside the handles of the Crop Board
// grip   what a message of a finger knows, and a finger beside the grip of a photo
//
// It ends with 0 if it could do its work, with 2 for a command line that it cannot read or a
// LOG that it cannot write, 4 if the program did not start, 5 if the five photos of a new
// profile did not come, 6 if Windows did not let it inject touches, at the start or for one of
// the gestures, which the log then names, and 9 outside that session.

#include <windows.h>

#include <commctrl.h>
#include <timeapi.h>
#include <windowsx.h>

#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdio>
#include <filesystem>
#include <format>
#include <mutex>
#include <string>
#include <thread>
#include <utility>
#include <vector>

#include "app/main_window_messages.hpp"
#include "probe_session.hpp"
#include "ui/commands.hpp"
#include "ui/crop_board.hpp"

namespace {

std::mutex g_logMutex;
FILE* g_log = nullptr;
LARGE_INTEGER g_start{};
LARGE_INTEGER g_frequency{};
std::filesystem::path g_out;

std::string Narrow(const std::wstring& text) {
    if (text.empty()) {
        return {};
    }
    const int size = WideCharToMultiByte(CP_UTF8, 0, text.data(), static_cast<int>(text.size()),
                                         nullptr, 0, nullptr, nullptr);
    std::string result(static_cast<size_t>(size), '\0');
    WideCharToMultiByte(CP_UTF8, 0, text.data(), static_cast<int>(text.size()), result.data(), size,
                        nullptr, nullptr);
    return result;
}

// What the probe ends with when it could not do its work: the first of these that happened.
constexpr int kNoProgram = 4;
constexpr int kNoPhotos = 5;
constexpr int kNoTouches = 6;
std::atomic<int> g_result{0};

void Fail(int result) {
    int none = 0;
    g_result.compare_exchange_strong(none, result);
}

template <class... Arguments>
void Log(std::format_string<Arguments...> format, Arguments&&... arguments) {
    LARGE_INTEGER now{};
    QueryPerformanceCounter(&now);
    const double ms = 1000.0 * static_cast<double>(now.QuadPart - g_start.QuadPart) /
                      static_cast<double>(g_frequency.QuadPart);
    const std::string line = std::format(format, std::forward<Arguments>(arguments)...);
    const std::lock_guard lock(g_logMutex);
    if (g_log) {
        std::fprintf(g_log, "%9.1f  %s\n", ms, line.c_str());
        std::fflush(g_log);
    }
}

std::string ClassOf(HWND window) {
    wchar_t name[128]{};
    GetClassNameW(window, name, 128);
    return Narrow(name);
}

std::string TitleOf(HWND window) {
    wchar_t text[256]{};
    GetWindowTextW(window, text, 256);
    return Narrow(text);
}

std::string RectText(const RECT& r) {
    return std::format("({},{})-({},{}) {}x{}", r.left, r.top, r.right, r.bottom, r.right - r.left,
                       r.bottom - r.top);
}

RECT RectOf(HWND window) {
    RECT rect{};
    GetWindowRect(window, &rect);
    return rect;
}

POINT CenterOf(const RECT& r) {
    return {(r.left + r.right) / 2, (r.top + r.bottom) / 2};
}

std::string At(POINT point) {
    const HWND window = WindowFromPoint(point);
    const HWND top = GetAncestor(window, GA_ROOT);
    return std::format("at ({},{}): {} in {}", point.x, point.y, ClassOf(window), ClassOf(top));
}

// ---------------------------------------------------------------- injected touches

class Fingers {
public:
    void Press(int finger, POINT at) {
        state_[finger] = State::Pressing;
        at_[finger] = at;
    }
    void Move(int finger, POINT at) { at_[finger] = at; }
    void Release(int finger) {
        if (state_[finger] != State::Idle) {
            state_[finger] = State::Releasing;
        }
    }
    void NewGesture() { failed_ = false; }

    void Send() {
        POINTER_TOUCH_INFO contacts[2]{};
        UINT count = 0;
        for (int i = 0; i < 2; ++i) {
            if (state_[i] == State::Idle) {
                continue;
            }
            POINTER_TOUCH_INFO& contact = contacts[count++];
            contact.pointerInfo.pointerType = PT_TOUCH;
            contact.pointerInfo.pointerId = static_cast<UINT32>(i);
            contact.pointerInfo.ptPixelLocation = at_[i];
            contact.pointerInfo.pointerFlags =
                state_[i] == State::Pressing
                    ? POINTER_FLAG_DOWN | POINTER_FLAG_INRANGE | POINTER_FLAG_INCONTACT
                : state_[i] == State::Held
                    ? POINTER_FLAG_UPDATE | POINTER_FLAG_INRANGE | POINTER_FLAG_INCONTACT
                    : POINTER_FLAG_UP;
            contact.touchFlags = TOUCH_FLAG_NONE;
            contact.touchMask =
                TOUCH_MASK_CONTACTAREA | TOUCH_MASK_ORIENTATION | TOUCH_MASK_PRESSURE;
            contact.orientation = 90;
            contact.pressure = 32000;
            contact.rcContact = {at_[i].x - 2, at_[i].y - 2, at_[i].x + 2, at_[i].y + 2};
        }
        if (count == 0) {
            return;
        }
        if (!InjectTouchInput(count, contacts) && !failed_) {
            failed_ = true;
            Log("InjectTouchInput FAILED, error {}", GetLastError());
            Fail(kNoTouches);
        }
        for (State& state : state_) {
            state = state == State::Pressing    ? State::Held
                    : state == State::Releasing ? State::Idle
                                                : state;
        }
    }

    // Keeps the contacts alive without moving them.
    void Wait(int ms) {
        for (int passed = 0; passed < ms; passed += 16) {
            Sleep(16);
            Send();
        }
    }

private:
    enum class State { Idle, Pressing, Held, Releasing };
    State state_[2]{State::Idle, State::Idle};
    POINT at_[2]{};
    bool failed_ = false;
};

Fingers g_fingers;

void Tap(POINT at) {
    g_fingers.NewGesture();
    g_fingers.Press(0, at);
    g_fingers.Send();
    g_fingers.Wait(60);
    g_fingers.Release(0);
    g_fingers.Send();
}

void Hold(POINT at, int ms) {
    g_fingers.NewGesture();
    g_fingers.Press(0, at);
    g_fingers.Send();
    g_fingers.Wait(ms);
    g_fingers.Release(0);
    g_fingers.Send();
}

void Drag(POINT from, POINT to, int ms) {
    g_fingers.NewGesture();
    g_fingers.Press(0, from);
    g_fingers.Send();
    g_fingers.Wait(80);
    const int frames = ms / 16;
    for (int i = 1; i <= frames; ++i) {
        g_fingers.Move(
            0, {from.x + (to.x - from.x) * i / frames, from.y + (to.y - from.y) * i / frames});
        Sleep(16);
        g_fingers.Send();
    }
    g_fingers.Wait(120);
    g_fingers.Release(0);
    g_fingers.Send();
}

// How long a frame of two fingers lasts.
int g_frameMs = 16;

// Two fingers, each where `at` says for a part of the way from 0 to 1.
template <class Places>
void TwoFingers(Places at, int ms) {
    g_fingers.NewGesture();
    std::pair<POINT, POINT> places = at(0.0);
    g_fingers.Press(0, places.first);
    g_fingers.Send();
    g_fingers.Wait(50);
    g_fingers.Press(1, places.second);
    g_fingers.Send();
    g_fingers.Wait(80);
    const int frames = ms / g_frameMs;
    for (int i = 1; i <= frames; ++i) {
        places = at(static_cast<double>(i) / frames);
        g_fingers.Move(0, places.first);
        g_fingers.Move(1, places.second);
        Sleep(g_frameMs);
        g_fingers.Send();
    }
    g_fingers.Wait(120);
    g_fingers.Release(0);
    g_fingers.Release(1);
    g_fingers.Send();
}

void Pinch(POINT center, int from, int to, int ms = 600) {
    TwoFingers(
        [=](double t) {
            const int half = static_cast<int>(from + (to - from) * t);
            return std::pair{POINT{center.x - half, center.y}, POINT{center.x + half, center.y}};
        },
        ms);
}

void Twist(POINT center, int radius, double degrees, int ms = 700) {
    TwoFingers(
        [=](double t) {
            const double angle = degrees * t * 3.14159265358979 / 180.0;
            const int dx = static_cast<int>(std::lround(radius * std::cos(angle)));
            const int dy = static_cast<int>(std::lround(radius * std::sin(angle)));
            return std::pair{POINT{center.x - dx, center.y - dy},
                             POINT{center.x + dx, center.y + dy}};
        },
        ms);
}

void PanWithTwo(POINT center, int half, int dx, int dy, int ms = 600) {
    TwoFingers(
        [=](double t) {
            const int x = static_cast<int>(dx * t);
            const int y = static_cast<int>(dy * t);
            return std::pair{POINT{center.x - half + x, center.y + y},
                             POINT{center.x + half + x, center.y + y}};
        },
        ms);
}

// ---------------------------------------------------------------- the probe's own windows

constexpr UINT kSummary = WM_APP + 1;

struct Pane {
    const wchar_t* name;
    bool scrollBars;
    int gestures;  // 0: as Windows has them, 1: all blocked, 2: zoom, rotate and pan with two
                   // fingers
    HWND hwnd = nullptr;
    int pointerUpdates = 0;
    int mouseMoves = 0;
    int touchMouseMoves = 0;
    int wheel = 0;
    int ctrlWheel = 0;
    int wheelSum = 0;
    int vscroll = 0;
    int hscroll = 0;
    int gestureMessages[8]{};
    bool inside = false;
};

bool FromTouch(LPARAM extra) {
    return (static_cast<ULONG_PTR>(extra) & 0xFFFFFF00) == 0xFF515700;
}

std::string Origin() {
    const LPARAM extra = GetMessageExtraInfo();
    return FromTouch(extra) ? std::format("from touch ({:#x})", static_cast<ULONG_PTR>(extra))
                            : std::format("from the mouse ({:#x})", static_cast<ULONG_PTR>(extra));
}

void Configure(const Pane& pane) {
    if (pane.gestures == 1) {
        GESTURECONFIG block{0, 0, GC_ALLGESTURES};
        if (!SetGestureConfig(pane.hwnd, 0, 1, &block, sizeof(block))) {
            Log("{}: SetGestureConfig failed, {}", Narrow(pane.name), GetLastError());
        }
    } else if (pane.gestures == 2) {
        GESTURECONFIG configs[] = {
            {GID_ZOOM, GC_ZOOM, 0},
            {GID_ROTATE, GC_ROTATE, 0},
            {GID_PAN, GC_PAN | GC_PAN_WITH_INERTIA,
             GC_PAN_WITH_SINGLE_FINGER_VERTICALLY | GC_PAN_WITH_SINGLE_FINGER_HORIZONTALLY |
                 GC_PAN_WITH_GUTTER},
            {GID_TWOFINGERTAP, 0, GC_TWOFINGERTAP},
            {GID_PRESSANDTAP, 0, GC_PRESSANDTAP},
        };
        if (!SetGestureConfig(pane.hwnd, 0, 5, configs, sizeof(GESTURECONFIG))) {
            Log("{}: SetGestureConfig failed, {}", Narrow(pane.name), GetLastError());
        }
    }
}

const char* GestureName(DWORD id) {
    switch (id) {
        case GID_BEGIN:
            return "BEGIN";
        case GID_END:
            return "END";
        case GID_ZOOM:
            return "ZOOM";
        case GID_PAN:
            return "PAN";
        case GID_ROTATE:
            return "ROTATE";
        case GID_TWOFINGERTAP:
            return "TWOFINGERTAP";
        case GID_PRESSANDTAP:
            return "PRESSANDTAP";
        default:
            return "?";
    }
}

LRESULT CALLBACK PaneProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam) {
    Pane* pane = reinterpret_cast<Pane*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
    if (!pane) {
        return DefWindowProcW(hwnd, message, wParam, lParam);
    }
    const std::string name = Narrow(pane->name);
    switch (message) {
        case WM_POINTERDOWN:
        case WM_POINTERUP: {
            POINTER_INPUT_TYPE type = 0;
            GetPointerType(GET_POINTERID_WPARAM(wParam), &type);
            Log("{}: {} id {} type {} at ({},{})", name,
                message == WM_POINTERDOWN ? "POINTERDOWN" : "POINTERUP",
                GET_POINTERID_WPARAM(wParam), type, GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam));
            break;
        }
        case WM_POINTERUPDATE:
            ++pane->pointerUpdates;
            break;
        case WM_POINTERENTER:
            Log("{}: POINTERENTER id {}", name, GET_POINTERID_WPARAM(wParam));
            break;
        case WM_POINTERLEAVE:
            Log("{}: POINTERLEAVE id {}", name, GET_POINTERID_WPARAM(wParam));
            break;
        case WM_POINTERCAPTURECHANGED:
            Log("{}: POINTERCAPTURECHANGED id {}", name, GET_POINTERID_WPARAM(wParam));
            break;
        case WM_TOUCH:
            Log("{}: WM_TOUCH", name);
            break;
        case WM_GESTURENOTIFY:
            Log("{}: GESTURENOTIFY", name);
            Configure(*pane);
            break;
        case WM_GESTURE: {
            GESTUREINFO info{};
            info.cbSize = sizeof(info);
            if (GetGestureInfo(reinterpret_cast<HGESTUREINFO>(lParam), &info)) {
                if (info.dwID < 8) {
                    ++pane->gestureMessages[info.dwID];
                }
                const bool edge = (info.dwFlags & (GF_BEGIN | GF_END)) != 0;
                if (edge || info.dwID <= GID_END || info.dwID > GID_ROTATE) {
                    Log("{}: GESTURE {} flags {:#x} arguments {} at ({},{})", name,
                        GestureName(info.dwID), info.dwFlags, info.ullArguments, info.ptsLocation.x,
                        info.ptsLocation.y);
                }
            } else {
                Log("{}: GESTURE, GetGestureInfo failed {}", name, GetLastError());
            }
            break;
        }
        case WM_MOUSEWHEEL:
            if (pane->wheel == 0) {
                Log("{}: first MOUSEWHEEL delta {} keys {:#x} {}", name,
                    GET_WHEEL_DELTA_WPARAM(wParam), GET_KEYSTATE_WPARAM(wParam), Origin());
            }
            ++pane->wheel;
            pane->wheelSum += GET_WHEEL_DELTA_WPARAM(wParam);
            if (GET_KEYSTATE_WPARAM(wParam) & MK_CONTROL) {
                ++pane->ctrlWheel;
            }
            return 0;
        case WM_VSCROLL:
            if (pane->vscroll++ == 0) {
                Log("{}: first VSCROLL code {} position {}", name, LOWORD(wParam), HIWORD(wParam));
            }
            return 0;
        case WM_HSCROLL:
            if (pane->hscroll++ == 0) {
                Log("{}: first HSCROLL code {} position {}", name, LOWORD(wParam), HIWORD(wParam));
            }
            return 0;
        case WM_MOUSEMOVE: {
            if (pane->mouseMoves++ == 0) {
                Log("{}: first MOUSEMOVE keys {:#x} {}", name, wParam, Origin());
            }
            if (FromTouch(GetMessageExtraInfo())) {
                ++pane->touchMouseMoves;
            }
            pane->inside = true;
            TRACKMOUSEEVENT track{sizeof(track), TME_LEAVE, hwnd, 0};
            TrackMouseEvent(&track);
            break;
        }
        case WM_MOUSELEAVE:
            pane->inside = false;
            Log("{}: MOUSELEAVE", name);
            break;
        case WM_LBUTTONDOWN:
            Log("{}: LBUTTONDOWN {}", name, Origin());
            break;
        case WM_LBUTTONUP:
            Log("{}: LBUTTONUP {}", name, Origin());
            break;
        case WM_LBUTTONDBLCLK:
            Log("{}: LBUTTONDBLCLK {}", name, Origin());
            break;
        case WM_RBUTTONDOWN:
            Log("{}: RBUTTONDOWN {}", name, Origin());
            break;
        case WM_RBUTTONUP:
            Log("{}: RBUTTONUP {}", name, Origin());
            break;
        case WM_CONTEXTMENU:
            Log("{}: CONTEXTMENU at ({},{})", name, GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam));
            return 0;
        case WM_ERASEBKGND: {
            RECT client{};
            GetClientRect(hwnd, &client);
            const HBRUSH brush = CreateSolidBrush(RGB(210, 225, 240));
            FillRect(reinterpret_cast<HDC>(wParam), &client, brush);
            DeleteObject(brush);
            return 1;
        }
        case kSummary: {
            POINT cursor{};
            GetCursorPos(&cursor);
            Log("{}: SUMMARY pointer updates {}, mouse moves {} ({} from touch), wheel {} "
                "(with Ctrl {}, sum {}), VSCROLL {}, HSCROLL {}, gestures ZOOM {} PAN {} ROTATE "
                "{}; "
                "pointer of the mouse {} the pane, at ({},{})",
                name, pane->pointerUpdates, pane->mouseMoves, pane->touchMouseMoves, pane->wheel,
                pane->ctrlWheel, pane->wheelSum, pane->vscroll, pane->hscroll,
                pane->gestureMessages[GID_ZOOM], pane->gestureMessages[GID_PAN],
                pane->gestureMessages[GID_ROTATE],
                pane->inside ? "still counts as over" : "has left", cursor.x, cursor.y);
            const HWND keep = pane->hwnd;
            const wchar_t* keptName = pane->name;
            const bool bars = pane->scrollBars;
            const int gestures = pane->gestures;
            const bool inside = pane->inside;
            *pane = Pane{keptName, bars, gestures, keep};
            pane->inside = inside;
            return 0;
        }
        default:
            break;
    }
    return DefWindowProcW(hwnd, message, wParam, lParam);
}

Pane g_panes[] = {
    {L"plain", false, 0},       {L"bars", true, 0},          {L"plain-blocked", false, 1},
    {L"bars-blocked", true, 1}, {L"plain-chosen", false, 2}, {L"bars-chosen", true, 2},
};

void CreatePanes() {
    WNDCLASSW cls{};
    cls.lpfnWndProc = PaneProc;
    cls.hInstance = GetModuleHandleW(nullptr);
    cls.lpszClassName = L"TouchProbe.Pane";
    cls.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    cls.style = CS_DBLCLKS;
    RegisterClassW(&cls);
    int index = 0;
    for (Pane& pane : g_panes) {
        const int x = 120 + (index % 3) * 620;
        const int y = 120 + (index / 3) * 520;
        const DWORD style =
            WS_POPUP | WS_VISIBLE | WS_BORDER | (pane.scrollBars ? WS_HSCROLL | WS_VSCROLL : 0);
        pane.hwnd = CreateWindowExW(WS_EX_TOPMOST, cls.lpszClassName, pane.name, style, x, y, 560,
                                    460, nullptr, nullptr, cls.hInstance, nullptr);
        SetWindowLongPtrW(pane.hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(&pane));
        if (pane.scrollBars) {
            SCROLLINFO info{sizeof(info), SIF_RANGE | SIF_PAGE | SIF_POS, 0, 3000, 300, 1000, 0};
            SetScrollInfo(pane.hwnd, SB_VERT, &info, TRUE);
            SetScrollInfo(pane.hwnd, SB_HORZ, &info, TRUE);
        }
        Configure(pane);
        ++index;
    }
}

void Summarize(const Pane& pane, const char* what) {
    Sleep(700);
    SendMessageW(pane.hwnd, kSummary, 0, 0);
    Log("---- end of {} on {}", what, Narrow(pane.name));
}

void ProbePanes() {
    for (const Pane& pane : g_panes) {
        RECT client{};
        GetClientRect(pane.hwnd, &client);
        POINT center{client.right / 2, client.bottom / 2};
        ClientToScreen(pane.hwnd, &center);
        const std::string name = Narrow(pane.name);
        Log("==== pane {}: scroll bars {}, gestures {}; {}", name, pane.scrollBars,
            pane.gestures == 0   ? "as Windows has them"
            : pane.gestures == 1 ? "all blocked"
                                 : "zoom, rotate, pan with two",
            At(center));

        Log("---- a tap");
        Tap(center);
        Summarize(pane, "a tap");

        Log("---- a finger held for 1.6 s");
        Hold(center, 1600);
        Summarize(pane, "a held finger");

        Log("---- one finger dragged by (-150,-120)");
        Drag(center, {center.x - 150, center.y - 120}, 500);
        Summarize(pane, "a drag with one finger");

        Log("---- two fingers dragged by (0,-150)");
        PanWithTwo(center, 60, 0, -150);
        Summarize(pane, "a drag with two fingers");

        Log("---- two fingers spread from 80 to 360 px apart");
        Pinch(center, 40, 180);
        Summarize(pane, "a spread");

        Log("---- two fingers turned by 60 degrees, 240 px apart");
        Twist(center, 120, 60);
        Summarize(pane, "a turn");
    }
}

// ---------------------------------------------------------------- windows with a menu bar

// What marks the title of a menu after a finger has opened and closed it, and what takes the
// mark away. Three windows: one as Windows has it, one that keeps the trace of a finger from
// DefWindowProc, and one that also tells it that the pointer has left when the menu closes.
constexpr UINT kForget = WM_APP + 2;

void Shot(const char* name);
unsigned long long Look(const RECT& area);

struct Bar {
    const wchar_t* name;
    int remedy;  // 0 none, 1 no moves of a finger, 2 and the pointer has left when the menu closes
    HWND hwnd = nullptr;
    bool rests = false;
    POINT left{};
};

LRESULT CALLBACK BarProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam) {
    Bar* bar = reinterpret_cast<Bar*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
    if (!bar) {
        return DefWindowProcW(hwnd, message, wParam, lParam);
    }
    const std::string name = Narrow(bar->name);
    const bool nonClient = message >= WM_NCMOUSEMOVE && message <= WM_NCXBUTTONDBLCLK;
    const bool client =
        message >= WM_MOUSEFIRST && message <= WM_MOUSELAST && message != WM_MOUSEWHEEL;
    bool finger = false;
    if (nonClient || client) {
        POINT at{GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam)};
        if (client) {
            ClientToScreen(hwnd, &at);
        }
        if (FromTouch(GetMessageExtraInfo())) {
            bar->rests = true;
            bar->left = at;
            finger = true;
        } else if (bar->rests && at.x == bar->left.x && at.y == bar->left.y) {
            finger = true;
        } else {
            bar->rests = false;
        }
        if (message != WM_NCMOUSEMOVE && message != WM_MOUSEMOVE) {
            Log("{}: message {:#x} at ({},{}) {}", name, message, at.x, at.y, Origin());
        }
    }
    switch (message) {
        case WM_NCMOUSEMOVE:
            Log("{}: NCMOUSEMOVE hit {} {} -> {}", name, wParam, Origin(),
                finger ? "the trace of a finger" : "a mouse");
            if (finger && bar->remedy >= 1) {
                return 0;
            }
            break;
        case WM_NCMOUSELEAVE:
            Log("{}: NCMOUSELEAVE", name);
            break;
        case WM_ENTERMENULOOP:
            Log("{}: ENTERMENULOOP", name);
            break;
        case WM_EXITMENULOOP:
            Log("{}: EXITMENULOOP", name);
            if (bar->remedy >= 2) {
                PostMessageW(hwnd, kForget, 0, 0);
            }
            break;
        case kForget: {
            POINT cursor{};
            GetCursorPos(&cursor);
            const bool rests = bar->rests && cursor.x == bar->left.x && cursor.y == bar->left.y;
            Log("{}: after the menu the pointer {} where a finger left it", name,
                rests ? "rests" : "is not");
            if (rests) {
                DefWindowProcW(hwnd, WM_NCMOUSELEAVE, 0, 0);
            }
            return 0;
        }
        default:
            break;
    }
    return DefWindowProcW(hwnd, message, wParam, lParam);
}

Bar g_bars[] = {{L"menu-as-it-is", 0}, {L"menu-no-moves", 1}, {L"menu-told-to-forget", 2}};

void CreateBars() {
    WNDCLASSW cls{};
    cls.lpfnWndProc = BarProc;
    cls.hInstance = GetModuleHandleW(nullptr);
    cls.lpszClassName = L"TouchProbe.Bar";
    cls.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    cls.hbrBackground = reinterpret_cast<HBRUSH>(COLOR_WINDOW + 1);
    RegisterClassW(&cls);
    int index = 0;
    for (Bar& bar : g_bars) {
        const HMENU menu = CreateMenu();
        for (const wchar_t* title : {L"Alpha", L"Beta", L"Gamma"}) {
            const HMENU popup = CreatePopupMenu();
            AppendMenuW(popup, MF_STRING, 100, L"One");
            AppendMenuW(popup, MF_STRING, 101, L"Two");
            AppendMenuW(menu, MF_POPUP, reinterpret_cast<UINT_PTR>(popup), title);
        }
        bar.hwnd = CreateWindowExW(WS_EX_TOPMOST, cls.lpszClassName, bar.name,
                                   WS_OVERLAPPEDWINDOW | WS_VISIBLE, 150 + index * 640, 200, 600,
                                   400, nullptr, menu, cls.hInstance, nullptr);
        SetWindowLongPtrW(bar.hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(&bar));
        ++index;
    }
}

void ProbeBars() {
    for (const Bar& bar : g_bars) {
        const std::string name = Narrow(bar.name);
        const HMENU menu = GetMenu(bar.hwnd);
        RECT title{};
        GetMenuItemRect(bar.hwnd, menu, 1, &title);
        RECT strip{};
        GetMenuItemRect(bar.hwnd, menu, 0, &strip);
        RECT last{};
        GetMenuItemRect(bar.hwnd, menu, 2, &last);
        strip.right = last.right;
        const POINT at = CenterOf(title);
        Log("==== {}: the second title is {}; {}", name, RectText(title), At(at));
        const unsigned long long rest = Look(strip);

        Log("---- a tap on the title, and the menu closed again with WM_CANCELMODE");
        Tap(at);
        Sleep(800);
        Log("a menu is {}", FindWindowW(L"#32768", nullptr) ? "open" : "not open");
        SendMessageTimeoutW(bar.hwnd, WM_CANCELMODE, 0, 0, SMTO_ABORTIFHUNG, 2000, nullptr);
        Sleep(900);
        Log("{}: the titles look {} 0.9 s after the menu closed", name,
            Look(strip) == rest ? "as at rest" : "DIFFERENT");
        Shot((name + "-1-closed-by-the-program").c_str());

        Log("---- a tap on the title, and a second tap on it, which closes the menu");
        Tap(at);
        Sleep(800);
        Tap(at);
        Sleep(900);
        Log("a menu is {}", FindWindowW(L"#32768", nullptr) ? "open" : "not open");
        Log("{}: the titles look {} 0.9 s after the second tap", name,
            Look(strip) == rest ? "as at rest" : "DIFFERENT");
        Shot((name + "-2-closed-by-a-tap").c_str());

        Log("---- the mouse moves away and back to the title");
        SetCursorPos(at.x + 200, at.y + 200);
        mouse_event(MOUSEEVENTF_MOVE, 1, 1, 0, 0);
        Sleep(500);
        Log("{}: with the mouse away the titles look {}", name,
            Look(strip) == rest ? "as at rest" : "DIFFERENT");
        SetCursorPos(at.x, at.y);
        mouse_event(MOUSEEVENTF_MOVE, 1, 0, 0, 0);
        Sleep(500);
        Log("{}: with the mouse on the title the titles look {}", name,
            Look(strip) == rest ? "as at rest" : "different");
        SetCursorPos(at.x + 200, at.y + 200);
        mouse_event(MOUSEEVENTF_MOVE, 1, 1, 0, 0);
        Sleep(500);
    }
}

// ---------------------------------------------------------------- Polar Pins itself

// From the sources of the program, as the smoke tests take them: the probe posts to the
// program what a click there would. Of the main window: wParam a command, lParam a photo.
constexpr UINT kDeferredCommand = polarpins::app::kDeferredCommandMessage;
constexpr WPARAM kCommandCrop = polarpins::ui::CommandId(polarpins::ui::Command::Crop);
constexpr WPARAM kCommandOptions = polarpins::ui::CommandId(polarpins::ui::Command::Options);
constexpr WPARAM kCommandHelp = polarpins::ui::CommandId(polarpins::ui::Command::Help);
constexpr WPARAM kCropZoomFit = polarpins::ui::CropBoardWindow::kCmdZoomFit;

DWORD g_program = 0;

struct Found {
    DWORD process;
    const wchar_t* cls;
    std::vector<HWND> windows;
};

// The visible top-level windows of the program with this class, from the highest one down.
std::vector<HWND> TopWindows(const wchar_t* cls) {
    Found found{g_program, cls, {}};
    EnumWindows(
        [](HWND window, LPARAM lParam) -> BOOL {
            Found& found = *reinterpret_cast<Found*>(lParam);
            DWORD process = 0;
            GetWindowThreadProcessId(window, &process);
            wchar_t name[128]{};
            GetClassNameW(window, name, 128);
            if (process == found.process && IsWindowVisible(window) &&
                (!found.cls || lstrcmpW(name, found.cls) == 0)) {
                found.windows.push_back(window);
            }
            return TRUE;
        },
        reinterpret_cast<LPARAM>(&found));
    return found.windows;
}

std::vector<HWND> Children(HWND parent, const wchar_t* cls) {
    Found found{0, cls, {}};
    EnumChildWindows(
        parent,
        [](HWND window, LPARAM lParam) -> BOOL {
            Found& found = *reinterpret_cast<Found*>(lParam);
            wchar_t name[128]{};
            GetClassNameW(window, name, 128);
            if (IsWindowVisible(window) && (!found.cls || lstrcmpW(name, found.cls) == 0)) {
                found.windows.push_back(window);
            }
            return TRUE;
        },
        reinterpret_cast<LPARAM>(&found));
    return found.windows;
}

template <class Condition>
bool WaitFor(Condition condition, int ms) {
    for (int passed = 0; passed < ms; passed += 100) {
        if (condition()) {
            return true;
        }
        Sleep(100);
    }
    return condition();
}

// A picture of the screen at half its size, as a file of the results.
void Shot(const char* name) {
    const int width = GetSystemMetrics(SM_CXSCREEN);
    const int height = GetSystemMetrics(SM_CYSCREEN);
    const int w = width / 2;
    const int h = height / 2;
    const HDC screen = GetDC(nullptr);
    const HDC memory = CreateCompatibleDC(screen);
    BITMAPINFO info{};
    info.bmiHeader = {sizeof(BITMAPINFOHEADER), w, h, 1, 32, BI_RGB};
    void* bits = nullptr;
    const HBITMAP bitmap = CreateDIBSection(screen, &info, DIB_RGB_COLORS, &bits, nullptr, 0);
    const HGDIOBJ before = SelectObject(memory, bitmap);
    SetStretchBltMode(memory, HALFTONE);
    StretchBlt(memory, 0, 0, w, h, screen, 0, 0, width, height, SRCCOPY);
    GdiFlush();
    BITMAPFILEHEADER file{};
    file.bfType = 0x4D42;
    file.bfOffBits = sizeof(BITMAPFILEHEADER) + sizeof(BITMAPINFOHEADER);
    file.bfSize = file.bfOffBits + static_cast<DWORD>(w) * static_cast<DWORD>(h) * 4;
    FILE* out = nullptr;
    if (_wfopen_s(&out, (g_out / (std::string(name) + ".bmp")).c_str(), L"wb") == 0 && out) {
        std::fwrite(&file, sizeof(file), 1, out);
        std::fwrite(&info.bmiHeader, sizeof(BITMAPINFOHEADER), 1, out);
        std::fwrite(bits, 1, static_cast<size_t>(w) * static_cast<size_t>(h) * 4, out);
        std::fclose(out);
    }
    SelectObject(memory, before);
    DeleteObject(bitmap);
    DeleteDC(memory);
    ReleaseDC(nullptr, screen);
    Log("picture of the screen: {}.bmp", name);
}

// A number for what a part of the screen shows.
unsigned long long Look(const RECT& area) {
    const int w = area.right - area.left;
    const int h = area.bottom - area.top;
    const HDC screen = GetDC(nullptr);
    const HDC memory = CreateCompatibleDC(screen);
    BITMAPINFO info{};
    info.bmiHeader = {sizeof(BITMAPINFOHEADER), w, -h, 1, 32, BI_RGB};
    void* bits = nullptr;
    const HBITMAP bitmap = CreateDIBSection(screen, &info, DIB_RGB_COLORS, &bits, nullptr, 0);
    const HGDIOBJ before = SelectObject(memory, bitmap);
    BitBlt(memory, 0, 0, w, h, screen, area.left, area.top, SRCCOPY);
    GdiFlush();
    unsigned long long hash = 1469598103934665603ull;
    const auto* bytes = static_cast<const unsigned char*>(bits);
    for (size_t i = 0; i < static_cast<size_t>(w) * static_cast<size_t>(h) * 4; ++i) {
        hash = (hash ^ bytes[i]) * 1099511628211ull;
    }
    SelectObject(memory, before);
    DeleteObject(bitmap);
    DeleteDC(memory);
    ReleaseDC(nullptr, screen);
    return hash;
}

std::filesystem::path g_profile;

void KeepList(const char* name) {
    Sleep(1200);  // the program saves 0.4 s after a change
    std::error_code error;
    std::filesystem::copy_file(g_profile / L"photos.ini",
                               g_out / (std::string("photos-") + name + ".ini"),
                               std::filesystem::copy_options::overwrite_existing, error);
    Log("list of the photos kept as photos-{}.ini{}", name,
        error ? " FAILED: " + error.message() : "");
}

HWND MenuOfTheProgram() {
    for (HWND menu = FindWindowExW(nullptr, nullptr, L"#32768", nullptr); menu;
         menu = FindWindowExW(nullptr, menu, L"#32768", nullptr)) {
        DWORD process = 0;
        GetWindowThreadProcessId(menu, &process);
        if (process == g_program && IsWindowVisible(menu)) {
            return menu;
        }
    }
    return nullptr;
}

void CloseMenu(HWND owner) {
    const HWND main = FindWindowW(L"PolarPins.Main", nullptr);
    SendMessageTimeoutW(owner, WM_CANCELMODE, 0, 0, SMTO_ABORTIFHUNG, 2000, nullptr);
    SendMessageTimeoutW(main, WM_CANCELMODE, 0, 0, SMTO_ABORTIFHUNG, 2000, nullptr);
    Sleep(400);
    Log("after WM_CANCELMODE a menu is {}", MenuOfTheProgram() ? "STILL open" : "closed");
}

std::string Bars(HWND window) {
    const LONG_PTR style = GetWindowLongPtrW(window, GWL_STYLE);
    SCROLLINFO h{sizeof(h), SIF_ALL};
    SCROLLINFO v{sizeof(v), SIF_ALL};
    GetScrollInfo(window, SB_HORZ, &h);
    GetScrollInfo(window, SB_VERT, &v);
    return std::format(
        "horizontal {} (range {}, page {}, position {}), vertical {} (range {}, page {}, "
        "position {})",
        (style & WS_HSCROLL) ? "bar" : "no bar", h.nMax, h.nPage, h.nPos,
        (style & WS_VSCROLL) ? "bar" : "no bar", v.nMax, v.nPage, v.nPos);
}

void ProbePhotos() {
    std::vector<HWND> photos = TopWindows(L"PolarPins.Photo");
    Log("==== photos on the desktop: {} windows", photos.size());
    for (const HWND photo : photos) {
        Log("photo window {:#x} {}", reinterpret_cast<uintptr_t>(photo), RectText(RectOf(photo)));
    }
    if (photos.empty()) {
        return;
    }
    const HWND top = photos.front();
    KeepList("1-start");
    Shot("1-start");

    RECT rect = RectOf(top);
    POINT center = CenterOf(rect);
    Log("---- one finger drags the top photo by (-260,-160); {}; the window is {}", At(center),
        WindowFromPoint(center) == top ? "the photo" : "NOT the photo");
    Drag(center, {center.x - 260, center.y - 160}, 500);
    Sleep(600);
    Log("the photo is now {}", RectText(RectOf(top)));
    KeepList("2-dragged");

    rect = RectOf(top);
    center = CenterOf(rect);
    const int reach = static_cast<int>((std::min)(rect.right - rect.left, rect.bottom - rect.top));
    Log("---- two fingers spread on the photo, from {} to {} px apart; {} and {}", reach / 4,
        reach * 3 / 4, At({center.x - reach / 8, center.y}), At({center.x + reach / 8, center.y}));
    Pinch(center, reach / 8, reach * 3 / 8);
    Sleep(600);
    Log("the photo is now {}", RectText(RectOf(top)));
    KeepList("3-spread");
    Shot("3-spread");

    rect = RectOf(top);
    center = CenterOf(rect);
    Log("---- two fingers turned by 45 degrees on the photo, {} px apart; {}", reach / 2,
        At(center));
    Twist(center, reach / 4, 45);
    Sleep(600);
    Log("the photo is now {}", RectText(RectOf(top)));
    KeepList("4-turned");
    Shot("4-turned");

    rect = RectOf(top);
    center = CenterOf(rect);
    Log("---- two fingers 120 px apart pinch to 80 px, turn by -30 degrees and move by (150,100); "
        "{}",
        At(center));
    TwoFingers(
        [=](double part) {
            const double angle = -30.0 * part * 3.14159265358979 / 180.0;
            const double half = 60.0 - 20.0 * part;
            const int x = center.x + static_cast<int>(150 * part);
            const int y = center.y + static_cast<int>(100 * part);
            const int dx = static_cast<int>(std::lround(half * std::cos(angle)));
            const int dy = static_cast<int>(std::lround(half * std::sin(angle)));
            return std::pair{POINT{x - dx, y - dy}, POINT{x + dx, y + dy}};
        },
        800);
    Sleep(600);
    Log("the photo is now {}", RectText(RectOf(top)));
    KeepList("4b-pinched-turned-moved");
    Shot("4b-pinched-turned-moved");

    rect = RectOf(top);
    center = CenterOf(rect);
    Log("---- one finger drags the photo by (60,-40) after all that; {}", At(center));
    Drag(center, {center.x + 60, center.y - 40}, 400);
    Sleep(600);
    Log("the photo is now {}", RectText(RectOf(top)));
    KeepList("4c-dragged-again");

    rect = RectOf(top);
    center = CenterOf(rect);
    Log("---- a finger held on the photo for 1.6 s; {}", At(center));
    Hold(center, 1600);
    Sleep(800);
    const HWND menu = MenuOfTheProgram();
    Log("a menu of the program is {}", menu ? "open" : "not open");
    if (menu) {
        Shot("5-photo-menu");
        CloseMenu(GetWindow(menu, GW_OWNER));
    }
}

void ProbeToolbar(HWND window, const char* what) {
    const std::vector<HWND> bars = Children(window, L"ToolbarWindow32");
    Log("==== {}: {} toolbars", what, bars.size());
    for (const HWND bar : bars) {
        const RECT rect = RectOf(bar);
        const LRESULT size = SendMessageW(bar, TB_GETBUTTONSIZE, 0, 0);
        const int count = static_cast<int>(SendMessageW(bar, TB_BUTTONCOUNT, 0, 0));
        const POINT at{rect.left + LOWORD(size) / 2 + 6, (rect.top + rect.bottom) / 2};
        Log("toolbar {} with {} buttons of {}x{}; hot button before: {}", RectText(rect), count,
            LOWORD(size), HIWORD(size), static_cast<int>(SendMessageW(bar, TB_GETHOTITEM, 0, 0)));
        Log("---- a finger held on its first button for 1.6 s; {}", At(at));
        Hold(at, 1600);
        Sleep(900);
        const HWND menu = MenuOfTheProgram();
        POINT cursor{};
        GetCursorPos(&cursor);
        Log("0.9 s after the finger left: a menu of the program is {}; hot button {}; pointer of "
            "the "
            "mouse at ({},{})",
            menu ? "OPEN" : "not open", static_cast<int>(SendMessageW(bar, TB_GETHOTITEM, 0, 0)),
            cursor.x, cursor.y);
        if (menu) {
            Shot(what);
            CloseMenu(window);
            Sleep(300);
            Log("with the menu closed: hot button {}",
                static_cast<int>(SendMessageW(bar, TB_GETHOTITEM, 0, 0)));
        }
        break;  // the first toolbar is enough
    }
}

void ProbeSettings(HWND main) {
    const std::vector<HWND> before = TopWindows(nullptr);
    PostMessageW(main, kDeferredCommand, kCommandOptions, 0);
    HWND settings = nullptr;
    WaitFor(
        [&] {
            for (const HWND window : TopWindows(L"PolarPins.Dialog")) {
                if (std::find(before.begin(), before.end(), window) == before.end()) {
                    settings = window;
                    return true;
                }
            }
            return false;
        },
        8000);
    Log("==== the Settings window: {} \"{}\" {}", settings ? "open" : "NOT found",
        settings ? TitleOf(settings) : "", settings ? RectText(RectOf(settings)) : "");
    if (!settings) {
        return;
    }
    Sleep(800);
    Shot("6-settings");
    int tried = 0;
    for (const HWND control : Children(settings, L"Button")) {
        const LONG_PTR style = GetWindowLongPtrW(control, GWL_STYLE);
        const RECT rect = RectOf(control);
        if (rect.right - rect.left < 20 || tried >= 3) {
            continue;
        }
        ++tried;
        const POINT at = CenterOf(rect);
        Log("---- a finger held for 1.6 s on the button \"{}\" (style {:#x}) {}; {}",
            TitleOf(control), static_cast<unsigned long long>(style), RectText(rect), At(at));
        const auto hot = [control] {
            return std::format("marked by the program: {}, hot for the button itself: {}",
                               GetPropW(control, L"PolarPins.Hovered") != nullptr,
                               (SendMessageW(control, BM_GETSTATE, 0, 0) & BST_HOT) != 0);
        };
        Log("before: {}", hot());
        Hold(at, 1600);
        Sleep(1000);
        POINT cursor{};
        GetCursorPos(&cursor);
        Log("1 s after the finger left: {}; pointer of the mouse at ({},{}); a menu is {}", hot(),
            cursor.x, cursor.y, MenuOfTheProgram() ? "open" : "not open");
        if (tried == 1) {
            Shot("7-settings-after-a-held-finger");
        }
    }
    PostMessageW(settings, WM_CLOSE, 0, 0);
    Sleep(800);
}

void ProbeCropBoard(HWND main) {
    PostMessageW(main, kDeferredCommand, kCommandCrop, 1);
    HWND board = nullptr;
    HWND canvas = nullptr;
    WaitFor(
        [&] {
            for (const HWND window : TopWindows(nullptr)) {
                const std::vector<HWND> canvases = Children(window, L"PolarPins.CropCanvas");
                if (!canvases.empty()) {
                    board = window;
                    canvas = canvases.front();
                    return true;
                }
            }
            return false;
        },
        8000);
    Log("==== the Crop Board: {} \"{}\"", board ? "open" : "NOT found",
        board ? TitleOf(board) : "");
    if (!board) {
        return;
    }
    Sleep(1500);
    Shot("8-crop-board");
    ProbeToolbar(board, "9-crop-board-toolbar");

    for (const HWND bar : Children(board, L"ToolbarWindow32")) {
        const RECT rect = RectOf(bar);
        const int dpi = static_cast<int>(GetDpiForWindow(bar));
        const POINT at{rect.left + MulDiv(278, dpi, 96), (rect.top + rect.bottom) / 2};
        Log("---- a tap on a button in the middle of the toolbar; {}", At(at));
        Tap(at);
        Sleep(1000);
        Log("1 s after the tap: hot button {}",
            static_cast<int>(SendMessageW(bar, TB_GETHOTITEM, 0, 0)));
        Shot("9a-crop-board-after-a-tap-on-the-toolbar");
        break;
    }
    {
        const RECT frame = RectOf(board);
        const int dpi = static_cast<int>(GetDpiForWindow(board));
        const POINT at{frame.left + MulDiv(140, dpi, 96), frame.top + MulDiv(44, dpi, 96)};
        Log("---- a tap on a title of the menu bar; {}", At(at));
        Tap(at);
        Sleep(900);
        const HWND menu = MenuOfTheProgram();
        Log("a menu of the program is {}", menu ? "open" : "not open");
        if (menu) {
            CloseMenu(board);
        }
        Sleep(600);
        Shot("9d-crop-board-menu-bar-after-a-tap");
    }

    for (const HWND strip : Children(board, L"PolarPins.StatusStrip")) {
        const RECT bar = RectOf(strip);
        const POINT at{bar.left + 40, (bar.top + bar.bottom) / 2};
        Log("---- a finger held on the status bar for 1.6 s; {}", At(at));
        Hold(at, 1600);
        Sleep(900);
        const HWND menu = MenuOfTheProgram();
        Log("a menu of the program is {}", menu ? "OPEN" : "not open");
        if (menu) {
            Shot("9b-crop-board-status-bar");
            CloseMenu(board);
        }
    }
    {
        const RECT frame = RectOf(board);
        const POINT at{(frame.left + frame.right) / 2, frame.top + 20};
        Log("---- a finger held on the title bar for 1.6 s; {}", At(at));
        Hold(at, 1600);
        Sleep(900);
        const HWND menu = MenuOfTheProgram();
        Log("a menu of the program is {}", menu ? "open" : "not open");
        Shot("9c-crop-board-title-bar");
        if (menu) {
            CloseMenu(board);
        }
    }

    RECT rect = RectOf(canvas);
    const POINT center = CenterOf(rect);
    Log("canvas {}; {}", RectText(rect), Bars(canvas));

    Log("---- one finger dragged by (120,90) on the canvas while the picture fits; {}", At(center));
    unsigned long long look = Look(rect);
    Drag({center.x - 60, center.y - 45}, {center.x + 60, center.y + 45}, 500);
    Sleep(600);
    Log("after it: {}; the canvas looks {}", Bars(canvas),
        Look(rect) == look ? "the same" : "different");
    Shot("10-crop-board-after-a-drag");

    Log("---- two fingers spread on the canvas from 100 to 400 px apart (the wheel zooms)");
    Pinch(center, 50, 200);
    Sleep(800);
    Log("after it: {}", Bars(canvas));
    Shot("11-crop-board-after-a-spread");

    Log("---- one finger dragged by (-150,-110) on the canvas, which may have scroll bars now");
    look = Look(rect);
    Drag({center.x + 60, center.y + 45}, {center.x - 90, center.y - 65}, 500);
    Sleep(600);
    Log("after it: {}; the canvas looks {}", Bars(canvas),
        Look(rect) == look ? "the same" : "different");
    Shot("12-crop-board-after-a-drag-with-bars");

    Log("---- two fingers dragged by (0,-150) on the canvas");
    PanWithTwo(center, 60, 0, -150);
    Sleep(600);
    Log("after it: {}", Bars(canvas));

    Log("---- two fingers pinch on the canvas from 400 to 150 px apart");
    Pinch(center, 200, 75);
    Sleep(800);
    Log("after it: {}", Bars(canvas));
    Shot("13-crop-board-after-a-pinch");

    Log("---- the picture is set to fit again, and two fingers spread while their middle moves by "
        "(80,60)");
    SendMessageTimeoutW(board, WM_COMMAND, kCropZoomFit, 0, SMTO_ABORTIFHUNG, 2000, nullptr);
    Sleep(500);
    Log("before: {}", Bars(canvas));
    TwoFingers(
        [=](double part) {
            const int half = static_cast<int>(50 + 150 * part);
            const int x = center.x + static_cast<int>(80 * part);
            const int y = center.y + static_cast<int>(60 * part);
            return std::pair{POINT{x - half, y}, POINT{x + half, y}};
        },
        700);
    Sleep(800);
    Log("after it: {}", Bars(canvas));
    Shot("13b-crop-board-spread-and-moved");
}

void ProbeHelp(HWND main) {
    PostMessageW(main, kDeferredCommand, kCommandHelp, 0);
    HWND pane = nullptr;
    WaitFor(
        [&] {
            for (const HWND window : TopWindows(nullptr)) {
                const std::vector<HWND> panes = Children(window, L"PolarPins.HelpPane");
                if (!panes.empty()) {
                    pane = panes.front();
                    return true;
                }
            }
            return false;
        },
        10000);
    Log("==== the help: its pane is {}", pane ? "there" : "NOT found");
    if (!pane) {
        return;
    }
    Sleep(1500);
    SetForegroundWindow(GetAncestor(pane, GA_ROOT));
    Sleep(500);
    const RECT rect = RectOf(pane);
    const POINT center = CenterOf(rect);
    Log("pane {}; {}", RectText(rect), At(center));
    unsigned long long look = Look(rect);
    Log("---- one finger dragged up by 300 px on the page");
    Drag({center.x, center.y + 150}, {center.x, center.y - 150}, 500);
    Sleep(900);
    Log("the page looks {}", Look(rect) == look ? "the SAME" : "different");
    look = Look(rect);
    Log("---- two fingers dragged up by 300 px on the page");
    PanWithTwo({center.x, center.y + 150}, 60, 0, -300);
    Sleep(900);
    Log("the page looks {}", Look(rect) == look ? "the SAME" : "different");
    Shot("14-help-after-two-drags");
}

// ---------------------------------------------------------------- what a message of a finger knows

// A window of the probe that writes down, for the messages of two fingers, what
// GetPointerFrameInfo tells with each: whether the message of one finger knows where the other
// is at the same moment, and how exactly.
int g_framesLogged = 0;

LRESULT CALLBACK FramesProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam) {
    switch (message) {
        case WM_GESTURENOTIFY: {
            GESTURECONFIG none{0, 0, GC_ALLGESTURES};
            SetGestureConfig(hwnd, 0, 1, &none, sizeof(GESTURECONFIG));
            break;
        }
        case WM_POINTERDOWN:
        case WM_POINTERUPDATE:
        case WM_POINTERUP: {
            if (g_framesLogged >= 40) {
                break;
            }
            ++g_framesLogged;
            const UINT32 id = GET_POINTERID_WPARAM(wParam);
            POINTER_INFO frame[16]{};
            UINT32 count = 16;
            const BOOL got = GetPointerFrameInfo(id, &count, frame);
            std::string all;
            for (UINT32 i = 0; got && i < count && i < 16; ++i) {
                RECT units{};
                RECT pixels{};
                const BOOL rects = GetPointerDeviceRects(frame[i].sourceDevice, &units, &pixels);
                double x = 0;
                double y = 0;
                if (rects && units.right > units.left && units.bottom > units.top) {
                    x = pixels.left +
                        (static_cast<double>(frame[i].ptHimetricLocation.x) - units.left) *
                            (pixels.right - pixels.left) / (units.right - units.left);
                    y = pixels.top +
                        (static_cast<double>(frame[i].ptHimetricLocation.y) - units.top) *
                            (pixels.bottom - pixels.top) / (units.bottom - units.top);
                }
                all += std::format(
                    " [id {} frame {} flags {:#x} pixel ({},{}) raw ({},{}) himetric ({},{}) "
                    "device {:#x} rects {} "
                    "units {} pixels {} exact ({:.2f},{:.2f})]",
                    frame[i].pointerId, frame[i].frameId,
                    static_cast<unsigned>(frame[i].pointerFlags), frame[i].ptPixelLocation.x,
                    frame[i].ptPixelLocation.y, frame[i].ptPixelLocationRaw.x,
                    frame[i].ptPixelLocationRaw.y, frame[i].ptHimetricLocation.x,
                    frame[i].ptHimetricLocation.y,
                    reinterpret_cast<uintptr_t>(frame[i].sourceDevice), rects, RectText(units),
                    RectText(pixels), x, y);
            }
            Log("frames: {} of id {} at ({},{}); frame info {}, {} pointers:{}",
                message == WM_POINTERDOWN ? "DOWN"
                : message == WM_POINTERUP ? "UP"
                                          : "UPDATE",
                id, GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam), got, got ? count : 0, all);
            break;
        }
        case WM_LBUTTONDOWN:
        case WM_LBUTTONUP:
        case WM_MOUSEMOVE: {
            static int moves = 0;
            if (message == WM_MOUSEMOVE && ++moves > 6) {
                break;
            }
            if (message == WM_LBUTTONDOWN) {
                moves = 0;
            }
            POINT at{GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam)};
            ClientToScreen(hwnd, &at);
            POINT cursor{};
            GetCursorPos(&cursor);
            Log("frames: {} at ({},{}) on the screen, keys {:#x}, the pointer is at ({},{}), extra "
                "{:#x}",
                message == WM_LBUTTONDOWN ? "LBUTTONDOWN"
                : message == WM_LBUTTONUP ? "LBUTTONUP"
                                          : "MOUSEMOVE",
                at.x, at.y, static_cast<unsigned>(wParam), cursor.x, cursor.y,
                static_cast<unsigned long long>(GetMessageExtraInfo()));
            break;
        }
        default:
            break;
    }
    return DefWindowProcW(hwnd, message, wParam, lParam);
}

HWND g_frames = nullptr;

// On the thread that has the message loop.
void CreateFrames() {
    WNDCLASSW cls{};
    cls.lpfnWndProc = FramesProc;
    cls.hInstance = GetModuleHandleW(nullptr);
    cls.lpszClassName = L"TouchProbe.Frames";
    cls.hbrBackground = reinterpret_cast<HBRUSH>(COLOR_WINDOW + 1);
    cls.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    RegisterClassW(&cls);
    g_frames = CreateWindowExW(WS_EX_TOPMOST, cls.lpszClassName, L"frames", WS_POPUP | WS_VISIBLE,
                               200, 700, 700, 500, nullptr, nullptr, cls.hInstance, nullptr);
}

void ProbeFrames() {
    const RECT rect = RectOf(g_frames);
    const POINT center = CenterOf(rect);
    Log("==== what the messages of two fingers know of each other; {}", At(center));
    g_frameMs = 16;
    TwoFingers(
        [=](double part) {
            const int half = static_cast<int>(std::lround(60 + 50 * part));
            return std::pair{POINT{center.x - half, center.y},
                             POINT{center.x + half, center.y + static_cast<int>(20 * part)}};
        },
        300);
    Sleep(500);
    for (const int ms : {500, 150}) {
        g_framesLogged = 30;  // a few of the pointer's messages, and those of the mouse
        Log("==== one finger comes down at ({},{}) and goes by (120,80) in {} ms", center.x - 100,
            center.y - 60, ms);
        Drag({center.x - 100, center.y - 60}, {center.x + 20, center.y + 20}, ms);
        Sleep(500);
    }
    PostMessageW(g_frames, WM_CLOSE, 0, 0);
    Sleep(500);
}

// ---------------------------------------------------------------- how steadily a photo follows two
// fingers

struct Sample {
    double ms = 0;
    RECT rect{};
};

double NowMs() {
    LARGE_INTEGER now{};
    QueryPerformanceCounter(&now);
    return 1000.0 * static_cast<double>(now.QuadPart - g_start.QuadPart) /
           static_cast<double>(g_frequency.QuadPart);
}

// Writes down every place and size that a window has, while it lives.
class Watcher {
public:
    explicit Watcher(HWND window) : window_(window), thread_([this] { Run(); }) {}
    std::vector<Sample> Stop() {
        stop_ = true;
        thread_.join();
        return std::move(samples_);
    }

private:
    void Run() {
        RECT last = RectOf(window_);
        samples_.push_back({NowMs(), last});
        while (!stop_) {
            const RECT rect = RectOf(window_);
            if (!EqualRect(&rect, &last)) {
                samples_.push_back({NowMs(), rect});
                last = rect;
            }
            SwitchToThread();
        }
    }

    HWND window_;
    std::atomic<bool> stop_{false};
    std::vector<Sample> samples_;
    std::thread thread_;
};

// How often a row of numbers turns back, and between what it stays.
struct Course {
    int turns = 0;
    int low = 0;
    int high = 0;
    int back = 0;  // the sum of the steps against the way that the row goes as a whole
};

Course CourseOf(const std::vector<int>& values) {
    Course course{0, values.front(), values.front(), 0};
    const int whole = values.back() - values.front();
    int direction = 0;
    for (size_t i = 1; i < values.size(); ++i) {
        const int step = values[i] - values[i - 1];
        course.low = (std::min)(course.low, values[i]);
        course.high = (std::max)(course.high, values[i]);
        if (step == 0) {
            continue;
        }
        const int now = step > 0 ? 1 : -1;
        if (direction != 0 && now != direction) {
            ++course.turns;
        }
        direction = now;
        if ((whole >= 0 && step < 0) || (whole < 0 && step > 0)) {
            course.back += std::abs(step);
        }
    }
    return course;
}

std::string CourseText(const std::vector<int>& values) {
    const Course course = CourseOf(values);
    return std::format("{}->{} within {}..{}, turns back {} times, {} px in all", values.front(),
                       values.back(), course.low, course.high, course.turns, course.back);
}

void Steadiness(const std::string& name, const std::vector<Sample>& samples) {
    std::vector<int> x;
    std::vector<int> y;
    std::vector<int> width;
    std::vector<int> height;
    for (const Sample& sample : samples) {
        x.push_back(sample.rect.left + sample.rect.right);
        y.push_back(sample.rect.top + sample.rect.bottom);
        width.push_back(sample.rect.right - sample.rect.left);
        height.push_back(sample.rect.bottom - sample.rect.top);
    }
    Log("{}: the window was seen at {} places and sizes in {:.0f} ms", name, samples.size(),
        samples.back().ms - samples.front().ms);
    Log("    twice the middle, x: {}", CourseText(x));
    Log("    twice the middle, y: {}", CourseText(y));
    Log("    width: {}", CourseText(width));
    Log("    height: {}", CourseText(height));
    FILE* file = nullptr;
    _wfopen_s(&file,
              (g_out / (L"shake-" + std::wstring(name.begin(), name.end()) + L".csv")).c_str(),
              L"w");
    if (file) {
        std::fprintf(file, "ms,left,top,width,height\n");
        for (const Sample& sample : samples) {
            std::fprintf(file, "%.2f,%ld,%ld,%ld,%ld\n", sample.ms - samples.front().ms,
                         sample.rect.left, sample.rect.top, sample.rect.right - sample.rect.left,
                         sample.rect.bottom - sample.rect.top);
        }
        std::fclose(file);
    }
}

// What is in the way, or changed, around a gesture: menus, and where every photo is.
void Around(const char* when, HWND photo) {
    std::string menus;
    for (HWND menu = nullptr;
         (menu = FindWindowExW(nullptr, menu, L"#32768", nullptr)) != nullptr;) {
        if (IsWindowVisible(menu)) {
            DWORD process = 0;
            GetWindowThreadProcessId(menu, &process);
            menus += std::format(" menu of {} {}",
                                 process == g_program ? "the program" : "another program",
                                 RectText(RectOf(menu)));
        }
    }
    std::string photos;
    for (const HWND window : TopWindows(L"PolarPins.Photo")) {
        photos += std::format(" {}{}", window == photo ? "*" : "", RectText(RectOf(window)));
    }
    GUITHREADINFO gui{sizeof(gui)};
    GetGUIThreadInfo(GetWindowThreadProcessId(photo, nullptr), &gui);
    Log("    {}:{} capture {} flags {:#x}; photos from the top:{}", when,
        menus.empty() ? " no menu;" : menus, gui.hwndCapture ? ClassOf(gui.hwndCapture) : "none",
        gui.flags, photos);
}

template <class Places>
void Watched(HWND photo, const std::string& name, Places at, int ms) {
    const std::pair<POINT, POINT> first = at(0.0);
    Log("    fingers begin {} and {}", At(first.first), At(first.second));
    Around("before", photo);
    Watcher watcher(photo);
    Sleep(50);
    TwoFingers(at, ms);
    Sleep(400);
    Steadiness(name, watcher.Stop());
    Log("    the photo is now {}", RectText(RectOf(photo)));
    Around("after", photo);
    Shot(("shake-" + name).c_str());
}

void ProbeShake() {
    UINT32 devices = 0;
    GetPointerDevices(&devices, nullptr);
    std::vector<POINTER_DEVICE_INFO> infos(devices);
    if (devices && GetPointerDevices(&devices, infos.data())) {
        for (const POINTER_DEVICE_INFO& info : infos) {
            RECT units{};
            RECT pixels{};
            const BOOL known = GetPointerDeviceRects(info.device, &units, &pixels);
            Log("pointer device: type {}, contacts {}, rects {}: units {} over pixels {}",
                static_cast<int>(info.pointerDeviceType), info.maxActiveContacts, known,
                RectText(units), RectText(pixels));
        }
    } else {
        Log("no pointer devices are listed");
    }
    const std::vector<HWND> photos = TopWindows(L"PolarPins.Photo");
    if (photos.empty()) {
        return;
    }
    const HWND top = photos.front();
    timeBeginPeriod(1);
    const double pi = 3.14159265358979;
    for (const int frame : {16, 8, 4}) {
        g_frameMs = frame;
        const std::string every = std::format("-{}ms", frame);
        Log("==== two fingers on the top photo, a frame every {} ms; the photo is {}", frame,
            RectText(RectOf(top)));

        POINT center = CenterOf(RectOf(top));
        Log("---- two fingers 120 px apart spread to 170 px, around the middle of the window; {}; "
            "that is {}",
            At(center), WindowFromPoint(center) == top ? "the photo" : "NOT the photo");
        Watched(
            top, "spread" + every,
            [=](double part) {
                const int half = static_cast<int>(std::lround(60 + 25 * part));
                return std::pair{POINT{center.x - half, center.y},
                                 POINT{center.x + half, center.y}};
            },
            800);

        center = CenterOf(RectOf(top));
        Log("---- two fingers 160 px apart turn by 40 degrees, around the middle of the window");
        Watched(
            top, "turn" + every,
            [=](double part) {
                const double angle = 40.0 * part * pi / 180.0;
                const int dx = static_cast<int>(std::lround(80 * std::cos(angle)));
                const int dy = static_cast<int>(std::lround(80 * std::sin(angle)));
                return std::pair{POINT{center.x - dx, center.y - dy},
                                 POINT{center.x + dx, center.y + dy}};
            },
            800);

        center = CenterOf(RectOf(top));
        Log("---- two fingers 120 px apart move together by (240,140)");
        Watched(
            top, "move" + every,
            [=](double part) {
                const int x = center.x + static_cast<int>(std::lround(240 * part));
                const int y = center.y + static_cast<int>(std::lround(140 * part));
                return std::pair{POINT{x - 60, y}, POINT{x + 60, y}};
            },
            800);

        // Back to where and how it was.
        center = CenterOf(RectOf(top));
        Log("---- and back: move by (-240,-140), turn by -40 degrees, pinch from 170 px to 120 px");
        Watched(
            top, "move-back" + every,
            [=](double part) {
                const int x = center.x - static_cast<int>(std::lround(240 * part));
                const int y = center.y - static_cast<int>(std::lround(140 * part));
                return std::pair{POINT{x - 60, y}, POINT{x + 60, y}};
            },
            800);
        center = CenterOf(RectOf(top));
        Watched(
            top, "turn-back" + every,
            [=](double part) {
                const double angle = (40.0 - 40.0 * part) * pi / 180.0;
                const int dx = static_cast<int>(std::lround(80 * std::cos(angle)));
                const int dy = static_cast<int>(std::lround(80 * std::sin(angle)));
                return std::pair{POINT{center.x - dx, center.y - dy},
                                 POINT{center.x + dx, center.y + dy}};
            },
            800);
        center = CenterOf(RectOf(top));
        Watched(
            top, "pinch" + every,
            [=](double part) {
                const int half = static_cast<int>(std::lround(85 - 25 * part));
                return std::pair{POINT{center.x - half, center.y},
                                 POINT{center.x + half, center.y}};
            },
            800);
    }
    timeEndPeriod(1);
    Shot("shake-end");
}

// A finger that comes down beside a handle of the selection on the Crop Board.
void ProbeHandles(HWND main) {
    PostMessageW(main, kDeferredCommand, kCommandCrop, 1);
    HWND board = nullptr;
    HWND canvas = nullptr;
    WaitFor(
        [&] {
            for (const HWND window : TopWindows(nullptr)) {
                const std::vector<HWND> canvases = Children(window, L"PolarPins.CropCanvas");
                if (!canvases.empty()) {
                    board = window;
                    canvas = canvases.front();
                    return true;
                }
            }
            return false;
        },
        8000);
    Log("==== the Crop Board for its handles: {}", board ? "open" : "NOT found");
    if (!board) {
        return;
    }
    Sleep(1500);
    const RECT rect = RectOf(canvas);
    const POINT center = CenterOf(rect);
    const int dpi = static_cast<int>(GetDpiForWindow(canvas));
    Log("the board {}, its canvas {}, {} DPI", RectText(RectOf(board)), RectText(rect), dpi);

    const POINT from{center.x - 120, center.y - 90};
    const POINT to{center.x + 120, center.y + 90};
    Log("---- one finger selects from ({},{}) to ({},{})", from.x, from.y, to.x, to.y);
    Drag(from, to, 500);
    Sleep(600);
    Shot("handles-1-selected");

    const int beside = MulDiv(16, dpi, 96);
    POINT at{from.x + beside, from.y + beside};
    Log("---- a finger comes down {} px inside the top left corner, at ({},{}), and goes by "
        "(60,40)",
        beside, at.x, at.y);
    Drag(at, {at.x + 60, at.y + 40}, 500);
    Sleep(600);
    Shot("handles-2-inside-the-corner");

    at = {to.x + beside, to.y + beside};
    Log("---- a finger comes down {} px outside the bottom right corner, at ({},{}), and goes by "
        "(-60,-40)",
        beside, at.x, at.y);
    Drag(at, {at.x - 60, at.y - 40}, 500);
    Sleep(600);
    Shot("handles-3-outside-the-corner");

    at = {center.x + 30, center.y + 20};
    Log("---- a finger comes down in the middle of the selection, at ({},{}), and goes by (-50,30)",
        at.x, at.y);
    Drag(at, {at.x - 50, at.y + 30}, 500);
    Sleep(600);
    Shot("handles-4-the-middle");
}

// A finger that comes down beside the grip of a photo.
void ProbeGrip() {
    const std::vector<HWND> photos = TopWindows(L"PolarPins.Photo");
    if (photos.empty()) {
        return;
    }
    const HWND top = photos.front();
    RECT rect = RectOf(top);
    POINT center = CenterOf(rect);
    const int dpi = static_cast<int>(GetDpiForWindow(top));
    Log("==== the grip of the top photo; the photo is {}, {} DPI", RectText(rect), dpi);
    KeepList("grip-0-start");

    Log("---- two taps on the photo show its grip; {}", At(center));
    Tap(center);
    Sleep(120);
    Tap(center);
    Sleep(900);
    rect = RectOf(top);
    center = CenterOf(rect);
    Log("the photo is now {}", RectText(rect));
    Shot("grip-1-shown");

    // The grip bulges out of the right edge: where the window is hit farthest to the right.
    POINT bulge{0, 0};
    for (int y = center.y - 60; y <= center.y + 60; ++y) {
        for (int x = rect.right; x > center.x; --x) {
            if (WindowFromPoint({x, y}) == top) {
                if (x > bulge.x) {
                    bulge = {x, y};
                }
                break;
            }
        }
    }
    // Its rim and shadow reach about 4 logical pixels beyond the disc of 9.
    const POINT grip{bulge.x - MulDiv(13, dpi, 96), bulge.y};
    Log("the window is hit farthest to the right at ({},{}); the grip is taken to be at ({},{})",
        bulge.x, bulge.y, grip.x, grip.y);

    const int beside = MulDiv(15, dpi, 96);
    POINT at{grip.x - beside, grip.y};
    Log("---- a finger comes down {} px inside the grip, at ({},{}), and goes by (30,60); {}",
        beside, at.x, at.y, At(at));
    Drag(at, {at.x + 30, at.y + 60}, 600);
    Sleep(700);
    Log("the photo is now {}", RectText(RectOf(top)));
    KeepList("grip-2-from-beside");
    Shot("grip-2-from-beside");

    rect = RectOf(top);
    center = CenterOf(rect);
    Log("---- a finger comes down in the middle of the photo and goes by (-80,-50); {}",
        At(center));
    Drag(center, {center.x - 80, center.y - 50}, 500);
    Sleep(700);
    Log("the photo is now {}", RectText(RectOf(top)));
    KeepList("grip-3-moved");
    Shot("grip-3-moved");
}

bool g_gripOnly = false;

void ProbeProgram(const std::filesystem::path& folder, bool shake = false) {
    g_profile = folder / L"Data";
    std::wstring command =
        L"\"" + (folder / L"PolarPins.exe").wstring() + L"\" --language=english --no-sounds";
    STARTUPINFOW startup{sizeof(startup)};
    PROCESS_INFORMATION process{};
    if (!CreateProcessW(nullptr, command.data(), nullptr, nullptr, FALSE, 0, nullptr,
                        folder.c_str(), &startup, &process)) {
        Log("PolarPins.exe did not start: {}", GetLastError());
        Fail(kNoProgram);
        return;
    }
    g_program = process.dwProcessId;
    const bool ready = WaitFor([] { return TopWindows(L"PolarPins.Photo").size() >= 5; }, 30000);
    Log("==== Polar Pins started, process {}; five photos {}", g_program,
        ready ? "are there" : "did NOT come");
    if (!ready) {
        Fail(kNoPhotos);
    }
    Sleep(3000);
    const HWND main = FindWindowW(L"PolarPins.Main", nullptr);
    for (const HWND window : TopWindows(nullptr)) {
        const std::string cls = ClassOf(window);
        if (cls != "PolarPins.Photo") {
            Log("window {} \"{}\" {}", cls, TitleOf(window), RectText(RectOf(window)));
        }
    }

    if (shake && g_gripOnly) {
        ProbeGrip();
        TerminateProcess(process.hProcess, 0);
        CloseHandle(process.hThread);
        CloseHandle(process.hProcess);
        return;
    }
    if (shake) {
        ProbeShake();
        ProbeHandles(main);
        TerminateProcess(process.hProcess, 0);
        CloseHandle(process.hThread);
        CloseHandle(process.hProcess);
        return;
    }
    ProbePhotos();
    for (const HWND window : TopWindows(L"PolarPins.Sdi")) {
        if (Children(window, L"PolarPins.CropCanvas").empty()) {
            ProbeToolbar(window, "the Photo Manager");
            for (const HWND list : Children(window, L"SysListView32")) {
                const RECT rect = RectOf(list);
                const POINT at{rect.left + 70, rect.top + 70};
                Log("---- a tap on the first tile of the list; {}; hot tile before: {}", At(at),
                    static_cast<int>(SendMessageW(list, LVM_GETHOTITEM, 0, 0)));
                Tap(at);
                Sleep(1000);
                Log("1 s after the tap: hot tile {}, selected tiles {}",
                    static_cast<int>(SendMessageW(list, LVM_GETHOTITEM, 0, 0)),
                    static_cast<int>(SendMessageW(list, LVM_GETSELECTEDCOUNT, 0, 0)));
                Shot("5b-list-after-a-tap");
            }
        }
    }
    ProbeSettings(main);
    ProbeCropBoard(main);
    ProbeHelp(main);

    Shot("15-end");
    TerminateProcess(process.hProcess, 0);
    CloseHandle(process.hThread);
    CloseHandle(process.hProcess);
}

}  // namespace

int wmain(int argc, wchar_t** argv) {
    // Touches go to whatever is on the screen: never to the desktop of a person. Before
    // anything else, so that no file is written there either.
    if (!probe::InProbeSession()) {
        return probe::kNotInProbeSession;
    }
    const std::wstring mode = argc > 4 ? argv[4] : L"all";
    if (argc < 4 || (mode != L"all" && mode != L"menu" && mode != L"shake" && mode != L"grip")) {
        return 2;
    }
    const std::filesystem::path program = argv[1];
    g_out = argv[2];
    if (_wfopen_s(&g_log, argv[3], L"w") != 0 || !g_log) {
        return 2;
    }
    QueryPerformanceFrequency(&g_frequency);
    QueryPerformanceCounter(&g_start);
    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);

    Log("screen {}x{}, {} DPI, remote session {}, digitizer {:#x}, touches {}",
        GetSystemMetrics(SM_CXSCREEN), GetSystemMetrics(SM_CYSCREEN), GetDpiForSystem(),
        GetSystemMetrics(SM_REMOTESESSION), GetSystemMetrics(SM_DIGITIZER),
        GetSystemMetrics(SM_MAXIMUMTOUCHES));
    const BOOL initialized = InitializeTouchInjection(2, TOUCH_FEEDBACK_NONE);
    Log("InitializeTouchInjection: {}, error {}; digitizer now {:#x}, touches {}", initialized,
        initialized ? 0 : GetLastError(), GetSystemMetrics(SM_DIGITIZER),
        GetSystemMetrics(SM_MAXIMUMTOUCHES));
    Log("in the foreground: {} \"{}\"", ClassOf(GetForegroundWindow()),
        TitleOf(GetForegroundWindow()));
    if (!initialized) {
        std::fclose(g_log);
        return kNoTouches;
    }

    // The window of the script that started the probe would lie over the photos.
    EnumWindows(
        [](HWND window, LPARAM) -> BOOL {
            const std::string cls = ClassOf(window);
            if (IsWindowVisible(window) &&
                (cls == "ConsoleWindowClass" || cls == "CASCADIA_HOSTING_WINDOW_CLASS")) {
                ShowWindow(window, SW_MINIMIZE);
                Log("minimized a window of the class {}", cls);
            }
            return TRUE;
        },
        0);

    const DWORD mainThread = GetCurrentThreadId();
    if (mode == L"menu") {
        CreateBars();
        std::thread injector([&] {
            Sleep(1500);
            ProbeBars();
            PostThreadMessageW(mainThread, WM_QUIT, 0, 0);
        });
        MSG message{};
        while (GetMessageW(&message, nullptr, 0, 0) > 0) {
            TranslateMessage(&message);
            DispatchMessageW(&message);
        }
        injector.join();
        Log("the probe has ended");
        std::fclose(g_log);
        return g_result;
    }
    if (mode == L"grip") {
        g_gripOnly = true;
    }
    if (mode == L"shake" || g_gripOnly) {
        CreateFrames();
        std::thread injector([&] {
            Sleep(1500);
            // The Start menu may be open after the sign-in, over the place of the photos.
            for (int i = 0; i < 3 && ClassOf(GetForegroundWindow()) == "Windows.UI.Core.CoreWindow";
                 ++i) {
                INPUT keys[2]{};
                keys[0].type = INPUT_KEYBOARD;
                keys[0].ki.wVk = VK_ESCAPE;
                keys[1] = keys[0];
                keys[1].ki.dwFlags = KEYEVENTF_KEYUP;
                SendInput(2, keys, sizeof(INPUT));
                Sleep(1500);
                Log("sent Escape; in the foreground now: {} \"{}\"", ClassOf(GetForegroundWindow()),
                    TitleOf(GetForegroundWindow()));
            }
            ProbeFrames();
            ProbeProgram(program, true);
            PostThreadMessageW(mainThread, WM_QUIT, 0, 0);
        });
        MSG message{};
        while (GetMessageW(&message, nullptr, 0, 0) > 0) {
            TranslateMessage(&message);
            DispatchMessageW(&message);
        }
        injector.join();
        Log("the probe has ended");
        std::fclose(g_log);
        return g_result;
    }
    CreatePanes();
    std::thread injector([&] {
        Sleep(1500);
        Shot("0-panes");
        ProbePanes();
        for (const Pane& pane : g_panes) {
            PostMessageW(pane.hwnd, WM_CLOSE, 0, 0);
        }
        Sleep(1000);
        ProbeProgram(program);
        PostThreadMessageW(mainThread, WM_QUIT, 0, 0);
    });
    MSG message{};
    while (GetMessageW(&message, nullptr, 0, 0) > 0) {
        TranslateMessage(&message);
        DispatchMessageW(&message);
    }
    injector.join();
    Log("the probe has ended");
    std::fclose(g_log);
    return g_result;
}
