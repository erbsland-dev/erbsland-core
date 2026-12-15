// Copyright (c) 2026 Tobias Erbsland - https://erbsland.dev
// SPDX-License-Identifier: Apache-2.0
#include "DiagnosticPolicy.hpp"

#include "../stream/TextOutputStream.hpp"

namespace erbsland::err {

auto DiagnosticPolicy::from(const stream::TextOutputStreamPtr &output) noexcept -> DiagnosticPolicy {
    return output && output->isInteractive() ? interactive() : potentiallyStored();
}

}
