// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include "ui/help_pane_text.hpp"

#include <algorithm>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "core/help_reading.hpp"
#include "render/help_page_view.hpp"
#include "ui/help_pane.hpp"
#include "ui/help_pane_access.hpp"
#include "win/com_object.hpp"

namespace polarpins::ui {
namespace {

using core::HelpTextUnit;
using Microsoft::WRL::ComPtr;

// What a part of the text says of itself to another one of the same page, which compares itself
// with it or moves to it. UI Automation gives a provider its own objects back, and an object
// that is not a part of this text has no such interface.
MIDL_INTERFACE("8f3c2a51-6d4b-4e7a-9b1c-2e5d7a9f0c34")
IHelpTextPlaces : public IUnknown {
    virtual HelpPaneAccess* STDMETHODCALLTYPE Page() = 0;
    virtual size_t STDMETHODCALLTYPE PlaceOf(TextPatternRangeEndpoint endpoint) = 0;

protected:
    // Not virtual, which would add to the table of the interface: the object deletes itself
    // when its last reference goes, never through this.
    ~IHelpTextPlaces() = default;
};

HelpTextUnit UnitOf(TextUnit unit) {
    return static_cast<HelpTextUnit>(
        std::clamp(static_cast<int>(unit), 0, static_cast<int>(TextUnit_Document)));
}

HRESULT GiveNotSupported(VARIANT* value) {
    value->vt = VT_UNKNOWN;
    return UiaGetReservedNotSupportedValue(&value->punkVal);
}

HRESULT GiveMixed(VARIANT* value) {
    value->vt = VT_UNKNOWN;
    return UiaGetReservedMixedAttributeValue(&value->punkVal);
}

// The value of an attribute that a letter of the text has, as a number. Nothing for an
// attribute that the text does not say.
std::optional<long> AttributeAt(const core::HelpReading& reading, TEXTATTRIBUTEID attribute,
                                size_t place, long culture) {
    switch (attribute) {
        case UIA_StyleIdAttributeId: {
            const int level = reading.HeadingLevelAt(place);
            return level > 0 ? StyleId_Heading1 + level - 1 : StyleId_Normal;
        }
        case UIA_FontWeightAttributeId:
            return reading.StrongAt(place) ? FW_BOLD : FW_NORMAL;
        case UIA_IsReadOnlyAttributeId:
            return 1;
        case UIA_IsHiddenAttributeId:
            return 0;
        case UIA_CultureAttributeId:
            return culture;
        default:
            return std::nullopt;
    }
}

bool IsFlag(TEXTATTRIBUTEID attribute) {
    return attribute == UIA_IsReadOnlyAttributeId || attribute == UIA_IsHiddenAttributeId;
}

HRESULT GiveAttribute(VARIANT* value, TEXTATTRIBUTEID attribute, long number) {
    if (IsFlag(attribute)) {
        value->vt = VT_BOOL;
        value->boolVal = number ? VARIANT_TRUE : VARIANT_FALSE;
    } else {
        value->vt = VT_I4;
        value->lVal = number;
    }
    return S_OK;
}

std::optional<long> NumberOf(const VARIANT& value) {
    if (value.vt == VT_I4) {
        return value.lVal;
    }
    if (value.vt == VT_BOOL) {
        return value.boolVal == VARIANT_TRUE ? 1 : 0;
    }
    return std::nullopt;
}

std::wstring Lowered(std::wstring_view text) {
    std::wstring lowered(text);
    const int length = static_cast<int>(lowered.size());
    if (length > 0) {
        LCMapStringEx(LOCALE_NAME_INVARIANT, LCMAP_LOWERCASE, text.data(), length, lowered.data(),
                      length, nullptr, nullptr, 0);
    }
    return lowered;
}

class HelpTextRange final : public win::ComObject<ITextRangeProvider, IHelpTextPlaces> {
public:
    HelpTextRange(ComPtr<HelpPaneAccess> root, size_t start, size_t end)
        : root_(std::move(root)), generation_(root_->generation()), start_(start), end_(end) {}

