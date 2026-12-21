// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#pragma once

#include "core/pixel_buffer.hpp"
#include "core/welcome.hpp"

namespace polarpins::render {

// One of the pictures that a new profile starts with, its longer side this many
// pixels long. The program draws them itself, so that it has something to show
// at its first start without carrying picture files: five of them drawn here
// take less room in the program than one of them would as a file.
//
// They are flat shapes in the manner of the program's icon and of the site, and
// two of them are the photos of the icon. The same picture comes out on every
// computer. Drawing one takes tens of milliseconds, so this is for a thread
// that may take its time. GDI+ has to be running.
//
// Nothing comes back if the picture cannot be drawn.
core::PixelBuffer DrawWelcomePicture(core::WelcomePicture picture, int longerSide);

// Square polar-night scene shown in the default-style properties sample when
// the profile has no photos of its own. Nothing comes back if side < 1.
core::PixelBuffer DrawSamplePicture(int side);

}  // namespace polarpins::render
