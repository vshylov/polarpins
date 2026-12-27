// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include <windows.h>

#include <ole2.h>

#include <UIAutomation.h>
#include <wrl/client.h>

#include <algorithm>
#include <cmath>
#include <functional>
#include <optional>
#include <set>
#include <string>
#include <string_view>
#include <thread>
#include <vector>

#include "built_in_files.hpp"
#include "core/help_access.hpp"
#include "core/help_contents.hpp"
#include "core/help_page.hpp"
#include "core/help_reading.hpp"
#include "screen_checks.hpp"
#include "test_framework.hpp"
#include "ui/help_pane.hpp"
#include "win/content.hpp"

using namespace polarpins;
using Microsoft::WRL::ComPtr;
using test::OnHiddenDesktop;
using test::PaintPending;

// The tests ask the pane what a screen reader gets, as UI Automation asks it, and one of them
// is a client of UI Automation itself. No test hears what a screen reader says.

namespace {

using Fragment = ComPtr<IRawElementProviderFragment>;

// What a part answers that is not there any more.
constexpr auto kGone = static_cast<HRESULT>(UIA_E_ELEMENTNOTAVAILABLE);

std::string_view FileOfTheProgram(std::wstring_view name) {
    return win::FindContent(core::HelpFileName(name)).value_or(std::string_view{});
}

core::HelpPage PageOf(const wchar_t* name) {
    std::wstring text = test::BuiltInText(name);
    constexpr std::wstring_view kMark = L"%APPNAME%";
    for (size_t at = text.find(kMark); at != std::wstring::npos; at = text.find(kMark, at)) {
        text.replace(at, kMark.size(), L"Polar Pins");
    }
    return core::ReadHelpPage(text);
}

struct Told final : ui::HelpPaneHost {
    void OnHelpTopicShown(std::wstring_view anchor) override { topics.emplace_back(anchor); }
    void OnHelpWaysChanged() override {}
    void OnHelpLinkOut(const std::wstring& target) override { out.push_back(target); }

    std::vector<std::wstring> topics;
    std::vector<std::wstring> out;
};

// A pane with the English page of the program in a window of the test, wide enough for the
// desktop beside the sheet, and high enough for the first paragraphs and for a picture. Both
// take more pixels at a larger scale, and so does the pane, also beyond the edge of the screen:
// what it tells a screen reader does not depend on that.
class Shown {
public:
    Shown()
        : frame_(CreateWindowExW(0, L"STATIC", L"", WS_POPUP | WS_VISIBLE, 0, 0, 0, 0, nullptr,
                                 nullptr, GetModuleHandleW(nullptr), nullptr)) {
        REQUIRE(frame_ != nullptr && pane.Create(frame_));
        pane.SetPage(PageOf(core::kHelpPageName));
        const int dpi = static_cast<int>(GetDpiForWindow(frame_));
        const int width = MulDiv(1100, dpi, 96);
        const int height = MulDiv(700, dpi, 96);
        MoveWindow(frame_, 0, 0, width, height, TRUE);
        MoveWindow(pane.hwnd(), 0, 0, width, height, TRUE);
        PaintPending();
        REQUIRE(pane.view() != nullptr && pane.view()->ok());
    }
    ~Shown() {
        pane.Destroy();
        DestroyWindow(frame_);
    }
    Shown(const Shown&) = delete;
    Shown& operator=(const Shown&) = delete;

    Fragment Root() {
        Fragment root;
        const ComPtr<IRawElementProviderFragmentRoot> accessible = pane.Accessible();
        REQUIRE(accessible && SUCCEEDED(accessible.As(&root)));
        return root;
    }

    void Press(WPARAM key) {
        BYTE keys[256]{};
        SetKeyboardState(keys);
        SendMessageW(pane.hwnd(), WM_KEYDOWN, key, 0);
    }

    Told told;
    ui::HelpPane pane{told, FileOfTheProgram};

private:
    HWND frame_;
};

// A value from a provider, which it clears.
class Answer {
public:
    Answer() { VariantInit(&value); }
    ~Answer() { VariantClear(&value); }
    Answer(const Answer&) = delete;
    Answer& operator=(const Answer&) = delete;

