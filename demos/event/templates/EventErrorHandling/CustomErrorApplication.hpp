// Copyright (c) 2026 Tobias Erbsland - https://erbsland.dev
// SPDX-License-Identifier: Apache-2.0
#pragma once

#include <erbsland/Application.hpp>
#include <erbsland/EventLoop.hpp>
#include <erbsland/ExitCode.hpp>

namespace demo {

/// An application starting point with explicit main-loop failure reporting.
class CustomErrorApplication : public el::Application {
public:
    using Application::Application;

protected: // customization
    /// Connect application operations and their completion callbacks before entering dispatch.
    /// Completion must call quit(); the unmodified template intentionally has no business work.
    virtual void startWork() = 0;

protected: // implement Application
    auto main() -> el::ExitCode override {
        mainEventLoop().setErrorHandler(
            [](std::exception_ptr) -> el::EventLoopErrorAction { return el::EventLoopErrorAction::Stop; });
        loop()->invoke([this]() -> void { startWork(); });
        // Direct dispatch preserves our handler; runMainEventLoop() installs the default handler.
        mainEventLoop().run();
        auto result = el::ExitCode::success();
        while (const auto error = mainEventLoop().takeError()) {
            reportError(error);
            result = el::ExitCode::failure();
        }
        mainEventLoop().setErrorHandler({});
        return result;
    }
};

}
