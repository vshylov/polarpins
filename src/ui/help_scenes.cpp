// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include "ui/help_scenes.hpp"

#include <commctrl.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <map>
#include <optional>
#include <utility>

#include "core/geometry.hpp"
#include "core/photo_layout.hpp"
#include "core/profile_format.hpp"
#include "core/screen_picture.hpp"
#include "core/window_look.hpp"
#include "render/gdiplus.hpp"
#include "render/image_codec.hpp"
#include "render/photo_renderer.hpp"
#include "render/picture.hpp"
#include "ui/crop_board.hpp"
#include "ui/menu_picture.hpp"
#include "ui/menus.hpp"
#include "ui/options_window.hpp"
#include "ui/photo_manager.hpp"
#include "ui/properties_window.hpp"
#include "ui/toolkit/chrome.hpp"
#include "ui/window_picture.hpp"
#include "win/content.hpp"
#include "win/handles.hpp"
#include "win/layer_bitmap.hpp"
#include "win/taskbar_theme.hpp"

namespace gp = Gdiplus;

namespace polarpins::ui {
namespace {

// A photo, built into the program, and the part of it that is shown, cropped as the program
// does it. resources/help/photos/README.txt says where the photos come from.
struct Photo {
    const wchar_t* file;
    core::CropRatio crop = {};
};

constexpr Photo kMonaLisa{L"mona_lisa.jpg"};
constexpr Photo kHouses{L"houses.jpg"};
constexpr Photo kStaircase{L"stairs.jpg"};
constexpr Photo kDog{L"dog.jpg", {0.0f, 0.03f, 1.0f, 0.9375f}};
constexpr Photo kAntelope{L"antelope.jpg"};
constexpr Photo kGourds{L"gourds.jpg"};
constexpr Photo kRoad{L"road.jpg"};
constexpr Photo kSloth{L"sloth.jpg"};

constexpr wchar_t kCaption[] = L"Mona Lisa";
constexpr wchar_t kCaptionFont[] = L"Sylfaen";
constexpr int kCaptionSize = 11;

// Larger than any of the photos.
constexpr int kFullSize = 10000;

// Logical pixels and degrees. A side is that of the photo without its shadow.
constexpr float kMonaLisaSide = 283;
constexpr float kHousesSide = 290;
constexpr float kDogSide = 263;
constexpr float kSlothSide = 288;
constexpr float kTurnedAngle = -6.1f;

constexpr float kMenuOutline = 0.35f;
constexpr int kPointerX = 48;  // logical pixels from the left edge of a menu

// What a scene is drawn with.
struct Studio {
    UINT dpi = USER_DEFAULT_SCREEN_DPI;
    POINT corner{};  // of the work area of the monitor that the windows are made on
    const HelpSceneSetting& setting;
    render::ImageCodec& codec;  // decodes the photos; a scene changes nothing else

