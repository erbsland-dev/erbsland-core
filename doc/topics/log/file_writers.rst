.. index::
    single: Logging; File Writer
    single: Log Writers; File
    single: Log Files; Append and Overwrite
    single: Log Files; Rotation
    single: Log Files; Retention
    single: Log Files; Flushing

*********************
Writing Logs to Files
*********************

When a problem is reported hours after it occurred, you may need the messages that led up to it as much as the error
itself.
A file writer keeps those messages available after the terminal closes.
How much history you can recover depends on what happens when your application restarts, when the file grows and when
older entries move into archives.

Adding a File to Your Logging Configuration
===========================================

Choose a stable location for the active log, usually in the application's data directory or the service's state
directory.
Pass its nonempty :cpp:class:`Path <erbsland::path::Path>` to
:cpp:class:`FileLogWriterOptions <erbsland::log::FileLogWriterOptions>`.
If the working directory can change, resolve a relative path before you create the writer.
The writer creates missing parent directories and opens the file on the first write.

:cpp:func:`LogWriter::createForFile() <erbsland::log::LogWriter::createForFile>` turns the options into a writer
that you can add to your configuration with :cpp:func:`addWriter() <erbsland::log::LogConfiguration::addWriter>`.
The :doc:`route filter <using_writers>` determines which entries reach the file and the
:doc:`line format <configuring_line_format>` determines what each line contains.
The file options control how the writer manages the files on disk.

.. erbsland-in-practice-begin:: Keeping a Small Expedition Journal

The journal starts in a temporary directory so you can run the example repeatedly.
A limit of just 150 bytes lets you see rotation after a few entries.
The standalone manager shuts down before the application looks for the files.

.. erbsland-demo::
    :source: log/LoggingTopics/FileWriters.cpp
    :exec: log/logging_topics --demo FileWriters
    :sha256: 2d672727f35130221cdef1ce60c11c0973815868f9748b196b72ebd7d5b9b018

.. code-block:: cpp

    /// File writers create parent directories, recover from external file replacement, and optionally rotate archives.
    ///
    /// Append or overwrite applies to the first successful open. Size rotation uses numbered archives, while hourly,
    /// daily, and weekly rotation derive archive names from entry timestamps.
    void fileWriters() {
        auto temporaryOptions = el::PathTempDirectoryOptions{};
        temporaryOptions.setPrefix("retkikunta-"_el).setRandomLength(el::CpCount{8U});
        const auto temporary =
            el::Path::systemTempDirectoryOrThrow().operations().createTempDirectoryOrThrow(temporaryOptions);
        const auto path = temporary->path() / "guild.log"_el;

        auto writerOptions = el::FileLogWriterOptions{path};
        writerOptions.setMode(el::LogFileMode::Overwrite)
            .setRotation(el::LogFileRotation::Size)
            .setMaximumSize(el::ByteCount{150U})
            .setRetention(2U);

        auto format = el::LogLineFormat{};
        format.setPattern("{level} [{name}] {message}"_el);
        auto configuration = el::LogConfiguration{};
        configuration.setLineFormat(std::move(format)).addWriter(el::LogWriter::createForFile(writerOptions));

        const auto manager = el::LogManager::create();
        manager->setConfiguration(std::move(configuration));
        const auto log = manager->createStream("guild/journal"_el);
        log->info("Retkikunta Revontuli departed from the cedar gate."_el);
        log->info("The first camp was established beside Jääjärvi."_el);
        log->warn("Fresh snowfall covered the eastern trail markers."_el);
        log->info("The expedition returned with a complete route sketch."_el);
        manager->shutdown();

        el::io::printLine("Active log exists: "_el, el::BooleanFormat::yesNo(), path.info().exists());
        el::io::printLine(
            "First archive exists: "_el, el::BooleanFormat::yesNo(), path.withStem("guild.1"_el).info().exists());
    }

