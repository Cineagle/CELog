export module Clg.Test.ColoredLogger;
export import Clg.Logger;

export import Clg.InfoEntry;
export import Clg.WarningEntry;
export import Clg.ErrorEntry;

export import Clg.TimePointField;
export import Clg.LoggerNameField;
export import Clg.TypeField;
export import Clg.ThreadIDField;
export import Clg.MessageField;
export import Clg.ErrorCodeField;

export import Clg.FileStringOutput;
export import Clg.ConsoleStringOutput;
export import Clg.DebugStringOutput;

export import std;


export namespace Clg::Test
{
    class ColoredLogger :
        public
            Logger<
                InfoEntry<
                    TimePointField, TypeField, LoggerNameField,
                    ThreadIDField, MessageField
                >,
                WarningEntry<
                    TimePointField, MessageField
                >,
                ErrorEntry<
                    TimePointField, MessageField, ErrorCodeField
                >
            >
    {
    public:
        ColoredLogger(
            StringLike auto&& loggerName,
            ForwardedAs<std::shared_ptr<ExceptionQueue>> auto&& exceptionQueue,
            const Queue::Scheme queueScheme,
            const std::size_t queueCapacity);
    public:
        static std::shared_ptr<ColoredLogger> create(
            StringLike auto&& loggerName,
            ForwardedAs<std::shared_ptr<ExceptionQueue>> auto&& exceptionQueue,
            const Queue::Scheme queueScheme = Queue::Scheme::Bound,
            const std::size_t queueCapacity = 1024);

        void changeInfoEntryStyle() &;
    private:
        void createOutputs() &;
        void tune() &;
        void tuneInfoEntry() &;
        void tuneWarningEntry() &;
        void tuneErrorEntry() &;
    private:
        std::shared_ptr<Output<>> console_;
        std::shared_ptr<Output<>> file_;
        std::shared_ptr<Output<>> debug_;
    };
}

namespace Clg::Test
{
    ColoredLogger::ColoredLogger(
        StringLike auto&& loggerName,
        ForwardedAs<std::shared_ptr<ExceptionQueue>> auto&& exceptionQueue,
        const Queue::Scheme queueScheme, 
        const std::size_t queueCapacity) :

            Logger<
                InfoEntry<
                    TimePointField, TypeField, LoggerNameField,
                    ThreadIDField, MessageField
                >,
                WarningEntry<
                    TimePointField, MessageField
                >,
                ErrorEntry<
                    TimePointField, MessageField, ErrorCodeField
                >
            >{ std::forward<decltype(loggerName)>(loggerName),
               std::forward<decltype(exceptionQueue)>(exceptionQueue), queueScheme, queueCapacity }
    {
        createOutputs();
        tune();
    }

    std::shared_ptr<ColoredLogger> ColoredLogger::create(
        StringLike auto&& loggerName, 
        ForwardedAs<std::shared_ptr<ExceptionQueue>> auto&& exceptionQueue,
        const Queue::Scheme queueScheme,
        const std::size_t queueCapacity)
    {
        return std::make_shared<ColoredLogger>(
            std::forward<decltype(loggerName)>(loggerName),
            std::forward<decltype(exceptionQueue)>(exceptionQueue),
            queueScheme, queueCapacity
        );
    }

    void ColoredLogger::createOutputs() & {
        console_ = ConsoleStringOutput::create(
            ConsoleDesc{
                .consoleTitle{ L"ColoredLogger" },
                .fontFaceName{ L"Cascadia Mono" },
                .vtEnabled{ true }
            }
        );

        file_ = FileStringOutput::create("ColoredLogger.txt",
            FileStringOutput::PathType::Relative);

        debug_ = DebugStringOutput::create();
    }

    void ColoredLogger::tune() & {
        tuneInfoEntry();
        tuneWarningEntry();
        tuneErrorEntry();
    }

