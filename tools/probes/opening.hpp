// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#pragma once

// What the probes of a window that opens share: their log, the numbers that they end with,
// the pictures of the screen that Windows puts together while they look, and the portable copy
// of the program that they start. The probe of the button on the taskbar takes the log, the
// numbers and the copy, and looks at the screen in its own way.

#include <windows.h>

#include <d3d11.h>
#include <dxgi1_2.h>
#include <wrl/client.h>

#include <algorithm>
#include <atomic>
#include <cstdint>
#include <cstring>
#include <filesystem>
#include <format>
#include <fstream>
#include <memory>
#include <mutex>
#include <string>
#include <thread>
#include <utility>
#include <vector>

#include "render/gdiplus.hpp"

namespace opening {

// What a probe ends with when it could not do its work: the first of these that happened.
inline constexpr int kBadCommandLine = 2;
inline constexpr int kNoProgram = 4;
inline constexpr int kNoPhotos = 5;
inline constexpr int kNoPictures = 6;
inline constexpr int kNoWindow = 7;
inline constexpr int kNotSlowed = 8;
inline std::atomic<int> g_result{0};

inline void Fail(int result) {
    int none = 0;
    g_result.compare_exchange_strong(none, result);
}

inline std::mutex g_logMutex;
inline std::ofstream g_log;

// The recorder writes from a thread of its own.
inline void Log(const std::string& line) {
    const std::scoped_lock lock(g_logMutex);
    g_log << line << "\n" << std::flush;
}

// Lines that belong together, each with its end.
inline void LogLines(const std::string& lines) {
    const std::scoped_lock lock(g_logMutex);
    g_log << lines << std::flush;
}

// The recorder may still have a line to write: it finds the log closed then.
inline void CloseLog() {
    const std::scoped_lock lock(g_logMutex);
    g_log.close();
}

inline double Now() {
    static const LARGE_INTEGER frequency = [] {
        LARGE_INTEGER f;
        QueryPerformanceFrequency(&f);
        return f;
    }();
    LARGE_INTEGER t;
    QueryPerformanceCounter(&t);
    return static_cast<double>(t.QuadPart) * 1000.0 / static_cast<double>(frequency.QuadPart);
}

inline std::string Text(const RECT& r) {
    return std::format("({},{})-({},{})", r.left, r.top, r.right, r.bottom);
}

// The pixels of a picture belong to whoever has the picture: the recorder keeps the last one
// without copying it, since every copy of a screen costs time in which the next picture waits.
using Pixels = std::shared_ptr<const std::vector<uint32_t>>;

struct Frame {
    double at = 0;
    int missed = 0;  // pictures put together since the one before that were not seen alone
    Pixels pixels;
    const uint32_t* data() const { return pixels->data(); }
};

// The pictures of the screen that DWM puts together, as Desktop Duplication hands them over.
// Not every one of them: when Windows has put together two before the recorder asks again, it
// gets the second, and the number of those that it did not see alone. At 60 pictures a second
// in a session of Remote Desktop, that was one picture in four or five while the recorder went
// over each picture three times, until 2027-01. Since then it is one in ten to one in
// twenty-five for the windows of the program, and fewer for the windows of a probe.
// Where there is no duplication, it looks at the screen again and again, and the probe ends
// with the number for no pictures: those are not the pictures of DWM.
class Recorder {
public:
    void Init() {
        width_ = GetSystemMetrics(SM_CXSCREEN);
        height_ = GetSystemMetrics(SM_CYSCREEN);
        Microsoft::WRL::ComPtr<IDXGIFactory1> factory;
        if (FAILED(CreateDXGIFactory1(IID_PPV_ARGS(&factory)))) {
            return;
        }
        for (UINT a = 0;; ++a) {
            Microsoft::WRL::ComPtr<IDXGIAdapter1> adapter;
            if (factory->EnumAdapters1(a, &adapter) != S_OK) {
                break;
            }
            for (UINT o = 0;; ++o) {
                Microsoft::WRL::ComPtr<IDXGIOutput> output;
                if (adapter->EnumOutputs(o, &output) != S_OK) {
                    break;
                }
                Microsoft::WRL::ComPtr<IDXGIOutput1> output1;
                output.As(&output1);
                device_.Reset();
                context_.Reset();
                if (FAILED(D3D11CreateDevice(adapter.Get(), D3D_DRIVER_TYPE_UNKNOWN, nullptr,
                                             D3D11_CREATE_DEVICE_BGRA_SUPPORT, nullptr, 0,
                                             D3D11_SDK_VERSION, &device_, nullptr, &context_))) {
                    continue;
                }
                const HRESULT result = output1->DuplicateOutput(device_.Get(), &duplication_);
                Log(std::format("adapter {} output {}: DuplicateOutput {:08x}", a, o,
                                static_cast<unsigned>(result)));
                if (SUCCEEDED(result)) {
                    output_ = output1;
                    return;
                }
            }
        }
        Log("no duplication: the screen is looked at with BitBlt");
    }