    float scale() const { return static_cast<float>(dpi) / USER_DEFAULT_SCREEN_DPI; }
    int Px(int logical) const {
        return MulDiv(logical, static_cast<int>(dpi), USER_DEFAULT_SCREEN_DPI);
    }
    // An area of this size in logical pixels for a window to open in, on the monitor of the
    // scene. It may be larger than the monitor: nobody sees the window.
    core::ScreenRect Area(int width, int height) const {
        return {corner.x, corner.y, corner.x + Px(width), corner.y + Px(height)};
    }
};

int Round(float value) {
    return static_cast<int>(std::lround(value));
}

// An opaque pixel of this color.
std::uint32_t PixelOf(COLORREF color) {
    return 0xFF000000u | static_cast<std::uint32_t>(GetRValue(color)) << 16 |
           static_cast<std::uint32_t>(GetGValue(color)) << 8 | GetBValue(color);
}

core::PixelBuffer CopyOf(const win::LayerBitmap& layer) {
    GdiFlush();
    const auto* bits = static_cast<const std::uint32_t*>(layer.bits());
    return {layer.width(), layer.height(),
            std::vector<std::uint32_t>(bits,
                                       bits + static_cast<size_t>(layer.width()) * layer.height())};
}

// The photo with its longer side no longer than `side`. No pixels if it cannot be read.
render::DecodedImage Load(const Studio& studio, const Photo& photo, int side) {
    render::DecodedImage image;
    const std::optional<std::string_view> bytes = win::FindContent(photo.file);
    int width = 0;
    int height = 0;
    if (!bytes || !studio.codec.SizeOfBytes(*bytes, width, height)) {
        return image;
    }
    const core::PixelRect part = core::ResolveCrop(width, height, photo.crop);
    const float smaller = std::min(1.0f, static_cast<float>(std::max(side, 1)) /
                                             static_cast<float>(std::max(part.width, part.height)));
    core::PixelBuffer whole =
        smaller < 1 ? studio.codec.DecodeBytes(
                          *bytes, std::max(Round(static_cast<float>(width) * smaller), 1),
                          std::max(Round(static_cast<float>(height) * smaller), 1))
                    : studio.codec.DecodeBytes(*bytes);
    image.pixels = core::CropPixels(std::move(whole), photo.crop);
    image.fullWidth = part.width;
    image.fullHeight = part.height;
    return image;
}

core::PhotoStyle CaptionedStyle() {
    core::PhotoStyle style;
    style.text = kCaption;
    style.font.name = kCaptionFont;
    style.font.size = kCaptionSize;
    return style;
}

// --- Photos on the desktop

struct DeskPhoto {
    Photo photo;
    float side;
    float angle;
    core::PointF center;
    bool captioned = false;
    bool gripped = false;  // turned by its grip, with the pointer on it
};

// Draws the photos from the bottom one to the top one, over nothing.
core::PixelBuffer DrawPhotos(const Studio& studio, SIZE size, std::span<const DeskPhoto> photos) {
    const float scale = studio.scale();
    core::PixelBuffer result = core::BlankPicture(studio.Px(size.cx), studio.Px(size.cy));
    for (const DeskPhoto& photo : photos) {
        render::DecodedImage image =
            Load(studio, photo.photo, static_cast<int>(std::ceil(photo.side * scale)));
        if (image.pixels.empty()) {
            return {};
        }
        const render::Picture picture(std::move(image.pixels), image.fullWidth, image.fullHeight);
        const core::PhotoStyle style = photo.captioned ? CaptionedStyle() : core::PhotoStyle{};
        core::PhotoPlacement placement;
        placement.centerX = photo.center.x * scale;
        placement.centerY = photo.center.y * scale;
        placement.sideLength = photo.side;
        placement.angle = core::NormalizeAngle(photo.angle);
        const core::PhotoLayout layout =
            core::ComputePhotoLayout(placement, style, picture.aspect(), scale);

        win::LayerBitmap layer;
        if (!picture.bitmap() || !layer.Resize(layout.width, layout.height)) {
            return {};
        }
        std::optional<render::Grip> grip;
        if (photo.gripped) {
            grip = render::Grip{render::HandleState::Hot,
                                chrome::HandleColorsOf(chrome::CurrentPalette())};
        }
        render::RenderPhoto(layer, layout, style, *picture.bitmap(), placement.angle, grip);
        core::DrawOver(result, CopyOf(layer), layout.originX, layout.originY);
        if (photo.gripped) {
            const core::PointF knob =
                core::RotatePoint(placement.angle, layout.gripPoint, layout.center);
            DrawPointer(result, {layout.originX + Round(knob.x), layout.originY + Round(knob.y)},
                        scale);
        }
    }
    return result;
}

core::PixelBuffer PhotosOnDesktop(const Studio& studio) {
    const DeskPhoto photos[] = {
        {kMonaLisa, kMonaLisaSide, -7, {127.5f, 173.5f}, true},
        {kHouses, kHousesSide, 0.6f, {399, 181}},
        {kDog, kDogSide, 8.9f, {235.8f, 181.3f}},
        {kSloth, kSlothSide, kTurnedAngle, {568.5f, 175.5f}},
    };
    return DrawPhotos(studio, {720, 360}, photos);
}

core::PixelBuffer PhotoWithGrip(const Studio& studio) {
    const DeskPhoto photos[] = {{kMonaLisa, kMonaLisaSide, -10.6f, {160, 180}, true, true}};
    return DrawPhotos(studio, {320, 360}, photos);
}

// --- Menus

enum class Menu { Tray, Photo };

// A menu of the program with the pointer on a command, with its shadow around it.
core::PixelBuffer MenuWithPointer(const Studio& studio, Menu which, Command pointed) {
    MenuState state;
    state.canPaste = true;
    const win::UniqueMenu menu = which == Menu::Tray ? MakeTrayMenu(state) : MakePhotoMenu(state);
    MenuPicture drawn = DrawMenu(menu.get(), static_cast<UINT>(pointed), studio.dpi);
    if (drawn.pixels.empty()) {
        return {};
    }
    core::PixelBuffer result =
        core::WithShadow(std::move(drawn.pixels), studio.scale(),
                         {core::FrameLineFor(studio.dpi), kMenuOutline, PixelOf(drawn.edge)});
    if (drawn.pointed) {
        const int margin = core::ShadowMargin(studio.scale());
        DrawPointer(result, {margin + studio.Px(kPointerX), margin + drawn.pointed->y},
                    studio.scale());
    }
    return result;
}

core::PixelBuffer AddPhotosInMenu(const Studio& studio) {
    return MenuWithPointer(studio, Menu::Tray, Command::AddPhotos);
}

core::PixelBuffer DeleteInMenu(const Studio& studio) {
    return MenuWithPointer(studio, Menu::Photo, Command::Delete);
}

core::PixelBuffer CropInMenuOfPhoto(const Studio& studio) {
    constexpr POINT kMenu{105, 50};
    // What is left of the houses beside the menu still shows what they are.
    const DeskPhoto photos[] = {{kHouses, kHousesSide, kTurnedAngle, {130, 180}}};
    core::PixelBuffer result = DrawPhotos(studio, {600, 360}, photos);
    const core::PixelBuffer menu = MenuWithPointer(studio, Menu::Photo, Command::Crop);
    if (result.empty() || menu.empty()) {
        return {};
    }
    const int margin = core::ShadowMargin(studio.scale());
    core::DrawOver(result, menu, studio.Px(kMenu.x) - margin, studio.Px(kMenu.y) - margin);
    return result;
}

// The colors of the taskbar under the menu of the notification icon: those that
// render::HelpPageView has for the taskbar that goes on beside the picture.
struct TaskbarColors {
    gp::Color ground;
    gp::Color ink;
};

TaskbarColors TaskbarColorsOf(const chrome::Palette& palette) {
    if (palette.highContrast) {
        const COLORREF ground = GetSysColor(COLOR_WINDOW);
        const COLORREF ink = GetSysColor(COLOR_WINDOWTEXT);
        return {{255, GetRValue(ground), GetGValue(ground), GetBValue(ground)},
                {255, GetRValue(ink), GetGValue(ink), GetBValue(ink)}};
    }
    return palette.dark ? TaskbarColors{{255, 28, 32, 49}, {255, 255, 255, 255}}
                        : TaskbarColors{{255, 238, 243, 250}, {255, 27, 27, 27}};
}

// The font that this Windows has for its symbols, with the same symbols under the same numbers:
// Windows 11 has the first, and Windows 10 the second. For a font that is not there GDI+ takes
// another, which has only the box of a missing letter for them. Nothing if neither is there.
const wchar_t* SymbolFont() {
    for (const wchar_t* name : {L"Segoe Fluent Icons", L"Segoe MDL2 Assets"}) {
        if (gp::FontFamily(name).IsAvailable()) {
            return name;
        }
    }
    return nullptr;
}

// The corner of a taskbar that has no icons of anyone in particular and whose clock stands
// still, so that it is the same on every computer. Gives the middle of the program's icon.
core::PixelBuffer DrawTaskbar(const Studio& studio, int width, POINT& icon) {
    constexpr int kHeight = 48;
    constexpr int kIconSide = 16;
    constexpr int kIconFromRight = 166;
    constexpr int kFirstSymbolFromRight = 136;
    constexpr int kSymbolStep = 26;
    // The network and the volume.
    constexpr wchar_t kSymbols[][2] = {{0xE701, 0}, {0xE767, 0}};

    const chrome::Palette palette = chrome::CurrentPalette();
    const TaskbarColors colors = TaskbarColorsOf(palette);
    const float scale = studio.scale();
    win::LayerBitmap layer;
    if (!layer.Resize(width, studio.Px(kHeight))) {
        return {};
    }
    {
        gp::Graphics graphics(layer.dc());
        graphics.SetTextRenderingHint(gp::TextRenderingHintAntiAliasGridFit);
        graphics.Clear(colors.ground);
        const gp::SolidBrush ink(colors.ink);
        const gp::Font text(L"Segoe UI", 12 * scale, gp::FontStyleRegular, gp::UnitPixel);
        gp::StringFormat toRight;
        toRight.SetAlignment(gp::StringAlignmentFar);
        const auto right = static_cast<float>(width);
        const float clock = right - 12 * scale;
        graphics.DrawString(L"12:00", -1, &text, gp::PointF(clock, 7 * scale), &toRight, &ink);
        graphics.DrawString(L"01.12.2026", -1, &text, gp::PointF(clock, 24 * scale), &toRight,
                            &ink);
        if (const wchar_t* const symbolFont = SymbolFont()) {
            const gp::Font symbols(symbolFont, 16 * scale, gp::FontStyleRegular, gp::UnitPixel);
            float fromRight = kFirstSymbolFromRight;
            for (const wchar_t* symbol : kSymbols) {
                graphics.DrawString(symbol, -1, &symbols,
                                    gp::PointF(right - fromRight * scale, 15 * scale), &ink);
                fromRight -= kSymbolStep;
            }
        }
    }
    const int side = studio.Px(kIconSide);
    icon = {width - studio.Px(kIconFromRight), layer.height() / 2};
    // The ground of a contrast theme is light in some of them.
    const bool onDark =
        palette.highContrast ? !win::IsLightColor(GetSysColor(COLOR_WINDOW)) : palette.dark;
    const int resource = onDark ? studio.setting.trayIconOnDark : studio.setting.trayIconOnLight;
    if (resource != 0) {
        const win::UniqueIcon glyph(
            static_cast<HICON>(LoadImageW(GetModuleHandleW(nullptr), MAKEINTRESOURCEW(resource),
                                          IMAGE_ICON, side, side, LR_DEFAULTCOLOR)));
        if (glyph) {
            DrawIconEx(layer.dc(), icon.x - side / 2, icon.y - side / 2, glyph.get(), side, side, 0,
                       nullptr, DI_NORMAL);
        }
    }
    return core::MadeOpaque(CopyOf(layer));
}

core::PixelBuffer MenuOverTaskbar(const Studio& studio) {
    const core::PixelBuffer menu = MenuWithPointer(studio, Menu::Tray, Command::None);
    if (menu.empty()) {
        return {};
    }
    POINT icon{};
    const core::PixelBuffer taskbar = DrawTaskbar(studio, menu.width, icon);
    if (taskbar.empty()) {
        return {};
    }
    // The menu stands on the taskbar, and its shadow falls on it.
    const int top = menu.height - core::ShadowMargin(studio.scale());
    core::PixelBuffer result = core::BlankPicture(menu.width, top + taskbar.height);
    core::DrawOver(result, taskbar, 0, top);
    core::DrawOver(result, menu, 0, 0);
    DrawPointer(result, {icon.x, top + icon.y}, studio.scale());
    return result;
}

// --- The Photo Manager

struct ManagerDelegate final : PhotoManagerDelegate {
    void OnManagerCommand(Command, std::vector<core::PhotoId>,
                          std::optional<core::PhotoId>) override {}
    void OnManagerMoved(std::vector<core::PhotoId>, int, bool) override {}
    void OnManagerDroppedOnDesktop(std::vector<core::PhotoId>, POINT) override {}
    void OnManagerFilesDropped(std::vector<std::wstring>, std::optional<core::PhotoId>) override {}
    void OnManagerOptionsChanged(const ManagerOptions&) override {}
    void OnManagerSelectionChanged() override {}
    void OnManagerThumbnailNeeded(core::PhotoId id, int side) override { needed[id] = side; }
    bool IsDesktopWindow(HWND) const override { return false; }
    bool CanPastePhotos() const override { return false; }
    void OnManagerHelp(const wchar_t*) override {}

