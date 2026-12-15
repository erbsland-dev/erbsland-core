.. index::
    single: Logging; Choosing a Setup
    single: Application; Logging

************************
Choosing a Logging Setup
************************

A useful log tells you where a problem occurred and keeps that information available until someone can investigate.
The first goal helps you decide how to name your streams.
The second helps you choose where to send their messages.

A :cpp:class:`LogStream <erbsland::log::LogStream>` identifies the source of a message.
The :cpp:class:`LogManager <erbsland::log::LogManager>` decides which writers receive it.
You can start with a single stream and the default console output, then add names or change destinations independently
as your needs grow.

One Stream for a Single Operation
=================================

For a command that performs one operation, the person running it usually knows where the messages come from.
A timestamp, severity and short description are often enough to explain the outcome.

:cpp:class:`Application <erbsland::core::Application>` provides a root stream through
:cpp:func:`logStream() <erbsland::core::Application::logStream>`.
On first use, the application creates its manager with a default console writer.
You can keep the stream pointer for the duration of the command and let the application finish pending output when it
exits.

.. erbsland-in-practice-begin:: Reporting a Problem in the Explorer Registry

The command reports that it opened the registry and warns about an incomplete entry.
Both messages come from the same operation.

.. erbsland-demo::
    :source: log/LoggingSetups/MinimalLogging.cpp
    :exec: log/logging_setups minimal
    :sha256: 5466d0cbbb1ae4b7b89b28e19790898550987bb67dc03ddd7ae59cff640b7adf

.. code-block:: cpp

    /// Give a small command-line application one root log stream.
    ///
    /// The application creates the default console configuration lazily. Keeping the root stream is enough when the
    /// program has only one useful source of messages and readers do not need subsystem names.
    auto runMinimalLogging(const int argc, char *argv[]) -> int {
        auto app = el::Application{argc, argv};
        app.setMainFn([&app]() -> el::ExitCode {
            const auto log = app.logStream();
            log->info("Explorer registry opened."_el);
            log->warn("The route notes for 'Revontuli' are incomplete."_el);
            return el::ExitCode::success();
        });
        return app.run();
    }

