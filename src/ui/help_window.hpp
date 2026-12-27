// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#pragma once

#include <functional>
#include <memory>
#include <string>
#include <string_view>
#include <vector>

#include "core/help_contents.hpp"
#include "core/profile_format.hpp"
#include "ui/help_pane.hpp"
#include "ui/help_scenes.hpp"
#include "ui/toolkit/sdi_window.hpp"

namespace polarpins::ui {

// Posted to HelpWindow by HelpHost: a topic to show, and what its pictures show has changed.
inline constexpr UINT kHelpShowTopicMessage = WM_APP + 1;
inline constexpr UINT kHelpScenesMessage = WM_APP + 2;

using HelpGeometry = core::HelpGeometry;

// The help: a table of contents, a search box and the page, which the program draws itself
// (see HelpPane). It lives on its own thread (see HelpHost).
class HelpWindow final : public SdiWindow, public HelpPaneHost {
public:
    // Opens a link to the web.
    using LinkOpener = std::function<void(const std::wstring& url)>;

    // The scenes are what the pictures of the page show that the program around the help
    // knows: see HelpSceneSetting.
    explicit HelpWindow(const HelpGeometry& geometry, HelpSceneSetting scenes = {});
    ~HelpWindow() override;

    // The pictures show something else now: they are drawn again.
    void SetScenes(HelpSceneSetting scenes);

    // Builds and shows the window with its contents, its search and the page at the topic.
    bool Open(std::wstring_view topic);
    void ShowTopic(const std::wstring& topic);

    // Enter and Escape in the search box. Returns true if the message was used.
    bool HandleKey(const MSG& message);
    HelpGeometry CurrentGeometry() const;

    // The page of the window. Null until the window is open.
    HelpPane* pane() const { return pane_.get(); }
    // The default browser opens a link to the web, unless a test gives another way.
    void SetLinkOpener(LinkOpener opener);

    // HelpPaneHost
    void OnHelpTopicShown(std::wstring_view anchor) override;
    void OnHelpWaysChanged() override;
    void OnHelpLinkOut(const std::wstring& target) override;

protected:
    void OnCommand(int id, int code, HWND control) override;
    LRESULT OnNotify(const NMHDR& header) override;
    void OnContentResized(const RECT& content) override;
    void OnBarsLayout() override;
    void OnDpiApplied() override;
    void OnActivated(bool active) override;
    void OnLanguageChanged() override;
    void OnPaletteChanged() override;
    LRESULT OnMessage(UINT message, WPARAM wParam, LPARAM lParam) override;

private:
    void BuildMenu();
    void CreateChildren();
    void BuildContents();
    void ScrollTreeToSelection();
    void RebuildTreeImages();
    void GiveChildrenThePalette();
    void DrawPageAhead(const core::ScreenRect& area);
    render::HelpScenePictures ScenePictures() const;

    void SelectTopic(std::wstring_view anchor);
    std::wstring SelectedAnchor() const;

    void UpdateCommands();
    void SizeSearchList();
    std::wstring SearchBoxText() const;
    void BeginSearch();
    void FindInPage(bool backward);

    int TreeWidth(const RECT& content) const;
    RECT SplitterRect() const;
    bool IsOverSplitter(POINT point) const;
    void PaintFrame(HDC dc) const;

    HelpGeometry geometry_;
    HelpSceneSetting scenes_;
    std::unique_ptr<HelpPane> pane_;
    LinkOpener openLink_;
    std::vector<core::HelpTopic> topics_;
    std::vector<HTREEITEM> treeItems_;
    std::string page_;
    std::wstring pendingTopic_;
    std::wstring appliedSearch_;
    HWND tree_ = nullptr;
    HWND searchBox_ = nullptr;
    win::UniqueImageList treeImages_;
    // For the search box: what it stands on, and in the dark palette its field and its list,
    // which have the colors of Windows in the light one.
    win::UniqueBrush barBrush_;
    win::UniqueBrush fieldBrush_;
    win::UniqueBrush listBrush_;
    bool syncingTree_ = false;
    bool draggingSplitter_ = false;
};

}  // namespace polarpins::ui
