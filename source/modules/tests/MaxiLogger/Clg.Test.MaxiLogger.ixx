export module Clg.Test.MaxiLogger;
export import Clg.Logger;

export import Clg.InfoEntry;
export import Clg.SuccessEntry;
export import Clg.WarningEntry;
export import Clg.ErrorEntry;
export import Clg.LinesEntry;
export import Clg.SequenceEntry;
export import Clg.TraceEntry;
export import Clg.BytesEntry;

export import Clg.TimePointField;
export import Clg.TypeField;
export import Clg.LoggerNameField;
export import Clg.ThreadIDField;
export import Clg.MessageField;
export import Clg.ErrorCodeField;
export import Clg.LocationField;

export import Clg.FileStringOutput;
export import Clg.ConsoleStringOutput;
export import Clg.DebugStringOutput;

export import std;


export namespace Clg::Test
{
    class MaxiLogger :
        public
            Logger<
                InfoEntry<
                    TimePointField, TypeField, LoggerNameField,
                    ThreadIDField, MessageField, ErrorCodeField,
                    LocationField
                >,
                SuccessEntry<
                    TimePointField, TypeField, LoggerNameField,
                    ThreadIDField, MessageField, ErrorCodeField,
                    LocationField
                >,
                WarningEntry<
                    TimePointField, TypeField, LoggerNameField,
                    ThreadIDField, MessageField, ErrorCodeField,
                    LocationField
                >,
                ErrorEntry<
                    TimePointField, TypeField, LoggerNameField,
                    ThreadIDField, MessageField, ErrorCodeField,
                    LocationField
                >,
                LinesEntry<
                    MessageField 
                    /* 
                        We can also add all other fields, but this is not nessasary.
                        for the LinesEntry.
                    */
                >,
                SequenceEntry<
                    MessageField 
                    /* 
                        We can also add all other fields, but this is not nessasary.
                        for the SequenceEntry.
                    */
                >,
                TraceEntry<
                    MessageField 
                    /* 
                        We can also add all other fields, but this is not nessasary.
                        for the TraceEntry.
                    */
                >,
                BytesEntry<
                    MessageField 
                    /* 
                        We can also add all other fields, but this is not nessasary.
                        for the BytesEntry.
                    */
                >
            >
    {
    public:
        MaxiLogger(
            StringLike auto&& loggerName,
            ForwardedAs<std::shared_ptr<ExceptionQueue>> auto&& exceptionQueue,
            const Queue::Scheme queueScheme,
            const std::size_t queueCapacity);
    public:
        static std::shared_ptr<MaxiLogger> create(
            StringLike auto&& loggerName,
            ForwardedAs<std::shared_ptr<ExceptionQueue>> auto&& exceptionQueue,
            const Queue::Scheme queueScheme = Queue::Scheme::Bound,
            const std::size_t queueCapacity = 1024);
    private:
        void createOutputs() &;
        void tune() &;
        void tuneInfoEntry() &;
        void tuneSuccessEntry() &;
        void tuneWarningEntry() &;
        void tuneErrorEntry() &;
        void tuneLinesEntry() &;
        void tuneSequenceEntry() &;
        void tuneTraceEntry() &;
        void tuneBytesEntry() &;
    private:
        std::shared_ptr<Output<>> console_;
        std::shared_ptr<Output<>> file_;
        std::shared_ptr<Output<>> debug_;
    };
}

namespace Clg::Test
{
    MaxiLogger::MaxiLogger(
        StringLike auto&& loggerName,
        ForwardedAs<std::shared_ptr<ExceptionQueue>> auto&& exceptionQueue,
        const Queue::Scheme queueScheme, 
        const std::size_t queueCapacity) :

            Logger<
                InfoEntry<
                    TimePointField, TypeField, LoggerNameField,
                    ThreadIDField, MessageField, ErrorCodeField,
                    LocationField
                >,
                SuccessEntry<
                    TimePointField, TypeField, LoggerNameField,
                    ThreadIDField, MessageField, ErrorCodeField,
                    LocationField
                >,
                WarningEntry<
                    TimePointField, TypeField, LoggerNameField,
                    ThreadIDField, MessageField, ErrorCodeField,
                    LocationField
                >,
                ErrorEntry<
                    TimePointField, TypeField, LoggerNameField,
                    ThreadIDField, MessageField, ErrorCodeField,
                    LocationField
                >,
                LinesEntry<
                    MessageField
                >,
                SequenceEntry<
                    MessageField
                >,
                TraceEntry<
                    MessageField
                >,
                BytesEntry<
                    MessageField
                >
            > { std::forward<decltype(loggerName)>(loggerName),
               std::forward<decltype(exceptionQueue)>(exceptionQueue), queueScheme, queueCapacity }
    {
        createOutputs();
        tune();
    }

