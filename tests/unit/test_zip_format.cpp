// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include <algorithm>
#include <cstdint>
#include <span>
#include <string>
#include <vector>

#include "core/crc32.hpp"
#include "core/inflate.hpp"
#include "core/zip_format.hpp"
#include "packed_data.hpp"
#include "test_framework.hpp"

using namespace polarpins::core;
using namespace polarpins::test;

namespace {

// An archive in memory.
struct Memory final : ByteSource, ByteSink {
    Bytes bytes;
    std::uint64_t writeLimit = UINT64_MAX;  // writing past it fails, as on a full disk

    std::uint64_t size() const override { return bytes.size(); }
    bool Read(std::uint64_t offset, std::span<std::uint8_t> target) override {
        if (offset > bytes.size() || target.size() > bytes.size() - offset) {
            return false;
        }
        std::copy_n(bytes.begin() + static_cast<std::ptrdiff_t>(offset), target.size(),
                    target.begin());
        return true;
    }
    bool Write(std::uint64_t offset, std::span<const std::uint8_t> source) override {
        const size_t end = static_cast<size_t>(offset) + source.size();
        if (end > writeLimit) {
            return false;
        }
        bytes.resize(std::max(bytes.size(), end));
        std::ranges::copy(source, bytes.begin() + static_cast<std::ptrdiff_t>(offset));
        return true;
    }
};

// The end of an archive that is too large to make.
struct HugeEnd final : ByteSource {
    std::uint64_t start = 0;
    Bytes bytes;

    std::uint64_t size() const override { return start + bytes.size(); }
    bool Read(std::uint64_t offset, std::span<std::uint8_t> target) override {
        // Everything before the end is zeros.
        for (std::uint8_t& byte : target) {
            byte = offset < start ? std::uint8_t{0} : bytes[static_cast<size_t>(offset - start)];
            ++offset;
        }
        return true;
    }
};

void Add(ZipWriter& zip, const std::string& name, const Bytes& data) {
    CHECK(zip.BeginEntry(name, {0x5D7E, 0x7000}));
    CHECK(zip.Append(data));
    CHECK(zip.EndEntry());
}

Memory TwoEntries() {
    Memory memory;
    ZipWriter zip(memory);
    Add(zip, "photos.ini", DynamicText());
    Add(zip, "images/00001.jpg", FarWords());
    CHECK(zip.Finish());
    CHECK(zip.size() == memory.bytes.size());
    return memory;
}

Inflated Unpack(ByteSource& source, const ZipEntry& entry) {
    Inflated result;
    result.status = UnpackZipEntry(source, entry, [&result](std::span<const std::uint8_t> bytes) {
        result.data.insert(result.data.end(), bytes.begin(), bytes.end());
        return true;
    });
    return result;
}

// An entry packed with Deflate, which the program reads but never writes.
Memory Deflated(std::span<const std::uint8_t> packed, const Bytes& data) {
    Memory memory;
    ZipWriter zip(memory);
    Add(zip, "a.txt", Bytes(packed.begin(), packed.end()));
    ZipEntry entry;
    entry.name = "a.txt";
    entry.method = 8;
    entry.crc = Crc32(data);
    entry.packedSize = packed.size();
    entry.size = data.size();
    CHECK(memory.Write(zip.size(), ZipDirectory(std::vector{entry}, zip.size())));
    return memory;
}

}  // namespace

TEST(ZipGivesBackWhatWasWritten) {
    Memory memory = TwoEntries();
    const auto entries = ReadZipDirectory(memory);
    CHECK(entries && entries->size() == 2);
    if (!entries || entries->size() != 2) {
        return;
    }
    const ZipEntry& photos = entries->front();
    CHECK(photos.name == "photos.ini" && !photos.utf8Name && !photos.encrypted);
    CHECK(photos.method == 0 && photos.offset == 0);
    CHECK(photos.size == DynamicText().size() && photos.packedSize == photos.size);
    CHECK(photos.crc == 0x48016E70);
    CHECK(photos.time.date == 0x5D7E && photos.time.time == 0x7000);
    CHECK(Unpack(memory, photos).status == UnpackStatus::Ok);
    CHECK(Unpack(memory, photos).data == DynamicText());
    CHECK(entries->back().name == "images/00001.jpg");
    CHECK(Unpack(memory, entries->back()).data == FarWords());
}

TEST(ZipMarksNamesInUtf8) {
    Memory memory;
    ZipWriter zip(memory);
    Add(zip, "languages/\xC3\xA9.ini", {});
    CHECK(zip.Finish());
    const auto entries = ReadZipDirectory(memory);
    CHECK(entries && entries->size() == 1 && entries->front().utf8Name);
    CHECK(entries && Unpack(memory, entries->front()).status == UnpackStatus::Ok);
}