    VARIANT value;
};

ComPtr<IRawElementProviderSimple> Simple(const Fragment& part) {
    ComPtr<IRawElementProviderSimple> simple;
    REQUIRE(part && SUCCEEDED(part.As(&simple)));
    return simple;
}

HRESULT Ask(const Fragment& part, PROPERTYID property, Answer& answer) {
    return Simple(part)->GetPropertyValue(property, &answer.value);
}

std::wstring NameOf(const Fragment& part) {
    Answer answer;
    if (FAILED(Ask(part, UIA_NamePropertyId, answer)) || answer.value.vt != VT_BSTR) {
        return L"(nothing)";
    }
    return {answer.value.bstrVal, SysStringLen(answer.value.bstrVal)};
}

std::wstring IdOf(const Fragment& part) {
    Answer answer;
    if (FAILED(Ask(part, UIA_AutomationIdPropertyId, answer)) || answer.value.vt != VT_BSTR) {
        return {};
    }
    return {answer.value.bstrVal, SysStringLen(answer.value.bstrVal)};
}

// A number, or -1 for none.
long NumberOf(const Fragment& part, PROPERTYID property) {
    Answer answer;
    if (FAILED(Ask(part, property, answer)) || answer.value.vt != VT_I4) {
        return -1;
    }
    return answer.value.lVal;
}

std::optional<bool> FlagOf(const Fragment& part, PROPERTYID property) {
    Answer answer;
    if (FAILED(Ask(part, property, answer)) || answer.value.vt != VT_BOOL) {
        return std::nullopt;
    }
    return answer.value.boolVal == VARIANT_TRUE;
}

Fragment Go(const Fragment& part, NavigateDirection direction) {
    Fragment found;
    CHECK(SUCCEEDED(part->Navigate(direction, &found)));
    return found;
}

std::vector<int> RuntimeIdOf(const Fragment& part) {
    SAFEARRAY* id = nullptr;
    std::vector<int> parts;
    if (SUCCEEDED(part->GetRuntimeId(&id)) && id) {
        LONG last = -1;
        SafeArrayGetUBound(id, 1, &last);
        for (LONG i = 0; i <= last; ++i) {
            int value = 0;
            SafeArrayGetElement(id, &i, &value);
            parts.push_back(value);
        }
        SafeArrayDestroy(id);
    }
    return parts;
}

// The parts below a part, each before the parts that it holds, as a screen reader walks them.
void Walk(const Fragment& part, std::vector<Fragment>& parts) {
    for (Fragment child = Go(part, NavigateDirection_FirstChild); child;
         child = Go(child, NavigateDirection_NextSibling)) {
        parts.push_back(child);
        Walk(child, parts);
    }
}

std::vector<Fragment> PartsOf(Shown& shown) {
    std::vector<Fragment> parts;
    Walk(shown.Root(), parts);
    return parts;
}

// The same, one for each part of the tree of core, which has the page first: the part of a
// node is the one before it.
std::vector<Fragment> PartsOf(Shown& shown, const std::vector<core::HelpAccessNode>& nodes) {
    std::vector<Fragment> parts = PartsOf(shown);
    REQUIRE(parts.size() + 1 == nodes.size());
    return parts;
}

RECT ScreenRectOf(const Fragment& part) {
    UiaRect rect{};
    CHECK(SUCCEEDED(part->get_BoundingRectangle(&rect)));
    return {static_cast<LONG>(std::lround(rect.left)), static_cast<LONG>(std::lround(rect.top)),
            static_cast<LONG>(std::lround(rect.left + rect.width)),
            static_cast<LONG>(std::lround(rect.top + rect.height))};
}

// Where the pane shows a box of the page on the screen, worked out here as the pane draws it.
RECT ScreenRectOf(const ui::HelpPane& pane, const core::RectF& box) {
    POINT corner{};
    ClientToScreen(pane.hwnd(), &corner);
    const float scale = static_cast<float>(GetDpiForWindow(pane.hwnd())) / 96.0f;
    return {corner.x + std::lround(box.x * scale),
            corner.y + std::lround((box.y - pane.top()) * scale),
            corner.x + std::lround(box.right() * scale),
            corner.y + std::lround((box.bottom() - pane.top()) * scale)};
}

bool Near(const RECT& one, const RECT& other) {
    return std::abs(one.left - other.left) <= 1 && std::abs(one.top - other.top) <= 1 &&
           std::abs(one.right - other.right) <= 1 && std::abs(one.bottom - other.bottom) <= 1;
}

bool Inside(const RECT& inner, const RECT& outer) {
    return inner.left >= outer.left && inner.top >= outer.top && inner.right <= outer.right &&
           inner.bottom <= outer.bottom;
}

// The first part of a kind, and of a block of a kind.
std::optional<size_t> FirstNode(const std::vector<core::HelpAccessNode>& nodes,
                                core::HelpAccessKind kind, const core::HelpPage& page,
                                std::optional<core::HelpBlockKind> of = std::nullopt) {
    for (size_t node = 1; node < nodes.size(); ++node) {
        if (nodes[node].kind == kind &&
            (!of.has_value() || page.blocks[*nodes[node].block].kind == *of)) {
            return node;
        }
    }
    return std::nullopt;
}

LONG ExpectedTypeOf(core::HelpAccessKind kind) {
    switch (kind) {
        case core::HelpAccessKind::List:
            return UIA_ListControlTypeId;
        case core::HelpAccessKind::ListItem:
            return UIA_ListItemControlTypeId;
        case core::HelpAccessKind::Picture:
            return UIA_ImageControlTypeId;
        case core::HelpAccessKind::Link:
            return UIA_HyperlinkControlTypeId;
        default:
            return UIA_TextControlTypeId;
    }
}

bool Has(const Fragment& part, PATTERNID pattern) {
    ComPtr<IUnknown> provider;
    return SUCCEEDED(Simple(part)->GetPatternProvider(pattern, &provider)) && provider;
}

}  // namespace

TEST(HelpPaneGivesScreenReadersEveryPartOfItsPage) {
    const bool ran = OnHiddenDesktop([] {
        Shown shown;
        const Fragment root = shown.Root();
        CHECK(NumberOf(root, UIA_ControlTypePropertyId) == UIA_DocumentControlTypeId);
        CHECK(NameOf(root) == L"Polar Pins");

        // The parts in the order of the tree of core, which has every part of the page once.
        const core::HelpPage& page = shown.pane.view()->page();
        const std::vector<core::HelpAccessNode> nodes = core::HelpAccessTree(page);
        const std::vector<Fragment> parts = PartsOf(shown, nodes);
        int headings = 0;
        int links = 0;
        int pictures = 0;
        std::set<std::vector<int>> ids;
        for (size_t i = 0; i < parts.size(); ++i) {
            const core::HelpAccessNode& node = nodes[i + 1];
            const Fragment& part = parts[i];
            const std::wstring where = L"part " + std::to_wstring(i + 1) + L": " + node.name;
            CHECK_FOR(NumberOf(part, UIA_ControlTypePropertyId) == ExpectedTypeOf(node.kind),
                      where);
            CHECK_FOR(NameOf(part) == node.name, where);
            CHECK_FOR(IdOf(part) == node.anchor, where);
            const long level = NumberOf(part, UIA_HeadingLevelPropertyId);
            CHECK_FOR(level == (node.kind == core::HelpAccessKind::Heading
                                    ? HeadingLevel1 + node.level - 1
                                    : -1),
                      where);
            CHECK_FOR(NumberOf(part, UIA_PositionInSetPropertyId) ==
                          (node.position > 0 ? node.position : -1),
                      where);
            CHECK_FOR(NumberOf(part, UIA_SizeOfSetPropertyId) == (node.count > 0 ? node.count : -1),
                      where);
            // Only a link can be clicked and takes the keyboard. Each part can be brought
            // into the pane.
            const bool link = node.kind == core::HelpAccessKind::Link;
            CHECK_FOR(Has(part, UIA_InvokePatternId) == link, where);
            CHECK_FOR(FlagOf(part, UIA_IsKeyboardFocusablePropertyId) == link, where);
            CHECK_FOR(Has(part, UIA_ScrollItemPatternId), where);
            // The parent of each part leads back to the part that holds it.
            const Fragment parent = Go(part, NavigateDirection_Parent);
            CHECK_FOR(node.parent == 0
                          ? NumberOf(parent, UIA_ControlTypePropertyId) == UIA_DocumentControlTypeId
                          : RuntimeIdOf(parent) == RuntimeIdOf(parts[node.parent - 1]),
                      where);
            ids.insert(RuntimeIdOf(part));
            headings += node.kind == core::HelpAccessKind::Heading ? 1 : 0;
            links += link ? 1 : 0;
            pictures += node.kind == core::HelpAccessKind::Picture ? 1 : 0;
        }
        CHECK(ids.size() == parts.size());  // every part is known by its own id
        CHECK(headings > 30 && links > 30 && pictures > 10);

        // A picture is read as what it shows, as the page says it for whoever cannot see it.
        const size_t picture = FirstNode(nodes, core::HelpAccessKind::Picture, page).value();
        CHECK(NameOf(parts[picture - 1]) == page.blocks[*nodes[picture].block].description);
        CHECK(!NameOf(parts[picture - 1]).empty());
    });
    CHECK(ran);
}

