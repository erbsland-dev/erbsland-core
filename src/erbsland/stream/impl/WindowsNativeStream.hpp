// Copyright (c) 2026 Tobias Erbsland - https://erbsland.dev
// SPDX-License-Identifier: Apache-2.0
#pragma once

#include "NativeByteStream.hpp"
#include "NativeOutputStream.hpp"
#include "WindowsNativeStream_fwd.hpp"

#include "../StreamErrorContext.hpp"

#include "../../system/impl/WindowsErrorContext.hpp"

#include <atomic>
#include <mutex>
#include <vector>

namespace erbsland::stream::impl {

/// Native byte stream wrapper for Windows handles.
/// @tested{WindowsNativeStreamTest}
class WindowsNativeStream final : public NativeOutputStream, public NativeByteStream {
    friend class WindowsNativeOperation;

public:
    /// Create a Windows native stream wrapper.
    /// @param handle The handle to wrap.
    /// @param ownership If the wrapper owns the handle.
    /// @param path The path represented by the handle, if available.
    explicit WindowsNativeStream(
        WindowsNativeHandle handle,
        NativeStreamOwnership ownership,
        text::String path = {},
        bool positioningAllowed = true);

    ~WindowsNativeStream() override;

    // defaults/deletions
    WindowsNativeStream(const WindowsNativeStream &) = delete;
    WindowsNativeStream(WindowsNativeStream &&) = delete;
    auto operator=(const WindowsNativeStream &) -> WindowsNativeStream & = delete;
    auto operator=(WindowsNativeStream &&) -> WindowsNativeStream & = delete;

public: // implements NativeOutputStream
    using StreamErrorSource::throwError;

    [[nodiscard]] auto isInteractive() const noexcept -> bool override;
    void writeBytes(std::span<const char> bytes) override;
    void writeText(const text::String &text) override;
    void flush() override;
    [[nodiscard]] auto createErrorContext() const noexcept -> StreamErrorContext override;

public: // implements NativeByteStream
    [[nodiscard]] auto initialFileSize() const noexcept -> unit::ByteCount override;
    [[nodiscard]] auto fileIdentity() const noexcept -> system::FileIdentity override;
    [[nodiscard]] auto supportsPositioning() const noexcept -> bool override;
    [[nodiscard]] auto position() const -> unit::ByteIndex override;
    auto setPosition(unit::ByteIndex position) -> unit::ByteIndex override;
    auto movePosition(StreamPositionOrigin origin, unit::ByteOffset offset) -> unit::ByteIndex override;
    void close() override;
    void abort() noexcept override;
    [[nodiscard]] auto read(mem::ByteSpan destination) -> unit::ByteCount override;
    void write(mem::ConstByteSpan bytes) override;

public:
    /// Test whether the stream still owns an open handle.
    [[nodiscard]] auto isOpen() const noexcept -> bool;

public:
    /// Get the current file size if this stream references a file.
    /// @return The file size in bytes, or zero for zero-length streams.
    /// @throws stream::StreamError If the stream is closed or size lookup fails.
    [[nodiscard]] auto fileSize() const -> unit::ByteCount;

private:
    /// Throw a stream error with a Windows error code.
    [[noreturn]] void throwError(
        text::String title, text::String description, system::impl::WindowsErrorContext::ErrorCode errorCode) const;
    /// Throw a stream error using the last Windows error.
    [[noreturn]] void throwErrorFromLastError(text::String title, text::String description) const;
    /// Write UTF-16 text to the native handle.
    void writeWideText(std::wstring_view text);
    /// Complete an asynchronous operation for a thread handle.
    void finishOperation(WindowsNativeHandle threadHandle) const noexcept;

private:
    std::atomic<WindowsNativeHandle> _handle{};                        ///< Wrapped native handle.
    NativeStreamOwnership _ownership{NativeStreamOwnership::Borrowed}; ///< Handle ownership mode.
    text::String _path;                                                ///< Stream path, when available.
    system::FileIdentity _fileIdentity;                                ///< Identity captured from the handle.
    bool _isConsole{false};                                            ///< Whether the handle is a Windows console.
    unit::ByteCount _initialFileSize{unit::ByteCount::infinite()};     ///< Regular-file size captured at construction.
    bool _supportsPositioning{false};                                  ///< Whether this handle can be positioned.
    mutable std::mutex _operationMutex;                                ///< Protects operation and deferred close state.
    mutable std::vector<WindowsNativeHandle> _operationThreads;        ///< Active operation threads.
    mutable WindowsNativeHandle _deferredCloseHandle{};                ///< Deferred owned handle.
};

}

#include "../../mem/ByteSpan.hpp"
