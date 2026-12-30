// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include <windows.h>

#include <ole2.h>

#include <UIAutomation.h>
#include <wrl/client.h>

#include <filesystem>
#include <string>

#include "smoke_helpers.hpp"

using namespace polarpins;
using namespace polarpins::smoke;

namespace {

constexpr WPARAM kMenuHelp = static_cast<WPARAM>(ui::Command::Help);

}  // namespace

// The program draws the page of its help itself: the window has it as a pane of its own, with
// nothing of a browser, and the program keeps no data for one.
TEST(ProgramShowsItsHelpInAWindowOfItsOwn) {
    const ScratchFolder folder;
    const HiddenDesktop desktop;
    const ProgramCopy program(folder, desktop);
    const auto profile = folder / L"profile";

    const Process running = program.Start(ProfileArgument(profile));
    CHECK(program.WaitForMainWindow(running, kStartMs));
    CHECK(program.WaitForLog(L"Profile has", running, kStartMs));
    bool hasPage = false;
    bool pageHasItsSize = false;
    bool closed = false;
    test::OnDesktop(desktop, [&] {
        const HWND main = FindWindowW(L"PolarPins.Main", nullptr);
        PostMessageW(main, kDeferredCommandMessage, kMenuHelp, 0);
        const HWND help = WaitForWindow(L"PolarPins.Sdi", L"Help");
        const HWND page =
            help ? FindWindowExW(help, nullptr, L"PolarPins.HelpPane", nullptr) : nullptr;
        hasPage = page && IsShown(page);
        RECT bounds{};
        pageHasItsSize = page && GetWindowRect(page, &bounds) && bounds.right - bounds.left > 100 &&
                         bounds.bottom - bounds.top > 100;
        // Asked for again, the help that is open comes: there is one window still.
        PostMessageW(main, kDeferredCommandMessage, kMenuHelp, 0);
        Sleep(300);
        CHECK(FindWindowExW(nullptr, help, L"PolarPins.Sdi", L"Help") == nullptr);
        if (help) {
            PostMessageW(help, WM_CLOSE, 0, 0);
            closed = WaitUntil([&] { return !IsWindow(help); }, kStartMs);
        }
    });
    CHECK(hasPage);
    CHECK(pageHasItsSize);
    CHECK(closed);
    Quit(program, running);

    CHECK(!std::filesystem::exists(profile / L"WebView2"));
    const std::wstring log = program.Log();
    CHECK(log.find(L"failed") == std::wstring::npos);
    CHECK(log.find(L"browser") == std::wstring::npos);
}

