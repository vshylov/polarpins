// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#pragma once

#include <windows.h>

#include <cstdint>
#include <filesystem>
#include <span>

#include "core/zip_format.hpp"
#include "win/handles.hpp"

namespace polarpins::win {

// A file that is read or written at any offset.
class RandomAccessFile final : public core::ByteSource, public core::ByteSink {
public:
    // The file cannot be written by others while it is open here.
    bool Open(const std::filesystem::path& path);
    // Makes a new file, also in place of an old one.
    bool Create(const std::filesystem::path& path);
    void Close() { file_.reset(); }

    std::uint64_t size() const override;
    bool Read(std::uint64_t offset, std::span<std::uint8_t> bytes) override;
    bool Write(std::uint64_t offset, std::span<const std::uint8_t> bytes) override;
    bool SetSize(std::uint64_t size);
    // Waits until everything written is on the disk.
    bool Flush();

    // When the file was changed last.
    core::ZipTime ModifiedAt() const;

    // The system's code for the last failure.
    DWORD error() const { return error_; }

private:
    bool Check(bool succeeded);

    UniqueHandle file_;
    DWORD error_ = ERROR_SUCCESS;
};

// The current time as a zip archive keeps it.
core::ZipTime ZipTimeNow();

}  // namespace polarpins::win
