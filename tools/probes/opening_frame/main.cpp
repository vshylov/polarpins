// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

// A probe, not a part of the program: does the frame of a window that is placed first and
// shown then appear for a moment in another place, such as the top left corner of the screen?
// It keeps the pictures of the screen that Windows puts together while a window opens, as
// Desktop Duplication hands them over, and looks in each for pixels away from the window that
// differ from the first picture and from the last. It sends a key and clicks to the desktop
// that it runs on, and changes settings of the user. So it runs in Windows Sandbox, where
// tools\probe_in_sandbox.ps1 starts it, and does nothing anywhere else: see probe_session.hpp.
//
//     polarpins_probe_opening_frame FOLDER RESULTS LOG MODE
//                                   [ROUNDS [ANIMATIONS [LOAD [SECONDS [VARIANT...]]]]]
//
// FOLDER has PolarPins.exe as a portable copy, with a folder Data for its profile. RESULTS
// gets the pictures of the screen, and LOG every line. MODE:
//
// program   the Crop Board and the properties of a photo, opened ROUNDS times each (40 by
//           default) from the Photo Manager of the program. The photo is put near the top
//           left corner before, where the windows are before they are placed.
// variants  windows of the probe, placed and shown in the ways that the table of variants
//           below names, each ROUNDS times (60 by default), for no longer than SECONDS (280 by
//           default). LOAD is "busy" for a small window beside them that changes all the
//           time, or "idle". VARIANT names the ways to try, or none for all.
// messages  what a window of the probe hears while it is shown without its frame, six times.
//
// ANIMATIONS is "animate" or "still" for the animations of Windows turned on or off, and
// "as-is" for what the session has. Without the word it is "animate", and "still" for
// messages. An empty word is the same as none.
//
// A flash is a picture with more than 50 such pixels. The log says for each opening whether
// there was one, and whether its pixels begin within 60 pixels of the top left corner of the
// screen. That one is the flash that the question is about. The others are what else changes
// on a desktop for a moment: a photo that comes to the front when the properties of a photo
// open, in every opening, or the window of the way that flashes on purpose.
//
// The last lines of the log count, for each kind of window: the openings with a flash, those
// with one at the corner, those in which Windows had put together a picture that the probe
// did not see alone, where a flash of one picture can hide, and those that were not recorded
// and are not in the other counts, with how many of these had a flash at the corner all the
// same. With the animations a window comes in a dozen pictures or more, and an opening with
// fewer than ten of them was not recorded. Without the animations, and in the six ways that
// hide a window or make it transparent before it is seen, a window comes in one to ten
// pictures after the one from before it, and only an opening with none was not recorded. Nor
// was one during which the access to the screen was lost, or one of the probe's own windows
// before which no picture came of the screen without the window before it. The log ends with
// how many pictures there were, and how far apart they came with the animations. Nothing of
// this is in the log of messages.
//
// Kept are the first 16 pictures of the first opening of each kind that was recorded, every
// picture with a flash at the corner, up to 60, the first four with another flash in the
// first two openings of a kind that had one, and for the program the last picture of the
// first three openings.
//
// It ends with 0 if it could do its work, with 2 for a command line that it cannot read or a
// LOG that it cannot write, 4 if the program did not start, 5 if the five photos of a new
// profile did not come or their list could not be changed, 6 if no picture of the screen came,
// the pictures were not what the screen showed, were not those of Desktop Duplication or did
// not come every 15 ms, or no opening of a kind was recorded, 7 if the Photo Manager or a
// window that was asked for never came, and 9 outside that session.

#include <windows.h>

#include <commctrl.h>
#include <dwmapi.h>

#include <algorithm>
#include <climits>
#include <cstdio>
#include <cstdlib>
#include <cwchar>
#include <filesystem>
#include <format>
#include <fstream>
#include <functional>
#include <iterator>
#include <map>
#include <mutex>
#include <set>
#include <string>
#include <string_view>
#include <thread>
#include <vector>

#include "app/main_window_messages.hpp"
#include "opening.hpp"
#include "probe_session.hpp"
#include "ui/commands.hpp"