    // Begins to look, on a thread of its own. False if no picture of the screen came.
    bool Run() {
        std::thread([this] {
            while (duplication_ && Duplicate()) {
                // The access is lost with every change of the screen's mode: begin again.
                duplication_.Reset();
                for (int i = 0; i < 100 && !duplication_; ++i) {
                    Sleep(50);
                    output_->DuplicateOutput(device_.Get(), &duplication_);
                }
                if (lost_ > 2000) {
                    break;
                }
            }
            Look();
        }).detach();
        const double begun = Now();
        const double until = begun + 30000;
        const HWND nudge = CreateWindowExW(WS_EX_TOPMOST | WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE,
                                           L"STATIC", L"", WS_POPUP, width_ - 40, height_ - 140, 20,
                                           20, nullptr, nullptr, nullptr, nullptr);
        for (int i = 0; Now() < until; ++i) {
            // A screen on which nothing changes gives no picture.
            if (i % 20 == 0) {
                ShowWindow(nudge, i % 40 == 0 ? SW_SHOWNOACTIVATE : SW_HIDE);
            }
            if (i > 60) {
                ShowWindow(nudge, SW_HIDE);
            }
            {
                const std::scoped_lock lock(mutex_);
                if (last_ && i > 60) {
                    Log(
                        std::format("a picture of the screen after {:.0f} ms, the screen lost {} "
                                    "times until then",
                                    Now() - begun, lost_.load()));
                    return true;
                }
            }
            Sleep(5);
        }
        Log("no first picture of the screen");
        return false;
    }

    void Start() {
        const std::scoped_lock lock(mutex_);
        frames_.clear();
        frames_.push_back({Now(), 0, last_});
        lostAtStart_ = lost_;
        recording_ = true;
    }

    // The pictures since Start, the first of them the screen as it was then.
    std::vector<Frame> Stop() {
        const std::scoped_lock lock(mutex_);
        recording_ = false;
        interrupted_ = lost_ != lostAtStart_;
        return std::move(frames_);
    }

    // Whether the access to the screen was lost between the last Start and Stop.
    bool interrupted() const { return interrupted_; }

    // When Windows put together the last picture that came, in the time of Now.
    double lastAt() const { return lastAt_; }

    // Whether the last picture is what the screen shows, while nothing moves there. In one
    // run of 2026-12 and in one of 2027-01, Desktop Duplication gave pictures with seven
    // tenths of their pixels black and the rest in broken lines, two to five of them for a
    // window that opened where there are twenty, and the probe counted nothing in them, as if
    // all had been well.
    bool SeesTheScreen() {
        Sleep(300);
        Pixels held;
        {
            const std::scoped_lock lock(mutex_);
            held = last_;
        }
        const size_t size = static_cast<size_t>(width_) * static_cast<size_t>(height_);
        if (!held || held->size() != size || size == 0) {
            return false;
        }
        const std::vector<uint32_t>& last = *held;
        const HDC screen = GetDC(nullptr);
        const HDC memory = CreateCompatibleDC(screen);
        BITMAPINFO info{};
        info.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
        info.bmiHeader.biWidth = width_;
        info.bmiHeader.biHeight = -height_;
        info.bmiHeader.biPlanes = 1;
        info.bmiHeader.biBitCount = 32;
        info.bmiHeader.biCompression = BI_RGB;
        void* bits = nullptr;
        const HBITMAP bitmap = CreateDIBSection(memory, &info, DIB_RGB_COLORS, &bits, nullptr, 0);
        size_t other = size;
        if (bitmap) {
            const HGDIOBJ before = SelectObject(memory, bitmap);
            // With the windows that have a picture of their own, as the photos have.
            BitBlt(memory, 0, 0, width_, height_, screen, 0, 0, SRCCOPY | CAPTUREBLT);
            GdiFlush();
            const auto* seen = static_cast<const uint32_t*>(bits);
            other = 0;
            for (size_t i = 0; i < size; ++i) {
                other += ((seen[i] ^ last[i]) & 0xFFFFFF) != 0;
            }
            SelectObject(memory, before);
            DeleteObject(bitmap);
        }
        DeleteDC(memory);
        ReleaseDC(nullptr, screen);
        const double share = 100.0 * static_cast<double>(other) / static_cast<double>(size);
        Log(std::format("the last picture differs from the screen in {:.2f}% of its pixels",
                        share));
        // The clock of the taskbar and a window that still fades are a few of them.
        return share < 5;
    }

