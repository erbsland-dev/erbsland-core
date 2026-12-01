// Copyright (c) 2026 Tobias Erbsland - https://erbsland.dev
// SPDX-License-Identifier: Apache-2.0
#pragma once

#include "U8StringDataView.hpp"
#include "U8StringEncodingTools_fwd.hpp"
#include "U8StringSharedStorage.hpp"
#include "U8Writer.hpp"

#include "../U8StringEditor.hpp"

#include "../../../mem/ByteBlock_fwd.hpp"
#include "../../../mem/ByteWriter_fwd.hpp"
#include "../../../mem/Endianness.hpp"
#include "../../../mem/RingBuffer_fwd.hpp"
#include "../../../unit/ByteCount_fwd.hpp"
#include "../../../util/Result.hpp"
#include "../../EncodingMode.hpp"
#include "../../StringBomMode.hpp"
#include "../../StringEncoding.hpp"

#include <cstddef>
#include <cstdint>
#include <exception>
#include <span>
#include <utility>

namespace erbsland::text::impl {

/// Binary text encoding and decoding helpers for UTF-8 string types.
/// @tested{U8StringEncodingTest}
class U8StringEncodingTools final {
public:
    /// Decoded byte layout after BOM handling.
    struct DecodeLayout final {
        mem::Endianness endianness{mem::Endianness::Little};
        std::size_t start{0};
    };

public:
    /// Create encoding tools for `data`.
    explicit constexpr U8StringEncodingTools(const U8StringDataView &data) noexcept : _data{data} {}

public:
    /// Transcode the visible UTF-8 data with replacement for malformed input.
    /// @param encoding The destination encoding.
    /// @param bomMode How to write the initial byte order mark.
    /// @param sensitive Whether to mark the output allocation before writing.
    /// @return The encoded byte block.
    [[nodiscard]] auto encode(StringEncoding encoding, StringBomMode bomMode, bool sensitive = false) const
        -> mem::ByteBlock;
    /// Calculate the exact byte length produced by `encode()`.
    [[nodiscard]] auto encodedLength(StringEncoding encoding, StringBomMode bomMode) const -> unit::ByteCount;
    /// Atomically encode the visible UTF-8 data directly into a ring buffer.
    [[nodiscard]] auto encodeTo(mem::RingBuffer &buffer, StringEncoding encoding, StringBomMode bomMode) const
        -> util::Result;
    /// Decode byte data into a UTF-8 string.
    [[nodiscard]] static auto decode(
        const mem::ByteBlock &data, StringEncoding encoding, StringBomMode bomMode, EncodingMode mode)
        -> U8StringEditor;
    /// Strictly validate encoded byte data without constructing string storage.
    static void validate(const mem::ByteBlock &data, StringEncoding encoding, StringBomMode bomMode);

public: // helpers
    /// Resolve the byte layout after applying BOM rules.
    [[nodiscard]] static auto resolveBomLayout(
        const mem::ByteBlock &data, StringEncoding encoding, StringBomMode bomMode) -> DecodeLayout;
    /// Decode characters supplied by a callback into a UTF-8 editor using a two-pass algorithm.
    template <typename Function>
    [[nodiscard]] static auto decodeFromCharacters(Function function) -> U8StringEditor;
    /// Decode byte data as UTF-8.
    [[nodiscard]] static auto decodeUtf8(const mem::ByteBlock &data, DecodeLayout layout, EncodingMode mode)
        -> U8StringEditor;
    /// Decode byte data as UTF-16.
    [[nodiscard]] static auto decodeUtf16(const mem::ByteBlock &data, DecodeLayout layout, EncodingMode mode)
        -> U8StringEditor;
    /// Decode byte data as UTF-32.
    [[nodiscard]] static auto decodeUtf32(const mem::ByteBlock &data, DecodeLayout layout, EncodingMode mode)
        -> U8StringEditor;

private:
    /// Write decoded characters as UTF-8 into the prepared output.
    void encodeUtf8(mem::ByteWriter &bytes) const;
    /// Write decoded characters as UTF-16 in the output's configured byte order.
    void encodeUtf16(mem::ByteWriter &bytes) const;
    /// Write decoded characters as UTF-32 in the output's configured byte order.
    void encodeUtf32(mem::ByteWriter &bytes) const;

private:
    U8StringDataView _data;
};

template <typename Function>
auto U8StringEncodingTools::decodeFromCharacters(Function function) -> U8StringEditor {
    auto reservedSize = unit::ByteCount::zero();
    function([&](const Char character) -> void { reservedSize += utf8::encodedLength(character); });
    if (reservedSize.isZero()) {
        return U8StringEditor{};
    }

    auto storage = U8StringSharedStorage::forSize(reservedSize.toSizeT());
    const auto data = storage.dataForWrite();
    if (data == nullptr || storage.dataSize() != reservedSize.toSizeT()) {
        std::terminate();
    }

    auto writer = U8Writer{std::span{data, storage.dataSize()}};
    function([&](const Char character) -> void { writer.write(character); });
    return U8StringEditor{std::move(storage)};
}

}
