..
    Copyright (c) 2026 Tobias Erbsland - Erbsland DEV. https://erbsland.dev
    SPDX-License-Identifier: Apache-2.0

.. index::
    !single: Command Line Options System
    single: Options
    single: Command Line Options
    single: OptionManager
    single: OptionSet
    single: OptionModule
    single: OptionValues
    single: Application; Command Line Options
    single: Help Output; Command Line Options
    single: Command Line Options; Interactive Commands

.. _options-overview:

***********************
Options System Overview
***********************

A command needs to tell people which arguments it accepts, check what they enter and give your code values it can work
with.
You can describe an option once and use that definition for all three purposes.
The same definitions work at program startup and each time someone enters a command at an interactive prompt.

From Option Definitions to Values
=================================

The root of your command line is an :cpp:class:`Options <erbsland::options::Options>` object.
For a small tool you can register :doc:`individual options <options>` directly on it.
Each definition describes the names people can type, the kind of value you expect and the help text they will see.

As your program grows, each component can contribute an :cpp:class:`OptionSet <erbsland::options::OptionSet>` with its
own definitions and validation.
If the executable offers several commands, an :cpp:class:`OptionModule <erbsland::options::OptionModule>` groups the
sets for one command.
Global sets remain available to every command.
See :doc:`option_sets` for component callbacks and :doc:`option_modules` for dispatching commands.

The :cpp:class:`OptionManager <erbsland::options::OptionManager>` applies the active definitions to the arguments.
It converts values, fills in defaults, checks required arguments and runs validators.
On success, :cpp:class:`OptionValues <erbsland::options::OptionValues>` gives you typed access to the result.
The short name, long name and any lookup alias refer to the same value.
A lookup alias lets your code keep a familiar name even when the spelling on the command line changes.

Parsing at Application Startup
==============================

In a :doc:`procedural application <../core/procedural_applications>`,
:cpp:class:`Application <erbsland::core::Application>` manages the parser for you.
Set the program name and version in ``initialize()`` and describe the arguments in ``registerCommandLineOptions()``.
The application can then answer help and version requests and report invalid input before starting any work.

Once parsing succeeds, you can read the :doc:`parsed values <option_values>` from
:cpp:func:`optionValues() <erbsland::core::Application::optionValues>` in ``main()``.
If several parts of the program need the same setup, you can prepare them earlier in ``handleCommandLineOptions()``.
Help, version output, the module overview and parsing errors all skip this setup and the main operation.

.. erbsland-in-practice-begin:: Configuring a Spectrometer Measurement

The operator chooses an instrument and names the sample to measure.
The detector gain has a default, and taking a dark frame is optional.
Compare the generated usage line with the definitions and the values printed by the last command.

.. erbsland-demo::
    :source: option/ApplicationRegistration/main.cpp
    :exec: option/option_application --help
    :exec-2: option/option_application --version
    :exec-3: option/option_application --instrument Prisma-7 --gain 4 cristal-azul
    :sha256: 09f253006db3e576f6ed0a717306f255e59330ed6cb3cc4a9e5866bad37fecbb

