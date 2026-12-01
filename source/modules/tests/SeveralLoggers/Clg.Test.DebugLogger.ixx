export module Clg.Test.DebugLogger;
export import Clg.Logger;

export import Clg.SuccessEntry;
export import Clg.WarningEntry;
export import Clg.ErrorEntry;

export import Clg.TimePointField;
export import Clg.TypeField;
export import Clg.LoggerNameField;
export import Clg.MessageField;
export import Clg.ErrorCodeField;
export import Clg.LocationField;

export import std;


export namespace Clg::Test
{
    class DebugLogger :
        public
            Logger<
                SuccessEntry<
                    TimePointField, TypeField, LoggerNameField, 
                    MessageField
                >,
                WarningEntry<
                    TimePointField, TypeField, LoggerNameField,
                    MessageField
                >,
                ErrorEntry<
                    TimePointField, TypeField, LoggerNameField,
                    MessageField, ErrorCodeField,	LocationField
                >
            >
    {
    public:
        using Success = SuccessEntry<
            TimePointField, TypeField, LoggerNameField,
            MessageField
        >;
        using Warning = WarningEntry<
            TimePointField, TypeField, LoggerNameField,
            MessageField
        >;
        using Error = ErrorEntry<
            TimePointField, TypeField, LoggerNameField,
            MessageField, ErrorCodeField, LocationField
        >;
    public:
        DebugLogger(
            StringLike auto&& loggerName,
            ForwardedAs<std::shared_ptr<ExceptionQueue>> auto&& exceptionQueue,
            const Queue::Scheme queueScheme,
            const std::size_t queueCapacity);
    public:
        static std::shared_ptr<DebugLogger> create(
            StringLike auto&& loggerName,
            ForwardedAs<std::shared_ptr<ExceptionQueue>> auto&& exceptionQueue,
            const Queue::Scheme queueScheme = Queue::Scheme::Bound,
            const std::size_t queueCapacity = 1024);
    private:
        void tune() &;
        void tuneSuccessEntry() &;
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
    DebugLogger::DebugLogger(
        StringLike auto&& loggerName,
        ForwardedAs<std::shared_ptr<ExceptionQueue>> auto&& exceptionQueue,
        const Queue::Scheme queueScheme,
        const std::size_t queueCapacity) :

            Logger<
                SuccessEntry<
                    TimePointField, TypeField, LoggerNameField, 
                    MessageField
                >,
                WarningEntry<
                    TimePointField, TypeField, LoggerNameField,
                    MessageField
                >,
                ErrorEntry<
                    TimePointField, TypeField, LoggerNameField,
                    MessageField, ErrorCodeField,	LocationField
                >
        >{ std::forward<decltype(loggerName)>(loggerName),
           std::forward<decltype(exceptionQueue)>(exceptionQueue), queueScheme, queueCapacity }
    {
        tune();
    }

    std::shared_ptr<DebugLogger> DebugLogger::create(
        StringLike auto&& loggerName, 
        ForwardedAs<std::shared_ptr<ExceptionQueue>> auto&& exceptionQueue,
        const Queue::Scheme queueScheme,
        const std::size_t queueCapacity)
    {
        return std::make_shared<DebugLogger>(
            std::forward<decltype(loggerName)>(loggerName),
            std::forward<decltype(exceptionQueue)>(exceptionQueue),
            queueScheme, queueCapacity
        );
    }

    void DebugLogger::tune() & {
        tuneSuccessEntry();
        tuneWarningEntry();
        tuneErrorEntry();
    }

    void DebugLogger::tuneSuccessEntry() & {
        const auto entry = static_cast<SuccessEntry<TimePointField, TypeField, LoggerNameField,
            MessageField>*>(this);

        entry->TimePointField::enable();
        entry->TypeField::enable();
        entry->LoggerNameField::enable();
        entry->MessageField::enable();

        entry->TimePointField::padding(Padding{ .spaceAfter{ 2 } });
        entry->TypeField::padding(Padding{ .spaceAfter{ 2 } });
        entry->LoggerNameField::padding(Padding{ .spaceAfter{ 2 } });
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
            const auto field = static_cast<MessageField*>(entry);
            const auto vtSequence = static_cast<VTSequence*>(field);
            vtSequence->enable();
        }

        entry->Entry::scheme(Entry::Scheme::Direct);
    }

    void DebugLogger::tuneWarningEntry() & {
        const auto entry = static_cast<WarningEntry<TimePointField, TypeField, LoggerNameField,
            MessageField>*>(this);

        entry->TimePointField::enable();
        entry->TypeField::enable();
        entry->LoggerNameField::enable();
        entry->MessageField::enable();

        entry->TimePointField::padding(Padding{ .spaceAfter{ 2 } });
        entry->TypeField::padding(Padding{ .spaceAfter{ 2 } });
        entry->LoggerNameField::padding(Padding{ .spaceAfter{ 2 } });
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
            const auto field = static_cast<MessageField*>(entry);
            const auto vtSequence = static_cast<VTSequence*>(field);
            vtSequence->enable();
        }
    }

    void DebugLogger::tuneErrorEntry() & {
        const auto entry = static_cast<ErrorEntry<TimePointField, TypeField, LoggerNameField,
            MessageField, ErrorCodeField, LocationField>*>(this);

        entry->TimePointField::enable();
        entry->TypeField::enable();
        entry->LoggerNameField::enable();
        entry->MessageField::enable();
        entry->ErrorCodeField::enable();
        entry->LocationField::enable();

        entry->TimePointField::padding(Padding{ .spaceAfter{ 2 } });
        entry->TypeField::padding(Padding{ .spaceAfter{ 2 } });
        entry->LoggerNameField::padding(Padding{ .spaceAfter{ 2 } });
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
    }
}