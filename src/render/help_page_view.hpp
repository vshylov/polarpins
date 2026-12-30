// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#pragma once

#include <windows.h>

#include <d2d1.h>
#include <dwrite_2.h>
#include <wrl/client.h>

#include <array>
#include <functional>
#include <map>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "core/geometry.hpp"
#include "core/help_look.hpp"
#include "core/help_page.hpp"
#include "core/help_search.hpp"
#include "core/help_text.hpp"
#include "core/help_travel.hpp"
#include "render/help_pictures_ahead.hpp"
#include "render/image_codec.hpp"

namespace polarpins::render {

// The files of the help by their names: a picture as its page names it, and the two drawings
// below. Nothing for a name that has no file.
using HelpFiles = std::function<std::string_view(std::wstring_view name)>;

// The pictures of the program that a page names as "scene:" and a name (core::HelpSceneOf):
// the program draws them when they are shown, as it looks then. They come in pixels of the
// screen at the scale of the view, with clear pixels around what they show, and are as large
// as they come out. Nothing for a name that has no picture, and if it cannot be drawn.
using HelpScenePictures = std::function<core::PixelBuffer(std::wstring_view name)>;

// The wallpaper that the page stands on, 16 by 10, and the logo beside the name of the program,
// a square with clear pixels around its shape.
inline constexpr wchar_t kHelpWallpaperFile[] = L"wallpaper.jxr";
inline constexpr wchar_t kHelpLogoFile[] = L"logo.png";

// A link of the page, and a part of a text that a search has found.
using HelpLinkPlace = core::HelpLinkPlace;
using HelpMark = core::HelpMark;

// A page of the help, laid out for a pane and drawn into it: what a browser did for the help
// before. DirectWrite lays the texts out and Direct2D draws, with the numbers of
// core/help_look.hpp. Everything that is given and asked here is in logical pixels of the
// page, from its top left corner, but for the bitmap of Paint.
//
// One thread makes and uses a view, after COM has been initialized there. Laying a page out
// takes some milliseconds, and a picture is decoded when it is first drawn, so this is not for
// the thread of the photo windows.
// How far from what a pane shows the pictures of a page are made ahead, in heights of the
// pane, above it and below. The pictures farther away are made when the reader comes near
// them, so the help does not hold a whole page of pictures that nobody has scrolled to. Whether
// it should is the owner's to decide: see the roadmap.
inline constexpr float kHelpReadyReach = 2;

class HelpPageView {
public:
    HelpPageView(core::HelpPage page, HelpFiles files, HelpScenePictures scenes = {});
    ~HelpPageView();
    HelpPageView(const HelpPageView&) = delete;
    HelpPageView& operator=(const HelpPageView&) = delete;

    // False if Windows gave no Direct2D or DirectWrite: nothing is laid out or drawn then.
    bool ok() const { return target_ != nullptr; }
    const core::HelpPage& page() const { return page_; }

    // How many pixels of the screen a logical pixel is.
    void SetScale(float scale);
    // With a contrast theme the page has the colors of the theme, and no drawing behind a text.
    // Call it again when the theme has changed.
    void SetContrast(bool contrast);
    // In a dark window the sheet has the night of the cover with light letters. The cover, the
    // desktop around the sheet and the pictures stay as they are, and a contrast theme goes
    // before it.
    void SetDark(bool dark);

    // Lays the page out for a pane this wide, its scroll bar of the width `bar` counted in.
    void Layout(float pane, float bar);
    // A picture that the program draws has its place by what the page says of its size, until
    // it is drawn. Whether one has come out in another size since the page was laid out: the
    // page is to be laid out again then, with the picture as large as it is.
    bool NeedsLayout() const { return needsLayout_; }
    // Draws the pictures of the program that a pane shows which begins `top` below the
    // beginning of the page and is `viewHeight` high, those that are not drawn yet. True if
    // one of them needs the page laid out again: a pane does that before it draws the page,
    // so that no picture is seen in a place of another size.
    bool DrawScenesFor(float top, float viewHeight);
    // Forgets the pictures that the program has drawn: they would look otherwise now, as
    // after a change of its colors. They are drawn again when they are shown, and keep their
    // places.
    void ForgetScenes();
    // The same with other pictures of the program, as in another language.
    void SetScenes(HelpScenePictures scenes);

