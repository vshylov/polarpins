// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

// A probe, not a part of the program: which icon does the taskbar show on the button of a
// window that has just opened, and does it change later? It copies the button from the screen
// again and again while a window opens, says which icon each of those pictures has, and asks
// the thread of the program for an answer all the while, to see when it has none. On request
// it holds that thread up, as a slow computer would. It sends clicks and a key to the desktop
// that it runs on, and puts a DLL into the program that it has started. So it runs in Windows
// Sandbox, where tools\probe_in_sandbox.ps1 starts it, and does nothing anywhere else: see
// probe_session.hpp.
//
//     polarpins_probe_taskbar_icon FOLDER RESULTS LOG MODE [WORD...]
//
// FOLDER has PolarPins.exe as a portable copy, with a folder Data for its profile. RESULTS
// gets pictures of the button, and LOG every line. The words after MODE are read by their
// places. One that is left out or empty is what stands in brackets here.
//
// program  WINDOW ROUNDS START GESTURE WATCH HOLD THREADS PHOTOS DUMPS: a window of the
//          program, opened ROUNDS times (10) with the message that a command of a menu posts.
//          WINDOW   manager, crop or properties (manager). The last two are of the first photo.
//          START    reuse for one start of the program, fresh for a start before each opening
//                   (reuse). A window of a program that has just started comes to the front;
//                   a later one stays behind, and its button flashes.
//          GESTURE  what else is done (none): clicks moves the Photo Manager, clicks on its
//                   title and into it, as the script for the pictures of the Store does. menu
//                   opens and closes the menu of the icon in the notification area before,
//                   and then does the same. title and hold click on the title 1.2 s after the
//                   window was seen, hold for 0.9 s. early asks for the window while the
//                   photos still come, 0.2 to 1.9 s after the start. first has a new profile
//                   for each opening, and watches the window that a first start opens by
//                   itself: its times are from the start of the program on. It takes no
//                   HOLD but 0, since the window is there before a hook can be, and no
//                   PHOTOS but 5, which are those of a new profile. The last two are with
//                   fresh.
//          WATCH    for how many milliseconds the button is watched after the window was seen
//                   (2500).
//          HOLD     0 for the program as it is. 1 for the hook that only notes the messages of
//                   the window. 2 to 9999 to hold the thread of the windows up for so many
//                   milliseconds as soon as the window can be seen. 10000 and so many
//                   milliseconds to hold it up when it has answered the first question of
//                   the taskbar for the icon, before that answer goes back (10600, and 0
//                   with first). An opening in which the thread was not held up, or the
//                   hook saw no message, is told, and the probe ends with 8.
//          THREADS  so many threads that never rest, on one processor with the whole program
//                   (0).
//          PHOTOS   how many photos the profile has: the five of a new one, or as many
//                   copies of them (5).
//          DUMPS    at most so many times, the memory of the program and of Explorer is
//                   written to files when the thread of the windows has not answered for
//                   90 ms, with the libraries of Windows that a debugger needs for them (0).
//                   Both stand still while that is written, Explorer for a second and more:
//                   the button of such an opening says nothing.
// window   ROUNDS WATCH CASE...: a window of the probe itself, in a program of its own each
//          time, ROUNDS times for each CASE (2). It closes WATCH milliseconds after its busy
//          time (2500), and is watched until 300 ms before that. A CASE is
//          BUSY:CLASS:ICONS[:SLOW[:WHICH]]. The thread of the window does nothing for BUSY
//          milliseconds after it has shown the window. CLASS is 1 for a class that has an
//          icon, which is blue. ICONS says when the window gives itself its icon, which is
//          green: before it is shown, after, none, or zero for a window that has one and
//          tells whoever asks from outside that it has none. The thread takes SLOW
//          milliseconds longer to answer a question for the icon from outside, all of them or
//          only the one with the number WHICH. The icon of the file is that of the probe.
//          Without a CASE: nine that show what the taskbar does.
// pixel    WINDOWS READ FRAME OPEN: how long it takes to read a pixel of a window that is
//          just being shown. WINDOWS of the probe (300) are shown for OPEN milliseconds each
//          (120), and paint a row over their frame as the program covers the line under its
//          menu bar. READ is 1 to read three pixels beside it each time (1), FRAME is 1 to
//          show the window while Windows draws no frame for it (0). The log has how long
//          the longest read of a window took, and how long it took to show a window and
//          bring it to the front. Nothing is looked at on the taskbar.
//
// Where the button is, and what the icons look like on it, the probe finds out first. A window
// whose icons are of one color shows it where the icon of a new button is. Then a window with
// each icon that is to be known shows it there, in front and while its button flashes, and
// only the pixels that stay as they are in both are compared: those of the icon itself. A
// picture is taken for an icon when those pixels differ by less than 8 of 255 in the mean.
// reference-*.png in RESULTS are those pictures, and taskbar.png the taskbar with the first
// window.
//
// The log has a line for each opening with the icons that the button had, and when the probe
// had the first picture with each, in milliseconds after the window was seen: it begins a
// picture 15 ms after the one before is there. "other" is a picture that is none of the
// icons, as while a button comes, and "none" the taskbar without the button. Copying the
// button from the screen can take long, up to half a second in a session of 2027-01: an
// opening with more than 100 ms from one picture to the next, between the command and the
// end of the watching, says so, with the moment when that was over, and the log counts
// those. An icon that came and went meanwhile was not seen. The log also says how long the
// longest copy took and how far apart the pictures came, and for the program how often its
// thread was asked for an answer: the mean has the time in it during which the thread was
// held up. For the first two openings,
// and for some of those with the icon of Windows or without a known icon at their end, every
// picture of the button is kept. The log ends with the counts.
//
// It ends with 0 if it could do its work, with 2 for a command line that it cannot read or a
// LOG that it cannot write, 4 if the program did not start, 5 if its photos did not come, 6 if
// the button was not found on the taskbar, an icon could not be told from another, or the
// button had no icon that the probe knows at the end of an opening or was there before one, 7
// if a window that was asked for did not come or was open already, 8 if the program could not
// be held up or slowed down or a dump could not be written, and 9 outside that session.

#include <windows.h>

#include <dbghelp.h>
#include <dwmapi.h>
#include <shellapi.h>

#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <cwchar>
#include <filesystem>
#include <format>
#include <fstream>
#include <map>
#include <string>
#include <thread>
#include <utility>
#include <vector>

#include "app/main_window_messages.hpp"
#include "opening.hpp"
#include "probe_session.hpp"
#include "shared.hpp"
#include "ui/commands.hpp"