.. erbsland-demo-run::

    .. erbsland-ansi::
        :escape-char: ␛

        ␛[0mActive log exists: yes
        First archive exists: yes␛[0m

.. erbsland-demo-end::

The newest entries are in ``guild.log``.
The writer moved earlier entries to ``guild.1.log`` in the same directory, keeping the file extension intact.

.. erbsland-in-practice-end::

Reading a Log While the Application Runs
----------------------------------------

Log calls return while accepted messages may still be waiting to reach the file.
If you need the latest entries for a diagnostic report, call
:cpp:func:`flush() <erbsland::log::LogManager::flush>` on the manager before opening the log for reading.
The manager processes entries accepted through that call and asks each active writer to flush before returning.
The manager stays available for further messages.

On an event loop, :cpp:func:`flushAsync() <erbsland::log::LogManager::flushAsync>` lets you begin the report in a
callback while the loop continues to handle other work.
Keep the target loop running until the callback arrives.
In either case, later entries can still change the file or cause rotation.
If the report covers a period that spans a rotation, include the relevant archives too.

When you need the finished files, :cpp:func:`shutdown() <erbsland::log::LogManager::shutdown>` ends logging and closes
the writers.
:cpp:class:`Application <erbsland::core::Application>` handles this for its own manager.
If you own a standalone manager, shut it down before moving the completed files.
Allow enough time for the queue to drain within the :doc:`shutdown deadline <configuring_manager_options>`.

Keeping or Replacing an Earlier Run
===================================

For a service, the last few entries before a restart often explain the first entries after it.
The default mode, :cpp:enumerator:`Append <erbsland::log::LogFileMode::Value::Append>`, keeps both runs together.

For a report that should describe only the current run, select
:cpp:enumerator:`Overwrite <erbsland::log::LogFileMode::Value::Overwrite>` with
:cpp:func:`setMode() <erbsland::log::FileLogWriterOptions::setMode>`.
This replaces existing content on the first successful open.
If the writer has to reopen the file later, it appends so you keep the entries already written during this run.

.. erbsland-in-practice-begin:: Finding the Previous Run in Two Files

Both files begin with the same line, ``Earlier run``.
To compare the two modes, the example writes directly to each writer and closes it before checking the contents.

.. erbsland-demo::
    :source: log/LoggingTopics/FileWriterOptions.cpp
    :show: f:fileWriterModes
    :exec: log/logging_topics --demo FileWriterModes
    :sha256: 81c5370792bfd16262c438ba6df65d341a909abd144d8d88b035ff07543a6a9a

.. code-block:: cpp

    void fileWriterModes() {
        const auto temporary = createFileWriterDemoDirectory();
        const auto appendPath = temporary->path() / "append.log"_el;
        const auto overwritePath = temporary->path() / "overwrite.log"_el;
        appendPath.content().writeTextOrThrow("Earlier run\n"_el);
        overwritePath.content().writeTextOrThrow("Earlier run\n"_el);

        const auto appendWriter = el::LogWriter::createForFile(el::FileLogWriterOptions{appendPath});
        writeFileDemoLine(appendWriter, el::Timestamp::now(), "Current run"_el);
        appendWriter->close();

        auto overwriteOptions = el::FileLogWriterOptions{overwritePath};
        overwriteOptions.setMode(el::LogFileMode::Overwrite);
        const auto overwriteWriter = el::LogWriter::createForFile(overwriteOptions);
        writeFileDemoLine(overwriteWriter, el::Timestamp::now(), "Current run"_el);
        overwriteWriter->close();

        const auto yesNo = el::BooleanFormat::yesNo();
        el::io::printLine(
            "Append preserved earlier content   : "_el,
            yesNo,
            appendPath.content().readTextOrThrow().contains("Earlier run"_el));
        el::io::printLine(
            "Overwrite preserved earlier content: "_el,
            yesNo,
            overwritePath.content().readTextOrThrow().contains("Earlier run"_el));
    }

.. erbsland-demo-run::

    .. erbsland-ansi::
        :escape-char: ␛

        ␛[0mAppend preserved earlier content   : yes
        Overwrite preserved earlier content: no␛[0m

.. erbsland-demo-end::

Only the file opened with the default mode still contains the original line.

.. erbsland-in-practice-end::

Choosing When to Rotate a Log
=============================

Rotation moves the current contents to an archive and leaves the active path available for new entries.
:cpp:func:`setRotation() <erbsland::log::FileLogWriterOptions::setRotation>` lets you organize archives by time or
limit the size of each file.
The default, :cpp:enumerator:`None <erbsland::log::LogFileRotation::Value::None>`, leaves the file in place.
That suits short runs and deployments where an external collector already manages the log.

Finding Entries by Date
-----------------------

When you usually know when a problem occurred, a date in the archive name helps you find the right file.
The writer uses the UTC timestamp of each entry, so a change in local daylight saving time leaves the boundaries
unchanged.
The first entry in a new period starts a fresh file.
The archive takes its name from the previous period.

:cpp:enumerator:`Hourly <erbsland::log::LogFileRotation::Value::Hourly>` adds ``YYYY-MM-DD-HH`` to the file stem,
:cpp:enumerator:`Daily <erbsland::log::LogFileRotation::Value::Daily>` adds ``YYYY-MM-DD``, and
:cpp:enumerator:`Weekly <erbsland::log::LogFileRotation::Value::Weekly>` uses the date of the week's first day.

.. erbsland-in-practice-begin:: The First Entry After Midnight

The journal receives one entry on the evening of September 1 and another the next morning.
Supplying both timestamps directly lets you see a day change in one run.

.. erbsland-demo::
    :source: log/LoggingTopics/FileWriterOptions.cpp
    :show: f:fileWriterRotation
    :exec: log/logging_topics --demo FileWriterRotation
    :sha256: 245f46da17bc0250a38e1b0355c0cedfdefbb5f8f053661a4220fb700a74f6ac

.. code-block:: cpp

    void fileWriterRotation() {
        const auto temporary = createFileWriterDemoDirectory();
        const auto path = temporary->path() / "guild.log"_el;
        auto options = el::FileLogWriterOptions{path};
        options.setMode(el::LogFileMode::Overwrite).setRotation(el::LogFileRotation::Daily);
        const auto writer = el::LogWriter::createForFile(options);

        writeFileDemoLine(
            writer,
            el::Timestamp{el::Date::fromYearMonthDay(2026, 9, 1), el::Time{el::Hour{18}, el::Minute{0}}},
            "First day"_el,
            1U);
        writeFileDemoLine(
            writer,
            el::Timestamp{el::Date::fromYearMonthDay(2026, 9, 2), el::Time{el::Hour{7}, el::Minute{0}}},
            "Second day"_el,
            2U);
        writer->close();

        const auto archive = path.withStem("guild.2026-09-01"_el);
        el::io::printLine("Daily archive: "_el, archive.name());
        el::io::printLine("Archive exists: "_el, el::BooleanFormat::yesNo(), archive.info().exists());
    }

.. erbsland-demo-run::

    .. erbsland-ansi::
        :escape-char: ␛

        ␛[0mDaily archive: guild.2026-09-01.log
        Archive exists: yes␛[0m

.. erbsland-demo-end::

The second entry goes into ``guild.log``.
The date in ``guild.2026-09-01.log`` tells you where to look for the evening entry.

.. erbsland-in-practice-end::

Limiting the Size of Each File
------------------------------

When disk space is the main constraint, :cpp:enumerator:`Size <erbsland::log::LogFileRotation::Value::Size>` rotates the
active file before another complete line would take it over the limit.
:cpp:func:`setMaximumSize() <erbsland::log::FileLogWriterOptions::setMaximumSize>` accepts a positive
:cpp:type:`ByteCount <erbsland::unit::ByteCount>` and defaults to 10 MiB.
The total includes any existing content, the formatted text and the line breaks.

A single oversized line stays intact even if it fills more than the entire allowance for an empty file.
If you also need to limit individual messages, see
:cpp:func:`setMaximumMessageBytes() <erbsland::log::LogManagerOptions::setMaximumMessageBytes>`.

.. erbsland-in-practice-begin:: Keeping Each Observation on One Line

Each observation fits within 24 bytes on its own.
Together they exceed the limit.

.. erbsland-demo::
    :source: log/LoggingTopics/FileWriterOptions.cpp
    :show: f:fileWriterMaximumSize
    :exec: log/logging_topics --demo FileWriterMaximumSize
    :sha256: fb54184b3526b2377d5ba47fe688e72743c1e8aaf7b4c84ebaee875c9d473bff

.. code-block:: cpp

    void fileWriterMaximumSize() {
        const auto temporary = createFileWriterDemoDirectory();
        const auto path = temporary->path() / "guild.log"_el;
        auto options = el::FileLogWriterOptions{path};
        options.setMode(el::LogFileMode::Overwrite)
            .setRotation(el::LogFileRotation::Size)
            .setMaximumSize(el::ByteCount{24U});
        const auto writer = el::LogWriter::createForFile(options);

        writeFileDemoLine(writer, el::Timestamp::now(), "First observation"_el, 1U);
        writeFileDemoLine(writer, el::Timestamp::now(), "Second observation"_el, 2U);
        writer->close();

        el::io::printLine(
            "Rotation created guild.1.log: "_el, el::BooleanFormat::yesNo(), path.withStem("guild.1"_el).info().exists());
    }

.. erbsland-demo-run::

    .. erbsland-ansi::
        :escape-char: ␛

        ␛[0mRotation created guild.1.log: yes␛[0m

.. erbsland-demo-end::

The first observation is now in ``guild.1.log`` and the second starts a fresh ``guild.log``.

.. erbsland-in-practice-end::

How Many Archives to Keep
-------------------------

:cpp:func:`setRetention() <erbsland::log::FileLogWriterOptions::setRetention>` controls the number of archives
you keep in addition to the active file.
The default is seven.
A limit of zero discards the previous contents at each rotation.

With size rotation, the most recent archive has the number ``1``.
Each rotation moves the numbered archives up one place, replacing the oldest when the available places are full.
These numbers let the writer continue the sequence across restarts.

Time-based rotation counts only archives created during the lifetime of the writer.
If you need to enforce an age or space limit across service restarts, arrange for an external cleanup policy to cover
earlier dated archives.

.. erbsland-in-practice-begin:: Keeping the Two Most Recent Archives

The limit here leaves room for one entry per file.
Four entries cause three rotations.

.. erbsland-demo::
    :source: log/LoggingTopics/FileWriterOptions.cpp
    :show: f:fileWriterRetention
    :exec: log/logging_topics --demo FileWriterRetention
    :sha256: 4d1124f76828a22e5989f924509160959ad146864f4720707401630ec1486517

.. code-block:: cpp

    void fileWriterRetention() {
        const auto temporary = createFileWriterDemoDirectory();
        const auto path = temporary->path() / "guild.log"_el;
        auto options = el::FileLogWriterOptions{path};
        options.setMode(el::LogFileMode::Overwrite)
            .setRotation(el::LogFileRotation::Size)
            .setMaximumSize(el::ByteCount{12U})
            .setRetention(2U);
        const auto writer = el::LogWriter::createForFile(options);

        for (auto sequence = uint64_t{1U}; sequence <= 4U; ++sequence) {
            writeFileDemoLine(writer, el::Timestamp::now(), "Entry 0001"_el, sequence);
        }
        writer->close();

        const auto yesNo = el::BooleanFormat::yesNo();
        el::io::printLine("guild.1.log exists: "_el, yesNo, path.withStem("guild.1"_el).info().exists());
        el::io::printLine("guild.2.log exists: "_el, yesNo, path.withStem("guild.2"_el).info().exists());
        el::io::printLine("guild.3.log exists: "_el, yesNo, path.withStem("guild.3"_el).info().exists());
    }

.. erbsland-demo-run::

    .. erbsland-ansi::
        :escape-char: ␛

        ␛[0mguild.1.log exists: yes
        guild.2.log exists: yes
        guild.3.log exists: no␛[0m

.. erbsland-demo-end::

The fourth entry is in the active file, the third in ``guild.1.log`` and the second in ``guild.2.log``.
The first has already been discarded.

.. erbsland-in-practice-end::

External File Rotation
======================

An external collector may rename the active file and create a replacement at the same path.
For a short time, writes can still reach the renamed file.
The writer periodically checks the active path as it writes.
When it detects a missing or replaced file, it reopens the configured path in append mode.
Your application can continue using the same streams throughout.

Detecting File Writer Failures
==============================

A full volume or an unwritable directory can interrupt writing, rotation or flushing.
The writer closes the stream and retries on subsequent writes, allowing more time between attempts as long as the
problem persists.
Recovery lets future entries reach the file.
Entries lost during the interruption are not replayed.

A completed flush tells you when the manager finished attempting delivery.
It cannot guarantee that every entry reached disk.
The manager counts writer errors in
:cpp:member:`writerFailures <erbsland::log::LogManagerStatistics::writerFailures>`.
Compare :cpp:func:`statistics() <erbsland::log::LogManager::statistics>` before and after the operation to detect an
increase.
The counter covers all writers, so a change alone cannot identify the failed destination.
For critical errors, a second :doc:`destination <using_writers>` can keep the failure visible even when the log
directory is unavailable.
