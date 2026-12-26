// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#pragma once

#include <array>
#include <functional>
#include <initializer_list>
#include <memory>
#include <string>
#include <vector>

#include "core/profile_format.hpp"
#include "ui/toolkit/dialog_window.hpp"

namespace polarpins::ui {

enum class OptionsSection { Program, Photos, PhotoManager, CropBoard };

class OptionsPanel;

// The Settings window, as its English title calls it: the names in the code keep the older
// word. It has the program's settings, grouped into sections: a title over a card of rows.
// A section can be collapsed to its title, and the window scrolls when it is
// lower than its sections. OK gives the settings back as the rows have them.
class OptionsWindow final : public DialogWindow {
public:
    using ApplyHandler = std::function<void(const core::Settings&)>;
    using CollapseHandler = std::function<void(OptionsSection section, bool collapsed)>;

    // Where the program cannot start with Windows, the check box for that is off and cannot be
    // used, and OK gives its setting back as it came.
    OptionsWindow(core::Settings settings, const core::OptionsCollapsed& collapsed,
                  std::vector<strings::LanguageChoice> languages, bool canStartWithWindows,
                  ApplyHandler onApply, CollapseHandler onCollapse);
    ~OptionsWindow() override;

    // Opens in the middle of the screen that has the mouse pointer, or of the one that has
    // the point, if one is given.
    bool Open(const POINT* at = nullptr);
    // Closes the window without applying anything.
    void Dismiss() { Close(); }

protected:
    void OnCommand(int id, int code, HWND control) override;
    LRESULT OnCustomDraw(const NMCUSTOMDRAW& draw) override;
    bool IsOnCard(HWND control) const override;
    void OnPaintBackground(HDC dc, const RECT& client) override;
    void OnDpiApplied() override;
    void OnClientResized() override;
    void OnMinMaxInfo(MINMAXINFO& info) override;
    LRESULT OnMessage(UINT message, WPARAM wParam, LPARAM lParam) override;

private:
    friend class OptionsPanel;

    // A check box, or a label with a drop-down list at the end of the row.
    struct Row {
        HWND label = nullptr;  // only for rows with a drop-down list
        HWND control = nullptr;
        int labelWidth = 0;
        int controlWidth = 0;
    };

    struct Section {
        strings::Text title;
        HWND chevron = nullptr;
        std::vector<Row> rows;
        bool collapsed = false;
        int top = 0;  // of the title, in the panel as it is scrolled
    };

    Section& AddSection(OptionsSection id, strings::Text title, bool collapsed);
    HWND AddSwitch(Section& section, int id, strings::Text text, bool threeState = false);
    HWND AddSelect(Section& section, int id, strings::Text text,
                   const std::vector<std::wstring>& items);
    void MakeAsWideAsEachOther(std::initializer_list<HWND> lists);

    void BuildControls();
    void ComputeWidth();
    void LayoutWindow();
    void LayoutSections();
    void SuspendPanelRedraw();
    void ResumePanelRedraw();
    void UpdateScrollBar();
    void ScrollTo(int position);
    void EnsureVisible(HWND control);
    void ToggleSection(size_t index);
    void Apply();

    int ClientWidth() const;
    int ContentHeight() const;
    int FitClientHeight() const;
    int PanelHeight() const;
    int CardRight() const;
    void PaintPanel(HDC dc) const;

    core::Settings settings_;
    core::OptionsCollapsed collapsed_;
    std::vector<strings::LanguageChoice> languages_;
    bool canStartWithWindows_;
    ApplyHandler onApply_;
    CollapseHandler onCollapse_;
    std::unique_ptr<OptionsPanel> panel_;
    std::array<Section, 4> sections_;
    size_t sectionCount_ = 0;
    HWND okButton_ = nullptr;
    HWND cancelButton_ = nullptr;
    int buttonWidth_ = 0;  // of OK and of Cancel, which are as wide as each other
    int cardWidth_ = 0;    // without a scroll bar beside the cards
    int cardRight_ = 0;    // where the cards were last laid out to end
    int scrollY_ = 0;
    int sectionsScrollY_ = -1;  // the scroll position the sections were last placed for
    int panelRedrawSuspensions_ = 0;
    bool sectionsDirty_ = true;
    bool laidOut_ = false;

    HWND autoStart_ = nullptr;
    HWND language_ = nullptr;
    HWND systemAccent_ = nullptr;
    HWND naturalShuffling_ = nullptr;
    HWND adaptToResolution_ = nullptr;
    HWND bringForward_ = nullptr;
    HWND confirmDelete_ = nullptr;
    HWND thumbSize_ = nullptr;
    HWND reordering_ = nullptr;
    HWND dropping_ = nullptr;
    HWND managerBringForward_ = nullptr;
    HWND autoClose_ = nullptr;
    HWND grid_ = nullptr;
};

}  // namespace polarpins::ui
