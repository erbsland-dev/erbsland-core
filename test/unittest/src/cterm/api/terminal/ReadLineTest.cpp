// Copyright (c) 2026 Tobias Erbsland - https://erbsland.dev
// SPDX-License-Identifier: Apache-2.0

#include "../../support/TerminalTestBackend.hpp"
#include "../../support/TestHelper.hpp"

#include <erbsland/cterm/impl/ReadLine.hpp>
#include <erbsland/cterm/ReadLine.hpp>
#include <erbsland/cterm/TerminalError.hpp>
#include <erbsland/EventLoop.hpp>
#include <erbsland/Literals.hpp>
#include <erbsland/LogicFailure.hpp>
#include <erbsland/TimeDelta.hpp>
#include <erbsland/TimePoint.hpp>
#include <erbsland/unittest/UnitTest.hpp>

#include <exception>
#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace erbsland::cterm::impl {

class ReadLineTestAccess final {
public:
    explicit ReadLineTestAccess(ReadLine &readLine) noexcept : _readLine{readLine} {}

public: // test clock
    static void begin(const ReadLinePtr &editor) { static_cast<ReadLine &>(*editor).startBase(); }

    static void end(const ReadLinePtr &editor) { static_cast<ReadLine &>(*editor).cancelBase(); }

    static auto step(const ReadLinePtr &editor) -> std::optional<ReadLineResult> {
        auto &source = static_cast<ReadLine &>(*editor);
        static_cast<void>(source.process(time::Milliseconds{}));
        if (source._terminalStatus) {
            return source.finishInput();
        }
        return {};
    }

    void setClock(std::function<time::TimePoint()> nowFn) { _readLine._nowFn = std::move(nowFn); }

private:
    ReadLine &_readLine;
};

}

TESTED_TARGETS(ReadLine ReadLineEventEditor)
class ReadLineTest final : public UNITTEST_SUBCLASS(TestHelper) {
private:
    using Access = erbsland::cterm::impl::ReadLineTestAccess;

    struct TestTerminal final {
        std::shared_ptr<TerminalTestBackend> backend;
        TerminalPtr terminal;
    };

    [[nodiscard]] static auto createTerminal(const int width = 20) -> TestTerminal {
        auto backend = std::make_shared<TerminalTestBackend>();
        auto terminal = std::make_shared<Terminal>(backend, block::Size{width, 25});
        return {std::move(backend), std::move(terminal)};
    }

    void requireOutputContains(const std::string &output, const std::string_view &text) {
        const auto position = output.find(text);
        REQUIRE_NOT_EQUAL(position, std::string::npos);
    }

    void requireOutputMissing(const std::string &output, const std::string_view &text) {
        const auto position = output.find(text);
        REQUIRE_EQUAL(position, std::string::npos);
    }

public:
    void testStatusClassificationAndPayloads() {
        const auto committed = ReadLineResult{ReadLineStatus::Committed, "text"_el};
        const auto cancelled = ReadLineResult{ReadLineStatus::Cancelled, erbsland::text::String{}};
        const auto timeout = ReadLineResult{ReadLineStatus::Timeout, erbsland::text::String{}};

        REQUIRE(committed.isSuccessful());
        REQUIRE(committed.isCommitted());
        REQUIRE_EQUAL(committed.data(), "text"_el);
        REQUIRE(cancelled.isFailure());
        REQUIRE(cancelled.isCancelled());
        REQUIRE(timeout.isFailure());
        REQUIRE(timeout.isTimeout());
    }

