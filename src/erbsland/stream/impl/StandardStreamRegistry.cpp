// Copyright (c) 2026 Tobias Erbsland - https://erbsland.dev
// SPDX-License-Identifier: Apache-2.0
#include "StandardStreamRegistry.hpp"

#include "EncodedTextInputStream.hpp"
#include "NativeOutputStream.hpp"
#include "StandardInputStreamProxy.hpp"
#include "StandardStreamProxy.hpp"
#include "StandardStreamRedirectData.hpp"
#include "StandardTextOutputStream.hpp"

#include "../StreamError.hpp"

#include "../../err/LogicFailure.hpp"
#include "../../text/Literals.hpp"

namespace erbsland::stream::impl {

using namespace text::literals;

auto StandardStreamRegistry::inputProxy() -> TextInputStreamPtr {
    auto lock = std::scoped_lock{_mutex};
    if (_inputProxy == nullptr) {
        _inputProxy = std::make_shared<StandardInputStreamProxy>();
    }
    return _inputProxy;
}

auto StandardStreamRegistry::outputProxy() -> TextOutputStreamPtr {
    auto lock = std::scoped_lock{_mutex};
    if (_outputProxy == nullptr) {
        _outputProxy = std::make_shared<StandardStreamProxy>(StandardStreamSlot::Out);
    }
    return _outputProxy;
}

auto StandardStreamRegistry::errorProxy() -> TextOutputStreamPtr {
    auto lock = std::scoped_lock{_mutex};
    if (_errorProxy == nullptr) {
        _errorProxy = std::make_shared<StandardStreamProxy>(StandardStreamSlot::Err);
    }
    return _errorProxy;
}

auto StandardStreamRegistry::inputTarget() -> TextInputStreamPtr {
    auto lock = std::scoped_lock{_mutex};
    if (_inputTarget == nullptr) {
        _inputTarget = nativeInputTargetLocked();
    }
    return _inputTarget;
}

auto StandardStreamRegistry::outputTarget() -> TextOutputStreamPtr {
    auto lock = std::scoped_lock{_mutex};
    return outputTargetLocked();
}

auto StandardStreamRegistry::outputTargetLocked() -> TextOutputStreamPtr {
    if (_outputTarget == nullptr) {
        _outputTarget =
            std::make_shared<StandardTextOutputStream>(createNativeStandardOutputStream(NativeStandardStream::Out));
    }
    return _outputTarget;
}

auto StandardStreamRegistry::errorTargetLocked() -> TextOutputStreamPtr {
    if (_errorTarget == nullptr) {
        _errorTarget =
            std::make_shared<StandardTextOutputStream>(createNativeStandardOutputStream(NativeStandardStream::Err));
    }
    return _errorTarget;
}

auto StandardStreamRegistry::errorTarget() -> TextOutputStreamPtr {
    auto lock = std::scoped_lock{_mutex};
    const auto target = errorTargetLocked();
    if (target != _outputProxy) {
        return target;
    }
    const auto output = outputTargetLocked();
    if (output == _errorProxy) {
        throw StreamError{StreamErrorContext{"Cyclic standard stream redirection."_el, {}}};
    }
    return output;
}

auto StandardStreamRegistry::redirectTerminal(TextOutputStreamPtr output, TextOutputStreamPtr error)
    -> StandardStreamRedirect {
    return StandardStreamRedirect{replace(StandardStreamSlot::Terminal, {}, std::move(output), std::move(error))};
}

auto StandardStreamRegistry::replace(
    StandardStreamSlot slot, TextInputStreamPtr input, TextOutputStreamPtr output, TextOutputStreamPtr error)
    -> std::shared_ptr<StandardStreamRedirectData> {
    auto lock = std::scoped_lock{_mutex};
    if (slot == StandardStreamSlot::Terminal) {
        const auto target = errorTargetLocked();
        const auto shared = std::dynamic_pointer_cast<StandardTextOutputStream>(target) && target->isInteractive() &&
            standardOutputsShareDevice();
        slot = shared ? StandardStreamSlot::Both : StandardStreamSlot::Out;
    }
    if (slot == StandardStreamSlot::In && input == nullptr) {
        throw StreamError{StreamErrorContext{
            "Failed to replace the standard input stream."_el, "The replacement standard input stream is empty."_el}};
    }
    if ((slot == StandardStreamSlot::Out || slot == StandardStreamSlot::Both) && output == nullptr) {
        throw StreamError{StreamErrorContext{
            "Failed to replace the standard output stream."_el, "The replacement standard output stream is empty."_el}};
    }
    if ((slot == StandardStreamSlot::Err || slot == StandardStreamSlot::Both) && error == nullptr) {
        throw StreamError{StreamErrorContext{
            "Failed to replace the standard error stream."_el, "The replacement standard error stream is empty."_el}};
    }
    if (input != nullptr && input == _inputProxy) {
        throw StreamError{StreamErrorContext{
            "Failed to replace the standard input stream."_el, "The standard input proxy cannot replace itself."_el}};
    }
    if (output != nullptr && output == _outputProxy) {
        throw StreamError{StreamErrorContext{
            "Failed to replace the standard output stream."_el, "The standard output proxy cannot replace itself."_el}};
    }
    if (error != nullptr && error == _errorProxy) {
        throw StreamError{StreamErrorContext{
            "Failed to replace the standard error stream."_el, "The standard error proxy cannot replace itself."_el}};
    }

    const auto &nextOutput = output ? output : _outputTarget;
    const auto &nextError = error ? error : _errorTarget;
    if (nextOutput && nextError && nextOutput == _errorProxy && nextError == _outputProxy) {
        throw StreamError{StreamErrorContext{"Cyclic standard stream redirection."_el, {}}};
    }

    auto previousInput = _inputTarget;
    auto previousOutput = _outputTarget;
    auto previousError = _errorTarget;
    if (slot == StandardStreamSlot::In) {
        if (previousInput == nullptr) {
            previousInput = nativeInputTargetLocked();
        }
        _inputTarget = std::move(input);
    }
    if (slot == StandardStreamSlot::Out || slot == StandardStreamSlot::Both) {
        previousOutput = outputTargetLocked();
        _outputTarget = std::move(output);
    }
    if (slot == StandardStreamSlot::Err || slot == StandardStreamSlot::Both) {
        previousError = errorTargetLocked();
        _errorTarget = std::move(error);
    }
    return std::make_shared<StandardStreamRedirectData>(
        slot, std::move(previousInput), std::move(previousOutput), std::move(previousError));
}

auto StandardStreamRegistry::startSensitiveInput(const std::source_location location) -> uint64_t {
    auto lock = std::scoped_lock{_mutex};
    auto id = _nextSensitiveInputId++;
    if (id == 0U) {
        id = _nextSensitiveInputId++;
    }
    const auto wasEmpty = _sensitiveInputRequests.empty();
    _sensitiveInputRequests.emplace(id, location);
    if (wasEmpty && _nativeInputTarget != nullptr) {
        std::static_pointer_cast<EncodedTextInputStream>(_nativeInputTarget)->setSensitive(true);
    }
    return id;
}

void StandardStreamRegistry::stopSensitiveInput(const uint64_t id) {
    auto lock = std::scoped_lock{_mutex};
    if (id == 0U || _sensitiveInputRequests.erase(id) == 0U) {
        throw err::LogicFailure{"Invalid or already stopped sensitive-input token."};
    }
    if (_sensitiveInputRequests.empty() && _nativeInputTarget != nullptr) {
        std::static_pointer_cast<EncodedTextInputStream>(_nativeInputTarget)->setSensitive(false);
    }
}

auto StandardStreamRegistry::nativeInputTargetLocked() -> TextInputStreamPtr {
    if (_nativeInputTarget == nullptr) {
        auto settings = InputStreamSettings{};
        settings.setSensitive(!_sensitiveInputRequests.empty());
        _nativeInputTarget = std::make_shared<EncodedTextInputStream>(
            createNativeStandardInputStream(settings), text::StringEncoding::Utf8);
    }
    return _nativeInputTarget;
}

void StandardStreamRegistry::restore(
    const StandardStreamSlot slot,
    TextInputStreamPtr input,
    TextOutputStreamPtr output,
    TextOutputStreamPtr error) noexcept {
    auto lock = std::scoped_lock{_mutex};
    if (slot == StandardStreamSlot::In) {
        _inputTarget = std::move(input);
    }
    if (slot == StandardStreamSlot::Out || slot == StandardStreamSlot::Both) {
        _outputTarget = std::move(output);
    }
    if (slot == StandardStreamSlot::Err || slot == StandardStreamSlot::Both) {
        _errorTarget = std::move(error);
    }
}

auto standardStreamRegistry() -> StandardStreamRegistry & {
    static auto result = StandardStreamRegistry{};
    return result;
}

}