    // IHelpTextPlaces
    HelpPaneAccess* STDMETHODCALLTYPE Page() override { return root_.Get(); }
    size_t STDMETHODCALLTYPE PlaceOf(TextPatternRangeEndpoint endpoint) override {
        return endpoint == TextPatternRangeEndpoint_Start ? start_ : end_;
    }

    // ITextRangeProvider
    IFACEMETHODIMP Clone(ITextRangeProvider** clone) override {
        if (!clone) {
            return E_INVALIDARG;
        }
        *clone = nullptr;
        if (Gone()) {
            return UIA_E_ELEMENTNOTAVAILABLE;
        }
        *clone = MakeHelpTextRange(root_, start_, end_).Detach();
        return S_OK;
    }

    IFACEMETHODIMP Compare(ITextRangeProvider* other, BOOL* same) override {
        if (!same) {
            return E_INVALIDARG;
        }
        *same = FALSE;
        size_t otherStart = 0;
        size_t otherEnd = 0;
        if (const HRESULT got = PlacesOf(other, otherStart, otherEnd); FAILED(got)) {
            return got;
        }
        *same = start_ == otherStart && end_ == otherEnd;
        return S_OK;
    }

    IFACEMETHODIMP CompareEndpoints(TextPatternRangeEndpoint endpoint, ITextRangeProvider* target,
                                    TextPatternRangeEndpoint targetEndpoint, int* order) override {
        if (!order) {
            return E_INVALIDARG;
        }
        *order = 0;
        size_t targetStart = 0;
        size_t targetEnd = 0;
        if (const HRESULT got = PlacesOf(target, targetStart, targetEnd); FAILED(got)) {
            return got;
        }
        const size_t mine = PlaceOf(endpoint);
        const size_t theirs =
            targetEndpoint == TextPatternRangeEndpoint_Start ? targetStart : targetEnd;
        *order = mine < theirs ? -1 : (mine > theirs ? 1 : 0);
        return S_OK;
    }

    IFACEMETHODIMP ExpandToEnclosingUnit(TextUnit unit) override {
        if (Gone()) {
            return UIA_E_ELEMENTNOTAVAILABLE;
        }
        const core::HelpReading& reading = root_->reading();
        const HelpTextUnit of = UnitOf(unit);
        // At the end of the text, the last unit is the one around it.
        size_t start = reading.UnitStart(start_, of);
        if (start == reading.size() && start > 0) {
            start = reading.PreviousPlace(start, of);
        }
        start_ = start;
        end_ = reading.NextPlace(start, of);
        return S_OK;
    }

    IFACEMETHODIMP FindAttribute(TEXTATTRIBUTEID attribute, VARIANT value, BOOL backward,
                                 ITextRangeProvider** found) override {
        if (!found) {
            return E_INVALIDARG;
        }
        *found = nullptr;
        if (Gone()) {
            return UIA_E_ELEMENTNOTAVAILABLE;
        }
        const std::optional<long> wanted = NumberOf(value);
        if (!wanted.has_value() ||
            !AttributeAt(root_->reading(), attribute, start_, Culture()).has_value()) {
            return S_OK;
        }
        // The runs of one look that have the value, the first of them or the last, as long as
        // the next ones have it too.
        const std::vector<std::pair<size_t, size_t>> runs = Runs();
        std::optional<std::pair<size_t, size_t>> match;
        const auto has = [&](const std::pair<size_t, size_t>& run) {
            return AttributeAt(root_->reading(), attribute, run.first, Culture()) == wanted;
        };
        if (!backward) {
            for (const auto& run : runs) {
                if (has(run)) {
                    match = match ? std::pair{match->first, run.second} : run;
                } else if (match) {
                    break;
                }
            }
        } else {
            for (auto run = runs.rbegin(); run != runs.rend(); ++run) {
                if (has(*run)) {
                    match = match ? std::pair{run->first, match->second} : *run;
                } else if (match) {
                    break;
                }
            }
        }
        if (match) {
            *found = MakeHelpTextRange(root_, match->first, match->second).Detach();
        }
        return S_OK;
    }