    void testEventResultsAndRestart() {
        auto testTerminal = createTerminal();
        const auto loop = erbsland::event::EventLoop::create();
        auto editor = ReadLine::create(testTerminal.terminal);
        REQUIRE_THROWS_AS(erbsland::err::LogicFailure, editor->start());
        auto results = std::vector<ReadLineResult>{};
        testTerminal.backend->_readKeyResults.push(Key{U'ä'});
        testTerminal.backend->_readKeyResults.push(Key::Enter);
        testTerminal.backend->_readKeyResults.push(Key::Escape);
        loop->invoke([&]() -> void {
            REQUIRE(&editor->events() == &editor->events());
            REQUIRE(editor->events().target() == loop);
            editor->events().onResult([&](ReadLineResult result) -> void {
                REQUIRE_FALSE(editor->isActive());
                REQUIRE_EQUAL(testTerminal.backend->_inputMode, Input::Mode::ReadLine);
                results.push_back(std::move(result));
                if (results.size() == 1U) {
                    editor->start();
                }
            });
            editor->start();
            REQUIRE(editor->isActive());
            REQUIRE(results.empty());
            REQUIRE_THROWS_AS(erbsland::err::LogicFailure, editor->start());
            REQUIRE_THROWS_AS(erbsland::err::LogicFailure, editor->waitForInput());
        });
        static_cast<void>(loop->runUntilIdle());
        REQUIRE_EQUAL(results.size(), std::size_t{2});
        REQUIRE(results[0].isCommitted());
        REQUIRE_EQUAL(results[0].data(), "ä"_el);
        REQUIRE(results[1].isCancelled());
        REQUIRE(results[1].data().isEmpty());
        const auto other = erbsland::event::EventLoop::create();
        other->invoke([&]() -> void {
            REQUIRE_THROWS_AS(erbsland::err::LogicFailure, editor->events());
            REQUIRE_THROWS_AS(erbsland::err::LogicFailure, editor->start());
        });
        REQUIRE(other->runOnce());
    }

    void testCancelAndDestroyPendingInput() {
        auto testTerminal = createTerminal();
        const auto loop = erbsland::event::EventLoop::create();
        auto editor = ReadLine::create(testTerminal.terminal);
        auto calls = 0;
        loop->invoke([&]() -> void {
            editor->events().onResult([&](ReadLineResult) -> void { ++calls; });
            editor->start();
            editor->cancel();
            editor->cancel();
            editor->start();
        });
        static_cast<void>(loop->runUntilIdle());
        REQUIRE_EQUAL(testTerminal.backend->_inputMode, Input::Mode::Key);
        const auto other = erbsland::event::EventLoop::create();
        other->invoke([&]() -> void { REQUIRE_THROWS_AS(erbsland::err::LogicFailure, editor->cancel()); });
        REQUIRE(other->runOnce());
        editor->cancel();
        REQUIRE_EQUAL(testTerminal.backend->_inputMode, Input::Mode::ReadLine);
        loop->invoke([&]() -> void { editor->start(); });
        static_cast<void>(loop->runUntilIdle());
        editor.reset();
        REQUIRE_EQUAL(testTerminal.backend->_inputMode, Input::Mode::ReadLine);
        static_cast<void>(loop->runUntilIdle());
        REQUIRE_EQUAL(calls, 0);
    }

    void testEventErrors() {
        auto testTerminal = createTerminal();
        testTerminal.backend->_isInteractive = false;
        const auto loop = erbsland::event::EventLoop::create();
        auto editor = ReadLine::create(testTerminal.terminal);
        auto errors = 0;
        loop->invoke([&]() -> void {
            editor->events().onError([&](const erbsland::err::RuntimeError &) -> void {
                REQUIRE_FALSE(editor->isActive());
                ++errors;
                editor->events().onError({});
                editor->start();
            });
            editor->start();
        });
        static_cast<void>(loop->runUntilIdle());
        REQUIRE_EQUAL(errors, 1);
        REQUIRE(loop->hasError());
        REQUIRE_THROWS_AS(erbsland::cterm::TerminalError, std::rethrow_exception(loop->takeError()));
        REQUIRE_FALSE(editor->isActive());
    }

    void testEventTimeout() {
        auto testTerminal = createTerminal();
        auto options = ReadLineOptions{};
        options.setTimeout(erbsland::time::Seconds{1});
        auto editor = std::make_shared<erbsland::cterm::impl::ReadLine>(testTerminal.terminal, options);
        auto now = erbsland::time::TimePoint{};
        Access{*editor}.setClock([&]() -> erbsland::time::TimePoint {
            const auto value = now;
            now += erbsland::time::TimeDelta::seconds(1);
            return value;
        });
        const auto loop = erbsland::event::EventLoop::create();
        auto expired = false;
        loop->invoke([&]() -> void {
            editor->events().onResult([&](ReadLineResult result) -> void { expired = result.isTimeout(); });
            editor->start();
        });
        static_cast<void>(loop->runUntilIdle());
        REQUIRE(expired);
        REQUIRE_FALSE(editor->isActive());
    }