// A screen reader reads the page of the help from a process of its own, through UI Automation:
// its parts, and its text. The program is that other process here. When the page called itself a
// document without giving its text, which a document must, Narrator went past it to the windows
// under the help.
TEST(ProgramGivesThePageOfItsHelpToScreenReaders) {
    const ScratchFolder folder;
    const HiddenDesktop desktop;
    const ProgramCopy program(folder, desktop);
    const Process running = program.Start(ProfileArgument(folder / L"profile"));
    CHECK(program.WaitForMainWindow(running, kStartMs));
    CHECK(program.WaitForLog(L"Profile has", running, kStartMs));
    CONTROLTYPEID type = 0;
    std::wstring name;
    BOOL focusable = FALSE;
    std::wstring pageText;
    int parts = 0;
    int links = 0;
    int onParts = 0;
    int elsewhere = 0;
    test::OnDesktop(desktop, [&] {
        const HWND main = FindWindowW(L"PolarPins.Main", nullptr);
        PostMessageW(main, kDeferredCommandMessage, kMenuHelp, 0);
        const HWND help = WaitForWindow(L"PolarPins.Sdi", L"Help");
        const HWND page =
            help ? FindWindowExW(help, nullptr, L"PolarPins.HelpPane", nullptr) : nullptr;
        if (!page || FAILED(CoInitializeEx(nullptr, COINIT_MULTITHREADED))) {
            return;
        }
        {
            Microsoft::WRL::ComPtr<IUIAutomation> automation;
            Microsoft::WRL::ComPtr<IUIAutomationElement> pane;
            Microsoft::WRL::ComPtr<IUIAutomationTreeWalker> walker;
            if (SUCCEEDED(CoCreateInstance(__uuidof(CUIAutomation), nullptr, CLSCTX_INPROC_SERVER,
                                           IID_PPV_ARGS(&automation))) &&
                SUCCEEDED(automation->ElementFromHandle(page, &pane)) && pane &&
                SUCCEEDED(automation->get_ControlViewWalker(&walker))) {
                pane->get_CurrentControlType(&type);
                BSTR text = nullptr;
                if (SUCCEEDED(pane->get_CurrentName(&text)) && text) {
                    name.assign(text, SysStringLen(text));
                    SysFreeString(text);
                }
                pane->get_CurrentIsKeyboardFocusable(&focusable);
                // Its text, which a screen reader reads line by line.
                Microsoft::WRL::ComPtr<IUIAutomationTextPattern> pattern;
                Microsoft::WRL::ComPtr<IUIAutomationTextRange> document;
                BSTR words = nullptr;
                if (SUCCEEDED(
                        pane->GetCurrentPatternAs(UIA_TextPatternId, IID_PPV_ARGS(&pattern))) &&
                    pattern && SUCCEEDED(pattern->get_DocumentRange(&document)) && document &&
                    SUCCEEDED(document->GetText(-1, &words)) && words) {
                    pageText.assign(words, SysStringLen(words));
                    SysFreeString(words);
                }
                // Every part under the page, as a screen reader goes from one to the next.
                const auto count = [&](auto&& self, IUIAutomationElement* parent) -> void {
                    Microsoft::WRL::ComPtr<IUIAutomationElement> child;
                    walker->GetFirstChildElement(parent, &child);
                    while (child) {
                        ++parts;
                        CONTROLTYPEID kind = 0;
                        child->get_CurrentControlType(&kind);
                        links += kind == UIA_HyperlinkControlTypeId ? 1 : 0;
                        self(self, child.Get());
                        Microsoft::WRL::ComPtr<IUIAutomationElement> next;
                        walker->GetNextSiblingElement(child.Get(), &next);
                        child = next;
                    }
                };
                count(count, pane.Get());
                // Down the middle of the page: what is under each point is the page, where
                // nothing of it is, or a part with the page above it, never anything else.
                const auto isPage = [&](IUIAutomationElement* element) {
                    BOOL same = FALSE;
                    return SUCCEEDED(automation->CompareElements(element, pane.Get(), &same)) &&
                           same != FALSE;
                };
                RECT box{};
                GetWindowRect(page, &box);
                for (LONG y = box.top + 10; y < box.bottom - 10; y += 20) {
                    Microsoft::WRL::ComPtr<IUIAutomationElement> up;
                    automation->ElementFromPoint({(box.left + box.right) / 2, y}, &up);
                    if (!up) {
                        ++elsewhere;
                        continue;
                    }
                    if (isPage(up.Get())) {
                        continue;
                    }
                    bool found = false;
                    for (int level = 0; up && level < 4 && !found; ++level) {
                        Microsoft::WRL::ComPtr<IUIAutomationElement> parent;
                        walker->GetParentElement(up.Get(), &parent);
                        found = parent && isPage(parent.Get());
                        up = parent;
                    }
                    ++(found ? onParts : elsewhere);
                }
            }
        }
        CoUninitialize();
        PostMessageW(help, WM_CLOSE, 0, 0);
    });
    Quit(program, running);
    CHECK(type == UIA_DocumentControlTypeId);
    // With the version of the program, which is that of its file.
    const std::string version = test::FileVersion();
    REQUIRE(version.ends_with(".0"));
    const std::wstring title = L"Polar Pins v " + std::wstring(version.begin(), version.end() - 2);
    CHECK_FOR(name == title, name);
    CHECK(focusable != FALSE);
    CHECK(pageText.starts_with(L"Help\n" + title + L"\n"));
    CHECK(pageText.size() > 10000);
    CHECK(parts > 200);
    CHECK(links > 30);
    CHECK(onParts > 5);
    CHECK(elsewhere == 0);
}
