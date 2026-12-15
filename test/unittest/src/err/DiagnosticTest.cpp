// Copyright (c) 2026 Tobias Erbsland - https://erbsland.dev
// SPDX-License-Identifier: Apache-2.0

#include "../core/ApplicationTestScope.hpp"
#include "../i18n/DisplayTextTestLayer.hpp"

#include <erbsland/DiagnosticHelper.hpp>
#include <erbsland/DiagnosticPolicy.hpp>
#include <erbsland/DisplayText.hpp>
#include <erbsland/Exception.hpp>
#include <erbsland/Literals.hpp>
#include <erbsland/ParseError.hpp>
#include <erbsland/PathError.hpp>
#include <erbsland/PathErrorContext.hpp>
#include <erbsland/PlatformError.hpp>
#include <erbsland/StreamError.hpp>
#include <erbsland/StreamErrorContext.hpp>
#include <erbsland/StringConverter.hpp>
#include <erbsland/system/impl/PosixErrorContext.hpp>
#include <erbsland/system/PlatformFailure.hpp>
#include <erbsland/TextDocument.hpp>
#include <erbsland/unittest/UnitTest.hpp>

#include <cerrno>
#include <exception>
#include <stdexcept>
#include <string>
#include <type_traits>

using namespace el::text::literals;

static_assert(!std::is_default_constructible_v<el::DiagnosticPolicy>);
static_assert(!std::is_constructible_v<el::DiagnosticPolicy, bool>);

TESTED_TARGETS(
    Diagnostic DiagnosticPolicy Exception PathError PathErrorContext StreamError StreamErrorContext PlatformError
        PlatformFailure PosixErrorContext PlatformErrorCategory)
class DiagnosticTest final : public el::UnitTest {
public:
    void testMarkedReasonAndFallbacks() {
        auto scope = ApplicationTestScope<>{};
        auto reason = el::String{"private reason"_el};
        reason.markAsSensitive();
        const auto error = el::err::Exception{reason};
        REQUIRE_EQUAL(error.reason(), "***"_el);
        REQUIRE_EQUAL(el::String{error.what()}, "***"_el);
        REQUIRE_EQUAL(error.toString(), "***"_el);
        for (const auto policy : {el::DiagnosticPolicy::interactive(), el::DiagnosticPolicy::potentiallyStored()}) {
            REQUIRE_EQUAL(error.diagnostic()->toString(policy), "***"_el);
            REQUIRE_FALSE(el::DiagnosticHelper{error}.toDocument(policy).toString().contains(reason));
            REQUIRE_FALSE(el::DiagnosticHelper::documentFromError({}, policy).isEmpty());
            REQUIRE_FALSE(el::DiagnosticHelper::documentFromError(std::make_exception_ptr(42), policy).isEmpty());
            const auto foreign = std::make_exception_ptr(std::runtime_error{"foreign failure"});
            REQUIRE(el::DiagnosticHelper::documentFromError(foreign, policy).toString().contains("foreign failure"_el));
        }
    }

    void testDefaultExceptionDiagnostic() {
        auto applicationScope = ApplicationTestScope<>{};
        const auto error = el::err::Exception{"Broken value"_el};
        const auto diagnostic = error.diagnostic();

        REQUIRE(diagnostic);
        REQUIRE_EQUAL(
            toStdString(diagnostic->toString(el::DiagnosticPolicy::potentiallyStored())), std::string{"Broken value"});
        REQUIRE_EQUAL(
            toStdString(diagnostic->toTextDocument(el::DiagnosticPolicy::potentiallyStored()).toString()),
            std::string{"\n  Error: Broken value"});
        REQUIRE(diagnostic->sourceName().isEmpty());
        REQUIRE(diagnostic->sourcePath().isEmpty());
        REQUIRE(diagnostic->location().line().isNoIndex());
    }

    void testPlatformFailureDiagnosticAndCause() {
        auto applicationScope = ApplicationTestScope<>{};
        const auto context = std::make_shared<const el::system::impl::PosixErrorContext>(EBADF, "Bad descriptor"_el);
        const auto cause = std::make_exception_ptr(el::err::Exception{"Independent cause"_el});
        const auto failure = el::system::PlatformFailure{"Native wake failed"_el, context, cause};
        REQUIRE_EQUAL(failure.reason(), "Native wake failed"_el);
        REQUIRE_EQUAL(failure.context(), context);
        REQUIRE(failure.hasCause());
        REQUIRE(failure.cause() == cause);
        REQUIRE_EQUAL(
            failure.diagnostic()->toString(el::DiagnosticPolicy::potentiallyStored()), "Native wake failed"_el);
        const auto text = toStdString(
            el::err::DiagnosticHelper{failure}.toDocument(el::DiagnosticPolicy::potentiallyStored()).toString());
        WITH_CONTEXT(requireContains(text, "Native wake failed"));
        WITH_CONTEXT(requireContains(text, "errno"));
        WITH_CONTEXT(requireContains(text, "Bad descriptor"));
        WITH_CONTEXT(requireContains(text, "Independent cause"));
    }