TEST(HelpPaneTellsScreenReadersWhereItsPartsAre) {
    const bool ran = OnHiddenDesktop([] {
        Shown shown;
        ui::HelpPane& pane = shown.pane;
        const core::HelpPage& page = pane.view()->page();
        const std::vector<core::HelpAccessNode> nodes = core::HelpAccessTree(page);
        const std::vector<Fragment> parts = PartsOf(shown, nodes);
        RECT window{};
        GetWindowRect(pane.hwnd(), &window);

        // A paragraph with a link, in the pane: where the pane draws it, and in the pane.
        size_t paragraph = 0;
        for (size_t node = 1; node < nodes.size() && paragraph == 0; ++node) {
            if (nodes[node].kind == core::HelpAccessKind::Text && !nodes[node].children.empty()) {
                paragraph = node;
            }
        }
        REQUIRE(paragraph > 0);
        const Fragment& inPane = parts[paragraph - 1];
        const RECT drawn = ScreenRectOf(pane, pane.view()->BoxOf(*nodes[paragraph].block));
        CHECK(Near(ScreenRectOf(inPane), drawn));
        CHECK(Inside(ScreenRectOf(inPane), window));
        CHECK(FlagOf(inPane, UIA_IsOffscreenPropertyId) == false);
        // Its links lie in it, each where the pane draws it.
        REQUIRE(!nodes[paragraph].children.empty());
        for (const size_t link : nodes[paragraph].children) {
            const RECT rect = ScreenRectOf(parts[link - 1]);
            CHECK(Inside(rect, ScreenRectOf(inPane)));
            const core::HelpAccessNode& of = nodes[link];
            const std::vector<core::RectF> lines =
                pane.view()->BoxesOf(*of.block, page.blocks[*of.block].links[*of.link].range);
            REQUIRE(!lines.empty());
            const RECT first = ScreenRectOf(pane, lines.front());
            CHECK(Inside(first, {rect.left - 1, rect.top - 1, rect.right + 1, rect.bottom + 1}));
            CHECK(rect.bottom - rect.top <
                  (ScreenRectOf(inPane).bottom - ScreenRectOf(inPane).top));
        }

        // A list holds its items.
        const size_t list = FirstNode(nodes, core::HelpAccessKind::List, page).value();
        for (const size_t item : nodes[list].children) {
            CHECK(Inside(ScreenRectOf(parts[item - 1]), ScreenRectOf(parts[list - 1])));
        }

        // The last heading is far down the page: it is not in the pane until a screen reader
        // brings it there.
        size_t last = 0;
        for (size_t node = 1; node < nodes.size(); ++node) {
            last = nodes[node].kind == core::HelpAccessKind::Heading ? node : last;
        }
        const Fragment& below = parts[last - 1];
        CHECK(FlagOf(below, UIA_IsOffscreenPropertyId) == true);
        CHECK(ScreenRectOf(below).top > window.bottom);
        ComPtr<IUnknown> provider;
        ComPtr<IScrollItemProvider> scroll;
        REQUIRE(SUCCEEDED(Simple(below)->GetPatternProvider(UIA_ScrollItemPatternId, &provider)) &&
                SUCCEEDED(provider.As(&scroll)));
        CHECK(SUCCEEDED(scroll->ScrollIntoView()));
        CHECK(pane.top() > 1000);
        CHECK(FlagOf(below, UIA_IsOffscreenPropertyId) == false);
        CHECK(Inside(ScreenRectOf(below), window));
        CHECK(
            Near(ScreenRectOf(below), ScreenRectOf(pane, pane.view()->BoxOf(*nodes[last].block))));
        CHECK(FlagOf(inPane, UIA_IsOffscreenPropertyId) == true);
        // Once it is there, the pane stays.
        const float top = pane.top();
        CHECK(SUCCEEDED(scroll->ScrollIntoView()));
        CHECK(pane.top() == top);
    });
    CHECK(ran);
}

TEST(HelpPaneFollowsALinkThatAScreenReaderClicks) {
    const bool ran = OnHiddenDesktop([] {
        Shown shown;
        ui::HelpPane& pane = shown.pane;
        const core::HelpPage& page = pane.view()->page();
        const std::vector<core::HelpAccessNode> nodes = core::HelpAccessTree(page);
        const std::vector<Fragment> parts = PartsOf(shown, nodes);
        std::optional<size_t> inside;
        std::optional<size_t> outside;
        for (size_t node = 1; node < nodes.size(); ++node) {
            if (nodes[node].kind != core::HelpAccessKind::Link) {
                continue;
            }
            const std::wstring& target =
                page.blocks[*nodes[node].block].links[*nodes[node].link].target;
            std::optional<size_t>& first = target.starts_with(L'#') ? inside : outside;
            if (!first.has_value()) {
                first = node;
            }
        }
        REQUIRE(inside.has_value() && outside.has_value());
        const auto click = [&parts](size_t node) {
            ComPtr<IUnknown> provider;
            ComPtr<IInvokeProvider> invoke;
            REQUIRE(
                SUCCEEDED(
                    Simple(parts[node - 1])->GetPatternProvider(UIA_InvokePatternId, &provider)) &&
                SUCCEEDED(provider.As(&invoke)));
            CHECK(SUCCEEDED(invoke->Invoke()));
        };

        // A link into the page opens its topic, and the window is told.
        const core::HelpLink& into = page.blocks[*nodes[*inside].block].links[*nodes[*inside].link];
        const std::wstring anchor = into.target.substr(1);
        click(*inside);
        CHECK(pane.topic() == anchor);
        CHECK(shown.told.topics == std::vector<std::wstring>{anchor});
        // A link to the web goes to the window, which gives it to the browser.
        click(*outside);
        CHECK(shown.told.out.size() == 1);
        CHECK(pane.topic() == anchor);

        // The keyboard goes to a link that a screen reader focuses, and Tab takes it on.
        const Fragment root = shown.Root();
        ComPtr<IRawElementProviderFragmentRoot> asRoot;
        REQUIRE(SUCCEEDED(root.As(&asRoot)));
        Fragment focused;
        // The page itself takes the keyboard, and has it while no link of it does.
        CHECK(FlagOf(root, UIA_IsKeyboardFocusablePropertyId) == true);
        SetFocus(nullptr);
        CHECK(FlagOf(root, UIA_HasKeyboardFocusPropertyId) == false);
        CHECK(SUCCEEDED(asRoot->GetFocus(&focused)) && !focused);
        CHECK(SUCCEEDED(root->SetFocus()));
        CHECK(GetFocus() == pane.hwnd() && !pane.focusedLink().has_value());
        CHECK(FlagOf(root, UIA_HasKeyboardFocusPropertyId) == true);
        CHECK(SUCCEEDED(parts[*inside - 1]->SetFocus()));
        CHECK(GetFocus() == pane.hwnd());
        CHECK(pane.focusedLink() ==
              (core::HelpLinkPlace{*nodes[*inside].block, *nodes[*inside].link}));
        CHECK(FlagOf(parts[*inside - 1], UIA_HasKeyboardFocusPropertyId) == true);
        CHECK(FlagOf(parts[*outside - 1], UIA_HasKeyboardFocusPropertyId) == false);
        CHECK(FlagOf(root, UIA_HasKeyboardFocusPropertyId) == false);
        REQUIRE(SUCCEEDED(asRoot->GetFocus(&focused)) && focused);
        CHECK(RuntimeIdOf(focused) == RuntimeIdOf(parts[*inside - 1]));
        shown.Press(VK_TAB);
        focused.Reset();
        REQUIRE(SUCCEEDED(asRoot->GetFocus(&focused)) && focused);
        CHECK(NumberOf(focused, UIA_ControlTypePropertyId) == UIA_HyperlinkControlTypeId);
        CHECK(RuntimeIdOf(focused) != RuntimeIdOf(parts[*inside - 1]));
        // A part that is not a link does not take the keyboard.
        const size_t heading = FirstNode(nodes, core::HelpAccessKind::Heading, page).value();
        const auto before = pane.focusedLink();
        CHECK(SUCCEEDED(parts[heading - 1]->SetFocus()));
        CHECK(pane.focusedLink() == before);
    });
    CHECK(ran);
}

