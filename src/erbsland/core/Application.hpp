// Copyright (c) 2026 Tobias Erbsland - https://erbsland.dev
// SPDX-License-Identifier: Apache-2.0
#pragma once

#include "Application_fwd.hpp"
#include "ApplicationInfo.hpp"
#include "ApplicationPartManager.hpp"
#include "ApplicationPartTraits.hpp"
#include "CommandLineArguments.hpp"
#include "InitializeFn.hpp"
#include "LastErrorDumpMode.hpp"
#include "MainFn.hpp"

#include "impl/ApplicationData_fwd.hpp"
#include "impl/ApplicationInstanceManager_fwd.hpp"

#include "../block/Size.hpp"
#include "../cryptology/configuration/CryptologyConfiguration_fwd.hpp"
#include "../cterm/Terminal_fwd.hpp"
#include "../cterm/TerminalDocumentStyle.hpp"
#include "../cterm/TerminalFlags.hpp"
#include "../event/EventLoop_fwd.hpp"
#include "../event/EventLoopOptions.hpp"
#include "../event/EventRegistry_fwd.hpp"
#include "../event/EventTarget_fwd.hpp"
#include "../event/EventThread_fwd.hpp"
#include "../i18n/DisplayText_fwd.hpp"
#include "../log/LogManager_fwd.hpp"
#include "../log/LogStream_fwd.hpp"
#include "../options/Options_fwd.hpp"
#include "../options/OptionValues_fwd.hpp"
#include "../random/Random_fwd.hpp"
#include "../resource/Resources_fwd.hpp"
#include "../system/UserLookup_fwd.hpp"
#include "../time/TimeDelta_fwd.hpp"
#include "../unit/ExitCode.hpp"

#include <exception>
#include <memory>

namespace erbsland::core {

/// The core application framework.
/// You must create a single instance of this class or a derived class in your `main()` method.
/// @note Important Information when using Erbsland Core under Windows in DLLs
/// Be careful when creating a Windows application that static links Erbsland Core into DLLs that are used by
/// the application.
/// These DLLs do not automatically share the same `Application` instance.
/// Create an exported **not inlined** method `initializeMyDll(Application &app)` in each DLL that used Erbsland Core,
/// and call `Application::linkWith(app)` in this method. From `main()` call all these `initialize...()` methods
/// of all DLLs that use Erbsland Core, just after creating the `Application` instance.
/// Do not use `application()` or `Application::instance()` in static initialization in DLLs that link Erbsland Core.
/// @tested{ApplicationEventTest ApplicationLogTest ApplicationOptionsTest ApplicationServiceLifecycleTest}
class Application {
    friend class impl::ApplicationInstanceManager;

public:
    /// Create an application without command line arguments.
    /// Only create one instance, as the first action in your `main()` function.
    Application();
    /// Create an application from UTF-8 encoded command line arguments.
    /// Only create one instance, as the first action in your `main()` function.
    Application(int argc, char *argv[]);
    /// Create an application from wide command line arguments.
    /// Only create one instance, as the first action in your `main()` function.
    Application(int argc, wchar_t *argv[]);

    /// Destroys the application after its lifecycle has completed.
    virtual ~Application();

