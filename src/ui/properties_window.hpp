// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#pragma once

#include <array>
#include <map>
#include <memory>
#include <optional>
#include <vector>

#include "core/font_families.hpp"
#include "core/photo.hpp"
#include "core/photo_layout.hpp"
#include "core/pixel_buffer.hpp"
#include "core/window_placement.hpp"
#include "render/picture.hpp"
#include "ui/color_chooser.hpp"
#include "ui/toolkit/dialog_window.hpp"
#include "win/layer_bitmap.hpp"

namespace polarpins::ui {

class PropertiesWindow;

// What a properties window edits: the look of photos, or the default style,
// which new photos get and which no photo has. The delegate of a window for
// the default style keeps that one style under kNoPhoto.
enum class PropertiesSubject { Photos, DefaultStyle };
inline constexpr core::PhotoId kNoPhoto = 0;

class PropertiesDelegate {
public:
    virtual std::optional<core::PhotoStyle> StyleOf(core::PhotoId id) const = 0;
    virtual void ApplyStyle(core::PhotoId id, const core::PhotoStyle& style) = 0;
    // The look that the Defaults button gives: for photos the default style,
    // and for the default style the built-in one. A caption in it is not used.
    virtual core::PhotoStyle DefaultStyle() const = 0;
    // The styles of this window's photos changed, so other windows may need a refresh.
    virtual void OnStylesChanged(const PropertiesWindow& source) = 0;
    virtual void OnStylesCommitted() = 0;
    virtual void OnEditorActivationChanged() = 0;
    // A child color chooser has closed and can be destroyed later.
    virtual void OnEditorClosed() = 0;
    // The colors chosen lately in a color chooser, the latest first, and
    // one more of them.
    virtual std::vector<core::Color> RecentColors() const = 0;
    virtual void OnColorChosen(core::Color color) = 0;

protected:
    ~PropertiesDelegate() = default;
};

// Edits the caption, frame and shadow of one or several photos. Changes are
// visible at once. Cancel brings back the state from when the window opened.
//
// The list of fonts has a design once, whatever its weights. For a design of
// more weights than regular and bold, the bold button opens the list of them
// instead of switching between those two, and only then shows an arrow.
//
// The window of the default style has no photo on the desktop that shows the
// changes, so it shows a photo itself: a sample beside the controls. It has no
// caption to edit either, since every photo has its own.
class PropertiesWindow final : public DialogWindow {
public:
    // The identifiers of the window's controls. The list is here, and not in the source file,
    // for the smoke tests: they press the Defaults button in the window of a program that they
    // have started, and take its number from it.
    enum ControlId : int {
        kIdText = 100,
        kIdAlignLeft,
        kIdAlignCenter,
        kIdAlignRight,
        kIdFontSize,
        kIdTextColor,
        kIdFont,
        kIdBold,
        kIdItalic,
        kIdUnderline,
        kIdFrameSize,
        kIdFrameColor,
        kIdShadowSize,
        kIdShadowColor,
        kIdDefaults,
        kIdWeight,
    };

    // For the default style the photos are kNoPhoto alone.
    PropertiesWindow(std::vector<core::PhotoId> ids, core::PhotoId lead,
                     PropertiesDelegate& delegate,
                     PropertiesSubject subject = PropertiesSubject::Photos);
    ~PropertiesWindow() override;

    // Opens beside the subject, or in its middle when centered is set.
    bool Open(const core::ScreenRect& subject, const core::ScreenRect& workArea,
              bool centered = false);

    // The picture of the sample, in place of the drawing that it starts with.
    void SetSamplePicture(core::PixelBuffer pixels);
    // The longer side that the sample's picture needs at most, in pixels of the screen.
    int SamplePictureSide() const;

    const std::vector<core::PhotoId>& ids() const { return ids_; }
    bool Contains(core::PhotoId id) const;
    bool HasSamePhotos(std::vector<core::PhotoId> ids) const;
    // True if that is this window or one of its color choosers, and the active one as Windows
    // last told it (TopLevelWindow::active).
    bool IsActiveIn(HWND window) const;

    void RefreshControls();
    // Returns false when no photos are left.
    bool RemovePhoto(core::PhotoId id);
    void Cancel();
    void DestroyClosedChoosers();

protected:
    void OnCommand(int id, int code, HWND control) override;
    void OnTrackbarChanged(HWND trackbar) override;
    void OnDrawItem(const DRAWITEMSTRUCT& item) override;
    LRESULT OnCustomDraw(const NMCUSTOMDRAW& draw) override;
    void OnPaintBackground(HDC dc, const RECT& client) override;
    void OnPaintContent(HDC dc) override;
    void OnDpiApplied() override;
    void OnLanguageChanged() override;
    void OnCloseRequested() override;

private:
    enum class ColorSlot { Text, Frame, Shadow };
    static constexpr size_t kColorSlotCount = 3;
    static constexpr size_t SlotIndex(ColorSlot slot) { return static_cast<size_t>(slot); }
    static core::Color& ColorField(core::PhotoStyle& style, ColorSlot slot);