TEST(HelpPaneFindsThePartUnderAPointOfTheScreen) {
    const bool ran = OnHiddenDesktop([] {
        Shown shown;
        ui::HelpPane& pane = shown.pane;
        const core::HelpPage& page = pane.view()->page();
        const std::vector<core::HelpAccessNode> nodes = core::HelpAccessTree(page);
        const std::vector<Fragment> parts = PartsOf(shown, nodes);
        ComPtr<IRawElementProviderFragmentRoot> root;
        REQUIRE(SUCCEEDED(shown.Root().As(&root)));
        const auto under = [&root](const RECT& rect) {
            Fragment found;
            CHECK(SUCCEEDED(root->ElementProviderFromPoint(
                (rect.left + rect.right) / 2.0, (rect.top + rect.bottom) / 2.0, &found)));
            return found;
        };
        RECT window{};
        GetWindowRect(pane.hwnd(), &window);
        // The first part of each kind, brought into the pane.
        for (const core::HelpAccessKind kind :
             {core::HelpAccessKind::Link, core::HelpAccessKind::Heading,
              core::HelpAccessKind::Picture}) {
            const std::optional<size_t> seen = FirstNode(nodes, kind, page);
            REQUIRE(seen.has_value());
            pane.ShowBlock(*nodes[*seen].block);
            CHECK_FOR(Inside(ScreenRectOf(parts[*seen - 1]), window), nodes[*seen].name);
            // A link that goes on in the next line has its middle in neither line.
            const core::HelpAccessNode& node = nodes[*seen];
            const RECT at =
                kind == core::HelpAccessKind::Link
                    ? ScreenRectOf(pane,
                                   pane.view()
                                       ->BoxesOf(*node.block,
                                                 page.blocks[*node.block].links[*node.link].range)
                                       .front())
                    : ScreenRectOf(parts[*seen - 1]);
            const Fragment found = under(at);
            CHECK_FOR(found && RuntimeIdOf(found) == RuntimeIdOf(parts[*seen - 1]),
                      nodes[*seen].name);
        }
        // The desktop beside the sheet is the page itself.
        pane.StartAt(core::kHelpHome);
        CHECK(!under({window.left, window.top + 300, window.left + 10, window.top + 310}));
    });
    CHECK(ran);
}

TEST(HelpPaneGivesScreenReadersThePageOfAnotherLanguage) {
    const bool ran = OnHiddenDesktop([] {
        Shown shown;
        ui::HelpPane& pane = shown.pane;
        const std::vector<Fragment> english = PartsOf(shown);
        const auto about = std::ranges::find_if(
            english, [](const Fragment& part) { return IdOf(part) == core::kHelpAbout; });
        REQUIRE(about != english.end());
        const std::wstring before = NameOf(*about);

        pane.SetPage(PageOf(L"help_de.htm"));
        // What a screen reader had of the English page is gone.
        Answer answer;
        CHECK(Ask(*about, UIA_NamePropertyId, answer) == kGone);
        Fragment next;
        CHECK((*about)->Navigate(NavigateDirection_NextSibling, &next) == kGone);
        // The German page has as many parts, with its own words.
        const std::vector<Fragment> german = PartsOf(shown);
        CHECK(german.size() == english.size());
        const auto same = std::ranges::find_if(
            german, [](const Fragment& part) { return IdOf(part) == core::kHelpAbout; });
        REQUIRE(same != german.end());
        CHECK(NameOf(*same) != before && !NameOf(*same).empty());
        CHECK(RuntimeIdOf(*same) != RuntimeIdOf(*about));
    });
    CHECK(ran);
}

// The text of the page, as a screen reader reads it through the text pattern of the page.
namespace {

ComPtr<ITextProvider> TextOf(Shown& shown) {
    ComPtr<IUnknown> provider;
    ComPtr<ITextProvider> text;
    REQUIRE(SUCCEEDED(Simple(shown.Root())->GetPatternProvider(UIA_TextPatternId, &provider)) &&
            provider && SUCCEEDED(provider.As(&text)));
    return text;
}

ComPtr<ITextRangeProvider> DocumentOf(Shown& shown) {
    ComPtr<ITextRangeProvider> range;
    REQUIRE(SUCCEEDED(TextOf(shown)->get_DocumentRange(&range)) && range);
    return range;
}

std::wstring Read(ITextRangeProvider* range, int most = -1) {
    BSTR text = nullptr;
    if (FAILED(range->GetText(most, &text)) || !text) {
        return L"(nothing)";
    }
    std::wstring copy(text, SysStringLen(text));
    SysFreeString(text);
    return copy;
}

ComPtr<ITextRangeProvider> CloneOf(ITextRangeProvider* range) {
    ComPtr<ITextRangeProvider> clone;
    REQUIRE(SUCCEEDED(range->Clone(&clone)) && clone);
    return clone;
}

// An empty range at the beginning of the text of a block.
ComPtr<ITextRangeProvider> AtBlock(Shown& shown, size_t block) {
    const ComPtr<ITextRangeProvider> range = DocumentOf(shown);
    int moved = 0;
    range->MoveEndpointByRange(TextPatternRangeEndpoint_End, range.Get(),
                               TextPatternRangeEndpoint_Start);
    range->Move(TextUnit_Paragraph, static_cast<int>(block), &moved);
    REQUIRE(moved == static_cast<int>(block));
    return range;
}

// Where a range begins in the text of the page.
size_t BeginningOf(Shown& shown, ITextRangeProvider* range) {
    const ComPtr<ITextRangeProvider> before = DocumentOf(shown);
    REQUIRE(SUCCEEDED(before->MoveEndpointByRange(TextPatternRangeEndpoint_End, range,
                                                  TextPatternRangeEndpoint_Start)));
    return Read(before.Get()).size();
}

// Where a screen reader is told that the reader is: one empty range.
size_t PlaceOfReading(Shown& shown) {
    SAFEARRAY* ranges = nullptr;
    REQUIRE(SUCCEEDED(TextOf(shown)->GetSelection(&ranges)) && ranges);
    LONG at = 0;
    LONG last = -1;
    ComPtr<ITextRangeProvider> place;
    SafeArrayGetUBound(ranges, 1, &last);
    SafeArrayGetElement(ranges, &at, place.GetAddressOf());
    SafeArrayDestroy(ranges);
    REQUIRE(last == 0 && place);
    CHECK(Read(place.Get()).empty());
    return BeginningOf(shown, place.Get());
}

long AttributeOf(ITextRangeProvider* range, TEXTATTRIBUTEID attribute) {
    Answer answer;
    if (FAILED(range->GetAttributeValue(attribute, &answer.value))) {
        return -2;
    }
    if (answer.value.vt == VT_I4) {
        return answer.value.lVal;
    }
    if (answer.value.vt == VT_BOOL) {
        return answer.value.boolVal == VARIANT_TRUE ? 1 : 0;
    }
    return -1;  // mixed, or not said
}

// The rectangles of the lines of a range, each as four numbers.
std::vector<double> RectanglesOf(ITextRangeProvider* range) {
    SAFEARRAY* numbers = nullptr;
    std::vector<double> found;
    if (SUCCEEDED(range->GetBoundingRectangles(&numbers)) && numbers) {
        LONG last = -1;
        SafeArrayGetUBound(numbers, 1, &last);
        for (LONG i = 0; i <= last; ++i) {
            double value = 0;
            SafeArrayGetElement(numbers, &i, &value);
            found.push_back(value);
        }
        SafeArrayDestroy(numbers);
    }
    return found;
}

}  // namespace

