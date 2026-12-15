// Copyright (c) 2026 Tobias Erbsland - https://erbsland.dev
// SPDX-License-Identifier: Apache-2.0
#pragma once

#include "../PlatformErrorContext_fwd.hpp"

#include "../../err/Diagnostic.hpp"
#include "../../text/String.hpp"

namespace erbsland::system::impl {

/// Diagnostic for a native platform error and its captured context.
/// @tested{DiagnosticTest}
class PlatformErrorDiagnostic final : public err::Diagnostic {
public:
    /// Create a diagnostic for a platform error.
    PlatformErrorDiagnostic(text::String title, PlatformErrorContextConstPtr context) noexcept;

public: // implement Diagnostic
    [[nodiscard]] auto toString(err::DiagnosticPolicy policy) const noexcept -> text::String override;

protected: // implement Diagnostic
    void buildDocument(err::ErrorDocumentBuilder &builder) const override;

private:
    text::String _title;
    PlatformErrorContextConstPtr _context;
};

}