namespace {

using opening::Log;
using opening::Now;
using taskbar_icon::Event;
using taskbar_icon::Shared;

constexpr UINT kDeferredCommand = polarpins::app::kDeferredCommandMessage;
constexpr UINT kTrayMessage = polarpins::app::kTrayMessage;
constexpr wchar_t kWindowClass[] = L"PolarPinsProbeWindow";
constexpr wchar_t kHookFile[] = L"polarpins_probe_taskbar_icon_hook.dll";
// The button had no icon that the probe knows, or was not found at all.
constexpr int kNoButton = opening::kNoPictures;

// A picture of the button is taken for an icon when it is no farther from it than this: the
// mean difference of the three colors of the pixels that are compared, of 255.
constexpr double kSame = 8;
const std::string kNone = "none";
const std::string kOther = "other";
const std::string kOfWindows = "Windows";
const std::string kOfProgram = "program";

std::filesystem::path g_out;
int g_width = 0;
int g_height = 0;

std::string Narrow(const std::wstring& text) {
    std::string narrow;
    for (const wchar_t c : text) {
        narrow += c < 128 ? static_cast<char>(c) : '?';
    }
    return narrow;
}

// Waits so many milliseconds, with a timer that does not wait for the clock of Windows. Sleep
// does, and that clock ticks every 16 ms for a program without a window that can be seen,
// whatever it has asked for: see docs\lessons.md, "Showing a window".
void Wait(int milliseconds) {
    if (milliseconds <= 0) {
        return;
    }
    thread_local const HANDLE timer = CreateWaitableTimerExW(
        nullptr, nullptr, CREATE_WAITABLE_TIMER_HIGH_RESOLUTION, TIMER_ALL_ACCESS);
    LARGE_INTEGER due;
    due.QuadPart = -10000LL * milliseconds;
    if (timer && SetWaitableTimer(timer, &due, 0, nullptr, nullptr, FALSE)) {
        WaitForSingleObject(timer, INFINITE);
    } else {
        Sleep(static_cast<DWORD>(milliseconds));
    }
}

void WaitUntil(double at) {
    const double left = at - Now();
    if (left >= 1) {
        Wait(static_cast<int>(left));
    }
}

// The word at this place as a number, or the usual one if the word is not there or is empty.
// False if it is no number.
bool Number(int argc, wchar_t** argv, int at, int usual, int& number) {
    number = usual;
    if (argc <= at || argv[at][0] == 0) {
        return true;
    }
    wchar_t* end = nullptr;
    const long value = wcstol(argv[at], &end, 10);
    if (*end != 0) {
        return false;
    }
    number = static_cast<int>(value);
    return true;
}

std::wstring Word(int argc, wchar_t** argv, int at, const wchar_t* usual) {
    return argc > at && argv[at][0] != 0 ? argv[at] : usual;
}

double Median(std::vector<double> values) {
    if (values.empty()) {
        return 0;
    }
    const auto middle = static_cast<std::ptrdiff_t>(values.size() / 2);
    std::ranges::nth_element(values, values.begin() + middle);
    return values[values.size() / 2];
}

// ---------------------------------------------------------------------------------------------
// The pointer

void Move(int x, int y) {
    SetCursorPos(x, y);
    INPUT input{};
    input.type = INPUT_MOUSE;
    input.mi.dwFlags = MOUSEEVENTF_MOVE;
    SendInput(1, &input, sizeof(INPUT));
    Wait(30);
}

void Button(DWORD flag) {
    INPUT input{};
    input.type = INPUT_MOUSE;
    input.mi.dwFlags = flag;
    SendInput(1, &input, sizeof(INPUT));
}

// Away from the taskbar: a button under the pointer looks different.
void Park() {
    Move(g_width / 2, 4);
}

// ---------------------------------------------------------------------------------------------
// Pictures of a part of the screen

struct Box {
    int left = 0;
    int top = 0;
    int width = 0;
    int height = 0;
};
using Picture = std::vector<uint32_t>;

Picture Grab(const Box& box) {
    Picture pixels(static_cast<size_t>(box.width) * static_cast<size_t>(box.height));
    const HDC screen = GetDC(nullptr);
    const HDC memory = CreateCompatibleDC(screen);
    BITMAPINFO info{};
    info.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    info.bmiHeader.biWidth = box.width;
    info.bmiHeader.biHeight = -box.height;
    info.bmiHeader.biPlanes = 1;
    info.bmiHeader.biBitCount = 32;
    info.bmiHeader.biCompression = BI_RGB;
    void* bits = nullptr;
    const HBITMAP bitmap = CreateDIBSection(memory, &info, DIB_RGB_COLORS, &bits, nullptr, 0);
    if (bitmap) {
        const HGDIOBJ before = SelectObject(memory, bitmap);
        // With the windows that have a picture of their own, as the taskbar has.
        BitBlt(memory, 0, 0, box.width, box.height, screen, box.left, box.top,
               SRCCOPY | CAPTUREBLT);
        GdiFlush();
        memcpy(pixels.data(), bits, pixels.size() * sizeof(uint32_t));
        SelectObject(memory, before);
        DeleteObject(bitmap);
    }
    DeleteDC(memory);
    ReleaseDC(nullptr, screen);
    return pixels;
}

void Save(const Picture& picture, const Box& box, const std::filesystem::path& path) {
    if (picture.empty()) {
        return;
    }
    Gdiplus::Bitmap bitmap(box.width, box.height, box.width * 4, PixelFormat32bppRGB,
                           reinterpret_cast<BYTE*>(const_cast<uint32_t*>(picture.data())));
    const CLSID png = {0x557cf406, 0x1a04, 0x11d3, {0x9a, 0x73, 0, 0, 0xf8, 0x1e, 0xf3, 0x2e}};
    if (bitmap.Save(path.c_str(), &png, nullptr) != Gdiplus::Ok) {
        Log(std::format("a picture could not be kept: {}", path.filename().string()));
    }
}

// ---------------------------------------------------------------------------------------------
// The button on the taskbar, and the icons that it can have

Box g_taskbar;
Box g_button;  // the icon of a new button, and half of it more on every side
Box g_icon;
Picture g_empty;  // the button's place while no window has one

struct Reference {
    std::string kind;
    Picture picture;
    std::vector<uint8_t> compared;  // 1 for a pixel of the icon itself
};
std::vector<Reference> g_references;
double g_farthestSame = 0;
double g_nearestOther = 1000;
std::atomic<double> g_longestCopy = 0;

int Difference(uint32_t a, uint32_t b) {
    return std::abs(static_cast<int>((a >> 16) & 255) - static_cast<int>((b >> 16) & 255)) +
           std::abs(static_cast<int>((a >> 8) & 255) - static_cast<int>((b >> 8) & 255)) +
           std::abs(static_cast<int>(a & 255) - static_cast<int>(b & 255));
}

// How far two pictures of the button are apart where the icon is: the mean difference of a
// color, of 255. With a list, only its pixels are compared.
double Far(const Picture& a, const Picture& b, const std::vector<uint8_t>* compared) {
    if (a.size() != b.size() || a.empty()) {
        return 255;
    }
    long long sum = 0;
    long long count = 0;
    const int left = g_icon.left - g_button.left;
    const int top = g_icon.top - g_button.top;
    for (int y = top; y < top + g_icon.height; ++y) {
        for (int x = left; x < left + g_icon.width; ++x) {
            const size_t at = static_cast<size_t>(y) * static_cast<size_t>(g_button.width) +
                              static_cast<size_t>(x);
            if (!compared || (*compared)[at] != 0) {
                sum += Difference(a[at], b[at]);
                ++count;
            }
        }
    }
    return count == 0 ? 255 : static_cast<double>(sum) / (3.0 * static_cast<double>(count));
}

struct Named {
    std::string kind;
    double apart = 0;
};

Named Name(const Picture& picture) {
    const double empty = Far(picture, g_empty, nullptr);
    if (empty < kSame / 2) {
        return {kNone, empty};
    }
    Named best{kOther, 1000};
    for (const Reference& reference : g_references) {
        const double apart = Far(picture, reference.picture, &reference.compared);
        if (apart < best.apart) {
            best = {reference.kind, apart};
        }
    }
    if (best.apart > kSame) {
        g_nearestOther = std::min(g_nearestOther, best.apart);
        return {kOther, best.apart};
    }
    g_farthestSame = std::max(g_farthestSame, best.apart);
    return best;
}

// Copies the button from the screen again and again, on a thread of its own, and keeps each
// picture that is not the one before it.
struct Change {
    double at = 0;
    Picture picture;
};

// A button that was not looked at for longer than this can have had an icon unseen: the icon
// of Windows was there for 0.2 s in the median of the openings where the taskbar asked again.
constexpr double kBlind = 100;
// From one picture of the button to the next, in every time of watching: what "again and
// again" was worth. A copy takes tens of milliseconds in a session of Remote Desktop.
std::vector<double> g_between;

class Watcher {
public:
    void Start() {
        changes_.clear();
        looks_.clear();
        started_ = Now();
        end_ = false;
        thread_ = std::thread([this] {
            Picture last;
            while (!end_) {
                const double before = Now();
                Picture now = Grab(g_button);
                // What the screen had at some moment of the copying: by its end for sure. In
                // the sessions of 2027-01 a copy took up to half a second now and then, and
                // one that was begun before a command was posted had the icon of the window
                // that the command opened.
                const double at = Now();
                g_longestCopy = std::max(g_longestCopy.load(), at - before);
                looks_.push_back(at);
                if (now != last) {
                    changes_.push_back({at, now});
                    last = std::move(now);
                }
                Wait(15);
            }
        });
    }

    std::vector<Change> Stop() {
        end_ = true;
        if (thread_.joinable()) {
            thread_.join();
        }
        for (size_t i = 1; i < looks_.size(); ++i) {
            g_between.push_back(looks_[i] - looks_[i - 1]);
        }
        return std::move(changes_);
    }