    std::map<core::PhotoId, int> needed;  // the sides of the thumbnails
};

struct Tile {
    Photo photo;
    const wchar_t* caption = L"";
    bool selected = false;
    bool lost = false;  // off the screen, so it is drawn half transparent
};

// A Photo Manager of the given size in logical pixels, with the photos in it.
class StagedManager {
public:
    StagedManager(const Studio& studio, SIZE size, std::span<const Tile> tiles)
        : window_({}, delegate_) {
        std::vector<ManagerItem> items;
        for (const Tile& tile : tiles) {
            const auto id = static_cast<core::PhotoId>(items.size()) + 1;
            items.emplace_back(id, tile.caption, tile.lost);
        }
        const core::ScreenRect area = studio.Area(1000, 700);
        window_.KeepHidden();
        if (!window_.Open(size.cx, size.cy, false, std::move(items), &area)) {
            return;
        }
        // On a small screen it opens smaller.
        AllowAnySize(window_.hwnd());
        SetWindowPos(window_.hwnd(), nullptr, 0, 0, studio.Px(size.cx), studio.Px(size.cy),
                     SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE);

        for (const auto& [id, side] : std::map(delegate_.needed)) {
            window_.SetThumbnail(id, Load(studio, tiles[id - 1].photo, side).pixels);
        }

        list_ = FindWindowExW(window_.hwnd(), nullptr, WC_LISTVIEWW, nullptr);
        if (!list_ || ListView_GetItemCount(list_) != static_cast<int>(tiles.size())) {
            list_ = nullptr;
            return;
        }
        constexpr UINT kMarks = LVIS_SELECTED | LVIS_FOCUSED;
        ListView_SetItemState(list_, -1, 0, kMarks);
        for (int i = 0; i < static_cast<int>(tiles.size()); ++i) {
            if (tiles[static_cast<size_t>(i)].selected) {
                ListView_SetItemState(list_, i, kMarks, kMarks);
            }
        }
    }

