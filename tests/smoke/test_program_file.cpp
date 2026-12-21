// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include <windows.h>
#include <tlhelp32.h>

#include <cstddef>
#include <cstdio>
#include <cwchar>
#include <filesystem>
#include <string>
#include <string_view>
#include <system_error>
#include <vector>

#include "program_under_test.hpp"
#include "scratch_folder.hpp"
#include "test_framework.hpp"
#include "win/handles.hpp"

using namespace polarpins;
using test::HiddenDesktop;
using test::Process;
using test::ProgramCopy;
using test::ScratchFolder;

namespace {

constexpr DWORD kStartMs = 20000;
constexpr DWORD kExitMs = 20000;

// Off only where tools/coverage.ps1 builds the programs: its tool adds a library of its own,
// which lies beside them.
constexpr bool kLibrariesFromSystem32 = POLARPINS_LIBRARIES_FROM_SYSTEM32 != 0;

// The program file as Windows lays it out to run it, without loading what it needs or running
// any of it.
class MappedProgram {
public:
    MappedProgram()
        : module_(LoadLibraryExW(test::ProgramUnderTest().c_str(), nullptr,
                                 LOAD_LIBRARY_AS_IMAGE_RESOURCE)) {}
    ~MappedProgram() {
        if (module_) {
            FreeLibrary(module_);
        }
    }
    MappedProgram(const MappedProgram&) = delete;
    MappedProgram& operator=(const MappedProgram&) = delete;

    const IMAGE_NT_HEADERS64* Headers() const {
        if (!module_) {
            return nullptr;
        }
        const auto* dos = At<IMAGE_DOS_HEADER>(0);
        const auto* headers = At<IMAGE_NT_HEADERS64>(static_cast<DWORD>(dos->e_lfanew));
        const bool ours = dos->e_magic == IMAGE_DOS_SIGNATURE &&
                          headers->Signature == IMAGE_NT_SIGNATURE &&
                          headers->OptionalHeader.Magic == IMAGE_NT_OPTIONAL_HDR64_MAGIC;
        return ours ? headers : nullptr;
    }

    const IMAGE_DATA_DIRECTORY* Directory(int entry) const {
        const IMAGE_NT_HEADERS64* headers = Headers();
        return headers ? &headers->OptionalHeader.DataDirectory[entry] : nullptr;
    }

    // What lies at an address relative to the start of the program.
    template <typename T>
    const T* At(DWORD address) const {
        // The lowest bits of the handle say how the file was mapped, and are not a part of the
        // address.
        const auto base = reinterpret_cast<ULONG_PTR>(module_) & ~ULONG_PTR{3};
        return reinterpret_cast<const T*>(base + address);
    }

