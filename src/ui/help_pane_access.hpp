// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#pragma once

#include <windows.h>

// The build leaves the COM headers out of windows.h, and UI Automation needs them.
#include <ole2.h>

#include <UIAutomation.h>
#include <wrl/client.h>

#include <optional>
#include <span>
#include <utility>
#include <vector>

#include "core/geometry.hpp"
#include "core/help_access.hpp"
#include "core/help_reading.hpp"
#include "win/com_object.hpp"

namespace polarpins::ui {

class HelpPane;

// The page of a help pane as UI Automation gives it to screen readers: a document with its
// headings, texts, lists, pictures and links (core::HelpAccessTree), each where the pane shows
// it, and with its text (core::HelpReading), which a screen reader reads by letters, words,
// lines and paragraphs (ui/help_pane_text). A screen reader can follow a link, give it the
// keyboard, and bring a part into the pane. This is the page itself, the root of the parts, and
// the window of the pane is its host.
//
// UI Automation calls it on the thread of the pane, which has COM, as the help thread does: a
// screen reader that asks waits for that thread, never for the thread of the photo windows.
class HelpPaneAccess final
    : public win::ComObject<IRawElementProviderSimple, IRawElementProviderFragment,
                            IRawElementProviderFragmentRoot, ITextProvider> {
public:
    explicit HelpPaneAccess(HelpPane& pane);

    // The pane has another page, as after a change of the language: what screen readers had
    // of the one before is gone.
    void PageChanged();
    // The pane has laid its page out again, for another width or scale: its lines are others.
    void LayoutChanged();
    // The keyboard of the pane has gone to a link, or off it.
    void FocusChanged();
    // The reader has moved about the page by hand, and reads on from what the pane shows.
    void ReaderMoved();
    // The pane is going. Nothing of it answers any more.
    void Disconnect();

    // For the parts of the page: the pane while it is there, the parts of the page, and which
    // page they are of.
    HelpPane* pane() const { return pane_; }
    const std::vector<core::HelpAccessNode>& nodes() const { return nodes_; }
    unsigned generation() const { return generation_; }
    // A part of the page as UI Automation gets it, and where it is on the page. The page itself
    // is this.
    Microsoft::WRL::ComPtr<IRawElementProviderFragment> FragmentOf(size_t node);
    core::RectF BoxOf(size_t node) const;
    // The text of the page, with the lines of the pane as it is laid out now, where a part of
    // the page is in it, and the innermost part that holds a part of the text: a link, a block,
    // a list, or else the page.
    const core::HelpReading& reading();
    std::pair<size_t, size_t> TextOf(size_t node) const;
    size_t NodeHolding(size_t start, size_t end) const;
    // A screen reader puts the reader at a place of the text, which comes into the pane. It is
    // the place that a screen reader is given when it asks where to read on.
    void PutReaderAt(size_t place);

    // IRawElementProviderSimple
    IFACEMETHODIMP get_ProviderOptions(ProviderOptions* options) override;
    IFACEMETHODIMP GetPatternProvider(PATTERNID pattern, IUnknown** provider) override;
    IFACEMETHODIMP GetPropertyValue(PROPERTYID property, VARIANT* answer) override;
    IFACEMETHODIMP get_HostRawElementProvider(IRawElementProviderSimple** host) override;

    // IRawElementProviderFragment
    IFACEMETHODIMP Navigate(NavigateDirection direction,
                            IRawElementProviderFragment** found) override;
    IFACEMETHODIMP GetRuntimeId(SAFEARRAY** id) override;
    IFACEMETHODIMP get_BoundingRectangle(UiaRect* rect) override;
    IFACEMETHODIMP GetEmbeddedFragmentRoots(SAFEARRAY** roots) override;
    IFACEMETHODIMP SetFocus() override;
    IFACEMETHODIMP get_FragmentRoot(IRawElementProviderFragmentRoot** root) override;

    // IRawElementProviderFragmentRoot
    IFACEMETHODIMP ElementProviderFromPoint(double x, double y,
                                            IRawElementProviderFragment** found) override;
    IFACEMETHODIMP GetFocus(IRawElementProviderFragment** focused) override;

    // ITextProvider
    IFACEMETHODIMP GetSelection(SAFEARRAY** ranges) override;
    IFACEMETHODIMP GetVisibleRanges(SAFEARRAY** ranges) override;
    IFACEMETHODIMP RangeFromChild(IRawElementProviderSimple* child,
                                  ITextRangeProvider** range) override;
    IFACEMETHODIMP RangeFromPoint(UiaPoint point, ITextRangeProvider** range) override;
    IFACEMETHODIMP get_DocumentRange(ITextRangeProvider** range) override;
    IFACEMETHODIMP get_SupportedTextSelection(SupportedTextSelection* selection) override;

private:
    void ReadPage();
    void ReadLines();
    std::pair<size_t, size_t> ShownBlocks() const;
    HRESULT GiveRanges(std::span<const std::pair<size_t, size_t>> parts, SAFEARRAY** ranges);

    HelpPane* pane_;
    std::vector<core::HelpAccessNode> nodes_;
    core::HelpReading reading_{core::HelpPage{}};
    bool linesOld_ = false;         // the pane has laid its page out since reading_ got its lines
    std::optional<size_t> reader_;  // where a screen reader has put the reader in the text
    unsigned generation_ = 0;
};

}  // namespace polarpins::ui