    bool ok() const { return list_ != nullptr; }

    // As after a frame was dragged around the tiles: it leaves the focus where it was. With
    // the focus on no tile, the first of the selected photos leads.
    void TakeTheFocusFromTheTiles() const { ListView_SetItemState(list_, -1, 0, LVIS_FOCUSED); }

    core::PixelBuffer Picture() const {
        return ok() ? PictureOfWindow(window_.hwnd()) : core::PixelBuffer{};
    }

    // The color of the list behind its tiles.
    COLORREF Ground() const { return ListView_GetBkColor(list_); }

    // The tiles, which must be in one row, without the window around them.
    core::PixelBuffer PictureOfRow() const {
        if (!ok()) {
            return {};
        }
        RECT row{};
        const int count = ListView_GetItemCount(list_);
        for (int i = 0; i < count; ++i) {
            RECT tile{};
            ListView_GetItemRect(list_, i, &tile, LVIR_BOUNDS);
            if (i > 0 && tile.top != row.top) {
                return {};  // the tiles do not fit into one row
            }
            UnionRect(&row, &row, &tile);
        }
        return PictureOfPart(window_.hwnd(), list_, row);
    }

private:
    ManagerDelegate delegate_;
    PhotoManagerWindow window_;
    HWND list_ = nullptr;
};

// Wide enough for a row of four tiles, with some room left.
constexpr SIZE kRowOfTiles{660, 420};

core::PixelBuffer PhotoManager(const Studio& studio) {
    const Tile tiles[] = {
        {kHouses},   {kStaircase}, {kDog},  {kMonaLisa, kCaption, true},
        {kAntelope}, {kGourds},    {kRoad}, {kSloth},
    };
    return StagedManager(studio, {520, 400}, tiles).Picture();
}

core::PixelBuffer BlendedThumbnails(const Studio& studio) {
    const Tile tiles[] = {
        {kHouses},
        {kGourds, L"", true, true},
        {kSloth},
        {kRoad, L"", false, true},
    };
    return StagedManager(studio, kRowOfTiles, tiles).PictureOfRow();
}

// The selection rectangle is drawn here: a list draws its own only while the mouse drags it.
core::PixelBuffer SelectedByMarquee(const Studio& studio) {
    const Tile tiles[] = {
        {kGourds, L"", true},
        {kRoad, L"", true},
        {kSloth, L"", true},
    };
    const StagedManager manager(studio, kRowOfTiles, tiles);
    if (!manager.ok()) {
        return {};
    }
    manager.TakeTheFocusFromTheTiles();
    const core::PixelBuffer row = manager.PictureOfRow();
    if (row.empty()) {
        return {};
    }
    // The list goes on below its tiles, in its own color. No pixel of the tiles is sure to have
    // it: with a contrast theme Windows 10 marks a selected one up to its edges.
    core::PixelBuffer result =
        core::BlankPicture(row.width, row.height + studio.Px(30), PixelOf(manager.Ground()));
    core::DrawOver(result, row, 0, 0);
    const core::PixelRect marquee{
        Round(static_cast<float>(row.width) * 0.2f), Round(static_cast<float>(row.height) * 0.5f),
        Round(static_cast<float>(row.width) * 0.67f),
        result.height - studio.Px(6) - Round(static_cast<float>(row.height) * 0.5f)};
    core::DrawMarquee(result, marquee);
    DrawPointer(result, {marquee.x, marquee.y}, studio.scale());
    return result;
}

// --- The other windows

struct CropDelegate final : CropBoardDelegate {
    void OnCropPictureNeeded(CropBoardWindow&, const std::filesystem::path&, int token) override {
        needed = token;
    }
    bool OnCropApplied(core::PhotoId, PictureEdit) override { return false; }
    void OnCropOptionsChanged(const CropBoardOptions&) override {}
    void OnCropLoadFailed(const std::wstring&) override {}
    void OnCropTooNarrow() override {}
    void OnCropHelp(const wchar_t*) override {}
    void OnEditorActivationChanged() override {}
    void OnEditorClosed() override {}