.. erbsland-demo-run::

    .. erbsland-ansi::
        :escape-char: ␛

        ␛[0m2026-11-06 10:32:20Z INF - Explorer registry opened.
        2026-11-06 10:32:20Z WRN - The route notes for 'Revontuli' are incomplete.␛[0m

.. erbsland-demo-end::

The warning identifies the route that needs attention.
A component name would add little to either line.

.. erbsland-in-practice-end::

Named Streams for Components
============================

When several components report progress together, a stream name lets you follow one of them through interleaved
messages.
A stable name also gives you a way to :doc:`route messages <using_writers>` from just that component to another
destination.

Pass the application's manager to each component as you construct it.
The component can create a stream with :cpp:func:`createStream() <erbsland::log::LogManager::createStream>` and keep the
pointer for as long as it needs to log.
Choose a path that describes the component's responsibility so it stays useful when you reorganize the code.
The application still controls the destinations and can include ``{name}`` in the
:doc:`line format <configuring_line_format>` to make the paths visible.

.. erbsland-in-practice-begin:: Telling Route Updates and Supply Warnings Apart

The route catalog and supply ledger each keep a stream in ``_log``.
The application sets the line format once, before it creates either component.

.. erbsland-demo::
    :source: log/LoggingSetups/MediumLogging.cpp
    :exec: log/logging_setups medium
    :sha256: c002dd1d2393cca32d7e0be7cf21dc6f027d902ccd655b63d26f4b4eadc668c5

.. code-block:: cpp

    /// Let each component in a medium application own a stable, named stream.
    ///
    /// The application still owns and configures the manager. Components receive it during construction, create the
    /// stream that identifies their responsibility, and retain that stream as `_log` for their whole lifetime.
    class RouteCatalog final {
    public:
        explicit RouteCatalog(el::LogManager &manager) : _log{manager.createStream("guild/routes"_el)} {}

        void load() { _log->info("Loaded the route catalog for 'Revontuli'."_el); }

    private:
        el::LogStreamPtr _log;
    };

    class SupplyLedger final {
    public:
        explicit SupplyLedger(el::LogManager &manager) : _log{manager.createStream("guild/supplies"_el)} {}

        void verify() { _log->warn("Two lanterns still need fresh oil."_el); }

    private:
        el::LogStreamPtr _log;
    };

    class MediumLoggingApplication final : public el::Application {
    public:
        using Application::Application;

    protected:
        void initialize() override {
            auto lineFormat = el::LogLineFormat{};
            lineFormat.setPattern("{level} [{name}] {message}"_el);
            auto configuration = log().configuration();
            configuration.setLineFormat(std::move(lineFormat));
            log().setConfiguration(std::move(configuration));

            _routes = std::make_unique<RouteCatalog>(log());
            _supplies = std::make_unique<SupplyLedger>(log());
        }

        [[nodiscard]] auto main() -> el::ExitCode override {
            _routes->load();
            _supplies->verify();
            return el::ExitCode::success();
        }

    private:
        std::unique_ptr<RouteCatalog> _routes;
        std::unique_ptr<SupplyLedger> _supplies;
    };

    auto runMediumLogging(const int argc, char *argv[]) -> int {
        auto app = MediumLoggingApplication{argc, argv};
        return app.run();
    }

.. erbsland-demo-run::

    .. erbsland-ansi::
        :escape-char: ␛

        ␛[0mINF [guild/routes] Loaded the route catalog for 'Revontuli'.
        WRN [guild/supplies] Two lanterns still need fresh oil.␛[0m

.. erbsland-demo-end::

Both lines reach the same console.
A route for ``guild`` would accept both streams, while a route for ``guild/supplies`` could send just the ledger's
messages to another writer.

.. erbsland-in-practice-end::

Choosing Destinations for Different Readers
===========================================

Even a small service may need a record of events after its terminal closes.
Conversely, someone starting the service from a terminal needs a brief explanation if startup fails.
You can serve both readers by writing the operational history to a :doc:`file <file_writers>` and keeping recent errors
for a final console report.

Assemble the :doc:`logging configuration <configuring_logging>` during initialization, before components begin to write
messages.
It brings together the writers, their filters and any :doc:`trace sections <trace_sections>` you want to enable for a
closer look at one operation.
If the people deploying your program need to choose those settings, the application can
:doc:`read the configuration from a file <reading_configuration>`.

A Final Error Report on the Console
-----------------------------------

:cpp:func:`enableLastErrorDump() <erbsland::core::Application::enableLastErrorDump>` keeps a limited number of
recent errors in memory even if you later replace the logging configuration.
Enable it before the first operation that might fail.
By default, the application displays the collected errors when it exits with a nonzero code.
A successful run stays quiet unless you select
:cpp:enumerator:`LastErrorDumpMode::Always <erbsland::core::LastErrorDumpMode::Always>`.
You can translate the heading through the ``log.last_error_dump_title`` entry in
:cpp:class:`DisplayText <erbsland::i18n::DisplayText>`.

.. erbsland-in-practice-begin:: Reporting a Missed Checkpoint

The expedition service sends its trace, departure message and error to one file.
Only the failure needs to appear on the console.

.. erbsland-demo::
    :source: log/LoggingSetups/LargeLogging.cpp
    :exec: log/logging_setups large
    :exec-exit-code: 2
    :sha256: a54e4287b135b92ea930cc760ee64cd29c9a6ccacbda67037f44163d2091568d

.. code-block:: cpp

    /// Give a large or long-running application one deliberate logging policy.
    ///
    /// This simplified service writes its operational history to a file, enables one diagnostic trace section, and
    /// retains recent errors. Because `main()` reports failure, the retained error is repeated on the console under a
    /// localized heading while the detailed trace remains in the file.
    class LargeLoggingApplication final : public el::Application {
    public:
        using Application::Application;

    protected:
        void initialize() override {
            auto temporaryOptions = el::PathTempDirectoryOptions{};
            temporaryOptions.setPrefix("explorer-guild-"_el).setRandomLength(el::CpCount{8U});
            _temporary = el::Path::systemTempDirectoryOrThrow().operations().createTempDirectoryOrThrow(temporaryOptions);

            auto lineFormat = el::LogLineFormat{};
            lineFormat.setPattern("{level} [{name}] {message}"_el);
            auto fileOptions = el::FileLogWriterOptions{_temporary->path() / "service.log"_el};
            fileOptions.setMode(el::LogFileMode::Overwrite);

            auto configuration = el::LogConfiguration{};
            configuration.setLineFormat(std::move(lineFormat))
                .enableTraceSection(el::LogTraceSection{"route-search"_el})
                .addWriter(el::LogWriter::createForFile(fileOptions));
            log().setConfiguration(std::move(configuration));

            enableLastErrorDump();
            _log = log().createStream("guild/expedition"_el, el::LogTraceSection{"route-search"_el});
        }

        [[nodiscard]] auto main() -> el::ExitCode override {
            if (_log->traceEnabled()) {
                _log->trace("Candidate route: Turku → Jääjärvi → Majakka"_el);
            }
            _log->info("Expedition 'Revontuli' departed."_el);
            _log->error("The northern checkpoint did not answer."_el);
            return el::ExitCode{2};
        }

        void cleanup() noexcept override { log().shutdown(); }

    private:
        el::TempDirectoryPtr _temporary;
        el::LogStreamPtr _log;
    };

    auto runLargeLogging(const int argc, char *argv[]) -> int {
        auto app = LargeLoggingApplication{argc, argv};
        return app.run();
    }

.. erbsland-demo-run::

    .. erbsland-ansi::
        :escape-char: ␛

        ␛[0mRecent Error Log Entries
        ERR [guild/expedition] The northern checkpoint did not answer.␛[0m

.. erbsland-demo-end::

The application exits with code ``2`` and prints the retained checkpoint error.
The route and departure message would help someone investigating the failure, so the service keeps that context in the
file.
The demo writes to a temporary directory and explicitly shuts down logging before releasing it.
A deployed service would keep its log in a persistent directory.

.. erbsland-in-practice-end::
