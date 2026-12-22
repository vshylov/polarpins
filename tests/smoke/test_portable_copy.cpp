// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include <filesystem>
#include <string>
#include <vector>

#include "account_folder.hpp"
#include "smoke_helpers.hpp"

using namespace polarpins;
using namespace polarpins::smoke;
using test::AccountIn;

namespace {

constexpr wchar_t kArguments[] = L"--language=english --no-welcome";

// Whether the check box for starting with Windows can be used in the Settings window.
bool OffersToStartWithWindows(const HiddenDesktop& desktop) {
    bool offers = false;
    test::OnDesktop(desktop, [&] {
        PostMessageW(FindWindowW(L"PolarPins.Main", nullptr), kDeferredCommandMessage, kMenuOptions,
                     0);
        const HWND options = WaitForWindow(kDialogClass, L"Settings");
        const HWND box = ControlWithText(options, L"Start with Windows");
        CHECK(options && box);
        offers = IsWindowEnabled(box) != FALSE;
        PressButtons(options, {IDOK});
    });
    return offers;
}

}  // namespace

TEST(PortableCopyHasItsProfileBesideIt) {
    const ScratchFolder folder;
    const HiddenDesktop desktop;
    const AccountIn account(folder / L"account");
    if (!account.IsTaken()) {
        return;
    }
    const std::filesystem::path home = folder / L"stick";
    const auto profile = home / L"Data";
    MakeProfile(profile, 2);
    const ProgramCopy program(folder, desktop, home);
    CHECK(program.copied());
    program.HasProfileIn(profile);
    const std::wstring startup = StartupEntry();

    const Process running = program.Start(kArguments);
    CHECK(program.WaitForMainWindow(running, kStartMs));
    CHECK(program.WaitForLog(L"Profile has 2 photo(s)", running, kStartMs));
    CHECK(program.Log().find(L"Portable copy") != std::wstring::npos);
    CHECK(!OffersToStartWithWindows(desktop));
    Quit(program, running);

    CHECK(PhotosOf(profile).size() == 2);
    // A stick may be read-only beside the profile: nothing is written there.
    CHECK((FilesIn(home) == std::vector<std::wstring>{L"Data", L"PolarPins.exe"}));
    CHECK(std::filesystem::exists(profile / L"photos.ini.bak"));
    CHECK(!std::filesystem::exists(account.Profile()));
    CHECK(StartupEntry() == startup);
}

// As it is unpacked: the folder is there and has nothing in it yet.
TEST(PortableCopyStartsWithAnEmptyFolder) {
    const ScratchFolder folder;
    const HiddenDesktop desktop;
    const AccountIn account(folder / L"account");
    if (!account.IsTaken()) {
        return;
    }
    const std::filesystem::path home = folder / L"stick";
    std::filesystem::create_directories(home / L"Data");
    const ProgramCopy program(folder, desktop, home);
    program.HasProfileIn(home / L"Data");

    const Process running = program.Start(kArguments);
    CHECK(program.WaitForLog(L"Profile has 0 photo(s)", running, kStartMs));
    Quit(program, running);

    CHECK(std::filesystem::exists(home / L"Data" / L"photos.ini"));
    CHECK(std::filesystem::exists(home / L"Data" / L"options.ini"));
    CHECK(!std::filesystem::exists(account.Profile()));
}

// A copy that lies in a folder with the files of another program, as in Downloads, leaves them
// alone. With a profile there, it would remove the folder "restore" when it starts.
TEST(CopyBesideAFolderOfSomethingElseHasTheProfileOfTheAccount) {
    const ScratchFolder folder;
    const HiddenDesktop desktop;
    const AccountIn account(folder / L"account");
    if (!account.IsTaken()) {
        return;
    }
    const std::filesystem::path home = folder / L"downloads";
    const auto data = home / L"Data";
    std::filesystem::create_directories(data / L"restore");
    test::WriteBytes(data / L"restore" / L"point.bin", "theirs");
    test::WriteBytes(data / L"options.ini", "theirs");
    test::WriteBytes(data / L"database.bin", "theirs");
    const ProgramCopy program(folder, desktop, home);
    program.HasProfileIn(account.Profile());
    const std::wstring startup = StartupEntry();

    const Process running = program.Start(kArguments);
    CHECK(program.WaitForLog(L"Profile has 0 photo(s)", running, kStartMs));
    CHECK(program.Log().find(L"has other files") != std::wstring::npos);
    CHECK(OffersToStartWithWindows(desktop));
    Quit(program, running);

    CHECK(
        (FilesIn(data) == std::vector<std::wstring>{L"database.bin", L"options.ini", L"restore"}));
    CHECK(test::ReadBytes(data / L"restore" / L"point.bin") == "theirs");
    CHECK(test::ReadBytes(data / L"options.ini") == "theirs");
    CHECK(std::filesystem::exists(account.Profile() / L"photos.ini"));
    CHECK(StartupEntry() == startup);
}