TEST(HelpPaneGivesScreenReadersTheTextOfItsPage) {
    const bool ran = OnHiddenDesktop([] {
        Shown shown;
        const core::HelpPage& page = shown.pane.view()->page();
        const ComPtr<ITextProvider> text = TextOf(shown);
        SupportedTextSelection selection = SupportedTextSelection_Multiple;
        CHECK(SUCCEEDED(text->get_SupportedTextSelection(&selection)));
        CHECK(selection == SupportedTextSelection_None);

        // The whole text: every block, a picture as what it shows.
        const ComPtr<ITextRangeProvider> document = DocumentOf(shown);
        const std::wstring all = Read(document.Get());
        CHECK(all == core::HelpReading(page).text());
        CHECK(all.starts_with(L"Help\nPolar Pins\nAbout the program\n"));
        const size_t picture = static_cast<size_t>(
            std::ranges::find(page.blocks, core::HelpBlockKind::Picture, &core::HelpBlock::kind) -
            page.blocks.begin());
        CHECK(all.find(page.blocks[picture].description) != std::wstring::npos);
        CHECK(Read(document.Get(), 4) == L"Help");
        // The look of the whole text differs, and it cannot be changed.
        CHECK(AttributeOf(document.Get(), UIA_StyleIdAttributeId) == -1);
        CHECK(AttributeOf(document.Get(), UIA_IsReadOnlyAttributeId) == 1);
        CHECK(AttributeOf(document.Get(), UIA_CultureAttributeId) ==
              static_cast<long>(LocaleNameToLCID(L"en", 0)));
    });
    CHECK(ran);
}

TEST(HelpPaneLetsScreenReadersReadItsTextByParagraphsWordsAndLines) {
    const bool ran = OnHiddenDesktop([] {
        Shown shown;
        ui::HelpPane& pane = shown.pane;
        const core::HelpPage& page = pane.view()->page();

        // A paragraph is a block: here the topic that the page begins with, a heading.
        const ComPtr<ITextRangeProvider> heading = AtBlock(shown, 2);
        CHECK(SUCCEEDED(heading->ExpandToEnclosingUnit(TextUnit_Paragraph)));
        CHECK(Read(heading.Get()) == page.blocks[2].text + L"\n");
        CHECK(AttributeOf(heading.Get(), UIA_StyleIdAttributeId) == StyleId_Heading2);
        ComPtr<IRawElementProviderSimple> element;
        CHECK(SUCCEEDED(heading->GetEnclosingElement(&element)) && element);
        Fragment holding;
        REQUIRE(element && SUCCEEDED(element.As(&holding)));
        CHECK(NameOf(holding) == page.blocks[2].text);

        // The next paragraph, by moving the whole range.
        int moved = 0;
        CHECK(SUCCEEDED(heading->Move(TextUnit_Paragraph, 1, &moved)) && moved == 1);
        CHECK(Read(heading.Get()) == page.blocks[3].text + L"\n");
        CHECK(AttributeOf(heading.Get(), UIA_StyleIdAttributeId) == StyleId_Normal);

        // A word takes the spaces after it.
        const ComPtr<ITextRangeProvider> word = AtBlock(shown, 3);
        CHECK(SUCCEEDED(word->ExpandToEnclosingUnit(TextUnit_Word)));
        const std::wstring& paragraph = page.blocks[3].text;
        CHECK(Read(word.Get()) == paragraph.substr(0, paragraph.find(L' ') + 1));
        CHECK(SUCCEEDED(word->Move(TextUnit_Word, 2, &moved)) && moved == 2);
        CHECK(!Read(word.Get()).empty() && Read(word.Get()).back() == L' ');

        // A line is a line of the pane, which a narrower pane has more of.
        size_t block = 3;
        while (block < page.blocks.size() && pane.view()->LineStartsOf(block).size() < 2) {
            ++block;
        }
        REQUIRE(block < page.blocks.size());
        const std::vector<size_t> starts = pane.view()->LineStartsOf(block);
        const ComPtr<ITextRangeProvider> line = AtBlock(shown, block);
        CHECK(SUCCEEDED(line->ExpandToEnclosingUnit(TextUnit_Line)));
        CHECK(Read(line.Get()) == page.blocks[block].text.substr(0, starts[1]));
        const std::vector<double> boxes = RectanglesOf(line.Get());
        REQUIRE(boxes.size() == 4);
        const double scale = GetDpiForWindow(pane.hwnd()) / 96.0;
        CHECK(boxes[3] > 10 * scale && boxes[3] < 30 * scale);  // one line high
        CHECK(SUCCEEDED(line->Move(TextUnit_Line, 1, &moved)) && moved == 1);
        CHECK(Read(line.Get()).starts_with(page.blocks[block].text.substr(starts[1], 5)));
        // A narrower pane has other lines, and the text follows them.
        MoveWindow(pane.hwnd(), 0, 0, 500, 700, TRUE);
        PaintPending();
        const std::vector<size_t> narrower = pane.view()->LineStartsOf(block);
        REQUIRE(narrower.size() > starts.size());
        const ComPtr<ITextRangeProvider> again = AtBlock(shown, block);
        CHECK(SUCCEEDED(again->ExpandToEnclosingUnit(TextUnit_Line)));
        CHECK(Read(again.Get()) == page.blocks[block].text.substr(0, narrower[1]));

        // Moving stops at the ends of the text. A range that moves does not become the end.
        const ComPtr<ITextRangeProvider> last = AtBlock(shown, 0);
        CHECK(SUCCEEDED(last->ExpandToEnclosingUnit(TextUnit_Paragraph)));
        CHECK(SUCCEEDED(last->Move(TextUnit_Paragraph, 100000, &moved)));
        CHECK(moved == static_cast<int>(page.blocks.size()) - 1);
        CHECK(Read(last.Get()) == page.blocks.back().text);
        CHECK(SUCCEEDED(last->Move(TextUnit_Character, -1000000, &moved)) && moved < 0);
        CHECK(Read(last.Get()) == L"H");

        // An endpoint that passes the other takes it along.
        const ComPtr<ITextRangeProvider> span = CloneOf(heading.Get());
        CHECK(SUCCEEDED(span->MoveEndpointByUnit(TextPatternRangeEndpoint_Start, TextUnit_Paragraph,
                                                 3, &moved)));
        int order = 0;
        CHECK(SUCCEEDED(span->CompareEndpoints(TextPatternRangeEndpoint_Start, span.Get(),
                                               TextPatternRangeEndpoint_End, &order)) &&
              order == 0);
        CHECK(SUCCEEDED(span->CompareEndpoints(TextPatternRangeEndpoint_Start, heading.Get(),
                                               TextPatternRangeEndpoint_End, &order)) &&
              order > 0);
        BOOL same = TRUE;
        CHECK(SUCCEEDED(span->Compare(heading.Get(), &same)) && !same);
        CHECK(SUCCEEDED(CloneOf(heading.Get())->Compare(heading.Get(), &same)) && same);
    });
    CHECK(ran);
}