    void ColoredLogger::tuneInfoEntry() & {
        const auto entry = static_cast<InfoEntry<TimePointField, TypeField, LoggerNameField,
            ThreadIDField, MessageField>*>(this);

        entry->TimePointField::enable();
        entry->TypeField::enable();
        entry->LoggerNameField::enable();
        entry->ThreadIDField::enable();
        entry->MessageField::enable();

        entry->TimePointField::padding(Padding{ .spaceAfter{ 2 } });
        entry->TypeField::padding(Padding{ .spaceAfter{ 2 } });
        entry->LoggerNameField::padding(Padding{ .spaceAfter{ 2 } });
        entry->ThreadIDField::padding(Padding{ .spaceAfter{ 2 } });
        entry->MessageField::padding(Padding{ .breakAfter{ 1 } });

        {
            const auto field = static_cast<TimePointField*>(entry);
            const auto vtSequence = static_cast<VTSequence*>(field);
            vtSequence->enable();
        }
        {
            const auto field = static_cast<TypeField*>(entry);
            const auto vtSequence = static_cast<VTSequence*>(field);
            vtSequence->enable();
        }
        {
            const auto field = static_cast<LoggerNameField*>(entry);
            const auto vtSequence = static_cast<VTSequence*>(field);
            vtSequence->enable();
        }
        {
            const auto field = static_cast<ThreadIDField*>(entry);
            const auto vtSequence = static_cast<VTSequence*>(field);
            vtSequence->enable();
        }
        {
            const auto field = static_cast<MessageField*>(entry);
            const auto vtSequence = static_cast<VTSequence*>(field);
            vtSequence->enable();
        }

        entry->OutputManager::outputs(file_, console_);
    }

    void ColoredLogger::tuneWarningEntry() & {
        const auto entry = static_cast<WarningEntry<TimePointField, MessageField>*>(this);

        entry->TimePointField::enable();
        entry->MessageField::enable();

        entry->TimePointField::padding(Padding{ .spaceAfter{ 2 } });
        entry->MessageField::padding(Padding{ .breakAfter{ 1 } });

        {
            const auto field = static_cast<TimePointField*>(entry);
            const auto vtSequence = static_cast<VTSequence*>(field);
            vtSequence->enable();
        }
        {
            const auto field = static_cast<MessageField*>(entry);
            const auto vtSequence = static_cast<VTSequence*>(field);
            vtSequence->enable();
        }

        entry->OutputManager::outputs(file_, console_);
    }

    void ColoredLogger::tuneErrorEntry() & {
        const auto entry = static_cast<ErrorEntry<TimePointField, MessageField, ErrorCodeField>*>(this);

        entry->TimePointField::enable();
        entry->MessageField::enable();
        entry->ErrorCodeField::enable();

        entry->TimePointField::padding(Padding{ .spaceAfter{ 2 } });
        entry->MessageField::padding(Padding{ .breakAfter{ 1 } });
        entry->ErrorCodeField::padding(Padding{ .breakAfter{ 1 } });

        {
            const auto field = static_cast<TimePointField*>(entry);
            const auto vtSequence = static_cast<VTSequence*>(field);
            vtSequence->enable();
        }
        {
            const auto field = static_cast<MessageField*>(entry);
            const auto vtSequence = static_cast<VTSequence*>(field);
            vtSequence->enable();
        }
        {
            const auto field = static_cast<ErrorCodeField*>(entry);
            const auto vtSequence = static_cast<VTSequence*>(field);
            vtSequence->enable();
        }

        entry->OutputManager::outputs(debug_, file_, console_);
    }

    void ColoredLogger::changeInfoEntryStyle() & {
        const auto entry = static_cast<InfoEntry<TimePointField, TypeField, LoggerNameField,
            ThreadIDField, MessageField>*>(this);

        entry->TimePointField::style(
            VTStyle{
                .fgColor{ .red{ 144 }, .green{ 144 }, .blue{ 200 } }
            }
        );

        entry->TypeField::style(
            VTStyle{
                .fgColor{.red{ 200 }, .green{ 77 }, .blue{ 200 } },
                .bgColor{.red{ 20 }, .green{ 20 }, .blue{ 20 } },
            }
        );

        entry->LoggerNameField::style(
            VTStyle{
                .fgColor{.red{ 144 }, .green{ 225 }, .blue{ 145 } },
                .bgColor{.red{ 50 }, .green{ 20 }, .blue{ 20 } },
                .effect{ VTStyle::Effect::Italic }
            }
        );
    }
}