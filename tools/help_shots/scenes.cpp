// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include "scenes.hpp"

#include <commctrl.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <map>
#include <optional>
#include <stdexcept>
#include <utility>

#include "app/resource.hpp"
#include "canvas.hpp"
#include "core/geometry.hpp"
#include "core/photo_layout.hpp"
#include "core/profile_format.hpp"
#include "render/image_codec.hpp"
#include "render/photo_renderer.hpp"
#include "render/picture.hpp"
#include "ui/crop_board.hpp"
#include "ui/menus.hpp"
#include "ui/options_window.hpp"
#include "ui/photo_manager.hpp"
#include "ui/properties_window.hpp"
#include "ui/toolkit/chrome.hpp"
#include "win/handles.hpp"
#include "win/layer_bitmap.hpp"

namespace polarpins::shots {
namespace {

// A photo and the part of it that is shown, cropped as the program does it.
struct Photo {
    const wchar_t* file;
    core::CropRatio crop = {};
};

// Where they come from and how they may be used is listed in
// tools/help_shots/photos/README.txt.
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

int Round(float value) {
    return static_cast<int>(std::lround(value));
}

render::DecodedImage Load(const Studio& studio, const Photo& photo, int side) {
    render::ImageCodec codec;
    const std::filesystem::path path = studio.photos / photo.file;
    render::DecodedImage image = codec.Decode(path, side, photo.crop);
    if (image.pixels.empty()) {
        throw std::runtime_error("Cannot read the photo " + path.filename().string());
    }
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
    const float scale = studio.stage.scale();
    core::PixelBuffer result = Blank(studio.stage.Px(size.cx), studio.stage.Px(size.cy));
    for (const DeskPhoto& photo : photos) {
        render::DecodedImage image =
            Load(studio, photo.photo, static_cast<int>(std::ceil(photo.side * scale)));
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
        if (!layer.Resize(layout.width, layout.height)) {
            throw std::runtime_error("Cannot create a picture for a photo");
        }
        std::optional<render::Grip> grip;
        if (photo.gripped) {
            grip = render::Grip{render::HandleState::Hot,
                                ui::chrome::HandleColorsOf(ui::chrome::CurrentPalette())};
        }
        render::RenderPhoto(layer, layout, style, *picture.bitmap(), placement.angle, grip);
        DrawOver(result, CopyOf(layer), layout.originX, layout.originY);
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

// Shows a menu of the program and captures it with the pointer on a command.
// The menu is modal, so a timer does that from inside it.
class MenuShot {
public:
    MenuShot(const Stage& stage, ui::Command pointed) : stage_(stage), pointed_(pointed) {}

    // Show opens the menu, as ui::ShowPhotoMenu does: it takes the owner, the point on the
    // screen and the state of the menu, and returns the command chosen.
    template <typename Show>
    core::PixelBuffer Take(const Show& show) {
        const HWND owner = CreateWindowExW(WS_EX_TOOLWINDOW, L"STATIC", L"", WS_POPUP, 0, 0, 1, 1,
                                           nullptr, nullptr, GetModuleHandleW(nullptr), nullptr);
        current_ = this;
        const UINT_PTR timer = SetTimer(nullptr, 0, kStepMs, OnTimer);
        ui::MenuState state;
        state.canPaste = true;
        show(owner, {stage_.Px(100), stage_.Px(100)}, state);
        KillTimer(nullptr, timer);
        current_ = nullptr;
        DestroyWindow(owner);
        if (!error_.empty()) {
            throw std::runtime_error(error_);
        }

        core::PixelBuffer result =
            WithShadow(std::move(image_), stage_.scale(), {line_, kMenuOutline});
        if (pointed_ != ui::Command::None) {
            const int margin = ShadowMargin(stage_.scale());
            DrawPointer(result, {margin + pointer_.x, margin + pointer_.y}, stage_.scale());
        }
        return result;
    }

private:
    static constexpr UINT kStepMs = 50;
    static constexpr int kMaxSteps = 100;
    static constexpr float kMenuOutline = 0.35f;
    static constexpr int kPointerX = 48;  // logical pixels from the left edge of the menu
    // The message that a menu's window takes to move its selection.
    static constexpr UINT kSelectItem = 0x01E5;

    static void CALLBACK OnTimer(HWND, UINT, UINT_PTR, DWORD) {
        if (current_) {
            // Nothing may be thrown through the menu's own loop.
            try {
                current_->Step();
            } catch (const std::exception& failure) {
                current_->error_ = failure.what();
                EndMenu();
            }
        }
    }

    static HWND FindMenu() {
        HWND menu = nullptr;
        EnumThreadWindows(
            GetCurrentThreadId(),
            [](HWND window, LPARAM found) -> BOOL {
                wchar_t name[16]{};
                GetClassNameW(window, name, static_cast<int>(std::size(name)));
                if (std::wstring_view(name) != L"#32768" || !IsWindowVisible(window)) {
                    return TRUE;
                }
                *reinterpret_cast<HWND*>(found) = window;
                return FALSE;
            },
            reinterpret_cast<LPARAM>(&menu));
        return menu;
    }

    void Step() {
        if (++steps_ > kMaxSteps) {
            throw std::runtime_error("A menu has not shown itself or keeps changing");
        }
        const HWND window = FindMenu();
        if (!window) {
            return;
        }
        if (GetDpiForWindow(window) != stage_.dpi()) {
            throw std::runtime_error("A menu has another display scale than the windows");
        }
        if (!selected_) {
            Select(window);
            selected_ = true;
            return;
        }
        core::PixelBuffer image = Opaque(Print(window, 0));
        const bool steady = image.width == image_.width && image.pixels == image_.pixels;
        image_ = std::move(image);
        if (steady) {
            line_ = LineAround(window);
            EndMenu();
        }
    }

    void Select(HWND window) {
        if (pointed_ == ui::Command::None) {
            return;
        }
        const auto menu = reinterpret_cast<HMENU>(SendMessageW(window, MN_GETHMENU, 0, 0));
        const int count = GetMenuItemCount(menu);
        int position = 0;
        while (position < count && GetMenuItemID(menu, position) != static_cast<UINT>(pointed_)) {
            ++position;
        }
        RECT item{};
        RECT frame{};
        if (position >= count || !GetMenuItemRect(nullptr, menu, position, &item) ||
            !GetWindowRect(window, &frame)) {
            throw std::runtime_error("A menu does not have the command to point at");
        }
        SendMessageW(window, kSelectItem, static_cast<WPARAM>(position), 0);
        if (!(GetMenuState(menu, position, MF_BYPOSITION) & MF_HILITE)) {
            throw std::runtime_error("Cannot select a command of a menu");
        }
        pointer_ = {stage_.Px(kPointerX), (item.top + item.bottom) / 2 - frame.top};
    }

    static inline MenuShot* current_ = nullptr;

    const Stage& stage_;
    ui::Command pointed_;
    core::PixelBuffer image_;
    int line_ = 1;     // around the menu
    POINT pointer_{};  // in the menu
    std::string error_;
    int steps_ = 0;
    bool selected_ = false;
};

core::PixelBuffer AddPhotosInMenu(const Studio& studio) {
    return MenuShot(studio.stage, ui::Command::AddPhotos).Take(ui::ShowTrayMenu);
}

core::PixelBuffer DeleteInMenu(const Studio& studio) {
    return MenuShot(studio.stage, ui::Command::Delete).Take(ui::ShowPhotoMenu);
}

core::PixelBuffer CropInMenuOfPhoto(const Studio& studio) {
    constexpr POINT kMenu{105, 50};
    // What is left of the houses beside the menu still shows what they are.
    const DeskPhoto photos[] = {{kHouses, kHousesSide, kTurnedAngle, {130, 180}}};
    core::PixelBuffer result = DrawPhotos(studio, {600, 360}, photos);
    const core::PixelBuffer menu =
        MenuShot(studio.stage, ui::Command::Crop).Take(ui::ShowPhotoMenu);
    const int margin = ShadowMargin(studio.stage.scale());
    DrawOver(result, menu, studio.stage.Px(kMenu.x) - margin, studio.stage.Px(kMenu.y) - margin);
    return result;
}

// The corner of a taskbar that has no icons of anyone in particular and whose
// clock stands still, so that it is the same on every computer. Gives the
// middle of the program's icon.
core::PixelBuffer DrawTaskbar(const Stage& stage, int width, POINT& icon) {
    constexpr int kHeight = 48;
    constexpr int kIconSide = 16;
    constexpr int kIconFromRight = 166;
    constexpr int kFirstSymbolFromRight = 136;
    constexpr int kSymbolStep = 26;
    constexpr const wchar_t* kSymbols[] = {L"\xE701", L"\xE767"};  // the network and the volume

    const float scale = stage.scale();
    win::LayerBitmap layer;
    if (!layer.Resize(width, stage.Px(kHeight))) {
        throw std::runtime_error("Cannot create a picture for the taskbar");
    }
    {
        Gdiplus::Graphics graphics(layer.dc());
        graphics.SetTextRenderingHint(Gdiplus::TextRenderingHintAntiAliasGridFit);
        graphics.Clear(Gdiplus::Color(255, 238, 243, 250));
        const Gdiplus::SolidBrush ink(Gdiplus::Color(255, 27, 27, 27));
        const Gdiplus::Font symbols(L"Segoe Fluent Icons", 16 * scale, Gdiplus::FontStyleRegular,
                                    Gdiplus::UnitPixel);
        const Gdiplus::Font text(L"Segoe UI", 12 * scale, Gdiplus::FontStyleRegular,
                                 Gdiplus::UnitPixel);
        Gdiplus::StringFormat toRight;
        toRight.SetAlignment(Gdiplus::StringAlignmentFar);
        const auto right = static_cast<float>(width);
        const float clock = right - 12 * scale;
        graphics.DrawString(L"12:00", -1, &text, Gdiplus::PointF(clock, 7 * scale), &toRight, &ink);
        graphics.DrawString(L"01.12.2026", -1, &text, Gdiplus::PointF(clock, 24 * scale), &toRight,
                            &ink);
        float fromRight = kFirstSymbolFromRight;
        for (const wchar_t* symbol : kSymbols) {
            graphics.DrawString(symbol, -1, &symbols,
                                Gdiplus::PointF(right - fromRight * scale, 15 * scale), &ink);
            fromRight -= kSymbolStep;
        }
    }
    const int side = stage.Px(kIconSide);
    const win::UniqueIcon glyph(static_cast<HICON>(
        LoadImageW(GetModuleHandleW(nullptr), MAKEINTRESOURCEW(IDI_TRAY_ON_LIGHT), IMAGE_ICON, side,
                   side, LR_DEFAULTCOLOR)));
    if (!glyph) {
        throw std::runtime_error("Cannot load the icon for the taskbar");
    }
    icon = {width - stage.Px(kIconFromRight), layer.height() / 2};
    DrawIconEx(layer.dc(), icon.x - side / 2, icon.y - side / 2, glyph.get(), side, side, 0,
               nullptr, DI_NORMAL);
    return Opaque(CopyOf(layer));
}

core::PixelBuffer MenuOverTaskbar(const Studio& studio) {
    const core::PixelBuffer menu = MenuShot(studio.stage, ui::Command::None).Take(ui::ShowTrayMenu);
    POINT icon{};
    const core::PixelBuffer taskbar = DrawTaskbar(studio.stage, menu.width, icon);
    // The menu stands on the taskbar, and its shadow falls on it.
    const int top = menu.height - ShadowMargin(studio.stage.scale());
    core::PixelBuffer result = Blank(menu.width, top + taskbar.height);
    DrawOver(result, taskbar, 0, top);
    DrawOver(result, menu, 0, 0);
    DrawPointer(result, {icon.x, top + icon.y}, studio.stage.scale());
    return result;
}

// --- The Photo Manager

struct ManagerDelegate final : ui::PhotoManagerDelegate {
    void OnManagerCommand(ui::Command, std::vector<core::PhotoId>,
                          std::optional<core::PhotoId>) override {}
    void OnManagerMoved(std::vector<core::PhotoId>, int, bool) override {}
    void OnManagerDroppedOnDesktop(std::vector<core::PhotoId>, POINT) override {}
    void OnManagerFilesDropped(std::vector<std::wstring>, std::optional<core::PhotoId>) override {}
    void OnManagerOptionsChanged(const ui::ManagerOptions&) override {}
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
class ShownManager {
public:
    ShownManager(const Studio& studio, SIZE size, std::span<const Tile> tiles)
        : stage_(studio.stage), window_({}, delegate_) {
        std::vector<ui::ManagerItem> items;
        for (const Tile& tile : tiles) {
            const auto id = static_cast<core::PhotoId>(items.size()) + 1;
            items.emplace_back(id, tile.caption, tile.lost);
        }
        if (!window_.Open(size.cx, size.cy, false, std::move(items))) {
            throw std::runtime_error("The Photo Manager did not open");
        }
        // On a small screen it opens smaller.
        AllowAnySize(window_.hwnd());
        SetWindowPos(window_.hwnd(), nullptr, 0, 0, stage_.Px(size.cx), stage_.Px(size.cy),
                     SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE);

        for (const auto& [id, side] : std::map(delegate_.needed)) {
            window_.SetThumbnail(id, Load(studio, tiles[id - 1].photo, side).pixels);
        }

        list_ = FindWindowExW(window_.hwnd(), nullptr, WC_LISTVIEWW, nullptr);
        if (!list_ || ListView_GetItemCount(list_) != static_cast<int>(tiles.size())) {
            throw std::runtime_error("The Photo Manager does not show the photos");
        }
        constexpr UINT kMarks = LVIS_SELECTED | LVIS_FOCUSED;
        ListView_SetItemState(list_, -1, 0, kMarks);
        for (int i = 0; i < static_cast<int>(tiles.size()); ++i) {
            if (tiles[i].selected) {
                ListView_SetItemState(list_, i, kMarks, kMarks);
            }
        }
    }

    // As after a frame was dragged around the tiles: it leaves the focus where
    // it was. With the focus on no tile, the first of the selected photos leads.
    void TakeTheFocusFromTheTiles() const { ListView_SetItemState(list_, -1, 0, LVIS_FOCUSED); }

    core::PixelBuffer Capture() const { return stage_.Capture(window_.hwnd()); }

    // The tiles, which must be in one row, without the window around them.
    core::PixelBuffer CaptureRow() const {
        RECT row{};
        const int count = ListView_GetItemCount(list_);
        for (int i = 0; i < count; ++i) {
            RECT tile{};
            ListView_GetItemRect(list_, i, &tile, LVIR_BOUNDS);
            if (i > 0 && tile.top != row.top) {
                throw std::runtime_error("The tiles do not fit into one row");
            }
            UnionRect(&row, &row, &tile);
        }
        return stage_.CapturePart(window_.hwnd(), list_, row);
    }

private:
    const Stage& stage_;
    ManagerDelegate delegate_;
    ui::PhotoManagerWindow window_;
    HWND list_ = nullptr;
};

// Wide enough for a row of four tiles, with some room left.
constexpr SIZE kRowOfTiles{660, 420};

core::PixelBuffer PhotoManager(const Studio& studio) {
    const Tile tiles[] = {
        {kHouses},   {kStaircase}, {kDog},  {kMonaLisa, kCaption, true},
        {kAntelope}, {kGourds},    {kRoad}, {kSloth},
    };
    return ShownManager(studio, {520, 400}, tiles).Capture();
}

core::PixelBuffer BlendedThumbnails(const Studio& studio) {
    const Tile tiles[] = {
        {kHouses},
        {kGourds, L"", true, true},
        {kSloth},
        {kRoad, L"", false, true},
    };
    return ShownManager(studio, kRowOfTiles, tiles).CaptureRow();
}

// The selection rectangle is drawn here: the list draws its own at times before
// it has drawn the tiles in it as selected.
core::PixelBuffer SelectedByMarquee(const Studio& studio) {
    const Tile tiles[] = {
        {kGourds, L"", true},
        {kRoad, L"", true},
        {kSloth, L"", true},
    };
    const ShownManager manager(studio, kRowOfTiles, tiles);
    manager.TakeTheFocusFromTheTiles();
    const core::PixelBuffer row = manager.CaptureRow();
    const Stage& stage = studio.stage;
    core::PixelBuffer result = Blank(row.width, row.height + stage.Px(30), 0xFFFFFFFF);
    DrawOver(result, row, 0, 0);
    const RECT marquee{Round(row.width * 0.2f), Round(row.height * 0.5f), Round(row.width * 0.87f),
                       result.height - stage.Px(6)};
    DrawMarquee(result, marquee);
    DrawPointer(result, {marquee.left, marquee.top}, stage.scale());
    return result;
}

// --- The other windows

struct CropDelegate final : ui::CropBoardDelegate {
    void OnCropPictureNeeded(ui::CropBoardWindow&, const std::filesystem::path&,
                             int token) override {
        needed = token;
    }
    bool OnCropApplied(core::PhotoId, ui::PictureEdit) override { return false; }
    void OnCropOptionsChanged(const ui::CropBoardOptions&) override {}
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

    const Stage& stage = studio.stage;
    CropDelegate delegate;
    ui::CropBoardWindow window(1, kSelected, {}, delegate);
    const core::ScreenRect area{0, 0, stage.Px(1000), stage.Px(kAreaHeight)};
    if (!window.Open(area, area, true)) {
        throw std::runtime_error("The Crop Board did not open");
    }
    AllowAnySize(window.hwnd());
    render::DecodedImage image = Load(studio, kMonaLisa, kFullSize);
    window.DeliverPicture(delegate.needed, std::move(image.pixels), image.fullWidth,
                          image.fullHeight);
    return stage.Capture(window.hwnd());
}

struct PropertiesDelegate final : ui::PropertiesDelegate {
    std::optional<core::PhotoStyle> StyleOf(core::PhotoId) const override { return style; }
    void ApplyStyle(core::PhotoId, const core::PhotoStyle& value) override { style = value; }
    void OnStylesChanged(const ui::PropertiesWindow&) override {}
    void OnStylesCommitted() override {}
    void OnEditorActivationChanged() override {}
    void OnEditorClosed() override {}
    core::PhotoStyle DefaultStyle() const override { return {}; }
    std::vector<core::Color> RecentColors() const override { return {}; }
    void OnColorChosen(core::Color) override {}

    core::PhotoStyle style = CaptionedStyle();
};

core::PixelBuffer Properties(const Studio& studio) {
    const Stage& stage = studio.stage;
    PropertiesDelegate delegate;
    ui::PropertiesWindow window({1}, 1, delegate);
    const core::ScreenRect area{0, 0, stage.Px(1000), stage.Px(700)};
    if (!window.Open(area, area, true)) {
        throw std::runtime_error("The properties window did not open");
    }
    return stage.Capture(window.hwnd());
}

// The window of the default style as it first opens, with a photo of the
// user's in its sample.
core::PixelBuffer DefaultStyle(const Studio& studio) {
    const Stage& stage = studio.stage;
    PropertiesDelegate delegate;
    delegate.style = {};
    ui::PropertiesWindow window({ui::kNoPhoto}, ui::kNoPhoto, delegate,
                                ui::PropertiesSubject::DefaultStyle);
    const core::ScreenRect area{0, 0, stage.Px(1000), stage.Px(700)};
    if (!window.Open(area, area, true)) {
        throw std::runtime_error("The window of the default style did not open");
    }
    window.SetSamplePicture(Load(studio, kHouses, window.SamplePictureSide()).pixels);
    return stage.Capture(window.hwnd());
}

core::PixelBuffer Options(const Studio& studio) {
    core::Settings settings;
    settings.language = studio.language;
    ui::OptionsWindow window(settings, {}, studio.languages, true, {}, {});
    if (!window.Open()) {
        throw std::runtime_error("The Settings window did not open");
    }
    GrowUntilNothingScrolls(window.hwnd());
    return studio.stage.Capture(window.hwnd());
}

constexpr std::array kScenes{
    Scene{L"tray_icon_menu", true, MenuOverTaskbar},
    Scene{L"photo_wnds", false, PhotosOnDesktop},
    Scene{L"addphotos_menu", true, AddPhotosInMenu},
    Scene{L"delphotos_menu", true, DeleteInMenu},
    Scene{L"photo_wnd_grip", false, PhotoWithGrip},
    Scene{L"photo_crop", true, CropInMenuOfPhoto},
    Scene{L"properties_wnd", true, Properties},
    Scene{L"defaultstyle_wnd", true, DefaultStyle},
    Scene{L"cropboard_wnd", true, CropBoard},
    Scene{L"photomanager_wnd", true, PhotoManager},
    Scene{L"mass_operations", false, SelectedByMarquee},
    Scene{L"blended_thumbs", false, BlendedThumbnails},
    Scene{L"options_wnd", true, Options},
};

}  // namespace

std::span<const Scene> Scenes() {
    return kScenes;
}

}  // namespace polarpins::shots