    void testConstructionAndUnsupportedTerminals() {
        REQUIRE_THROWS_AS(erbsland::err::ParameterFailure, ReadLine::create(TerminalPtr{}, ReadLineOptions{}));

        auto testTerminal = createTerminal();
        auto options = ReadLineOptions{};
        options.setNewLineKey(Key::Enter);
        REQUIRE_THROWS_AS(erbsland::err::ParameterFailure, ReadLine::create(testTerminal.terminal, options));
        options = ReadLineOptions{};
        options.setDisplayStyle(static_cast<ReadLineDisplayStyle>(255));
        REQUIRE_THROWS_AS(erbsland::err::ParameterFailure, ReadLine::create(testTerminal.terminal, options));

        testTerminal.backend->_isInteractive = false;
        auto nonInteractive = ReadLine::create(testTerminal.terminal);
        REQUIRE_THROWS_AS(erbsland::cterm::TerminalError, nonInteractive->waitForInput());

        testTerminal.backend->_isInteractive = true;
        testTerminal.terminal->setOutputMode(Terminal::OutputMode::BlockText);
        auto plainOutput = ReadLine::create(testTerminal.terminal);
        REQUIRE_THROWS_AS(erbsland::cterm::TerminalError, plainOutput->waitForInput());
    }

    void testBlockingEditingAndUnicode() {
        auto testTerminal = createTerminal();
        testTerminal.backend->_readKeyResults.push(Key{U'a'});
        testTerminal.backend->_readKeyResults.push(Key{U'b'});
        testTerminal.backend->_readKeyResults.push(Key::Left);
        testTerminal.backend->_readKeyResults.push(Key{Key::Combined, erbsland::text::U32String{U"e\u0301"_el}});
        testTerminal.backend->_readKeyResults.push(Key::Enter);

        auto readLine = ReadLine::create(testTerminal.terminal);
        const auto result = readLine->waitForInput();

        REQUIRE(result.isCommitted());
        REQUIRE_EQUAL(
            result.data(), erbsland::text::StringConverter{erbsland::text::U32String{U"ae\u0301b"_el}}.toString());
        REQUIRE_FALSE(readLine->isActive());
        REQUIRE_EQUAL(testTerminal.backend->_inputMode, Input::Mode::ReadLine);
    }

    void testDeletionTreatsCombiningSequencesAsUnits() {
        auto testTerminal = createTerminal();
        auto options = ReadLineOptions{};
        options.setCurrentText(erbsland::text::StringConverter{erbsland::text::U32String{U"ae\u0301b"_el}}.toString());
        auto readLine = ReadLine::create(testTerminal.terminal, options);

        testTerminal.backend->_readKeyResults.push(Key::Left);
        testTerminal.backend->_readKeyResults.push(Key::Backspace);
        testTerminal.backend->_readKeyResults.push(Key::Enter);
        const auto result = readLine->waitForInput();

        REQUIRE(result.isCommitted());
        REQUIRE_EQUAL(result.data(), "ab"_el);
    }

    void testLengthAndLineLimits() {
        auto testTerminal = createTerminal();
        auto options = ReadLineOptions{};
        options.setMaximumLength(erbsland::unit::CpCount{4U});
        options.setMaximumLines(erbsland::unit::LineCount{2U});
        options.setCurrentText("ab"_el);
        auto readLine = ReadLine::create(testTerminal.terminal, options);

        testTerminal.backend->_readKeyResults.push(Key::F2);
        testTerminal.backend->_readKeyResults.push(Key{U'c'});
        testTerminal.backend->_readKeyResults.push(Key{U'd'});
        testTerminal.backend->_readKeyResults.push(Key::F2);
        testTerminal.backend->_readKeyResults.push(Key::Enter);
        const auto result = readLine->waitForInput();

        REQUIRE_EQUAL(result.data(), "ab\nc"_el);
    }

    void testSingleLineDefaultIgnoresF2() {
        auto testTerminal = createTerminal();
        testTerminal.backend->_readKeyResults.push(Key{U'a'});
        testTerminal.backend->_readKeyResults.push(Key::F2);
        testTerminal.backend->_readKeyResults.push(Key{U'b'});
        testTerminal.backend->_readKeyResults.push(Key::Enter);

        auto readLine = ReadLine::create(testTerminal.terminal);
        REQUIRE_EQUAL(readLine->waitForInput().data(), "ab"_el);
    }

    void testHistoryNavigationAndDraftRestoration() {
        auto testTerminal = createTerminal();
        auto options = ReadLineOptions{};
        options.setHistory(erbsland::text::StringList{"first"_el, "second"_el});
        options.setCurrentText("draft"_el);
        auto readLine = ReadLine::create(testTerminal.terminal, options);

        testTerminal.backend->_readKeyResults.push(Key::Up);
        testTerminal.backend->_readKeyResults.push(Key::Up);
        testTerminal.backend->_readKeyResults.push(Key::Down);
        testTerminal.backend->_readKeyResults.push(Key::Down);
        testTerminal.backend->_readKeyResults.push(Key::Enter);
        const auto result = readLine->waitForInput();

        REQUIRE_EQUAL(result.data(), "draft"_el);
    }

