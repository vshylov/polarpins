// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include "core/zip_format.hpp"

#include <algorithm>
#include <cstddef>
#include <string_view>
#include <utility>

#include "core/crc32.hpp"

namespace polarpins::core {
namespace {

constexpr std::uint32_t kEntrySignature = 0x04034B50;
constexpr std::uint32_t kListedSignature = 0x02014B50;
constexpr std::uint32_t kEndSignature = 0x06054B50;
constexpr std::uint32_t kEnd64Signature = 0x06064B50;
constexpr std::uint32_t kEnd64LocatorSignature = 0x07064B50;

constexpr size_t kEntryHeaderSize = 30;
constexpr size_t kListedHeaderSize = 46;
constexpr size_t kEndSize = 22;
constexpr size_t kEnd64Size = 56;
constexpr size_t kEnd64LocatorSize = 20;
constexpr size_t kMaxCommentSize = 0xFFFF;
constexpr std::uint64_t kMaxDirectorySize = 256 * 1024 * 1024;
constexpr size_t kReadSize = 256 * 1024;

constexpr std::uint16_t kStored = 0;
constexpr std::uint16_t kDeflated = 8;
constexpr std::uint16_t kEncryptedFlag = 0x0001;
constexpr std::uint16_t kUtf8Flag = 0x0800;
constexpr std::uint16_t kZip64Field = 0x0001;

// The version of the format that a reader has to know.
constexpr std::uint16_t kVersion = 20;
constexpr std::uint16_t kVersion64 = 45;

// A number that does not fit its field is all ones there, and its real value
// stands in a wider field elsewhere.
constexpr std::uint16_t kSeeElsewhere16 = 0xFFFF;
constexpr std::uint32_t kSeeElsewhere32 = 0xFFFFFFFF;

// Numbers in a zip archive are little-endian.
class FieldWriter {
public:
    void Put16(std::uint64_t value) { Put(value, 2); }
    void Put32(std::uint64_t value) { Put(value, 4); }
    void Put64(std::uint64_t value) { Put(value, 8); }
    void PutText(std::string_view text) { bytes_.insert(bytes_.end(), text.begin(), text.end()); }
    void PutFields(const FieldWriter& other) {
        bytes_.insert(bytes_.end(), other.bytes_.begin(), other.bytes_.end());
    }

    size_t size() const { return bytes_.size(); }
    std::vector<std::uint8_t> Take() { return std::move(bytes_); }

private:
    void Put(std::uint64_t value, int count) {
        for (int i = 0; i < count; ++i) {
            bytes_.push_back(static_cast<std::uint8_t>(value >> (8 * i)));
        }
    }

    std::vector<std::uint8_t> bytes_;
};

// Reading past the end fails and gives zeros.
class FieldReader {
public:
    explicit FieldReader(std::span<const std::uint8_t> bytes) : bytes_(bytes) {}

    std::uint16_t Get16() { return static_cast<std::uint16_t>(Get(2)); }
    std::uint32_t Get32() { return static_cast<std::uint32_t>(Get(4)); }
    std::uint64_t Get64() { return Get(8); }

    std::span<const std::uint8_t> GetBytes(size_t count) {
        if (count > bytes_.size() - position_) {
            ok_ = false;
            position_ = bytes_.size();
            return {};
        }
        position_ += count;
        return bytes_.subspan(position_ - count, count);
    }
    void Skip(size_t count) { GetBytes(count); }

    bool ok() const { return ok_; }
    size_t left() const { return bytes_.size() - position_; }

private:
    std::uint64_t Get(size_t count) {
        std::uint64_t value = 0;
        int shift = 0;
        for (const std::uint8_t byte : GetBytes(count)) {
            value |= static_cast<std::uint64_t>(byte) << shift;
            shift += 8;
        }
        return value;
    }