TEST(HelpPaneTellsScreenReadersWhereItsTextIs) {
    const bool ran = OnHiddenDesktop([] {
        Shown shown;
        ui::HelpPane& pane = shown.pane;
        const core::HelpPage& page = pane.view()->page();
        const std::vector<core::HelpAccessNode> nodes = core::HelpAccessTree(page);
        const std::vector<Fragment> parts = PartsOf(shown, nodes);
        const ComPtr<ITextProvider> text = TextOf(shown);

        // What the pane shows begins with the page, and so does the place of reading.
        SAFEARRAY* ranges = nullptr;
        REQUIRE(SUCCEEDED(text->GetVisibleRanges(&ranges)) && ranges);
        LONG at = 0;
        ComPtr<ITextRangeProvider> shownRange;
        SafeArrayGetElement(ranges, &at, shownRange.GetAddressOf());
        SafeArrayDestroy(ranges);
        REQUIRE(shownRange);
        CHECK(Read(shownRange.Get()).starts_with(L"Help\nPolar Pins"));
        CHECK(Read(shownRange.Get()).size() < Read(DocumentOf(shown).Get()).size());
        CHECK(PlaceOfReading(shown) == 0);

        // The letter under a point of the screen.
        const size_t paragraph = 3;
        const std::vector<core::RectF> letters = pane.view()->BoxesOf(paragraph, {4, 1});
        REQUIRE(!letters.empty());
        const RECT screen = pane.ScreenBoxOf(letters.front());
        ComPtr<ITextRangeProvider> under;
        CHECK(SUCCEEDED(text->RangeFromPoint(
            {static_cast<double>(screen.left + 1), (screen.top + screen.bottom) / 2.0}, &under)));
        REQUIRE(under);
        CHECK(SUCCEEDED(under->ExpandToEnclosingUnit(TextUnit_Character)));
        CHECK(Read(under.Get()) == page.blocks[paragraph].text.substr(4, 1));

        // The text of a link, and the link as a part of the text around it.
        std::optional<size_t> link;
        for (size_t node = 1; node < nodes.size() && !link; ++node) {
            link = nodes[node].kind == core::HelpAccessKind::Link ? std::optional(node) : link;
        }
        REQUIRE(link.has_value());
        ComPtr<ITextRangeProvider> linkText;
        CHECK(SUCCEEDED(text->RangeFromChild(Simple(parts[*link - 1]).Get(), &linkText)));
        REQUIRE(linkText);
        CHECK(Read(linkText.Get()) == nodes[*link].name);
        ComPtr<IRawElementProviderSimple> element;
        CHECK(SUCCEEDED(linkText->GetEnclosingElement(&element)) && element);
        Fragment holding;
        REQUIRE(element && SUCCEEDED(element.As(&holding)));
        CHECK(RuntimeIdOf(holding) == RuntimeIdOf(parts[*link - 1]));
        ComPtr<ITextRangeProvider> around;
        CHECK(
            SUCCEEDED(text->RangeFromChild(Simple(parts[nodes[*link].parent - 1]).Get(), &around)));
        REQUIRE(around);
        SAFEARRAY* children = nullptr;
        REQUIRE(SUCCEEDED(around->GetChildren(&children)) && children);
        LONG count = -1;
        SafeArrayGetUBound(children, 1, &count);
        SafeArrayDestroy(children);
        CHECK(count + 1 == static_cast<LONG>(nodes[nodes[*link].parent].children.size()));

        // A screen reader that reads on brings the text into the pane.
        const ComPtr<ITextRangeProvider> end = AtBlock(shown, page.blocks.size() - 1);
        CHECK(RectanglesOf(end.Get()).empty());
        CHECK(SUCCEEDED(end->ScrollIntoView(TRUE)));
        CHECK(pane.top() > 1000);
        CHECK(RectanglesOf(end.Get()).size() == 4);

        // Finding words and looks.
        ComPtr<ITextRangeProvider> found;
        BSTR words = SysAllocString(L"photo manager");
        CHECK(SUCCEEDED(DocumentOf(shown)->FindText(words, FALSE, TRUE, &found)));
        SysFreeString(words);
        REQUIRE(found);
        CHECK(Read(found.Get()) == L"Photo Manager");
        VARIANT level;
        VariantInit(&level);
        level.vt = VT_I4;
        level.lVal = StyleId_Heading2;
        found.Reset();
        CHECK(SUCCEEDED(
            DocumentOf(shown)->FindAttribute(UIA_StyleIdAttributeId, level, FALSE, &found)));
        REQUIRE(found);
        CHECK(Read(found.Get()) == page.blocks[2].text + L"\n");
        // The page has no selection to add to or to take from.
        CHECK(DocumentOf(shown)->AddToSelection() == static_cast<HRESULT>(UIA_E_INVALIDOPERATION));
        CHECK(DocumentOf(shown)->RemoveFromSelection() ==
              static_cast<HRESULT>(UIA_E_INVALIDOPERATION));
    });
    CHECK(ran);
}

namespace {

// NVDA reads on to the end line by line: it puts the cursor at each line that it reaches, and asks
// for the next one only if that has worked.
void ReadLineByLine(double height) {
    const bool ran = OnHiddenDesktop([height] {
        Shown shown;
        const double scale = GetDpiForWindow(shown.pane.hwnd()) / 96.0;
        MoveWindow(shown.pane.hwnd(), 0, 0, 1100, static_cast<int>(height * scale), TRUE);
        PaintPending();
        const std::wstring all = Read(DocumentOf(shown).Get());
        const ComPtr<ITextRangeProvider> line = AtBlock(shown, 0);
        std::wstring read;
        int moved = 0;
        for (size_t lines = 0; lines < all.size(); ++lines) {
            REQUIRE(SUCCEEDED(
                line->MoveEndpointByUnit(TextPatternRangeEndpoint_End, TextUnit_Line, 1, &moved)));
            if (moved == 0) {
                break;
            }
            const std::wstring words = Read(line.Get());
            const ComPtr<ITextRangeProvider> cursor = CloneOf(line.Get());
            cursor->MoveEndpointByRange(TextPatternRangeEndpoint_End, cursor.Get(),
                                        TextPatternRangeEndpoint_Start);
            if (cursor->Select() != S_OK) {
                break;
            }
            // The line is in the pane, for whoever looks on, and reading would go on from it.
            CHECK_FOR(!RectanglesOf(line.Get()).empty(), words);
            CHECK_FOR(PlaceOfReading(shown) == read.size(), words);
            read += words;
            line->MoveEndpointByRange(TextPatternRangeEndpoint_Start, line.Get(),
                                      TextPatternRangeEndpoint_End);
        }
        CHECK(read == all);
        CHECK(shown.pane.top() > 1000);
    });
    CHECK(ran);
}

}  // namespace

