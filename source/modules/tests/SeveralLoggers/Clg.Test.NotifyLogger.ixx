export module Clg.Test.NotifyLogger;
export import Clg.Logger;

export import Clg.InfoEntry;
export import Clg.SuccessEntry;

export import Clg.TimePointField;
export import Clg.TypeField;
export import Clg.LoggerNameField;
export import Clg.MessageField;

export import std;


export namespace Clg::Test
{
    class NotifyLogger :
        public
            Logger<
                InfoEntry<
                    TimePointField, TypeField, LoggerNameField,
                    MessageField
                >,
                SuccessEntry<
                    TimePointField, TypeField, LoggerNameField,
                    MessageField
                >
            >
    {
    public:
        using Info = InfoEntry<
            TimePointField, TypeField, LoggerNameField,
            MessageField
        >;
        using Success = SuccessEntry<
            TimePointField, TypeField, LoggerNameField,
            MessageField
        >;
    public:
        NotifyLogger(
            StringLike auto&& loggerName,
            ForwardedAs<std::shared_ptr<ExceptionQueue>> auto&& exceptionQueue,
            const Queue::Scheme queueScheme,
            const std::size_t queueCapacity);
    public:
        static std::shared_ptr<NotifyLogger> create(
            StringLike auto&& loggerName,
            ForwardedAs<std::shared_ptr<ExceptionQueue>> auto&& exceptionQueue,
            const Queue::Scheme queueScheme = Queue::Scheme::Bound,
            const std::size_t queueCapacity = 1024);
    private:
        void tune() &;
        void tuneInfoEntry() &;
        void tuneSuccessEntry() &;
    };
}

namespace Clg::Test
{
    NotifyLogger::NotifyLogger(
        StringLike auto&& loggerName,
        ForwardedAs<std::shared_ptr<ExceptionQueue>> auto&& exceptionQueue,
        const Queue::Scheme queueScheme, 
        const std::size_t queueCapacity) :

            Logger<
                InfoEntry<
                    TimePointField, TypeField, LoggerNameField,
                    MessageField
                >,
                SuccessEntry<
                    TimePointField, TypeField, LoggerNameField,
                    MessageField
                >
            >{ std::forward<decltype(loggerName)>(loggerName),
               std::forward<decltype(exceptionQueue)>(exceptionQueue), queueScheme, queueCapacity }
    {
        tune();
    }

    std::shared_ptr<NotifyLogger> NotifyLogger::create(
        StringLike auto&& loggerName, 
        ForwardedAs<std::shared_ptr<ExceptionQueue>> auto&& exceptionQueue,
        const Queue::Scheme queueScheme,
        const std::size_t queueCapacity)
    {
        return std::make_shared<NotifyLogger>(
            std::forward<decltype(loggerName)>(loggerName),
            std::forward<decltype(exceptionQueue)>(exceptionQueue),
            queueScheme, queueCapacity
        );
    }

    void NotifyLogger::tune() & {
        tuneInfoEntry();
        tuneSuccessEntry();
    }

    void NotifyLogger::tuneInfoEntry() & {
        const auto entry = static_cast<InfoEntry<TimePointField, TypeField, LoggerNameField,
            MessageField>*>(this);

        entry->TimePointField::enable();
        entry->TypeField::enable();
        entry->LoggerNameField::enable();
        entry->MessageField::enable();

        entry->TimePointField::padding(Padding{ .spaceAfter{ 2 } });
        entry->TypeField::padding(Padding{ .spaceAfter{ 2 } });
        entry->LoggerNameField::padding(Padding{ .spaceAfter{ 2 } });
        entry->MessageField::padding(Padding{ .breakAfter{ 1 } });
    }

    void NotifyLogger::tuneSuccessEntry() & {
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
    }
}