TEST(ZipWithoutEntriesIsAnArchive) {
    Memory memory;
    ZipWriter zip(memory);
    CHECK(zip.Finish());
    CHECK(memory.bytes.size() == 22);
    const auto entries = ReadZipDirectory(memory);
    CHECK(entries && entries->empty());
}

TEST(DroppedZipEntryLeavesNoTrace) {
    Memory memory;
    ZipWriter zip(memory);
    Add(zip, "first", ToBytes("1"));
    CHECK(zip.BeginEntry("dropped", {}));
    CHECK(zip.Append(FarWords()));
    zip.DropEntry();
    Add(zip, "last", ToBytes("2"));
    CHECK(zip.Finish());
    CHECK(zip.size() < memory.bytes.size());
    memory.bytes.resize(static_cast<size_t>(zip.size()));

    const auto entries = ReadZipDirectory(memory);
    CHECK(entries && entries->size() == 2);
    if (entries && entries->size() == 2) {
        CHECK(Unpack(memory, entries->front()).data == ToBytes("1"));
        CHECK(entries->back().name == "last");
        CHECK(Unpack(memory, entries->back()).data == ToBytes("2"));
        CHECK(Unpack(memory, entries->back()).status == UnpackStatus::Ok);
    }
}

TEST(ZipWriterReportsAFullDisk) {
    const size_t full = TwoEntries().bytes.size();
    for (const std::uint64_t limit : {size_t{10}, size_t{100}, size_t{5000}, full - 1}) {
        Memory memory;
        memory.writeLimit = limit;
        ZipWriter zip(memory);
        const bool written = zip.BeginEntry("photos.ini", {}) && zip.Append(DynamicText()) &&
                             zip.EndEntry() && zip.BeginEntry("images/00001.jpg", {}) &&
                             zip.Append(FarWords()) && zip.EndEntry() && zip.Finish();
        CHECK(!written);
    }
}

TEST(ZipReadsDeflatedEntries) {
    Memory memory = Deflated(kDynamicBlocks, DynamicText());
    const auto entries = ReadZipDirectory(memory);
    CHECK(entries && entries->size() == 1);
    if (entries && entries->size() == 1) {
        const Inflated unpacked = Unpack(memory, entries->front());
        CHECK(unpacked.status == UnpackStatus::Ok);
        CHECK(unpacked.data == DynamicText());
    }
}

TEST(ZipFindsDamagedEntries) {
    Memory memory = TwoEntries();
    const auto entries = ReadZipDirectory(memory);
    CHECK(entries && entries->size() == 2);
    if (!entries || entries->size() != 2) {
        return;
    }
    const ZipEntry entry = entries->front();

    Memory changed = memory;
    changed.bytes[100] ^= 1;  // within the data
    CHECK(Unpack(changed, entry).status == UnpackStatus::Damaged);
    CHECK(Unpack(changed, entries->back()).status == UnpackStatus::Ok);
    changed = memory;
    changed.bytes[0] = 'X';  // the header before the data
    CHECK(Unpack(changed, entry).status == UnpackStatus::Damaged);
    changed.bytes.resize(1000);
    CHECK(Unpack(changed, entries->back()).status == UnpackStatus::Damaged);

    ZipEntry other = entry;
    other.encrypted = true;
    CHECK(Unpack(memory, other).status == UnpackStatus::Damaged);
    other = entry;
    other.method = 12;
    CHECK(Unpack(memory, other).status == UnpackStatus::Damaged);
    other = entry;
    other.offset = UINT64_MAX - 5;
    CHECK(Unpack(memory, other).status == UnpackStatus::Damaged);
    other = entry;
    other.packedSize = UINT64_MAX - 5;
    CHECK(Unpack(memory, other).status == UnpackStatus::Damaged);
}

TEST(ZipNeverGivesMoreThanTheEntryHas) {
    // It says it has 1000 bytes, and 100000 would come out of it.
    Memory memory = Deflated(kFarMatches, Bytes(1000));
    const auto entries = ReadZipDirectory(memory);
    CHECK(entries && entries->size() == 1);
    if (entries && entries->size() == 1) {
        const Inflated unpacked = Unpack(memory, entries->front());
        CHECK(unpacked.status == UnpackStatus::Damaged);
        CHECK(unpacked.data.size() <= 1000);
    }
}

TEST(ZipStopsWhenAsked) {
    Memory memory = TwoEntries();
    const auto entries = ReadZipDirectory(memory);
    CHECK(entries && entries->size() == 2);
    if (entries && entries->size() == 2) {
        const auto stop = [](std::span<const std::uint8_t>) { return false; };
        CHECK(UnpackZipEntry(memory, entries->back(), stop) == UnpackStatus::Stopped);
    }
}

