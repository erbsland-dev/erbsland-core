// Copyright (c) 2026 Tobias Erbsland - https://erbsland.dev
// SPDX-License-Identifier: Apache-2.0

#include "../StringHelper.hpp"

#include "../../core/ApplicationTestScope.hpp"

#include <erbsland/DiagnosticPolicy.hpp>
#include <erbsland/Literals.hpp>
#include <erbsland/re/RegExError.hpp>
#include <erbsland/re/StdFormat.hpp>
#include <erbsland/RuntimeError.hpp>
#include <erbsland/unittest/UnitTest.hpp>

#include <string>
#include <type_traits>

using namespace el::re;
using namespace el::text::literals;

TESTED_TARGETS(RegExError RegExErrorContext RegExErrorDiagnostic)
TAGS(Api Errors)
class RegExErrorTest final : public el::UnitTest {
private:
    void requireContains(const el::text::String &text, const std::string_view expected) {
        const auto actual = re_test::string_helper::toStdString(text);
        const auto position = actual.find(expected);
        REQUIRE_NOT_EQUAL(position, std::string::npos);
    }

public:
    void testRuntimeErrorAndSimpleConstructor() {
        auto applicationScope = ApplicationTestScope<>{};
        static_assert(std::is_base_of_v<el::err::RuntimeError, RegExError>);
        const auto error = RegExError{ErrorCategory::Parser, "Pattern is invalid"_el};

        REQUIRE_EQUAL(error.category(), ErrorCategory::Parser);
        REQUIRE_EQUAL(error.title(), "Pattern is invalid"_el);
        REQUIRE_EQUAL(error.reason(), "Pattern is invalid"_el);
        REQUIRE_EQUAL(std::string{error.what()}, std::string{"Pattern is invalid"});
        REQUIRE(error.description().isEmpty());
        REQUIRE(error.line().isNoIndex());
        REQUIRE(error.column().isNoIndex());
        REQUIRE(error.position().isNoIndex());
    }

    void testCompleteContextAndConvenienceAccessors() {
        auto applicationScope = ApplicationTestScope<>{};
        const auto location =
            el::unit::CodeLocation{el::unit::LineIndex{2U}, el::unit::ColumnIndex{4U}, el::unit::CpIndex{8U}};
        const auto error = RegExError{RegExErrorContext{
            ErrorCategory::Assembler, "Instruction is invalid"_el, "The operation name is not defined."_el, location}};

        REQUIRE_EQUAL(error.context().category(), ErrorCategory::Assembler);
        REQUIRE_EQUAL(error.description(), "The operation name is not defined."_el);
        REQUIRE_EQUAL(error.location().line(), location.line());
        REQUIRE_EQUAL(error.line(), location.line());
        REQUIRE_EQUAL(error.column(), location.column());
        REQUIRE_EQUAL(error.position(), location.position());

        const auto updated = error.withLineNumber(el::unit::LineIndex{7U});
        REQUIRE_EQUAL(updated.line(), el::unit::LineIndex{7U});
        REQUIRE_EQUAL(updated.column(), location.column());
        REQUIRE_EQUAL(error.line(), location.line());
    }

    void testDiagnosticContainsAllDetails() {
        auto applicationScope = ApplicationTestScope<>{};
        const auto error = RegExError{
            ErrorCategory::Format,
            "Replacement expression is invalid"_el,
            "A closing brace has no matching opening brace."_el,
            {el::unit::LineIndex{1U}, el::unit::ColumnIndex{2U}, el::unit::CpIndex{3U}}};
        const auto diagnostic = error.diagnostic();

        REQUIRE(diagnostic);
        REQUIRE_EQUAL(diagnostic->location().position(), el::unit::CpIndex{3U});
        WITH_CONTEXT(requireContains(
            diagnostic->toString(el::DiagnosticPolicy::potentiallyStored()), "Replacement expression is invalid"));
        WITH_CONTEXT(requireContains(
            diagnostic->toString(el::DiagnosticPolicy::potentiallyStored()),
            "A closing brace has no matching opening brace."));
        WITH_CONTEXT(requireContains(diagnostic->toString(el::DiagnosticPolicy::potentiallyStored()), "category"));
        WITH_CONTEXT(requireContains(diagnostic->toString(el::DiagnosticPolicy::potentiallyStored()), "Format"));
        WITH_CONTEXT(requireContains(diagnostic->toString(el::DiagnosticPolicy::potentiallyStored()), "Line"));
        WITH_CONTEXT(requireContains(diagnostic->toString(el::DiagnosticPolicy::potentiallyStored()), "Column"));
        WITH_CONTEXT(requireContains(diagnostic->toString(el::DiagnosticPolicy::potentiallyStored()), "Position"));
    }

    void testPlainStringUsesConciseSingleLineFormat() {
        auto applicationScope = ApplicationTestScope<>{};
        const auto error = RegExError{
            ErrorCategory::Assembler,
            "Failed to assemble regular expression"_el,
            "The operation name is not defined."_el};

        REQUIRE_EQUAL(
            error.toString(),
            "Assembler: Failed to assemble regular expression. The operation name is not defined."_el);
    }
};
