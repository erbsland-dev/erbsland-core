// Copyright (c) 2026 Tobias Erbsland - https://erbsland.dev
// SPDX-License-Identifier: Apache-2.0

#include "../core/ApplicationTestScope.hpp"
#include "../i18n/DisplayTextTestLayer.hpp"

#include <erbsland/DiagnosticPolicy.hpp>
#include <erbsland/DisplayText.hpp>
#include <erbsland/ErrorDocumentBuilder.hpp>
#include <erbsland/Literals.hpp>
#include <erbsland/TextNode.hpp>
#include <erbsland/unittest/UnitTest.hpp>

#include <string>

using namespace el::text::literals;

TESTED_TARGETS(ErrorDocumentBuilder DiagnosticPolicy)
class ErrorDocumentBuilderTest final : public el::UnitTest {
public:
    void testLazySourceExcerpt() {
        for (const auto policy : {el::DiagnosticPolicy::interactive(), el::DiagnosticPolicy::potentiallyStored()}) {
            auto builder = el::ErrorDocumentBuilder{policy};
            auto invoked = false;
            builder.appendSourceExcerpt([&](el::TextDocument &document) -> void {
                invoked = true;
                document.addParagraph()->addText("input"_el);
            });
            REQUIRE_EQUAL(invoked, policy.includeSourceExcerpts());
            REQUIRE_EQUAL(builder.takeDocument().toString().contains("input"_el), policy.includeSourceExcerpts());
        }
    }

    void testMarkedFieldsStayMaskedForInteractiveOutput() {
        auto scope = ApplicationTestScope<>{};
        auto text = el::String{"private value"_el};
        text.markAsSensitive();
        auto builder = el::ErrorDocumentBuilder{el::DiagnosticPolicy::interactive()};
        builder.addTitle(text, text);
        builder.addSection(text);
        builder.addSource(text, text, {});
        const auto rendered = builder.takeDocument().toString();
        REQUIRE(rendered.contains("***"_el));
        REQUIRE_FALSE(rendered.contains(text));
    }

    void testInitialDocumentAndRootAccess() {
        auto applicationScope = ApplicationTestScope<>{};
        auto builder = el::err::ErrorDocumentBuilder{el::DiagnosticPolicy::potentiallyStored()};
        builder.addTitle("Failure"_el, "Detailed description."_el);
        builder.root()->addParagraph()->addText("Custom details."_el);
        auto document = builder.takeDocument();

        const auto rootStyle = document.root()->style();
        REQUIRE_EQUAL(rootStyle, "error"_el);
        const auto text = document.toString();
        REQUIRE(text.contains("Failure"_el));
        REQUIRE(text.contains("Detailed description."_el));
        REQUIRE(text.contains("Custom details."_el));
    }

    void testUnknownTitleAndSourceFields() {
        auto applicationScope = ApplicationTestScope<>{};
        auto map = DisplayTextTestLayer{
            {""_el, "unknown_error"_el, "Unspecified Failure"_el},
        };
        auto builder = el::err::ErrorDocumentBuilder{el::DiagnosticPolicy::potentiallyStored()};
        builder.addTitle({}, {});
        builder.addSource(
            "configuration"_el,
            "/tmp/app.conf"_el,
            {el::unit::LineIndex{1U}, el::unit::ColumnIndex{2U}, el::unit::CpIndex{3U}});
        const auto text = builder.takeDocument().toString();

        REQUIRE(text.contains("Unspecified Failure"_el));
        REQUIRE(text.contains("Error Source"_el));
        REQUIRE(text.contains("Source:"_el));
        REQUIRE(text.contains("configuration"_el));
        REQUIRE(text.contains("Path:"_el));
        REQUIRE(text.contains("/tmp/app.conf"_el));
        REQUIRE(text.contains("Line:"_el));
        REQUIRE(text.contains("Column:"_el));
        REQUIRE(text.contains("Position:"_el));
    }

    void testEmptySourceAddsNothing() {
        auto applicationScope = ApplicationTestScope<>{};
        auto builder = el::err::ErrorDocumentBuilder{el::DiagnosticPolicy::potentiallyStored()};
        builder.addTitle("Failure"_el);
        builder.addSource({}, {}, {});
        REQUIRE_FALSE(builder.takeDocument().toString().contains("Error Source"_el));
    }
};
