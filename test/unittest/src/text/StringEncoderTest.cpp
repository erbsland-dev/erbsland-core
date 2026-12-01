// Copyright (c) 2026 Tobias Erbsland - https://erbsland.dev
// SPDX-License-Identifier: Apache-2.0

#include <erbsland/RingBuffer.hpp>
#include <erbsland/StdFormat.hpp>
#include <erbsland/StringEditor.hpp>
#include <erbsland/StringEncoder.hpp>
#include <erbsland/U16String.hpp>
#include <erbsland/U16StringEditor.hpp>
#include <erbsland/U32StringEditor.hpp>
#include <erbsland/unittest/UnitTest.hpp>

#include <cstdint>
#include <string>
#include <vector>

using el::unit::CpCount;
using el::unit::CpIndex;
using el::unit::CpRange;
using namespace el::text;
using namespace el::text::literals;

template <typename T>
concept StringEncoderSource = requires(const T &source) { StringEncoder{source}; };

static_assert(sizeof(StringEncoder<String>) == sizeof(const String *));
static_assert(sizeof(StringEncoder<StringEditor>) == sizeof(const StringEditor *));
static_assert(!StringEncoderSource<Char>);

TESTED_TARGETS(StringEncoder)
class StringEncoderTest final : public el::UnitTest {
private:
    template <typename T>
    void requireLengthMatches(const T &text) {
        for (
            const auto encodingValue :
            {StringEncoding::Utf8,
                StringEncoding::Utf16,
                StringEncoding::Utf16LittleEndian,
                StringEncoding::Utf16BigEndian,
                StringEncoding::Utf32,
                StringEncoding::Utf32LittleEndian,
                StringEncoding::Utf32BigEndian}) {
            const auto encoding = StringEncoding{encodingValue};
            for (const auto bomMode : {StringBomMode::Automatic, StringBomMode::Require, StringBomMode::Reject}) {
                const auto encoder = StringEncoder{text};
                REQUIRE_EQUAL(encoder.encodedLength(encoding, bomMode), encoder.encode(encoding, bomMode).length());
            }
        }
    }

    template <typename T>
    void requireDirectEncodingMatches(const T &text) {
        for (
            const auto encodingValue :
            {StringEncoding::Utf8,
                StringEncoding::Utf16,
                StringEncoding::Utf16LittleEndian,
                StringEncoding::Utf16BigEndian,
                StringEncoding::Utf32,
                StringEncoding::Utf32LittleEndian,
                StringEncoding::Utf32BigEndian}) {
            const auto encoding = StringEncoding{encodingValue};
            for (const auto bomMode : {StringBomMode::Automatic, StringBomMode::Require, StringBomMode::Reject}) {
                auto buffer = el::mem::RingBuffer{el::unit::ByteCount{4U}, el::unit::ByteCount{128U}};
                const auto encoder = StringEncoder{text};
                REQUIRE(isSuccessful(encoder.encodeTo(buffer, encoding, bomMode)));
                REQUIRE_EQUAL(buffer.read(el::unit::ByteCount::infinite()), encoder.encode(encoding, bomMode));
            }
        }
    }

public:
    void testSensitiveSourceStorage() {
        auto editor = StringEditor{"é"_el};
        const auto ordinary = StringEncoder{editor}.encode(StringEncoding::Utf16);
        REQUIRE_FALSE(ordinary.isSensitive());
        editor.markAsSensitive();
        const auto utf16 = StringEncoder{editor}.encode(StringEncoding::Utf16);
        REQUIRE(utf16.isSensitive());
        REQUIRE_EQUAL(utf16, ordinary);
        const auto text = String{editor};
        const auto utf8 = StringEncoder{text}.encode(StringEncoding::Utf8);
        REQUIRE(utf8.isSensitive());
        REQUIRE_EQUAL(utf8, (el::ByteBlock{0xc3U, 0xa9U}));
        auto empty = String{};
        empty.markAsSensitive();
        const auto emptyBytes = StringEncoder{empty}.encode(StringEncoding::Utf8);
        REQUIRE(emptyBytes.isEmpty());
        REQUIRE(emptyBytes.isSensitive());
        const auto bomOnly = StringEncoder{empty}.encode(StringEncoding::Utf8, StringBomMode::Require);
        REQUIRE_EQUAL(bomOnly, (el::ByteBlock{0xefU, 0xbbU, 0xbfU}));
        REQUIRE(bomOnly.isSensitive());
    }

