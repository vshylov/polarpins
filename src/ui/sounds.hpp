// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#pragma once

namespace polarpins::ui::sounds {

// Whether the messages of the program make the sounds that Windows has for them. They do unless
// the program was started with `--no-sounds`, as the tests start it: a message on a hidden desktop
// is heard by whoever sits at the computer. To be set before the first message.
void SetMuted(bool muted);
bool AreMuted();

}  // namespace polarpins::ui::sounds
