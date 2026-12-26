// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#pragma once

#include <windows.h>
#include <commctrl.h>

#include <memory>
#include <span>
#include <string>
#include <vector>

#include "core/window_placement.hpp"
#include "ui/strings.hpp"
#include "ui/toolkit/status_strip.hpp"
#include "ui/toolkit/toolbar_icons.hpp"
#include "ui/toolkit/top_level_window.hpp"
#include "win/handles.hpp"

namespace polarpins::ui {

// A toolbar button. A command of 0 makes a separator. A button without an icon
// but with blankWidth only reserves room for a control placed over it.
struct ToolButtonSpec {
    int command = 0;
    ToolbarIcon icon = ToolbarIcon::None;
    strings::Text text;
    int blankWidth = 0;  // logical pixels
};

// A resizable top-level window with a menu, a toolbar and a status bar.
class SdiWindow : public TopLevelWindow {
public:
    ~SdiWindow() override;

    // Call from the message loop. Returns true if a keyboard shortcut was handled.
    static bool RouteMessage(MSG& message);

protected:
    SdiWindow() = default;

    // Creates the hidden window on the monitor that contains the anchor point.
    bool CreateFrame(strings::Text title, int logicalWidth, int logicalHeight, POINT anchor);
    // Opens beside the subject if there is one, otherwise centered in the area.
    void ShowFrame(const core::ScreenRect& area, bool maximized,
                   const core::ScreenRect* subject = nullptr);
    // The same in two steps, for a window that has something to make ready in between: the
    // hidden window gets its place and its size, and then it is shown.
    void PlaceFrame(const core::ScreenRect& area, const core::ScreenRect* subject = nullptr);
    void ShowPlacedFrame(bool maximized);

    // Items added with a Text follow the interface language.
    HMENU AddSubmenu(HMENU parent, strings::Text text);
    void AddItem(HMENU menu, int command, strings::Text text);
    static void AddItem(HMENU menu, int command, const wchar_t* text);
    static void AddSeparator(HMENU menu);
    // Gives the window its menu bar.
    void AttachMenu(HMENU bar);
    void AddToolbar(std::span<const ToolButtonSpec> buttons);
    // A second toolbar at the right edge. It moves under the first when they do not fit.
    void AddTrailingToolbar(std::span<const ToolButtonSpec> buttons);
    // The right edges of the parts in logical pixels. The last part takes the rest.
    void AddStatusBar(std::span<const int> rightEdges);
    // A slider at the right edge of the status bar, with positions 0..count-1.
    void AddStatusSlider(int count, int position);
    void SetStatusSlider(int position);
    void SetAccelerators(std::span<const ACCEL> accelerators);
    void SetStatusText(int part, const std::wstring& text);
    void EnableCommand(int command, bool enabled);
    void CheckCommand(int command, bool checked);

    // The client area between the toolbar and the status bar.
    RECT ContentRect() const;
    // The client width that keeps all the toolbar buttons in one row.
    int ToolbarFullWidth() const;
    // A toolbar button's rectangle in client coordinates.
    bool ToolbarItemRect(int command, RECT& rect) const;
    HFONT bodyFont() const { return bodyFont_.get(); }

    virtual void OnCommand(int id, int code, HWND control);
    virtual LRESULT OnNotify(const NMHDR& header);
    virtual void OnContentResized(const RECT& content);
    // The toolbars have got their final positions.
    virtual void OnBarsLayout();
    virtual void OnDpiApplied();
    virtual void OnMenuOpening();
    virtual void OnFilesDropped(const std::vector<std::wstring>& files, POINT clientPoint);
    // Menus, toolbars and the title are already updated.
    virtual void OnLanguageChanged();
    // The user has moved the status bar's slider.
    virtual void OnStatusSlider(int position);
    // The system colors or the contrast theme have changed.
    virtual void OnPaletteChanged();

    void ApplyLanguage() override;
    LRESULT OnMessage(UINT message, WPARAM wParam, LPARAM lParam) override;

private:
    struct Toolbar {
        HWND hwnd = nullptr;
        std::vector<ToolButtonSpec> buttons;
        win::UniqueImageList images;
        win::UniqueImageList disabledImages;  // only in a contrast theme and on the dark bars
    };
    struct MenuText {
        HMENU menu = nullptr;
        UINT command = 0;         // for an item
        HMENU submenu = nullptr;  // for a submenu
        strings::Text text;
    };

    void CreateBodyFont();
    bool NeedsAnotherFont() const;
    void CreateToolbar(Toolbar& bar, std::span<const ToolButtonSpec> buttons, DWORD extraStyle);
    void AddToolbarButtons(const Toolbar& bar);
    void RebuildToolbarImages(Toolbar& bar);
    void ApplyBlankWidths(const Toolbar& bar);
    void RebuildToolbarButtons(const Toolbar& bar);
    void ApplyToolbarMetrics(const Toolbar& bar);
    void LayoutToolbars();
    void DrawToolbarBackground(HDC dc, HWND bar) const;
    LRESULT DrawToolButton(NMTBCUSTOMDRAW& draw) const;
    COLORREF DisabledToolColor() const;
    void DrawDisabledToolText(const NMTBCUSTOMDRAW& draw, const Toolbar& bar) const;
    void DrawToolSeparators(HDC dc, const Toolbar& bar) const;
    void ApplyPalette();
    void PaintBackground(HDC dc) const;
    int HairlineWidth() const;
    void LayoutBars();
    void ApplyDpi();

    Toolbar toolbar_;
    Toolbar trailingBar_;
    std::vector<MenuText> menuTexts_;
    strings::Text title_;
    std::unique_ptr<StatusStrip> status_;
    win::UniqueBrush baseBrush_;
    win::UniqueAccel accelerators_;
    win::UniqueFont bodyFont_;
    std::wstring bodyFamily_;  // of the font above
    int barsHeight_ = 0;
};

}  // namespace polarpins::ui
