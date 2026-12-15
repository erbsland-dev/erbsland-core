// Copyright (c) 2026 Tobias Erbsland - https://erbsland.dev
// SPDX-License-Identifier: Apache-2.0
#include "WindowsNativeStream.hpp"

#include "BufferedByteInputStream.hpp"
#include "WindowsNativeOperation.hpp"

#include "../StreamError.hpp"

#include "../../core/impl/WindowsApi.hpp"
#include "../../err/ParameterFailure.hpp"
#include "../../system/impl/WindowsErrorContext.hpp"
#include "../../text/StringConverter.hpp"

#include <algorithm>
#include <exception>
#include <limits>
#include <utility>

namespace erbsland::stream::impl {

using namespace text;
using ErrorContext = system::impl::WindowsErrorContext;
using namespace text::literals;
using unit::ByteCount;
using unit::ByteIndex;
using unit::ByteOffset;

WindowsNativeOperation::WindowsNativeOperation(const WindowsNativeStream &stream) : _stream{stream} {
    const auto lock = std::scoped_lock{_stream._operationMutex};
    _handle = _stream._handle.load();
    if (_handle == nullptr || _handle == INVALID_HANDLE_VALUE) {
        _stream.throwError("Failed to access the native stream."_el, "The Windows native stream is closed."_el);
    }

    auto threadHandle = HANDLE{};
    const auto process = GetCurrentProcess();
    if (DuplicateHandle(process, GetCurrentThread(), process, &threadHandle, 0, FALSE, DUPLICATE_SAME_ACCESS) == 0) {
        _stream.throwErrorFromLastError(
            "Failed to prepare the native stream operation."_el, "Windows could not register the stream operation."_el);
    }
    _threadHandle = threadHandle;
    try {
        _stream._operationThreads.push_back(_threadHandle);
    } catch (...) {
        // Preserve the allocation error; no owner remains that could recover this duplicate handle.
        CloseHandle(threadHandle);
        _threadHandle = nullptr;
        throw;
    }
}

WindowsNativeOperation::~WindowsNativeOperation() {
    _stream.finishOperation(_threadHandle);
}

auto WindowsNativeStream::isInteractive() const noexcept -> bool {
    return _isConsole && _handle.load() != nullptr;
}

auto WindowsNativeStream::initialFileSize() const noexcept -> unit::ByteCount {
    return _initialFileSize;
}

auto WindowsNativeStream::createErrorContext() const noexcept -> StreamErrorContext {
    auto context = StreamErrorSource::createErrorContext();
    context.setPath(_path);
    return context;
}

void WindowsNativeStream::throwError(String title, String description, const ErrorContext::ErrorCode errorCode) const {
    auto context = createErrorContext();
    context.setTitle(std::move(title))
        .setDescription(std::move(description))
        .setPlatformContext(ErrorContext::fromErrorCode(errorCode));
    throw StreamError{std::move(context)};
}

void WindowsNativeStream::throwErrorFromLastError(String title, String description) const {
    auto context = createErrorContext();
    context.setTitle(std::move(title))
        .setDescription(std::move(description))
        .setPlatformContext(ErrorContext::fromLastError());
    throw StreamError{std::move(context)};
}

WindowsNativeStream::WindowsNativeStream(
    const WindowsNativeHandle handle,
    const NativeStreamOwnership ownership,
    String path,
    const bool positioningAllowed) :
    _handle{handle}, _ownership{ownership}, _path{std::move(path)} {
    if (_handle.load() == nullptr || _handle.load() == INVALID_HANDLE_VALUE) {
        throwError("Failed to create the native stream."_el, "The Windows native stream handle is not available."_el);
    }

    auto consoleMode = DWORD{};
    _isConsole = GetConsoleMode(static_cast<HANDLE>(_handle.load()), &consoleMode) != 0;
    const auto isDisk = GetFileType(static_cast<HANDLE>(_handle.load())) == FILE_TYPE_DISK;
    _supportsPositioning = positioningAllowed && isDisk;
    auto fileInfo = BY_HANDLE_FILE_INFORMATION{};
    if (GetFileInformationByHandle(static_cast<HANDLE>(_handle.load()), &fileInfo) != 0) {
        const auto fileIndex =
            (static_cast<uint64_t>(fileInfo.nFileIndexHigh) << 32U) | static_cast<uint64_t>(fileInfo.nFileIndexLow);
        _fileIdentity = system::FileIdentity::fromNativeValues(fileInfo.dwVolumeSerialNumber, fileIndex);
        if (isDisk && (fileInfo.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) == 0) {
            _initialFileSize = ByteCount::fromInteger(
                (static_cast<uint64_t>(fileInfo.nFileSizeHigh) << 32U) | static_cast<uint64_t>(fileInfo.nFileSizeLow));
        }
    }
}

WindowsNativeStream::~WindowsNativeStream() {
    abort();
}

auto WindowsNativeStream::fileIdentity() const noexcept -> system::FileIdentity {
    return _fileIdentity;
}

void WindowsNativeStream::writeBytes(const std::span<const char> bytes) {
    const auto operation = WindowsNativeOperation{*this};
    auto position = std::size_t{0};
    while (position < bytes.size()) {
        const auto remaining = bytes.size() - position;
        const auto chunkSize = static_cast<DWORD>(std::min<std::size_t>(remaining, std::numeric_limits<DWORD>::max()));
        auto written = DWORD{};
        const auto ok =
            WriteFile(static_cast<HANDLE>(operation.handle()), bytes.data() + position, chunkSize, &written, nullptr);
        if (ok == 0) {
            throwErrorFromLastError(
                "Failed to write to the native stream."_el, "The Windows write operation failed."_el);
        }
        if (written == 0U) {
            throwError(
                "Failed to write to the native stream."_el,
                "The Windows write operation completed without writing any data."_el);
        }
        position += written;
        if (!isOpen()) {
            return;
        }
    }
}

void WindowsNativeStream::writeText(const String &text) {
    if (!_isConsole) {
        NativeOutputStream::writeText(text);
        return;
    }
    writeWideText(StringConverter{text}.toStdWString());
}

void WindowsNativeStream::flush() {
}

auto WindowsNativeStream::isOpen() const noexcept -> bool {
    const auto handle = _handle.load();
    return handle != nullptr && handle != INVALID_HANDLE_VALUE;
}

auto WindowsNativeStream::supportsPositioning() const noexcept -> bool {
    return _supportsPositioning;
}

auto WindowsNativeStream::position() const -> ByteIndex {
    if (!_supportsPositioning) {
        throwError(
            "Failed to get the native stream position."_el,
            "The Windows native stream does not support positioning."_el);
    }
    const auto operation = WindowsNativeOperation{*this};
    const auto distance = LARGE_INTEGER{};
    auto result = LARGE_INTEGER{};
    if (SetFilePointerEx(static_cast<HANDLE>(operation.handle()), distance, &result, FILE_CURRENT) == 0) {
        throwErrorFromLastError(
            "Failed to get the native stream position."_el, "The Windows position lookup failed."_el);
    }
    return ByteIndex::fromInteger(static_cast<ByteIndex::Value>(result.QuadPart));
}

auto WindowsNativeStream::setPosition(const ByteIndex position) -> ByteIndex {
    if (!_supportsPositioning) {
        throwError(
            "Failed to set the native stream position."_el,
            "The Windows native stream does not support positioning."_el);
    }
    if (position.isNoIndex() ||
        position.toRawValue() > static_cast<ByteIndex::Value>(std::numeric_limits<LONGLONG>::max())) {
        throw err::ParameterFailure{"Stream position is outside Windows file-offset bounds.", "position"};
    }
    const auto operation = WindowsNativeOperation{*this};
    auto distance = LARGE_INTEGER{};
    distance.QuadPart = static_cast<LONGLONG>(position.toRawValue());
    auto result = LARGE_INTEGER{};
    if (SetFilePointerEx(static_cast<HANDLE>(operation.handle()), distance, &result, FILE_BEGIN) == 0) {
        throwErrorFromLastError(
            "Failed to set the native stream position."_el, "The Windows positioning operation failed."_el);
    }
    return ByteIndex::fromInteger(static_cast<ByteIndex::Value>(result.QuadPart));
}

auto WindowsNativeStream::movePosition(const StreamPositionOrigin origin, const ByteOffset offset) -> ByteIndex {
    if (!_supportsPositioning) {
        throwError(
            "Failed to move the native stream position."_el,
            "The Windows native stream does not support positioning."_el);
    }
    auto moveMethod = DWORD{FILE_BEGIN};
    switch (origin) {
    case StreamPositionOrigin::Start:
        moveMethod = FILE_BEGIN;
        break;
    case StreamPositionOrigin::Current:
        moveMethod = FILE_CURRENT;
        break;
    case StreamPositionOrigin::End:
        moveMethod = FILE_END;
        break;
    }
    const auto operation = WindowsNativeOperation{*this};
    auto distance = LARGE_INTEGER{};
    distance.QuadPart = offset.toRawValue();
    auto result = LARGE_INTEGER{};
    if (SetFilePointerEx(static_cast<HANDLE>(operation.handle()), distance, &result, moveMethod) == 0) {
        const auto error = GetLastError();
        if (error == ERROR_NEGATIVE_SEEK) {
            throw err::ParameterFailure{"Resulting stream position is negative.", "offset"};
        }
        throwError(
            "Failed to move the native stream position."_el, "The Windows positioning operation failed."_el, error);
    }
    return ByteIndex::fromInteger(static_cast<ByteIndex::Value>(result.QuadPart));
}

void WindowsNativeStream::close() {
    auto handle = WindowsNativeHandle{};
    {
        const auto lock = std::scoped_lock{_operationMutex};
        handle = _handle.exchange(nullptr);
        if (_ownership == NativeStreamOwnership::Owned && handle != nullptr && handle != INVALID_HANDLE_VALUE &&
            !_operationThreads.empty()) {
            _deferredCloseHandle = handle;
            handle = nullptr;
        }
    }
    if (_ownership == NativeStreamOwnership::Owned && handle != nullptr && handle != INVALID_HANDLE_VALUE &&
        CloseHandle(static_cast<HANDLE>(handle)) == 0) {
        throwErrorFromLastError("Failed to close the native stream."_el, "The Windows close operation failed."_el);
    }
}

void WindowsNativeStream::abort() noexcept {
    auto handle = WindowsNativeHandle{};
    {
        const auto lock = std::scoped_lock{_operationMutex};
        handle = _handle.exchange(nullptr);
        for (const auto threadHandle : _operationThreads) {
            // Cancellation is best-effort during noexcept abort and may race with normal completion.
            CancelSynchronousIo(static_cast<HANDLE>(threadHandle));
        }
        if (_ownership == NativeStreamOwnership::Owned && handle != nullptr && handle != INVALID_HANDLE_VALUE &&
            !_operationThreads.empty()) {
            _deferredCloseHandle = handle;
            handle = nullptr;
        }
    }
    if (_ownership == NativeStreamOwnership::Owned && handle != nullptr && handle != INVALID_HANDLE_VALUE) {
        // Abort is noexcept and the invalidated handle has no remaining owner that could recover it.
        CloseHandle(static_cast<HANDLE>(handle));
    }
}

auto WindowsNativeStream::read(const mem::ByteSpan destination) -> ByteCount {
    const auto operation = WindowsNativeOperation{*this};
    if (destination.empty()) {
        return ByteCount::zero();
    }
    const auto chunkSize =
        static_cast<DWORD>(std::min<std::size_t>(destination.size(), std::numeric_limits<DWORD>::max()));
    auto readCount = DWORD{};
    const auto ok =
        ReadFile(static_cast<HANDLE>(operation.handle()), destination.data(), chunkSize, &readCount, nullptr);
    if (ok == 0) {
        const auto error = GetLastError();
        if (error == ERROR_BROKEN_PIPE || error == ERROR_HANDLE_EOF) {
            return ByteCount::zero();
        }
        throwError("Failed to read from the native stream."_el, "The Windows read operation failed."_el, error);
    }
    return ByteCount::fromSizeT(readCount);
}

void WindowsNativeStream::write(const mem::ConstByteSpan bytes) {
    writeBytes(std::span<const char>{reinterpret_cast<const char *>(bytes.data()), bytes.size()});
}

auto WindowsNativeStream::fileSize() const -> ByteCount {
    const auto operation = WindowsNativeOperation{*this};
    auto fileSize = LARGE_INTEGER{};
    if (GetFileSizeEx(static_cast<HANDLE>(operation.handle()), &fileSize) == 0) {
        throwErrorFromLastError("Failed to get the native stream size."_el, "The Windows file-size lookup failed."_el);
    }
    if (fileSize.QuadPart <= 0) {
        return ByteCount::zero();
    }
    return ByteCount::fromSizeT(static_cast<std::size_t>(fileSize.QuadPart));
}

void WindowsNativeStream::writeWideText(const std::wstring_view text) {
    const auto operation = WindowsNativeOperation{*this};
    auto position = std::size_t{0};
    while (position < text.size()) {
        const auto remaining = text.size() - position;
        const auto chunkSize = static_cast<DWORD>(std::min<std::size_t>(remaining, std::numeric_limits<DWORD>::max()));
        auto written = DWORD{};
        const auto ok = WriteConsoleW(
            static_cast<HANDLE>(operation.handle()), text.data() + position, chunkSize, &written, nullptr);
        if (ok == 0) {
            throwErrorFromLastError(
                "Failed to write to the console."_el, "The Windows console write operation failed."_el);
        }
        if (written == 0U) {
            throwError(
                "Failed to write to the console."_el,
                "The Windows console write operation completed without writing any data."_el);
        }
        position += written;
        if (!isOpen()) {
            return;
        }
    }
}

void WindowsNativeStream::finishOperation(const WindowsNativeHandle threadHandle) const noexcept {
    auto handle = WindowsNativeHandle{};
    {
        const auto lock = std::scoped_lock{_operationMutex};
        const auto position = std::find(_operationThreads.begin(), _operationThreads.end(), threadHandle);
        if (position == _operationThreads.end()) {
            std::terminate();
        }
        _operationThreads.erase(position);
        if (_operationThreads.empty()) {
            handle = std::exchange(_deferredCloseHandle, nullptr);
        }
    }
    // The duplicate thread handle exists only for cancellation and cannot be recovered after this operation.
    CloseHandle(static_cast<HANDLE>(threadHandle));
    if (handle != nullptr && handle != INVALID_HANDLE_VALUE) {
        // Deferred noexcept cleanup cannot report failure and the stream handle has already been invalidated.
        CloseHandle(static_cast<HANDLE>(handle));
    }
}

auto standardOutputsShareDevice() noexcept -> bool {
    return GetStdHandle(STD_OUTPUT_HANDLE) == GetStdHandle(STD_ERROR_HANDLE);
}

auto createNativeStandardOutputStream(const NativeStandardStream stream) -> NativeOutputStreamPtr {
    switch (stream) {
    case NativeStandardStream::Out:
        return std::make_shared<WindowsNativeStream>(GetStdHandle(STD_OUTPUT_HANDLE), NativeStreamOwnership::Borrowed);
    case NativeStandardStream::Err:
        return std::make_shared<WindowsNativeStream>(GetStdHandle(STD_ERROR_HANDLE), NativeStreamOwnership::Borrowed);
    }
    throw StreamError{StreamErrorContext{
        "Failed to create the standard output stream."_el,
        "The requested Windows standard stream is not supported."_el}};
}

auto createNativeStandardInputStream(const InputStreamSettings &settings) -> ByteInputStreamPtr {
    return std::make_shared<BufferedByteInputStream>(
        std::make_shared<WindowsNativeStream>(GetStdHandle(STD_INPUT_HANDLE), NativeStreamOwnership::Borrowed),
        settings,
        true);
}

}