namespace {

using opening::Frame;
using opening::Log;
using opening::Now;
using opening::Text;

constexpr UINT kDeferredCommand = polarpins::app::kDeferredCommandMessage;
constexpr WORD kCommandPhotoManager =
    polarpins::ui::CommandId(polarpins::ui::Command::PhotoManager);
constexpr WORD kCommandCrop = polarpins::ui::CommandId(polarpins::ui::Command::Crop);
constexpr WORD kCommandProperties = polarpins::ui::CommandId(polarpins::ui::Command::Properties);

std::filesystem::path g_out;
opening::Recorder g_recorder;

struct Change {
    int count = 0;
    RECT box{INT_MAX, INT_MAX, INT_MIN, INT_MIN};
    void Add(int x, int y) {
        ++count;
        box.left = std::min<LONG>(box.left, x);
        box.top = std::min<LONG>(box.top, y);
        box.right = std::max<LONG>(box.right, x + 1);
        box.bottom = std::max<LONG>(box.bottom, y + 1);
    }
};

// Which pictures of flashes are kept. Every one at the top left corner, up to 60: those are
// what the question is about. Of the others, the first four of the first two openings of a
// kind that had any: the properties of a photo have one in every opening, and the way that
// flashes on purpose has three.
int g_keptAtCorner = 0;
std::map<std::string, int> g_keptElsewhere;
std::set<std::string> g_keptFromItsBeginning;  // the kinds of which 16 pictures are kept
bool g_animated = false;

struct Seen {
    bool recorded = true;  // whether the pictures say anything of this opening
    bool elsewhere = false;
    bool atCorner = false;  // the flash begins at the top left corner of the screen
    int missed = 0;         // pictures that were not seen alone
};

// A flash: pixels away from the window that differ both from the first frame and from the last.
Seen Tell(const std::string& kind, const std::string& name, const std::vector<Frame>& frames,
          const RECT& window, double shownAt, bool animated, bool stale = false) {
    const int width = g_recorder.width();
    const int height = g_recorder.height() - 70;  // without the taskbar
    RECT place = window;
    InflateRect(&place, 110, 110);  // with the shadow
    // Stale: the picture from before the window may still have the window before it.
    const opening::Pictures pictures =
        opening::Weigh(frames, animated, g_recorder.interrupted() || stale);
    Seen seen;
    seen.recorded = pictures.recorded;
    seen.missed = pictures.missed;
    std::string lines;
    // For each picture: 1 for a flash elsewhere, 2 for one at the corner.
    std::vector<int> flashes(frames.size());
    for (size_t index = 0; index < frames.size(); ++index) {
        const Frame& frame = frames[index];
        Change inside;
        Change flash;
        for (int y = 0; y < height; ++y) {
            const size_t row = static_cast<size_t>(y) * static_cast<size_t>(width);
            const uint32_t* now = frame.data() + row;
            const uint32_t* before = frames.front().data() + row;
            const uint32_t* after = frames.back().data() + row;
            if (memcmp(now, before, static_cast<size_t>(width) * 4) == 0) {
                continue;
            }
            for (int x = 0; x < width; ++x) {
                if (((now[x] ^ before[x]) & 0xFFFFFF) == 0 ||
                    (x > width - 120 && y > height - 120)) {
                    continue;
                }
                if (PtInRect(&place, POINT{x, y})) {
                    inside.Add(x, y);
                } else if (((now[x] ^ after[x]) & 0xFFFFFF) != 0) {
                    flash.Add(x, y);
                }
            }
        }
        if (inside.count || flash.count) {
            lines += std::format("    frame {:2} {:+7.1f} ms{}: in place {:7} {}", index,
                                 frame.at - shownAt,
                                 frame.missed > 0 ? std::format(" (missed {})", frame.missed) : "",
                                 inside.count, inside.count ? Text(inside.box) : "");
            if (flash.count > 50) {
                lines += std::format("  FLASH {:7} {}", flash.count, Text(flash.box));
                const bool atCorner = flash.box.left < 60 && flash.box.top < 60;
                flashes[index] = atCorner ? 2 : 1;
                seen.elsewhere = true;
                seen.atCorner = seen.atCorner || atCorner;
            }
            lines += "\n";
        }
    }
    // The first pictures of the first opening of its kind that was recorded.
    const bool save = seen.recorded && g_keptFromItsBeginning.insert(kind).second;
    const bool keepElsewhere = g_keptElsewhere[kind] < 2;
    int elsewhere = 0;
    for (size_t i = 0; i < frames.size(); ++i) {
        bool keep = save && i < 16;
        if (flashes[i] == 2 && g_keptAtCorner < 60) {
            ++g_keptAtCorner;
            keep = true;
        } else if (flashes[i] == 1 && keepElsewhere && elsewhere < 4) {
            ++elsewhere;
            keep = true;
        }
        if (keep) {
            opening::SavePng(
                frames[i], width, g_recorder.height(),
                g_out / std::format("{}-{:02}{}.png", name, i, flashes[i] ? "-flash" : ""));
        }
    }
    g_keptElsewhere[kind] += elsewhere > 0;
    Log(std::format("  {}: window {}, {} frames{}{}{}", name, Text(window), frames.size(),
                    seen.elsewhere ? "  <-- FLASH" : "",
                    seen.atCorner ? ", at the top left corner" : "",
                    seen.recorded ? "" : "  NOT RECORDED, and not counted"));
    opening::LogLines(lines);
    return seen;
}

void Pump(double milliseconds) {
    const double until = Now() + milliseconds;
    while (Now() < until) {
        MSG message;
        while (PeekMessageW(&message, nullptr, 0, 0, PM_REMOVE)) {
            TranslateMessage(&message);
            DispatchMessageW(&message);
        }
        MsgWaitForMultipleObjects(0, nullptr, FALSE, 5, QS_ALLINPUT);
    }
}

bool g_bare = false;
bool g_note = false;
double g_noteFrom = 0;

bool DrawnByDwm(HWND window) {
    BOOL enabled = FALSE;
    const HRESULT result =
        DwmGetWindowAttribute(window, DWMWA_NCRENDERING_ENABLED, &enabled, sizeof(enabled));
    return SUCCEEDED(result) && enabled;
}

void NoteMessage(HWND window, const char* where, UINT message, WPARAM wParam) {
    if (g_note) {
        Log(std::format("    {:+8.2f} ms {} {:04x} w={:x} drawn by dwm {}", Now() - g_noteFrom,
                        where, message, static_cast<unsigned long long>(wParam),
                        DrawnByDwm(window)));
    }
}

LRESULT CALLBACK Procedure(HWND window, UINT message, WPARAM wParam, LPARAM lParam) {
    NoteMessage(window, "message", message, wParam);
    if (g_bare && message == WM_NCPAINT) {
        return 0;
    }
    if (g_bare && message == WM_NCACTIVATE) {
        lParam = -1;
    }
    return DefWindowProcW(window, message, wParam, lParam);
}

constexpr UINT kMove = SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE;
constexpr UINT kSize = SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE;
constexpr UINT kPlace = SWP_NOZORDER | SWP_NOACTIVATE;

void RegisterProbeClass() {
    WNDCLASSEXW windowClass{sizeof(windowClass)};
    windowClass.lpfnWndProc = Procedure;
    windowClass.hInstance = GetModuleHandleW(nullptr);
    windowClass.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    windowClass.hbrBackground = reinterpret_cast<HBRUSH>(static_cast<INT_PTR>(COLOR_BTNFACE + 1));
    windowClass.lpszClassName = L"OpeningProbe";
    RegisterClassExW(&windowClass);
}

HWND Create(int x, int y, int width, int height) {
    return CreateWindowExW(WS_EX_APPWINDOW, L"OpeningProbe", L"Probe",
                           WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN, x, y, width, height, nullptr,
                           nullptr, GetModuleHandleW(nullptr), nullptr);
}

// What the openings of one kind came to.
struct Count {
    int shown = 0;  // openings whose pictures can be counted
    int found = 0;
    int atCorner = 0;
    int notRecorded = 0;
    int notRecordedAtCorner = 0;  // a flash that was seen all the same is told
    int withMissed = 0;