    void testEncodeUtf8WithoutBom() {
        const auto text = String{"A¢"_el};

        REQUIRE_EQUAL(
            StringEncoder{text}.encode(StringEncoding::Utf8, StringBomMode::Reject).toUInt8Vector(),
            std::vector<uint8_t>({0x41U, 0xC2U, 0xA2U}));
    }

    void testEncodeUtf16ViewWithRequiredBom() {
        const auto text = U16StringEditor{std::u16string_view{u"A¢"}};

        REQUIRE_EQUAL(
            StringEncoder{U16String{text}}
                .encode(StringEncoding::Utf16LittleEndian, StringBomMode::Require)
                .toUInt8Vector(),
            std::vector<uint8_t>({0xFFU, 0xFEU, 0x41U, 0x00U, 0xA2U, 0x00U}));
    }

    void testEncodeUtf32AndCodePoint() {
        const auto text = U32StringEditor{std::u32string_view{U"A¢"}};
        const auto charView = String{"xxA¢yy"_el}.slice(CpRange{CpIndex{2U}, CpCount{2U}});

        REQUIRE_EQUAL(
            StringEncoder{text}.encode(StringEncoding::Utf32LittleEndian, StringBomMode::Reject).toUInt8Vector(),
            std::vector<uint8_t>({0x41U, 0x00U, 0x00U, 0x00U, 0xA2U, 0x00U, 0x00U, 0x00U}));
        REQUIRE_EQUAL(
            StringEncoder{charView}.encode(StringEncoding::Utf8, StringBomMode::Reject).toUInt8Vector(),
            std::vector<uint8_t>({0x41U, 0xC2U, 0xA2U}));
    }

    void testEncodedLengthForAllSourceWidths() {
        const auto u8Editor = StringEditor{"A—😀"_el};
        const auto u16Editor = U16StringEditor{std::u16string_view{u"A—😀"}};
        const auto u32Editor = U32StringEditor{std::u32string_view{U"A—😀"}};

        WITH_CONTEXT(requireLengthMatches(u8Editor));
        WITH_CONTEXT(requireLengthMatches(String{u8Editor}));
        WITH_CONTEXT(requireLengthMatches(u16Editor));
        WITH_CONTEXT(requireLengthMatches(U16String{u16Editor}));
        WITH_CONTEXT(requireLengthMatches(u32Editor));
        WITH_CONTEXT(requireLengthMatches(U32String{u32Editor}));
    }

    void testEncodeToMatchesByteBlockEncoding() {
        const auto u8Editor = StringEditor{"A—😀"_el};
        const auto u16Editor = U16StringEditor{std::u16string_view{u"A—😀"}};
        const auto u32Editor = U32StringEditor{std::u32string_view{U"A—😀"}};

        WITH_CONTEXT(requireDirectEncodingMatches(u8Editor));
        WITH_CONTEXT(requireDirectEncodingMatches(String{u8Editor}));
        WITH_CONTEXT(requireDirectEncodingMatches(u16Editor));
        WITH_CONTEXT(requireDirectEncodingMatches(U16String{u16Editor}));
        WITH_CONTEXT(requireDirectEncodingMatches(u32Editor));
        WITH_CONTEXT(requireDirectEncodingMatches(U32String{u32Editor}));
    }

