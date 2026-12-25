// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#pragma once

#include <windows.h>
#include <commctrl.h>

#include <initializer_list>
#include <set>
#include <string>
#include <utility>
#include <vector>

#include "core/color.hpp"
#include "core/window_placement.hpp"
#include "ui/strings.hpp"
#include "ui/toolkit/top_level_window.hpp"
#include "win/handles.hpp"

namespace polarpins::ui {

// Positions and sizes of controls are kept in logical pixels (96 DPI) and
// converted whenever the window's DPI changes.
struct LogicalRect {
    int x = 0;
    int y = 0;
    int width = 0;
    int height = 0;

    int right() const { return x + width; }
    int bottom() const { return y + height; }
};

// A header names a group of controls, and the title is the one line that says
// what a small window is about. Both stand out from the text by weight and by
// size, the title more, see chrome::HeadingFont.
enum class ControlFont { Body, Header, Title };

inline constexpr int kDialogMargin = 9;
inline constexpr int kComboBoxHeight = 24;  // of a closed drop-down list

COLORREF ToColorRef(core::Color color);
core::Color FromColorRef(COLORREF color);
core::ScreenRect WorkAreaAt(POINT point);

// The colors of the dialogs. The face has the tone of the frame windows' bars,
// see chrome::Palette, and the rest are shades of it. The strip with the buttons
// is a band of its own only with a high contrast theme.
core::Color FaceColor();
core::Color SectionTitleColor();
core::Color ButtonBarColor();
core::Color DarkBorderColor();

// A modeless top-level window with native controls, keyboard navigation and
// Per-Monitor V2 scaling. Push buttons, check boxes, sliders, drop-down lists,
// the frames of the edit fields and disabled labels are drawn by the program,
// the rest by the system.
class DialogWindow : public TopLevelWindow {
public:
    ~DialogWindow() override;

    // Call from the message loop. Returns true if a dialog handled the message.
    static bool RouteMessage(MSG& message);

protected:
    DialogWindow() = default;

    // Creates the hidden window on the monitor that contains the anchor point.
    bool CreateFrame(const std::wstring& title, DWORD style, POINT anchor);
    bool CreateFrame(strings::Text title, DWORD style, POINT anchor);

    // Controls created with a Text follow the interface language.
    HWND AddControl(const wchar_t* className, const wchar_t* text, DWORD style, int id,
                    const LogicalRect& rect, ControlFont font = ControlFont::Body,
                    DWORD exStyle = 0, HWND parent = nullptr);
    HWND AddControl(const wchar_t* className, strings::Text text, DWORD style, int id,
                    const LogicalRect& rect, ControlFont font = ControlFont::Body,
                    DWORD exStyle = 0, HWND parent = nullptr);
    HWND AddLabel(strings::Text text, const LogicalRect& rect, DWORD extraStyle = 0,
                  ControlFont font = ControlFont::Body, HWND parent = nullptr);
    HWND AddLabel(const wchar_t* text, const LogicalRect& rect, DWORD extraStyle = 0,
                  ControlFont font = ControlFont::Body, HWND parent = nullptr);
    // The default button is the window's main one and is drawn filled.
    HWND AddButton(int id, strings::Text text, const LogicalRect& rect, bool isDefault = false);
    // The box stands kCheckBoxPadding inside the rectangle, which should be
    // kCheckBoxHeight high, see ui/toolkit/check_box.hpp.
    HWND AddCheckBox(int id, strings::Text text, const LogicalRect& rect, bool threeState = false,
                     HWND parent = nullptr);
    // A single-line field in the frame of ui/toolkit/edit_box.hpp: its text stands in the
    // middle of the rectangle's height, whatever that is.
    HWND AddEdit(int id, const LogicalRect& rect, DWORD extraStyle = 0);
    // The rectangle is the row that the track runs across. The control is centered
    // on it and reaches a little beyond its ends, see core/value_slider.hpp.
    HWND AddTrackbar(int id, const LogicalRect& rect, int minimum, int maximum);
    // A drop-down list, kComboBoxHeight high when closed. The height of the
    // rectangle includes the open list. Its items are drawn through OnDrawItem.
    HWND AddComboBox(int id, const LogicalRect& rect, DWORD extraStyle = 0, HWND parent = nullptr);

    // How wide one line of the text is in the font, in logical pixels. A text
    // is as long as its translation, so what holds one is measured, not given.
    int TextWidth(const wchar_t* text, ControlFont font = ControlFont::Body) const;
    // The width of a push button that shows any of the captions: the widest of
    // them with a margin at each end, and the usual width at least.
    int ButtonWidth(std::initializer_list<const wchar_t*> captions, int usual) const;

