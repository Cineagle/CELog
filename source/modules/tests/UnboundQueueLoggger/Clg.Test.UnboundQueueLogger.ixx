export module Clg.Test.UnboundQueueLogger;
export import Clg.Logger;

export import Clg.InfoEntry;
export import Clg.WarningEntry;
export import Clg.ErrorEntry;

export import Clg.TimePointField;
export import Clg.MessageField;
export import Clg.ErrorCodeField;

export import Clg.FileStringOutput;
export import Clg.ConsoleStringOutput;
export import Clg.DebugStringOutput;

export import std;


export namespace Clg::Test
{
    class UnboundQueueLogger :
        public
            Logger<
                InfoEntry<
                    TimePointField, MessageField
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
        using Scheme = Queue::Scheme;
    public:
        UnboundQueueLogger(
            StringLike auto&& loggerName,
            ForwardedAs<std::shared_ptr<ExceptionQueue>> auto&& exceptionQueue,
            const Queue::Scheme queueScheme,
            const std::size_t queueCapacity);
    public:
        static std::shared_ptr<UnboundQueueLogger> create(
            StringLike auto&& loggerName,
            ForwardedAs<std::shared_ptr<ExceptionQueue>> auto&& exceptionQueue,
            const Queue::Scheme queueScheme = Queue::Scheme::Bound,
            const std::size_t queueCapacity = 1024);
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
    UnboundQueueLogger::UnboundQueueLogger(
        StringLike auto&& loggerName,
        ForwardedAs<std::shared_ptr<ExceptionQueue>> auto&& exceptionQueue,
        const Queue::Scheme queueScheme, 
        const std::size_t queueCapacity) :

        Logger<
            InfoEntry<
                TimePointField, MessageField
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

    std::shared_ptr<UnboundQueueLogger> UnboundQueueLogger::create(
        StringLike auto&& loggerName, 
        ForwardedAs<std::shared_ptr<ExceptionQueue>> auto&& exceptionQueue,
        const Queue::Scheme queueScheme,
        const std::size_t queueCapacity)
    {
        return std::make_shared<UnboundQueueLogger>(
            std::forward<decltype(loggerName)>(loggerName),
            std::forward<decltype(exceptionQueue)>(exceptionQueue),
            queueScheme, queueCapacity
        );
    }

    void UnboundQueueLogger::createOutputs() & {
        console_ = ConsoleStringOutput::create(
            ConsoleDesc{
                .consoleTitle{ L"UnboundQueueLogger" },
                .fontFaceName{ L"Cascadia Mono" }
            }
        );

        file_ = FileStringOutput::create("UnboundQueueLogger.txt",
            FileStringOutput::PathType::Relative);

        debug_ = DebugStringOutput::create();
    }

    void UnboundQueueLogger::tune() & {
        tuneInfoEntry();
        tuneWarningEntry();
        tuneErrorEntry();
    }

    void UnboundQueueLogger::tuneInfoEntry() & {
        const auto entry = static_cast<InfoEntry<TimePointField, MessageField>*>(this);

        entry->TimePointField::enable();
        entry->MessageField::enable();

        entry->TimePointField::padding(Padding{ .spaceAfter{ 2 } });
        entry->MessageField::padding(Padding{ .breakAfter{ 1 } });

        entry->OutputManager::outputs(file_, console_);
    }

    void UnboundQueueLogger::tuneWarningEntry() & {
        const auto entry = static_cast<WarningEntry<TimePointField, MessageField>*>(this);

        entry->TimePointField::enable();
        entry->MessageField::enable();

        entry->TimePointField::padding(Padding{ .spaceAfter{ 2 } });
        entry->MessageField::padding(Padding{ .breakAfter{ 1 } });

        entry->OutputManager::outputs(file_, console_);
    }

    void UnboundQueueLogger::tuneErrorEntry() & {
        const auto entry = static_cast<ErrorEntry<TimePointField, MessageField, ErrorCodeField>*>(this);

        entry->TimePointField::enable();
        entry->MessageField::enable();
        entry->ErrorCodeField::enable();

        entry->TimePointField::padding(Padding{ .spaceAfter{ 2 } });
        entry->MessageField::padding(Padding{ .breakAfter{ 1 } });
        entry->ErrorCodeField::padding(Padding{ .breakAfter{ 1 } });

        entry->OutputManager::outputs(debug_, file_, console_);
    }
}