    // The bytes of a resource of the program, or nothing.
    std::string_view Resource(LPCWSTR type, LPCWSTR name) const {
        const HRSRC found = module_ ? FindResourceW(module_, name, type) : nullptr;
        const HGLOBAL loaded = found ? LoadResource(module_, found) : nullptr;
        const auto* bytes = loaded ? static_cast<const char*>(LockResource(loaded)) : nullptr;
        return bytes ? std::string_view(bytes, SizeofResource(module_, found)) : std::string_view();
    }

private:
    HMODULE module_ = nullptr;
};

const IMAGE_LOAD_CONFIG_DIRECTORY64* LoadConfig(const MappedProgram& program) {
    const IMAGE_DATA_DIRECTORY* entry = program.Directory(IMAGE_DIRECTORY_ENTRY_LOAD_CONFIG);
    if (!entry || entry->VirtualAddress == 0) {
        return nullptr;
    }
    const auto* config = program.At<IMAGE_LOAD_CONFIG_DIRECTORY64>(entry->VirtualAddress);
    // Older linkers write a shorter table, which ends before the last field read here.
    const size_t needed =
        offsetof(IMAGE_LOAD_CONFIG_DIRECTORY64, DependentLoadFlags) + sizeof(WORD);
    return config->Size >= needed ? config : nullptr;
}

// The flags that did not fit among the DLL characteristics. The linker writes them into the
// debug directory.
DWORD ExtendedCharacteristics(const MappedProgram& program) {
    const IMAGE_DATA_DIRECTORY* entry = program.Directory(IMAGE_DIRECTORY_ENTRY_DEBUG);
    if (!entry || entry->VirtualAddress == 0) {
        return 0;
    }
    const auto* debug = program.At<IMAGE_DEBUG_DIRECTORY>(entry->VirtualAddress);
    const size_t count = entry->Size / sizeof(IMAGE_DEBUG_DIRECTORY);
    for (size_t i = 0; i < count; ++i) {
        const IMAGE_DEBUG_DIRECTORY& item = debug[i];
        if (item.Type == IMAGE_DEBUG_TYPE_EX_DLLCHARACTERISTICS && item.AddressOfRawData != 0 &&
            item.SizeOfData >= sizeof(DWORD)) {
            return *program.At<DWORD>(item.AddressOfRawData);
        }
    }
    return 0;
}

// The libraries that Windows loads with the program, before any code of it runs.
std::vector<std::wstring> ImportedLibraries(const MappedProgram& program) {
    std::vector<std::wstring> names;
    const IMAGE_DATA_DIRECTORY* entry = program.Directory(IMAGE_DIRECTORY_ENTRY_IMPORT);
    if (!entry || entry->VirtualAddress == 0) {
        return names;
    }
    for (const auto* import = program.At<IMAGE_IMPORT_DESCRIPTOR>(entry->VirtualAddress);
         import->Name != 0; ++import) {
        const std::string name = program.At<char>(import->Name);
        names.emplace_back(name.begin(), name.end());
    }
    return names;
}

// Such as api-ms-win-core-winrt-l1-1-0.dll: a name that Windows resolves itself, not a file.
bool IsApiSet(const std::wstring& name) {
    return _wcsnicmp(name.c_str(), L"api-ms-", 7) == 0 ||
           _wcsnicmp(name.c_str(), L"ext-ms-", 7) == 0;
}

std::vector<std::filesystem::path> ModulesOf(DWORD process) {
    std::vector<std::filesystem::path> modules;
    HANDLE snapshot = CreateToolhelp32Snapshot(TH32CS_SNAPMODULE, process);
    // Windows asks to try again while the process changes its list of modules.
    for (int attempt = 0;
         snapshot == INVALID_HANDLE_VALUE && GetLastError() == ERROR_BAD_LENGTH && attempt < 10;
         ++attempt) {
        Sleep(50);
        snapshot = CreateToolhelp32Snapshot(TH32CS_SNAPMODULE, process);
    }
    if (snapshot == INVALID_HANDLE_VALUE) {
        return modules;
    }
    const win::UniqueHandle closer(snapshot);
    MODULEENTRY32W module{};
    module.dwSize = sizeof(module);
    for (BOOL more = Module32FirstW(snapshot, &module); more;
         more = Module32NextW(snapshot, &module)) {
        modules.emplace_back(module.szExePath);
    }
    return modules;
}

// The version of the file as Windows shows it, with all four numbers.
std::string FileVersion() {
    const std::filesystem::path& program = test::ProgramUnderTest();
    const DWORD size = GetFileVersionInfoSizeW(program.c_str(), nullptr);
    std::vector<BYTE> info(size);
    void* value = nullptr;
    UINT length = 0;
    if (size == 0 || !GetFileVersionInfoW(program.c_str(), 0, size, info.data()) ||
        !VerQueryValueW(info.data(), L"\\", &value, &length) || length < sizeof(VS_FIXEDFILEINFO)) {
        return {};
    }
    const auto* fixed = static_cast<const VS_FIXEDFILEINFO*>(value);
    return std::to_string(HIWORD(fixed->dwFileVersionMS)) + "." +
           std::to_string(LOWORD(fixed->dwFileVersionMS)) + "." +
           std::to_string(HIWORD(fixed->dwFileVersionLS)) + "." +
           std::to_string(LOWORD(fixed->dwFileVersionLS));
}

// The version by which the manifest names the program. It names other assemblies as well, the
// common controls of Windows for one, each with a version of its own.
std::string ManifestVersion(const MappedProgram& program) {
    const std::string_view manifest =
        program.Resource(RT_MANIFEST, CREATEPROCESS_MANIFEST_RESOURCE_ID);
    const size_t name = manifest.find("name=\"PolarPins\"");
    if (name == std::string_view::npos) {
        return {};
    }
    const size_t start = manifest.rfind('<', name);
    const size_t end = manifest.find('>', name);
    if (start == std::string_view::npos || end == std::string_view::npos) {
        return {};
    }
    const std::string_view identity = manifest.substr(start, end - start);
    constexpr std::string_view key = " version=\"";
    const size_t at = identity.find(key);
    const size_t closing = at == std::string_view::npos ? at : identity.find('"', at + key.size());
    if (closing == std::string_view::npos) {
        return {};
    }
    return std::string(identity.substr(at + key.size(), closing - at - key.size()));
}

}  // namespace

