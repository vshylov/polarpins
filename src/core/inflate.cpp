// Copyright (C) 2026 Vladimir Shylov
// SPDX-License-Identifier: GPL-3.0-only
// NOTICE.txt has the additional permission and terms under section 7.

#include "core/inflate.hpp"

#include <algorithm>
#include <array>
#include <cstddef>
#include <vector>

namespace polarpins::core {
namespace {

constexpr int kMaxCodeLength = 15;
constexpr int kEndOfBlock = 256;
constexpr size_t kWindowSize = 32768;  // the farthest a match may reach back
constexpr size_t kFixedLengthSymbols = 288;
constexpr size_t kMaxLengthSymbols = 286;
constexpr size_t kMaxDistanceSymbols = 30;
constexpr size_t kCodeLengthSymbols = 19;

// A match length or distance: its smallest value and how many further bits
// are added to it.
struct Range {
    std::uint16_t base;
    std::uint8_t extraBits;
};

constexpr std::array<Range, 29> kLengths{{
    {3, 0},  {4, 0},  {5, 0},  {6, 0},   {7, 0},   {8, 0},   {9, 0},   {10, 0},  {11, 1},  {13, 1},
    {15, 1}, {17, 1}, {19, 2}, {23, 2},  {27, 2},  {31, 2},  {35, 3},  {43, 3},  {51, 3},  {59, 3},
    {67, 4}, {83, 4}, {99, 4}, {115, 4}, {131, 5}, {163, 5}, {195, 5}, {227, 5}, {258, 0},
}};

constexpr std::array<Range, kMaxDistanceSymbols> kDistances{{
    {1, 0},     {2, 0},     {3, 0},     {4, 0},      {5, 1},      {7, 1},
    {9, 2},     {13, 2},    {17, 3},    {25, 3},     {33, 4},     {49, 4},
    {65, 5},    {97, 5},    {129, 6},   {193, 6},    {257, 7},    {385, 7},
    {513, 8},   {769, 8},   {1025, 9},  {1537, 9},   {2049, 10},  {3073, 10},
    {4097, 11}, {6145, 11}, {8193, 12}, {12289, 12}, {16385, 13}, {24577, 13},
}};

// The order in which a block gives the lengths of the codes for code lengths.
constexpr std::array<std::uint8_t, kCodeLengthSymbols> kCodeLengthOrder{
    16, 17, 18, 0, 8, 7, 9, 6, 10, 5, 11, 4, 12, 3, 13, 2, 14, 1, 15};

// A canonical Huffman code: the lengths of the codes of all symbols define it.
class HuffmanCode {
public:
    // False if no code has these lengths. A length of 0 means an unused symbol.
    bool Build(std::span<const std::uint8_t> lengths) {
        counts_.fill(0);
        for (const std::uint8_t length : lengths) {
            ++counts_[length];
        }
        const int used = static_cast<int>(lengths.size()) - counts_[0];
        counts_[0] = 0;

        int unused = 1;  // codes of the current length that are still free
        std::array<int, kMaxCodeLength + 2> offsets{};
        for (int length = 1; length <= kMaxCodeLength; ++length) {
            unused = unused * 2 - counts_[length];
            if (unused < 0) {
                return false;
            }
            offsets[length + 1] = offsets[length] + counts_[length];
        }
        // Every code has to have a meaning, except that a block may use one
        // distance or none at all.
        if (unused > 0 && (used > 1 || used != counts_[1])) {
            return false;
        }
        symbols_.assign(static_cast<size_t>(used), 0);
        for (size_t symbol = 0; symbol < lengths.size(); ++symbol) {
            if (lengths[symbol] != 0) {
                symbols_[static_cast<size_t>(offsets[lengths[symbol]]++)] =
                    static_cast<std::uint16_t>(symbol);
            }
        }
        return true;
    }