    void testEncodeToWraps() {
        auto buffer = el::mem::RingBuffer{el::unit::ByteCount{16U}, el::unit::ByteCount{32U}};
        const auto prefix = std::vector<el::mem::Byte>(14U, el::mem::Byte{0xaaU});
        REQUIRE(isSuccessful(buffer.writeExact(prefix)));
        static_cast<void>(buffer.read(el::unit::ByteCount{12U}));

        const auto text = String{"A—😀"_el};
        const auto encoder = StringEncoder{text};
        REQUIRE(isSuccessful(encoder.encodeTo(buffer, StringEncoding::Utf8, StringBomMode::Reject)));

        const auto result = buffer.read(el::unit::ByteCount::infinite()).toUInt8Vector();
        auto expected = std::vector<uint8_t>({0xaaU, 0xaaU});
        const auto encoded = encoder.encode(StringEncoding::Utf8, StringBomMode::Reject).toUInt8Vector();
        expected.insert(expected.end(), encoded.begin(), encoded.end());
        REQUIRE_EQUAL(result, expected);
    }

    void testEncodeToGrows() {
        const auto text = String{"A—😀"_el};
        auto buffer = el::mem::RingBuffer{el::unit::ByteCount{4U}, el::unit::ByteCount{32U}};

        REQUIRE(isSuccessful(StringEncoder{text}.encodeTo(buffer, StringEncoding::Utf8, StringBomMode::Require)));
        REQUIRE_GREATER(buffer.capacity(), el::unit::ByteCount{4U});
    }

    void testEncodeToCapacityFailureIsAtomic() {
        auto buffer = el::mem::RingBuffer{el::unit::ByteCount{4U}};
        const auto prefix = std::vector<el::mem::Byte>({el::mem::Byte{0xaaU}});
        REQUIRE(isSuccessful(buffer.writeExact(prefix)));

        const auto text = String{"A—"_el};
        REQUIRE(isFailure(StringEncoder{text}.encodeTo(buffer, StringEncoding::Utf8, StringBomMode::Reject)));
        REQUIRE_EQUAL(buffer.read(el::unit::ByteCount::infinite()).toUInt8Vector(), std::vector<uint8_t>({0xaaU}));
    }

    void testMalformedTextIsEncodedTolerantly() {
        const auto malformed = U32StringEditor{std::u32string{char32_t{0x110000U}, U'A'}};
        const auto encoder = StringEncoder{malformed};
        auto buffer = el::mem::RingBuffer{el::unit::ByteCount{16U}};
        REQUIRE(isSuccessful(encoder.encodeTo(buffer, StringEncoding::Utf8, StringBomMode::Reject)));
        REQUIRE_EQUAL(
            buffer.read(el::unit::ByteCount::infinite()), encoder.encode(StringEncoding::Utf8, StringBomMode::Reject));
    }

    void testMatchingRepresentationIsCopiedAndTranscodingReplacesMalformedText() {
        const auto invalidUtf8Bytes = std::string{'A', static_cast<char>(0xc0U), 'B'};
        const auto invalidUtf8 = StringEditor{std::string_view{invalidUtf8Bytes}};
        const auto encoder = StringEncoder{invalidUtf8};

        REQUIRE_EQUAL(
            encoder.encode(StringEncoding::Utf8, StringBomMode::Reject).toUInt8Vector(),
            std::vector<uint8_t>({0x41U, 0xc0U, 0x42U}));
        REQUIRE_EQUAL(encoder.encodedLength(StringEncoding::Utf8, StringBomMode::Reject), el::unit::ByteCount{3U});
        REQUIRE_EQUAL(
            encoder.encode(StringEncoding::Utf16, StringBomMode::Reject).toUInt8Vector(),
            std::vector<uint8_t>({0x41U, 0x00U, 0xfdU, 0xffU, 0x42U, 0x00U}));

        auto buffer = el::mem::RingBuffer{el::unit::ByteCount{4U}, el::unit::ByteCount{16U}};
        REQUIRE(isSuccessful(encoder.encodeTo(buffer, StringEncoding::Utf8, StringBomMode::Require)));
        REQUIRE_EQUAL(
            buffer.read(el::unit::ByteCount::infinite()).toUInt8Vector(),
            std::vector<uint8_t>({0xefU, 0xbbU, 0xbfU, 0x41U, 0xc0U, 0x42U}));
    }