    IFACEMETHODIMP FindText(BSTR text, BOOL backward, BOOL ignoreCase,
                            ITextRangeProvider** found) override {
        if (!found || !text) {
            return E_INVALIDARG;
        }
        *found = nullptr;
        if (Gone()) {
            return UIA_E_ELEMENTNOTAVAILABLE;
        }
        const std::wstring_view words(text, SysStringLen(text));
        if (words.empty()) {
            return S_OK;
        }
        std::wstring here(std::wstring_view(root_->reading().text()).substr(start_, end_ - start_));
        std::wstring sought(words);
        if (ignoreCase) {
            here = Lowered(here);
            sought = Lowered(sought);
        }
        const size_t at = backward ? here.rfind(sought) : here.find(sought);
        if (at != std::wstring::npos) {
            *found = MakeHelpTextRange(root_, start_ + at, start_ + at + sought.size()).Detach();
        }
        return S_OK;
    }

    IFACEMETHODIMP GetAttributeValue(TEXTATTRIBUTEID attribute, VARIANT* answer) override {
        if (!answer) {
            return E_INVALIDARG;
        }
        answer->vt = VT_EMPTY;
        if (Gone()) {
            return UIA_E_ELEMENTNOTAVAILABLE;
        }
        const core::HelpReading& reading = root_->reading();
        const std::optional<long> first = AttributeAt(reading, attribute, start_, Culture());
        if (!first.has_value()) {
            return GiveNotSupported(answer);
        }
        for (const auto& [from, to] : Runs()) {
            if (AttributeAt(reading, attribute, from, Culture()) != first) {
                return GiveMixed(answer);
            }
        }
        return GiveAttribute(answer, attribute, *first);
    }

    IFACEMETHODIMP GetBoundingRectangles(SAFEARRAY** rectangles) override {
        if (!rectangles) {
            return E_INVALIDARG;
        }
        *rectangles = nullptr;
        if (Gone()) {
            return UIA_E_ELEMENTNOTAVAILABLE;
        }
        // One rectangle for each line of the part that the pane shows, in pixels of the screen.
        std::vector<double> numbers;
        for (const core::RectF& box : Boxes()) {
            const RECT screen = root_->pane()->ScreenBoxOf(box);
            numbers.insert(numbers.end(),
                           {static_cast<double>(screen.left), static_cast<double>(screen.top),
                            static_cast<double>(screen.right - screen.left),
                            static_cast<double>(screen.bottom - screen.top)});
        }
        SAFEARRAY* made = SafeArrayCreateVector(VT_R8, 0, static_cast<ULONG>(numbers.size()));
        if (!made) {
            return E_OUTOFMEMORY;
        }
        for (LONG i = 0; i < static_cast<LONG>(numbers.size()); ++i) {
            SafeArrayPutElement(made, &i, &numbers[static_cast<size_t>(i)]);
        }
        *rectangles = made;
        return S_OK;
    }

    IFACEMETHODIMP GetEnclosingElement(IRawElementProviderSimple** element) override {
        if (!element) {
            return E_INVALIDARG;
        }
        *element = nullptr;
        if (Gone()) {
            return UIA_E_ELEMENTNOTAVAILABLE;
        }
        return root_->FragmentOf(root_->NodeHolding(start_, end_)).CopyTo(element);
    }

    IFACEMETHODIMP GetText(int maxLength, BSTR* text) override {
        if (!text) {
            return E_INVALIDARG;
        }
        *text = nullptr;
        if (Gone()) {
            return UIA_E_ELEMENTNOTAVAILABLE;
        }
        size_t length = end_ - start_;
        if (maxLength >= 0) {
            length = std::min(length, static_cast<size_t>(maxLength));
        }
        *text =
            SysAllocStringLen(root_->reading().text().data() + start_, static_cast<UINT>(length));
        return *text ? S_OK : E_OUTOFMEMORY;
    }