    std::span<const std::uint8_t> bytes_;
    size_t position_ = 0;
    bool ok_ = true;
};

std::uint16_t FlagsOf(const ZipEntry& entry) {
    return static_cast<std::uint16_t>((entry.utf8Name ? kUtf8Flag : 0) |
                                      (entry.encrypted ? kEncryptedFlag : 0));
}

// The header before the data. Its length does not depend on the sizes, so it
// can be written again once they are known.
std::vector<std::uint8_t> EntryHeader(const ZipEntry& entry) {
    FieldWriter fields;
    fields.Put32(kEntrySignature);
    fields.Put16(kVersion);
    fields.Put16(FlagsOf(entry));
    fields.Put16(entry.method);
    fields.Put16(entry.time.time);
    fields.Put16(entry.time.date);
    fields.Put32(entry.crc);
    fields.Put32(entry.packedSize);
    fields.Put32(entry.size);
    fields.Put16(entry.name.size());
    fields.Put16(0);  // extra fields
    fields.PutText(entry.name);
    return fields.Take();
}

void PutListedHeader(FieldWriter& fields, const ZipEntry& entry) {
    FieldWriter extra;
    const auto fitted = [&extra](std::uint64_t value) -> std::uint64_t {
        if (value < kSeeElsewhere32) {
            return value;
        }
        extra.Put64(value);
        return kSeeElsewhere32;
    };
    // The extra field has the numbers that do not fit in this very order.
    const std::uint64_t size = fitted(entry.size);
    const std::uint64_t packedSize = fitted(entry.packedSize);
    const std::uint64_t offset = fitted(entry.offset);
    const size_t extraSize = extra.size() == 0 ? 0 : extra.size() + 4;
    const std::uint16_t version = extraSize == 0 ? kVersion : kVersion64;

    fields.Put32(kListedSignature);
    fields.Put16(version);  // the version it was made by, on a FAT file system
    fields.Put16(version);
    fields.Put16(FlagsOf(entry));
    fields.Put16(entry.method);
    fields.Put16(entry.time.time);
    fields.Put16(entry.time.date);
    fields.Put32(entry.crc);
    fields.Put32(packedSize);
    fields.Put32(size);
    fields.Put16(entry.name.size());
    fields.Put16(extraSize);
    fields.Put16(0);  // comment
    fields.Put16(0);  // disk
    fields.Put16(0);  // internal attributes
    fields.Put32(0);  // external attributes
    fields.Put32(offset);
    fields.PutText(entry.name);
    if (extraSize != 0) {
        fields.Put16(kZip64Field);
        fields.Put16(extra.size());
        fields.PutFields(extra);
    }
}

// Takes the numbers that did not fit the header from its extra fields.
bool ReadWideNumbers(std::span<const std::uint8_t> extraFields, ZipEntry& entry) {
    FieldReader extra(extraFields);
    while (extra.left() >= 4) {
        const std::uint16_t id = extra.Get16();
        const std::span<const std::uint8_t> data = extra.GetBytes(extra.Get16());
        if (id == kZip64Field) {
            FieldReader numbers(data);
            for (std::uint64_t* number : {&entry.size, &entry.packedSize, &entry.offset}) {
                if (*number == kSeeElsewhere32) {
                    *number = numbers.Get64();
                }
            }
            return extra.ok() && numbers.ok();
        }
    }
    // Without the field the numbers mean what they say.
    return true;
}

std::optional<ZipEntry> ReadListedHeader(FieldReader& fields) {
    ZipEntry entry;
    if (fields.Get32() != kListedSignature) {
        return std::nullopt;
    }
    fields.Skip(4);  // versions
    const std::uint16_t flags = fields.Get16();
    entry.utf8Name = (flags & kUtf8Flag) != 0;
    entry.encrypted = (flags & kEncryptedFlag) != 0;
    entry.method = fields.Get16();
    entry.time.time = fields.Get16();
    entry.time.date = fields.Get16();
    entry.crc = fields.Get32();
    entry.packedSize = fields.Get32();
    entry.size = fields.Get32();
    const size_t nameSize = fields.Get16();
    const size_t extraSize = fields.Get16();
    const size_t commentSize = fields.Get16();
    fields.Skip(8);  // disk and attributes
    entry.offset = fields.Get32();
    const std::span<const std::uint8_t> name = fields.GetBytes(nameSize);
    entry.name.assign(name.begin(), name.end());
    const bool numbersRead = ReadWideNumbers(fields.GetBytes(extraSize), entry);
    fields.Skip(commentSize);
    return numbersRead && fields.ok() ? std::optional(std::move(entry)) : std::nullopt;
}

bool Fits(std::uint64_t offset, std::uint64_t size, std::uint64_t total) {
    return offset <= total && size <= total - offset;
}

struct DirectoryPlace {
    std::uint64_t count = 0;
    std::uint64_t size = 0;
    std::uint64_t offset = 0;
};

// Where the list is, as the record of a large archive at this offset gives it, if it is there.
std::optional<DirectoryPlace> ReadEnd64(ByteSource& source, std::uint64_t offset) {
    std::vector<std::uint8_t> record(kEnd64Size);
    if (!Fits(offset, kEnd64Size, source.size()) || !source.Read(offset, record)) {
        return std::nullopt;
    }
    FieldReader end64(record);
    if (end64.Get32() != kEnd64Signature) {
        return std::nullopt;
    }
    end64.Skip(28);  // size, versions, disks, the number of entries on this disk
    DirectoryPlace place;
    place.count = end64.Get64();
    place.size = end64.Get64();
    place.offset = end64.Get64();
    return place;
}

// Where the list is, as the last record gives it, or the record of a large archive that the bytes
// before the last record point to.
std::optional<DirectoryPlace> PlaceOfList(ByteSource& source, std::span<const std::uint8_t> before,
                                          const DirectoryPlace& place, std::uint16_t disk) {
    if (before.size() >= kEnd64LocatorSize) {
        FieldReader locator(before.last(kEnd64LocatorSize));
        if (locator.Get32() == kEnd64LocatorSignature) {
            locator.Skip(4);  // disk
            if (std::optional<DirectoryPlace> large = ReadEnd64(source, locator.Get64())) {
                return large;
            }
            // Bytes that only look like the locator, such as the end of the last name in the
            // list. Without the record of a large archive, the last one must hold every value.
            if (place.count == kSeeElsewhere16 || place.size == kSeeElsewhere32 ||
                place.offset == kSeeElsewhere32) {
                return std::nullopt;
            }
        }
    }
    // An archive in several parts ends with its last one.
    return disk == 0 || disk == kSeeElsewhere16 ? std::optional(place) : std::nullopt;
}

// The record that says where the list of entries is comes last, and only a
// comment may follow it.
std::optional<DirectoryPlace> FindDirectory(ByteSource& source) {
    const std::uint64_t total = source.size();
    if (total < kEndSize) {
        return std::nullopt;
    }
    std::vector<std::uint8_t> tail(static_cast<size_t>(
        std::min<std::uint64_t>(total, kEnd64LocatorSize + kEndSize + kMaxCommentSize)));
    const std::uint64_t tailOffset = total - tail.size();
    if (!source.Read(tailOffset, tail)) {
        return std::nullopt;
    }
    const std::span<const std::uint8_t> bytes(tail);
    for (size_t at = tail.size() - kEndSize + 1; at-- > 0;) {
        FieldReader end(bytes.subspan(at));
        if (end.Get32() != kEndSignature) {
            continue;
        }
        const std::uint16_t disk = end.Get16();
        end.Skip(4);  // the disk of the list, the number of entries on this disk
        DirectoryPlace place;
        place.count = end.Get16();
        place.size = end.Get32();
        place.offset = end.Get32();
        if (end.Get16() > end.left()) {
            continue;  // the comment would not fit, so this is not the record
        }
        return PlaceOfList(source, bytes.first(at), place, disk);
    }
    return std::nullopt;
}

}  // namespace

bool ZipWriter::Write(std::span<const std::uint8_t> bytes) {
    if (!sink_.Write(position_, bytes)) {
        return false;
    }
    position_ += bytes.size();
    return true;
}

bool ZipWriter::BeginEntry(std::string name, ZipTime time) {
    current_ = {};
    current_.name = std::move(name);
    current_.utf8Name = std::ranges::any_of(
        current_.name, [](char c) { return static_cast<unsigned char>(c) > 0x7F; });
    current_.method = kStored;
    current_.time = time;
    current_.offset = position_;
    return current_.name.size() <= 0xFFFF && Write(EntryHeader(current_));
}

bool ZipWriter::Append(std::span<const std::uint8_t> bytes) {
    if (bytes.size() > kMaxZipEntrySize - current_.size || !Write(bytes)) {
        return false;
    }
    current_.crc = Crc32(bytes, current_.crc);
    current_.size += bytes.size();
    return true;
}

bool ZipWriter::EndEntry() {
    current_.packedSize = current_.size;
    if (!sink_.Write(current_.offset, EntryHeader(current_))) {
        return false;
    }
    entries_.push_back(std::move(current_));
    current_ = {};
    return true;
}

void ZipWriter::DropEntry() {
    position_ = current_.offset;
    current_ = {};
}

bool ZipWriter::Finish() {
    return Write(ZipDirectory(entries_, position_));
}

std::vector<std::uint8_t> ZipDirectory(std::span<const ZipEntry> entries, std::uint64_t offset) {
    FieldWriter fields;
    for (const ZipEntry& entry : entries) {
        PutListedHeader(fields, entry);
    }
    const std::uint64_t size = fields.size();
    const std::uint64_t count = entries.size();
    if (count >= kSeeElsewhere16 || size >= kSeeElsewhere32 || offset >= kSeeElsewhere32) {
        fields.Put32(kEnd64Signature);
        fields.Put64(kEnd64Size - 12);  // of the rest of the record
        fields.Put16(kVersion64);
        fields.Put16(kVersion64);
        fields.Put32(0);  // disk
        fields.Put32(0);  // the disk of the list
        fields.Put64(count);
        fields.Put64(count);
        fields.Put64(size);
        fields.Put64(offset);

        fields.Put32(kEnd64LocatorSignature);
        fields.Put32(0);  // the disk of the record above
        fields.Put64(offset + size);
        fields.Put32(1);  // disks
    }
    fields.Put32(kEndSignature);
    fields.Put16(0);  // disk
    fields.Put16(0);  // the disk of the list
    fields.Put16(std::min<std::uint64_t>(count, kSeeElsewhere16));
    fields.Put16(std::min<std::uint64_t>(count, kSeeElsewhere16));
    fields.Put32(std::min<std::uint64_t>(size, kSeeElsewhere32));
    fields.Put32(std::min<std::uint64_t>(offset, kSeeElsewhere32));
    fields.Put16(0);  // comment
    return fields.Take();
}

std::optional<std::vector<ZipEntry>> ReadZipDirectory(ByteSource& source) {
    const std::optional<DirectoryPlace> place = FindDirectory(source);
    if (!place || place->size > kMaxDirectorySize ||
        !Fits(place->offset, place->size, source.size()) ||
        place->count > place->size / kListedHeaderSize) {
        return std::nullopt;
    }
    std::vector<std::uint8_t> bytes(static_cast<size_t>(place->size));
    if (!source.Read(place->offset, bytes)) {
        return std::nullopt;
    }
    FieldReader fields(bytes);
    std::vector<ZipEntry> entries;
    entries.reserve(static_cast<size_t>(place->count));
    for (std::uint64_t i = 0; i < place->count; ++i) {
        std::optional<ZipEntry> entry = ReadListedHeader(fields);
        if (!entry) {
            return std::nullopt;
        }
        entries.push_back(std::move(*entry));
    }
    return entries;
}

UnpackStatus UnpackZipEntry(ByteSource& source, const ZipEntry& entry,
                            const ByteReceiver& receive) {
    std::vector<std::uint8_t> header(kEntryHeaderSize);
    if (entry.encrypted || (entry.method != kStored && entry.method != kDeflated) ||
        !Fits(entry.offset, header.size(), source.size()) || !source.Read(entry.offset, header)) {
        return UnpackStatus::Damaged;
    }
    FieldReader fields(header);
    if (fields.Get32() != kEntrySignature) {
        return UnpackStatus::Damaged;
    }
    fields.Skip(22);  // the same as in the list, or zeros when the sizes follow the data
    const std::uint64_t nameSize = fields.Get16();
    const std::uint64_t extraSize = fields.Get16();
    std::uint64_t offset = entry.offset + header.size() + nameSize + extraSize;
    if (!Fits(offset, entry.packedSize, source.size())) {
        return UnpackStatus::Damaged;
    }

    std::vector<std::uint8_t> buffer(
        static_cast<size_t>(std::min<std::uint64_t>(entry.packedSize, kReadSize)));
    std::uint64_t left = entry.packedSize;
    bool readFailed = false;
    const PackedBytes nextBytes = [&buffer, &left, &source, &offset,
                                   &readFailed]() -> std::span<const std::uint8_t> {
        const std::span<std::uint8_t> piece = std::span(buffer).first(
            static_cast<size_t>(std::min<std::uint64_t>(left, buffer.size())));
        if (piece.empty() || !source.Read(offset, piece)) {
            readFailed = !piece.empty();
            return {};
        }
        offset += piece.size();
        left -= piece.size();
        return piece;
    };

    std::uint32_t crc = 0;
    std::uint64_t size = 0;
    bool tooLong = false;
    const ByteReceiver check = [&entry, &size, &tooLong, &crc,
                                &receive](std::span<const std::uint8_t> bytes) {
        if (bytes.size() > entry.size - size) {
            tooLong = true;  // it must not fill the disk
            return false;
        }
        crc = Crc32(bytes, crc);
        size += bytes.size();
        return receive(bytes);
    };

    UnpackStatus status = UnpackStatus::Ok;
    if (entry.method == kDeflated) {
        status = Inflate(nextBytes, check);
    } else {
        for (auto bytes = nextBytes(); !bytes.empty(); bytes = nextBytes()) {
            if (!check(bytes)) {
                status = UnpackStatus::Stopped;
                break;
            }
        }
    }
    if (status == UnpackStatus::Stopped && !tooLong) {
        return status;
    }
    return status == UnpackStatus::Ok && !readFailed && size == entry.size && crc == entry.crc
               ? UnpackStatus::Ok
               : UnpackStatus::Damaged;
}

}  // namespace polarpins::core