    void testCommittedHistoryIsReusedWithoutConsecutiveDuplicates() {
        auto testTerminal = createTerminal();
        auto readLine = ReadLine::create(testTerminal.terminal);

        testTerminal.backend->_readKeyResults.push(Key{U'x'});
        testTerminal.backend->_readKeyResults.push(Key::Enter);
        REQUIRE_EQUAL(readLine->waitForInput().data(), "x"_el);

        testTerminal.backend->_readKeyResults.push(Key::Up);
        testTerminal.backend->_readKeyResults.push(Key::Enter);
        REQUIRE_EQUAL(readLine->waitForInput().data(), "x"_el);

        testTerminal.backend->_readKeyResults.push(Key::Up);
        testTerminal.backend->_readKeyResults.push(Key::Up);
        testTerminal.backend->_readKeyResults.push(Key::Down);
        testTerminal.backend->_readKeyResults.push(Key::Enter);
        REQUIRE(readLine->waitForInput().data().isEmpty());
    }

    void testVerticalMovementUsesVisualRowsAndPreservesTheColumn() {
        auto testTerminal = createTerminal(8);
        auto options = ReadLineOptions{};
        options.setCurrentText("abcdef"_el);
        auto readLine = ReadLine::create(testTerminal.terminal, options);

        testTerminal.backend->_readKeyResults.push(Key::Up);
        testTerminal.backend->_readKeyResults.push(Key{U'X'});
        testTerminal.backend->_readKeyResults.push(Key::Enter);
        const auto result = readLine->waitForInput();

        REQUIRE_EQUAL(result.data(), "abXcdef"_el);
    }

    void testConfiguredTextAndHistoryAreNormalizedAfterAllSetters() {
        auto testTerminal = createTerminal();
        auto options = ReadLineOptions{};
        options.setCurrentText("abcd\nef"_el);
        options.setHistory(erbsland::text::StringList{"12345"_el});
        options.setMaximumLength(erbsland::unit::CpCount{4U});
        auto readLine = ReadLine::create(testTerminal.terminal, options);

        testTerminal.backend->_readKeyResults.push(Key::Up);
        testTerminal.backend->_readKeyResults.push(Key::Enter);
        const auto historyResult = readLine->waitForInput();
        REQUIRE_EQUAL(historyResult.data(), "1234"_el);

        testTerminal.backend->_readKeyResults.push(Key::Enter);
        const auto initialResult = readLine->waitForInput();
        REQUIRE_EQUAL(initialResult.data(), "abcd"_el);
    }

    void testConfiguredControlCharactersAndLineLimitAreNormalized() {
        auto testTerminal = createTerminal();
        auto options = ReadLineOptions{};
        options.setCurrentText("a\r\nb\t\nc"_el);
        options.setMaximumLines(erbsland::unit::LineCount{2U});
        testTerminal.backend->_readKeyResults.push(Key::Enter);

        const auto result = ReadLine::create(testTerminal.terminal, options)->waitForInput();

        REQUIRE_EQUAL(result.data(), "a\nb"_el);
    }

    void testDeterministicInactivityTimeoutAndActivityReset() {
        auto now = erbsland::time::TimePoint{};
        auto testTerminal = createTerminal();
        auto options = ReadLineOptions{};
        options.setTimeout(erbsland::time::Seconds{3});
        auto readLine = std::make_shared<erbsland::cterm::impl::ReadLine>(testTerminal.terminal, options);
        erbsland::cterm::impl::ReadLineTestAccess{*readLine}.setClock([&now]() noexcept { return now; });
        Access::begin(readLine);
        requireOutputContains(testTerminal.backend->output(), "[3s]");

        testTerminal.backend->clearOutput();
        now += erbsland::time::TimeDelta::seconds(2);
        REQUIRE_FALSE(Access::step(readLine).has_value());
        requireOutputContains(testTerminal.backend->output(), "[1s]");
        testTerminal.backend->clearOutput();
        testTerminal.backend->_readKeyResults.push(Key::Left);
        REQUIRE_FALSE(Access::step(readLine).has_value());
        requireOutputContains(testTerminal.backend->output(), "[3s]");
        now += erbsland::time::TimeDelta::seconds(2);
        REQUIRE_FALSE(Access::step(readLine).has_value());
        now += erbsland::time::TimeDelta::seconds(1);
        const auto result = Access::step(readLine).value();

        REQUIRE(result.isTimeout());
        REQUIRE(result.data().isEmpty());
        Access::end(readLine);
    }

