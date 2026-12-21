// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include <windows.h>

#include <algorithm>
#include <cstdint>
#include <set>
#include <string>
#include <vector>

#include "app/resource.hpp"
#include "icon_checks.hpp"
#include "program_under_test.hpp"
#include "test_framework.hpp"

using namespace polarpins;

namespace {

// The program opened as a file of resources, without running it.
class ProgramResources {
public:
    ProgramResources()
        : module_(LoadLibraryExW(test::ProgramUnderTest().c_str(), nullptr,
                                 LOAD_LIBRARY_AS_DATAFILE | LOAD_LIBRARY_AS_IMAGE_RESOURCE)) {}
    ~ProgramResources() {
        if (module_) {
            FreeLibrary(module_);
        }
    }
    ProgramResources(const ProgramResources&) = delete;
    ProgramResources& operator=(const ProgramResources&) = delete;

    HMODULE get() const { return module_; }

private:
    HMODULE module_ = nullptr;
};

// The colors of the fully opaque pixels of one frame, as 0xRRGGBB.
std::vector<std::uint32_t> SolidPixels(HMODULE program, int id, int size) {
    std::vector<std::uint32_t> solid;
    const auto icon = static_cast<HICON>(
        LoadImageW(program, MAKEINTRESOURCEW(id), IMAGE_ICON, size, size, LR_DEFAULTCOLOR));
    ICONINFO info{};
    if (!icon || !GetIconInfo(icon, &info)) {
        return solid;
    }
    BITMAPINFO format{};
    format.bmiHeader.biSize = sizeof(format.bmiHeader);
    format.bmiHeader.biWidth = size;
    format.bmiHeader.biHeight = -size;
    format.bmiHeader.biPlanes = 1;
    format.bmiHeader.biBitCount = 32;
    format.bmiHeader.biCompression = BI_RGB;
    std::vector<std::uint32_t> pixels(static_cast<size_t>(size) * size);
    const HDC dc = GetDC(nullptr);
    GetDIBits(dc, info.hbmColor, 0, static_cast<UINT>(size), pixels.data(), &format,
              DIB_RGB_COLORS);
    ReleaseDC(nullptr, dc);
    for (const std::uint32_t pixel : pixels) {
        if (pixel >> 24 == 0xFF) {
            solid.push_back(pixel & 0xFFFFFF);
        }
    }
    DeleteObject(info.hbmColor);
    DeleteObject(info.hbmMask);
    DestroyIcon(icon);
    return solid;
}

bool AllAre(const std::vector<std::uint32_t>& pixels, std::uint32_t color) {
    return std::ranges::all_of(pixels, [color](std::uint32_t pixel) { return pixel == color; });
}

const std::set<int> kAppSizes{16, 20, 24, 32, 40, 48, 64, 256};
const std::set<int> kTraySizes{16, 20, 24, 32, 40, 48};

}  // namespace

TEST(ProgramCarriesEveryFrameOfItsIcons) {
    const ProgramResources program;
    CHECK(program.get() != nullptr);
    CHECK(test::FrameSizes(program.get(), IDI_APP) == kAppSizes);
    CHECK(test::FrameSizes(program.get(), IDI_TRAY_ON_DARK) == kTraySizes);
    CHECK(test::FrameSizes(program.get(), IDI_TRAY_ON_LIGHT) == kTraySizes);
}

TEST(ExplorerShowsThePhotoForTheProgramAndANoteForItsTests) {
    const ProgramResources program;
    CHECK_EQ(test::FirstIcon(program.get()), IDI_APP);
    // The program of these tests has no other icon than its note.
    const HMODULE tests = GetModuleHandleW(nullptr);
    const int note = test::FirstIcon(tests);
    CHECK(note != 0);
    CHECK(test::FrameSizes(tests, note) == kAppSizes);
}

TEST(TrayGlyphHasTheInkForItsTaskbar) {
    const ProgramResources program;
    for (const int size : kTraySizes) {
        const std::wstring at = L"at " + std::to_wstring(size);
        const auto onDark = SolidPixels(program.get(), IDI_TRAY_ON_DARK, size);
        const auto onLight = SolidPixels(program.get(), IDI_TRAY_ON_LIGHT, size);
        // An outline: enough of it to be seen, and far from a filled square.
        const size_t area = static_cast<size_t>(size) * size;
        CHECK_FOR(onDark.size() > area / 8 && onDark.size() < area / 2, at);
        // Swapped, the glyph would vanish on its taskbar.
        CHECK_FOR(AllAre(onDark, 0xFFFFFF), at);
        CHECK_FOR(AllAre(onLight, 0x1A1A1A), at);
        CHECK_FOR(onLight.size() == onDark.size(), at);  // one drawing in two inks
    }
}

TEST(ApplicationIconKeepsItsColors) {
    // The window icon is the colorful one, not the glyph.
    const ProgramResources program;
    const auto pixels = SolidPixels(program.get(), IDI_APP, 32);
    const std::set<std::uint32_t> colors(pixels.begin(), pixels.end());
    CHECK(colors.size() > 50);
}