    int needed = 0;
};

core::PixelBuffer CropBoard(const Studio& studio) {
    // The part of the picture that is selected.
    constexpr core::CropRatio kSelected{0.093f, 0.058f, 0.852f, 0.638f};
    // The board makes itself as high as this area allows, whatever the screen.
    constexpr int kAreaHeight = 740;

    CropDelegate delegate;
    CropBoardWindow window(1, kSelected, {}, delegate);
    const core::ScreenRect area = studio.Area(1000, kAreaHeight);
    window.KeepHidden();
    if (!window.Open(area, area, true)) {
        return {};
    }
    AllowAnySize(window.hwnd());
    render::DecodedImage image = Load(studio, kMonaLisa, kFullSize);
    if (image.pixels.empty()) {
        return {};
    }
    window.DeliverPicture(delegate.needed, std::move(image.pixels), image.fullWidth,
                          image.fullHeight);
    window.FinishDrawing();
    return PictureOfWindow(window.hwnd());
}

struct StyleDelegate final : PropertiesDelegate {
    std::optional<core::PhotoStyle> StyleOf(core::PhotoId) const override { return style; }
    void ApplyStyle(core::PhotoId, const core::PhotoStyle& value) override { style = value; }
    void OnStylesChanged(const PropertiesWindow&) override {}
    void OnStylesCommitted() override {}
    void OnEditorActivationChanged() override {}
    void OnEditorClosed() override {}
    core::PhotoStyle DefaultStyle() const override { return {}; }
    std::vector<core::Color> RecentColors() const override { return {}; }
    void OnColorChosen(core::Color) override {}