    // Has the pictures that take long made ahead from now on, on a thread of their own
    // (HelpPicturesAhead): those that the program draws, and the wallpaper at the sizes in
    // which it lies under a picture. The files and the scenes of the view are asked on that
    // thread as well then, so they hold what they need themselves. `window` gets `message`
    // posted whenever a picture is made, for ReadyAPicture to take it.
    void MakeAhead(HWND window, UINT message);
    // No longer: before the window goes that the pictures are drawn beside.
    void StopMakingAhead();
    // Says which pictures a pane is near that begins `top` below the beginning of the page,
    // for them to be made ahead. A pane calls it whenever it has drawn the page: a page that
    // scrolls then finds the pictures made that it comes to. Nothing without MakeAhead.
    void LookAhead(float top);
    // Whether the page as it was last drawn, on its way, has the wallpaper under a picture
    // from another of its sizes.
    bool ShowsAStandIn() const { return standIn_; }
    float height() const { return height_; }

    // Where a pane has to begin for a topic to open: with the text of its heading 20 px below
    // the top. Nothing for an anchor that the page does not have.
    std::optional<float> TopOf(std::wstring_view anchor) const;
    // The anchor of the topic that a pane beginning there shows: the last one that it has
    // reached. The first of the page if it has reached none.
    std::wstring_view TopicAt(float top) const;

    // Draws the part of the page that begins `top` below its beginning into the bitmap of
    // `dc`, which is `width` by `height` pixels of the screen. A page that is `onTheWay` to
    // another place shows this for a moment only: the wallpaper under a picture is then not
    // waited for at a size that is still being made ahead, and comes from another size.
    void Paint(HDC dc, int width, int height, float top, bool onTheWay = false);

    std::optional<HelpLinkPlace> LinkAt(float x, float y) const;
    const core::HelpLink* Link(HelpLinkPlace place) const;
    // The link under the pointer is drawn as one that can be clicked, and the one that the
    // keyboard is on has a frame.
    void SetPointedLink(std::optional<HelpLinkPlace> link);
    void SetFocusedLink(std::optional<HelpLinkPlace> link);
    // What a search has found, and which of it the search stands on.
    void SetMarks(std::vector<HelpMark> marks, std::optional<size_t> current);

    // Where a block lies, a picture in its block, and a part of a text: one box for every
    // line that the part is on. Empty for what the page does not have.
    core::RectF BoxOf(size_t block) const;
    core::RectF PictureBoxOf(size_t block) const;
    unsigned LinesOf(size_t block) const;
    std::vector<core::RectF> BoxesOf(size_t block, core::HelpRange range) const;
    // Where the lines of a block begin in its text, the first at 0, as it is laid out. Nothing
    // for a block without text, such as a picture.
    std::vector<size_t> LineStartsOf(size_t block) const;
    // The place in the text of a block before the letter at a point of the page, or after it
    // for its right half. Nothing for a point beside the lines of the block.
    std::optional<size_t> PlaceAt(size_t block, float x, float y) const;
    // Decodes one picture that the page would have to decode when it first shows it, or the
    // wallpaper at the size in which it lies under one: of the picture nearest to what a pane
    // shows of the page from `top` on, and no farther from it than kHelpReadyReach heights of
    // the pane. False if there is nothing left to decode there at the sizes of now, and before
    // the page has been drawn, as the height of its pane is not known then. A picture takes up
    // to some tens of milliseconds and the wallpaper a hundred, and a page that is scrolled
    // fast stood still for each. A pane calls this while its page rests.
    //
    // With MakeAhead, the pictures are made on the other thread, and this only takes one that
    // is made: false also while those that are left are still being made. The window is told
    // when one is.
    bool ReadyAPicture(float top);
    // What ReadyAPicture has left near a pane that begins there: how many pictures and sizes of
    // the wallpaper, and how many of them are made ahead by now and only to be taken.
    struct Lacking {
        size_t all = 0;
        size_t made = 0;
    };
    Lacking LackingNear(float top) const;

    // How many decoded pictures the view holds: at most one for each picture of the page,
    // however often the pane has changed its width.
    size_t picturesHeld() const { return pictures_.size(); }

private:
    // What the letters of a font have above and below their baseline, as parts of their size.
    struct Face {
        float ascent = 0.8f;
        float descent = 0.2f;
    };

