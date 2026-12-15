// Copyright (c) 2026 Tobias Erbsland - https://erbsland.dev
// SPDX-License-Identifier: Apache-2.0
#pragma once

#include "ReadLineBase.hpp"

#include "../ReadSecret.hpp"

#include <array>
#include <utility>

namespace erbsland::cterm::impl {

/// Secret terminal editor with fixed protected character storage and a bullet-only display mask.
/// @tested{ReadSecretTest}
class ReadSecret final : public ReadLineBase, public cterm::ReadSecret {
private:
    /// Stores sanitized secret-line options and the capped length.
    struct PreparedOptions final {
        ReadLineOptions options;
        unit::CpCount maximumLength;
    };

public:
    /// Create a protected terminal secret editor.
    /// @param terminal The terminal used for input and display.
    /// @param options The secret editor options.
    ReadSecret(TerminalPtr terminal, ReadLineOptions options);
    ~ReadSecret() override;

public: // implement cterm::ReadSecret
    [[nodiscard]] auto waitForInput() -> ReadLineResult override { return waitForInputBase(); }
    [[nodiscard]] auto events() -> ReadLineEventEditor & override {
        if (!ownerLoop()) {
            bindOwnerLoop(event::currentLoop());
        }
        verifyCurrentOwnerLoop();
        return eventsBase(shared_from_this());
    }
    void start() override { startAsync(events()); }
    void cancel() override { cancelAsync(); }
    [[nodiscard]] auto isActive() const noexcept -> bool override { return isActiveBase(); }

private:
    /// Create a protected editor from sanitized options.
    /// @param terminal The terminal used for input and display.
    /// @param prepared The validated secret editor options.
    ReadSecret(TerminalPtr terminal, PreparedOptions prepared);
    /// Validate and sanitize options for protected secret input.
    [[nodiscard]] static auto prepareOptions(ReadLineOptions options) -> PreparedOptions;

private: // implement ReadLineBase storage
    void resetText() override;
    void discardText() noexcept override;
    void commitText() override;
    [[nodiscard]] auto displayText() const noexcept -> const text::U32StringEditor & override { return _mask; }
    [[nodiscard]] auto insertKeyText(const Key &key, unit::CpIndex index) -> unit::CpCount override;
    [[nodiscard]] auto insertNewLine(unit::CpIndex index) -> bool override;
    void eraseText(unit::CpIndex index, unit::CpCount length) noexcept override;
    [[nodiscard]] auto previousUnitStart(unit::CpIndex index) const noexcept -> unit::CpIndex override;
    [[nodiscard]] auto nextUnitEnd(unit::CpIndex index) const noexcept -> unit::CpIndex override;

private:
    /// Erase a character range from protected storage.
    void eraseCharacters(std::size_t begin, std::size_t count) noexcept;
    [[nodiscard]] auto takeCommittedText() -> text::String override { return std::exchange(_committed, {}); }
    void purgePendingInput() noexcept override;

private:
    std::array<text::Char, 1024U> _characters{}; ///< Fixed protected code-point storage.
    std::size_t _length{};                       ///< Active protected code points.
    unit::CpCount _maximumLength;                ///< Effective capped maximum.
    text::U32StringEditor _mask;                 ///< Ordinary bullet-only display representation.
    text::String _committed;                     ///< Marked committed result.
};

}