    // The longest time from one picture of the button to the next that has a part between
    // these two moments, and when it was over: what came and went meanwhile was not seen.
    // After Stop.
    struct Gap {
        double length = 0;
        double until = 0;
    };
    Gap Blind(double from, double until) const {
        Gap longest;
        // The first picture counts from the start of the watching: its copying can take
        // half a second as well, and did in the first opening of many a run.
        double before = started_;
        for (const double look : looks_) {
            if (look > from && before < until && look - before > longest.length) {
                longest = {look - before, look};
            }
            before = look;
        }
        return longest;
    }

private:
    std::vector<Change> changes_;
    std::vector<double> looks_;  // when each picture was there, changed or not
    double started_ = 0;
    std::atomic<bool> end_ = false;
    std::thread thread_;
};
Watcher g_watcher;

// What the button had during one opening.
struct Told {
    std::string steps;  // "47 program, 509 Windows": the first picture with each, after `from`
    std::string key;    // "program > Windows": the icons in their order
    std::string last;   // what it had at the end
    bool ofWindows = false;
    std::vector<std::string> kinds;  // of each picture
};

// A whole number for a log, and never "-0".
double Whole(double value) {
    return std::round(value) + 0.0;
}

Told Tell(const std::vector<Change>& changes, double from, double until) {
    Told told;
    for (const Change& change : changes) {
        // A copy that ended after the time of watching can show what came after it, such as
        // the taskbar without the button of a window that has closed.
        if (change.at > until) {
            told.kinds.emplace_back("later");
            continue;
        }
        const Named named = Name(change.picture);
        told.kinds.push_back(named.kind);
        if (named.kind == told.last) {
            continue;
        }
        told.last = named.kind;
        told.steps += std::format("{}{:.0f} {}", told.steps.empty() ? "" : ", ",
                                  Whole(change.at - from), named.kind);
        if (named.kind != kNone && named.kind != kOther) {
            told.key += (told.key.empty() ? "" : " > ") + named.kind;
        }
        told.ofWindows |= named.kind == kOfWindows;
    }
    return told;
}

bool KnownAtTheEnd(const Told& told) {
    return !told.last.empty() && told.last != kNone && told.last != kOther;
}

int g_keptOpenings = 0;

// Every picture of an opening: for the first two, and for thirty more of those that a person
// will want to look at.
void Keep(const std::vector<Change>& changes, const Told& told, double from, int round,
          bool wanted) {
    if (round > 2 && (!wanted || g_keptOpenings >= 30)) {
        return;
    }
    g_keptOpenings += round > 2;
    for (size_t i = 0; i < changes.size(); ++i) {
        Save(changes[i].picture, g_button,
             g_out / std::format("round-{:03}-{:+06.0f}-{}.png", round, changes[i].at - from,
                                 told.kinds[i]));
    }
}

// ---------------------------------------------------------------------------------------------
// A window of the probe, in a program of its own: another start of this file

struct ChildWords {
    std::wstring icon = L"green";      // green, blue, magenta, windows, file or program
    std::wstring classIcon = L"none";  // none, blue, or same for the icon of the window
    std::wstring when = L"before";     // before, after, none or zero
    int busy = 0;
    int life = 2500;
    int slow = 0;
    int which = 0;
    int flash = 0;  // after so many ms it leaves the front, and its button flashes
};

struct Started {
    HANDLE process = nullptr;
    DWORD id = 0;
};

Started StartChild(const std::filesystem::path& folder, const ChildWords& words) {
    wchar_t self[MAX_PATH]{};
    GetModuleFileNameW(nullptr, self, MAX_PATH);
    std::wstring command = std::format(
        L"\"{}\" \"{}\" \"{}\" \"{}\" child {} {} {} {} {} {} {} {}", self, folder.wstring(),
        g_out.wstring(), (g_out / L"windows.txt").wstring(), words.icon, words.classIcon,
        words.when, words.busy, words.life, words.slow, words.which, words.flash);
    STARTUPINFOW startup{sizeof(startup)};
    PROCESS_INFORMATION process{};
    if (!CreateProcessW(nullptr, command.data(), nullptr, nullptr, FALSE, 0, nullptr, nullptr,
                        &startup, &process)) {
        Log(std::format("the program of the window did not start: {}", GetLastError()));
        return {};
    }
    CloseHandle(process.hThread);
    return {process.hProcess, process.dwProcessId};
}

struct Search {
    DWORD process = 0;
    std::vector<const wchar_t*> classes;
    HWND window = nullptr;
    int count = 0;
};

// The windows of a program that can be seen and have one of these classes.
Search Find(DWORD process, std::vector<const wchar_t*> classes) {
    Search search{process, std::move(classes)};
    EnumWindows(
        [](HWND window, LPARAM data) -> BOOL {
            auto& found = *reinterpret_cast<Search*>(data);
            DWORD owner = 0;
            GetWindowThreadProcessId(window, &owner);
            if (owner != found.process || !IsWindowVisible(window)) {
                return TRUE;
            }
            wchar_t name[64]{};
            GetClassNameW(window, name, 64);
            for (const wchar_t* className : found.classes) {
                if (wcscmp(name, className) == 0) {
                    if (!found.window) {
                        found.window = window;
                    }
                    ++found.count;
                }
            }
            return TRUE;
        },
        reinterpret_cast<LPARAM>(&search));
    return search;
}

HWND WaitForWindow(DWORD process, std::vector<const wchar_t*> classes, int milliseconds) {
    const double until = Now() + milliseconds;
    for (;;) {
        const HWND window = Find(process, classes).window;
        if (window || Now() >= until) {
            return window;
        }
        Wait(1);
    }
}

std::ofstream g_childLog;
double g_shownAt = 0;
bool g_saysNone = false;
int g_slow = 0;
int g_which = 0;
int g_asked = 0;
constexpr UINT_PTR kLifeTimer = 1;
constexpr UINT_PTR kFlashTimer = 2;

void ChildLog(const std::string& line) {
    g_childLog << line << "\n" << std::flush;
}

HICON Solid(COLORREF color, int side) {
    const HDC screen = GetDC(nullptr);
    const HDC memory = CreateCompatibleDC(screen);
    const HBITMAP picture = CreateCompatibleBitmap(screen, side, side);
    HGDIOBJ before = SelectObject(memory, picture);
    const RECT all{0, 0, side, side};
    const HBRUSH brush = CreateSolidBrush(color);
    FillRect(memory, &all, brush);
    DeleteObject(brush);
    SelectObject(memory, before);
    DeleteDC(memory);
    ReleaseDC(nullptr, screen);
    const HBITMAP mask = CreateBitmap(side, side, 1, 1, nullptr);
    const HDC maskMemory = CreateCompatibleDC(nullptr);
    before = SelectObject(maskMemory, mask);
    PatBlt(maskMemory, 0, 0, side, side, BLACKNESS);
    SelectObject(maskMemory, before);
    DeleteDC(maskMemory);
    ICONINFO info{TRUE, 0, 0, mask, picture};
    const HICON icon = CreateIconIndirect(&info);
    DeleteObject(mask);
    DeleteObject(picture);
    return icon;
}

struct Icons {
    HICON big = nullptr;
    HICON little = nullptr;
};

Icons IconsOf(const std::wstring& word, const std::filesystem::path& folder) {
    const int big = GetSystemMetrics(SM_CXICON);
    const int little = GetSystemMetrics(SM_CXSMICON);
    if (word == L"green") {
        return {Solid(RGB(0, 200, 0), big), Solid(RGB(0, 200, 0), little)};
    }
    if (word == L"blue") {
        return {Solid(RGB(0, 0, 255), big), Solid(RGB(0, 0, 255), little)};
    }
    if (word == L"magenta") {
        return {Solid(RGB(255, 0, 255), big), Solid(RGB(255, 0, 255), little)};
    }
    if (word == L"windows") {
        // What Windows has for a program without an icon.
        return {LoadIconW(nullptr, IDI_APPLICATION),
                static_cast<HICON>(
                    LoadImageW(nullptr, IDI_APPLICATION, IMAGE_ICON, little, little, LR_SHARED))};
    }
    if (word == L"file" || word == L"program") {
        wchar_t self[MAX_PATH]{};
        GetModuleFileNameW(nullptr, self, MAX_PATH);
        const std::filesystem::path file = word == L"file" ? self : folder / L"PolarPins.exe";
        Icons icons;
        ExtractIconExW(file.c_str(), 0, &icons.big, &icons.little, 1);
        return icons;
    }
    return {};
}

LRESULT CALLBACK ChildProc(HWND window, UINT message, WPARAM wParam, LPARAM lParam) {
    switch (message) {
        case WM_GETICON: {
            LRESULT result = DefWindowProcW(window, message, wParam, lParam);
            const bool fromOutside = InSendMessageEx(nullptr) != ISMEX_NOSEND;
            // Not to the window itself, which draws its title with the icon. In 2026-12 the
            // first three questions got this answer: those were its own. With the first three
            // from outside, the taskbar asked a fourth time, and took the icon.
            if (fromOutside && g_saysNone) {
                result = 0;
            }
            if (fromOutside) {
                ++g_asked;
                const double came = Now() - g_shownAt;
                if (g_slow > 0 && (g_which == 0 || g_which == g_asked)) {
                    Wait(g_slow);
                }
                ChildLog(std::format(
                    "  question {} came at {:.1f}, and its sender {} when it was answered", g_asked,
                    came,
                    (InSendMessageEx(nullptr) & ISMEX_REPLIED) != 0 ? "had gone on"
                                                                    : "still waited"));
            }
            ChildLog(std::format("  {:.1f} WM_GETICON {} {} -> {:x}", Now() - g_shownAt,
                                 static_cast<int>(wParam),
                                 fromOutside ? "from outside" : "of its own",
                                 static_cast<unsigned long long>(result)));
            return result;
        }
        case WM_TIMER:
            if (wParam == kLifeTimer) {
                DestroyWindow(window);
            } else if (wParam == kFlashTimer) {
                // Another window of this program comes to the front, one that has no button,
                // and the button of this one flashes: its other look.
                KillTimer(window, kFlashTimer);
                const HWND away =
                    CreateWindowExW(WS_EX_TOOLWINDOW, L"STATIC", L"", WS_POPUP | WS_VISIBLE, 0, 0,
                                    8, 8, nullptr, nullptr, nullptr, nullptr);
                SetForegroundWindow(away);
                FLASHWINFO flash{sizeof(flash), window, FLASHW_TRAY | FLASHW_TIMER, 0, 0};
                FlashWindowEx(&flash);
            }
            return 0;
        case WM_DESTROY:
            PostQuitMessage(0);
            return 0;
        default:
            return DefWindowProcW(window, message, wParam, lParam);
    }
}

// FOLDER RESULTS LOG child ICON CLASS WHEN BUSY LIFE SLOW WHICH FLASH
int Child(int argc, wchar_t** argv) {
    ChildWords words;
    if (argc < 13 || !Number(argc, argv, 8, 0, words.busy) ||
        !Number(argc, argv, 9, 2500, words.life) || !Number(argc, argv, 10, 0, words.slow) ||
        !Number(argc, argv, 11, 0, words.which) || !Number(argc, argv, 12, 0, words.flash)) {
        return opening::kBadCommandLine;
    }
    words.icon = argv[5];
    words.classIcon = argv[6];
    words.when = argv[7];
    g_slow = words.slow;
    g_which = words.which;
    g_childLog.open(argv[3], std::ios::app);
    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);

    const std::filesystem::path folder = argv[1];
    const Icons own = IconsOf(words.icon, folder);
    const Icons ofClass = words.classIcon == L"same" ? own : IconsOf(words.classIcon, folder);
    WNDCLASSEXW windowClass{sizeof(windowClass)};
    windowClass.lpfnWndProc = ChildProc;
    windowClass.hInstance = GetModuleHandleW(nullptr);
    windowClass.lpszClassName = kWindowClass;
    windowClass.hbrBackground = reinterpret_cast<HBRUSH>(COLOR_WINDOW + 1);
    windowClass.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    windowClass.hIcon = ofClass.big;
    windowClass.hIconSm = ofClass.little;
    RegisterClassExW(&windowClass);
    const int dpi = static_cast<int>(GetDpiForSystem());
    const HWND window =
        CreateWindowExW(WS_EX_APPWINDOW, kWindowClass, L"A window of the probe",
                        WS_OVERLAPPEDWINDOW, 200, 200, MulDiv(300, dpi, 96), MulDiv(200, dpi, 96),
                        nullptr, nullptr, windowClass.hInstance, nullptr);
    if (!window) {
        return opening::kNoWindow;
    }
    const auto give = [&] {
        SendMessageW(window, WM_SETICON, ICON_SMALL, reinterpret_cast<LPARAM>(own.little));
        SendMessageW(window, WM_SETICON, ICON_BIG, reinterpret_cast<LPARAM>(own.big));
    };
    if (words.when == L"before" || words.when == L"zero") {
        give();
    }
    g_saysNone = words.when == L"zero";
    ChildLog(std::format("icon {} class {} when {} busy {} slow {} which {}", Narrow(words.icon),
                         Narrow(words.classIcon), Narrow(words.when), words.busy, words.slow,
                         words.which));
    g_shownAt = Now();
    ShowWindow(window, SW_SHOWNORMAL);
    SetForegroundWindow(window);
    ChildLog(std::format("  {:.1f} shown", Now() - g_shownAt));
    if (words.when == L"after") {
        give();
    }
    Wait(words.busy);
    SetTimer(window, kLifeTimer, static_cast<UINT>(words.life), nullptr);
    if (words.flash > 0) {
        SetTimer(window, kFlashTimer, static_cast<UINT>(words.flash), nullptr);
    }
    MSG message;
    while (GetMessageW(&message, nullptr, 0, 0) > 0) {
        TranslateMessage(&message);
        DispatchMessageW(&message);
    }
    g_childLog.close();
    return 0;
}