    int lost() const { return lost_; }
    int width() const { return width_; }
    int height() const { return height_; }

private:
    void Keep(Frame frame) {
        const std::scoped_lock lock(mutex_);
        last_ = frame.pixels;
        lastAt_ = frame.at;
        if (recording_) {
            frames_.push_back(std::move(frame));
        }
    }

    // Returns true when the access to the screen was lost.
    bool Duplicate() {
        if (!staging_) {
            D3D11_TEXTURE2D_DESC desc{};
            desc.Width = static_cast<UINT>(width_);
            desc.Height = static_cast<UINT>(height_);
            desc.MipLevels = desc.ArraySize = 1;
            desc.Format = DXGI_FORMAT_B8G8R8A8_UNORM;
            desc.SampleDesc.Count = 1;
            desc.Usage = D3D11_USAGE_STAGING;
            desc.CPUAccessFlags = D3D11_CPU_ACCESS_READ;
            device_->CreateTexture2D(&desc, nullptr, &staging_);
        }
        LARGE_INTEGER frequency;
        QueryPerformanceFrequency(&frequency);
        for (;;) {
            DXGI_OUTDUPL_FRAME_INFO info{};
            Microsoft::WRL::ComPtr<IDXGIResource> resource;
            const HRESULT result = duplication_->AcquireNextFrame(50, &info, &resource);
            if (result == DXGI_ERROR_WAIT_TIMEOUT) {
                continue;
            }
            if (FAILED(result)) {
                // The first times say why, and then every hundredth.
                if (lost_ < 3 || lost_ % 100 == 0) {
                    Log(std::format("the access to the screen was lost: {:08x}",
                                    static_cast<unsigned>(result)));
                }
                ++lost_;
                return true;
            }
            if (info.LastPresentTime.QuadPart != 0) {
                Microsoft::WRL::ComPtr<ID3D11Texture2D> texture;
                resource.As(&texture);
                context_->CopyResource(staging_.Get(), texture.Get());
                D3D11_MAPPED_SUBRESOURCE mapped{};
                if (SUCCEEDED(context_->Map(staging_.Get(), 0, D3D11_MAP_READ, 0, &mapped))) {
                    Frame frame;
                    frame.at = static_cast<double>(info.LastPresentTime.QuadPart) * 1000.0 /
                               static_cast<double>(frequency.QuadPart);
                    frame.missed = static_cast<int>(info.AccumulatedFrames) - 1;
                    const size_t width = static_cast<size_t>(width_);
                    const size_t size = width * static_cast<size_t>(height_);
                    auto pixels = std::make_shared<std::vector<uint32_t>>();
                    if (mapped.RowPitch == width * 4) {
                        // One copy, and no filling with nothing before it.
                        const auto* from = static_cast<const uint32_t*>(mapped.pData);
                        pixels->assign(from, from + size);
                    } else {
                        pixels->resize(size);
                        for (size_t y = 0; y < static_cast<size_t>(height_); ++y) {
                            memcpy(pixels->data() + y * width,
                                   static_cast<const BYTE*>(mapped.pData) + y * mapped.RowPitch,
                                   width * 4);
                        }
                    }
                    frame.pixels = std::move(pixels);
                    context_->Unmap(staging_.Get(), 0);
                    Keep(std::move(frame));
                }
            }
            duplication_->ReleaseFrame();
        }
    }

    void Look() {
        Log("looking with BitBlt: these are not the pictures that Windows puts together");
        Fail(kNoPictures);
        const HDC screen = GetDC(nullptr);
        const HDC memory = CreateCompatibleDC(screen);
        BITMAPINFO info{};
        info.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
        info.bmiHeader.biWidth = width_;
        info.bmiHeader.biHeight = -height_;
        info.bmiHeader.biPlanes = 1;
        info.bmiHeader.biBitCount = 32;
        info.bmiHeader.biCompression = BI_RGB;
        void* bits = nullptr;
        const HBITMAP bitmap = CreateDIBSection(memory, &info, DIB_RGB_COLORS, &bits, nullptr, 0);
        SelectObject(memory, bitmap);
        const size_t size = static_cast<size_t>(width_) * static_cast<size_t>(height_);
        for (;;) {
            const double at = Now();
            BitBlt(memory, 0, 0, width_, height_, screen, 0, 0, SRCCOPY);
            GdiFlush();
            const auto* from = static_cast<const uint32_t*>(bits);
            // Only this thread changes it.
            if (!last_ || memcmp(last_->data(), from, size * 4) != 0) {
                Keep({at, 0, std::make_shared<std::vector<uint32_t>>(from, from + size)});
            }
        }
    }

