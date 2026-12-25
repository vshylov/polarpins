// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#pragma once

#include <string>

namespace polarpins::app {

// PolarPins.exe [--profile=FOLDER] [--restore=FILE] [--backup=FILE] [--no-welcome]
//               [--language=NAME] [--no-sounds] [--theme=dark|light]
// PolarPins.exe --quit closes the running instance.
// What is asked for at start is done without further questions.
// Which palette the windows have: the dark one while the applications of Windows are dark, or
// always the one that the command line names.
enum class Theme { AsWindows, Light, Dark };

struct CommandLine {
    std::wstring profileFolder;  // empty means the one that FindProfile finds
    std::wstring restoreFile;    // a backup that replaces the profile at start
    std::wstring backupFile;     // where to save a backup at start, unless one is restored
    // The language that a new profile starts in, by the name of its file, or
    // `english`. Empty means the language of Windows.
    std::wstring language;
    bool quit = false;
    bool noWelcome = false;  // a new profile starts empty, without the first photos
    bool noSounds = false;   // messages make no sound
    Theme theme = Theme::AsWindows;
};

// Reads the command line of this process.
CommandLine ParseCommandLine();
// Reads a command line by the rules of CommandLineToArgvW. The first argument is the program.
CommandLine ParseCommandLine(const std::wstring& commandLine);

// Whether the windows have the dark palette, given what the command line asks for and whether
// the applications of Windows are dark.
bool WantsDarkPalette(Theme asked, bool windowsIsDark);

}  // namespace polarpins::app