    void testTimeoutCountdownAppearsAtThresholdAndCanBeDisabled() {
        auto now = erbsland::time::TimePoint{};
        auto testTerminal = createTerminal();
        auto options = ReadLineOptions{};
        options.setTimeout(erbsland::time::Seconds{30});
        options.setTimeoutDisplayThreshold(erbsland::time::Seconds{20});
        auto readLine = std::make_shared<erbsland::cterm::impl::ReadLine>(testTerminal.terminal, options);
        erbsland::cterm::impl::ReadLineTestAccess{*readLine}.setClock([&now]() noexcept { return now; });
        Access::begin(readLine);
        requireOutputMissing(testTerminal.backend->output(), "[30s]");

        testTerminal.backend->clearOutput();
        now += erbsland::time::TimeDelta::seconds(9);
        REQUIRE_FALSE(Access::step(readLine).has_value());
        requireOutputMissing(testTerminal.backend->output(), "[21s]");

        testTerminal.backend->clearOutput();
        now += erbsland::time::TimeDelta::seconds(1);
        REQUIRE_FALSE(Access::step(readLine).has_value());
        requireOutputContains(testTerminal.backend->output(), "[20s]");

        testTerminal.backend->clearOutput();
        testTerminal.backend->_readKeyResults.push(Key::Left);
        REQUIRE_FALSE(Access::step(readLine).has_value());
        requireOutputMissing(testTerminal.backend->output(), "[30s]");
        Access::end(readLine);

        auto disabledTerminal = createTerminal();
        options.setTimeout(erbsland::time::Seconds{3});
        options.setTimeoutDisplayThreshold(erbsland::time::Seconds::zero());
        auto disabled = std::make_shared<erbsland::cterm::impl::ReadLine>(disabledTerminal.terminal, options);
        erbsland::cterm::impl::ReadLineTestAccess{*disabled}.setClock([&now]() noexcept { return now; });
        Access::begin(disabled);
        requireOutputMissing(disabledTerminal.backend->output(), "[3s]");
        Access::end(disabled);
    }

    void testCursorBlinkUsesTheRenderedCursor() {
        auto now = erbsland::time::TimePoint{};
        auto testTerminal = createTerminal();
        auto readLine = std::make_shared<erbsland::cterm::impl::ReadLine>(testTerminal.terminal, ReadLineOptions{});
        erbsland::cterm::impl::ReadLineTestAccess{*readLine}.setClock([&now]() noexcept { return now; });
        Access::begin(readLine);
        requireOutputContains(testTerminal.backend->output(), "█");

        testTerminal.backend->clearOutput();
        now += erbsland::time::TimeDelta::milliseconds(800);
        REQUIRE_FALSE(Access::step(readLine).has_value());
        requireOutputMissing(testTerminal.backend->output(), "█");

        testTerminal.backend->clearOutput();
        now += erbsland::time::TimeDelta::milliseconds(800);
        REQUIRE_FALSE(Access::step(readLine).has_value());
        requireOutputContains(testTerminal.backend->output(), "█");
        Access::end(readLine);
    }

    void testCursorMovementRestartsTheVisibleBlinkPhase() {
        auto now = erbsland::time::TimePoint{};
        auto testTerminal = createTerminal();
        auto readLine = std::make_shared<erbsland::cterm::impl::ReadLine>(testTerminal.terminal, ReadLineOptions{});
        erbsland::cterm::impl::ReadLineTestAccess{*readLine}.setClock([&now]() noexcept { return now; });
        Access::begin(readLine);

        testTerminal.backend->clearOutput();
        now += erbsland::time::TimeDelta::milliseconds(800);
        REQUIRE_FALSE(Access::step(readLine).has_value());
        requireOutputMissing(testTerminal.backend->output(), "█");

        testTerminal.backend->clearOutput();
        testTerminal.backend->_readKeyResults.push(Key{U'a'});
        REQUIRE_FALSE(Access::step(readLine).has_value());
        requireOutputContains(testTerminal.backend->output(), "█");

        testTerminal.backend->clearOutput();
        now += erbsland::time::TimeDelta::milliseconds(800);
        REQUIRE_FALSE(Access::step(readLine).has_value());
        requireOutputMissing(testTerminal.backend->output(), "█");
        Access::end(readLine);
    }

