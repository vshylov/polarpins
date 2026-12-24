// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include "ui/help_pane_access.hpp"

#include <algorithm>
#include <cmath>
#include <limits>
#include <optional>
#include <string>
#include <string_view>
#include <utility>

#include "render/help_page_view.hpp"
#include "ui/help_pane.hpp"
#include "ui/help_pane_text.hpp"

namespace polarpins::ui {
namespace {

using core::HelpAccessKind;
using core::HelpAccessNode;
using Microsoft::WRL::ComPtr;

// UI Automation calls the parts of the page on the thread of the pane, through COM.
constexpr ProviderOptions kOptions =
    ProviderOptions_ServerSideProvider | ProviderOptions_UseComThreading;

CONTROLTYPEID ControlTypeOf(HelpAccessKind kind) {
    switch (kind) {
        case HelpAccessKind::Document:
            return UIA_DocumentControlTypeId;
        case HelpAccessKind::List:
            return UIA_ListControlTypeId;
        case HelpAccessKind::ListItem:
            return UIA_ListItemControlTypeId;
        case HelpAccessKind::Picture:
            return UIA_ImageControlTypeId;
        case HelpAccessKind::Link:
            return UIA_HyperlinkControlTypeId;
        default:
            return UIA_TextControlTypeId;  // a heading is a text with a level
    }
}

HRESULT GiveText(VARIANT* value, std::wstring_view text) {
    value->vt = VT_BSTR;
    value->bstrVal = SysAllocStringLen(text.data(), static_cast<UINT>(text.size()));
    return value->bstrVal ? S_OK : E_OUTOFMEMORY;
}

void GiveNumber(VARIANT* value, int number) {
    value->vt = VT_I4;
    value->lVal = number;
}

void GiveFlag(VARIANT* value, bool flag) {
    value->vt = VT_BOOL;
    value->boolVal = flag ? VARIANT_TRUE : VARIANT_FALSE;
}

bool IsEmpty(const core::RectF& box) {
    return box.width <= 0 && box.height <= 0;
}

core::RectF Union(const core::RectF& one, const core::RectF& other) {
    if (IsEmpty(one)) {
        return other;
    }
    if (IsEmpty(other)) {
        return one;
    }
    const float left = std::min(one.x, other.x);
    const float top = std::min(one.y, other.y);
    return {left, top, std::max(one.right(), other.right()) - left,
            std::max(one.bottom(), other.bottom()) - top};
}

bool Holds(const core::RectF& box, core::PointF point) {
    return point.x >= box.x && point.x < box.right() && point.y >= box.y && point.y < box.bottom();
}

// A part of the page below the page itself: a block, a list of blocks or a link. It answers as
// long as the pane has the page that it was made for.
class HelpPaneElement final
    : public win::ComObject<IRawElementProviderSimple, IRawElementProviderFragment, IInvokeProvider,
                            IScrollItemProvider> {
public:
    HelpPaneElement(ComPtr<HelpPaneAccess> root, size_t node)
        : root_(std::move(root)), generation_(root_->generation()), node_(node) {}

    // IRawElementProviderSimple
    IFACEMETHODIMP get_ProviderOptions(ProviderOptions* options) override {
        if (!options) {
            return E_INVALIDARG;
        }
        *options = kOptions;
        return S_OK;
    }

    IFACEMETHODIMP GetPatternProvider(PATTERNID pattern, IUnknown** provider) override {
        if (!provider) {
            return E_INVALIDARG;
        }
        *provider = nullptr;
        const HelpAccessNode* node = Node();
        if (!node) {
            return UIA_E_ELEMENTNOTAVAILABLE;
        }
        if (pattern == UIA_InvokePatternId && node->kind == HelpAccessKind::Link) {
            *provider = static_cast<IInvokeProvider*>(this);
        } else if (pattern == UIA_ScrollItemPatternId) {
            *provider = static_cast<IScrollItemProvider*>(this);
        }
        if (*provider) {
            (*provider)->AddRef();
        }
        return S_OK;
    }

    IFACEMETHODIMP GetPropertyValue(PROPERTYID property, VARIANT* answer) override {
        if (!answer) {
            return E_INVALIDARG;
        }
        answer->vt = VT_EMPTY;
        const HelpAccessNode* node = Node();
        if (!node) {
            return UIA_E_ELEMENTNOTAVAILABLE;
        }
        const HelpPane& pane = *root_->pane();
        switch (property) {
            case UIA_ControlTypePropertyId:
                GiveNumber(answer, ControlTypeOf(node->kind));
                break;
            case UIA_NamePropertyId:
                return GiveText(answer, node->name);
            case UIA_AutomationIdPropertyId:
                // A heading is known by the topic that opens at it, in every language.
                if (!node->anchor.empty()) {
                    return GiveText(answer, node->anchor);
                }
                break;
            case UIA_HeadingLevelPropertyId:
                if (node->kind == HelpAccessKind::Heading) {
                    GiveNumber(answer, HeadingLevel1 + node->level - 1);
                }
                break;
            case UIA_IsKeyboardFocusablePropertyId:
                GiveFlag(answer, node->kind == HelpAccessKind::Link);
                break;
            case UIA_HasKeyboardFocusPropertyId:
                GiveFlag(answer, IsFocused(*node));
                break;
            case UIA_IsOffscreenPropertyId:
                GiveFlag(answer, !pane.Shows(root_->BoxOf(node_)));
                break;
            case UIA_PositionInSetPropertyId:
                if (node->position > 0) {
                    GiveNumber(answer, node->position);
                }
                break;
            case UIA_SizeOfSetPropertyId:
                if (node->count > 0) {
                    GiveNumber(answer, node->count);
                }
                break;
            default:
                break;
        }
        return S_OK;
    }

    IFACEMETHODIMP get_HostRawElementProvider(IRawElementProviderSimple** host) override {
        if (!host) {
            return E_INVALIDARG;
        }
        *host = nullptr;
        return S_OK;
    }

    // IRawElementProviderFragment
    IFACEMETHODIMP Navigate(NavigateDirection direction,
                            IRawElementProviderFragment** found) override {
        if (!found) {
            return E_INVALIDARG;
        }
        *found = nullptr;
        const HelpAccessNode* node = Node();
        if (!node) {
            return UIA_E_ELEMENTNOTAVAILABLE;
        }
        const std::vector<HelpAccessNode>& nodes = root_->nodes();
        const std::vector<size_t>& siblings = nodes[node->parent].children;
        const auto at = std::ranges::find(siblings, node_);
        std::optional<size_t> next;
        switch (direction) {
            case NavigateDirection_Parent:
                next = node->parent;
                break;
            case NavigateDirection_NextSibling:
                if (at != siblings.end() && at + 1 != siblings.end()) {
                    next = *(at + 1);
                }
                break;
            case NavigateDirection_PreviousSibling:
                if (at != siblings.end() && at != siblings.begin()) {
                    next = *(at - 1);
                }
                break;
            case NavigateDirection_FirstChild:
                if (!node->children.empty()) {
                    next = node->children.front();
                }
                break;
            case NavigateDirection_LastChild:
                if (!node->children.empty()) {
                    next = node->children.back();
                }
                break;
            default:
                break;
        }
        if (next.has_value()) {
            *found = root_->FragmentOf(*next).Detach();
        }
        return S_OK;
    }

    IFACEMETHODIMP GetRuntimeId(SAFEARRAY** id) override {
        if (!id) {
            return E_INVALIDARG;
        }
        *id = nullptr;
        if (!Node()) {
            return UIA_E_ELEMENTNOTAVAILABLE;
        }
        // Unique under the window of the pane, and another one for the page of another
        // language, whose parts are others.
        int parts[] = {UiaAppendRuntimeId, static_cast<int>(generation_), static_cast<int>(node_)};
        SAFEARRAY* made = SafeArrayCreateVector(VT_I4, 0, 3);
        if (!made) {
            return E_OUTOFMEMORY;
        }
        for (LONG i = 0; i < 3; ++i) {
            SafeArrayPutElement(made, &i, &parts[i]);
        }
        *id = made;
        return S_OK;
    }

    IFACEMETHODIMP get_BoundingRectangle(UiaRect* rect) override {
        if (!rect) {
            return E_INVALIDARG;
        }
        *rect = {};
        if (!Node()) {
            return UIA_E_ELEMENTNOTAVAILABLE;
        }
        const core::RectF box = root_->BoxOf(node_);
        if (!IsEmpty(box)) {
            const RECT screen = root_->pane()->ScreenBoxOf(box);
            *rect = {static_cast<double>(screen.left), static_cast<double>(screen.top),
                     static_cast<double>(screen.right - screen.left),
                     static_cast<double>(screen.bottom - screen.top)};
        }
        return S_OK;
    }

    IFACEMETHODIMP GetEmbeddedFragmentRoots(SAFEARRAY** roots) override {
        if (!roots) {
            return E_INVALIDARG;
        }
        *roots = nullptr;
        return S_OK;
    }

    IFACEMETHODIMP SetFocus() override {
        const HelpAccessNode* node = Node();
        if (!node) {
            return UIA_E_ELEMENTNOTAVAILABLE;
        }
        if (node->kind == HelpAccessKind::Link) {
            root_->pane()->FocusLink({*node->block, *node->link});
        }
        return S_OK;
    }

    IFACEMETHODIMP get_FragmentRoot(IRawElementProviderFragmentRoot** root) override {
        if (!root) {
            return E_INVALIDARG;
        }
        *root = nullptr;
        if (!Node()) {
            return UIA_E_ELEMENTNOTAVAILABLE;
        }
        return root_.CopyTo(root);
    }

    // IInvokeProvider
    IFACEMETHODIMP Invoke() override {
        const HelpAccessNode* node = Node();
        if (!node) {
            return UIA_E_ELEMENTNOTAVAILABLE;
        }
        if (node->kind != HelpAccessKind::Link) {
            return UIA_E_INVALIDOPERATION;
        }
        root_->pane()->FollowLink({*node->block, *node->link});
        return S_OK;
    }

    // IScrollItemProvider
    IFACEMETHODIMP ScrollIntoView() override {
        const HelpAccessNode* node = Node();
        if (!node) {
            return UIA_E_ELEMENTNOTAVAILABLE;
        }
        // A list begins where its first item does.
        const HelpAccessNode* first = node;
        while (!first->block.has_value() && !first->children.empty()) {
            first = &root_->nodes()[first->children.front()];
        }
        if (first->block.has_value()) {
            root_->pane()->ShowBlock(*first->block);
        }
        return S_OK;
    }

private:
    // The part, as long as the pane has the page that it is of.
    const HelpAccessNode* Node() const {
        if (!root_->pane() || root_->generation() != generation_ ||
            node_ >= root_->nodes().size()) {
            return nullptr;
        }
        return &root_->nodes()[node_];
    }

    bool IsFocused(const HelpAccessNode& node) const {
        const std::optional<core::HelpLinkPlace> focused = root_->pane()->focusedLink();
        return node.kind == HelpAccessKind::Link && root_->pane()->HasKeyboard() &&
               focused.has_value() && focused->block == node.block && focused->link == node.link;
    }

    ComPtr<HelpPaneAccess> root_;
    unsigned generation_;
    size_t node_;
};

}  // namespace

HelpPaneAccess::HelpPaneAccess(HelpPane& pane) : pane_(&pane) {
    ReadPage();
}

void HelpPaneAccess::ReadPage() {
    nodes_ = pane_->view() ? core::HelpAccessTree(pane_->view()->page())
                           : core::HelpAccessTree(core::HelpPage{});
    ReadLines();
    ++generation_;
}

const core::HelpReading& HelpPaneAccess::reading() {
    if (linesOld_ && pane_) {
        ReadLines();
    }
    return reading_;
}

// The text of the page with the lines of its layout, which a screen reader reads one by one.
void HelpPaneAccess::ReadLines() {
    linesOld_ = false;
    const render::HelpPageView* view = pane_->view();
    if (!view) {
        reading_ = core::HelpReading(core::HelpPage{});
        return;
    }
    std::vector<std::vector<size_t>> lines;
    for (size_t block = 0; block < view->page().blocks.size(); ++block) {
        lines.push_back(view->LineStartsOf(block));
    }
    reading_ = core::HelpReading(view->page(), lines);
}

void HelpPaneAccess::LayoutChanged() {
    // The text stays, and so do the parts of it that screen readers have. Its lines are read
    // when a screen reader next asks for the text, not with every layout: a pane that is being
    // resized lays out again and again, and reading them made each layout half as long again.
    linesOld_ = true;
}

std::pair<size_t, size_t> HelpPaneAccess::TextOf(size_t node) const {
    if (node == 0 || node >= nodes_.size()) {
        return {0, reading_.size()};
    }
    const HelpAccessNode& of = nodes_[node];
    if (!of.block.has_value()) {
        // A list, from its first item to its last.
        return of.children.empty() ? std::pair<size_t, size_t>{0, 0}
                                   : std::pair{TextOf(of.children.front()).first,
                                               TextOf(of.children.back()).second};
    }
    const size_t start = reading_.StartOf(*of.block);
    const size_t end = reading_.EndOf(*of.block);
    const render::HelpPageView* view = pane_ ? pane_->view() : nullptr;
    if (of.link.has_value() && view) {
        const core::HelpLink* link = view->Link({*of.block, *of.link});
        const core::HelpRange range = link ? link->range : core::HelpRange{};
        return {std::min(start + range.start, end),
                std::min(start + range.start + range.length, end)};
    }
    return {start, end};
}

size_t HelpPaneAccess::NodeHolding(size_t start, size_t end) const {
    // The innermost part that has the whole range. The tree has a part before the parts in it,
    // and a list of one item has the text of its item: of two as long, the later one is inside.
    size_t holding = 0;
    size_t narrowest = reading_.size() + 1;
    for (size_t node = 1; node < nodes_.size(); ++node) {
        auto [from, to] = TextOf(node);
        // A block holds its line end too, as a paragraph of the text does.
        if (nodes_[node].kind != HelpAccessKind::Link && to < reading_.size()) {
            ++to;
        }
        const bool holds = start >= from && end <= to && (start < to || from == to);
        if (holds && to - from <= narrowest) {
            holding = node;
            narrowest = to - from;
        }
    }
    return holding;
}

void HelpPaneAccess::PageChanged() {
    if (!pane_) {
        return;
    }
    // The page of another language has the same blocks, and the reader stays at theirs.
    const size_t last = reading_.BlockAt(reading_.size());
    const size_t block = reading_.BlockAt(reader_.value_or(0));
    ReadPage();
    if (reader_.has_value()) {
        const bool alike = reading_.BlockAt(reading_.size()) == last;
        reader_ = alike ? std::optional(reading_.StartOf(block)) : std::nullopt;
    }
    if (UiaClientsAreListening()) {
        UiaRaiseStructureChangedEvent(this, StructureChangeType_ChildrenInvalidated, nullptr, 0);
        UiaRaiseAutomationEvent(this, UIA_Text_TextChangedEventId);
    }
}

void HelpPaneAccess::FocusChanged() {
    if (!pane_ || !UiaClientsAreListening() || !pane_->HasKeyboard()) {
        return;
    }
    const std::optional<core::HelpLinkPlace> focused = pane_->focusedLink();
    const std::optional<size_t> node =
        focused.has_value() ? core::FindHelpAccessNode(nodes_, focused->block, focused->link)
                            : std::nullopt;
    ComPtr<IRawElementProviderSimple> simple;
    if (node.has_value() && SUCCEEDED(FragmentOf(*node).As(&simple))) {
        UiaRaiseAutomationEvent(simple.Get(), UIA_AutomationFocusChangedEventId);
    }
}

void HelpPaneAccess::ReaderMoved() {
    reader_.reset();
}

void HelpPaneAccess::PutReaderAt(size_t place) {
    if (!pane_) {
        return;
    }
    reader_ = place;
    const size_t block = reading_.BlockAt(place);
    pane_->ShowPlace(block, place - reading_.StartOf(block));
}

void HelpPaneAccess::Disconnect() {
    if (!pane_) {
        return;
    }
    pane_ = nullptr;
    nodes_.clear();
    ++generation_;
    UiaDisconnectProvider(this);
}

ComPtr<IRawElementProviderFragment> HelpPaneAccess::FragmentOf(size_t node) {
    ComPtr<IRawElementProviderFragment> fragment;
    if (node == 0) {
        fragment = this;
    } else if (node < nodes_.size()) {
        fragment.Attach(new HelpPaneElement(ComPtr<HelpPaneAccess>(this), node));
    }
    return fragment;
}

core::RectF HelpPaneAccess::BoxOf(size_t node) const {
    const render::HelpPageView* view = pane_ ? pane_->view() : nullptr;
    if (!view || node >= nodes_.size()) {
        return {};
    }
    const HelpAccessNode& of = nodes_[node];
    if (of.kind == HelpAccessKind::Link) {
        const core::HelpLink* link = view->Link({*of.block, *of.link});
        core::RectF box{};
        for (const core::RectF& line :
             link ? view->BoxesOf(*of.block, link->range) : std::vector<core::RectF>{}) {
            box = Union(box, line);
        }
        return box;
    }
    if (of.kind == HelpAccessKind::Picture) {
        return view->PictureBoxOf(*of.block);
    }
    if (of.block.has_value()) {
        return view->BoxOf(*of.block);
    }
    // A list, and the page: as far as their parts go.
    core::RectF box{};
    for (const size_t child : of.children) {
        box = Union(box, BoxOf(child));
    }
    return box;
}

IFACEMETHODIMP HelpPaneAccess::get_ProviderOptions(ProviderOptions* options) {
    if (!options) {
        return E_INVALIDARG;
    }
    *options = kOptions;
    return S_OK;
}

IFACEMETHODIMP HelpPaneAccess::GetPatternProvider(PATTERNID pattern, IUnknown** provider) {
    if (!provider) {
        return E_INVALIDARG;
    }
    *provider = nullptr;
    if (!pane_) {
        return UIA_E_ELEMENTNOTAVAILABLE;
    }
    if (pattern == UIA_TextPatternId) {
        *provider = static_cast<ITextProvider*>(this);
        AddRef();
    }
    return S_OK;
}

IFACEMETHODIMP HelpPaneAccess::GetPropertyValue(PROPERTYID property, VARIANT* answer) {
    if (!answer) {
        return E_INVALIDARG;
    }
    answer->vt = VT_EMPTY;
    if (!pane_) {
        return UIA_E_ELEMENTNOTAVAILABLE;
    }
    // The rest comes from the window of the pane, which is the host.
    switch (property) {
        case UIA_ControlTypePropertyId:
            // A document gives its text as well, and screen readers go by that: Narrator went
            // past a page that called itself one without it, to the windows under the help.
            GiveNumber(answer, UIA_DocumentControlTypeId);
            break;
        case UIA_NamePropertyId:
            if (!nodes_.empty()) {
                return GiveText(answer, nodes_.front().name);
            }
            break;
        case UIA_IsKeyboardFocusablePropertyId:
            // The window of the pane says no, being a window of the program's own.
            GiveFlag(answer, true);
            break;
        case UIA_HasKeyboardFocusPropertyId:
            // Unless a link of the page has it.
            GiveFlag(answer, pane_->HasKeyboard() && !pane_->focusedLink().has_value());
            break;
        default:
            break;
    }
    return S_OK;
}

IFACEMETHODIMP HelpPaneAccess::get_HostRawElementProvider(IRawElementProviderSimple** host) {
    if (!host) {
        return E_INVALIDARG;
    }
    *host = nullptr;
    if (!pane_ || !pane_->hwnd()) {
        return UIA_E_ELEMENTNOTAVAILABLE;
    }
    return UiaHostProviderFromHwnd(pane_->hwnd(), host);
}

IFACEMETHODIMP HelpPaneAccess::Navigate(NavigateDirection direction,
                                        IRawElementProviderFragment** found) {
    if (!found) {
        return E_INVALIDARG;
    }
    *found = nullptr;
    if (!pane_) {
        return UIA_E_ELEMENTNOTAVAILABLE;
    }
    // The window of the pane has the parent and the siblings of the page.
    const std::vector<size_t>& children = nodes_.front().children;
    if (direction == NavigateDirection_FirstChild && !children.empty()) {
        *found = FragmentOf(children.front()).Detach();
    } else if (direction == NavigateDirection_LastChild && !children.empty()) {
        *found = FragmentOf(children.back()).Detach();
    }
    return S_OK;
}

IFACEMETHODIMP HelpPaneAccess::GetRuntimeId(SAFEARRAY** id) {
    if (!id) {
        return E_INVALIDARG;
    }
    *id = nullptr;  // the window of the pane has one
    return S_OK;
}

IFACEMETHODIMP HelpPaneAccess::get_BoundingRectangle(UiaRect* rect) {
    if (!rect) {
        return E_INVALIDARG;
    }
    *rect = {};  // the window of the pane
    return S_OK;
}

IFACEMETHODIMP HelpPaneAccess::GetEmbeddedFragmentRoots(SAFEARRAY** roots) {
    if (!roots) {
        return E_INVALIDARG;
    }
    *roots = nullptr;
    return S_OK;
}

IFACEMETHODIMP HelpPaneAccess::SetFocus() {
    if (!pane_) {
        return UIA_E_ELEMENTNOTAVAILABLE;
    }
    ::SetFocus(pane_->hwnd());
    return S_OK;
}

IFACEMETHODIMP HelpPaneAccess::get_FragmentRoot(IRawElementProviderFragmentRoot** root) {
    if (!root) {
        return E_INVALIDARG;
    }
    *root = this;
    AddRef();
    return S_OK;
}

IFACEMETHODIMP HelpPaneAccess::ElementProviderFromPoint(double x, double y,
                                                        IRawElementProviderFragment** found) {
    if (!found) {
        return E_INVALIDARG;
    }
    *found = nullptr;
    const render::HelpPageView* view = pane_ ? pane_->view() : nullptr;
    if (!view) {
        return pane_ ? S_OK : UIA_E_ELEMENTNOTAVAILABLE;
    }
    const core::PointF point =
        pane_->PagePointAt({static_cast<LONG>(std::lround(x)), static_cast<LONG>(std::lround(y))});
    std::optional<size_t> under;
    if (const std::optional<core::HelpLinkPlace> link = view->LinkAt(point.x, point.y)) {
        under = core::FindHelpAccessNode(nodes_, link->block, link->link);
    }
    for (size_t node = 1; !under.has_value() && node < nodes_.size(); ++node) {
        const HelpAccessNode& of = nodes_[node];
        if (of.block.has_value() && of.kind != HelpAccessKind::Link && Holds(BoxOf(node), point)) {
            under = node;
        }
    }
    if (under.has_value()) {
        *found = FragmentOf(*under).Detach();
    }
    return S_OK;
}

IFACEMETHODIMP HelpPaneAccess::GetFocus(IRawElementProviderFragment** focused) {
    if (!focused) {
        return E_INVALIDARG;
    }
    *focused = nullptr;
    if (!pane_) {
        return UIA_E_ELEMENTNOTAVAILABLE;
    }
    // Nothing while the keyboard is on the page itself.
    const std::optional<core::HelpLinkPlace> link = pane_->focusedLink();
    const std::optional<size_t> node =
        link.has_value() ? core::FindHelpAccessNode(nodes_, link->block, link->link) : std::nullopt;
    if (node.has_value() && pane_->HasKeyboard()) {
        *focused = FragmentOf(*node).Detach();
    }
    return S_OK;
}

// The blocks that the pane shows, from the first to the last of them.
std::pair<size_t, size_t> HelpPaneAccess::ShownBlocks() const {
    const render::HelpPageView* view = pane_ ? pane_->view() : nullptr;
    std::optional<size_t> first;
    size_t last = 0;
    for (size_t block = 0; view && block < view->page().blocks.size(); ++block) {
        if (pane_->Shows(view->BoxOf(block))) {
            first = first.value_or(block);
            last = block;
        }
    }
    return {first.value_or(0), first.has_value() ? last : 0};
}

// A list of parts of the text, for a screen reader.
HRESULT HelpPaneAccess::GiveRanges(std::span<const std::pair<size_t, size_t>> parts,
                                   SAFEARRAY** ranges) {
    SAFEARRAY* made = SafeArrayCreateVector(VT_UNKNOWN, 0, static_cast<ULONG>(parts.size()));
    if (!made) {
        return E_OUTOFMEMORY;
    }
    for (LONG i = 0; i < static_cast<LONG>(parts.size()); ++i) {
        const auto& [start, end] = parts[static_cast<size_t>(i)];
        const ComPtr<ITextRangeProvider> range = MakeHelpTextRange(this, start, end);
        SafeArrayPutElement(made, &i, range.Get());
    }
    *ranges = made;
    return S_OK;
}

IFACEMETHODIMP HelpPaneAccess::GetSelection(SAFEARRAY** ranges) {
    if (!ranges) {
        return E_INVALIDARG;
    }
    *ranges = nullptr;
    if (!pane_) {
        return UIA_E_ELEMENTNOTAVAILABLE;
    }
    // The page has no selection, only the place where a screen reader has put the reader. Where
    // none has, or the reader has moved on by hand, reading begins with what the pane shows.
    const size_t place = reader_.value_or(reading_.StartOf(ShownBlocks().first));
    const std::pair<size_t, size_t> here[] = {{place, place}};
    return GiveRanges(here, ranges);
}

IFACEMETHODIMP HelpPaneAccess::GetVisibleRanges(SAFEARRAY** ranges) {
    if (!ranges) {
        return E_INVALIDARG;
    }
    *ranges = nullptr;
    if (!pane_) {
        return UIA_E_ELEMENTNOTAVAILABLE;
    }
    const auto [first, last] = ShownBlocks();
    const std::pair<size_t, size_t> shown[] = {{reading_.StartOf(first), reading_.EndOf(last)}};
    return GiveRanges(shown, ranges);
}

IFACEMETHODIMP HelpPaneAccess::RangeFromChild(IRawElementProviderSimple* child,
                                              ITextRangeProvider** range) {
    if (!range || !child) {
        return E_INVALIDARG;
    }
    *range = nullptr;
    if (!pane_) {
        return UIA_E_ELEMENTNOTAVAILABLE;
    }
    // A part is known by its id, which has the page that it is of and its place in the tree.
    ComPtr<IRawElementProviderFragment> fragment;
    SAFEARRAY* id = nullptr;
    if (FAILED(child->QueryInterface(IID_PPV_ARGS(&fragment))) ||
        FAILED(fragment->GetRuntimeId(&id)) || !id) {
        return E_INVALIDARG;
    }
    LONG last = -1;
    int generation = -1;
    int node = -1;
    LONG at = 1;
    if (SUCCEEDED(SafeArrayGetUBound(id, 1, &last)) && last == 2) {
        SafeArrayGetElement(id, &at, &generation);
        at = 2;
        SafeArrayGetElement(id, &at, &node);
    }
    SafeArrayDestroy(id);
    if (generation != static_cast<int>(generation_) || node <= 0 ||
        static_cast<size_t>(node) >= nodes_.size()) {
        return E_INVALIDARG;
    }
    const auto [start, end] = TextOf(static_cast<size_t>(node));
    *range = MakeHelpTextRange(this, start, end).Detach();
    return S_OK;
}

IFACEMETHODIMP HelpPaneAccess::RangeFromPoint(UiaPoint point, ITextRangeProvider** range) {
    if (!range) {
        return E_INVALIDARG;
    }
    *range = nullptr;
    const render::HelpPageView* view = pane_ ? pane_->view() : nullptr;
    if (!view) {
        return pane_ ? E_INVALIDARG : UIA_E_ELEMENTNOTAVAILABLE;
    }
    // The place in the block under the point, or else the beginning of the block nearest to it.
    const core::PointF at = pane_->PagePointAt(
        {static_cast<LONG>(std::lround(point.x)), static_cast<LONG>(std::lround(point.y))});
    size_t nearest = 0;
    float distance = std::numeric_limits<float>::max();
    for (size_t block = 0; block < view->page().blocks.size(); ++block) {
        const core::RectF box = view->BoxOf(block);
        const float away = at.y < box.y ? box.y - at.y : std::max(at.y - box.bottom(), 0.0f);
        if (away < distance) {
            nearest = block;
            distance = away;
        }
    }
    const size_t place = reading_.StartOf(nearest) + view->PlaceAt(nearest, at.x, at.y).value_or(0);
    *range = MakeHelpTextRange(this, place, place).Detach();
    return S_OK;
}

IFACEMETHODIMP HelpPaneAccess::get_DocumentRange(ITextRangeProvider** range) {
    if (!range) {
        return E_INVALIDARG;
    }
    *range = nullptr;
    if (!pane_) {
        return UIA_E_ELEMENTNOTAVAILABLE;
    }
    *range = MakeHelpTextRange(this, 0, reading_.size()).Detach();
    return S_OK;
}

IFACEMETHODIMP HelpPaneAccess::get_SupportedTextSelection(SupportedTextSelection* selection) {
    if (!selection) {
        return E_INVALIDARG;
    }
    *selection = SupportedTextSelection_None;  // GetSelection gives a place, never a text
    return S_OK;
}

}  // namespace polarpins::ui
