// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#pragma once

#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include <vector>

#include "core/inflate.hpp"

namespace polarpins::core {

// Zip archives, read and written through the two interfaces below, so nothing
// here touches a file. Archives of more than 4 GB or 65535 entries (Zip64) are
// supported, encrypted ones and those in several parts are not.

class ByteSource {
public:
    virtual std::uint64_t size() const = 0;
    // Fills all of the bytes, or fails.
    virtual bool Read(std::uint64_t offset, std::span<std::uint8_t> bytes) = 0;

protected:
    ~ByteSource() = default;
};

class ByteSink {
public:
    virtual bool Write(std::uint64_t offset, std::span<const std::uint8_t> bytes) = 0;

protected:
    ~ByteSink() = default;
};

// Local time in the form that MS-DOS and zip archives keep it in.
struct ZipTime {
    std::uint16_t date = 0x0021;  // 1 January 1980
    std::uint16_t time = 0;
};

struct ZipEntry {
    std::string name;       // as it is stored, with a slash between folders
    bool utf8Name = false;  // otherwise in the OEM code page
    bool encrypted = false;
    std::uint16_t method = 0;  // 0 is stored, 8 is Deflate
    ZipTime time;
    std::uint32_t crc = 0;
    std::uint64_t packedSize = 0;
    std::uint64_t size = 0;
    std::uint64_t offset = 0;  // of the header before the data
};

// The largest entry that a ZipWriter takes.
inline constexpr std::uint64_t kMaxZipEntrySize = 0xFFFFFFFE;

// Writes an archive. The entries are stored as they are, because pictures are
// compressed already. After a failure the archive is of no use.
class ZipWriter {
public:
    explicit ZipWriter(ByteSink& sink) : sink_(sink) {}

    // The name is in UTF-8.
    bool BeginEntry(std::string name, ZipTime time);
    bool Append(std::span<const std::uint8_t> bytes);
    bool EndEntry();

    // Instead of EndEntry: what comes next takes the place of this entry.
    void DropEntry();

    // Writes the list of the entries, which completes the archive.
    bool Finish();

    // Where the archive ends. A dropped entry may have left bytes after that,
    // and they have to be cut off.
    std::uint64_t size() const { return position_; }

private:
    bool Write(std::span<const std::uint8_t> bytes);

    ByteSink& sink_;
    std::vector<ZipEntry> entries_;
    ZipEntry current_;
    std::uint64_t position_ = 0;
};

// The list of the entries and the records after it, for an archive whose
// entries end at the offset.
std::vector<std::uint8_t> ZipDirectory(std::span<const ZipEntry> entries, std::uint64_t offset);

// The entries of the archive, or nothing if it is not one or its list is damaged.
std::optional<std::vector<ZipEntry>> ReadZipDirectory(ByteSource& source);

// Unpacks an entry piece by piece and checks it against its checksum. The last
// piece comes before the check, so nothing is certain until the result is Ok.
UnpackStatus UnpackZipEntry(ByteSource& source, const ZipEntry& entry, const ByteReceiver& receive);

}  // namespace polarpins::core
