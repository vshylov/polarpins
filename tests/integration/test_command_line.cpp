// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include "app/command_line.hpp"
#include "test_framework.hpp"

using namespace polarpins;

TEST(CommandLineWithoutOptionsStartsNormally) {
    const app::CommandLine plain = app::ParseCommandLine(L"\"C:\\Program Files\\PolarPins.exe\"");
    CHECK(plain.profileFolder.empty() && !plain.quit);
    CHECK(!app::ParseCommandLine(L"").quit);
}

TEST(CommandLineNamesTheProfileFolder) {
    const app::CommandLine line =
        app::ParseCommandLine(L"PolarPins.exe --profile=\"D:\\Test Profile\"");
    CHECK(line.profileFolder == L"D:\\Test Profile");
    CHECK(!line.quit);
}

TEST(CommandLineNamesTheBackups) {
    const app::CommandLine line = app::ParseCommandLine(
        L"PolarPins.exe --backup=\"D:\\My Backup.zip\" --restore=E:\\old.zip");
    CHECK(line.backupFile == L"D:\\My Backup.zip");
    CHECK(line.restoreFile == L"E:\\old.zip");
    CHECK(line.profileFolder.empty() && !line.quit);
    const app::CommandLine plain = app::ParseCommandLine(L"PolarPins.exe");
    CHECK(plain.backupFile.empty() && plain.restoreFile.empty());
}

TEST(CommandLineAsksToQuit) {
    CHECK(app::ParseCommandLine(L"PolarPins.exe --quit").quit);
    // Options are matched exactly.
    CHECK(!app::ParseCommandLine(L"PolarPins.exe --QUIT --quitting").quit);
}

TEST(CommandLineAsksForAnEmptyNewProfile) {
    CHECK(!app::ParseCommandLine(L"PolarPins.exe").noWelcome);
    CHECK(app::ParseCommandLine(L"PolarPins.exe --no-welcome").noWelcome);
    const app::CommandLine line =
        app::ParseCommandLine(L"PolarPins.exe --no-welcome \"--profile=D:\\a b\"");
    CHECK(line.noWelcome && line.profileFolder == L"D:\\a b" && !line.quit);
    CHECK(!app::ParseCommandLine(L"PolarPins.exe --NO-WELCOME --no-welcomes").noWelcome);
}

TEST(CommandLineAsksForNoSounds) {
    CHECK(!app::ParseCommandLine(L"PolarPins.exe").noSounds);
    const app::CommandLine line =
        app::ParseCommandLine(L"PolarPins.exe --no-sounds --profile=D:\\a");
    CHECK(line.noSounds && line.profileFolder == L"D:\\a" && !line.noWelcome && !line.quit);
    CHECK(!app::ParseCommandLine(L"PolarPins.exe --NO-SOUNDS --no-sound").noSounds);
}

TEST(CommandLineNamesTheLanguageOfANewProfile) {
    CHECK(app::ParseCommandLine(L"PolarPins.exe").language.empty());
    CHECK(app::ParseCommandLine(L"PolarPins.exe --language=russian").language == L"russian");
    const app::CommandLine line =
        app::ParseCommandLine(L"PolarPins.exe --no-welcome \"--language=Brazilian Portuguese\"");
    CHECK(line.noWelcome && line.language == L"Brazilian Portuguese" && !line.quit);
    CHECK(app::ParseCommandLine(L"PolarPins.exe --LANGUAGE=russian --language russian")
              .language.empty());
}

TEST(CommandLineIgnoresTheUnknown) {
    const app::CommandLine line =
        app::ParseCommandLine(L"PolarPins.exe /profile=D:\\x --profile D:\\y photo.jpg");
    CHECK(line.profileFolder.empty() && !line.quit);
}

TEST(CommandLineTakesTheLastFolder) {
    const app::CommandLine line =
        app::ParseCommandLine(L"PolarPins.exe --profile=D:\\a --profile=D:\\b --profile=");
    CHECK(line.profileFolder.empty());
    CHECK(app::ParseCommandLine(L"PolarPins.exe --profile=D:\\a --profile=D:\\b").profileFolder ==
          L"D:\\b");
}

TEST(OwnCommandLineHasNoOptions) {
    const app::CommandLine line = app::ParseCommandLine();
    CHECK(line.profileFolder.empty() && !line.quit);
}