    void testPlatformFailureWithoutContext() {
        auto applicationScope = ApplicationTestScope<>{};
        const auto failure = el::system::PlatformFailure{"Native wake failed"_el};
        REQUIRE(failure.context() == nullptr);
        REQUIRE_FALSE(failure.hasCause());
        REQUIRE_EQUAL(
            failure.diagnostic()->toTextDocument(el::DiagnosticPolicy::potentiallyStored()).toString(),
            "\n  Error: Native wake failed"_el);
    }

    void testParseErrorDiagnosticLocation() {
        auto applicationScope = ApplicationTestScope<>{};
        const auto error = el::err::ParseError{"Invalid integer"_el, el::unit::CpIndex{4U}};
        const auto diagnostic = error.diagnostic();

        REQUIRE(diagnostic);
        REQUIRE_EQUAL(diagnostic->location().position(), el::unit::CpIndex{4U});
        REQUIRE_EQUAL(
            toStdString(diagnostic->toString(el::DiagnosticPolicy::potentiallyStored())),
            std::string{"Invalid integer at code point 4"});
    }

    void testPathDiagnosticPathMetadata() {
        auto applicationScope = ApplicationTestScope<>{};
        const auto error = el::path::PathError{
            el::path::PathErrorContext{"File could not be read"_el, "The file is unavailable."_el}.setSourcePath(
                "/tmp/missing.txt"_el)};
        const auto diagnostic = error.diagnostic();

        REQUIRE(diagnostic);
        REQUIRE_EQUAL(toStdString(diagnostic->sourcePath()), std::string{"/tmp/missing.txt"});
        const auto document = diagnostic->toTextDocument(el::DiagnosticPolicy::potentiallyStored());
        const auto text = toStdString(document.toString());
        WITH_CONTEXT(requireContains(text, "File could not be read"));
        WITH_CONTEXT(requireContains(text, "path"));
        WITH_CONTEXT(requireContains(text, "/tmp/missing.txt"));
        WITH_CONTEXT(requireContains(text, "Paths:"));
        REQUIRE(document.root()->contains(el::text::TextNodeType::Separator));
    }

    void testPathDiagnosticEmbedsPlatformContext() {
        auto applicationScope = ApplicationTestScope<>{};
        auto context = std::make_shared<const el::system::impl::PosixErrorContext>(2, "No such file"_el);
        auto error =
            el::path::PathError{el::path::PathErrorContext{"File could not be read"_el, "The file is unavailable."_el}
                    .setSourcePath("/tmp/missing.txt"_el)
                    .setPlatformContext(context)};

        REQUIRE_FALSE(error.hasCause());
        REQUIRE_EQUAL(toStdString(error.toString()), std::string{"File could not be read"});
        REQUIRE_EQUAL(error.platformContext(), context);
        REQUIRE_EQUAL(error.help(), "Check that the path is correct and that every parent directory exists."_el);

        const auto text = toStdString(
            el::err::DiagnosticHelper{error}.toDocument(el::DiagnosticPolicy::potentiallyStored()).toString());

        WITH_CONTEXT(requireContains(text, "File could not be read"));
        WITH_CONTEXT(requireContains(text, "The file is unavailable."));
        WITH_CONTEXT(requireContains(text, "path"));
        WITH_CONTEXT(requireContains(text, "/tmp/missing.txt"));
        WITH_CONTEXT(requireMissing(text, "Caused By"));
        WITH_CONTEXT(requireContains(text, "Paths:"));
        WITH_CONTEXT(requireContains(text, "Platform Error:"));
        WITH_CONTEXT(requireContains(text, "errno"));
        WITH_CONTEXT(requireContains(text, "2"));
        WITH_CONTEXT(requireContains(text, "message"));
        WITH_CONTEXT(requireContains(text, "No such file"));
        WITH_CONTEXT(requireContains(text, "Paths:\n  path:"));
        WITH_CONTEXT(requireContains(text, "Platform Error:\n  errno:"));
    }

