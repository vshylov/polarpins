// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include <windows.h>

#include <string>

#include "muted_beeps.hpp"
#include "screen_checks.hpp"
#include "test_framework.hpp"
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
