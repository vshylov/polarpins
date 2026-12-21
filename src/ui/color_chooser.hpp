// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#pragma once

#include <array>
#include <functional>
#include <optional>
#include <string>
#include <vector>

#include "core/color.hpp"
#include "core/window_placement.hpp"
#include "ui/toolkit/dialog_window.hpp"

namespace polarpins::ui {

// The color picker: a field of saturation and value, a bar of hues, the
// color as a hex code and as red, green and blue, the color it was beside
// the new one, and a row of colors for one click: the ones chosen lately,
// filled up with stock ones.
class ColorChooser final : public DialogWindow {
public:
    // Receives the color to show on the photos, or nothing to restore them.
    using PreviewHandler = std::function<void(std::optional<core::Color>)>;
    // Receives the chosen color, or nothing if the choice was canceled.
    using ResultHandler = std::function<void(std::optional<core::Color>)>;

    // The recent colors come with the latest first.
    ColorChooser(core::Color color, const std::vector<core::Color>& recent,
                 PreviewHandler onPreview, ResultHandler onResult);

    bool Open(const std::wstring& title, const RECT& parentBounds);
    void Cancel();

protected:
    void OnCommand(int id, int code, HWND control) override;
    void OnDrawItem(const DRAWITEMSTRUCT& item) override;
    void OnPaintBackground(HDC dc, const RECT& client) override;
    void OnPaintContent(HDC dc) override;
    void OnDpiApplied() override;
    void OnLanguageChanged() override;
    void OnCloseRequested() override;
    LRESULT OnMessage(UINT message, WPARAM wParam, LPARAM lParam) override;

private:
    enum class DragTarget { None, SaturationValue, Hue };
    // Where a change of the color came from. The fields that the user is
    // typing into are left as typed.
    enum class Source { Pointer, Channels, Hex, Pick };

    // Gives the controls by the right edge their places, and the window its
    // width, for the texts as they are in the language and at the scale of the
    // moment.
    void LayoutControls();
    int ContentRight() const;  // logical pixels, as is the next
    int ClientWidth() const;

    // In the window's own pixels.
    core::ScreenRect FieldRect() const;
    core::ScreenRect HueRect() const;
    RECT HueThumbRect() const;
    RECT SwatchRect() const;

    void SetColor(core::Color color, Source source);
    void ApplyChange(Source source);
    void ShowFields(Source source);
    void UpdateQuickMark();
    void InvalidatePanel();
    void NotifyPreview();
    void Finish(std::optional<core::Color> result);
    void UpdateFromMouse(int x, int y);
    void SetHueHot(bool hot);
    void DrawQuickColor(const DRAWITEMSTRUCT& item, size_t index);
    int ReadField(int id) const;
    void WriteText(int id, const std::wstring& text);

    core::Color original_;
    core::Color color_;
    core::Hsv hsv_;
    std::vector<core::Color> quick_;
    std::vector<HWND> quickButtons_;
    int markedQuick_ = -1;  // the quick color that is the chosen one
    PreviewHandler onPreview_;
    ResultHandler onResult_;
    std::optional<core::Color> lastPreview_;
    HWND previewBox_ = nullptr;
    HWND okButton_ = nullptr;
    HWND cancelButton_ = nullptr;
    std::array<HWND, 3> channelLabels_{};  // the names under the fields of red, green and blue
    int contentWidth_ = 0;                 // between the margins of the window, in logical pixels
    int buttonWidth_ = 0;                  // of OK and of Cancel, which are as wide as each other
    DragTarget drag_ = DragTarget::None;
    bool hueHot_ = false;
    bool trackingLeave_ = false;
    // The color was given exactly, not through the coarser field and bar.
    bool exact_ = false;
    bool updatingFields_ = false;
    bool finished_ = false;
};

}  // namespace polarpins::ui