    IFACEMETHODIMP Move(TextUnit unit, int count, int* moved) override {
        if (!moved) {
            return E_INVALIDARG;
        }
        *moved = 0;
        if (Gone()) {
            return UIA_E_ELEMENTNOTAVAILABLE;
        }
        const core::HelpReading& reading = root_->reading();
        const HelpTextUnit of = UnitOf(unit);
        const bool degenerate = start_ == end_;
        size_t place = start_;
        // A range of text that moves stays one: it cannot become the end of the text.
        while (*moved < count) {
            const size_t next = reading.NextPlace(place, of);
            if (next == place || (!degenerate && next >= reading.size())) {
                break;
            }
            place = next;
            ++*moved;
        }
        while (*moved > count && place > 0) {
            place = reading.PreviousPlace(place, of);
            --*moved;
        }
        start_ = place;
        end_ = degenerate ? place : reading.NextPlace(place, of);
        return S_OK;
    }

    IFACEMETHODIMP MoveEndpointByUnit(TextPatternRangeEndpoint endpoint, TextUnit unit, int count,
                                      int* moved) override {
        if (!moved) {
            return E_INVALIDARG;
        }
        *moved = 0;
        if (Gone()) {
            return UIA_E_ELEMENTNOTAVAILABLE;
        }
        size_t place = PlaceOf(endpoint);
        *moved = root_->reading().Move(place, UnitOf(unit), count);
        SetEndpoint(endpoint, place);
        return S_OK;
    }

    IFACEMETHODIMP MoveEndpointByRange(TextPatternRangeEndpoint endpoint,
                                       ITextRangeProvider* target,
                                       TextPatternRangeEndpoint targetEndpoint) override {
        size_t targetStart = 0;
        size_t targetEnd = 0;
        if (const HRESULT got = PlacesOf(target, targetStart, targetEnd); FAILED(got)) {
            return got;
        }
        SetEndpoint(endpoint,
                    targetEndpoint == TextPatternRangeEndpoint_Start ? targetStart : targetEnd);
        return S_OK;
    }

    // The page has no selection, and only where the range begins counts: a screen reader puts the
    // reader there. NVDA does it at each line that it reads aloud, and stops reading where it is
    // refused.
    IFACEMETHODIMP Select() override {
        if (Gone()) {
            return UIA_E_ELEMENTNOTAVAILABLE;
        }
        root_->PutReaderAt(start_);
        return S_OK;
    }
    IFACEMETHODIMP AddToSelection() override { return UIA_E_INVALIDOPERATION; }
    IFACEMETHODIMP RemoveFromSelection() override { return UIA_E_INVALIDOPERATION; }

    IFACEMETHODIMP ScrollIntoView(BOOL alignToTop) override {
        if (Gone()) {
            return UIA_E_ELEMENTNOTAVAILABLE;
        }
        const size_t place = alignToTop || end_ == start_ ? start_ : end_ - 1;
        root_->pane()->ShowBlock(root_->reading().BlockAt(place));
        return S_OK;
    }

    IFACEMETHODIMP GetChildren(SAFEARRAY** children) override {
        if (!children) {
            return E_INVALIDARG;
        }
        *children = nullptr;
        if (Gone()) {
            return UIA_E_ELEMENTNOTAVAILABLE;
        }
        // The links and the pictures in the text, as the embedded parts of a document are.
        std::vector<ComPtr<IRawElementProviderSimple>> found;
        const std::vector<core::HelpAccessNode>& nodes = root_->nodes();
        for (size_t node = 1; node < nodes.size(); ++node) {
            const core::HelpAccessKind kind = nodes[node].kind;
            const auto [from, to] = root_->TextOf(node);
            ComPtr<IRawElementProviderSimple> part;
            if ((kind == core::HelpAccessKind::Link || kind == core::HelpAccessKind::Picture) &&
                from >= start_ && to <= end_ && from < to &&
                SUCCEEDED(root_->FragmentOf(node).As(&part))) {
                found.push_back(part);
            }
        }
        SAFEARRAY* made = SafeArrayCreateVector(VT_UNKNOWN, 0, static_cast<ULONG>(found.size()));
        if (!made) {
            return E_OUTOFMEMORY;
        }
        for (LONG i = 0; i < static_cast<LONG>(found.size()); ++i) {
            SafeArrayPutElement(made, &i, found[static_cast<size_t>(i)].Get());
        }
        *children = made;
        return S_OK;
    }

private:
    bool Gone() const { return !root_->pane() || root_->generation() != generation_; }

