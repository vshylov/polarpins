// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#pragma once

#include <windows.h>

#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

#include "core/geometry.hpp"
#include "core/help_page.hpp"
#include "core/help_search.hpp"
#include "core/help_travel.hpp"
#include "render/help_page_view.hpp"
#include "ui/help_pane_access.hpp"
#include "win/layer_bitmap.hpp"
#include "win/window.hpp"

namespace polarpins::ui {

class HelpPaneHost {
public:
    // The reader has gone to a topic: through a link of the page, or on the way back or
    // forward.
    virtual void OnHelpTopicShown(std::wstring_view anchor) = 0;
    // There may be a way back or forward now where there was none, or none where one was.
    virtual void OnHelpWaysChanged() = 0;
    // A link that leads out of the page was clicked.
    virtual void OnHelpLinkOut(const std::wstring& target) = 0;

protected:
    ~HelpPaneHost() = default;
};

// The page of the help in its window: it scrolls, follows the links, takes the keys that move
// about a page, and marks what a search has found. render::HelpPageView lays the page out and
// draws it. All places are in logical pixels of the page, as the view has them.
//
// It is made and used on the thread of the help window, which has COM. It decodes pictures
// when it first shows them, so it is not for the thread of the photo windows. The pictures
// that take long are made ahead on one more thread (render::HelpPicturesAhead), so that a page
// that scrolls does not wait for them.
class HelpPane final : public win::Window {
public:
    // The files are those of the page, and the scenes the pictures that the program draws for
    // it: see render::HelpFiles and render::HelpScenePictures. Both are asked on the thread
    // that makes pictures ahead as well, so they hold what they need themselves.
    HelpPane(HelpPaneHost& host, render::HelpFiles files, render::HelpScenePictures scenes = {});
    ~HelpPane() override;

    bool Create(HWND parent);

    // Shows a page. If the pane had one with as many blocks, as the page of another language
    // has, the reader stays where they were, and the ways back and forward stay. What a search
    // had found is gone.
    void SetPage(core::HelpPage page);

    // Opens a topic. From another topic, the place that the reader leaves becomes a stop of
    // the way back. Nothing for an anchor that the page does not have.
    void OpenTopic(std::wstring_view anchor);
    // The same without a way back: for the topic that the window opens with.
    void StartAt(std::wstring_view anchor);
    // The topic that was opened last, which the contents show.
    const std::wstring& topic() const { return topic_; }

    bool CanGoBack() const { return history_.CanGoBack(); }
    bool CanGoForward() const { return history_.CanGoForward(); }
    void GoBack();
    void GoForward();

    // Marks every place of the page that has the words, in either case, and returns how many
    // there are. No words, no marks.
    size_t Search(std::wstring_view words);
    // Goes to the next mark, or to the one before, and puts it in the middle of the pane.
    void FindNext(bool backward);

    // Lays the page out and draws it as a pane of this size shows it, in pixels: for a window
    // that is not shown yet, with the size that its pane is going to have. A page is drawn in a
    // tenth of a second the first time, most of it for its wallpaper, and in some milliseconds
    // after that: a window that left this to its first paint would appear with an empty page.
    void DrawAhead(int width, int height);

    // The window has another scale now.
    void ApplyScale();
    // With a contrast theme the page has the colors of the theme. Call it again when the theme
    // has changed.
    void SetContrast(bool contrast);
    // In a dark window the sheet of the page is dark, and so is the scroll bar of the pane.
    void SetDark(bool dark);
    // The program looks otherwise now, as with another accent color: its pictures in the page
    // are drawn again. With scenes, by those from now on: what they show has changed.
    void ForgetScenes();
    void SetScenes(render::HelpScenePictures scenes);

    // Where the pane begins below the top of the page, and where it is going while it scrolls.
    float top() const { return top_; }
    float wanted() const { return wanted_; }
    // The height of the pane, and the lowest place that it can begin at.
    float ViewHeight() const;
    float LastTop() const;
    const render::HelpPageView* view() const { return view_.get(); }
    // How large the picture is that the pane last drew its page into. Empty before the first.
    SIZE drawn() const { return {surface_.width(), surface_.height()}; }
    size_t marks() const { return marks_.size(); }
    std::optional<size_t> currentMark() const { return currentMark_; }
    std::optional<core::HelpLinkPlace> focusedLink() const { return focused_; }
    std::optional<core::HelpLinkPlace> pointedLink() const { return pointed_; }