// ---------------------------------------------------------------------------------------------
// Where the button is, and what the icons look like on it

Picture Crop(const Picture& picture, const Box& of, const Box& part) {
    Picture cropped(static_cast<size_t>(part.width) * static_cast<size_t>(part.height));
    for (int y = 0; y < part.height; ++y) {
        const size_t from =
            static_cast<size_t>(part.top - of.top + y) * static_cast<size_t>(of.width) +
            static_cast<size_t>(part.left - of.left);
        memcpy(cropped.data() + static_cast<size_t>(y) * static_cast<size_t>(part.width),
               picture.data() + from, static_cast<size_t>(part.width) * sizeof(uint32_t));
    }
    return cropped;
}

// A session can show nothing, at its beginning or later: every picture of its screen is black
// all over then.
bool OfOneColor(const Picture& picture) {
    return std::ranges::all_of(picture, [&](uint32_t pixel) {
        return (pixel & 0xFFFFFF) == (picture.front() & 0xFFFFFF);
    });
}

// Until the button of the window before has gone: the next one comes to the same place only
// then.
bool WaitForEmpty() {
    const double until = Now() + 5000;
    double apart = 0;
    do {
        apart = Far(Grab(g_button), g_empty, nullptr);
        if (apart < 1) {
            return true;
        }
        Wait(50);
    } while (Now() < until);
    Log(std::format("the place of the button is not as it was without a window: {:.1f} apart",
                    apart));
    return apart < kSame / 2;
}

bool FindTheButton(const std::filesystem::path& folder) {
    const HWND taskbar = FindWindowW(L"Shell_TrayWnd", nullptr);
    RECT place{};
    if (!taskbar || !GetWindowRect(taskbar, &place)) {
        Log("there is no taskbar");
        return false;
    }
    place.left = std::max<LONG>(place.left, 0);
    place.top = std::max<LONG>(place.top, 0);
    place.right = std::min<LONG>(place.right, g_width);
    place.bottom = std::min<LONG>(place.bottom, g_height);
    g_taskbar = {place.left, place.top, place.right - place.left, place.bottom - place.top};
    if (g_taskbar.width <= 0 || g_taskbar.height <= 0) {
        Log(std::format("the taskbar is not on the screen: {}", opening::Text(place)));
        return false;
    }
    Park();
    Wait(300);
    // A session that has just begun can show nothing: its screen is black all over then, and
    // so is every picture of it.
    const double begun = Now();
    Picture before = Grab(g_taskbar);
    while (OfOneColor(before) && Now() - begun < 30000) {
        Wait(500);
        before = Grab(g_taskbar);
    }
    if (OfOneColor(before)) {
        Log("the taskbar is of one color in the pictures of the screen: the session shows "
            "nothing");
        return false;
    }
    if (Now() - begun > 1000) {
        Log(std::format("the screen showed nothing for {:.0f} ms", Now() - begun));
    }

    // A window whose icons are all of one color, which nothing else on the taskbar has.
    ChildWords words;
    words.icon = L"magenta";
    words.classIcon = L"same";
    words.life = 2600;
    const Started child = StartChild(folder, words);
    if (!child.process) {
        return false;
    }
    const HWND window = WaitForWindow(child.id, {kWindowClass}, 10000);
    Wait(1800);
    const Picture with = Grab(g_taskbar);
    WaitForSingleObject(child.process, 10000);
    CloseHandle(child.process);
    Save(with, g_taskbar, g_out / L"taskbar.png");
    if (!window) {
        Log("the window of the probe did not come");
        return false;
    }
    int left = g_taskbar.width;
    int top = g_taskbar.height;
    int right = -1;
    int bottom = -1;
    int count = 0;
    for (int y = 0; y < g_taskbar.height; ++y) {
        for (int x = 0; x < g_taskbar.width; ++x) {
            const uint32_t pixel =
                with[static_cast<size_t>(y) * static_cast<size_t>(g_taskbar.width) +
                     static_cast<size_t>(x)];
            if (((pixel >> 16) & 255) > 200 && ((pixel >> 8) & 255) < 80 && (pixel & 255) > 200) {
                left = std::min(left, x);
                top = std::min(top, y);
                right = std::max(right, x);
                bottom = std::max(bottom, y);
                ++count;
            }
        }
    }
    const int width = right - left + 1;
    const int height = bottom - top + 1;
    if (count < 64 || width < 12 || width > 256 || std::abs(width - height) > 3 ||
        count * 100 < width * height * 85) {
        Log(
            std::format("the icon of the window was not found on the taskbar: {} pixels of its "
                        "color, in {} by {}. See taskbar.png",
                        count, width, height));
        return false;
    }
    g_icon = {g_taskbar.left + left, g_taskbar.top + top, width, height};
    const int buttonLeft = std::max(g_taskbar.left, g_icon.left - width / 2);
    const int buttonTop = std::max(g_taskbar.top, g_icon.top - height / 2);
    const int buttonRight =
        std::min(g_taskbar.left + g_taskbar.width, g_icon.left + width + width / 2);
    const int buttonBottom =
        std::min(g_taskbar.top + g_taskbar.height, g_icon.top + height + height / 2);
    g_button = {buttonLeft, buttonTop, buttonRight - buttonLeft, buttonBottom - buttonTop};
    g_empty = Crop(before, g_taskbar, g_button);
    Log(
        std::format("the taskbar is at {}, and the icon of a new button at ({},{}), {} by {} "
                    "pixels",
                    opening::Text(place), g_icon.left, g_icon.top, width, height));
    return WaitForEmpty();
}

// What the button looks like with this icon: a window that has it for itself and for its
// class shows it, first in front, and then behind while its button flashes. The pixels that
// are the same in both are those of the icon, and only they are compared later: the button of
// a window that is behind or flashes has another color around its icon.
bool Refer(const std::filesystem::path& folder, const std::string& kind, const wchar_t* icon) {
    ChildWords words;
    words.icon = icon;
    words.classIcon = L"same";
    words.life = 4000;
    words.flash = 1800;
    Park();
    const Started child = StartChild(folder, words);
    if (!child.process) {
        return false;
    }
    const HWND window = WaitForWindow(child.id, {kWindowClass}, 10000);
    const double seen = Now();
    Reference reference;
    reference.kind = kind;
    Picture other;
    double farthest = 0;
    if (window) {
        WaitUntil(seen + 1500);
        reference.picture = Grab(g_button);
        while (Now() < seen + 3700) {
            Picture now = Grab(g_button);
            const double apart = Far(now, reference.picture, nullptr);
            if (apart > farthest) {
                farthest = apart;
                other = std::move(now);
            }
            Wait(30);
        }
    }
    WaitForSingleObject(child.process, 10000);
    CloseHandle(child.process);
    if (!window) {
        Log(std::format("the window with the icon \"{}\" did not come", kind));
        return false;
    }
    reference.compared.assign(reference.picture.size(), 1);
    const int all = g_icon.width * g_icon.height;
    int compared = all;
    // A button that did not change its look has every pixel compared.
    if (farthest >= 2) {
        compared = 0;
        const int left = g_icon.left - g_button.left;
        const int top = g_icon.top - g_button.top;
        for (int y = top; y < top + g_icon.height; ++y) {
            for (int x = left; x < left + g_icon.width; ++x) {
                const size_t at = static_cast<size_t>(y) * static_cast<size_t>(g_button.width) +
                                  static_cast<size_t>(x);
                const uint32_t a = reference.picture[at];
                const uint32_t b = other[at];
                const bool same =
                    std::abs(static_cast<int>((a >> 16) & 255) -
                             static_cast<int>((b >> 16) & 255)) <= 8 &&
                    std::abs(static_cast<int>((a >> 8) & 255) - static_cast<int>((b >> 8) & 255)) <=
                        8 &&
                    std::abs(static_cast<int>(a & 255) - static_cast<int>(b & 255)) <= 8;
                reference.compared[at] = same ? 1 : 0;
                compared += same;
            }
        }
    }
    Save(reference.picture, g_button, g_out / std::format("reference-{}.png", kind));
    Save(other, g_button, g_out / std::format("reference-{}-other.png", kind));
    const double fromEmpty = Far(reference.picture, g_empty, nullptr);
    Log(
        std::format("the icon \"{}\": {} of its {} pixels are compared. The other look of its "
                    "button is {:.1f} apart, and the place without a button {:.1f}",
                    kind, compared, all, farthest, fromEmpty));
    if (fromEmpty < kSame || compared * 10 < all) {
        Log(std::format("the icon \"{}\" cannot be known by that", kind));
        return false;
    }
    g_references.push_back(std::move(reference));
    return WaitForEmpty();
}