    std::shared_ptr<MaxiLogger> MaxiLogger::create(
        StringLike auto&& loggerName, 
        ForwardedAs<std::shared_ptr<ExceptionQueue>> auto&& exceptionQueue,
        const Queue::Scheme queueScheme,
        const std::size_t queueCapacity)
    {
        return std::make_shared<MaxiLogger>(
            std::forward<decltype(loggerName)>(loggerName),
            std::forward<decltype(exceptionQueue)>(exceptionQueue),
            queueScheme, queueCapacity
        );
    }

    void MaxiLogger::createOutputs() & {
        console_ = ConsoleStringOutput::create(
            ConsoleDesc{
                .consoleTitle{ L"ColoredLogger" },
                .fontFaceName{ L"Cascadia Mono" },
                .vtEnabled{ true }
            }
        );

        file_ = FileStringOutput::create("MaxiLogger.txt",
            FileStringOutput::PathType::Relative);

        debug_ = DebugStringOutput::create();
    }

    void MaxiLogger::tune() & {
        tuneInfoEntry();
        tuneSuccessEntry();
        tuneWarningEntry();
        tuneErrorEntry();
        tuneLinesEntry();
        tuneSequenceEntry();
        tuneTraceEntry();
        tuneBytesEntry();
    }

    void MaxiLogger::tuneInfoEntry() & {
        const auto entry = static_cast<InfoEntry<TimePointField, TypeField, LoggerNameField,
            ThreadIDField, MessageField, ErrorCodeField, LocationField>*>(this);

        entry->TimePointField::enable();
        entry->TypeField::enable();
        entry->LoggerNameField::enable();
        entry->ThreadIDField::enable();
        entry->MessageField::enable();
        entry->ErrorCodeField::enable();
        entry->LocationField::enable();

        entry->TimePointField::padding(Padding{ .spaceAfter{ 2 } });
        entry->TypeField::padding(Padding{ .spaceAfter{ 2 } });
        entry->LoggerNameField::padding(Padding{ .spaceAfter{ 2 } });
        entry->ThreadIDField::padding(Padding{ .spaceAfter{ 2 } });
        entry->MessageField::padding(Padding{ .breakAfter{ 1 } });
        entry->ErrorCodeField::padding(Padding{ .breakAfter{ 1 } });
        entry->LocationField::padding(Padding{ .breakAfter{ 1 } });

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
        {
            const auto field = static_cast<ErrorCodeField*>(entry);
            const auto vtSequence = static_cast<VTSequence*>(field);
            vtSequence->enable();
        }
        {
            const auto field = static_cast<LocationField*>(entry);
            const auto vtSequence = static_cast<VTSequence*>(field);
            vtSequence->enable();
        }

        entry->OutputManager::outputs(console_, file_, debug_);
    }

    void MaxiLogger::tuneSuccessEntry() & {
        const auto entry = static_cast<SuccessEntry<TimePointField, TypeField, LoggerNameField,
            ThreadIDField, MessageField, ErrorCodeField, LocationField>*>(this);

        entry->TimePointField::enable();
        entry->TypeField::enable();
        entry->LoggerNameField::enable();
        entry->ThreadIDField::enable();
        entry->MessageField::enable();
        entry->ErrorCodeField::enable();
        entry->LocationField::enable();

        entry->TimePointField::padding(Padding{ .spaceAfter{ 2 } });
        entry->TypeField::padding(Padding{ .spaceAfter{ 2 } });
        entry->LoggerNameField::padding(Padding{ .spaceAfter{ 2 } });
        entry->ThreadIDField::padding(Padding{ .spaceAfter{ 2 } });
        entry->MessageField::padding(Padding{ .breakAfter{ 1 } });
        entry->ErrorCodeField::padding(Padding{ .breakAfter{ 1 } });
        entry->LocationField::padding(Padding{ .breakAfter{ 1 } });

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
        {
            const auto field = static_cast<ErrorCodeField*>(entry);
            const auto vtSequence = static_cast<VTSequence*>(field);
            vtSequence->enable();
        }
        {
            const auto field = static_cast<LocationField*>(entry);
            const auto vtSequence = static_cast<VTSequence*>(field);
            vtSequence->enable();
        }

        entry->OutputManager::outputs(console_, file_, debug_);
    }

