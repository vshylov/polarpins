// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

// A backup written as the program writes one, and read back: every entry that was kept is there,
// with its name and its bytes, and no entry that was dropped. The input describes the entries,
// each as a byte of flags, the length of the name, the name, two bytes of the length of the data,
// and the data. A flag of 1 drops the entry, as when a picture could not be read.

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <span>
#include <string>
#include <utility>
#include <vector>

#include "core/zip_format.hpp"
#include "fuzz_support.hpp"

using namespace polarpins;
using fuzz::Bytes;

namespace {

struct Written {
    std::string name;
    Bytes data;
};

class Input {
public:
    explicit Input(std::span<const std::uint8_t> bytes) : bytes_(bytes) {}

    bool empty() const { return bytes_.empty(); }

    std::uint8_t Byte() {
        if (bytes_.empty()) {
            return 0;
        }
        const std::uint8_t byte = bytes_.front();
        bytes_ = bytes_.subspan(1);
        return byte;
    }

    std::span<const std::uint8_t> Take(size_t count) {
        const auto taken = bytes_.first(std::min(count, bytes_.size()));
        bytes_ = bytes_.subspan(taken.size());
        return taken;
    }

private:
    std::span<const std::uint8_t> bytes_;
};

Bytes Entry(std::uint8_t flags, const std::string& name, const std::string& data) {
    Bytes bytes{flags, static_cast<std::uint8_t>(name.size())};
    bytes.insert(bytes.end(), name.begin(), name.end());
    bytes.push_back(static_cast<std::uint8_t>(data.size()));
    bytes.push_back(static_cast<std::uint8_t>(data.size() >> 8));
    bytes.insert(bytes.end(), data.begin(), data.end());
    return bytes;
}

}  // namespace

extern "C" int LLVMFuzzerInitialize(int*, char***) {
    Bytes two = Entry(0, "Polar Pins/photos.ini", "[Format]\r\nVersion=2\r\n");
    const Bytes dropped = Entry(1, "Polar Pins/images/00002.jpg", "cut short");
    two.insert(two.end(), dropped.begin(), dropped.end());
    const Bytes last = Entry(0, "Polar Pins/images/00003.png", "\x89PNG");
    two.insert(two.end(), last.begin(), last.end());
    fuzz::WriteSeedsIfAsked({two, Entry(0, "", ""), Bytes{}});
    return 0;
}

extern "C" int LLVMFuzzerTestOneInput(const std::uint8_t* data, size_t size) {
    Input input(std::span(data, size));
    fuzz::MemorySink sink;
    core::ZipWriter zip(sink);
    std::vector<Written> kept;
    while (!input.empty()) {
        const bool drop = (input.Byte() & 1) != 0;
        const auto name = input.Take(input.Byte());
        const size_t length = input.Byte() | static_cast<size_t>(input.Byte()) << 8;
        const auto bytes = input.Take(length);
        Written entry{std::string(name.begin(), name.end()), Bytes(bytes.begin(), bytes.end())};
        if (!zip.BeginEntry(entry.name, {}) || !zip.Append(bytes)) {
            fuzz::Fail("a short entry can be written");
        }
        if (drop) {
            zip.DropEntry();
        } else if (zip.EndEntry()) {
            kept.push_back(std::move(entry));
        } else {
            fuzz::Fail("a short entry can be ended");
        }
    }
    if (!zip.Finish()) {
        fuzz::Fail("an archive can be finished");
    }
    // As the program does: a dropped entry may have left bytes after the end.
    sink.bytes().resize(static_cast<size_t>(zip.size()));

    fuzz::MemorySource source(sink.bytes());
    const std::optional<std::vector<core::ZipEntry>> entries = core::ReadZipDirectory(source);
    if (!entries || entries->size() != kept.size()) {
        fuzz::Fail("the archive lists every entry that was kept");
    }
    for (size_t i = 0; i < kept.size(); ++i) {
        Bytes unpacked;
        const core::UnpackStatus status =
            core::UnpackZipEntry(source, (*entries)[i], [&](std::span<const std::uint8_t> bytes) {
                unpacked.insert(unpacked.end(), bytes.begin(), bytes.end());
                return true;
            });
        if ((*entries)[i].name != kept[i].name || status != core::UnpackStatus::Ok ||
            unpacked != kept[i].data) {
            fuzz::Fail("an entry reads back as it was written");
        }
    }
    return 0;
}