// Two icons that look alike where they are compared cannot be told apart.
bool ReferencesDiffer() {
    bool differ = true;
    for (const Reference& a : g_references) {
        for (const Reference& b : g_references) {
            if (&a == &b) {
                continue;
            }
            const double apart = Far(b.picture, a.picture, &a.compared);
            if (&a < &b) {
                Log(std::format("the icons \"{}\" and \"{}\" are {:.1f} apart", a.kind, b.kind,
                                apart));
            }
            if (apart < 2 * kSame) {
                Log(std::format("the icon \"{}\" cannot be told from \"{}\"", b.kind, a.kind));
                differ = false;
            }
        }
    }
    return differ;
}

void LogHowFar() {
    Log(std::format("the pictures that were taken for an icon were {:.1f} from it at most",
                    g_farthestSame));
    if (g_nearestOther < 1000) {
        Log(std::format("the others were {:.1f} from the nearest icon at least", g_nearestOther));
    }
    if (g_longestCopy > 0) {
        Log(std::format("copying the button from the screen took {:.1f} ms at most",
                        g_longestCopy.load()));
    }
    if (!g_between.empty()) {
        std::vector<double> sorted = g_between;
        std::ranges::sort(sorted);
        const auto longer = std::ranges::count_if(sorted, [](double gap) { return gap > kBlind; });
        Log(std::format(
            "a picture of the button came {:.0f} ms after the one before in the "
            "median, within {:.0f} ms in nine of ten, and after more than {:.0f} ms "
            "{} times of {}",
            sorted[sorted.size() / 2], sorted[std::min(sorted.size() - 1, sorted.size() * 9 / 10)],
            kBlind, longer, sorted.size()));
    }
}

// ---------------------------------------------------------------------------------------------
// The program: does its thread answer, and where is it when it does not?

int g_dumps = 0;
int g_dumpsAllowed = 0;
// How often the thread of the program was asked, to say what "again and again" was worth.
int g_questions = 0;
double g_questionTime = 0;

// The libraries of this Windows, which a debugger needs to read a dump of it on another one.
void CopyTheLibraries() {
    wchar_t system[MAX_PATH]{};
    GetSystemDirectoryW(system, MAX_PATH);
    std::error_code error;
    std::filesystem::create_directories(g_out / L"system", error);
    for (const wchar_t* name :
         {L"ntdll", L"win32u", L"user32", L"kernel32", L"kernelbase", L"combase", L"imm32",
          L"msctf", L"dwmapi", L"uxtheme", L"comctl32", L"gdi32", L"gdi32full"}) {
        const std::wstring file = std::wstring(name) + L".dll";
        std::filesystem::copy_file(std::filesystem::path(system) / file, g_out / L"system" / file,
                                   std::filesystem::copy_options::skip_existing, error);
    }
}

void Dump(DWORD id, const std::wstring& name) {
    const HANDLE process =
        OpenProcess(PROCESS_QUERY_INFORMATION | PROCESS_VM_READ | PROCESS_DUP_HANDLE, FALSE, id);
    if (!process) {
        Log(std::format("no dump, the program cannot be read: {}", GetLastError()));
        opening::Fail(opening::kNotSlowed);
        return;
    }
    const HANDLE file =
        CreateFileW((g_out / name).c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, 0, nullptr);
    const auto what =
        static_cast<MINIDUMP_TYPE>(MiniDumpWithThreadInfo | MiniDumpWithIndirectlyReferencedMemory);
    if (file == INVALID_HANDLE_VALUE ||
        !MiniDumpWriteDump(process, id, file, what, nullptr, nullptr, nullptr)) {
        Log(std::format("no dump: {:x}", GetLastError()));
        opening::Fail(opening::kNotSlowed);
    }
    if (file != INVALID_HANDLE_VALUE) {
        CloseHandle(file);
    }
    CloseHandle(process);
}

// Asks the thread of a window for an answer again and again, and notes when that took more
// than 10 ms. With dumps, it has the memory of the program and of Explorer written when an
// answer has not come for 90 ms: they say where the two threads were.
class Ping {
public:
    Ping(HWND window, bool dumps) : window_(window) {
        late_.reserve(10000);
        asker_ = std::thread([this] {
            SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_HIGHEST);
            const double begun = Now();
            int questions = 0;
            while (!end_) {
                const double asked = Now();
                since_ = asked;
                DWORD_PTR result = 0;
                SendMessageTimeoutW(window_, WM_NULL, 0, 0, SMTO_NORMAL, 20000, &result);
                const double answered = Now();
                since_ = 0;
                ++questions;
                if (answered - asked > 10) {
                    late_.emplace_back(asked, answered);
                }
                Wait(1);
            }
            g_questions += questions;
            g_questionTime += Now() - begun;
        });
        if (dumps) {
            dumper_ = std::thread([this] {
                bool done = false;
                while (!end_) {
                    const double since = since_;
                    if (!done && since != 0 && g_dumps < g_dumpsAllowed && Now() - since > 90) {
                        done = true;
                        const int number = ++g_dumps;
                        const double at = Now();
                        DWORD program = 0;
                        DWORD shell = 0;
                        const DWORD thread = GetWindowThreadProcessId(window_, &program);
                        const DWORD taskbar = GetWindowThreadProcessId(
                            FindWindowW(L"Shell_TrayWnd", nullptr), &shell);
                        Dump(program, std::format(L"dump-{}-program.dmp", number));
                        const double first = Now() - at;
                        Dump(shell, std::format(L"dump-{}-explorer.dmp", number));
                        if (number == 1) {
                            CopyTheLibraries();
                        }
                        Log(std::format(
                            "dump {} after {:.0f} ms without an answer: it took "
                            "{:.0f} ms for the program and {:.0f} ms for Explorer. "
                            "The thread of the windows is {:x}, that of the taskbar "
                            "{:x}",
                            number, at - since, first, Now() - at - first, thread, taskbar));
                    }
                    Wait(5);
                }
            });
        }
    }

    // When an answer took long: asked and answered, in the time of Now.
    std::vector<std::pair<double, double>> Stop() {
        end_ = true;
        asker_.join();
        if (dumper_.joinable()) {
            dumper_.join();
        }
        return std::move(late_);
    }

private:
    HWND window_;
    std::atomic<bool> end_ = false;
    std::atomic<double> since_ = 0;
    std::vector<std::pair<double, double>> late_;
    std::thread asker_;
    std::thread dumper_;
};

HWND MainOf(DWORD process) {
    HWND window = nullptr;
    while ((window = FindWindowExW(nullptr, window, L"PolarPins.Main", nullptr)) != nullptr) {
        DWORD owner = 0;
        GetWindowThreadProcessId(window, &owner);
        if (owner == process) {
            return window;
        }
    }
    return nullptr;
}

// Makes so many photos of the five that a new profile has: copies of their pictures under
// other names, and of their records with other places. The program has to be closed.
bool MorePhotos(const std::filesystem::path& profile, int count) {
    const std::filesystem::path list = profile / L"photos.ini";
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
    // The records of the photos begin with a number in brackets.
    std::wstring head;
    std::vector<std::vector<std::wstring>> records;
    for (size_t from = 0; from < text.size();) {
        size_t end = text.find(L'\n', from);
        end = end == std::wstring::npos ? text.size() : end + 1;
        const std::wstring line = text.substr(from, end - from);
        if (line.size() > 1 && line[0] == L'[' && line[1] >= L'0' && line[1] <= L'9') {
            records.emplace_back();
        } else if (records.empty()) {
            head += line;
        } else {
            records.back().push_back(line);
        }
        from = end;
    }
    if (records.empty()) {
        return false;
    }
    std::wstring all = head;
    std::error_code error;
    for (int i = 0; i < count; ++i) {
        all += std::format(L"[{:05}]\r\n", i + 1);
        for (const std::wstring& line : records[static_cast<size_t>(i) % records.size()]) {
            if (line.starts_with(L"Picture=")) {
                std::wstring old = line.substr(8);
                while (!old.empty() && (old.back() == L'\n' || old.back() == L'\r')) {
                    old.pop_back();
                }
                const std::wstring name =
                    std::format(L"p{:03}{}", i, std::filesystem::path(old).extension().wstring());
                std::filesystem::copy_file(profile / L"images" / old, profile / L"images" / name,
                                           std::filesystem::copy_options::overwrite_existing,
                                           error);
                if (error) {
                    return false;
                }
                all += L"Picture=" + name + L"\r\n";
            } else if (line.starts_with(L"OrderNum=")) {
                all += std::format(L"OrderNum={}\r\n", i);
            } else if (line.starts_with(L"Position.X=")) {
                all +=
                    std::format(L"Position.X={}\r\n", 200 + (i * 137) % std::max(1, g_width - 460));
            } else if (line.starts_with(L"Position.Y=")) {
                all +=
                    std::format(L"Position.Y={}\r\n", 200 + (i * 71) % std::max(1, g_height - 540));
            } else {
                all += line;
            }
        }
    }
    std::ofstream out(list, std::ios::binary | std::ios::trunc);
    out.write("\xFF\xFE", 2);
    out.write(reinterpret_cast<const char*>(all.data()),
              static_cast<std::streamsize>(all.size() * sizeof(wchar_t)));
    out.close();
    return !out.fail();
}

struct Plan {
    std::wstring window = L"manager";
    int rounds = 10;
    bool fresh = false;
    std::wstring gesture = L"none";
    int watch = 2500;
    int hold = 10600;
    int threads = 0;
    int photos = 5;
    int dumps = 0;
};

const char* MessageName(UINT message) {
    switch (message) {
        case WM_GETICON:
            return "WM_GETICON";
        case WM_SETICON:
            return "WM_SETICON";
        case WM_SHOWWINDOW:
            return "WM_SHOWWINDOW";
        case WM_DPICHANGED:
            return "WM_DPICHANGED";
        default:
            return nullptr;
    }
}