    void MaxiLogger::tuneWarningEntry() & {
        const auto entry = static_cast<WarningEntry<TimePointField, TypeField, LoggerNameField,
            ThreadIDField, MessageField, ErrorCodeField, LocationField>*>(this);

        entry->TimePointField::enable();
        entry->TypeField::enable();
        entry->LoggerNameField::enable();
        entry->ThreadIDField::enable();
        entry->MessageField::enable();
        entry->ErrorCodeField::enable();
        entry->LocationField::enable();

        entry->TimePointField::padding(Padding{ .spaceAfter{ 2 } });
        entry->TypeField::padding(Padding{ .spaceAfter{ 2 } });
        entry->LoggerNameField::padding(Padding{ .spaceAfter{ 2 } });
        entry->ThreadIDField::padding(Padding{ .spaceAfter{ 2 } });
        entry->MessageField::padding(Padding{ .breakAfter{ 1 } });
        entry->ErrorCodeField::padding(Padding{ .breakAfter{ 1 } });
        entry->LocationField::padding(Padding{ .breakAfter{ 1 } });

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
        {
            const auto field = static_cast<ErrorCodeField*>(entry);
            const auto vtSequence = static_cast<VTSequence*>(field);
            vtSequence->enable();
        }
        {
            const auto field = static_cast<LocationField*>(entry);
            const auto vtSequence = static_cast<VTSequence*>(field);
            vtSequence->enable();
        }

        entry->OutputManager::outputs(console_, file_, debug_);
    }

    void MaxiLogger::tuneErrorEntry() & {
        const auto entry = static_cast<ErrorEntry<TimePointField, TypeField, LoggerNameField,
            ThreadIDField, MessageField, ErrorCodeField, LocationField>*>(this);

        entry->TimePointField::enable();
        entry->TypeField::enable();
        entry->LoggerNameField::enable();
        entry->ThreadIDField::enable();
        entry->MessageField::enable();
        entry->ErrorCodeField::enable();
        entry->LocationField::enable();

        entry->TimePointField::padding(Padding{ .spaceAfter{ 2 } });
        entry->TypeField::padding(Padding{ .spaceAfter{ 2 } });
        entry->LoggerNameField::padding(Padding{ .spaceAfter{ 2 } });
        entry->ThreadIDField::padding(Padding{ .spaceAfter{ 2 } });
        entry->MessageField::padding(Padding{ .breakAfter{ 1 } });
        entry->ErrorCodeField::padding(Padding{ .breakAfter{ 1 } });
        entry->LocationField::padding(Padding{ .breakAfter{ 1 } });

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
        {
            const auto field = static_cast<ErrorCodeField*>(entry);
            const auto vtSequence = static_cast<VTSequence*>(field);
            vtSequence->enable();
        }
        {
            const auto field = static_cast<LocationField*>(entry);
            const auto vtSequence = static_cast<VTSequence*>(field);
            vtSequence->enable();
        }

        entry->OutputManager::outputs(console_, file_, debug_);
    }

    void MaxiLogger::tuneLinesEntry() & {
        const auto entry = static_cast<LinesEntry<MessageField>*>(this);

        entry->MessageField::enable();
        entry->OutputManager::outputs(console_, file_, debug_);
    }

    void MaxiLogger::tuneSequenceEntry() & {
        const auto entry = static_cast<SequenceEntry<MessageField>*>(this);

        entry->MessageField::enable();
        entry->MessageField::padding(Padding{ .breakAfter{ 1 } });
        entry->OutputManager::outputs(console_, file_, debug_);
    }

    void MaxiLogger::tuneTraceEntry() & {
        const auto entry = static_cast<TraceEntry<MessageField>*>(this);

        entry->MessageField::enable();
        entry->MessageField::padding(Padding{ .breakAfter{ 1 } });
        entry->OutputManager::outputs(console_, file_, debug_);
    }

    void MaxiLogger::tuneBytesEntry() & {
        const auto entry = static_cast<TraceEntry<MessageField>*>(this);

        entry->MessageField::enable();
        entry->MessageField::padding(Padding{ .breakAfter{ 1 } });

        {
            const auto field = static_cast<MessageField*>(entry);
            const auto vtSequence = static_cast<VTSequence*>(field);

            vtSequence->enable();

            vtSequence->style(
                VTStyle{
                    .fgColor{.red{ 50 }, .green{ 50 }, .blue{ 200 } }
                }
            );
        }

        entry->OutputManager::outputs(console_, file_, debug_);
    }
}