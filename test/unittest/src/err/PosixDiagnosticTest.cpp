// Copyright (c) 2026 Tobias Erbsland - https://erbsland.dev
// SPDX-License-Identifier: Apache-2.0

#include "../core/ApplicationTestScope.hpp"

#include <erbsland/DiagnosticPolicy.hpp>
#include <erbsland/Literals.hpp>
#include <erbsland/PlatformError.hpp>
#include <erbsland/StringConverter.hpp>
#include <erbsland/system/impl/PosixErrorContext.hpp>
#include <erbsland/TextDocument.hpp>
#include <erbsland/unittest/UnitTest.hpp>

#include <cerrno>

using namespace el::text::literals;

TESTED_TARGETS(PosixErrorContext PlatformError PlatformErrorCategory)
class PosixDiagnosticTest final : public el::UnitTest {
public:
    void testCategoryMappingAndPlatformError() {
        auto applicationScope = ApplicationTestScope<>{};
        const auto previousErrno = errno;
        errno = ENOENT;
        const auto capturedErrno = el::system::impl::PosixErrorContext::fromErrno();
        errno = previousErrno;
        const auto errorCode = capturedErrno->errorCode();
        REQUIRE_EQUAL(errorCode, ENOENT);
        const auto context = el::system::impl::PosixErrorContext::fromErrorCode(2);
        const auto category = context->category();
        REQUIRE_EQUAL(category, el::system::PlatformErrorCategory::NotFound);
        REQUIRE_EQUAL(
            el::system::impl::PosixErrorContext{EACCES}.category(),
            el::system::PlatformErrorCategory::PermissionDenied);
        REQUIRE_EQUAL(
            el::system::impl::PosixErrorContext{EEXIST}.category(), el::system::PlatformErrorCategory::AlreadyExists);
        REQUIRE_EQUAL(el::system::impl::PosixErrorContext{-1}.category(), el::system::PlatformErrorCategory::Unknown);
        REQUIRE_EQUAL(
            el::system::impl::PosixErrorContext{EAGAIN}.category(), el::system::PlatformErrorCategory::ResourceBusy);
        REQUIRE_EQUAL(
            el::system::impl::PosixErrorContext{EWOULDBLOCK}.category(),
            el::system::PlatformErrorCategory::ResourceBusy);
        const auto error = el::system::PlatformError{"Native lookup failed"_el, context};
        REQUIRE_EQUAL(error.context(), context);
        const auto text =
            el::text::StringConverter{
                error.diagnostic()->toTextDocument(el::DiagnosticPolicy::potentiallyStored()).toString()}
                .toStdString();
        const auto lookupFailedPosition = text.find("Native lookup failed");
        const auto errnoPosition = text.find("errno");
        REQUIRE_NOT_EQUAL(lookupFailedPosition, std::string::npos);
        REQUIRE_NOT_EQUAL(errnoPosition, std::string::npos);
    }
};