void OfProgram(const std::filesystem::path& folder, const Plan& plan) {
    opening::Program program(folder);
    const std::wstring words = L"--language=english --no-sounds";
    const bool first = plan.gesture == L"first";
    const bool early = plan.gesture == L"early";
    const bool fresh = plan.fresh || first || early;
    const WORD command =
        polarpins::ui::CommandId(plan.window == L"manager" ? polarpins::ui::Command::PhotoManager
                                 : plan.window == L"crop"  ? polarpins::ui::Command::Crop
                                                           : polarpins::ui::Command::Properties);
    const LONG hold = plan.hold > 1 ? plan.hold : 0;
    Log(std::format(
        "the program: {}, {} openings, {}, gesture {}, watched for {} ms, {}, {} busy threads, {}, "
        "{} dumps at most",
        Narrow(plan.window), plan.rounds, fresh ? "a start before each" : "one start",
        Narrow(plan.gesture), plan.watch,
        plan.hold == 0   ? "no hook"
        : plan.hold == 1 ? "a hook that only takes notes"
        : hold >= taskbar_icon::kAtTheQuestion
            ? std::format("held up for {} ms at the question of the taskbar",
                          hold % taskbar_icon::kAtTheQuestion)
            : std::format("held up for {} ms as soon as the window can be seen", hold),
        plan.threads,
        first ? std::string("the photos of a first start") : std::format("{} photos", plan.photos),
        plan.dumps));
    if (!first) {
        // A new profile gets five photos, and the window of a first start. So the program is
        // started once and closed before anything is looked at.
        if (!program.Start(words)) {
            program.Quit();
            return;
        }
        program.Quit();
        // The window of the first start had a button, which takes a moment to go.
        WaitForEmpty();
        if (plan.photos != 5 && !MorePhotos(program.profile(), plan.photos)) {
            Log("the list of the photos could not be changed");
            opening::Fail(opening::kNoPhotos);
            return;
        }
    }

    Shared* shared = nullptr;
    HMODULE library = nullptr;
    HOOKPROC returned = nullptr;
    if (plan.hold > 0) {
        wchar_t self[MAX_PATH]{};
        GetModuleFileNameW(nullptr, self, MAX_PATH);
        // By its whole path: this program looks for libraries in System32 only.
        const std::filesystem::path file = std::filesystem::path(self).parent_path() / kHookFile;
        shared = taskbar_icon::OpenShared();
        library = LoadLibraryW(file.c_str());
        returned =
            library ? reinterpret_cast<HOOKPROC>(GetProcAddress(library, "Returned")) : nullptr;
        if (!shared || !returned) {
            Log(std::format("the hook cannot be used: {} has to be beside the probe ({})",
                            Narrow(kHookFile), GetLastError()));
            opening::Fail(opening::kNotSlowed);
            return;
        }
        shared->hold = hold;
    }
    for (int i = 0; i < plan.threads; ++i) {
        std::thread([] {
            SetThreadAffinityMask(GetCurrentThread(), 2);
            volatile unsigned n = 0;
            for (;;) {
                n = n + 1;
            }
        }).detach();
    }
    g_dumpsAllowed = plan.dumps;

    HHOOK hook = nullptr;
    HWND main = nullptr;
    const auto start = [&]() -> bool {
        if (first) {
            // The profile of the copy that this probe was given, in the session of the tool.
            std::error_code error;
            std::filesystem::remove_all(program.profile(), error);
            std::filesystem::create_directories(program.profile(), error);
        }
        if (!program.Begin(words)) {
            return false;
        }
        if (plan.threads > 0 && !SetProcessAffinityMask(program.process(), 2)) {
            Log(std::format("the program could not be put on one processor: {}", GetLastError()));
            opening::Fail(opening::kNotSlowed);
        }
        const double until = Now() + 20000;
        main = nullptr;
        while (!main && Now() < until) {
            main = MainOf(program.id());
            if (!main) {
                Wait(1);
            }
        }
        if (!main) {
            Log("the program has no main window");
            opening::Fail(opening::kNoProgram);
            return false;
        }
        if (!first && !early) {
            int photos = 0;
            for (int i = 0; i < 400 && photos != plan.photos; ++i) {
                Wait(50);
                photos = Find(program.id(), {L"PolarPins.Photo"}).count;
            }
            if (photos != plan.photos) {
                Log(std::format("{} photos of {} came", photos, plan.photos));
                opening::Fail(opening::kNoPhotos);
                return false;
            }
        }
        if (returned) {
            // Never for a thread of 0, which is every thread of the desktop.
            const DWORD thread = GetWindowThreadProcessId(main, nullptr);
            hook = thread != 0 ? SetWindowsHookExW(WH_CALLWNDPROCRET, returned, library, thread)
                               : nullptr;
            if (!hook) {
                Log(std::format("the hook was not set: {}", GetLastError()));
                opening::Fail(opening::kNotSlowed);
                return false;
            }
        }
        if (!first && !early) {
            Wait(300);
        }
        return true;
    };
    const auto stop = [&] {
        if (hook) {
            UnhookWindowsHookEx(hook);
            hook = nullptr;
        }
        program.Quit();
    };

    const int dpi = static_cast<int>(GetDpiForSystem());
    std::map<std::string, int> keys;
    std::vector<double> seenAfter;
    std::vector<double> answeredAfter;
    std::vector<double> longestPause;
    int openings = 0;
    int missing = 0;
    int skipped = 0;
    int ofWindows = 0;
    int ofWindowsAtEnd = 0;
    int unknownAtEnd = 0;
    int askedAgain = 0;
    int notHeld = 0;
    int blindOpenings = 0;
    bool running = false;
    for (int round = 1; round <= plan.rounds; ++round) {
        Park();
        // A button that is there already would be taken for that of this opening. Before a
        // start of the program: the window of a first start has its button at once.
        if (const Picture place = Grab(g_button); Far(place, g_empty, nullptr) >= kSame / 2) {
            Log(std::format("round {}: {} before the opening", round,
                            OfOneColor(place)
                                ? "the pictures of the screen are of one color: the session shows "
                                  "nothing"
                                : "the place of the button is not empty"));
            ++skipped;
            opening::Fail(kNoButton);
            // The next round finds the same if the button does not go.
            WaitForEmpty();
            continue;
        }
        // The window of a first start comes by itself, as soon as the program has started.
        double posted = 0;
        if (first) {
            g_watcher.Start();
            posted = Now();
        }
        if (fresh || round == 1) {
            running = start();
            if (!running) {
                if (first) {
                    g_watcher.Stop();
                }
                stop();
                break;
            }
        }
        if (plan.gesture == L"menu") {
            // What a right click on the icon in the notification area tells the program.
            PostMessageW(main, kTrayMessage,
                         static_cast<WPARAM>(MAKELONG(g_width * 85 / 100, g_height * 965 / 1000)),
                         WM_CONTEXTMENU);
            Wait(1500);
            PostMessageW(main, WM_CANCELMODE, 0, 0);
            Wait(400);
        }
        // A window that is open already would be taken for the one that the command opens:
        // the one of the round before, or one that the program has opened by itself.
        if (const HWND open =
                first ? nullptr
                      : Find(program.id(), {L"PolarPins.Sdi", L"PolarPins.Dialog"}).window) {
            Log(std::format("round {}: a window of the program is open before the command", round));
            ++skipped;
            opening::Fail(opening::kNoWindow);
            PostMessageW(open, WM_CLOSE, 0, 0);
            Wait(500);
            if (fresh) {
                stop();
                running = false;
            }
            continue;
        }
        // What the hook has noted before this moment is of another opening.
        const double reset = Now();
        if (shared) {
            shared->count = 0;
            shared->held = 0;
        }
        if (!first) {
            g_watcher.Start();
        }
        if (early) {
            Wait(200 + (round * 173) % 1700);
        }
        Ping ping(main, plan.dumps > 0);
        Wait(5);
        if (!first) {
            posted = Now();
            PostMessageW(main, kDeferredCommand, command, plan.window == L"manager" ? 0 : 1);
        }
        const HWND window =
            WaitForWindow(program.id(), {L"PolarPins.Sdi", L"PolarPins.Dialog"}, 8000);
        const double seen = Now();
        if (!window) {
            ping.Stop();
            g_watcher.Stop();
            Log(std::format("round {}: no window", round));
            ++missing;
            opening::Fail(opening::kNoWindow);
            if (fresh) {
                stop();
                running = false;
            }
            continue;
        }

        std::string clicks;
        const bool manager = plan.window == L"manager" && !first;
        const bool withClicks = plan.gesture == L"clicks" || plan.gesture == L"menu";
        if (withClicks || plan.gesture == L"title" || plan.gesture == L"hold") {
            const auto press = [&](DWORD flag, const char* name) {
                clicks += std::format(" {} {:.0f}", name, Now() - posted);
                Button(flag);
            };
            const auto click = [&](int x, int y, int held) {
                Move(x - 6, y);
                Move(x, y);
                Wait(250);
                press(MOUSEEVENTF_LEFTDOWN, "down");
                Wait(held);
                press(MOUSEEVENTF_LEFTUP, "up");
            };
            WaitUntil(seen + (withClicks ? 25 : 1200));
            if (manager) {
                // Where the script for the pictures of the Store puts the Photo Manager, on a
                // screen of any size.
                SetWindowPos(window, nullptr, g_width * 43 / 100, g_height * 14 / 100,
                             g_width * 52 / 100, g_height * 70 / 100,
                             SWP_NOZORDER | SWP_NOACTIVATE);
            }
            RECT place{};
            // A window that has gone meanwhile has no place, and gets no click.
            const bool there = GetWindowRect(window, &place) != FALSE;
            if (there) {
                click((place.left + place.right) / 2, place.top + MulDiv(15, dpi, 96),
                      plan.gesture == L"hold" ? 900 : 60);
                for (int i = 0; i < 60 && GetForegroundWindow() != window; ++i) {
                    Wait(50);
                }
                clicks += std::format(" in front {:.0f}", Now() - posted);
            } else {
                clicks += " none, the window has gone";
            }
            // Into the list of the Photo Manager. In another window, a click there could open
            // something.
            if (there && withClicks && manager) {
                click(place.left + (place.right - place.left) * 58 / 100,
                      place.top + (place.bottom - place.top) * 28 / 100, 60);
                Park();
            }
        }
        WaitUntil(seen + plan.watch);
        const std::vector<Change> changes = g_watcher.Stop();
        const std::vector<std::pair<double, double>> late = ping.Stop();
        const bool inFront = GetForegroundWindow() == window;

        ++openings;
        const Told told = Tell(changes, seen, seen + plan.watch);
        ofWindows += told.ofWindows;
        ofWindowsAtEnd += told.last == kOfWindows;
        const bool known = KnownAtTheEnd(told);
        if (!known) {
            ++unknownAtEnd;
            opening::Fail(kNoButton);
        }
        ++keys[told.key.empty() ? "no icon" : told.key];
        Keep(changes, told, seen, round, told.ofWindows || !known);

        std::string lines = std::format("round {}: seen after {:.1f} ms, in front {}\n", round,
                                        seen - posted, inFront);
        std::string pauses;
        double answered = 0;
        double longest = 0;
        for (const auto& [from, to] : late) {
            if (to <= posted) {
                continue;
            }
            pauses += std::format(" {:.0f}+{:.0f}", from - posted, to - from);
            // Those that belong to the opening, as the script of 2026-12 counted them: begun
            // within 250 ms of the command, or of the moment when the window of a first
            // start was seen.
            if (from - (first ? seen : posted) < 250) {
                answered = std::max(answered, to - posted);
                longest = std::max(longest, to - from);
            }
        }
        seenAfter.push_back(seen - posted);
        answeredAfter.push_back(answered);
        longestPause.push_back(longest);
        lines += std::format("    no answer:{}\n", pauses.empty() ? " never" : pauses);
        if (!clicks.empty()) {
            lines += std::format("    clicks:{}\n", clicks);
        }
        lines += std::format("    the button: {}\n", told.steps);
        // From the command to the end of the watching: not what was before or comes after.
        const Watcher::Gap gap = g_watcher.Blind(posted, seen + plan.watch);
        if (gap.length > kBlind) {
            ++blindOpenings;
            lines += std::format("    not looked at for {:.0f} ms, until {:.0f}\n", gap.length,
                                 Whole(gap.until - seen));
        }
        if (shared) {
            LARGE_INTEGER frequency;
            QueryPerformanceFrequency(&frequency);
            const auto at = [&](const Event& event) {
                return static_cast<double>(event.at) * 1000.0 /
                           static_cast<double>(frequency.QuadPart) -
                       posted;
            };
            const LONG all = shared->count;
            const LONG count = std::min(all, taskbar_icon::kEvents);
            double before = 0;
            double pause = 0;
            double pauseUntil = 0;
            int questions = 0;
            for (LONG i = 0; i < count; ++i) {
                const Event& event = shared->events[i];
                // The hook counts a message before it notes it: the last place can still
                // have a message of an opening before.
                if (at(event) + posted < reset) {
                    continue;
                }
                questions += event.message == WM_GETICON && event.sent != 0;
                if (at(event) < 1500 && at(event) - before > pause) {
                    pause = at(event) - before;
                    pauseUntil = at(event);
                }
                before = at(event);
                if (const char* name = MessageName(event.message)) {
                    lines += std::format("    {:8.1f} {} {} {:x}, {:x} -> {:x}\n", at(event), name,
                                         event.sent != 0 ? "from outside" : "of its own",
                                         static_cast<unsigned long long>(event.wParam),
                                         static_cast<unsigned long long>(event.lParam),
                                         static_cast<unsigned long long>(event.result));
                }
            }
            // With the hook that only takes notes: every message around a long pause, to see
            // what the thread was at.
            if (plan.hold == 1) {
                for (const auto& [from, to] : late) {
                    if (from <= posted || to - from <= 150) {
                        continue;
                    }
                    for (LONG i = 0; i < count; ++i) {
                        const Event& event = shared->events[i];
                        if (at(event) > from - posted - 120 && at(event) < to - posted + 60) {
                            lines += std::format("        {:8.1f} 0x{:x} {} {:x}, {:x}\n",
                                                 at(event), event.message,
                                                 event.sent != 0 ? "from outside" : "of its own",
                                                 static_cast<unsigned long long>(event.wParam),
                                                 static_cast<unsigned long long>(event.lParam));
                        }
                    }
                }
            }
            askedAgain += questions > 1;
            // A hold that did not happen would look like a program that needs none. The hook
            // is set for a thread, and Windows loads its DLL there only when a message comes.
            if (all == 0) {
                lines += "    the hook saw no message of the window\n";
                ++notHeld;
                opening::Fail(opening::kNotSlowed);
            } else if (hold != 0 && shared->held == 0) {
                lines += "    the thread was not held up\n";
                ++notHeld;
                opening::Fail(opening::kNotSlowed);
            }
            lines += std::format(
                "    {} messages, the longest pause between two {:.1f} ms, until "
                "{:.1f}\n",
                all, pause, pauseUntil);
        }
        opening::LogLines(lines);

        PostMessageW(window, WM_CLOSE, 0, 0);
        for (int i = 0; i < 100 && IsWindowVisible(window); ++i) {
            Wait(20);
        }
        Wait(400);
        if (fresh || round == plan.rounds) {
            stop();
            running = false;
            Wait(300);
        }
        WaitForEmpty();
    }
    if (running) {
        stop();
    }

    Log(std::format("{} openings, no window {} times, and {} rounds that did not begin", openings,
                    missing, skipped));
    Log(
        std::format("the icon of Windows on the button in {} of them, and until the end in {}. "
                    "No icon that the probe knows at the end in {}",
                    ofWindows, ofWindowsAtEnd, unknownAtEnd));
    for (const auto& [key, count] : keys) {
        Log(std::format("  {:4} of {}: {}", count, openings, key));
    }
    Log(
        std::format("the button was not looked at for more than {:.0f} ms at a time in {} of "
                    "them: an icon that came and went meanwhile was not seen",
                    kBlind, blindOpenings));
    if (shared) {
        Log(
            std::format("a window was asked for its icon from outside more than once in {} of "
                        "them",
                        askedAgain));
        Log(hold != 0 ? std::format("the thread was held up in {} of them", openings - notHeld)
                      : std::format("the hook saw the messages of the window in {} of them",
                                    openings - notHeld));
    }
    if (openings > 0) {
        std::vector<double> sorted = answeredAfter;
        std::ranges::sort(sorted);
        Log(std::format(
            "seen {:.0f} ms after {} in the median. The thread answered again after "
            "{:.0f} ms in the median, and after {:.0f} ms in nine of ten. Its longest pause: "
            "{:.0f} ms in the median, {:.0f} ms at most",
            Median(seenAfter), first ? "the start of the program" : "the command",
            Median(answeredAfter), sorted[std::min(sorted.size() - 1, sorted.size() * 9 / 10)],
            Median(longestPause), *std::ranges::max_element(longestPause)));
    }
    if (g_questions > 0) {
        Log(std::format("the thread was asked {} times, every {:.1f} ms in the mean", g_questions,
                        g_questionTime / g_questions));
    }
}

