// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

// A backup, read as the program reads one: the list of the entries, the folder of the profile in
// it, and every entry unpacked. An entry that unpacks without complaint has the size and the
// checksum that the list gives it.

#include <cstddef>
#include <cstdint>
#include <initializer_list>
#include <optional>
#include <span>
#include <string>
#include <utility>
#include <vector>

#include "core/crc32.hpp"
#include "core/profile_backup.hpp"
#include "core/profile_format.hpp"
#include "core/zip_format.hpp"
#include "fuzz_support.hpp"

using namespace polarpins;
using fuzz::Bytes;

namespace {

// The program reads no text larger than this from a backup, and copies pictures to a file.
constexpr std::uint64_t kMaxOutput = 4 * 1024 * 1024;
constexpr size_t kMaxEntries = 64;

// The program reads names in UTF-8 or in the OEM code page. Any widening will do here.
std::wstring Widened(const std::string& name) {
    return std::wstring(name.begin(), name.end());
}

Bytes Archive(std::initializer_list<std::pair<std::string, Bytes>> entries) {
    fuzz::MemorySink sink;
    core::ZipWriter zip(sink);
    for (const auto& [name, data] : entries) {
        zip.BeginEntry(name, {});
        zip.Append(data);
        zip.EndEntry();
    }
    zip.Finish();
    sink.bytes().resize(static_cast<size_t>(zip.size()));
    return sink.bytes();
}

}  // namespace

extern "C" int LLVMFuzzerInitialize(int*, char***) {
    // tools/fuzz.ps1 adds archives with packed entries, which this writer does not make.
    core::PhotoRecord record;
    record.id = 1;
    record.pictureFile = L"00001.jpg";
    const std::wstring photos = core::WritePhotoRecords(std::span(&record, 1)).Serialize();
    const std::wstring options = core::WriteOptions({}).Serialize();
    fuzz::WriteSeedsIfAsked({
        Archive({{"Polar Pins/photos.ini", fuzz::BytesOf(photos)},
                 {"Polar Pins/options.ini", fuzz::BytesOf(options)},
                 {"Polar Pins/images/00001.jpg", fuzz::BytesOf("not a picture")}}),
        Archive({{"photos.ini", fuzz::BytesOf(photos)}}),
        Archive({}),
    });
    return 0;
}

extern "C" int LLVMFuzzerTestOneInput(const std::uint8_t* data, size_t size) {
    fuzz::MemorySource source(std::span(data, size));
    const std::optional<std::vector<core::ZipEntry>> entries = core::ReadZipDirectory(source);
    if (!entries) {
        return 0;
    }
    std::vector<std::wstring> names;
    for (const core::ZipEntry& entry : *entries) {
        names.push_back(core::BackupLookupName(Widened(entry.name)));
        core::IsPlainFileName(names.back());
    }
    core::FindBackupFolder(names);

    for (size_t i = 0; i < entries->size() && i < kMaxEntries; ++i) {
        const core::ZipEntry& entry = (*entries)[i];
        std::uint64_t unpacked = 0;
        std::uint32_t crc = 0;
        const core::UnpackStatus status =
            core::UnpackZipEntry(source, entry, [&](std::span<const std::uint8_t> bytes) {
                unpacked += bytes.size();
                crc = core::Crc32(bytes, crc);
                return unpacked <= kMaxOutput;
            });
        if (status == core::UnpackStatus::Ok && (unpacked != entry.size || crc != entry.crc)) {
            fuzz::Fail("an entry that unpacks has the size and checksum of the list");
        }
    }
    return 0;
}