    core::PhotoStyle style = CaptionedStyle();
};

core::PixelBuffer Properties(const Studio& studio) {
    StyleDelegate delegate;
    PropertiesWindow window({1}, 1, delegate);
    const core::ScreenRect area = studio.Area(1000, 700);
    window.KeepHidden();
    if (!window.Open(area, area, true)) {
        return {};
    }
    return PictureOfWindow(window.hwnd());
}

// The window of the default style as it first opens, with a photo of the user's in its
// sample.
core::PixelBuffer DefaultStyle(const Studio& studio) {
    StyleDelegate delegate;
    delegate.style = {};
    PropertiesWindow window({kNoPhoto}, kNoPhoto, delegate, PropertiesSubject::DefaultStyle);
    const core::ScreenRect area = studio.Area(1000, 700);
    window.KeepHidden();
    if (!window.Open(area, area, true)) {
        return {};
    }
    core::PixelBuffer sample = Load(studio, kHouses, window.SamplePictureSide()).pixels;
    if (sample.empty()) {
        return {};
    }
    window.SetSamplePicture(std::move(sample));
    return PictureOfWindow(window.hwnd());
}

core::PixelBuffer Options(const Studio& studio) {
    core::Settings settings;
    settings.language = studio.setting.language;
    OptionsWindow window(settings, {}, studio.setting.languages, true, {}, {});
    const core::ScreenRect area = studio.Area(1000, 700);
    const POINT middle{(area.left + area.right) / 2, (area.top + area.bottom) / 2};
    window.KeepHidden();
    if (!window.Open(&middle)) {
        return {};
    }
    GrowUntilNothingScrolls(window.hwnd());
    return PictureOfWindow(window.hwnd());
}

struct Drawn {
    HelpScene scene;
    core::PixelBuffer (*draw)(const Studio& studio);
};

constexpr std::array kScenes{
    Drawn{{L"tray_icon_menu", true}, MenuOverTaskbar},
    Drawn{{L"photo_wnds", false}, PhotosOnDesktop},
    Drawn{{L"addphotos_menu", true}, AddPhotosInMenu},
    Drawn{{L"delphotos_menu", true}, DeleteInMenu},
    Drawn{{L"photo_wnd_grip", false}, PhotoWithGrip},
    Drawn{{L"photo_crop", true}, CropInMenuOfPhoto},
    Drawn{{L"properties_wnd", true}, Properties},
    Drawn{{L"defaultstyle_wnd", true}, DefaultStyle},
    Drawn{{L"cropboard_wnd", true}, CropBoard},
    Drawn{{L"photomanager_wnd", true}, PhotoManager},
    Drawn{{L"mass_operations", false}, SelectedByMarquee},
    Drawn{{L"blended_thumbs", false}, BlendedThumbnails},
    Drawn{{L"options_wnd", true}, Options},
};

constexpr auto kNames = [] {
    std::array<HelpScene, kScenes.size()> names{};
    for (size_t i = 0; i < kScenes.size(); ++i) {
        names[i] = kScenes[i].scene;
    }
    return names;
}();

}  // namespace

std::span<const HelpScene> HelpScenes() {
    return kNames;
}

core::PixelBuffer DrawHelpScene(std::wstring_view name, HWND beside,
                                const HelpSceneSetting& setting) {
    const auto found = std::ranges::find_if(
        kScenes, [name](const Drawn& drawn) { return drawn.scene.name == name; });
    if (found == kScenes.end()) {
        return {};
    }
    // The windows of the scene are made on the monitor of the window, at its scale.
    const HMONITOR monitor = beside ? MonitorFromWindow(beside, MONITOR_DEFAULTTONEAREST)
                                    : MonitorFromPoint({0, 0}, MONITOR_DEFAULTTOPRIMARY);
    MONITORINFO info{sizeof(info)};
    GetMonitorInfoW(monitor, &info);
    render::ImageCodec codec;
    Studio studio{beside ? GetDpiForWindow(beside) : GetDpiForSystem(),
                  {info.rcWork.left, info.rcWork.top},
                  setting,
                  codec};
    if (!beside) {
        // Without a window, the scale of that monitor: a window made there tells it.
        if (const HWND probe = CreateWindowExW(
                WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE, WC_STATICW, L"", WS_POPUP, info.rcWork.left,
                info.rcWork.top, 1, 1, nullptr, nullptr, GetModuleHandleW(nullptr), nullptr)) {
            studio.dpi = GetDpiForWindow(probe);
            DestroyWindow(probe);
        }
    }
    // No scale for a window that is gone meanwhile: the thread that draws ahead may ask then.
    if (!codec.ok() || studio.dpi == 0) {
        return {};
    }
    return core::TrimmedToLogicalPixels(found->draw(studio), studio.dpi);
}

}  // namespace polarpins::ui