TEST(HelpPaneIsReadLineByLineToItsLastWords) {
    ReadLineByLine(300);
}

// A paragraph does not fit into this one.
TEST(HelpPaneIsReadLineByLineWhereItShowsTwoLines) {
    ReadLineByLine(60);
}

TEST(HelpPaneKeepsThePlaceOfReadingUntilTheReaderGoesOn) {
    const bool ran = OnHiddenDesktop([] {
        Shown shown;
        ui::HelpPane& pane = shown.pane;
        const core::HelpReading reading(pane.view()->page());
        const size_t block = 30;
        // In the middle of a text: the place is where the range begins, not all that it holds.
        const auto read = [&](size_t from) {
            const ComPtr<ITextRangeProvider> range = AtBlock(shown, from);
            int moved = 0;
            range->MoveEndpointByUnit(TextPatternRangeEndpoint_End, TextUnit_Paragraph, 2, &moved);
            range->MoveEndpointByUnit(TextPatternRangeEndpoint_Start, TextUnit_Character, 3,
                                      &moved);
            CHECK(range->Select() == S_OK);
            return reading.StartOf(from) + 3;
        };
        const auto beginningOfThePane = [&] {
            size_t first = 0;
            while (!pane.Shows(pane.view()->BoxOf(first))) {
                ++first;
            }
            return reading.StartOf(first);
        };
        const size_t place = read(block);
        CHECK(PlaceOfReading(shown) == place);
        CHECK(pane.Shows(pane.view()->BoxOf(block)));
        REQUIRE(beginningOfThePane() != place);

        // It stays when the pane gets other lines, and when a screen reader looks elsewhere.
        MoveWindow(pane.hwnd(), 0, 0, 500, 700, TRUE);
        PaintPending();
        CHECK(PlaceOfReading(shown) == place);
        CHECK(SUCCEEDED(AtBlock(shown, block + 40)->ScrollIntoView(TRUE)));
        CHECK(PlaceOfReading(shown) == place);

        // Whoever moves about the page by hand goes on from what the pane shows then, also when
        // the page does not move for it, as with Home at its top.
        struct Way {
            const wchar_t* name;
            std::function<void()> go;
        };
        const Way ways[] = {
            {L"key down", [&] { shown.Press(VK_DOWN); }},
            {L"key end", [&] { shown.Press(VK_END); }},
            {L"key home", [&] { shown.Press(VK_HOME); }},
            {L"key tab", [&] { shown.Press(VK_TAB); }},
            {L"wheel",
             [&] { SendMessageW(pane.hwnd(), WM_MOUSEWHEEL, MAKEWPARAM(0, WHEEL_DELTA), 0); }},
            {L"scroll bar", [&] { SendMessageW(pane.hwnd(), WM_VSCROLL, SB_LINEDOWN, 0); }},
            {L"topic", [&] { pane.OpenTopic(core::kHelpPhotoManager); }},
            {L"back", [&] { pane.GoBack(); }},
            {L"forward", [&] { pane.GoForward(); }},
            {L"search",
             [&] {
                 CHECK(pane.Search(L"Photo Manager") > 0);
                 pane.FindNext(false);
             }},
        };
        for (const size_t from : {size_t{4}, block}) {
            for (const Way& way : ways) {
                const size_t before = read(from);
                CHECK_FOR(PlaceOfReading(shown) == before, way.name);
                way.go();
                CHECK_FOR(PlaceOfReading(shown) == beginningOfThePane(), way.name);
            }
        }
        // A key that does nothing on the page leaves the place, as the one that stops the voice.
        const size_t stopped = read(block);
        shown.Press(VK_CONTROL);
        CHECK(PlaceOfReading(shown) == stopped);
    });
    CHECK(ran);
}

TEST(HelpPaneKeepsThePlaceOfReadingInAnotherLanguage) {
    const bool ran = OnHiddenDesktop([] {
        Shown shown;
        const size_t block = 30;
        const ComPtr<ITextRangeProvider> old = AtBlock(shown, block);
        int moved = 0;
        CHECK(SUCCEEDED(old->Move(TextUnit_Character, 3, &moved)) && old->Select() == S_OK);

        // The same block of the other page, from its beginning.
        shown.pane.SetPage(PageOf(L"help_de.htm"));
        const core::HelpReading german(shown.pane.view()->page());
        CHECK(PlaceOfReading(shown) == german.StartOf(block));
        // What a screen reader had of the page before puts no place on this one.
        CHECK(old->Select() == kGone);
        CHECK(PlaceOfReading(shown) == german.StartOf(block));

        // A page that is not alike has no such block.
        core::HelpPage other = PageOf(L"help_de.htm");
        other.blocks.resize(10);
        shown.pane.SetPage(other);
        CHECK(PlaceOfReading(shown) == 0);
    });
    CHECK(ran);
}

// A screen reader asks which part holds a piece of the text, to say what the reader is in: a
// heading, a list, a link. That is the innermost part that has the whole piece. The English page
// has a list of one item, whose text is that of the list, and an item that is only a link.
TEST(HelpPaneSaysWhichPartHoldsEachPieceOfItsText) {
    const bool ran = OnHiddenDesktop([] {
        Shown shown;
        const core::HelpPage& page = shown.pane.view()->page();
        const std::vector<core::HelpAccessNode> nodes = core::HelpAccessTree(page);
        const std::vector<Fragment> parts = PartsOf(shown, nodes);
        const ComPtr<ITextProvider> text = TextOf(shown);
        size_t itself = 0;
        size_t alone = 0;
        for (size_t node = 1; node < nodes.size(); ++node) {
            const std::wstring what = std::to_wstring(node) + L" " + nodes[node].name;
            ComPtr<ITextRangeProvider> range;
            CHECK_FOR(
                SUCCEEDED(text->RangeFromChild(Simple(parts[node - 1]).Get(), &range)) && range,
                what);
            ComPtr<IRawElementProviderSimple> element;
            Fragment holding;
            if (!range || FAILED(range->GetEnclosingElement(&element)) || !element ||
                FAILED(element.As(&holding))) {
                CHECK_FOR(!"the part that holds the text of a part", what);
                continue;
            }
            const auto found = std::ranges::find(parts, RuntimeIdOf(holding), RuntimeIdOf);
            REQUIRE(found != parts.end());
            const auto held = static_cast<size_t>(found - parts.begin()) + 1;
            // The part itself, or a part in it with all the text of it.
            size_t up = held;
            while (up != 0 && up != node) {
                up = nodes[up].parent;
            }
            CHECK_FOR(up == node, what);
            ComPtr<ITextRangeProvider> ofHolding;
            CHECK_FOR(SUCCEEDED(text->RangeFromChild(element.Get(), &ofHolding)) && ofHolding &&
                          Read(ofHolding.Get()) == Read(range.Get()),
                      what);
            itself += held == node ? 1 : 0;
            const core::HelpAccessNode& list = nodes[nodes[node].parent];
            if (nodes[node].kind == core::HelpAccessKind::ListItem && list.children.size() == 1) {
                CHECK_FOR(held == node, what);
                ++alone;
            }
        }
        CHECK(alone > 0);
        CHECK(itself > nodes.size() / 2);
    });
    CHECK(ran);
}