    // Reads a code bit by bit and gives its symbol, or -1 if there is none.
    template <typename NextBit>
    int Decode(NextBit&& nextBit) const {
        int code = 0;
        int first = 0;  // the first code of the current length
        int index = 0;  // and the place of its symbol
        for (int length = 1; length <= kMaxCodeLength; ++length) {
            code = code * 2 + nextBit();
            first *= 2;
            const int count = counts_[length];
            if (code - first < count) {
                return symbols_[static_cast<size_t>(index + code - first)];
            }
            index += count;
            first += count;
        }
        return -1;
    }

private:
    std::array<int, kMaxCodeLength + 1> counts_{};  // of codes with each length
    std::vector<std::uint16_t> symbols_;            // in the order of their codes
};

class Inflater {
public:
    Inflater(const PackedBytes& nextBytes, const ByteReceiver& receive)
        : nextBytes_(nextBytes), receive_(receive) {}

    UnpackStatus Run() {
        bool last = false;
        while (!last && status_ == UnpackStatus::Ok) {
            last = Bits(1) != 0;
            switch (Bits(2)) {
                case 0:
                    CopyStoredBlock();
                    break;
                case 1:
                    UseFixedCodes();
                    UnpackBlock();
                    break;
                case 2:
                    if (ReadCodes()) {
                        UnpackBlock();
                    }
                    break;
                default:
                    Fail();
                    break;
            }
        }
        if (status_ == UnpackStatus::Ok) {
            Flush();
        }
        return status_;
    }

private:
    void Fail() {
        if (status_ == UnpackStatus::Ok) {
            status_ = UnpackStatus::Damaged;
        }
    }

    // Past the end of the data this fails and gives zeros.
    std::uint8_t NextByte() {
        if (inputPosition_ == input_.size()) {
            if (status_ == UnpackStatus::Ok) {
                input_ = nextBytes_();
                inputPosition_ = 0;
            }
            if (inputPosition_ == input_.size()) {
                Fail();
                return 0;
            }
        }
        return input_[inputPosition_++];
    }

    int Bits(int count) {
        while (bitCount_ < count) {
            bits_ |= static_cast<std::uint32_t>(NextByte()) << bitCount_;
            bitCount_ += 8;
        }
        const std::uint32_t value = bits_ & ((1u << count) - 1);
        bits_ >>= count;
        bitCount_ -= count;
        return static_cast<int>(value);
    }

    int Symbol(const HuffmanCode& code) {
        const int symbol = code.Decode([this] { return Bits(1); });
        if (symbol < 0) {
            Fail();
        }
        return symbol;
    }

    void Flush() {
        if (windowPosition_ > 0 &&
            !receive_(std::span<const std::uint8_t>(window_.data(), windowPosition_))) {
            status_ = UnpackStatus::Stopped;
        }
        windowPosition_ = 0;
    }

    void Put(std::uint8_t byte) {
        window_[windowPosition_++] = byte;
        written_ = std::min(written_ + 1, kWindowSize);
        if (windowPosition_ == kWindowSize) {
            Flush();
        }
    }

    void CopyStoredBlock() {
        bits_ = 0;  // the block begins at a whole byte
        bitCount_ = 0;
        const int length = Bits(16);
        const int check = Bits(16);
        if (status_ != UnpackStatus::Ok || (length ^ 0xFFFF) != check) {
            Fail();
            return;
        }
        for (int i = 0; i < length && status_ == UnpackStatus::Ok; ++i) {
            const std::uint8_t byte = NextByte();
            if (status_ == UnpackStatus::Ok) {
                Put(byte);
            }
        }
    }

    void UseFixedCodes() {
        std::array<std::uint8_t, kFixedLengthSymbols> lengths{};
        std::fill(lengths.begin(), lengths.begin() + 144, std::uint8_t{8});
        std::fill(lengths.begin() + 144, lengths.begin() + 256, std::uint8_t{9});
        std::fill(lengths.begin() + 256, lengths.begin() + 280, std::uint8_t{7});
        std::fill(lengths.begin() + 280, lengths.end(), std::uint8_t{8});
        literals_.Build(lengths);
        // The last two symbols never occur, but their codes have to exist.
        std::array<std::uint8_t, kMaxDistanceSymbols + 2> distances{};
        distances.fill(5);
        distances_.Build(distances);
    }