TEST(OtherFilesAreNoZipArchives) {
    Memory memory;
    CHECK(!ReadZipDirectory(memory));
    memory.bytes = FarWords();
    CHECK(!ReadZipDirectory(memory));

    const Memory archive = TwoEntries();
    for (size_t size = 0; size < archive.bytes.size(); size += 97) {
        memory.bytes.assign(archive.bytes.begin(),
                            archive.bytes.begin() + static_cast<std::ptrdiff_t>(size));
        CHECK(!ReadZipDirectory(memory));
    }
    // Damage in the list of entries or after it. Reading it never fails badly,
    // whatever it finds.
    const size_t listStart = archive.bytes.size() - 22 - (46 + 10) - (46 + 16);
    for (size_t at = listStart; at < archive.bytes.size(); ++at) {
        for (const int value : {0x00, 0x7F, 0xFF}) {
            memory.bytes = archive.bytes;
            memory.bytes[at] = static_cast<std::uint8_t>(value);
            if (const auto entries = ReadZipDirectory(memory)) {
                for (const ZipEntry& entry : *entries) {
                    Unpack(memory, entry);
                }
            }
        }
    }
}

TEST(ZipArchiveMayHaveAComment) {
    Memory memory = TwoEntries();
    const std::string comment = "PK\x05\x06 is how the last record of an archive begins";
    memory.bytes[memory.bytes.size() - 2] = static_cast<std::uint8_t>(comment.size());
    memory.bytes.insert(memory.bytes.end(), comment.begin(), comment.end());
    const auto entries = ReadZipDirectory(memory);
    CHECK(entries && entries->size() == 2);
}

// The list of entries ends just before its last record, here with a name. Its last 20 bytes may
// look like the pointer to the record of a large archive, as they did when fuzzed, or so may an
// extra field that another program wrote. The last record is enough without it.
TEST(ZipNameMayEndLikeThePointerToALargeArchive) {
    Memory memory;
    ZipWriter zip(memory);
    std::string name = "languages/";
    name += std::string{'P', 'K', 6, 7};
    name += std::string(16, '7');
    Add(zip, name, ToBytes("text"));
    CHECK(zip.Finish());
    const auto entries = ReadZipDirectory(memory);
    CHECK(entries && entries->size() == 1);
    if (entries && entries->size() == 1) {
        CHECK(entries->front().name == name);
        CHECK(Unpack(memory, entries->front()).data == ToBytes("text"));
    }
}

// But a last record that sends the reader to the record of a large archive needs it.
TEST(ZipArchiveThatNeedsTheRecordOfALargeArchiveFailsWithoutIt) {
    std::vector<ZipEntry> entries(70000);
    Memory memory;
    memory.bytes = ZipDirectory(entries, 0);
    CHECK(ReadZipDirectory(memory));
    // The record of the large archive begins 56 + 20 + 22 bytes before the end.
    memory.bytes[memory.bytes.size() - 98] ^= 0xFF;
    CHECK(!ReadZipDirectory(memory));
}

TEST(ZipArchiveMayBeLargerThanFourGigabytes) {
    constexpr std::uint64_t kGigabyte = 1024 * 1024 * 1024;
    std::vector<ZipEntry> entries(3);
    entries[0].name = "small";
    entries[0].size = entries[0].packedSize = 5;
    entries[1].name = "far";
    entries[1].size = entries[1].packedSize = 7;
    entries[1].offset = 6 * kGigabyte;
    entries[2].name = "large";
    entries[2].size = 9 * kGigabyte;
    entries[2].packedSize = 8 * kGigabyte;
    entries[2].offset = 7 * kGigabyte;

    HugeEnd archive;
    archive.start = 15 * kGigabyte;
    archive.bytes = ZipDirectory(entries, archive.start);
    const auto read = ReadZipDirectory(archive);
    CHECK(read && read->size() == 3);
    if (read && read->size() == 3) {
        for (size_t i = 0; i < 3; ++i) {
            CHECK((*read)[i].name == entries[i].name);
            CHECK((*read)[i].size == entries[i].size);
            CHECK((*read)[i].packedSize == entries[i].packedSize);
            CHECK((*read)[i].offset == entries[i].offset);
        }
    }
}

TEST(ZipArchiveMayHaveMoreThan65535Entries) {
    std::vector<ZipEntry> entries(70000);
    for (size_t i = 0; i < entries.size(); ++i) {
        entries[i].name = std::to_string(i);
    }
    Memory memory;
    memory.bytes = ZipDirectory(entries, 0);
    const auto read = ReadZipDirectory(memory);
    CHECK(read && read->size() == entries.size() && read->back().name == "69999");
}