.. code-block:: cpp

    /// Derive from `Application` when command line options belong to the executable lifecycle.
    ///
    /// Register options in `registerCommandLineOptions()`, then read the parsed `OptionValues` in `main()`.
    /// `Application` handles `--help`, `-h`, `--version`, option errors, and terminal rendering before your main function
    /// is called.
    class SpectrometerApp final : public el::Application {
    public:
        using Application::Application;

    protected:
        void initialize() override {
            info().setApplicationName("Prism Laboratory"_el);
            info().setApplicationVersion(el::Version{0, 8, 0});
            info().setAuthorName("Erbsland DEV"_el);
            info().setLicenseText("Apache-2.0"_el);
        }
        void registerCommandLineOptions(const el::OptionsPtr &options) override {
            options->setHelpTitle("Prism Laboratory"_el);
            options->setHelpDescription("Configures a short measurement with a bench spectrometer."_el);
            options->setHelpEpilog(
                "Please use the correct names from the manual and the research datasheet "
                "to select the instruments and samples with the command line options."_el);
            options->addOption({"-i"_el, "--instrument"_el, "instrument"_el})
                .setType(el::OptionType::Text)
                .setRequired()
                .setHelpTitle("Name of the instrument that will perform the measurement."_el);
            options->addOption({"-g"_el, "--gain"_el, "gain"_el})
                .setType(el::OptionType::Integer)
                .setDefaultValue(el::OptionInteger{2})
                .setHelpTitle("Detector gain between 1 and 9."_el);
            options->addOption({"-d"_el, "--dark-frame"_el, "dark-frame"_el})
                .setType(el::OptionType::Flag)
                .setHelpTitle("Captures a dark frame before measuring the sample."_el);
            options->addOption("sample"_el).setRequired().setHelpTitle("Sample placed in front of the instrument."_el);
        }
        [[nodiscard]] auto main() -> el::ExitCode override {
            const auto values = optionValues();
            el::io::printLine("instrument: "_el, values->getText("instrument"_el));
            el::io::printLine("sample: "_el, values->getText("sample"_el));
            el::io::printLine("gain: "_el, values->getInteger("gain"_el));
            el::io::printLine("dark frame: "_el, el::BooleanFormat::yesNo(), values->getFlag("dark-frame"_el));
            return el::ExitCode::success();
        }
    };

    /// This simple main method creates the application and lets it run the full lifecycle.
    auto main(const int argc, char *argv[]) -> int {
        auto app = SpectrometerApp{argc, argv};
        app.enableTerminal();
        return app.run();
    }