TEST(HelpPaneThatIsGoneAnswersScreenReadersNothing) {
    const bool ran = OnHiddenDesktop([] {
        Fragment root;
        Fragment part;
        ComPtr<ITextRangeProvider> words;
        {
            Shown shown;
            root = shown.Root();
            part = Go(root, NavigateDirection_FirstChild);
            REQUIRE(part);
            CHECK(!NameOf(part).empty());
            words = DocumentOf(shown);
            CHECK(Read(words.Get(), 4) == L"Help");
        }
        Answer answer;
        CHECK(Ask(part, UIA_NamePropertyId, answer) == kGone);
        CHECK(Read(words.Get()) == L"(nothing)");
        int moved = 0;
        CHECK(words->Move(TextUnit_Word, 1, &moved) == kGone);
        CHECK(words->Select() == kGone);
        CHECK(Ask(root, UIA_NamePropertyId, answer) == kGone);
        Fragment next;
        CHECK(root->Navigate(NavigateDirection_FirstChild, &next) == kGone);
        CHECK(!next);
        UiaRect rect{};
        CHECK(part->get_BoundingRectangle(&rect) == kGone);
        CHECK(part->SetFocus() == kGone);

        // A pane without a window has nothing to give.
        Told told;
        ui::HelpPane bare(told, FileOfTheProgram);
        CHECK(!bare.Accessible());
    });
    CHECK(ran);
}

// UI Automation itself, as a screen reader uses it from its own process: through the window of
// the pane, from a thread that waits for the thread of the pane.
TEST(HelpPaneIsReadThroughUIAutomation) {
    const bool ran = OnHiddenDesktop([] {
        Shown shown;
        const std::vector<core::HelpAccessNode> nodes =
            core::HelpAccessTree(shown.pane.view()->page());
        const auto links = std::ranges::count_if(nodes, [](const core::HelpAccessNode& node) {
            return node.kind == core::HelpAccessKind::Link;
        });
        const HWND window = shown.pane.hwnd();
        const HDESK desktop = GetThreadDesktop(GetCurrentThreadId());

        struct Read {
            bool done = false;
            CONTROLTYPEID type = 0;
            std::wstring name;
            int links = -1;
            std::wstring heading;
            std::wstring text;
        } read;
        std::thread reader([&read, window, desktop] {
            SetThreadDesktop(desktop);
            if (FAILED(CoInitializeEx(nullptr, COINIT_MULTITHREADED))) {
                return;
            }
            {
                ComPtr<IUIAutomation> automation;
                ComPtr<IUIAutomationElement> page;
                if (SUCCEEDED(CoCreateInstance(__uuidof(CUIAutomation), nullptr,
                                               CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&automation))) &&
                    SUCCEEDED(automation->ElementFromHandle(window, &page))) {
                    page->get_CurrentControlType(&read.type);
                    BSTR name = nullptr;
                    if (SUCCEEDED(page->get_CurrentName(&name)) && name) {
                        read.name = name;
                        SysFreeString(name);
                    }
                    VARIANT hyperlink;
                    VariantInit(&hyperlink);
                    hyperlink.vt = VT_I4;
                    hyperlink.lVal = UIA_HyperlinkControlTypeId;
                    ComPtr<IUIAutomationCondition> isLink;
                    ComPtr<IUIAutomationElementArray> found;
                    if (SUCCEEDED(automation->CreatePropertyCondition(UIA_ControlTypePropertyId,
                                                                      hyperlink, &isLink)) &&
                        SUCCEEDED(page->FindAll(TreeScope_Descendants, isLink.Get(), &found))) {
                        found->get_Length(&read.links);
                    }
                    VARIANT id;
                    VariantInit(&id);
                    id.vt = VT_BSTR;
                    id.bstrVal = SysAllocString(core::kHelpCropBoard);
                    ComPtr<IUIAutomationCondition> isCropBoard;
                    ComPtr<IUIAutomationElement> heading;
                    BSTR text = nullptr;
                    if (SUCCEEDED(automation->CreatePropertyCondition(UIA_AutomationIdPropertyId,
                                                                      id, &isCropBoard)) &&
                        SUCCEEDED(
                            page->FindFirst(TreeScope_Descendants, isCropBoard.Get(), &heading)) &&
                        heading && SUCCEEDED(heading->get_CurrentName(&text)) && text) {
                        read.heading = text;
                        SysFreeString(text);
                    }
                    VariantClear(&id);
                    // Its text, as a screen reader reads it.
                    ComPtr<IUIAutomationTextPattern> pattern;
                    ComPtr<IUIAutomationTextRange> document;
                    BSTR words = nullptr;
                    if (SUCCEEDED(
                            page->GetCurrentPatternAs(UIA_TextPatternId, IID_PPV_ARGS(&pattern))) &&
                        pattern && SUCCEEDED(pattern->get_DocumentRange(&document)) && document &&
                        SUCCEEDED(document->GetText(40, &words)) && words) {
                        read.text = words;
                        SysFreeString(words);
                    }
                }
            }
            CoUninitialize();
            read.done = true;
        });
        // The pane answers on this thread, which takes its messages while the reader waits.
        const HANDLE thread = reader.native_handle();
        for (DWORD waited = 0; waited < 20000; waited += 10) {
            if (MsgWaitForMultipleObjects(1, &thread, FALSE, 10, QS_ALLINPUT) == WAIT_OBJECT_0) {
                break;
            }
            PaintPending();
        }
        reader.join();
        REQUIRE(read.done);
        CHECK(read.type == UIA_DocumentControlTypeId);
        CHECK(read.name == L"Polar Pins");
        CHECK(read.links == static_cast<int>(links));
        const auto cropBoard = std::ranges::find(nodes, std::wstring(core::kHelpCropBoard),
                                                 &core::HelpAccessNode::anchor);
        REQUIRE(cropBoard != nodes.end());
        CHECK(read.heading == cropBoard->name);
        CHECK(read.text.starts_with(L"Help\nPolar Pins\nAbout the program"));
    });
    CHECK(ran);
}
