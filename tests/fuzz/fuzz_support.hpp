// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#pragma once

// What the fuzz targets share. See tools/fuzz.ps1.

#include <windows.h>

#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <span>
#include <string>
#include <vector>

#include "core/ini_document.hpp"
#include "core/zip_format.hpp"

namespace polarpins::fuzz {

using Bytes = std::vector<std::uint8_t>;

// An input that breaks a rule which must hold whatever the input. libFuzzer keeps the input.
[[noreturn]] inline void Fail(const char* rule) {
    std::fprintf(stderr, "\nBroken rule: %s\n", rule);
    std::abort();
}

// A section finds its keys by a search or by an index, as its length has it. Either way each
// key that the document lists has to be found, with the value that is saved for it.
inline void CheckEveryKeyIsFound(const core::IniDocument& ini) {
    std::wstring found;
    for (const std::wstring& section : ini.SectionNames()) {
        found += L'[' + section + L"]\r\n";
        for (const std::wstring& key : ini.KeyNames(section)) {
            const std::wstring* value = ini.Find(section, key);
            if (!value) {
                Fail("every key that a document lists is found");
            }
            found += key + L'=' + *value + L"\r\n";
        }
    }
    if (found != ini.Serialize()) {
        Fail("every key of a document is found with its own value");
    }
}

class MemorySource final : public core::ByteSource {
public:
    explicit MemorySource(std::span<const std::uint8_t> bytes) : bytes_(bytes) {}

    std::uint64_t size() const override { return bytes_.size(); }

    bool Read(std::uint64_t offset, std::span<std::uint8_t> bytes) override {
        if (offset > bytes_.size() || bytes.size() > bytes_.size() - offset) {
            return false;
        }
        std::memcpy(bytes.data(), bytes_.data() + offset, bytes.size());
        return true;
    }

private:
    std::span<const std::uint8_t> bytes_;
};

class MemorySink final : public core::ByteSink {
public:
    bool Write(std::uint64_t offset, std::span<const std::uint8_t> bytes) override {
        if (offset + bytes.size() > bytes_.size()) {
            bytes_.resize(static_cast<size_t>(offset + bytes.size()));
        }
        std::ranges::copy(bytes, bytes_.begin() + static_cast<std::ptrdiff_t>(offset));
        return true;
    }

    Bytes& bytes() { return bytes_; }

private:
    Bytes bytes_;
};

inline Bytes BytesOf(std::string_view text) {
    return Bytes(text.begin(), text.end());
}

// With the signature of UTF-16 LE, as the program writes its text files.
inline Bytes BytesOf(std::wstring_view text) {
    Bytes bytes{0xFF, 0xFE};
    const auto* begin = reinterpret_cast<const std::uint8_t*>(text.data());
    bytes.insert(bytes.end(), begin, begin + text.size() * sizeof(wchar_t));
    return bytes;
}

// The inputs that a target starts from, besides those that tools/fuzz.ps1 adds. If the
// environment names a folder in POLARPINS_FUZZ_SEEDS, they are written there and the program
// ends: call this from LLVMFuzzerInitialize.
inline void WriteSeedsIfAsked(const std::vector<Bytes>& seeds) {
    wchar_t folder[MAX_PATH]{};
    if (GetEnvironmentVariableW(L"POLARPINS_FUZZ_SEEDS", folder, MAX_PATH) == 0) {
        return;
    }
    std::filesystem::create_directories(folder);
    for (size_t i = 0; i < seeds.size(); ++i) {
        std::ofstream file(std::filesystem::path(folder) / ("seed-" + std::to_string(i)),
                           std::ios::binary);
        file.write(reinterpret_cast<const char*>(seeds[i].data()),
                   static_cast<std::streamsize>(seeds[i].size()));
    }
    std::exit(0);
}

}  // namespace polarpins::fuzz
