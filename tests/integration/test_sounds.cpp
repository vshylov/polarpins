// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include <windows.h>

#include <string>

#include "import_table.hpp"
#include "muted_beeps.hpp"
#include "screen_checks.hpp"
#include "test_framework.hpp"
#include "ui/dialogs.hpp"
#include "ui/message_window.hpp"
#include "ui/sounds.hpp"

using namespace polarpins;
using test::OnHiddenDesktop;

namespace {

// As the program is with `--no-sounds`, while this lives.
class WithoutSounds {
public:
    WithoutSounds() { ui::sounds::SetMuted(true); }
    ~WithoutSounds() { ui::sounds::SetMuted(false); }
    WithoutSounds(const WithoutSounds&) = delete;
    WithoutSounds& operator=(const WithoutSounds&) = delete;
};

// Opens a message of every kind and gives the number of sounds that the code asked for.
int SoundsOfEveryMessage() {
    const test::MutedBeeps beeps;
    REQUIRE(beeps.placed());
    for (const ui::MessageIcon icon : {ui::MessageIcon::Information, ui::MessageIcon::Error,
                                       ui::MessageIcon::Question, ui::MessageIcon::None}) {
        ui::MessageWindow window(icon, ui::MessageButtons::Ok, nullptr);
        CHECK(window.Open(L"Sounds", L"A message."));
        CHECK(IsWindowVisible(window.hwnd()));
    }
    return beeps.count();
}

// Stands in for the function that shows a message box, which would make its sound inside
// Windows, where MutedBeeps does not reach, and wait for an answer. Only one at a time.
class NotedBoxes {
public:
    NotedBoxes()
        : original_(
              test::ExchangeImport("MessageBoxIndirectW", reinterpret_cast<void*>(&NotedBox))) {
        last_ = {};
    }
    ~NotedBoxes() {
        if (original_) {
            test::ExchangeImport("MessageBoxIndirectW", original_);
        }
    }
    NotedBoxes(const NotedBoxes&) = delete;
    NotedBoxes& operator=(const NotedBoxes&) = delete;

    bool placed() const { return original_ != nullptr; }
    // What the last box was asked for. Its texts are gone by now.
    static const MSGBOXPARAMSW& last() { return last_; }
    static UINT icon() { return last_.dwStyle & MB_ICONMASK; }
    static UINT buttons() { return last_.dwStyle & MB_TYPEMASK; }

private:
    static int WINAPI NotedBox(const MSGBOXPARAMSW* box) {
        last_ = *box;
        return IDRETRY;
    }

    static inline MSGBOXPARAMSW last_{};
    void* original_;
};

}  // namespace

TEST(MessagesMakeTheSoundsOfTheirIcons) {
    const bool ran = OnHiddenDesktop([] {
        CHECK(!ui::sounds::AreMuted());
        // Each kind has its own, and a message without an icon has none.
        CHECK_EQ(SoundsOfEveryMessage(), 3);
    });
    CHECK(ran);
}

TEST(MessagesMakeNoSoundInAProgramWithoutSounds) {
    const bool ran = OnHiddenDesktop([] {
        {
            const WithoutSounds quiet;
            CHECK_EQ(SoundsOfEveryMessage(), 0);
        }
        CHECK_EQ(SoundsOfEveryMessage(), 3);
    });
    CHECK(ran);
}

// Windows makes the sound of a box by its icon. With the same icon as one of the caller's own it
// makes none.
TEST(BoxesOfErrorsHaveTheSameIconWithAndWithoutASound) {
    const NotedBoxes boxes;
    REQUIRE(boxes.placed());
    ui::ShowErrorMessage(nullptr, L"An error.");
    CHECK_EQ(NotedBoxes::icon(), static_cast<UINT>(MB_ICONERROR));
    CHECK_EQ(NotedBoxes::buttons(), static_cast<UINT>(MB_OK));
    CHECK(ui::AskToRetry(L"Again?"));
    CHECK_EQ(NotedBoxes::icon(), static_cast<UINT>(MB_ICONERROR));
    CHECK_EQ(NotedBoxes::buttons(), static_cast<UINT>(MB_RETRYCANCEL));

    const WithoutSounds quiet;
    ui::ShowErrorMessage(nullptr, L"An error.");
    CHECK_EQ(NotedBoxes::icon(), static_cast<UINT>(MB_USERICON));
    CHECK(NotedBoxes::last().lpszIcon == IDI_ERROR);
    CHECK_EQ(NotedBoxes::buttons(), static_cast<UINT>(MB_OK));
    CHECK(ui::AskToRetry(L"Again?"));
    CHECK_EQ(NotedBoxes::icon(), static_cast<UINT>(MB_USERICON));
    CHECK(NotedBoxes::last().lpszIcon == IDI_ERROR);
    CHECK_EQ(NotedBoxes::buttons(), static_cast<UINT>(MB_RETRYCANCEL));
}