    // defaults/deletions
    Application(const Application &) = delete;
    auto operator=(const Application &) -> Application & = delete;
    Application(Application &&) = delete;
    auto operator=(Application &&) -> Application & = delete;

public: // methods to enable features
    /// Enable advanced terminal output with automatic lifecycle and standard-stream routing.
    /// @seedoc{/reference/core/application_framework}
    /// @param flags Terminal backend flags; ignored if the terminal is already enabled.
    void enableTerminal(cterm::TerminalFlags flags = {});
    /// Enable terminal output with an explicit initial screen size.
    /// @param size Initial size, retained when native detection is unavailable or virtual mode is selected.
    /// @param flags Terminal backend flags; repeated calls do not change an enabled terminal.
    void enableTerminal(block::Size size, cterm::TerminalFlags flags = {});
    /// Enable foreground-daemon and Windows service lifecycle integration.
    /// Call this after construction and before `run()`. Repeated calls are ignored.
    void enableServiceLifecycle();

public: // service startup feedback
    /// Report that startup is still in progress.
    /// This disables automatic readiness until `reportStartupComplete()` is called. Repeated calls report progress.
    /// Requires enabled service lifecycle support and startup that has not yet completed.
    /// @param expectedRemainingTime Positive expected time until startup completes.
    void reportStartupPending(time::TimeDelta expectedRemainingTime);
    /// Report that application startup completed.
    /// This operation is idempotent.
    /// Requires enabled service lifecycle support.
    void reportStartupComplete();

protected: // customizable methods
    /// First initialization of the application.
    /// This method is called from `run()`, before any other methods are called.
    /// @throws ApplicationError to exit the application with a message and exit code.
    virtual void initialize();
    /// Register command line options.
    /// This method is called from `run()`, before `parseCommandLine()` is called.
    /// @throws ApplicationError to exit the application with a message and exit code.
    virtual void registerCommandLineOptions(const options::OptionsPtr &options);
    /// Parse all command line options.
    /// Only override this method if you need to change the parsing of command line options!
    /// Override `handleCommandLineOptions()` to handle parsed command line values.
    /// This method is called from `run()`, before `handleCommandLineOptions()` is called.
    /// @throws options::OptionError if command line parsing failed.
    /// @throws ApplicationError to exit the application with a message and exit code.
    virtual void parseCommandLine();
    /// Validate and handle parsed command line options.
    /// Called after successful parsing, before application-part option handling and `main()`.
    /// Skipped for help, version output, module overview, and parsing errors.
    /// Does nothing by default.
    /// @param values The parsed command line options.
    /// @throws options::OptionError if validation of the parsed values fails.
    /// @throws ApplicationError to exit the application with a message and exit code.
    virtual void handleCommandLineOptions(const options::OptionValuesPtr &values);
    /// Execute the main functionality of the application.
    [[nodiscard]] virtual auto main() -> unit::ExitCode;
    /// Cleanup after the application has finished.
    /// This method is called after successful runs, but also *inside error handlers*.
    /// It runs *outside the regular event loop* and should not block the application termination
    /// longer than necessary to prevent deadlock situations.
    /// Override this method if you require cleanup tasks that run just before `run()` returns.
    virtual void cleanup() noexcept;
    /// Create and initialize the terminal instance.
    /// This method is called from `enableTerminal()`.
    /// Only override this method if you need to customize the terminal instance.
    /// @param size The requested initial screen size.
    /// @param flags The requested terminal backend flags.
    /// @return The initialized terminal.
    [[nodiscard]] virtual auto createAndInitializeTerminal(block::Size size, cterm::TerminalFlags flags)
        -> cterm::TerminalPtr;

public:
    /// Run the application lifecycle with operational-error reporting and final cleanup.
    /// @return The selected exit code, or failure after reporting a `RuntimeError`.
    /// @seedoc{/reference/core/application_framework}
    [[nodiscard]] auto run() -> int;
    /// Set the function called by the default `initialize()` implementation.
    /// Use this to customize initialization without deriving from `Application`.
    /// A derived `initialize()` override must call `Application::initialize()` to invoke this function.
    void setInitializeFn(InitializeFn initializeFn);
    /// Override the main function.
    /// Use this to set a custom main function without deriving from `Application`.
    void setMainFn(MainFn mainFn);

public: // command line options
    /// Get the global options configuration.
    [[nodiscard]] auto options() const noexcept -> const options::OptionsPtr &;
    /// Release the option configuration to free memory after startup.
    void releaseOptions() noexcept;
    /// Get mutable application information.
    [[nodiscard]] auto info() noexcept -> ApplicationInfo &;
    /// Get application information.
    [[nodiscard]] auto info() const noexcept -> const ApplicationInfo &;
    /// Get the converted command line arguments.
    [[nodiscard]] auto commandLineArguments() const noexcept -> const CommandLineArguments &;
    /// Get the option values.
    [[nodiscard]] auto optionValues() const noexcept -> const options::OptionValuesPtr &;

public: // application parts
    /// Access the lazily created application-part manager.
    [[nodiscard]] auto partManager() -> ApplicationPartManagerPtr;
    /// Register an application-part class before `run()`.
    /// @tparam T The concrete application-part class.
    template <ApplicationPartClass T>
    void registerPart() {
        partManager()->template registerPart<T>();
    }
    /// Access a prepared application part through its interface.
    /// @tparam T The abstract part interface.
    /// @return The prepared part implementing `T`.
    template <ApplicationPartInterface T>
    [[nodiscard]] auto part() -> std::shared_ptr<T> {
        return partManager()->template part<T>();
    }

public: // random numbers
    /// Get the shared random generator for non-security use.
    [[nodiscard]] auto random() -> random::Random &;
    /// Get the shared secure random generator.
    [[nodiscard]] auto secureRandom() -> random::Random &;

public: // cryptology
    /// Get the shared cryptology configuration, creating it on first use.
    [[nodiscard]] auto cryptologyConfiguration() -> cryptology::CryptologyConfiguration &;

public: // logging
    /// Access the lazily created application log manager.
    /// The first access installs the default information, warning, and error console route.
    /// @return The application-owned manager, which remains valid until application cleanup.
    [[nodiscard]] auto log() -> log::LogManager &;
    /// Access the root application log stream.
    /// This method lazily creates the same manager as `log()`.
    /// @return The root producer stream of the application log manager.
    [[nodiscard]] auto logStream() -> const log::LogStreamPtr &;
    /// Enable retaining and conditionally displaying recent error entries during final application cleanup.
    /// The writer remains persistent across later logging configuration replacements.
    /// Repeated calls update the display mode without installing another writer.
    /// @param mode Select whether a nonempty snapshot is displayed only after failure or after every run.
    void enableLastErrorDump(LastErrorDumpMode mode = LastErrorDumpMode::OnFailure);

public: // system services
    /// Access the application display texts. The returned pointer is always non-null.
    [[nodiscard]] auto displayText() const -> i18n::DisplayTextPtr;
    /// Get the shared user and group lookup service.
    [[nodiscard]] auto userLookup() -> system::UserLookup &;

public: // compiled resources
    /// Access the lazily initialized compiled-resource manager.
    [[nodiscard]] auto resources() -> const resource::Resources &;

public: // terminal access
    /// Access the application-shared terminal instance.
    /// Must be enabled via `enableTerminal()`.
    [[nodiscard]] auto terminal() const -> const cterm::TerminalPtr &;
    /// Get the style used for application-rendered system output.
    [[nodiscard]] auto systemOutputStyle() const noexcept -> const cterm::TerminalDocumentStyle &;
    /// Set the style used for application-rendered system output.
    void setSystemOutputStyle(cterm::TerminalDocumentStyle style) noexcept;

public: // error reporting
    /// Render an exception and its causes, then flush the current standard error destination.
    /// @param error The caught exception.
    /// @throws err::RuntimeError If rendering or writing fails.
    void reportError(const std::exception &error);
    /// Render a captured exception and its causes, then flush the current standard error destination.
    /// @param error The captured exception, or an empty pointer for a missing exception.
    /// @throws err::RuntimeError If rendering or writing fails.
    void reportError(const std::exception_ptr &error);

public: // event system
    /// Access the target interface of the main event loop.
    /// Use this target to post events and schedule callbacks on the main thread.
    [[nodiscard]] auto loop() -> event::EventTargetPtr;
    /// Access the event registry.
    [[nodiscard]] auto eventRegistry() -> event::EventRegistry &;
    /// Create a managed event thread.
    /// @param options Capacity and default error policies, copied into the loop. The policies must be valid.
    /// @return The new, unstarted event thread.
    [[nodiscard]] auto createEventThread(const event::EventLoopOptions &options = {}) -> event::ManagedEventThreadPtr;
    /// Quit the main event loop, and the event loops of all registered threads.
    void quit(unit::ExitCode exitCode = unit::ExitCode::success()) noexcept;

protected: // event system
    /// Access the main event loop.
    /// @note Only access the event loop if you need to manually control it from a derived application class.
    ///     The default implementation of `main()` will enter the loop and wait for events.
    [[nodiscard]] auto mainEventLoop() -> event::EventLoop &;
    /// Run the main event loop.
    /// Call this from your derived `main()` method to enter the main loop.
    /// Installs the application's default runtime-error handler, replacing any previously installed handler.
    [[nodiscard]] auto runMainEventLoop() -> unit::ExitCode;

public: // singleton handling.
    /// Get the application instance.
    [[nodiscard]] static auto instance() -> Application &;
    /// Link this application instance with another one.
    /// Only call this method from `initializeMyDll(Application &app)` methods in DLLs that static link
    /// Erbsland Core to synchronize the singleton across DLL borders.
    static auto linkWith(Application &app) -> void;

public: // library version
    /// Get the build-time library version.
    [[nodiscard]] static auto libraryVersion() noexcept -> unit::Version;
    /// Get the build-time library version text.
    [[nodiscard]] static auto libraryVersionText() noexcept -> text::String;

private:
    /// Create the temporary facade owned by the instance manager.
    explicit Application(impl::ApplicationDataPtr data);
    /// Execute initialization, main work, and cleanup inside the selected platform lifecycle.
    [[nodiscard]] auto runApplicationLifecycle() -> int;
    /// Bring a created part manager to a terminal state.
    void stopPartManager();
    /// Quit and join managed event threads, then report a retained event failure.
    void finishEventThreads();
    /// Request coordinated graceful shutdown through shared application data.
    static void requestQuit(const impl::ApplicationDataPtr &data, unit::ExitCode exitCode) noexcept;
    /// Release process integrations before the last application facade exits.
    void cleanupBeforeAppExit() noexcept;
    /// Shutdown part manager and events threads in the case of an error.
    void shutdownPartsAndEventThreadsInErrorHandler() noexcept;

protected:
    impl::ApplicationDataPtr _data; ///< Shared internal application state.
    unit::ExitCode _exitCode;       ///< Final run result used by process-lifetime cleanup features.
};

/// Access the global application instance, creating a default one on first use.
[[nodiscard]] auto application() -> Application &;

}