// Windows protects a program as far as its file asks for it, and the linker writes what it
// asks for. A flag that a change of the build lost would show nowhere else.
TEST(ProgramFileAsksForTheProtectionsOfWindows) {
    const MappedProgram program;
    const IMAGE_NT_HEADERS64* headers = program.Headers();
    CHECK(headers != nullptr);
    if (!headers) {
        return;
    }
    const WORD characteristics = headers->OptionalHeader.DllCharacteristics;
    // Another address at every start, anywhere in the 64-bit space, and no code run from data.
    CHECK((characteristics & IMAGE_DLLCHARACTERISTICS_DYNAMIC_BASE) != 0);
    CHECK((characteristics & IMAGE_DLLCHARACTERISTICS_HIGH_ENTROPY_VA) != 0);
    CHECK((characteristics & IMAGE_DLLCHARACTERISTICS_NX_COMPAT) != 0);
    // Control Flow Guard: an indirect call goes only to the start of a function.
    CHECK((characteristics & IMAGE_DLLCHARACTERISTICS_GUARD_CF) != 0);
    const IMAGE_LOAD_CONFIG_DIRECTORY64* config = LoadConfig(program);
    CHECK(config != nullptr);
    if (config) {
        CHECK((config->GuardFlags & IMAGE_GUARD_CF_INSTRUMENTED) != 0);
        CHECK((config->GuardFlags & IMAGE_GUARD_CF_FUNCTION_TABLE_PRESENT) != 0);
        // The libraries that the program needs come from System32 only.
        CHECK(config->DependentLoadFlags ==
              (kLibrariesFromSystem32 ? LOAD_LIBRARY_SEARCH_SYSTEM32 : 0));
    }
    // A return goes back only to where it was called from, where the processor can check that.
    CHECK((ExtendedCharacteristics(program) & IMAGE_DLLCHARACTERISTICS_EX_CET_COMPAT) != 0);
}

// The manifest names the program with a version too. Nothing shows that one, so nobody would
// notice it staying behind: CMake writes both from the version of the project.
TEST(ManifestOfTheProgramHasTheVersionOfItsFile) {
    const MappedProgram program;
    const std::string ofTheFile = FileVersion();
    CHECK(!ofTheFile.empty());
    CHECK_EQ(ManifestVersion(program), ofTheFile);
}

// Windows looks for a library beside the program first, unless the program says otherwise. A
// portable copy in Downloads would take a file named like DWrite.dll from there, and anyone who
// can put a file into that folder could run code in the program. The files put beside the copy
// here are those of Windows itself, so the program runs either way, and the test asks where each
// library came from.
TEST(ProgramLoadsNoLibraryFromItsOwnFolder) {
    if constexpr (kLibrariesFromSystem32) {
        const ScratchFolder folder;
        const HiddenDesktop desktop;
        const ProgramCopy program(folder, desktop);
        CHECK(program.copied());
        wchar_t system[MAX_PATH]{};
        CHECK(GetSystemDirectoryW(system, MAX_PATH) > 0);
        int copies = 0;
        const MappedProgram mapped;
        for (const std::wstring& name : ImportedLibraries(mapped)) {
            const std::filesystem::path original = std::filesystem::path(system) / name;
            if (!IsApiSet(name) && CopyFileW(original.c_str(), (folder / name).c_str(), TRUE)) {
                ++copies;
            }
        }
        // At least DWrite.dll and UxTheme.dll, which Windows does not keep loaded for every
        // program (they are not among its KnownDLLs).
        CHECK(copies >= 2);

        const std::wstring profile = L"--profile=\"" + (folder / L"profile").wstring() +
                                     L"\" --language=english --no-welcome";
        const Process running = program.Start(profile);
        CHECK(program.WaitForMainWindow(running, kStartMs));
        CHECK(program.WaitForLog(L"Profile has 0 photo(s)", running, kStartMs));
        const std::vector<std::filesystem::path> modules = ModulesOf(running.id());
        CHECK(modules.size() > static_cast<size_t>(copies));
        for (const std::filesystem::path& module : modules) {
            std::error_code error;
            const bool beside =
                std::filesystem::equivalent(module.parent_path(), folder.path(), error);
            const bool itself =
                std::filesystem::equivalent(module, folder / L"PolarPins.exe", error);
            CHECK_FOR(!beside || itself, module.wstring());
        }
        CHECK(program.Run(L"--quit", kExitMs) == 0u);
        CHECK(running.WaitForExit(kExitMs) == 0u);
    } else {
        // tools/coverage.ps1 prints this line, so the report shows what was not checked.
        std::printf("  not checked: this build loads libraries from beside the program\n");
    }
}