    struct Words {
        Microsoft::WRL::ComPtr<IDWriteTextLayout> layout;
        core::HelpLayoutText shown;  // the text of the layout, and where the parts are in it
        float line = 0;              // the height of a line
        float baseline = 0;          // below the top of its line
        float ascent = 0;            // of the letters, in whole pixels as the browser has them
        float descent = 0;
        float height = 0;
        unsigned lines = 0;
    };

    struct Placed {
        core::RectF box;
        D2D1_POINT_2F text{};
        Words words;
        core::RectF picture;
        float rule = 0;      // the line above a heading
        float groupTop = 0;  // of the list of options that the block is in
        float groupBottom = 0;
    };

    // A picture of the page as it was last drawn: decoded at that width, or not readable.
    struct Picture {
        int width = -1;
        Microsoft::WRL::ComPtr<ID2D1Bitmap> bitmap;
    };

    struct Colors {
        D2D1_COLOR_F ground{};  // behind the text
        D2D1_COLOR_F text{};
        D2D1_COLOR_F ink{};  // headings, bold words and keys
        D2D1_COLOR_F link{};
        D2D1_COLOR_F pointedLink{};
        D2D1_COLOR_F line{};
        D2D1_COLOR_F marker{};
        D2D1_COLOR_F title{};
        D2D1_COLOR_F eyebrow{};  // and of the version
        D2D1_COLOR_F mark{};
        D2D1_COLOR_F markText{};
        D2D1_COLOR_F currentMark{};
        D2D1_COLOR_F currentMarkText{};
        D2D1_COLOR_F key{};   // the frame of a key
        D2D1_COLOR_F note{};  // a note, and the line around it
        D2D1_COLOR_F noteEdge{};
        D2D1_COLOR_F warning{};  // a warning, and the line around it
        D2D1_COLOR_F warningEdge{};
        D2D1_COLOR_F noteMark{};  // the disc before a note
        D2D1_COLOR_F onMark{};    // the letter on it, and the number on the head of a pin
    };

    std::wstring FirstFamily(std::initializer_list<const wchar_t*> names) const;
    Face FaceOf(const std::wstring& family, DWRITE_FONT_WEIGHT weight);
    Words MakeWords(const core::HelpBlock& block, float width);
    void ColorWords(size_t index);
    static std::vector<DWRITE_HIT_TEST_METRICS> PiecesOf(const Words& words, core::HelpRange range);
    void UseColors();

    Microsoft::WRL::ComPtr<ID2D1Bitmap> BitmapOf(const core::PixelBuffer& pixels) const;
    int WallpaperStep(float pixels) const;
    ID2D1Bitmap* WallpaperFor(float pixels, bool mayStandIn = false);
    ID2D1Bitmap* PictureOf(size_t block, int width, int height);
    Microsoft::WRL::ComPtr<ID2D1Bitmap> SceneOf(size_t block, std::wstring_view scene, int& width,
                                                int height);

    // What a picture near a pane still lacks: itself at the size of now, or the wallpaper
    // under it at that one.
    struct Lack {
        size_t block = 0;
        SIZE picture{};
        float wallpaper = 0;  // how many pixels wide the whole drawing would be
        float away = 0;       // from what the pane shows
    };
    std::vector<Lack> LacksNear(float top) const;
    std::wstring AheadNameOf(const Lack& lack) const;
    std::vector<std::wstring> AheadNamesOf(const std::vector<Lack>& lacks) const;
    HelpPicturesAhead::Maker MakerOfPictures() const;

    // The part of the wallpaper that lies under a picture, as Wallpaper is asked for it.
    struct Ground {
        D2D1_RECT_F area;
        D2D1_RECT_F view;
        bool cover;
        float atX;
        float atY;
    };
    std::optional<Ground> GroundOf(size_t index) const;
    static float WallpaperWidth(const D2D1_RECT_F& area, bool cover);
    float WallpaperPixels(const Ground& ground) const;
    float TaskbarIn(size_t index) const;