// ---------------------------------------------------------------------------------------------
// Windows of the probe: what does the taskbar make of a window that is busy, or has no icon?

void OfWindows(const std::filesystem::path& folder, int rounds, int watch,
               const std::vector<std::wstring>& cases) {
    int number = 0;
    int windows = 0;
    int blindWindows = 0;
    for (const std::wstring& one : cases) {
        ChildWords words;
        int classIcon = 0;
        wchar_t when[16]{};
        const int read = swscanf_s(one.c_str(), L"%d:%d:%15[a-z]:%d:%d", &words.busy, &classIcon,
                                   when, 16u, &words.slow, &words.which);
        words.when = when;
        if (read < 3 || (words.when != L"before" && words.when != L"after" &&
                         words.when != L"none" && words.when != L"zero")) {
            Log(std::format("not a case: {}", Narrow(one)));
            opening::Fail(opening::kBadCommandLine);
            continue;
        }
        words.classIcon = classIcon != 0 ? L"blue" : L"none";
        words.life = watch;
        std::map<std::string, int> keys;
        for (int round = 1; round <= rounds; ++round) {
            ++number;
            Park();
            const double begun = Now();
            g_watcher.Start();
            const Started child = StartChild(folder, words);
            const HWND window =
                child.process ? WaitForWindow(child.id, {kWindowClass}, 8000) : nullptr;
            const double seen = Now();
            // The window closes 300 ms later. A picture from after this moment is not told:
            // its copying can have taken longer than that.
            const double until = seen + watch - 300 + words.busy;
            if (window) {
                WaitUntil(until);
            }
            const std::vector<Change> changes = g_watcher.Stop();
            if (child.process) {
                WaitForSingleObject(child.process, 20000);
                CloseHandle(child.process);
            }
            if (!window) {
                Log(std::format("round {}: no window", number));
                opening::Fail(opening::kNoWindow);
                continue;
            }
            const Told told = Tell(changes, seen, until);
            const bool known = KnownAtTheEnd(told);
            if (!known) {
                opening::Fail(kNoButton);
            }
            ++keys[told.key.empty() ? "no icon" : told.key];
            Keep(changes, told, seen, number, !known);
            const Watcher::Gap gap = g_watcher.Blind(begun, until);
            ++windows;
            blindWindows += gap.length > kBlind;
            Log(std::format(
                "round {}: busy {} class {} icons {} slow {} which {}: {}{}", number, words.busy,
                classIcon, Narrow(words.when), words.slow, words.which, told.steps,
                gap.length > kBlind ? std::format("; not looked at for {:.0f} ms, until {:.0f}",
                                                  gap.length, Whole(gap.until - seen))
                                    : std::string()));
            WaitForEmpty();
        }
        for (const auto& [key, count] : keys) {
            Log(std::format("  {} {:4} of {}: {}", Narrow(one), count, rounds, key));
        }
    }
    Log(
        std::format("the button was not looked at for more than {:.0f} ms at a time for {} of {} "
                    "windows: an icon that came and went meanwhile was not seen",
                    kBlind, blindWindows, windows));
}