    struct ChooserSlot {
        std::unique_ptr<ColorChooser> chooser;
        std::map<core::PhotoId, core::Color> colorsBefore;
    };

    void BuildControls();
    HWND AddRowLabel(strings::Text text, int rowTop);
    void AddSizeRow(int rowTop, int trackbarId, int minimum, int maximum, ColorSlot slot,
                    int colorId, strings::Text colorName, HWND& trackbar);
    // Gives every control its place in its row, and the window its width, for
    // the texts as they are in the language and at the scale of the moment.
    void LayoutControls();
    void MeasureTexts();
    static LogicalRect LabelPlace(int rowTop, int width);
    int ValueX() const;     // where the controls of a row begin, after its label
    int CardWidth() const;  // of the cards with the rows
    int RowsWidth() const;
    void SetNumber(ColorSlot slot, int value);
    void DrawNumber(const DRAWITEMSTRUCT& item);
    void FillFontList();
    void UpdateFontItemHeights();
    const core::FontFamily* WeightFamily() const;
    void OpenWeightList(bool byMouse);
    void OnWeightListEvent(int code);
    void OnBoldClicked();
    win::UniqueFont CreateSampleFont(const core::FontWeight* weight) const;
    void DrawWeightItem(const DRAWITEMSTRUCT& item);
    static LRESULT CALLBACK BoldButtonProc(HWND button, UINT message, WPARAM wParam, LPARAM lParam,
                                           UINT_PTR id, DWORD_PTR self) noexcept;
    void Accept();
    void CloseChoosers();

    template <typename Change>
    void ChangeStyles(Change change);

    void SetAlign(core::TextAlign align);
    void OnFontPicked();
    void DrawFontItem(const DRAWITEMSTRUCT& item);
    void OpenChooser(ColorSlot slot);
    void OnChooserPreview(ColorSlot slot, std::optional<core::Color> color);
    void OnChooserResult(ColorSlot slot, std::optional<core::Color> color);
    void SetAllColors(ColorSlot slot, core::Color color);
    void RestoreColors(ColorSlot slot);

    bool forDefaultStyle() const { return subject_ == PropertiesSubject::DefaultStyle; }
    int WindowWidth() const;
    RECT SampleArea() const;  // the card of the sample, in pixels of the window
    void InvalidateSample() const;
    void RenderSample(const core::PhotoStyle& style);

    std::vector<core::PhotoId> ids_;
    core::PhotoId lead_;
    PropertiesDelegate& delegate_;
    PropertiesSubject subject_;
    // The sample of the default style: its picture, and the photo as it was
    // last drawn, which is drawn again only for another look or scale.
    std::unique_ptr<render::Picture> samplePicture_;
    win::LayerBitmap sampleLayer_;
    core::PhotoLayout sampleLayout_;
    std::optional<core::PhotoStyle> sampleStyle_;
    UINT sampleDpi_ = 0;
    std::map<core::PhotoId, core::PhotoStyle> originalStyles_;
    std::array<ChooserSlot, kColorSlotCount> choosers_;
    std::vector<std::unique_ptr<ColorChooser>> closedChoosers_;
    std::array<core::Color, kColorSlotCount> swatchColors_;

    // What MeasureTexts found, in logical pixels.
    int labelWidth_ = 0;       // of the column of the labels
    int alignLabelWidth_ = 0;  // of the label of the alignment, which may be wider
    int alignX_ = 0;           // where the alignment buttons begin
    int contentRight_ = 0;     // where the rows end, within the padding of their card
    int okWidth_ = 0;          // of OK and of Cancel, which are as wide as each other
    int defaultsWidth_ = 0;

    std::array<HWND, 3> headers_{};  // the titles of the sections
    HWND sampleHeader_ = nullptr;
    HWND defaultsButton_ = nullptr;
    HWND okButton_ = nullptr;
    HWND cancelButton_ = nullptr;
    HWND textEdit_ = nullptr;
    HWND textLabel_ = nullptr;
    HWND fontLabel_ = nullptr;
    HWND alignLabel_ = nullptr;
    std::array<HWND, 3> alignButtons_{};
    std::array<HWND, 3> styleButtons_{};
    HWND fontSize_ = nullptr;
    HWND fontCombo_ = nullptr;
    // The list of weights is the list of a drop-down list that is never shown
    // itself: it lies under the style buttons, and the bold button opens it.
    HWND weightCombo_ = nullptr;
    core::FontCatalog fonts_;
    core::FontSummary shownFonts_;  // of the photos, as the controls show it
    bool openingWeights_ = false;
    HWND frameSize_ = nullptr;
    HWND shadowSize_ = nullptr;
    // The size and the color of the caption, the frame and the shadow share a
    // row each, so the value of a size is kept under the slot of its color.
    std::array<HWND, kColorSlotCount> swatches_{};
    std::array<HWND, kColorSlotCount> numbers_{};
    std::array<HWND, kColorSlotCount> sizeLabels_{};
    bool updating_ = false;
};

}  // namespace polarpins::ui