    int width_ = 0;
    int height_ = 0;
    Microsoft::WRL::ComPtr<ID3D11Device> device_;
    Microsoft::WRL::ComPtr<ID3D11DeviceContext> context_;
    Microsoft::WRL::ComPtr<IDXGIOutputDuplication> duplication_;
    Microsoft::WRL::ComPtr<ID3D11Texture2D> staging_;
    Pixels last_;
    std::vector<Frame> frames_;
    std::mutex mutex_;
    bool recording_ = false;
    std::atomic<int> lost_ = 0;
    std::atomic<double> lastAt_ = 0;
    int lostAtStart_ = 0;
    bool interrupted_ = false;
    Microsoft::WRL::ComPtr<IDXGIOutput1> output_;
};

inline void SavePng(const Frame& frame, int width, int height, const std::filesystem::path& path) {
    Gdiplus::Bitmap bitmap(width, height, width * 4, PixelFormat32bppRGB,
                           reinterpret_cast<BYTE*>(const_cast<uint32_t*>(frame.data())));
    const CLSID png = {0x557cf406, 0x1a04, 0x11d3, {0x9a, 0x73, 0, 0, 0xf8, 0x1e, 0xf3, 0x2e}};
    if (bitmap.Save(path.c_str(), &png, nullptr) != Gdiplus::Ok) {
        Log(std::format("a picture could not be kept: {}", path.filename().string()));
    }
}

// What the pictures of one opening are worth, and of all of them together at the end.
struct Pictures {
    int missed = 0;        // put together by Windows, and not seen alone
    bool recorded = true;  // whether the opening can be counted in
};
inline std::mutex g_timesMutex;
inline std::vector<double> g_between;  // from one picture of an opening to the next
inline int g_seen = 0;
inline int g_missed = 0;

// With the animations of Windows, a window of the program comes in a dozen pictures or more
// after the one from before it: 12 to 32 in the logs of 2026-12 and of 2027-01. Some openings
// there have two to five, in pictures that are right: nothing was seen of the window while it
// came, and such an opening says nothing about it. Without the animations, and in the ways of
// showing a window that bring it at once, it comes in one to ten pictures, and only an opening
// with none after the one from before it is known to say nothing.
inline Pictures Weigh(const std::vector<Frame>& frames, bool animated, bool interrupted) {
    Pictures pictures;
    const std::scoped_lock lock(g_timesMutex);
    for (size_t i = 1; i < frames.size(); ++i) {
        pictures.missed += frames[i].missed;
        // Only while a window comes with the animations does the screen change with every
        // picture: otherwise the time from one to the next is that of the probe's own steps.
        if (i > 1 && animated) {
            g_between.push_back(frames[i].at - frames[i - 1].at);
        }
    }
    g_seen += static_cast<int>(frames.size()) - 1;
    g_missed += pictures.missed;
    pictures.recorded = !interrupted && frames.size() >= (animated ? 10u : 2u);
    return pictures;
}

// How many pictures the openings had, and for those with the animations how fast they came,
// which is what says whether the session had a picture every 15 ms, as
// tools\probe_in_sandbox.ps1 sets it. With the 33 ms of a session of Remote Desktop as it
// comes, a window would have half as many pictures, and ten would be no measure for an opening
// that was recorded.
inline void LogPictures() {
    const std::scoped_lock lock(g_timesMutex);
    if (g_seen == 0) {
        return;
    }
    Log(std::format("{} pictures of the openings, and {} more that were not seen alone", g_seen,
                    g_missed));
    if (g_between.empty()) {
        return;
    }
    const auto middle = static_cast<std::ptrdiff_t>(g_between.size() / 2);
    std::ranges::nth_element(g_between, g_between.begin() + middle);
    const double median = g_between[g_between.size() / 2];
    Log(std::format("with the animations, {:.1f} ms from one picture to the next in the median",
                    median));
    if (median > 20) {
        Log("the session does not have a picture every 15 ms, which the probe counts on");
        Fail(kNoPictures);
    }
    g_between.clear();
}

// The window of the script that started the probe would lie over what the probe looks at.
inline void MinimizeConsoles() {
    EnumWindows(
        [](HWND window, LPARAM) -> BOOL {
            wchar_t name[64]{};
            GetClassNameW(window, name, 64);
            // Not one that is minimized already: that would make another window the active one
            // again and again.
            if (IsWindowVisible(window) && !IsIconic(window) &&
                (wcscmp(name, L"ConsoleWindowClass") == 0 ||
                 wcscmp(name, L"CASCADIA_HOSTING_WINDOW_CLASS") == 0)) {
                ShowWindow(window, SW_MINIMIZE);
            }
            return TRUE;
        },
        0);
}

// At the first sign-in of a user, the Start menu is open and keeps the foreground.
inline void PressEscape() {
    INPUT input[2]{};
    input[0].type = input[1].type = INPUT_KEYBOARD;
    input[0].ki.wVk = input[1].ki.wVk = VK_ESCAPE;
    input[1].ki.dwFlags = KEYEVENTF_KEYUP;
    SendInput(2, input, sizeof(INPUT));
}

inline void Click(int x, int y) {
    SetCursorPos(x, y);
    INPUT input[2]{};
    input[0].type = input[1].type = INPUT_MOUSE;
    input[0].mi.dwFlags = MOUSEEVENTF_LEFTDOWN;
    input[1].mi.dwFlags = MOUSEEVENTF_LEFTUP;
    SendInput(2, input, sizeof(INPUT));
}

inline HWND FindVisible(const wchar_t* className, const wchar_t* title) {
    HWND window = nullptr;
    while ((window = FindWindowExW(nullptr, window, className, title)) != nullptr) {
        if (IsWindowVisible(window)) {
            return window;
        }
    }
    return nullptr;
}

inline int CountVisible(const wchar_t* className) {
    int count = 0;
    HWND window = nullptr;
    while ((window = FindWindowExW(nullptr, window, className, nullptr)) != nullptr) {
        count += IsWindowVisible(window) != FALSE;
    }
    return count;
}

// The portable copy of the program in a folder, which has a folder Data for its profile.
class Program {
public:
    explicit Program(std::filesystem::path folder) : folder_(std::move(folder)) {}