.. erbsland-demo-run::

    .. code-block:: console

        $ option/option_application --help

    .. erbsland-ansi::
        :escape-char: ␛

        ␛[0mConfigures a short measurement with a bench spectrometer.

        ␛[1mUsage:
          ␛[92;49m␛[22moption_application␛[39;49m ␛[90;49m[␛[96;49moptions␛[90;49m]␛[39;49m ␛[90;49m<␛[95;49msample␛[90;49m>

        ␛[39;49m␛[1mOptions:
          ␛[93;49m␛[22m-d␛[39;49m, ␛[96;49m--dark-frame␛[39;49m          Captures a dark frame before measuring the sample.
          ␛[93;49m-g␛[39;49m, ␛[96;49m--gain␛[39;49m ␛[90;49m<␛[92;49minteger␛[90;49m>␛[39;49m      Detector gain between 1 and 9.
          ␛[93;49m-h␛[39;49m, ␛[96;49m--help␛[39;49m[=␛[90;49m<␛[92;49mkeyword␛[90;49m>␛[39;49m]    Display this help.
          ␛[93;49m-i␛[39;49m, ␛[96;49m--instrument␛[39;49m ␛[90;49m<␛[92;49mvalue␛[90;49m>␛[39;49m  Name of the instrument that will perform the measurement.
              ␛[90;49m<␛[95;49msample␛[90;49m>␛[39;49m              Sample placed in front of the instrument.
              ␛[96;49m--version␛[39;49m             Display version information.

        Please use the correct names from the manual and the research datasheet to select the
        instruments and samples with the command line options.␛[0m

.. erbsland-demo-run::

    .. code-block:: console

        $ option/option_application --version

    .. erbsland-ansi::
        :escape-char: ␛

        ␛[0m␛[92;49mPrism Laboratory␛[39;49m 0.8.0
          Author:   Erbsland DEV
          License:  Apache-2.0␛[0m

.. erbsland-demo-run::

    .. code-block:: console

        $ option/option_application --instrument Prisma-7 --gain 4 cristal-azul

    .. erbsland-ansi::
        :escape-char: ␛

        ␛[0minstrument: Prisma-7
        sample: cristal-azul
        gain: 4
        dark frame: no␛[0m

.. erbsland-demo-end::

The help and version requests finish without taking a measurement.
In the last invocation, ``--gain 4`` overrides the default of two.
The sample comes from the positional argument, and the absent ``--dark-frame`` flag reads as false.

.. erbsland-in-practice-end::

Command Line Syntax
===================

Long names such as ``--count`` are case-insensitive.
Short names such as ``-n`` are case-sensitive.
Both accept a separate value or a value attached with ``=``.
When the value starts with a dash, attach it to the name as in ``--count=-1``.
Quoting a separate ``-1`` in the shell still leaves the parser with an argument that begins with a dash.

Flags take no value.
You can group short flags as ``-abc`` and repeat a flag to count occurrences.
A Boolean option takes an explicit value such as ``yes`` or ``no``.
The other accepted pairs are ``true`` and ``false``, ``on`` and ``off``, and ``enabled`` and ``disabled``, regardless of
ASCII letter case.
A named scalar option with :cpp:enumerator:`OptionFlag::AcceptAsFlag <erbsland::options::OptionFlag::AcceptAsFlag>` can
also appear without its value.

Positional arguments take their meaning from their order.
A standalone ``--`` ends option recognition so that even a filename starting with a dash can be a positional argument.
If you offer modules, the module name comes before ordinary options.
An empty command displays the module overview unless you select
:cpp:enumerator:`OptionParserFlag::ErrorOnMissingModule <erbsland::options::OptionParserFlag::ErrorOnMissingModule>`.

Help and Version Requests
-------------------------

The built-in ``-h``, ``--help`` and ``--version`` requests are available even before a module is selected.
The attached form ``--help=<name>`` asks for details about one subject.
The parser recognizes these requests before running the usual parsing callbacks.
See :doc:`customizing_help_output` for ways to present the generated documents.

If your command needs one of these names for its own arguments,
:cpp:enum:`OptionParserFlag <erbsland::options::OptionParserFlag>` lets you disable the corresponding built-in
request with ``DisableHelp`` or ``DisableVersion`` and register the name yourself.
If you want general help only, ``NoHelpDetails`` makes ``--help`` a flag that rejects a target.

Parsing Arguments in Your Own Code
==================================

A program that reads several commands needs to decide what happens after each one.
You might display a diagnostic and ask for another command, or send help text to a different window.
Calling :cpp:func:`OptionManager::parse() <erbsland::options::OptionManager::parse>` directly gives you an
:cpp:class:`OptionResult <erbsland::options::OptionResult>` so you can make that decision.

When the arguments are already separate, pass ``argc`` and ``argv`` or a mutable
:cpp:type:`CommandLineArguments <erbsland::core::CommandLineArguments>` list.
The first element is the executable path used in usage text.
Check the result status before reading the values.
A help or version request calls for a document, while a parsing error provides context for a diagnostic.

.. erbsland-in-practice-begin:: Recording a Laboratory Note from an Argument List

The notebook builds an argument list as it would arrive from the operating system.
The entire note occupies one element even though it contains several words.

.. erbsland-demo::
    :source: option/ManualParsing/main.cpp
    :exec: option/option_manual_parsing
    :sha256: a2442035ea3200fd2366323cf0b57265904f76a516d34b355aeee03e121436ee

.. code-block:: cpp

    /// Use `OptionManager` directly when option parsing is only one part of a larger startup flow.
    ///
    /// Manual parsing returns an `OptionResult` instead of immediately exiting or throwing.
    /// This is useful for libraries, test tools, embedded command interpreters, or applications that need to route help,
    /// version, and error documents through their own output system.
    auto createManualOptions() -> el::OptionsPtr {
        auto options = el::Options::create();
        auto info = el::ApplicationInfo{};
        info.setApplicationName("Photometry Notebook"_el);
        info.setApplicationVersion(el::Version{0, 8, 0});
        options->setApplicationInfo(info);
        options->setHelpTitle("Photometry Notebook"_el);
        options->setHelpDescription("Records a short note from a photometer measurement."_el);
        options->addOption({"-q"_el, "--quiet"_el, "quiet"_el}).setHelpTitle("Reduces progress output."_el);
        options->addOption({"-n"_el, "--note"_el, "note"_el})
            .setType(el::OptionType::Text)
            .setRequired()
            .setHelpTitle("Text of the laboratory note."_el);
        options->addOption({"-r"_el, "--repeat"_el, "repeat"_el})
            .setType(el::OptionType::Integer)
            .setDefaultValue(el::OptionInteger{1})
            .setHelpTitle("Number of times to repeat the note in the report."_el);
        return options;
    }

    auto manualParsing() -> el::ExitCode {
        auto manager = el::OptionManager{createManualOptions()};
        auto args = makeArgs({"fotometria"_el, "--note"_el, "Lectura estable en lámpara azul"_el, "--repeat=2"_el});
        const auto result = manager.parse(args);

        if (result.status() != el::OptionResultStatus::Success) {
            if (result.status() == el::OptionResultStatus::DisplayHelp) {
                el::io::printLine(manager.helpDocument(result.values()->moduleName()).toString());
            } else if (result.status() == el::OptionResultStatus::DisplayVersion) {
                el::io::printLine(manager.versionDocument(result.values()->moduleName()).toString());
            } else if (result.errorContext().has_value()) {
                el::io::printLine(
                    manager.errorDocument(result.errorContext().value(), el::DiagnosticPolicy::from(el::stdOut()))
                        .toString());
            }
            return el::ExitCode::failure();
        }

        const auto values = result.values();
        el::io::printLine("note: "_el, values->getText("note"_el));
        el::io::printLine("repetitions: "_el, values->getInteger("repeat"_el));
        el::io::printLine("quiet: "_el, el::BooleanFormat::yesNo(), values->getFlag("quiet"_el));
        return el::ExitCode::success();
    }

.. erbsland-demo-run::

    .. erbsland-ansi::
        :escape-char: ␛

        ␛[0mnote: Lectura estable en lámpara azul
        repetitions: 2
        quiet: no␛[0m

.. erbsland-demo-end::

The first element, ``fotometria``, identifies the program.
The notebook retrieves the text by its alias ``note`` and reads the repetition count as an integer.

.. erbsland-in-practice-end::

If the default output suits your application,
:cpp:func:`parseOrThrow() <erbsland::options::OptionManager::parseOrThrow>` handles display requests and returns a null
pointer for them.
It returns the parsed values on success and displays a diagnostic before throwing
:cpp:class:`OptionError <erbsland::options::OptionError>` on a parsing error.

Parsing a Line from an Interactive Prompt
-----------------------------------------

At a :doc:`terminal prompt <../cterm/input>` you receive a single string.
Pass just the arguments, without the executable name, to
:cpp:func:`parseLine() <erbsland::options::OptionManager::parseLine>`.
The manager uses the path supplied by :cpp:func:`setExecutablePath() <erbsland::options::Options::setExecutablePath>` or
a previous call to ``parse()`` for usage text.
You can handle the result just as you would for ``parse()``.
If your program uses modules, the command name still belongs at the start of the line.

Whitespace separates arguments outside single or double quotes.
A pair of empty quotes supplies an empty argument.
If someone leaves a quote open, the result reports a syntax error, so you can invite them to correct the line.

.. erbsland-in-practice-begin:: Entering the Same Note at a Prompt

The notebook can reuse its definitions and result handling.
Only the way it receives the arguments changes.

.. code-block:: cpp

    auto manager = el::OptionManager{createManualOptions()};
    manager.options()->setExecutablePath("fotometria"_el);
    const auto result = manager.parseLine(R"(--note "Lectura estable en lámpara azul" --repeat=2)"_el);

The quotation marks keep the note together.
The three arguments are ``--note``, ``Lectura estable en lámpara azul`` and ``--repeat=2``.

.. erbsland-in-practice-end::

If you only need to split the line into words,
:cpp:func:`OptionManager::tokenize() <erbsland::options::OptionManager::tokenize>` returns exactly the arguments present
in the text.
It skips option validation and throws ``OptionError`` on unfinished quoting or escaping.

Backslashes are literal by default, which preserves paths entered at a prompt.
To let a backslash escape the next character outside single quotes, enable
:cpp:enumerator:`OptionParserFlag::BackslashEscapes <erbsland::options::OptionParserFlag::BackslashEscapes>`
on the options root.
``parseLine()`` follows that setting.
For the same behavior when splitting a line yourself, pass the flags to ``tokenize()`` explicitly.
Already separated arguments keep their backslashes.

Handling Sensitive Arguments
----------------------------

When you declare an option as :cpp:enumerator:`SensitiveText <erbsland::options::OptionType::Type::SensitiveText>`, the
parser replaces its value in a mutable argument list with five asterisks before returning.
When ``Application`` owns parsing, it also masks the original native ``argv`` buffers in place, preserving their length.

``parseLine()`` leaves your original text unchanged.
If a command can contain a secret, keep that text out of logs and command history.
A separate masked prompt with :cpp:class:`ReadSecret <erbsland::cterm::ReadSecret>` lets you ask for the secret without
including it in the command at all.
