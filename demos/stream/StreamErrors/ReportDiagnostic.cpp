// Copyright (c) 2026 Tobias Erbsland - https://erbsland.dev
// SPDX-License-Identifier: Apache-2.0

#include <erbsland/Application.hpp>
#include <erbsland/StreamError.hpp>
#include <StreamDemoSupport.hpp>

namespace demo {

/// Report a stream failure with its original context and any nested causes.
void reportDiagnostic() {
    auto output = ScriptedByteOutputStream{};
    output.setFailure(true);
    try {
        output.flush();
    } catch (const el::StreamError &error) {
        el::application().reportError(error);
    }
}

}