    std::filesystem::path profile() const { return folder_ / L"Data"; }

    // The copy that runs, for a probe that looks into it.
    HANDLE process() const { return process_; }
    DWORD id() const { return process_ ? GetProcessId(process_) : 0; }

    // Starts the copy with these words after its name, and waits for nothing. False, and a
    // number for the end of the probe, if it did not start.
    bool Begin(const std::wstring& words) {
        if (!Run(words)) {
            Log(std::format("PolarPins.exe did not start: {}", GetLastError()));
            Fail(kNoProgram);
            return false;
        }
        return true;
    }

    // Starts the copy, and waits for the five photos that a new profile gets. False, and a
    // number for the end of the probe, if they did not come.
    bool Start(const std::wstring& words) {
        if (!Begin(words)) {
            return false;
        }
        const double until = Now() + 30000;
        while (CountVisible(L"PolarPins.Photo") < 5 && Now() < until) {
            Sleep(50);
        }
        if (CountVisible(L"PolarPins.Photo") < 5) {
            Log("the five photos of a new profile did not come");
            Fail(kNoPhotos);
            return false;
        }
        Sleep(3000);
        return true;
    }

    // Asks the copy to close, as a second start with --quit does, so that it saves its
    // profile. Ends it if it has not gone after 15 seconds.
    void Quit() {
        if (!process_) {
            return;
        }
        const HANDLE running = process_;
        process_ = nullptr;
        if (Run(L"--quit")) {
            WaitForSingleObject(process_, 15000);
            CloseHandle(process_);
            process_ = nullptr;
        }
        if (WaitForSingleObject(running, 15000) != WAIT_OBJECT_0) {
            Log("the program did not close, and was ended");
            TerminateProcess(running, 1);
        }
        CloseHandle(running);
    }

private:
    bool Run(const std::wstring& words) {
        std::wstring command = L"\"" + (folder_ / L"PolarPins.exe").wstring() + L"\" " + words;
        STARTUPINFOW startup{sizeof(startup)};
        PROCESS_INFORMATION process{};
        if (!CreateProcessW(nullptr, command.data(), nullptr, nullptr, FALSE, 0, nullptr,
                            folder_.c_str(), &startup, &process)) {
            return false;
        }
        CloseHandle(process.hThread);
        process_ = process.hProcess;
        return true;
    }

    std::filesystem::path folder_;
    HANDLE process_ = nullptr;
};

}  // namespace opening
