// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#pragma once

#include <string>

namespace polarpins::app {

// PolarPins.exe [--profile=FOLDER] [--restore=FILE] [--backup=FILE] [--no-welcome]
//               [--language=NAME] [--no-sounds]
// PolarPins.exe --quit closes the running instance.
// What is asked for at start is done without further questions.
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
};

// Reads the command line of this process.
CommandLine ParseCommandLine();
// Reads a command line by the rules of CommandLineToArgvW. The first argument is the program.
CommandLine ParseCommandLine(const std::wstring& commandLine);

}  // namespace polarpins::app