    void MoveControl(HWND control, const LogicalRect& rect);
    // Moves controls of one parent in a single step, so they cannot draw over each other.
    void MoveControls(std::initializer_list<std::pair<HWND, LogicalRect>> moves);
    // Moves a slider to another row, see AddTrackbar.
    void MoveTrackbar(HWND trackbar, const LogicalRect& rect);
    // The control sits on the button bar and takes its background color.
    void MarkOnBar(HWND control);
    // The control's text takes the quieter color of a row's label.
    void MarkMuted(HWND control);

    // A lighter sheet with rounded corners under a group of controls. Given a
    // row height, hairlines divide it into rows. Controls that lie on a card
    // take its color for their background.
    void AddCard(const LogicalRect& rect, int rowHeight = 0);
    // Takes the cards away, for a window that lays them out anew.
    void ClearCards();

    // A hint that appears when the pointer rests on the control, for controls
    // that show a picture instead of a caption. Given as a Text, it follows the
    // interface language.
    void AddTooltip(HWND control, strings::Text text);
    void AddTooltip(HWND control, const std::wstring& text);

    void SetClientSize(int width, int height);
    int clientWidth() const { return clientWidth_; }
    int clientHeight() const { return clientHeight_; }

    void ShowCentered(const core::ScreenRect& area);
    void ShowBeside(const core::ScreenRect& area, const core::ScreenRect& subject);

    HFONT font(ControlFont kind) const;
    HBRUSH faceBrush() const { return faceBrush_.get(); }

    // The strip with the buttons: set off from the rest by a hairline.
    void DrawBottomBar(HDC dc, const RECT& client, int top) const;
    void DrawSideBar(HDC dc, const RECT& client, int left) const;

    virtual void OnCommand(int id, int code, HWND control);
    virtual void OnTrackbarChanged(HWND trackbar);
    // Draws the items of the drop-down lists. An override that draws them
    // otherwise, or draws other controls, need not pass them on.
    virtual void OnDrawItem(const DRAWITEMSTRUCT& item);
    // Whether the control lies on a card and takes its color for a background.
    // A window that paints cards of its own, not added with AddCard, says so here.
    virtual bool IsOnCard(HWND control) const;
    // Draws the push buttons and the check boxes. An override passes on what it
    // does not draw itself.
    virtual LRESULT OnCustomDraw(const NMCUSTOMDRAW& draw);
    virtual void OnPaintBackground(HDC dc, const RECT& client);
    virtual void OnPaintContent(HDC dc);
    virtual void OnDpiApplied();
    virtual void OnClientResized();
    virtual void OnMinMaxInfo(MINMAXINFO& info);
    // Controls and the title created with a Text are already updated.
    virtual void OnLanguageChanged();

    void ApplyLanguage() override;
    LRESULT OnMessage(UINT message, WPARAM wParam, LPARAM lParam) override;

private:
    struct ControlEntry {
        HWND control = nullptr;
        LogicalRect rect;
        ControlFont font = ControlFont::Body;
    };

    // Converting the edges, not the size, keeps neighbors from overlapping after rounding.
    int PxWidth(const LogicalRect& rect) const { return Px(rect.right()) - Px(rect.x); }
    int PxHeight(const LogicalRect& rect) const { return Px(rect.bottom()) - Px(rect.y); }

    struct Card {
        LogicalRect rect;
        int rowHeight = 0;
    };

    static LogicalRect TrackbarArea(const LogicalRect& row);
    void RememberRect(HWND control, const LogicalRect& rect);
    bool AddTip(HWND control, const wchar_t* text);
    void SizeComboBox(HWND comboBox) const;
    void DrawCards(HDC dc) const;
    void PaintClient(HDC dc);
    void ApplyDpi();
    void CreateFonts();
    void ApplyFonts();
    void ApplyPalette();
    void DrawBar(HDC dc, const RECT& bar, bool vertical) const;
    void ApplyClientSize();
    void Present(core::ScreenPoint position);
    LRESULT OnControlColor(HDC dc, HWND control) const;

    std::vector<ControlEntry> controls_;
    std::vector<std::pair<HWND, strings::Text>> texts_;
    std::set<HWND> barControls_;
    std::set<HWND> mutedControls_;
    std::vector<HWND> comboBoxes_;
    std::vector<Card> cards_;
    std::vector<std::pair<HWND, strings::Text>> tips_;
    HWND tooltips_ = nullptr;
    win::UniqueFont bodyFont_;
    win::UniqueFont headerFont_;
    win::UniqueFont titleFont_;
    win::UniqueBrush faceBrush_;
    win::UniqueBrush barBrush_;
    win::UniqueBrush cardBrush_;
    win::UniqueBrush fieldBrush_;  // of the dark palette: Windows has its own for a light field
    win::UniqueBrush listBrush_;   // behind the items of a list that has opened
    HWND mainButton_ = nullptr;
    int clientWidth_ = 0;
    int clientHeight_ = 0;
    bool applyingSize_ = false;
};

}  // namespace polarpins::ui