    void testPathContextSourceTargetAndExplicitHelp() {
        auto applicationScope = ApplicationTestScope<>{};
        auto context = el::path::PathErrorContext{"File or directory could not be copied"_el, "Copy failed."_el};
        context.setSourcePath("/from/a"_el)
            .setTargetPath("/to/b"_el)
            .setHelp("Choose another destination."_el)
            .setPlatformContext(std::make_shared<const el::system::impl::PosixErrorContext>(17, "Exists"_el));
        const auto error = el::path::PathError{context};
        const auto text =
            toStdString(error.diagnostic()->toTextDocument(el::DiagnosticPolicy::potentiallyStored()).toString());

        REQUIRE_EQUAL(error.sourcePath(), "/from/a"_el);
        REQUIRE_EQUAL(error.targetPath(), "/to/b"_el);
        REQUIRE_EQUAL(error.help(), "Choose another destination."_el);
        WITH_CONTEXT(requireContains(text, "source path"));
        WITH_CONTEXT(requireContains(text, "target path"));
        WITH_CONTEXT(requireContains(text, "Choose another destination."));
    }

    void testPathContextNoPathAndTargetOnlyLabels() {
        auto applicationScope = ApplicationTestScope<>{};
        const auto noPath = el::path::PathError{el::path::PathErrorContext{"Path operation failed"_el}};
        const auto noPathText =
            toStdString(noPath.diagnostic()->toTextDocument(el::DiagnosticPolicy::potentiallyStored()).toString());
        WITH_CONTEXT(requireMissing(noPathText, "target path"));
        WITH_CONTEXT(requireMissing(noPathText, "source path"));

        const auto targetOnly = el::path::PathError{
            el::path::PathErrorContext{"Output could not be created"_el}.setTargetPath("/tmp/output"_el)};
        const auto targetText =
            toStdString(targetOnly.diagnostic()->toTextDocument(el::DiagnosticPolicy::potentiallyStored()).toString());
        WITH_CONTEXT(requireContains(targetText, "target path"));
        WITH_CONTEXT(requireContains(targetText, "/tmp/output"));
        WITH_CONTEXT(requireMissing(targetText, "source path"));
    }

    void testPathContextCanKeepIndependentCause() {
        auto applicationScope = ApplicationTestScope<>{};
        auto cause = std::make_exception_ptr(el::err::Exception{"Configuration lookup failed"_el});
        auto error = el::path::PathError{el::path::PathErrorContext{"Path operation failed"_el}, cause};

        REQUIRE(error.hasCause());
        const auto text = toStdString(
            el::err::DiagnosticHelper{error}.toDocument(el::DiagnosticPolicy::potentiallyStored()).toString());
        WITH_CONTEXT(requireContains(text, "Caused By"));
        WITH_CONTEXT(requireContains(text, "Configuration lookup failed"));
    }

    void testStreamDiagnosticEmbedsPlatformContext() {
        auto applicationScope = ApplicationTestScope<>{};
        const auto platform =
            std::make_shared<const el::system::impl::PosixErrorContext>(EACCES, "Permission denied"_el);
        const auto error = el::stream::StreamError{
            el::stream::StreamErrorContext{"Stream could not be opened"_el, "The native open operation failed."_el}
                .setPath("/tmp/output.dat"_el)
                .setPlatformContext(platform)};

        REQUIRE_FALSE(error.hasCause());
        REQUIRE_EQUAL(error.title(), "Stream could not be opened"_el);
        REQUIRE_EQUAL(error.description(), "The native open operation failed."_el);
        REQUIRE_EQUAL(error.path(), "/tmp/output.dat"_el);
        REQUIRE_EQUAL(error.platformContext(), platform);
        REQUIRE_EQUAL(error.help(), "Check the stream permissions and access rights."_el);
        const auto diagnostic = error.diagnostic();
        REQUIRE_EQUAL(diagnostic->sourcePath(), "/tmp/output.dat"_el);
        const auto document = diagnostic->toTextDocument(el::DiagnosticPolicy::potentiallyStored());
        const auto text = toStdString(document.toString());
        WITH_CONTEXT(requireContains(text, "Stream could not be opened"));
        WITH_CONTEXT(requireContains(text, "The native open operation failed."));
        WITH_CONTEXT(requireContains(text, "Check the stream permissions and access rights."));
        WITH_CONTEXT(requireContains(text, "/tmp/output.dat"));
        WITH_CONTEXT(requireContains(text, "Platform Error:"));
        WITH_CONTEXT(requireContains(text, "Permission denied"));
        WITH_CONTEXT(requireMissing(text, "Caused By"));
        REQUIRE(document.root()->contains(el::text::TextNodeType::Separator));
    }