    // A block may bring codes of its own, and they come packed as well.
    bool ReadCodes() {
        const size_t literalCount = static_cast<size_t>(Bits(5)) + 257;
        const size_t distanceCount = static_cast<size_t>(Bits(5)) + 1;
        const size_t lengthCount = static_cast<size_t>(Bits(4)) + 4;
        if (literalCount > kMaxLengthSymbols || distanceCount > kMaxDistanceSymbols) {
            Fail();
            return false;
        }
        std::array<std::uint8_t, kCodeLengthSymbols> codeLengths{};
        for (size_t i = 0; i < lengthCount; ++i) {
            codeLengths[kCodeLengthOrder[i]] = static_cast<std::uint8_t>(Bits(3));
        }
        HuffmanCode code;
        if (status_ != UnpackStatus::Ok || !code.Build(codeLengths)) {
            Fail();
            return false;
        }

        std::vector<std::uint8_t> lengths;
        const size_t total = literalCount + distanceCount;
        while (lengths.size() < total && status_ == UnpackStatus::Ok) {
            const int symbol = Symbol(code);
            std::uint8_t repeated = 0;
            size_t times = 1;
            if (symbol < 16) {
                repeated = static_cast<std::uint8_t>(std::max(symbol, 0));
            } else if (symbol == 16) {
                if (lengths.empty()) {
                    Fail();
                    return false;
                }
                repeated = lengths.back();
                times = static_cast<size_t>(Bits(2)) + 3;
            } else if (symbol == 17) {
                times = static_cast<size_t>(Bits(3)) + 3;
            } else {
                times = static_cast<size_t>(Bits(7)) + 11;
            }
            lengths.insert(lengths.end(), times, repeated);
        }
        const std::span<const std::uint8_t> all(lengths);
        // Without a code for its end the block could never end.
        if (status_ != UnpackStatus::Ok || lengths.size() != total || lengths[kEndOfBlock] == 0 ||
            !literals_.Build(all.first(literalCount)) ||
            !distances_.Build(all.subspan(literalCount))) {
            Fail();
            return false;
        }
        return true;
    }

    void UnpackBlock() {
        while (status_ == UnpackStatus::Ok) {
            const int symbol = Symbol(literals_);
            if (status_ != UnpackStatus::Ok || symbol == kEndOfBlock) {
                return;
            }
            if (symbol < kEndOfBlock) {
                Put(static_cast<std::uint8_t>(symbol));
                continue;
            }
            const size_t lengthIndex = static_cast<size_t>(symbol - kEndOfBlock - 1);
            if (lengthIndex >= kLengths.size()) {
                Fail();
                return;
            }
            const int length = kLengths[lengthIndex].base + Bits(kLengths[lengthIndex].extraBits);
            const int distanceSymbol = Symbol(distances_);
            if (status_ != UnpackStatus::Ok ||
                static_cast<size_t>(distanceSymbol) >= kDistances.size()) {
                Fail();
                return;
            }
            const Range& range = kDistances[static_cast<size_t>(distanceSymbol)];
            CopyMatch(length,
                      static_cast<size_t>(range.base) + static_cast<size_t>(Bits(range.extraBits)));
        }
    }

    // The match may reach into the bytes that it adds itself.
    void CopyMatch(int length, size_t distance) {
        if (distance > written_) {
            Fail();
            return;
        }
        for (int i = 0; i < length && status_ == UnpackStatus::Ok; ++i) {
            Put(window_[(windowPosition_ + kWindowSize - distance) % kWindowSize]);
        }
    }

    const PackedBytes& nextBytes_;
    const ByteReceiver& receive_;
    UnpackStatus status_ = UnpackStatus::Ok;

    std::span<const std::uint8_t> input_;
    size_t inputPosition_ = 0;
    std::uint32_t bits_ = 0;  // read from the input and not used yet
    int bitCount_ = 0;

    // The last bytes of the output, written round and round. Whenever it is
    // full, the receiver gets it.
    std::vector<std::uint8_t> window_ = std::vector<std::uint8_t>(kWindowSize);
    size_t windowPosition_ = 0;
    size_t written_ = 0;  // how many of its bytes hold output

    HuffmanCode literals_;  // bytes, match lengths and the end of the block
    HuffmanCode distances_;
};

}  // namespace

UnpackStatus Inflate(const PackedBytes& nextBytes, const ByteReceiver& receive) {
    return Inflater(nextBytes, receive).Run();
}

}  // namespace polarpins::core