    float Snap(float value) const;
    D2D1_RECT_F Snapped(const core::RectF& box) const;
    ID2D1SolidColorBrush* Brush(const D2D1_COLOR_F& color, float alpha = 1.0f);
    void Wallpaper(const D2D1_RECT_F& area, const D2D1_RECT_F& view, bool cover, float atX,
                   float atY, bool underPicture = false);
    void Rounded(const D2D1_RECT_F& box, float radius, const D2D1_COLOR_F& color);
    void Outlined(const D2D1_RECT_F& box, float radius, const D2D1_COLOR_F& color);
    void PushRounded(const D2D1_RECT_F& box, float radius);
    void Pin(float x, float y, float size, bool shadow);
    void Letter(const wchar_t* text, const std::wstring& family, float size, const D2D1_RECT_F& box,
                const D2D1_COLOR_F& color);
    void DrawCover();
    void DrawSheet();
    void DrawBlock(size_t index);
    void DrawFigure(size_t index);
    void DrawWords(size_t index);

    core::HelpPage page_;
    HelpFiles files_;
    HelpScenePictures scenes_;
    ImageCodec codec_;
    std::wstring locale_;
    float scale_ = 1;
    bool contrast_ = false;
    bool dark_ = false;
    Colors colors_;

    Microsoft::WRL::ComPtr<ID2D1Factory> direct2d_;
    Microsoft::WRL::ComPtr<IDWriteFactory> directWrite_;
    Microsoft::WRL::ComPtr<IDWriteFontCollection> fonts_;
    Microsoft::WRL::ComPtr<IDWriteFontFallback> fallback_;
    Microsoft::WRL::ComPtr<ID2D1DCRenderTarget> target_;
    Microsoft::WRL::ComPtr<ID2D1GradientStopCollection> pinStops_;
    // The brushes that the layouts name for their parts: a layout keeps them, and a change of
    // their color changes what it draws.
    Microsoft::WRL::ComPtr<ID2D1SolidColorBrush> paint_;  // for everything else, one after another
    Microsoft::WRL::ComPtr<ID2D1SolidColorBrush> text_;
    Microsoft::WRL::ComPtr<ID2D1SolidColorBrush> ink_;
    Microsoft::WRL::ComPtr<ID2D1SolidColorBrush> link_;
    Microsoft::WRL::ComPtr<ID2D1SolidColorBrush> pointedLink_;
    Microsoft::WRL::ComPtr<ID2D1SolidColorBrush> quiet_;
    Microsoft::WRL::ComPtr<ID2D1SolidColorBrush> markText_;
    Microsoft::WRL::ComPtr<ID2D1SolidColorBrush> currentMarkText_;

    std::array<std::wstring, 4> families_;  // by core::HelpFace
    std::wstring serif_;                    // for the "i" of a note
    std::map<std::wstring, Face, std::less<>> faces_;

    std::vector<SIZE> sizes_;  // of the pictures in their own pixels, by block
    // Of the pictures that the program draws, in logical pixels: as the page says until one
    // is drawn, and as it came out after that.
    std::vector<D2D1_SIZE_F> sceneSizes_;
    bool needsLayout_ = false;
    std::map<int, Microsoft::WRL::ComPtr<ID2D1Bitmap>> wallpapers_;  // by their width
    bool onTheWay_ = false;               // the page as it is being drawn is gone in a moment
    bool standIn_ = false;                // one of them lay under a picture in place of another
    SIZE wallpaperSize_{};                // of its file; nothing if Windows cannot read it
    std::map<size_t, Picture> pictures_;  // by block
    Microsoft::WRL::ComPtr<ID2D1Bitmap> logo_;

    core::HelpLook look_;
    float content_ = 0;  // the width of the pane without its scroll bar
    float viewHeight_ = 0;
    float coverBottom_ = 0;
    float height_ = 0;
    D2D1_POINT_2F logoAt_{};
    std::vector<Placed> placed_;  // one for each block of the page
    std::map<std::wstring, float, std::less<>> tops_;
    std::vector<std::pair<float, size_t>> topics_;  // where a topic opens, and its block

    std::optional<HelpLinkPlace> pointed_;
    std::optional<HelpLinkPlace> focused_;
    std::vector<HelpMark> marks_;
    std::optional<size_t> currentMark_;

    // The last, so that its thread ends before anything else of the view goes.
    std::unique_ptr<HelpPicturesAhead> ahead_;
};

}  // namespace polarpins::render