// ---------------------------------------------------------------------------------------------
// What does it cost to read a pixel of a window that is just being shown?

bool g_read = false;
double g_longestRead = 0;
int g_reads = 0;

LRESULT CALLBACK PixelProc(HWND window, UINT message, WPARAM wParam, LPARAM lParam) {
    const LRESULT result = DefWindowProcW(window, message, wParam, lParam);
    if (message == WM_NCPAINT || message == WM_NCACTIVATE) {
        const HDC dc = GetWindowDC(window);
        const RECT row{20, 100, 400, 104};
        const HBRUSH brush = CreateSolidBrush(RGB(243, 243, 243));
        FillRect(dc, &row, brush);
        DeleteObject(brush);
        if (g_read) {
            for (int y = 98; y < 101; ++y) {
                const double from = Now();
                GetPixel(dc, 380, y);
                g_longestRead = std::max(g_longestRead, Now() - from);
                ++g_reads;
            }
        }
        ReleaseDC(window, dc);
    }
    return result;
}

void Pump() {
    MSG message;
    while (PeekMessageW(&message, nullptr, 0, 0, PM_REMOVE)) {
        DispatchMessageW(&message);
    }
}

int Bin(double milliseconds) {
    return milliseconds < 1     ? 0
           : milliseconds < 10  ? 1
           : milliseconds < 50  ? 2
           : milliseconds < 200 ? 3
           : milliseconds < 450 ? 4
           : milliseconds < 550 ? 5
                                : 6;
}

void OfPixels(int windows, bool read, bool noFrame, int open) {
    g_read = read;
    WNDCLASSW windowClass{};
    windowClass.lpfnWndProc = PixelProc;
    windowClass.hInstance = GetModuleHandleW(nullptr);
    windowClass.lpszClassName = L"PolarPinsProbePixel";
    windowClass.hbrBackground = reinterpret_cast<HBRUSH>(COLOR_WINDOW + 1);
    RegisterClassW(&windowClass);
    int shows[7]{};
    int reads[7]{};
    std::string late;
    for (int i = 0; i < windows; ++i) {
        const HWND window = CreateWindowExW(
            WS_EX_APPWINDOW, windowClass.lpszClassName, L"A window of the probe",
            WS_OVERLAPPEDWINDOW, g_width * 12 / 100, g_height * 14 / 100, g_width / 2,
            g_height * 70 / 100, nullptr, nullptr, windowClass.hInstance, nullptr);
        const auto policy = [&](DWORD value) {
            DwmSetWindowAttribute(window, DWMWA_NCRENDERING_POLICY, &value, sizeof(value));
        };
        g_longestRead = 0;
        const double from = Now();
        if (noFrame) {
            policy(DWMNCRP_DISABLED);
        }
        ShowWindow(window, SW_SHOWNORMAL);
        if (noFrame) {
            policy(DWMNCRP_USEWINDOWSTYLE);
        }
        const double showing = Now() - from;
        SetForegroundWindow(window);
        const double shown = Now() - from;
        for (const double until = Now() + open; Now() < until;) {
            Pump();
            Wait(2);
        }
        ++shows[Bin(shown)];
        if (read) {
            ++reads[Bin(g_longestRead)];
        }
        if (shown >= 50 || g_longestRead >= 50) {
            late += std::format(
                "  window {}: its longest read took {:.1f} ms, and it was shown "
                "in {:.1f} ms, {:.1f} of them before it was asked to the front\n",
                i, g_longestRead, shown, showing);
        }
        DestroyWindow(window);
        Pump();
        Wait(60);
    }
    const auto told = [](const int* bins) {
        return std::format(
            "less than 1 ms for {}, less than 10 for {}, less than 50 for {}, less "
            "than 200 for {}, less than 450 for {}, less than 550 for {}, and more "
            "for {}",
            bins[0], bins[1], bins[2], bins[3], bins[4], bins[5], bins[6]);
    };
    Log(std::format("{} windows, {}, {}, {} reads", windows,
                    read ? "with reading" : "without reading",
                    noFrame ? "shown without a frame" : "shown with its frame", g_reads));
    // Until the window was shown and in front, whatever its thread did meanwhile.
    Log("showing a window took " + told(shows));
    if (read) {
        Log("the longest read of a window took " + told(reads));
    }
    if (!late.empty()) {
        opening::LogLines(late);
    }
}

}  // namespace

int wmain(int argc, wchar_t** argv) {
    // The clicks go to whatever is on the screen: never to the desktop of a person. Before
    // anything else, so that no file is written there either.
    if (!probe::InProbeSession()) {
        return probe::kNotInProbeSession;
    }
    const std::wstring mode = argc > 4 ? argv[4] : L"";
    if (mode == L"child") {
        return Child(argc, argv);
    }
    Plan plan;
    int rounds = 0;
    int watch = 0;
    int windows = 0;
    int read = 0;
    int noFrame = 0;
    int open = 0;
    std::vector<std::wstring> cases;
    bool readable = false;
    if (mode == L"program") {
        plan.window = Word(argc, argv, 5, L"manager");
        const std::wstring start = Word(argc, argv, 7, L"reuse");
        plan.fresh = start == L"fresh";
        plan.gesture = Word(argc, argv, 8, L"none");
        // The window of a first start is there before a hook can be: it is not held up, and
        // its profile is the new one.
        const bool ofFirstStart = plan.gesture == L"first";
        static const wchar_t* const gestures[] = {L"none", L"clicks", L"menu", L"title",
                                                  L"hold", L"early",  L"first"};
        readable =
            (plan.window == L"manager" || plan.window == L"crop" || plan.window == L"properties") &&
            (start == L"fresh" || start == L"reuse") &&
            std::ranges::any_of(gestures,
                                [&](const wchar_t* one) { return plan.gesture == one; }) &&
            Number(argc, argv, 6, 10, plan.rounds) && plan.rounds >= 1 &&
            Number(argc, argv, 9, 2500, plan.watch) && plan.watch >= 100 &&
            Number(argc, argv, 10, ofFirstStart ? 0 : 10600, plan.hold) && plan.hold >= 0 &&
            plan.hold < 20000 && Number(argc, argv, 11, 0, plan.threads) && plan.threads >= 0 &&
            plan.threads <= 64 && Number(argc, argv, 12, 5, plan.photos) && plan.photos >= 1 &&
            plan.photos <= 999 && Number(argc, argv, 13, 0, plan.dumps) && plan.dumps >= 0 &&
            plan.dumps <= 50 && !(ofFirstStart && (plan.hold != 0 || plan.photos != 5));
    } else if (mode == L"window") {
        readable = Number(argc, argv, 5, 2, rounds) && rounds >= 1 &&
                   Number(argc, argv, 6, 2500, watch) && watch >= 500;
        for (int i = 7; i < argc; ++i) {
            if (argv[i][0] != 0) {
                cases.emplace_back(argv[i]);
            }
        }
        if (cases.empty()) {
            // What a busy thread costs, what a class with an icon saves, and a window that
            // has no icon, says so, or gets it late.
            cases = {L"0:0:before",   L"200:0:before",  L"400:0:before",
                     L"600:0:before", L"1000:0:before", L"1000:1:before",
                     L"0:0:none",     L"0:0:zero",      L"0:0:after"};
        }
    } else if (mode == L"pixel") {
        readable = Number(argc, argv, 5, 300, windows) && windows >= 1 &&
                   Number(argc, argv, 6, 1, read) && Number(argc, argv, 7, 0, noFrame) &&
                   Number(argc, argv, 8, 120, open) && open >= 1;
    }
    if (!readable) {
        return opening::kBadCommandLine;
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
    g_width = GetSystemMetrics(SM_CXSCREEN);
    g_height = GetSystemMetrics(SM_CYSCREEN);
    Log(std::format("screen {}x{}, dpi {}, processors {}", g_width, g_height, GetDpiForSystem(),
                    std::thread::hardware_concurrency()));
    opening::MinimizeConsoles();
    opening::PressEscape();
    Wait(1500);

    if (mode == L"pixel") {
        OfPixels(windows, read != 0, noFrame != 0, open);
    } else {
        bool ready = FindTheButton(folder) && Refer(folder, kOfWindows, L"windows");
        if (mode == L"program") {
            ready = ready && Refer(folder, kOfProgram, L"program");
        } else {
            ready = ready && Refer(folder, "window", L"green") && Refer(folder, "class", L"blue") &&
                    Refer(folder, "file", L"file");
        }
        if (!ready || !ReferencesDiffer()) {
            opening::Fail(kNoButton);
        } else if (mode == L"program") {
            OfProgram(folder, plan);
        } else {
            OfWindows(folder, rounds, watch, cases);
        }
        LogHowFar();
    }
    Log(std::format("the probe has ended with {}", opening::g_result.load()));
    opening::CloseLog();
    // With the busy threads still at work.
    ExitProcess(static_cast<UINT>(opening::g_result.load()));
}