    // What the pane gives screen readers (HelpPaneAccess), made when the first one asks.
    // Nothing for a pane without a window.
    Microsoft::WRL::ComPtr<IRawElementProviderFragmentRoot> Accessible();
    // Where a box of the page is on the screen, in its pixels, and the place of the page under
    // a point of the screen.
    RECT ScreenBoxOf(const core::RectF& box) const;
    core::PointF PagePointAt(POINT screen) const;
    // Whether the pane shows some of a box of the page.
    bool Shows(const core::RectF& box) const;
    bool HasKeyboard() const;
    // What a screen reader does on the page: it follows a link, gives the keyboard to one, and
    // brings a block into the pane, or the line of a letter of its text, at once.
    void FollowLink(core::HelpLinkPlace link);
    void FocusLink(core::HelpLinkPlace link);
    void ShowBlock(size_t block);
    void ShowPlace(size_t block, size_t letter);

protected:
    LRESULT OnMessage(UINT message, WPARAM wParam, LPARAM lParam) override;

private:
    // What the pane keeps when its page is laid out again: the topic that it is at, or else
    // the place in the page.
    struct Kept {
        bool atTopic = false;
        core::HelpPlace place;
    };

    float Scale() const;
    Kept Keeping() const;
    void LayOut(int pixels, const std::optional<Kept>& kept);
    void Relayout();
    void SettleScenes(int width, int height);
    bool Draw(int width, int height, float top);
    void UpdateScrollBar();
    void ScrollTo(float position, bool smooth);
    void ScrollByHand(float position, bool smooth);
    void StepScroll();
    void Redraw();

    core::HelpStop Here() const;
    void GoToStop(const core::HelpStop& stop);
    bool IsAtTopic() const;
    void Jump(std::wstring_view anchor, bool remember);

    std::optional<core::HelpLinkPlace> LinkUnder(LPARAM lParam) const;
    void PointAt(std::optional<core::HelpLinkPlace> link);
    void PointAgain();
    void Focus(std::optional<core::HelpLinkPlace> link);
    void MoveFocus(bool backward);
    void Follow(core::HelpLinkPlace place);
    void ShowPart(size_t block, core::HelpRange range, bool middle, bool smooth);
    void ShowMarks();

    void PaintInto(HDC dc);
    void OnScrollBar(int code);
    void OnWheel(int delta);
    void OnMouse(UINT message, LPARAM lParam);
    bool OnKey(WPARAM key);
    void ForgetReader();
    void ForgetAccess();

    HelpPaneHost& host_;
    render::HelpFiles files_;
    render::HelpScenePictures scenes_;
    std::unique_ptr<render::HelpPageView> view_;
    win::LayerBitmap surface_;
    std::vector<core::HelpSpan> blocks_;  // of the page as it is laid out
    float laidOutFor_ = 0;                // the width and the scale of that layout
    float laidOutAt_ = 0;
    float top_ = 0;
    float wanted_ = 0;                        // where a turn of the wheel is taking the page
    std::optional<std::wstring> startTopic_;  // to open once the pane has a width
    std::wstring topic_;
    core::HelpHistory history_;

    std::vector<std::wstring> folded_;  // the text of every block, for the search
    std::vector<core::HelpMark> marks_;
    std::optional<size_t> currentMark_;

    std::optional<core::HelpLinkPlace> pointed_;
    std::optional<core::HelpLinkPlace> focused_;
    std::optional<core::HelpLinkPlace> pressed_;
    POINT pointer_{};  // where the pointer was last, while it is over the pane
    bool watchingLeave_ = false;
    bool contrast_ = false;
    bool dark_ = false;
    Microsoft::WRL::ComPtr<HelpPaneAccess> access_;
};

}  // namespace polarpins::ui