    void testExternalPathAndSystemTextAreEscaped() {
        auto applicationScope = ApplicationTestScope<>{};
        auto unsafePath = el::text::StringEditor{"/tmp/a"_el};
        unsafePath.append(U'\x1b').append("b"_el);
        auto unsafeMessage = el::text::StringEditor{"bad"_el};
        unsafeMessage.append(U'\n').append("message"_el);
        const auto platform = std::make_shared<const el::system::impl::PosixErrorContext>(5, unsafeMessage);
        const auto error = el::path::PathError{el::path::PathErrorContext{"Path operation failed"_el}
                .setSourcePath(unsafePath)
                .setPlatformContext(platform)};
        const auto document = error.diagnostic()->toTextDocument(el::DiagnosticPolicy::potentiallyStored());
        const auto text = toStdString(document.toString());

        REQUIRE(document.root()->contains(el::text::TextNodeType::EscapeSequence));
        WITH_CONTEXT(requireMissing(text, '\x1b'));
        WITH_CONTEXT(requireContains(text, "\\u{1b}"));
        WITH_CONTEXT(requireContains(text, "bad\\nmessage"));
    }

    void testForeignExceptionTextIsEscaped() {
        auto applicationScope = ApplicationTestScope<>{};
        auto message = std::string{"foreign"};
        message.push_back('\x1b');
        message += "message";
        const auto error = std::runtime_error{message};
        const auto text = toStdString(
            el::err::DiagnosticHelper{error}.toDocument(el::DiagnosticPolicy::potentiallyStored()).toString());

        WITH_CONTEXT(requireMissing(text, '\x1b'));
        WITH_CONTEXT(requireContains(text, "foreign\\u{1b}message"));
    }

    void testCauseHeadingUsesDisplayTextLayer() {
        auto applicationScope = ApplicationTestScope<>{};
        auto cause = std::make_exception_ptr(el::err::Exception{"Underlying failure"_el});
        auto error = el::err::Exception{"Top-level failure"_el, cause};
        auto displayText = DisplayTextTestLayer{
            {""_el, "caused_by_heading"_el, "Reason Chain"_el},
        };

        const auto text = toStdString(
            el::err::DiagnosticHelper{error}.toDocument(el::DiagnosticPolicy::potentiallyStored()).toString());

        WITH_CONTEXT(requireContains(text, "Reason Chain"));
        WITH_CONTEXT(requireContains(text, "Underlying failure"));
    }

    void testCauseHeadingPrecedesStyledBlockquote() {
        auto applicationScope = ApplicationTestScope<>{};
        auto nested = std::make_exception_ptr(el::err::Exception{"Deep failure"_el});
        auto cause = std::make_exception_ptr(el::err::Exception{"Underlying failure"_el, nested});
        auto error = el::err::Exception{"Top-level failure"_el, cause};

        const auto document = el::err::DiagnosticHelper{error}.toDocument(el::DiagnosticPolicy::potentiallyStored());
        const auto &rootChildren = document.root()->children();
        using NodeIndex = el::text::TextNodeList::Index;

        REQUIRE_GREATER_EQUAL(rootChildren.count(), el::text::TextNodeList::Count{3U});
        REQUIRE_EQUAL(rootChildren.getRefOrThrow(NodeIndex{1U})->type(), el::text::TextNodeType::Heading);
        REQUIRE(rootChildren.getRefOrThrow(NodeIndex{1U})->style().contains("diagnostic-cause"_el));
        REQUIRE_EQUAL(rootChildren.getRefOrThrow(NodeIndex{2U})->type(), el::text::TextNodeType::Blockquote);
        REQUIRE(rootChildren.getRefOrThrow(NodeIndex{2U})->style().contains("diagnostic-cause"_el));

        const auto &quoteChildren = rootChildren.getRefOrThrow(NodeIndex{2U})->children();
        REQUIRE_GREATER_EQUAL(quoteChildren.count(), el::text::TextNodeList::Count{3U});
        REQUIRE_EQUAL(quoteChildren.getRefOrThrow(NodeIndex{1U})->type(), el::text::TextNodeType::Heading);
        REQUIRE(quoteChildren.getRefOrThrow(NodeIndex{1U})->style().contains("diagnostic-cause"_el));
        REQUIRE_EQUAL(quoteChildren.getRefOrThrow(NodeIndex{2U})->type(), el::text::TextNodeType::Blockquote);
        REQUIRE(quoteChildren.getRefOrThrow(NodeIndex{2U})->style().contains("diagnostic-cause"_el));
    }

private:
    [[nodiscard]] static auto toStdString(const el::text::String &text) -> std::string {
        return el::text::StringConverter{text}.toStdString();
    }

    void requireContains(const std::string &text, const std::string &needle) {
        const auto position = text.find(needle);
        REQUIRE_NOT_EQUAL(position, std::string::npos);
    }

    void requireMissing(const std::string &text, const std::string &needle) {
        const auto position = text.find(needle);
        REQUIRE_EQUAL(position, std::string::npos);
    }

    void requireMissing(const std::string &text, const char needle) {
        const auto position = text.find(needle);
        REQUIRE_EQUAL(position, std::string::npos);
    }
};
