// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include <windows.h>

#include <algorithm>
#include <cwctype>
#include <filesystem>
#include <string>

#include "test_framework.hpp"
#include "win/auto_start.hpp"
#include "win/file_io.hpp"

using namespace polarpins;

namespace {

// A key of its own instead of the real Run key, removed when the test ends.
class TestRunKey {
public:
    TestRunKey()
        : path_(L"Software\\PolarPinsTests\\Run" + std::to_wstring(GetCurrentProcessId())) {
        RegDeleteTreeW(HKEY_CURRENT_USER, path_.c_str());
    }
    ~TestRunKey() {
        RegDeleteTreeW(HKEY_CURRENT_USER, path_.c_str());
        RegDeleteKeyW(HKEY_CURRENT_USER, L"Software\\PolarPinsTests");  // only if it is empty
    }
    TestRunKey(const TestRunKey&) = delete;
    TestRunKey& operator=(const TestRunKey&) = delete;

    const std::wstring& path() const { return path_; }

    std::wstring Read(const wchar_t* name) const {
        wchar_t buffer[MAX_PATH * 2]{};
        DWORD size = sizeof(buffer);
        if (RegGetValueW(HKEY_CURRENT_USER, path_.c_str(), name, RRF_RT_REG_SZ, nullptr, buffer,
                         &size) != ERROR_SUCCESS) {
            return {};
        }
        return buffer;
    }

    void Write(const wchar_t* name, const std::wstring& value) const {
        RegSetKeyValueW(HKEY_CURRENT_USER, path_.c_str(), name, REG_SZ, value.c_str(),
                        static_cast<DWORD>((value.size() + 1) * sizeof(wchar_t)));
    }

private:
    std::wstring path_;
};

const std::filesystem::path kProgram = L"C:\\Program Files\\Polar Pins\\PolarPins.exe";

}  // namespace

TEST(AutoStartIsOffWithoutAnEntry) {
    const TestRunKey key;
    const win::AutoStart autoStart(L"Polar Pins", kProgram, key.path());
    CHECK(!autoStart.IsRegistered());
    CHECK(autoStart.Unregister());  // nothing to remove is not a failure
}

TEST(AutoStartRegistersTheQuotedProgram) {
    const TestRunKey key;
    const win::AutoStart autoStart(L"Polar Pins", kProgram, key.path());
    CHECK(autoStart.Register());
    CHECK(autoStart.IsRegistered());
    CHECK(key.Read(L"Polar Pins") == L"\"C:\\Program Files\\Polar Pins\\PolarPins.exe\"");
    CHECK(autoStart.Unregister());
    CHECK(!autoStart.IsRegistered());
    CHECK(key.Read(L"Polar Pins").empty());
}

TEST(AutoStartComparesPathsWithoutCase) {
    const TestRunKey key;
    key.Write(L"Polar Pins", L"c:\\program files\\polar pins\\POLARPINS.EXE");
    CHECK(win::AutoStart(L"Polar Pins", kProgram, key.path()).IsRegistered());
}

TEST(AutoStartLeavesAnotherCopyAlone) {
    const TestRunKey key;
    key.Write(L"Polar Pins", L"\"D:\\Portable\\PolarPins.exe\"");
    const win::AutoStart autoStart(L"Polar Pins", kProgram, key.path());
    CHECK(!autoStart.IsRegistered());
    CHECK(autoStart.Unregister());
    CHECK(key.Read(L"Polar Pins") == L"\"D:\\Portable\\PolarPins.exe\"");
    // Registering takes the entry over.
    CHECK(autoStart.Register());
    CHECK(autoStart.IsRegistered());
}

TEST(AutoStartIgnoresOtherValueTypes) {
    const TestRunKey key;
    const DWORD number = 1;
    RegSetKeyValueW(HKEY_CURRENT_USER, key.path().c_str(), L"Polar Pins", REG_DWORD, &number,
                    sizeof(number));
    CHECK(!win::AutoStart(L"Polar Pins", kProgram, key.path()).IsRegistered());
}

TEST(ExecutablePathIsThisProgram) {
    const std::filesystem::path path = win::ExecutablePath();
    std::wstring name = path.filename().wstring();
    std::ranges::transform(name, name.begin(),
                           [](wchar_t c) { return static_cast<wchar_t>(std::towlower(c)); });
    CHECK(path.is_absolute());
    CHECK(name == L"polarpins_integration_tests.exe");
    CHECK(std::filesystem::exists(path));
}