    void testRenderingLayoutsPlaceholderSecretAndResize() {
        for (
            const auto style :
            {ReadLineDisplayStyle::Compact,
                ReadLineDisplayStyle::HorizontalSpace,
                ReadLineDisplayStyle::HorizontalFrame,
                ReadLineDisplayStyle::Frame}) {
            auto testTerminal = createTerminal(16);
            auto options = ReadLineOptions{};
            testTerminal.backend->_supportsColorCodes = false;
            testTerminal.backend->_supportsCursorCodes = false;
            testTerminal.backend->_supportedBlockAttributeCodes = {};
            options.setDisplayStyle(style);
            options.setTitle("Code"_el);
            options.setPlaceholder("value"_el);
            options.setCleanupEnabled(false);
            auto readLine = ReadLine::create(testTerminal.terminal, options);
            Access::begin(readLine);

            auto expected = std::string{};
            switch (style) {
            case ReadLineDisplayStyle::Compact:
                expected = erbsland::text::StringConverter{"Code            \n"
                                                           " › value        \n"_el}
                               .toStdString();
                break;
            case ReadLineDisplayStyle::HorizontalSpace:
                expected = erbsland::text::StringConverter{"Code            \n"
                                                           " › value        \n"
                                                           "                \n"_el}
                               .toStdString();
                break;
            case ReadLineDisplayStyle::HorizontalFrame:
                expected = erbsland::text::StringConverter{"─── Code ───────\n"
                                                           " › value        \n"
                                                           "────────────────\n"_el}
                               .toStdString();
                break;
            case ReadLineDisplayStyle::Frame:
                expected = erbsland::text::StringConverter{"┌─ Code ───────┐\n"
                                                           "│ › value      │\n"
                                                           "└──────────────┘\n"_el}
                               .toStdString();
                break;
            }
            REQUIRE_EQUAL(testTerminal.backend->output(), expected);
            testTerminal.backend->clearOutput();
            testTerminal.backend->_readKeyResults.push(Key{U'x'});
            REQUIRE_FALSE(Access::step(readLine).has_value());
            requireOutputContains(testTerminal.backend->output(), "x");

            testTerminal.terminal->setSize(block::Size{12, 25});
            testTerminal.backend->clearOutput();
            REQUIRE_FALSE(Access::step(readLine).has_value());
            REQUIRE_FALSE(testTerminal.backend->output().empty());
            Access::end(readLine);
        }

        auto narrowTerminal = createTerminal(6);
        narrowTerminal.backend->_supportsColorCodes = false;
        narrowTerminal.backend->_supportsCursorCodes = false;
        narrowTerminal.backend->_supportedBlockAttributeCodes = {};
        auto narrowOptions = ReadLineOptions{};
        narrowOptions.setDisplayStyle(ReadLineDisplayStyle::Frame);
        narrowOptions.setTitle("Code"_el);
        auto narrowReadLine = ReadLine::create(narrowTerminal.terminal, narrowOptions);
        Access::begin(narrowReadLine);
        const auto expectedTop = erbsland::text::StringConverter{"┌─ C ┐\n"_el}.toStdString();
        REQUIRE_EQUAL(narrowTerminal.backend->output().substr(0, expectedTop.size()), expectedTop);
        Access::end(narrowReadLine);
    }

    void testCleanupAndDestructorRestoreMode() {
        auto cleanupTerminal = createTerminal();
        {
            auto readLine = ReadLine::create(cleanupTerminal.terminal);
            Access::begin(readLine);
            cleanupTerminal.backend->clearRecordedOperations();
        }
        REQUIRE_EQUAL(cleanupTerminal.backend->_inputMode, Input::Mode::ReadLine);
        REQUIRE_FALSE(cleanupTerminal.backend->output().empty());

        auto retainedTerminal = createTerminal();
        auto options = ReadLineOptions{};
        options.setCleanupEnabled(false);
        auto readLine = ReadLine::create(retainedTerminal.terminal, options);
        Access::begin(readLine);
        retainedTerminal.backend->clearRecordedOperations();
        Access::end(readLine);
        REQUIRE_EQUAL(retainedTerminal.backend->_inputMode, Input::Mode::ReadLine);
        REQUIRE_FALSE(retainedTerminal.backend->output().empty());
    }
};