    void Add(const Seen& seen) {
        if (!seen.recorded) {
            ++notRecorded;
            notRecordedAtCorner += seen.atCorner;
            return;
        }
        ++shown;
        found += seen.elsewhere;
        atCorner += seen.atCorner;
        withMissed += seen.missed > 0;
    }

    // The line of the kind at the end of the log. None of them recorded is no answer.
    void Tell(const char* name) const {
        Log(std::format(
            "{:18} flashes in {} of {}, at the top left corner in {}; a picture was "
            "not seen alone in {} of them; not recorded {}, {} of them with a flash "
            "at the corner",
            name, found, shown, atCorner, withMissed, notRecorded, notRecordedAtCorner));
        if (shown == 0 && notRecorded > 0) {
            opening::Fail(opening::kNoPictures);
        }
    }
};

void Variants(int rounds, bool animated, bool busy, double limit,
              const std::vector<std::string>& names) {
    RegisterProbeClass();

    const int screenWidth = g_recorder.width();
    const int screenHeight = g_recorder.height();
    const int width = 700;
    const int height = 500;
    const int x = (screenWidth - width) / 2 + 250;
    const int y = (screenHeight - height) / 2;
    const POINT anchor{150, 150};  // the photo in the corner

    struct Variant {
        const char* name;
        std::function<HWND()> open;
        // The window is there at once, without the animation of Windows: it then comes in a
        // few pictures, also where all the others have a dozen.
        bool atOnce = false;
    };
    const auto asProgram = [&] {
        const HWND window = Create(0, 0, 1, 1);
        SetWindowPos(window, nullptr, anchor.x, anchor.y, 0, 0, kMove);
        SetWindowPos(window, nullptr, 0, 0, 640, 400, kSize);
        Pump(40);
        SetWindowPos(window, nullptr, 0, 0, width, height, kSize);
        return window;
    };
    const auto border = [](HWND window, COLORREF color) {
        DwmSetWindowAttribute(window, DWMWA_BORDER_COLOR, &color, sizeof(color));
    };
    const auto cloak = [](HWND window, BOOL cloaked) {
        DwmSetWindowAttribute(window, DWMWA_CLOAK, &cloaked, sizeof(cloaked));
    };
    const auto frame = [](HWND window, DWMNCRENDERINGPOLICY policy) {
        DwmSetWindowAttribute(window, DWMWA_NCRENDERING_POLICY, &policy, sizeof(policy));
    };
    const auto layered = [](HWND window, bool on) {
        const LONG_PTR style = GetWindowLongPtrW(window, GWL_EXSTYLE);
        SetWindowLongPtrW(
            window, GWL_EXSTYLE,
            on ? style | WS_EX_LAYERED : style & ~static_cast<LONG_PTR>(WS_EX_LAYERED));
    };
    const auto show = [&](HWND window) {
        SetWindowPos(window, nullptr, x, y, width, height, kPlace);
        ShowWindow(window, SW_SHOWNORMAL);
        SetForegroundWindow(window);
    };
    // The table of variants.
    std::vector<Variant> variants{
        // Placed while it is hidden and shown then, as the program did it before its windows
        // had ShowFramed.
        {"as-now",
         [&] {
             const HWND window = asProgram();
             show(window);
             return window;
         }},
        {"one-call",
         [&] {
             const HWND window = asProgram();
             SetWindowPos(window, nullptr, x, y, width, height, SWP_SHOWWINDOW);
             SetForegroundWindow(window);
             return window;
         }},
        {"created-in-place",
         [&] {
             const HWND window = Create(x, y, width, height);
             Pump(40);
             ShowWindow(window, SW_SHOWNORMAL);
             SetForegroundWindow(window);
             return window;
         }},
        {"cloaked",
         [&] {
             const HWND window = asProgram();
             cloak(window, TRUE);
             show(window);
             UpdateWindow(window);
             DwmFlush();
             cloak(window, FALSE);
             return window;
         },
         true},
        {"border-flush",
         [&] {
             const HWND window = asProgram();
             border(window, DWMWA_COLOR_NONE);
             show(window);
             DwmFlush();
             border(window, DWMWA_COLOR_DEFAULT);
             return window;
         }},
        {"border-later",
         [&] {
             const HWND window = asProgram();
             border(window, DWMWA_COLOR_NONE);
             show(window);
             Pump(70);
             border(window, DWMWA_COLOR_DEFAULT);
             return window;
         }},
        {"alpha",
         [&] {
             const HWND window = asProgram();
             layered(window, true);
             SetLayeredWindowAttributes(window, 0, 0, LWA_ALPHA);
             show(window);
             Pump(40);
             SetLayeredWindowAttributes(window, 0, 255, LWA_ALPHA);
             return window;
         },
         true},
        {"alpha-gone",
         [&] {
             const HWND window = asProgram();
             layered(window, true);
             SetLayeredWindowAttributes(window, 0, 0, LWA_ALPHA);
             show(window);
             Pump(40);
             SetLayeredWindowAttributes(window, 0, 255, LWA_ALPHA);
             Pump(60);
             layered(window, false);
             return window;
         },
         true},
        {"cloaked-later",
         [&] {
             const HWND window = asProgram();
             cloak(window, TRUE);
             show(window);
             Pump(40);
             cloak(window, FALSE);
             return window;
         },
         true},
        // Known to DWM at its place before it is shown.
        {"warmed",
         [&] {
             const HWND window = asProgram();
             SetWindowPos(window, nullptr, x, y, width, height, kPlace);
             cloak(window, TRUE);
             ShowWindow(window, SW_SHOWNOACTIVATE);
             Pump(40);
             ShowWindow(window, SW_HIDE);
             cloak(window, FALSE);
             show(window);
             return window;
         },
         true},
        {"no-frame",
         [&] {
             const HWND window = asProgram();
             frame(window, DWMNCRP_DISABLED);
             show(window);
             Pump(40);
             frame(window, DWMNCRP_USEWINDOWSTYLE);
             return window;
         }},
        {"no-frame-70",
         [&] {
             const HWND window = asProgram();
             frame(window, DWMNCRP_DISABLED);
             show(window);
             Pump(70);
             frame(window, DWMNCRP_USEWINDOWSTYLE);
             return window;
         }},
        {"warmed-gap",
         [&] {
             const HWND window = asProgram();
             SetWindowPos(window, nullptr, x, y, width, height, kPlace);
             cloak(window, TRUE);
             ShowWindow(window, SW_SHOWNOACTIVATE);
             UpdateWindow(window);
             Pump(40);
             ShowWindow(window, SW_HIDE);
             Pump(40);
             cloak(window, FALSE);
             show(window);
             return window;
         },
         true},
        {"quiet",
         [&] {
             const HWND window = asProgram();
             SetWindowPos(window, nullptr, x, y, width, height, kPlace);
             ShowWindow(window, SW_SHOWNOACTIVATE);
             return window;
         }},
        {"quiet-then",
         [&] {
             const HWND window = asProgram();
             SetWindowPos(window, nullptr, x, y, width, height, kPlace);
             ShowWindow(window, SW_SHOWNOACTIVATE);
             Pump(40);
             SetForegroundWindow(window);
             return window;
         }},
        {"active-first",
         [&] {
             const HWND window = asProgram();
             SetWindowPos(window, nullptr, x, y, width, height, kPlace);
             SetForegroundWindow(window);
             ShowWindow(window, SW_SHOWNA);
             return window;
         }},
        // As win::Window::ShowFramed of the program shows a window.
        {"no-frame-0",
         [&] {
             const HWND window = asProgram();
             frame(window, DWMNCRP_DISABLED);
             show(window);
             frame(window, DWMNCRP_USEWINDOWSTYLE);
             return window;
         }},
        {"no-frame-16",
         [&] {
             const HWND window = asProgram();
             frame(window, DWMNCRP_DISABLED);
             show(window);
             Pump(16);
             frame(window, DWMNCRP_USEWINDOWSTYLE);
             return window;
         }},
        // The frame neither drawn by DWM nor painted by the window, for long enough to see it.
        {"bare",
         [&] {
             const HWND window = asProgram();
             frame(window, DWMNCRP_DISABLED);
             g_bare = true;
             show(window);
             Pump(60);
             g_bare = false;
             frame(window, DWMNCRP_USEWINDOWSTYLE);
             SendMessageW(window, WM_NCPAINT, 1, 0);
             return window;
         }},
        // What a flash looks like: the recorder has to see this one.
        {"FLASH-ON-PURPOSE",
         [&] {
             const HWND window = asProgram();
             ShowWindow(window, SW_SHOWNORMAL);
             DwmFlush();
             DwmFlush();
             show(window);
             return window;
         }},
    };
    for (const std::string& name : names) {
        if (std::ranges::none_of(variants,
                                 [&](const Variant& variant) { return name == variant.name; })) {
            Log(std::format("there is no variant {}", name));
            opening::Fail(opening::kBadCommandLine);
            return;
        }
    }
    if (!names.empty()) {
        std::erase_if(variants, [&](const Variant& variant) {
            return std::ranges::find(names, variant.name) == names.end();
        });
    }
    if (busy) {
        // Something that changes all the time, as a button that fades does: DWM then composes
        // frame after frame, and does not wait for the new window.
        std::thread([] {
            SetThreadDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
            const HWND window = CreateWindowExW(
                WS_EX_TOPMOST | WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE, L"STATIC", L"",
                WS_POPUP | WS_VISIBLE, g_recorder.width() - 60, g_recorder.height() - 70 - 60, 40,
                40, nullptr, nullptr, GetModuleHandleW(nullptr), nullptr);
            const HDC dc = GetDC(window);
            for (int step = 0;; ++step) {
                const HBRUSH brush = CreateSolidBrush(RGB(step * 8, 80, 80));
                const RECT area{0, 0, 40, 40};
                FillRect(dc, &area, brush);
                DeleteObject(brush);
                GdiFlush();
                MSG message;
                while (PeekMessageW(&message, nullptr, 0, 0, PM_REMOVE)) {
                    DispatchMessageW(&message);
                }
                Sleep(3);
            }
        }).detach();
        Pump(300);
    }
    std::vector<Count> counts(variants.size());
    const double begun = Now();
    bool stale = false;
    int ranOut = 0;
    double longest = 0;
    for (int round = 0; round < rounds && Now() - begun < limit; ++round) {
        for (size_t i = 0; i < variants.size(); ++i) {
            // A console that another program opened meanwhile would be taken for a flash.
            opening::MinimizeConsoles();
            Pump(animated ? 520 : 130);  // the last one fades away
            g_recorder.Start();
            const HWND window = variants[i].open();
            const double shownAt = Now();
            Pump(animated ? 420 : 150);
            RECT rect{};
            GetWindowRect(window, &rect);
            const std::vector<Frame> frames = g_recorder.Stop();
            counts[i].Add(Tell(variants[i].name, std::format("{}-{}", variants[i].name, round),
                               frames, rect, shownAt, animated && !variants[i].atOnce, stale));
            // The picture from before the next window should be one without this window. In
            // 2027-01 a quarter of the openings without the animations began with the window
            // of the opening before in their first picture. So wait for a picture that
            // Windows put together after this window was destroyed, which the time for the
            // window to fade away then follows. If none comes within a second, the next
            // opening is not counted.
            DestroyWindow(window);
            const double destroyed = Now();
            while (g_recorder.lastAt() < destroyed && Now() < destroyed + 1000) {
                Pump(5);
            }
            stale = g_recorder.lastAt() < destroyed;
            ranOut += stale;
            longest = std::max(longest, Now() - destroyed);
        }
    }
    Log("");
    for (size_t i = 0; i < variants.size(); ++i) {
        counts[i].Tell(variants[i].name);
    }
    Log(
        std::format("after a window was destroyed, a picture came within {:.0f} ms at the "
                    "longest, and not within a second {} times",
                    longest, ranOut));
}

// What the windows of the program do, as Windows tells about it.
struct Event {
    double at;
    DWORD event;
    HWND window;
    RECT rect;
    bool visible;
};
std::mutex g_eventsMutex;
std::vector<Event> g_events;

void CALLBACK OnEvent(HWINEVENTHOOK, DWORD event, HWND window, LONG object, LONG child, DWORD,
                      DWORD) {
    if (object != OBJID_WINDOW || child != 0 || GetAncestor(window, GA_ROOT) != window) {
        return;
    }
    wchar_t name[64]{};
    GetClassNameW(window, name, 64);
    if (wcscmp(name, L"PolarPins.Sdi") != 0 && wcscmp(name, L"PolarPins.Dialog") != 0) {
        return;
    }
    Event entry{Now(), event, window, {}, IsWindowVisible(window) != FALSE};
    GetWindowRect(window, &entry.rect);
    const std::scoped_lock lock(g_eventsMutex);
    g_events.push_back(entry);
}

// Waits for a new window of the program and tells how it appeared. False if none came.
bool WatchOne(int number, double milliseconds, int round, Count& count) {
    {
        const std::scoped_lock lock(g_eventsMutex);
        g_events.clear();
    }
    HWND window = nullptr;
    double until = Now() + milliseconds;
    while (!window && Now() < until) {
        Pump(2);
        const std::scoped_lock lock(g_eventsMutex);
        for (const Event& event : g_events) {
            if (event.event == EVENT_OBJECT_CREATE) {
                window = event.window;
            }
        }
    }
    if (!window) {
        return false;
    }
    g_recorder.Start();
    double shownAt = 0;
    until = Now() + 8000;
    while (shownAt == 0 && Now() < until) {
        Pump(1);
        const std::scoped_lock lock(g_eventsMutex);
        for (const Event& event : g_events) {
            if (event.window == window && event.event == EVENT_OBJECT_SHOW) {
                shownAt = event.at;
            }
        }
    }
    Pump(650);
    RECT rect{};
    GetWindowRect(window, &rect);
    wchar_t title[128]{};
    GetWindowTextW(window, title, 128);
    std::string plain;
    for (const wchar_t* c = title; *c; ++c) {
        plain += *c < 128 ? static_cast<char>(*c) : '?';
    }
    const std::vector<Frame> frames = g_recorder.Stop();
    if (shownAt == 0) {
        Log(std::format("  window {} '{}' was not shown", number, plain));
        return false;
    }
    Log(std::format("  window {} '{}'", number, plain));
    {
        std::string lines;
        const std::scoped_lock lock(g_eventsMutex);
        for (const Event& event : g_events) {
            if (event.window == window) {
                const char* what = event.event == EVENT_OBJECT_CREATE           ? "create"
                                   : event.event == EVENT_OBJECT_SHOW           ? "show"
                                   : event.event == EVENT_OBJECT_HIDE           ? "hide"
                                   : event.event == EVENT_OBJECT_REORDER        ? "reorder"
                                   : event.event == EVENT_OBJECT_LOCATIONCHANGE ? "place"
                                                                                : "other";
                lines += std::format("      {:+7.1f} ms {:8} {} {}\n", event.at - shownAt, what,
                                     Text(event.rect), event.visible ? "visible" : "hidden");
            }
        }
        opening::LogLines(lines);
    }
    if (round < 3 && !frames.empty()) {
        opening::SavePng(frames.back(), g_recorder.width(), g_recorder.height(),
                         g_out / std::format("final-{:02}.png", number));
    }
    count.Add(Tell(plain, std::format("window-{:02}", number), frames, rect, shownAt, g_animated));
    return true;
}

// Puts the photos of the profile in a row from the top left corner, 60 pixels apart. A window
// that opens for a photo is at the photo before it is placed.
bool MovePhotos(const std::filesystem::path& list) {
    std::ifstream in(list, std::ios::binary);
    const std::string bytes((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
    in.close();
    // The program writes the list as UTF-16, with its mark.
    if (bytes.size() < 2 || bytes.size() % 2 != 0 || static_cast<unsigned char>(bytes[0]) != 0xFF ||
        static_cast<unsigned char>(bytes[1]) != 0xFE) {
        return false;
    }
    const std::wstring text(reinterpret_cast<const wchar_t*>(bytes.data() + 2),
                            bytes.size() / 2 - 1);
    std::wstring moved;
    int x = 260;
    int y = 260;
    int places = 0;
    for (size_t from = 0; from < text.size();) {
        size_t end = text.find(L'\n', from);
        end = end == std::wstring::npos ? text.size() : end + 1;
        const std::wstring_view line(text.data() + from, end - from);
        if (line.starts_with(L"Position.X=")) {
            moved += std::format(L"Position.X={}\r\n", x);
            x += 60;
            ++places;
        } else if (line.starts_with(L"Position.Y=")) {
            moved += std::format(L"Position.Y={}\r\n", y);
            y += 60;
        } else {
            moved += line;
        }
        from = end;
    }
    std::ofstream out(list, std::ios::binary | std::ios::trunc);
    out.write("\xFF\xFE", 2);
    out.write(reinterpret_cast<const char*>(moved.data()),
              static_cast<std::streamsize>(moved.size() * sizeof(wchar_t)));
    out.close();
    return places > 0 && !out.fail();
}

void CloseWindowsBut(HWND manager) {
    for (const wchar_t* className : {L"PolarPins.Sdi", L"PolarPins.Dialog"}) {
        HWND window = nullptr;
        while ((window = FindWindowExW(nullptr, window, className, nullptr)) != nullptr) {
            if (window != manager && IsWindowVisible(window)) {
                PostMessageW(window, WM_CLOSE, 0, 0);
            }
        }
    }
}

// Opens the windows of the program itself, with messages.
void OfProgram(const std::filesystem::path& folder, int rounds) {
    opening::Program program(folder);
    const std::wstring words = L"--language=english --no-sounds";
    // A new profile gets five photos. The program is closed, and the first one goes to a corner.
    if (!program.Start(words)) {
        program.Quit();
        return;
    }
    program.Quit();
    const std::filesystem::path list = program.profile() / L"photos.ini";
    std::error_code error;
    std::filesystem::copy_file(list, g_out / L"photos-before.ini", error);
    if (!MovePhotos(list)) {
        Log("the list of the photos could not be changed");
        opening::Fail(opening::kNoPhotos);
        return;
    }
    std::filesystem::copy_file(list, g_out / L"photos-after.ini", error);
    if (!program.Start(words)) {
        program.Quit();
        return;
    }
    const HWND main = FindWindowW(L"PolarPins.Main", nullptr);
    PostMessageW(main, kDeferredCommand, kCommandPhotoManager, 0);
    HWND manager = nullptr;
    for (int i = 0; i < 100 && !manager; ++i) {
        Pump(100);
        manager = opening::FindVisible(L"PolarPins.Sdi", L"Photo Manager");
    }
    if (!manager) {
        Log("no Photo Manager");
        opening::Fail(opening::kNoWindow);
        program.Quit();
        return;
    }
    Pump(3000);
    SetWinEventHook(EVENT_OBJECT_CREATE, EVENT_OBJECT_HIDE, nullptr, OnEvent, 0, 0,
                    WINEVENT_OUTOFCONTEXT | WINEVENT_SKIPOWNPROCESS);
    SetWinEventHook(EVENT_OBJECT_LOCATIONCHANGE, EVENT_OBJECT_LOCATIONCHANGE, nullptr, OnEvent, 0,
                    0, WINEVENT_OUTOFCONTEXT | WINEVENT_SKIPOWNPROCESS);
    const HWND listView = FindWindowExW(manager, nullptr, WC_LISTVIEWW, nullptr);
    RECT rect{};
    GetWindowRect(listView, &rect);
    SetForegroundWindow(manager);
    Pump(500);
    opening::Click(rect.left + 70, rect.top + 70);
    Pump(1200);
    const LRESULT selected = SendMessageW(listView, LVM_GETSELECTEDCOUNT, 0, 0);
    Log(std::format("selected: {}", selected));
    if (selected == 0) {
        Log("no photo is selected in the Photo Manager, so no window can be asked for");
        opening::Fail(opening::kNoWindow);
        program.Quit();
        return;
    }
    g_recorder.Start();
    opening::SavePng(g_recorder.Stop().front(), g_recorder.width(), g_recorder.height(),
                     g_out / "start.png");
    const struct {
        const char* name;
        WORD command;
    } scenes[] = {{"Crop Board", kCommandCrop}, {"Photo properties", kCommandProperties}};
    int number = 0;
    for (const auto& scene : scenes) {
        Count count;
        int missing = 0;
        for (int round = 0; round < rounds; ++round) {
            // A console that another program opened meanwhile would be taken for a flash.
            opening::MinimizeConsoles();
            SetForegroundWindow(manager);
            Pump(700);
            PostMessageW(manager, WM_COMMAND, MAKEWPARAM(scene.command, 0), 0);
            if (!WatchOne(number, 5000, round, count)) {
                Log(std::format("  {}: no window", scene.name));
                ++missing;
            }
            ++number;
            CloseWindowsBut(manager);
            Pump(600);
        }
        count.Tell(scene.name);
        if (missing > 0) {
            Log(
                std::format("{:18} no window came, or none was shown, {} of the {} times that "
                            "one was asked for",
                            scene.name, missing, rounds));
        }
        if (count.shown == 0 && count.notRecorded == 0) {
            opening::Fail(opening::kNoWindow);
        }
    }
    program.Quit();
}

// What a window hears while it is shown without its frame.
void Messages() {
    RegisterProbeClass();
    for (int way = 0; way < 6; ++way) {
        Log(std::format(
            "way {}: {}", way,
            way % 2 == 0 ? "as the program shows it" : "painting off, nothing painted after"));
        const HWND window = Create(0, 0, 1, 1);
        const HMENU menu = CreateMenu();
        AppendMenuW(menu, MF_STRING, 1, L"File");
        SetMenu(window, menu);
        SetWindowPos(window, nullptr, 700, 300, 600, 400, kPlace);
        g_noteFrom = Now();
        g_note = true;
        NoteMessage(window, "begin", 0, 0);
        DWMNCRENDERINGPOLICY policy = DWMNCRP_DISABLED;
        DwmSetWindowAttribute(window, DWMWA_NCRENDERING_POLICY, &policy, sizeof(policy));
        NoteMessage(window, "off", 0, 0);
        g_bare = true;
        ShowWindow(window, SW_SHOWNORMAL);
        NoteMessage(window, "shown", 0, 0);
        policy = DWMNCRP_USEWINDOWSTYLE;
        DwmSetWindowAttribute(window, DWMWA_NCRENDERING_POLICY, &policy, sizeof(policy));
        NoteMessage(window, "on", 0, 0);
        g_bare = false;
        if (way % 2 == 0) {
            SendMessageW(window, WM_NCPAINT, 1, 0);
        }
        SetForegroundWindow(window);
        for (int i = 0; i < 400; ++i) {
            if (DrawnByDwm(window)) {
                NoteMessage(window, "now", 0, 0);
                break;
            }
            Sleep(0);
        }
        Pump(600);
        g_note = false;
        g_recorder.Start();
        opening::SavePng(g_recorder.Stop().front(), g_recorder.width(), g_recorder.height(),
                         g_out / std::format("way-{}.png", way));
        DestroyWindow(window);
        Pump(300);
    }
}

// A number of a command line that has to be more than nothing. The word that is not there, or
// is empty, is the number by default. Nothing for a word that is no such number.
int Number(int argc, wchar_t** argv, int at, int byDefault) {
    if (argc <= at || !*argv[at]) {
        return byDefault;
    }
    wchar_t* end = nullptr;
    const long number = wcstol(argv[at], &end, 10);
    return *end == 0 && number > 0 && number <= 100000 ? static_cast<int>(number) : 0;
}

}  // namespace

int wmain(int argc, wchar_t** argv) {
    // The key and the clicks go to whatever is on the screen: never to the desktop of a
    // person. Before anything else, so that no file is written there either.
    if (!probe::InProbeSession()) {
        return probe::kNotInProbeSession;
    }
    const std::wstring mode = argc > 4 ? argv[4] : L"";
    std::wstring animations = argc > 6 ? argv[6] : L"";
    if (animations.empty()) {
        animations = mode == L"messages" ? L"still" : L"animate";
    }
    const std::wstring load = argc > 7 ? argv[7] : L"";
    const int rounds = Number(argc, argv, 5, mode == L"program" ? 40 : 60);
    const int seconds = Number(argc, argv, 8, 280);
    if ((mode != L"program" && mode != L"variants" && mode != L"messages") || rounds == 0 ||
        seconds == 0 ||
        (animations != L"animate" && animations != L"still" && animations != L"as-is") ||
        (!load.empty() && load != L"busy" && load != L"idle")) {
        return opening::kBadCommandLine;
    }
    std::vector<std::string> names;
    for (int i = 9; i < argc; ++i) {
        std::string name;
        for (const wchar_t* c = argv[i]; *c; ++c) {
            name += static_cast<char>(*c);
        }
        if (!name.empty()) {
            names.push_back(name);
        }
    }
    const std::filesystem::path folder = argv[1];
    g_out = argv[2];
    std::error_code error;
    std::filesystem::create_directories(g_out, error);
    opening::g_log.open(argv[3]);
    if (!opening::g_log.is_open()) {
        return opening::kBadCommandLine;
    }
    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
    Gdiplus::GdiplusStartupInput startup;
    ULONG_PTR token = 0;
    Gdiplus::GdiplusStartup(&token, &startup, nullptr);
    opening::MinimizeConsoles();

    ANIMATIONINFO animation{sizeof(animation)};
    SystemParametersInfoW(SPI_GETANIMATION, sizeof(animation), &animation, 0);
    BOOL effects = FALSE;
    SystemParametersInfoW(SPI_GETUIEFFECTS, 0, &effects, 0);
    BOOL composition = FALSE;
    DwmIsCompositionEnabled(&composition);
    if (animations == L"animate" || animations == L"still") {
        animation.iMinAnimate = animations == L"animate";
        SystemParametersInfoW(SPI_SETANIMATION, sizeof(animation), &animation, SPIF_SENDCHANGE);
    }
    SystemParametersInfoW(SPI_GETANIMATION, sizeof(animation), &animation, 0);
    g_animated = animation.iMinAnimate != 0;
    // A session of Remote Desktop can have windows without shadows.
    SystemParametersInfoW(SPI_SETDROPSHADOW, 0, reinterpret_cast<void*>(static_cast<INT_PTR>(TRUE)),
                          SPIF_SENDCHANGE);
    BOOL shadows = FALSE;
    SystemParametersInfoW(SPI_GETDROPSHADOW, 0, &shadows, 0);
    Log(std::format("shadows {}", shadows));
    Log(std::format("screen {}x{}, dpi {}, animation {}, effects {}, composition {}, remote {}",
                    GetSystemMetrics(SM_CXSCREEN), GetSystemMetrics(SM_CYSCREEN), GetDpiForSystem(),
                    animation.iMinAnimate, effects, composition,
                    GetSystemMetrics(SM_REMOTESESSION)));
    opening::PressEscape();
    Pump(1500);
    g_recorder.Init();
    if (!g_recorder.Run() || !g_recorder.SeesTheScreen()) {
        opening::Fail(opening::kNoPictures);
    } else {
        if (mode == L"variants") {
            Variants(rounds, g_animated, load == L"busy", seconds * 1000.0, names);
        } else if (mode == L"messages") {
            Messages();
        } else {
            OfProgram(folder, rounds);
        }
        // Once more at the end: the pictures between the two are then worth their counts.
        Pump(1500);
        if (!g_recorder.SeesTheScreen()) {
            opening::Fail(opening::kNoPictures);
        }
    }
    opening::LogPictures();
    Log(std::format("the screen was lost {} times", g_recorder.lost()));
    Log(std::format("the probe has ended with {}", opening::g_result.load()));
    opening::CloseLog();
    // With the recorder still at work.
    ExitProcess(static_cast<UINT>(opening::g_result.load()));
}