    void testRawBomCodePointIsInvalidContent() {
        const auto text = U32StringEditor{std::u32string{U'A', char32_t{0xFEFFU}, U'B'}};
        const auto encoder = StringEncoder{text};

        REQUIRE_EQUAL(
            encoder.encode(StringEncoding::Utf8, StringBomMode::Reject).toUInt8Vector(),
            std::vector<uint8_t>({0x41U, 0xEFU, 0xBFU, 0xBDU, 0x42U}));
    }

    void testStandaloneCallsApplyBomIndependently() {
        const auto text = String{"A"_el};
        const auto encoder = StringEncoder{text};
        auto buffer = el::mem::RingBuffer{el::unit::ByteCount{16U}};

        REQUIRE(isSuccessful(encoder.encodeTo(buffer, StringEncoding::Utf16, StringBomMode::Require)));
        REQUIRE(isSuccessful(encoder.encodeTo(buffer, StringEncoding::Utf16, StringBomMode::Require)));
        REQUIRE_EQUAL(
            buffer.read(el::unit::ByteCount::infinite()).toUInt8Vector(),
            std::vector<uint8_t>({0xffU, 0xfeU, 0x41U, 0x00U, 0xffU, 0xfeU, 0x41U, 0x00U}));
    }

    void testEmptyTextCanProduceBomOnly() {
        const auto encoder = StringEncoder{StringEditor{}};
        auto buffer = el::mem::RingBuffer{el::unit::ByteCount{4U}};

        REQUIRE_EQUAL(
            encoder.encode(StringEncoding::Utf16BigEndian, StringBomMode::Automatic).toUInt8Vector(),
            std::vector<uint8_t>({0xfeU, 0xffU}));
        REQUIRE_EQUAL(
            encoder.encodedLength(StringEncoding::Utf16BigEndian, StringBomMode::Automatic), el::unit::ByteCount{2U});
        REQUIRE(isSuccessful(encoder.encodeTo(buffer, StringEncoding::Utf16BigEndian, StringBomMode::Automatic)));
        REQUIRE_EQUAL(
            buffer.read(el::unit::ByteCount::infinite()).toUInt8Vector(), std::vector<uint8_t>({0xfeU, 0xffU}));
        REQUIRE(encoder.encode(StringEncoding::Utf8, StringBomMode::Automatic).isEmpty());
    }

    void testExplicitBomSignaturesForEveryEncoding() {
        const auto encoder = StringEncoder{StringEditor{}};
        REQUIRE_EQUAL(
            encoder.encode(StringEncoding::Utf8, StringBomMode::Require).toUInt8Vector(),
            std::vector<uint8_t>({0xEFU, 0xBBU, 0xBFU}));
        REQUIRE_EQUAL(
            encoder.encode(StringEncoding::Utf16LittleEndian, StringBomMode::Require).toUInt8Vector(),
            std::vector<uint8_t>({0xFFU, 0xFEU}));
        REQUIRE_EQUAL(
            encoder.encode(StringEncoding::Utf16BigEndian, StringBomMode::Require).toUInt8Vector(),
            std::vector<uint8_t>({0xFEU, 0xFFU}));
        REQUIRE_EQUAL(
            encoder.encode(StringEncoding::Utf32LittleEndian, StringBomMode::Require).toUInt8Vector(),
            std::vector<uint8_t>({0xFFU, 0xFEU, 0x00U, 0x00U}));
        REQUIRE_EQUAL(
            encoder.encode(StringEncoding::Utf32BigEndian, StringBomMode::Require).toUInt8Vector(),
            std::vector<uint8_t>({0x00U, 0x00U, 0xFEU, 0xFFU}));
    }
};