    long Culture() const {
        const render::HelpPageView* view = root_->pane()->view();
        const LCID culture =
            view ? LocaleNameToLCID(view->page().language.c_str(), 0) : LOCALE_INVARIANT;
        return static_cast<long>(culture ? culture : LOCALE_INVARIANT);
    }

    // The places of another part of this text.
    HRESULT PlacesOf(ITextRangeProvider* other, size_t& start, size_t& end) const {
        if (Gone()) {
            return UIA_E_ELEMENTNOTAVAILABLE;
        }
        ComPtr<IHelpTextPlaces> places;
        if (!other || FAILED(other->QueryInterface(__uuidof(IHelpTextPlaces), &places)) ||
            places->Page() != root_.Get()) {
            return E_INVALIDARG;
        }
        start = places->PlaceOf(TextPatternRangeEndpoint_Start);
        end = places->PlaceOf(TextPatternRangeEndpoint_End);
        return S_OK;
    }

    void SetEndpoint(TextPatternRangeEndpoint endpoint, size_t place) {
        // An endpoint that passes the other one takes it along.
        if (endpoint == TextPatternRangeEndpoint_Start) {
            start_ = place;
            end_ = std::max(end_, place);
        } else {
            end_ = place;
            start_ = std::min(start_, place);
        }
    }

    // The runs of one look in the range, or the letter at its place for an empty range.
    std::vector<std::pair<size_t, size_t>> Runs() const {
        const core::HelpReading& reading = root_->reading();
        std::vector<std::pair<size_t, size_t>> runs;
        for (size_t from = start_; from < end_;) {
            const size_t to = std::min(reading.NextPlace(from, HelpTextUnit::Format), end_);
            runs.emplace_back(from, to);
            from = to;
        }
        if (runs.empty()) {
            runs.emplace_back(start_, start_);
        }
        return runs;
    }

    // The lines of the range that the pane shows, in pixels of the page: one box for each, or
    // a box of no width where an empty range is, and the picture of a block that is one.
    std::vector<core::RectF> Boxes() const {
        const core::HelpReading& reading = root_->reading();
        const HelpPane& pane = *root_->pane();
        const render::HelpPageView* view = pane.view();
        std::vector<core::RectF> boxes;
        if (!view || reading.size() == 0) {
            return boxes;
        }
        const size_t last = reading.BlockAt(end_ > start_ ? end_ - 1 : start_);
        for (size_t block = reading.BlockAt(start_); block <= last; ++block) {
            const size_t begins = reading.StartOf(block);
            const size_t from = std::max(start_, begins) - begins;
            const size_t to = std::min(end_, reading.EndOf(block)) - begins;
            std::vector<core::RectF> lines;
            if (view->page().blocks[block].kind == core::HelpBlockKind::Picture) {
                lines.push_back(view->PictureBoxOf(block));
            } else if (start_ == end_) {
                lines = view->BoxesOf(block, {from, 1});
                if (lines.empty() && from > 0) {
                    // At the end of a block, after its last letter.
                    lines = view->BoxesOf(block, {from - 1, 1});
                    for (core::RectF& line : lines) {
                        line.x = line.right();
                    }
                }
                for (core::RectF& line : lines) {
                    line.width = 0;
                }
            } else if (to > from) {
                lines = view->BoxesOf(block, {from, to - from});
            }
            for (const core::RectF& line : lines) {
                if (pane.Shows(line)) {
                    boxes.push_back(line);
                }
            }
        }
        return boxes;
    }

    ComPtr<HelpPaneAccess> root_;
    unsigned generation_;
    size_t start_;
    size_t end_;
};

}  // namespace

ComPtr<ITextRangeProvider> MakeHelpTextRange(ComPtr<HelpPaneAccess> root, size_t start,
                                             size_t end) {
    const size_t size = root->reading().size();
    end = std::min(end, size);
    start = std::min(start, end);
    ComPtr<ITextRangeProvider> range;
    range.Attach(new HelpTextRange(std::move(root), start, end));
    return range;
}

}  // namespace polarpins::ui
